package main

import (
	"bytes"
	"crypto/hmac"
	"crypto/rand"
	"crypto/sha256"
	"encoding/binary"
	"net"
	"net/netip"
	"time"
)

// Some gateways do not hairpin traffic back into the LAN. Only answer
// someone who already has the encrypted invitation. Neither message carries
// a room number, password, internal address, player name or list of rooms.
const lanPort = 27818
const beaconSize = 39

func localSource(a netip.AddrPort) bool {
	ip := a.Addr().Unmap()
	return ip.Is4() && (ip.IsPrivate() || ip.IsLoopback()) && a.Port() >= 1024
}
func (i invitation) beacon(kind byte, nonce []byte, port uint16) []byte {
	p := []byte{'B', 'B', '3', 'L', kind}
	p = append(p, nonce...)
	p = binary.BigEndian.AppendUint16(p, port)
	m := hmac.New(sha256.New, i.secret[:])
	m.Write(p)
	return append(p, m.Sum(nil)[:16]...)
}
func (i invitation) listenLocal(localPort uint16) *net.UDPConn {
	s, e := net.ListenUDP("udp4", &net.UDPAddr{Port: lanPort})
	if e != nil {
		return nil
	}
	go func() {
		var buf [beaconSize + 1]byte
		for {
			n, src, e := s.ReadFromUDPAddrPort(buf[:])
			if e != nil {
				return
			}
			if n != beaconSize || !localSource(src) || !hmac.Equal(buf[:n], i.beacon(1, buf[5:21], 0)) {
				continue
			}
			_, _ = s.WriteToUDPAddrPort(i.beacon(2, buf[5:21], localPort), src)
		}
	}()
	return s
}
func (i invitation) localPeer(broadcast bool) *net.UDPAddr {
	s, e := net.ListenUDP("udp4", nil)
	if e != nil {
		return nil
	}
	defer s.Close()
	var nonce [16]byte
	if _, e = rand.Read(nonce[:]); e != nil {
		return nil
	}
	ping := i.beacon(1, nonce[:], 0)
	probe := func(ip net.IP, wait time.Duration) *net.UDPAddr {
		if _, e = s.WriteToUDP(ping, &net.UDPAddr{IP: ip, Port: lanPort}); e != nil {
			return nil
		}
		if e = s.SetReadDeadline(time.Now().Add(wait)); e != nil {
			return nil
		}
		var buf [beaconSize + 1]byte
		for {
			n, src, e := s.ReadFromUDPAddrPort(buf[:])
			if e != nil {
				return nil
			}
			if n != beaconSize || !localSource(src) || src.Port() != lanPort || !bytes.Equal(buf[5:21], nonce[:]) {
				continue
			}
			port := binary.BigEndian.Uint16(buf[21:23])
			if port < 1024 || !hmac.Equal(buf[:n], i.beacon(2, nonce[:], port)) {
				continue
			}
			return net.UDPAddrFromAddrPort(netip.AddrPortFrom(src.Addr().Unmap(), port))
		}
	}
	if peer := probe(net.IPv4(127, 0, 0, 1), 55*time.Millisecond); peer != nil {
		return peer
	}
	if broadcast {
		return probe(net.IPv4bcast, 280*time.Millisecond)
	}
	return nil
}
