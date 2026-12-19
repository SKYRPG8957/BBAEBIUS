package main

import (
	"bytes"
	"context"
	"crypto/tls"
	"io"
	"net"
	"net/netip"
	"strings"
	"testing"
	"time"

	"github.com/pion/stun/v3"
	"github.com/quic-go/quic-go"
)

func TestOnlyGameInvitations(t *testing.T) {
	addr := netip.MustParseAddrPort("127.0.0.1:31004")
	r, e := newRoom(addr, 123456)
	if e != nil {
		t.Fatal(e)
	}
	code := r.code()
	if len(normalized(code)) != 40 {
		t.Fatal("length")
	}
	recovered, e := parseRoom(strings.ToLower(code), true)
	if e != nil || recovered != r || recovered.pin() != 123456 {
		t.Fatal("round trip")
	}
	if _, e := parseRoom(code, false); e == nil {
		t.Fatal("test room crossed into production")
	}
	for k := 0; k < len(code); k++ {
		if _, e := parseRoom(code[:k], true); e == nil {
			t.Fatal("truncated code")
		}
	}
	for _, text := range []string{"192.168.1.1:40000", "169.254.169.254:50000", "224.1.1.1:44444", "1.1.1.1:80", "0.0.0.0:65535", "100.64.0.1:31111"} {
		temp := r
		temp.address = netip.MustParseAddrPort(text)
		if _, e := parseRoom(temp.code(), false); e == nil {
			t.Fatal("non-public invitation")
		}
	}
	temp := r
	temp.secret[4] ^= 1
	reply := r.reply(addr)
	if ep, e := r.parseReply(reply, true); e != nil || ep != addr {
		t.Fatal("reply")
	}
	if _, e := temp.parseReply(reply, true); e == nil {
		t.Fatal("foreign reply")
	}
	if _, e := r.parseReply(reply, false); e == nil {
		t.Fatal("local endpoint")
	}
}

func TestNoSharedTrustAcrossRooms(t *testing.T) {
	i, _ := newRoom(netip.MustParseAddrPort("127.0.0.1:50001"), 101111)
	for _, other := range []bool{false, true} {
		b := i
		if other {
			b.secret[7] ^= 1
		}
		s, e := i.security(true)
		if e != nil {
			t.Fatal(e)
		}
		c, e := b.security(false)
		if e != nil {
			t.Fatal(e)
		}
		left, right := net.Pipe()
		_ = left.SetDeadline(time.Now().Add(4 * time.Second))
		_ = right.SetDeadline(time.Now().Add(4 * time.Second))
		done := make(chan error, 1)
		go func() { done <- tls.Server(left, s).Handshake(); left.Close() }()
		e = tls.Client(right, c).Handshake()
		right.Close()
		serverErr := <-done
		if (e != nil) != other || (serverErr != nil) != other {
			t.Fatal("certificate validation", e, serverErr)
		}
	}
}

func TestBindingFromMatchSocket(t *testing.T) {
	local := &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)}
	socket, e := net.ListenUDP("udp4", local)
	if e != nil {
		t.Fatal(e)
	}
	defer socket.Close()
	server, e := net.ListenUDP("udp4", local)
	if e != nil {
		t.Fatal(e)
	}
	defer server.Close()
	transport := &quic.Transport{Conn: socket}
	defer transport.Close()
	ctx, end := context.WithTimeout(context.Background(), 4*time.Second)
	defer end()
	go func() {
		var data [1000]byte
		for {
			n, from, err := server.ReadFromUDP(data[:])
			if err != nil {
				return
			}
			var message stun.Message
			if stun.Decode(data[:n], &message) != nil || message.Type != stun.BindingRequest || from.Port != socket.LocalAddr().(*net.UDPAddr).Port {
				return
			}
			mapped := &stun.XORMappedAddress{IP: net.IPv4(8, 8, 8, 8), Port: 52132}
			// Only a valid reply with this request's transaction may affect the code.
			wrong, _ := stun.Build(stun.TransactionID, stun.BindingSuccess, &stun.XORMappedAddress{IP: net.IPv4(1, 1, 1, 1), Port: 41121})
			_, _ = server.WriteToUDP(wrong.Raw, from)
			response, _ := stun.Build(stun.NewTransactionIDSetter(message.TransactionID), stun.BindingSuccess, mapped)
			_, _ = server.WriteToUDP(response.Raw, from)
		}
	}()
	got, e := address(ctx, transport, server.LocalAddr().(*net.UDPAddr), false)
	if e != nil || got != netip.MustParseAddrPort("8.8.8.8:52132") {
		t.Fatal("binding", e)
	}
}
func TestNineteenStreams(t *testing.T) {
	ctx, cancel := context.WithTimeout(context.Background(), 25*time.Second)
	defer cancel()
	local, e := net.ListenTCP("tcp4", localAddress(0))
	if e != nil {
		t.Fatal(e)
	}
	defer local.Close()
	_ = local.SetDeadline(time.Now().Add(20 * time.Second))
	go func() {
		for {
			c, e := local.Accept()
			if e != nil {
				return
			}
			go func() { defer c.Close(); _, _ = io.Copy(c, c) }()
		}
	}()
	room := make(chan string, 10)
	results := make(chan error, 20)
	var input = make(chan string, 4)
	go func() {
		results <- run(ctx, true, "HOST "+strings.Split(local.Addr().String(), ":")[1]+" 734567", input, func(s string) { room <- s })
	}()
	var code string
	select {
	case s := <-room:
		code = strings.TrimPrefix(s, "ROOM ")
	case <-time.After(4 * time.Second):
		t.Fatal("host")
	}
	var clients []net.Conn
	for k := 0; k < 19; k++ {
		ready := make(chan string, 2)
		go func() { results <- run(ctx, true, "JOIN "+code, nil, func(s string) { ready <- s }) }()
		select {
		case msg := <-ready:
			f := strings.Fields(msg)
			if len(f) != 3 || f[0] != "READY" || f[2] != "734567" {
				t.Fatal("missing hello", k)
			}
			client, e := net.DialTimeout("tcp4", "127.0.0.1:"+f[1], 2*time.Second)
			if e != nil {
				t.Fatal(e)
			}
			defer client.Close()
			clients = append(clients, client)
			_ = client.SetDeadline(time.Now().Add(10 * time.Second))
		case e := <-results:
			t.Fatal("early exit", e)
		case <-time.After(6 * time.Second):
			t.Fatal("no local client", k)
		}
	}
	for j := 0; j < 12; j++ {
		for k, c := range clients {
			packet := bytes.Repeat([]byte{byte(k), byte(j)}, 2391)
			if _, e := c.Write(packet); e != nil {
				t.Fatal(e)
			}
		}
		for k, c := range clients {
			data := make([]byte, 4782)
			if _, e := io.ReadFull(c, data); e != nil || !bytes.Equal(data, bytes.Repeat([]byte{byte(k), byte(j)}, 2391)) {
				t.Fatal("stream mismatch", k, e)
			}
		}
	}
	cancel()
	for n := 0; n < 20; n++ {
		select {
		case <-results:
		case <-time.After(3 * time.Second):
			t.Fatal("shutdown", n)
		}
	}
}
