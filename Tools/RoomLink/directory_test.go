package main

import (
	"bytes"
	"context"
	"encoding/json"
	"fmt"
	"io"
	"net"
	"net/http"
	"net/http/httptest"
	"net/netip"
	"strings"
	"sync"
	"testing"
	"time"

	"github.com/quic-go/quic-go"
)

// Tests use only loopback sockets, a temporary in-memory book and invented
// payloads. Neither the published directory nor a STUN provider is required.
type testBook struct {
	sync.Mutex
	current   requestBody
	pending   []string
	conflicts int
	taken     int
	fail      bool
	bad       bool
}

func (b *testBook) ServeHTTP(w http.ResponseWriter, r *http.Request) {
	defer r.Body.Close()
	b.Lock()
	defer b.Unlock()
	respond := func(status int, data bookResult) {
		data.Version = 3
		w.WriteHeader(status)
		_ = json.NewEncoder(w).Encode(data)
	}
	var q requestBody
	decode := json.NewDecoder(r.Body)
	decode.DisallowUnknownFields()
	if r.Method != "POST" || r.URL.RawQuery != "" || decode.Decode(&q) != nil || len(q.Room) != 64 ||
		strings.Contains(q.Value, "127.0.0.1") || strings.Contains(q.Value, "PLAYER_DATA") {
		b.bad = true
		respond(400, bookResult{})
		return
	}
	if b.fail {
		respond(503, bookResult{})
		return
	}
	ok := b.current.Room == q.Room
	switch r.URL.Path {
	case "/v3/open":
		if b.conflicts > 0 {
			b.conflicts--
			respond(409, bookResult{})
			return
		}
		if ok && q.Owner != b.current.Owner {
			respond(409, bookResult{})
			return
		}
		if len(q.Owner) != 64 || len(q.Value) != 91 {
			b.bad = true
			respond(400, bookResult{})
			return
		}
		b.current = q
	case "/v3/find":
		if q.Owner != "" || q.Value != "" {
			b.bad = true
		}
		if !ok {
			respond(404, bookResult{})
			return
		}
		respond(200, bookResult{Value: b.current.Value})
		return
	case "/v3/knock":
		if q.Owner != "" || len(q.Value) != 80 {
			b.bad = true
		}
		if !ok {
			respond(404, bookResult{})
			return
		}
		b.pending = append(b.pending, q.Value)
	case "/v3/tick":
		if !ok || q.Owner != b.current.Owner {
			respond(404, bookResult{})
			return
		}
		b.current = q
		b.taken += len(b.pending)
		respond(200, bookResult{Pending: b.pending})
		b.pending = nil
		return
	case "/v3/drop":
		if ok && b.current.Owner == q.Owner {
			b.current = requestBody{}
			b.pending = nil
		}
	default:
		b.bad = true
		respond(404, bookResult{})
		return
	}
	respond(200, bookResult{})
}
func (b *testBook) start(t *testing.T) directory {
	t.Helper()
	server := httptest.NewServer(b)
	t.Cleanup(server.Close)
	return directory{server.URL, server.Client()}
}

func TestLeaseAndCandidate(t *testing.T) {
	var state testBook
	state.conflicts = 2
	d := state.start(t)
	ctx, done := context.WithTimeout(context.Background(), 10*time.Second)
	defer done()
	for _, s := range []string{"", "1", "11111", "1234567", "123 45", "12345-", "000000", "12345A", "-23456"} {
		if _, _, e := d.find(ctx, s, true); e != errCode {
			t.Fatal("accepted malformed number")
		}
	}
	host, e := newRoom(netip.MustParseAddrPort("127.0.0.1:39001"), 611281)
	if e != nil {
		t.Fatal(e)
	}
	owner, number, e := d.register(ctx, host)
	if e != nil || len(number) != 6 {
		t.Fatal("could not reserve after collision", e)
	}
	client, found, e := d.find(ctx, number, true)
	if e != nil || found != host || client.lease.Owner != "" {
		t.Fatal("bad route or owner disclosure")
	}
	if _, _, e = d.find(ctx, number, false); e == nil {
		t.Fatal("loopback route on public network")
	}
	if _, e = client.unlock("guest", owner.lease.Value); e == nil {
		t.Fatal("accepted wrong record type")
	}
	addr := netip.MustParseAddrPort("127.0.0.1:39002")
	if e = d.announce(ctx, client, found.reply(addr)); e != nil {
		t.Fatal(e)
	}
	client.drop(d)
	if _, e = d.post(ctx, "tick", client.lease); e != errMissing {
		t.Fatal("guest renewed lease")
	}
	v, e := d.post(ctx, "tick", owner.lease)
	if e != nil || len(v.Pending) != 1 {
		t.Fatal("missing candidate", e)
	}
	raw, e := owner.unlock("guest", v.Pending[0])
	if e != nil {
		t.Fatal(e)
	}
	if peer, e := host.parseReply(raw, true); e != nil || peer != addr {
		t.Fatal("wrong candidate")
	}
	v, e = d.post(ctx, "tick", owner.lease)
	if e != nil || len(v.Pending) > 0 {
		t.Fatal("candidate replayed")
	}
	state.Lock()
	state.current.Value = "BAD"
	state.Unlock()
	if _, _, e = d.find(ctx, number, true); e != errMissing {
		t.Fatal("accepted damaged lease")
	}
	owner.drop(d)
	if _, _, e = d.find(ctx, number, true); e != errMissing {
		t.Fatal("stale room")
	}
	state.Lock()
	defer state.Unlock()
	if state.bad || state.taken != 1 || state.conflicts != 0 {
		t.Fatal("unexpected directory exchange")
	}
}

