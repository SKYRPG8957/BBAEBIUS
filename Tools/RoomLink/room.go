// RoomLink is the optional Windows internet transport for the BBAEBIUS client.
// Codes travel out of band. A STUN binding is the only directory lookup.
// All match traffic travels on a single, mutually authenticated QUIC stream.
package main

import (
	"crypto/ed25519"
	"crypto/hkdf"
	"crypto/hmac"
	"crypto/rand"
	"crypto/sha256"
	"crypto/tls"
	"crypto/x509"
	"encoding/base32"
	"encoding/binary"
	"errors"
	"hash/crc32"
	"math/big"
	"net"
	"net/netip"
	"strings"
	"time"
)

const roomPrefix = "BB3"
const replyPrefix = "G03"

var alphabet = base32.NewEncoding("0123456789ABCDEFGHJKMNPQRSTVWXYZ").WithPadding(base32.NoPadding)
var errCode = errors.New("invalid invitation")
var errLookup = errors.New("address unavailable")
var errDirect = errors.New("no direct route")

type invitation struct {
	address netip.AddrPort
	secret  [16]byte
}

func newRoom(addr netip.AddrPort, pin int) (invitation, error) {
	if pin < 100000 || pin > 999999 {
		return invitation{}, errCode
	}
	i := invitation{address: addr}
	if _, e := rand.Read(i.secret[:]); e != nil {
		return invitation{}, e
	}
	// Preserve the game's existing local hello. The remaining bits are
	// generated independently of the six-digit application PIN.
	i.secret[0] = (i.secret[0] & 0xf0) | byte(pin>>16)
	binary.BigEndian.PutUint16(i.secret[1:3], uint16(pin))
	return i, nil
}
func (i invitation) pin() int {
	return int(i.secret[0]&15)<<16 | int(binary.BigEndian.Uint16(i.secret[1:3]))
}

func endpoint(addr netip.AddrPort) []byte {
	b := addr.Addr().As4()
	return binary.BigEndian.AppendUint16(b[:], addr.Port())
}
func usable(addr netip.AddrPort, local bool) bool {
	ip := addr.Addr()
	if !ip.Is4() || addr.Port() < 1024 || addr.Port() == 65535 {
		return false
	}
	if local {
		return ip == netip.MustParseAddr("127.0.0.1")
	}
	raw := ip.As4()
	if raw[0] == 0 || raw[0] >= 224 || !ip.IsGlobalUnicast() || ip.IsPrivate() {
		return false
	}
	for _, s := range []string{"100.64.0.0/10", "192.0.0.0/24", "192.0.2.0/24", "198.18.0.0/15", "198.51.100.0/24", "203.0.113.0/24"} {
		if netip.MustParsePrefix(s).Contains(ip) {
			return false
		}
	}
	return true
}
func normalized(s string) string {
	if len(s) > 90 {
		return ""
	}
	return strings.NewReplacer("-", "", " ", "", "O", "0", "I", "1", "L", "1").Replace(strings.ToUpper(strings.TrimSpace(s)))
}
func renderCode(prefix string, b []byte) string {
	raw := prefix + alphabet.EncodeToString(b)
	parts := []string{}
	for len(raw) > 5 {
		parts = append(parts, raw[:5])
		raw = raw[5:]
	}
	return strings.Join(append(parts, raw), "-")
}
func (i invitation) code() string {
	data := append(endpoint(i.address), i.secret[:]...)
	return renderCode(roomPrefix, append(data, byte(crc32.ChecksumIEEE(data))))
}
func decode(s, prefix string, size int, local bool) (netip.AddrPort, []byte, error) {
	raw := normalized(s)
	if len(raw) != len(prefix)+alphabet.EncodedLen(size) || !strings.HasPrefix(raw, prefix) {
		return netip.AddrPort{}, nil, errCode
	}
	data, e := alphabet.DecodeString(raw[len(prefix):])
	if e != nil || len(data) != size || alphabet.EncodeToString(data) != raw[len(prefix):] {
		return netip.AddrPort{}, nil, errCode
	}
	a := netip.AddrPortFrom(netip.AddrFrom4([4]byte(data[:4])), binary.BigEndian.Uint16(data[4:6]))
	if !usable(a, local) {
		return netip.AddrPort{}, nil, errCode
	}
	return a, data, nil
}
func parseRoom(s string, local bool) (invitation, error) {
	addr, data, e := decode(s, roomPrefix, 23, local)
	if e != nil || byte(crc32.ChecksumIEEE(data[:22])) != data[22] {
		return invitation{}, errCode
	}
	i := invitation{address: addr, secret: [16]byte(data[6:22])}
	if i.pin() < 100000 || i.pin() > 999999 {
		return invitation{}, errCode
	}
	return i, nil
}
func (i invitation) reply(addr netip.AddrPort) string {
	b := endpoint(addr)
	m := hmac.New(sha256.New, i.secret[:])
	m.Write([]byte("bbaebius direct reply 3"))
	m.Write(b)
	return renderCode(replyPrefix, append(b, m.Sum(nil)[:12]...))
}
func (i invitation) parseReply(s string, local bool) (netip.AddrPort, error) {
	addr, _, e := decode(s, replyPrefix, 18, local)
	if e != nil || !hmac.Equal([]byte(normalized(i.reply(addr))), []byte(normalized(s))) {
		return netip.AddrPort{}, errCode
	}
	return addr, nil
}

