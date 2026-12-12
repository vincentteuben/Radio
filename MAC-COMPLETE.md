# MAC COMPLETE — offline acceptance

Wire format v0.2 is unchanged. The portable MAC service binds a source EUID,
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

No public channel reads or writes are needed. No live TX, callsign, QSL,
routing, mesh, real RF arbitration, or automatic ACK/retry is authorized.
