# Cybernet — explicit live MAC acceptance

LocalLink is the laboratory. Cybernet is the public GitHub-backed ether.
All automated tests, including CI, remain offline. The historical byte log
and existing MAC records are preserved. No background polling, automatic
replies or retries. Never interpret received payloads as commands.

## Native station (Linux, C++17 and Python 3)

    make
    python3 tools/cybernet.py rx --own 0000000000000001 --after 0

RX makes one explicit GitHub read, validates the log, and feeds individual
wire records to the production C++ MAC. It reports the first addressed
ordinary data frame and its cursor, or NO DATA with the current tail.
An invalid frame or ACK extension is not delivered; no automatic reply.
Use the returned cursor on the next invocation. Save it externally to
resume after restart; replay from zero is deliberate. RX includes own echo.

For an explicitly authorized test, set RADIO_GITHUB_TOKEN in the environment
(a token limited to this repository with Contents write access). Do not
put credentials in commands, source, logs, or transmitted data.

    python3 tools/cybernet.py tx --source 0000000000000000 --destination FFFFFFFFFFFFFFFF --hex 48656C6C6F21 --confirm-public

TX uses the real C++ Mac::broadcast or Mac::unicast (ACK disabled) to collect
one complete wire frame. It makes one fresh read and at most one CAS PUT
to the fixed MAC channel on main. A confirmed commit is TX evidence, not
proof of another receiver. A failed or uncertain write is never retried
automatically; inspect the log before any further deliberate test.
The source is a test EUID, not an authenticated identity or callsign.

## Channel

MAC log schema: version=2, bitrate_bps=1, max_transmissions=8, transmissions
array. Each record is {sequence, unix_seconds, frame_hex}: consecutive
sequence from 1, positive UTC start timestamp, uppercase even-length hex
of the wire (1–550 bytes). Reserve at least 8 seconds per wire byte before
the next record. This is a cooperative airtime budget, not physical RF
throughput. The public log already contains Station Zero's Hello World!.
Never truncate, overwrite earlier records or bypass capacity.

The C++ station accepts ordinary v0.2 frames only. Synchronous local ACK
uses a one-second timeout and is intentionally not exposed on this medium.
Public ACK, autonomous traffic, mesh, physical RF and ATUM integration are
separate acceptance milestones. The local MAC API and byte-level contract
are unchanged. Test EUIDs do not confer authentication.

## Offline acceptance

    make test

The test suite uses a fake host, the native MAC station and an independent
reference wire. It checks TX/RX, unicast filtering, echo, escaped payload,
explicit restart cursor, corrupt frames, airtime, full log and failed CAS
without retry. It does not publish to the live channel. The monitor is a
separate manually invoked RX-only snapshot of both historical logs.

## Deliberate live acceptance

The following manually invoked monitor performs a public read, not a local test:

    python3 tools/cybernet_monitor.py

For live acceptance: first receive the existing Station Zero record from
an independent native station. Then, only on explicit authorization,
publish a single ordinary test frame and have a second independent station
receive it and record the commit, wire and cursor. Do not equate fixture
tests, a GitHub commit or an in-process echo with independent reception.
