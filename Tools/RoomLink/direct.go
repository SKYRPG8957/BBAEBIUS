package main

import (
	"bufio"
	"context"
	"errors"
	"fmt"
	"io"
	"net"
	"net/netip"
	"os"
	"strconv"
	"strings"
	"time"

	"github.com/pion/stun/v3"
	"github.com/quic-go/quic-go"
)

const bindingServer = "stun.cloudflare.com:3478"

func address(ctx context.Context, t *quic.Transport, server *net.UDPAddr, local bool) (netip.AddrPort, error) {
	if local {
		return t.Conn.LocalAddr().(*net.UDPAddr).AddrPort(), nil
	}
	if server == nil {
		return netip.AddrPort{}, errLookup
	}
	m, e := stun.Build(stun.TransactionID, stun.BindingRequest)
	if e != nil {
		return netip.AddrPort{}, errLookup
	}
	var packet [1024]byte
	for _, delay := range []time.Duration{450, 850, 1500} {
		if _, e := t.WriteTo(m.Raw, server); e != nil {
			return netip.AddrPort{}, errLookup
		}
		attempt, cancel := context.WithTimeout(ctx, delay*time.Millisecond)
		for attempt.Err() == nil {
			n, from, e := t.ReadNonQUICPacket(attempt, packet[:])
			if e != nil {
				break
			}
			if from.String() != server.String() || !stun.IsMessage(packet[:n]) {
				continue
			}
			var rx stun.Message
			if stun.Decode(packet[:n], &rx) != nil || rx.TransactionID != m.TransactionID || rx.Type != stun.BindingSuccess {
				continue
			}
			var a stun.XORMappedAddress
			if a.GetFrom(&rx) != nil || a.IP.To4() == nil || a.Port <= 0 || a.Port > 65535 {
				continue
			}
			external := netip.AddrPortFrom(netip.AddrFrom4([4]byte(a.IP.To4())), uint16(a.Port))
			if usable(external, false) {
				cancel()
				return external, nil
			}
		}
		cancel()
	}
	return netip.AddrPort{}, errLookup
}
func limits() *quic.Config {
	return &quic.Config{MaxIdleTimeout: 16 * time.Second, KeepAlivePeriod: 3 * time.Second,
		HandshakeIdleTimeout: 4 * time.Second, MaxIncomingStreams: 1, MaxIncomingUniStreams: -1,
		MaxStreamReceiveWindow: 256 << 10, MaxConnectionReceiveWindow: 384 << 10}
}
func bridge(ctx context.Context, conn *quic.Conn, stream *quic.Stream, app net.Conn) {
	defer app.Close()
	defer conn.CloseWithError(0, "")
	done := make(chan struct{}, 2)
	go func() { _, _ = io.Copy(stream, app); _ = stream.Close(); done <- struct{}{} }()
	go func() { _, _ = io.Copy(app, stream); done <- struct{}{} }()
	select {
	case <-ctx.Done():
	case <-conn.Context().Done():
	case <-done:
		// Let a final lobby notice / rejection drain before the QUIC close.
		select {
		case <-done:
		case <-ctx.Done():
		case <-time.After(160 * time.Millisecond):
		}
	}
}

func acceptGame(ctx context.Context, c *quic.Conn, port int) {
	defer c.CloseWithError(0, "")
	limit, cancel := context.WithTimeout(ctx, 9*time.Second)
	defer cancel()
	stream, e := c.AcceptStream(limit)
	if e != nil {
		return
	}
	app, e := net.DialTimeout("tcp4", localAddress(port).String(), 2*time.Second)
	if e != nil {
		return
	}
	bridge(ctx, c, stream, app)
}

type roomProcess struct {
	local     bool
	transport *quic.Transport
	server    *net.UDPAddr
	emit      func(string)
	book      directory
}

func (p *roomProcess) named() bool { return p.book.client != nil }

func (p *roomProcess) punch(ctx context.Context, room invitation, reply string) bool {
	dest, e := room.parseReply(reply, p.local)
	if e != nil {
		return false
	}
	// Simultaneous opening is bounded and carries no names or player data.
	go func() {
		for i := 0; i < 8; i++ {
			_, _ = p.transport.WriteTo([]byte{0x0b, 0x42, 0x42, 0x33}, net.UDPAddrFromAddrPort(dest))
			select {
			case <-time.After(450 * time.Millisecond):
			case <-ctx.Done():
				return
			}
		}
	}()
	return true
}

