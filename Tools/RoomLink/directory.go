package main

import (
	"bytes"
	"context"
	"crypto/aes"
	"crypto/cipher"
	"crypto/rand"
	"encoding/base64"
	"encoding/hex"
	"encoding/json"
	"errors"
	"io"
	"math/big"
	"net/http"
	"time"

	"golang.org/x/crypto/argon2"
)

// The directory accepts only short-lived opaque UDP candidates. Game bytes,
// aliases, selections and player state never enter these messages. A six digit
// invite is meant for a small private match, not long term authentication.
const bookOrigin = "https://bbaebius-rooms-53.workspace-937661.chatgpt.site"
const bookTTL = 35 * time.Second

var errBook = errors.New("directory unavailable")
var errMissing = errors.New("unknown room")
var errOccupied = errors.New("code in use")
var errBusy = errors.New("retry later")

type requestBody struct {
	Room  string `json:"room"`
	Owner string `json:"owner,omitempty"`
	Value string `json:"value,omitempty"`
}
type bookResult struct {
	Version int      `json:"v"`
	Value   string   `json:"value"`
	Pending []string `json:"pending"`
}
type directory struct {
	origin string
	client *http.Client
}

func productionBook() directory {
	return directory{bookOrigin, &http.Client{
		Timeout:       5 * time.Second,
		CheckRedirect: func(_ *http.Request, _ []*http.Request) error { return http.ErrUseLastResponse },
	}}
}
func (d directory) post(ctx context.Context, op string, body requestBody) (bookResult, error) {
	b, _ := json.Marshal(body)
	req, e := http.NewRequestWithContext(ctx, "POST", d.origin+"/v3/"+op, bytes.NewReader(b))
	if e != nil {
		return bookResult{}, errBook
	}
	req.Header.Set("Content-Type", "application/json")
	req.Header.Set("Accept", "application/json")
	req.Header.Set("User-Agent", "BBAEBIUS-RoomLink/3")
	r, e := d.client.Do(req)
	if e != nil {
		return bookResult{}, errBook
	}
	defer r.Body.Close()
	data, e := io.ReadAll(io.LimitReader(r.Body, 4097))
	var v bookResult
	if e != nil || len(data) > 4096 || json.Unmarshal(data, &v) != nil || v.Version != 3 || len(v.Pending) > 32 {
		return bookResult{}, errBook
	}
	switch r.StatusCode {
	case 200:
		return v, nil
	case 404:
		return bookResult{}, errMissing
	case 409:
		return bookResult{}, errOccupied
	case 429:
		return bookResult{}, errBusy
	default:
		return bookResult{}, errBook
	}
}

type listing struct {
	lookup string
	seal   cipher.AEAD
	lease  requestBody
}

func keyFor(number string) (listing, error) {
	if len(number) != 6 || number[0] == '0' {
		return listing{}, errCode
	}
	for _, c := range number {
		if c < '0' || c > '9' {
			return listing{}, errCode
		}
	}
	// Use an independent key for authenticated encryption of the explicit
	// endpoint. The random room/TLS secret is never used as the public lookup.
	material := argon2.IDKey([]byte(number), []byte("BBAEBIUS direct address v3"), 2, 24*1024, 1, 64)
	block, e := aes.NewCipher(material[32:])
	if e != nil {
		return listing{}, e
	}
	sealed, e := cipher.NewGCMWithRandomNonce(block)
	if e != nil {
		return listing{}, e
	}
	id := hex.EncodeToString(material[:32])
	return listing{lookup: id, seal: sealed, lease: requestBody{Room: id}}, nil
}
func (l listing) lock(kind, code string) string {
	return base64.RawURLEncoding.EncodeToString(l.seal.Seal(nil, nil, []byte(normalized(code)), []byte(kind+l.lookup)))
}
func (l listing) unlock(kind, value string) (string, error) {
	if len(value) > 100 {
		return "", errCode
	}
	b, e := base64.RawURLEncoding.DecodeString(value)
	if e != nil {
		return "", errCode
	}
	clear, e := l.seal.Open(nil, nil, b, []byte(kind+l.lookup))
	if e != nil {
		return "", errCode
	}
	return string(clear), nil
}
func (l listing) drop(d directory) {
	ctx, cancel := context.WithTimeout(context.Background(), 2200*time.Millisecond)
	defer cancel()
	_, _ = d.post(ctx, "drop", requestBody{Room: l.lookup, Owner: l.lease.Owner})
}
func (d directory) register(ctx context.Context, i invitation) (listing, string, error) {
	for attempt := 0; attempt < 6; attempt++ {
		n, e := rand.Int(rand.Reader, big.NewInt(900000))
		if e != nil {
			return listing{}, "", e
		}
		number := n.Add(n, big.NewInt(100000)).String()
		l, e := keyFor(number)
		if e != nil {
			return listing{}, "", e
		}
		var token [32]byte
		if _, e = rand.Read(token[:]); e != nil {
			return listing{}, "", e
		}
		l.lease.Owner = hex.EncodeToString(token[:])
		l.lease.Value = l.lock("host", i.code())
		_, e = d.post(ctx, "open", l.lease)
		if e == nil {
			return l, number, nil
		}
		if e == errOccupied {
			continue
		}
		if e == errBook {
			l.drop(d)
		}
		return listing{}, "", e
	}
	return listing{}, "", errBusy
}
func (d directory) find(ctx context.Context, number string, local bool) (listing, invitation, error) {
	l, e := keyFor(number)
	if e != nil {
		return listing{}, invitation{}, e
	}
	v, e := d.post(ctx, "find", l.lease)
	if e != nil {
		return listing{}, invitation{}, e
	}
	raw, e := l.unlock("host", v.Value)
	if e != nil {
		return listing{}, invitation{}, errMissing
	}
	i, e := parseRoom(raw, local)
	return l, i, e
}
func (d directory) announce(ctx context.Context, l listing, reply string) error {
	request := requestBody{Room: l.lookup, Value: l.lock("guest", reply)}
	_, e := d.post(ctx, "knock", request)
	return e
}
