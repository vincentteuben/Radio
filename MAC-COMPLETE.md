# MAC COMPLETE — offline acceptance

Ordinary v0.2 wire bytes are unchanged; local-only ACK extension is documented in FRAME.md. The portable MAC service binds a source EUID,
transmits addressed frames and only delivers valid local unicast or broadcast.
Raw receive echo includes the sender; MAC broadcast echo is delivered to the
sender too. Unicast to a different address is never delivered by the service.
The frame codec and raw monitor remain independently implemented.

## LocalLink

The original single-TX CLI remains available. The reusable multi-TX hub in
tools/localbus.py uses independent Linux stdin/stdout pipes for each station.
TX streams are assembled into complete frames and serialized in hub arrival
order; every station and the independent RX-only monitor see all wire bytes.
Finite station processes close TX when their plan ends and continue receiving
until the hub closes RX. This is a local frame arbitration model, not an RF
carrier-sense or timing simulation. Forced collisions byte-interleave two
escaped frame bodies and exercise rejection and delimiter recovery. There are
no automatic retries. NULL remains a separate local file-backed byte target;
its writers must be externally serialized at frame level.

## Evidence

Run `make test` on Linux. It executes the existing byte, frame, broadcast,
CRC corruption and independent monitor tests plus the new NULL MAC and
multi-process LocalLink acceptance, including all 256 payload lengths,
controlled collision and 100000 frames. The new tests compare the independent
sniffer's raw wire, CRC status and every station delivery with a Python
binascii CRC oracle. GitHub Actions logs provide reproducible evidence for
the exact commit; this document is a test plan, not a claim of passing.

No public channel reads or writes are needed. This offline suite authorizes no live TX. See LIVE.md for explicit public data-frame operations. No routing, mesh, real RF arbitration or automatic public ACK/retry.

## Public MAC API

```cpp
Mac( uint64_t own );
bool unicast( uint64_t destination, const uint8_t* data, size_t length, bool ack = false );
bool broadcast( const uint8_t* data, size_t length );
bool receive( Frame& out );
```

With ack=false, success means local byte TX accepted. With ack=true, success
requires a CRC-valid ACK from the exact peer to this station for the current
sequence within 1000 ms after TX. No retransmission. An ACK confirms MAC
acceptance, not application processing. receive() returns the next addressed
data frame or false on target no-data/EOF; it does not expose ACK frames.
It automatically acknowledges valid local requests. While waiting for ACK,
up to four received data frames are retained; excess frames are dropped
without acknowledgement. Sequence is per instance and not replay-proof
across restarts or wrap. One MAC instance, one calling thread, one outstanding
request; no simultaneous calls. LocalLink RX blocks until a byte or EOF;
NULL RX is nonblocking. Timeout bounds ACK waiting, not a blocking TX.
The public one-shot station (LIVE.md) deliberately does not implement synchronous ACK timing.