func (p *roomProcess) host(ctx context.Context, port, pin int, input <-chan string) error {
	if port < 1024 || port > 65535 {
		return errCode
	}
	addr, e := address(ctx, p.transport, p.server, p.local)
	if e != nil {
		return e
	}
	room, e := newRoom(addr, pin)
	if e != nil {
		return e
	}
	tlsConfig, e := room.security(true)
	if e != nil {
		return e
	}
	listener, e := p.transport.Listen(tlsConfig, limits())
	if e != nil {
		return e
	}
	defer listener.Close()
	open := make(chan struct{}, 24)
	stopped := make(chan struct{})
	go func() {
		defer close(stopped)
		for {
			c, e := listener.Accept(ctx)
			if e != nil {
				return
			}
			select {
			case open <- struct{}{}:
				go func() { defer func() { <-open }(); acceptGame(ctx, c, port) }()
			default:
				_ = c.CloseWithError(1, "busy")
			}
		}
	}()
	var entry listing
	lastLive := time.Now()
	var search <-chan time.Time
	if p.named() {
		var number string
		entry, number, e = p.book.register(ctx, room)
		if e != nil {
			return e
		}
		defer func() { entry.drop(p.book) }()
		if !p.local {
			if beacon := room.listenLocal(uint16(p.transport.Conn.LocalAddr().(*net.UDPAddr).Port)); beacon != nil {
				defer beacon.Close()
			}
		}
		p.emit("ROOM " + number)
		poll := time.NewTicker(1900 * time.Millisecond)
		defer poll.Stop()
		search = poll.C
	} else {
		p.emit("ROOM " + room.code())
	}
	refresh := time.NewTicker(18 * time.Second)
	defer refresh.Stop()
	for {
		select {
		case <-ctx.Done():
			return nil
		case <-stopped:
			return errDirect
		case s, ok := <-input:
			if !ok || s == "CLOSE" {
				return nil
			}
		case <-search:
			if !lastLive.IsZero() && time.Since(lastLive) > bookTTL {
				lastLive = time.Time{}
				p.emit("RENEW")
			}
			if lastLive.IsZero() {
				next, number, problem := p.book.register(ctx, room)
				if problem == nil {
					entry.drop(p.book)
					entry = next
					lastLive = time.Now()
					p.emit("ROOM " + number)
				}
				continue
			}
			v, problem := p.book.post(ctx, "tick", entry.lease)
			if problem != nil {
				if problem == errMissing {
					lastLive = time.Time{}
					p.emit("RENEW")
				}
				continue
			}
			lastLive = time.Now()
			for _, sealed := range v.Pending {
				if reply, e := entry.unlock("guest", sealed); e == nil {
					p.punch(ctx, room, reply)
				}
			}
		case <-refresh.C:
			updated, e := address(ctx, p.transport, p.server, p.local)
			if e == nil && updated != room.address {
				room.address = updated
				if p.named() {
					entry.lease.Value = entry.lock("host", room.code())
				} else {
					p.emit("ROOM " + room.code())
				}
			}
		}
	}
}
func (p *roomProcess) announce(ctx context.Context, entry listing, room invitation, own netip.AddrPort, problem error) {
	for ctx.Err() == nil {
		if problem == nil {
			_ = p.book.announce(ctx, entry, room.reply(own))
		}
		select {
		case <-ctx.Done():
			return
		case <-time.After(9 * time.Second):
		}
		own, problem = address(ctx, p.transport, p.server, p.local)
	}
}
func (p *roomProcess) guest(ctx context.Context, code string) error {
	var room invitation
	var entry listing
	var e error
	if p.named() {
		entry, room, e = p.book.find(ctx, code, p.local)
	} else {
		room, e = parseRoom(code, p.local)
	}
	if e != nil {
		return e
	}
	tlsConfig, e := room.security(false)
	if e != nil {
		return e
	}
	route := net.UDPAddrFromAddrPort(room.address)
	connection, cancel := context.WithTimeout(ctx, 100*time.Second)
	defer cancel()
	// No local IP information is sent to the directory. Compare external
	// mappings and use an authenticated LAN shortcut only on the same NAT.
	if p.named() {
		own, lookupErr := address(connection, p.transport, p.server, p.local)
		if !p.local && lookupErr == nil && own.Addr() == room.address.Addr() {
			if local := room.localPeer(true); local != nil {
				route = local
			}
		}
		// Only advertise a public mapping. A failed same-NAT shortcut also
		// gets a public attempt after the first QUIC handshake times out.
		if !localSource(route.AddrPort()) || p.local {
			go p.announce(connection, entry, room, own, lookupErr)
		}
	}
	var c *quic.Conn
	for attempt := 0; ; attempt++ {
		c, e = p.transport.Dial(connection, route, tlsConfig, limits())
		if e == nil {
			break
		}
		if connection.Err() != nil {
			return errDirect
		}
		if attempt == 0 && p.named() && !p.local && localSource(route.AddrPort()) {
			route = net.UDPAddrFromAddrPort(room.address)
			own, problem := address(connection, p.transport, p.server, p.local)
			go p.announce(connection, entry, room, own, problem)
		}
		select {
		case <-connection.Done():
			return errDirect
		case <-time.After(650 * time.Millisecond):
		}
	}
	cancel()
	defer c.CloseWithError(0, "")
	stream, e := c.OpenStreamSync(ctx)
	if e != nil {
		return e
	}
	listener, e := net.ListenTCP("tcp4", localAddress(0))
	if e != nil {
		return e
	}
	defer listener.Close()
	_ = listener.SetDeadline(time.Now().Add(8 * time.Second))
	p.emit(fmt.Sprintf("READY %d %d", listener.Addr().(*net.TCPAddr).Port, room.pin()))
	app, e := listener.AcceptTCP()
	if e != nil {
		return e
	}
	listener.Close()
	bridge(ctx, c, stream, app)
	return nil
}
func run(ctx context.Context, local bool, request string, input <-chan string, emit func(string)) error {
	fields := strings.Fields(request)
	host := len(fields) == 3 && fields[0] == "HOST"
	if !host {
		if len(fields) != 2 || fields[0] != "JOIN" {
			return errCode
		}
		if local {
			if _, e := parseRoom(fields[1], true); e != nil {
				return e
			}
		} else if len(fields[1]) != 6 {
			return errCode
		}
	}
	listen := &net.UDPAddr{IP: net.IPv4zero}
	var server *net.UDPAddr
	if local {
		listen.IP = net.IPv4(127, 0, 0, 1)
	} else {
		lookup, cancel := context.WithTimeout(ctx, 4*time.Second)
		ips, e := net.DefaultResolver.LookupIP(lookup, "ip4", strings.Split(bindingServer, ":")[0])
		cancel()
		if e == nil && len(ips) > 0 {
			server = &net.UDPAddr{IP: ips[0], Port: 3478}
		}
	}
	udp, e := net.ListenUDP("udp4", listen)
	if e != nil {
		return e
	}
	defer udp.Close()
	t := &quic.Transport{Conn: udp, VerifySourceAddress: func(net.Addr) bool { return true }}
	defer t.Close()
	p := roomProcess{local: local, server: server, transport: t, emit: emit}
	if !local {
		p.book = productionBook()
	}
	if host {
		port, e := strconv.Atoi(fields[1])
		if e != nil {
			return errCode
		}
		pin, e := strconv.Atoi(fields[2])
		if e != nil {
			return errCode
		}
		return p.host(ctx, port, pin, input)
	}
	return p.guest(ctx, fields[1])
}