// Every member with the complete private invitation can join. Derive
// scoped TLS identities from that room key, never from a PIN alone. We
// trust exactly the peer role's leaf, not the OS roots or other rooms.
func (i invitation) identity(role string) (tls.Certificate, *x509.Certificate, error) {
	seed, e := hkdf.Key(sha256.New, i.secret[:], nil, "BBAEBIUS/MP53/"+role, ed25519.SeedSize)
	if e != nil {
		return tls.Certificate{}, nil, e
	}
	privateKey := ed25519.NewKeyFromSeed(seed)
	leaf := &x509.Certificate{
		SerialNumber: big.NewInt(1), DNSNames: []string{role + ".bbaebius.invalid"},
		NotBefore: time.Date(2020, 1, 1, 0, 0, 0, 0, time.UTC), NotAfter: time.Date(2100, 1, 1, 0, 0, 0, 0, time.UTC),
		BasicConstraintsValid: true, KeyUsage: x509.KeyUsageDigitalSignature,
		ExtKeyUsage: []x509.ExtKeyUsage{x509.ExtKeyUsageServerAuth, x509.ExtKeyUsageClientAuth},
	}
	der, e := x509.CreateCertificate(rand.Reader, leaf, leaf, privateKey.Public(), privateKey)
	if e != nil {
		return tls.Certificate{}, nil, e
	}
	cert, e := x509.ParseCertificate(der)
	if e != nil {
		return tls.Certificate{}, nil, e
	}
	return tls.Certificate{Certificate: [][]byte{der}, PrivateKey: privateKey, Leaf: cert}, cert, nil
}
func (i invitation) security(host bool) (*tls.Config, error) {
	own, peer := "guest", "host"
	if host {
		own, peer = peer, own
	}
	ownCert, _, e := i.identity(own)
	if e != nil {
		return nil, e
	}
	_, peerCert, e := i.identity(peer)
	if e != nil {
		return nil, e
	}
	roots := x509.NewCertPool()
	roots.AddCert(peerCert)
	cfg := &tls.Config{MinVersion: tls.VersionTLS13, Certificates: []tls.Certificate{ownCert},
		NextProtos: []string{"bbaebius-3"}, SessionTicketsDisabled: true,
		VerifyConnection: func(c tls.ConnectionState) error {
			if len(c.PeerCertificates) != 1 || !peerCert.Equal(c.PeerCertificates[0]) {
				return errCode
			}
			return nil
		}}
	if host {
		cfg.ClientAuth = tls.RequireAndVerifyClientCert
		cfg.ClientCAs = roots
	} else {
		cfg.RootCAs = roots
		cfg.ServerName = "host.bbaebius.invalid"
	}
	return cfg, nil
}

func localAddress(port int) *net.TCPAddr { return &net.TCPAddr{IP: net.IPv4(127, 0, 0, 1), Port: port} }