func makeEndpoint(t *testing.T, d directory, events chan string) *roomProcess {
	t.Helper()
	c, e := net.ListenUDP("udp4", &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)})
	if e != nil {
		t.Fatal(e)
	}
	tr := &quic.Transport{Conn: c, VerifySourceAddress: func(net.Addr) bool { return true }}
	t.Cleanup(func() { _ = tr.Close(); _ = c.Close() })
	return &roomProcess{local: true, transport: tr, book: d, emit: func(s string) { events <- s }}
}
func TestSixDigitSession(t *testing.T) {
	var state testBook
	d := state.start(t)
	ctx, stop := context.WithTimeout(context.Background(), 21*time.Second)
	defer stop()
	app, e := net.ListenTCP("tcp4", localAddress(0))
	if e != nil {
		t.Fatal(e)
	}
	defer app.Close()
	_ = app.SetDeadline(time.Now().Add(15 * time.Second))
	go func() {
		for {
			c, e := app.Accept()
			if e != nil {
				return
			}
			go func() { defer c.Close(); _, _ = io.Copy(c, c) }()
		}
	}()
	events := make(chan string, 32)
	finished := make(chan error, 32)
	next := func(prefix string) string {
		t.Helper()
		select {
		case line := <-events:
			if !strings.HasPrefix(line, prefix) {
				t.Fatal("wrong progress message")
			}
			return strings.TrimPrefix(line, prefix)
		case e := <-finished:
			t.Fatal("premature exit", e)
		case <-ctx.Done():
			t.Fatal("timeout")
		}
		return ""
	}
	server := makeEndpoint(t, d, events)
	go func() { finished <- server.host(ctx, app.Addr().(*net.TCPAddr).Port, 653451, nil) }()
	number := next("ROOM ")
	if len(number) != 6 {
		t.Fatal("not six digits")
	}
	const guests = 3
	for i := 0; i < guests; i++ {
		client := makeEndpoint(t, d, events)
		go func() { finished <- client.guest(ctx, number) }()
	}
	var clients []net.Conn
	for i := 0; i < guests; i++ {
		f := strings.Fields(next("READY "))
		if len(f) != 2 || f[1] != "653451" {
			t.Fatal("bad join handshake")
		}
		c, e := net.DialTimeout("tcp4", "127.0.0.1:"+f[0], time.Second)
		if e != nil {
			t.Fatal(e)
		}
		defer c.Close()
		clients = append(clients, c)
	}
	exchange := func() {
		t.Helper()
		for i, c := range clients {
			_ = c.SetDeadline(time.Now().Add(3 * time.Second))
			payload := bytes.Repeat([]byte(fmt.Sprintf("PLAYER_DATA_%d", i)), 409)
			if _, e = c.Write(payload); e != nil {
				t.Fatal(e)
			}
			reply := make([]byte, len(payload))
			if _, e = io.ReadFull(c, reply); e != nil || !bytes.Equal(payload, reply) {
				t.Fatal("incorrect game stream", e)
			}
		}
	}
	exchange()
	// Revoke a missing lease. The new number must join the same match.
	state.Lock()
	state.current = requestBody{}
	state.Unlock()
	next("RENEW")
	newNumber := next("ROOM ")
	if len(newNumber) != 6 {
		t.Fatal("bad renewal")
	}
	state.Lock()
	state.fail = true
	state.Unlock()
	// The directory no longer responds. Existing streams are peer to peer.
	exchange()
	state.Lock()
	state.fail = false
	state.Unlock()
	stop()
	for i := 0; i <= guests; i++ {
		select {
		case <-finished:
		case <-time.After(4 * time.Second):
			t.Fatal("shutdown stalled")
		}
	}
	state.Lock()
	defer state.Unlock()
	if state.current.Room != "" || state.bad {
		t.Fatal("incorrect shutdown or unexpected request")
	}
}