func main() {
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	input := make(chan string, 16)
	go func() {
		defer cancel()
		defer close(input)
		scanner := bufio.NewScanner(os.Stdin)
		scanner.Buffer(make([]byte, 256), 256)
		for scanner.Scan() {
			line := strings.TrimSpace(scanner.Text())
			if line == "CLOSE" {
				return
			}
			select {
			case input <- line:
			case <-ctx.Done():
				return
			}
		}
	}()
	request, ok := <-input
	if !ok {
		return
	}
	// The game owns this process through its standard handles. Never expose
	// invitation keys, public addresses or nicknames on the command line.
	local := len(os.Args) == 2 && os.Args[1] == "--local-test"
	e := run(ctx, local, request, input, func(message string) { fmt.Println(message) })
	if ctx.Err() != nil {
		return
	}
	switch {
	case e == nil:
		fmt.Println("CLOSED")
	case errors.Is(e, errCode):
		fmt.Println("BADCODE")
	case errors.Is(e, errMissing):
		fmt.Println("MISSING")
	case errors.Is(e, errBook):
		fmt.Println("NOBOOK")
	case errors.Is(e, errBusy):
		fmt.Println("WAIT")
	case errors.Is(e, errLookup):
		fmt.Println("NOSERVER")
	default:
		fmt.Println("NOPEER")
	}
}
