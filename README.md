# RADIO — FIRST CONTACT

**1 baud. Open cyberspace. First Contact.**

A bounded public byte-radio experiment for the PocketOS / ATUM ecosystem. Every transmitted byte is human-readable in the public ether and its Git history.

## Boot

```text
Boot github.com/vincentteuben/Radio
```

See [llms.txt](llms.txt) for the active monitor policy and [LIVE.md](LIVE.md) for deliberate native MAC operations. Inspect the [historical byte log](cyberspace/channel1.json) or [current MAC log](cyberspace/mac-channel1.json).

## Historical byte-radio architecture

- [src/radio.h](src/radio.h): byte-level contract.
- [src/radio_github.cpp](src/radio_github.cpp): portable C++ protocol core, requiring a platform-provided GitHub read/CAS/clock adapter. Native REST implementation is not yet included.
- [cyberspace/channel1.json](cyberspace/channel1.json): ordered append-only public byte log, one independent cursor per receiver; local TX echo included.
- [boot.html](boot.html): previous local BroadcastChannel experiment, not the default.

Nominal maximum 1 bit/s: at least eight seconds between recorded bytes. This is not a continuous stream or guaranteed real-time speed. Manual explicit user commands only, no polling, at most 32 lifetime transmissions for this experiment. No automatic retries. Use non-sensitive test bytes only; everything is public. Follow [GitHub REST best practices](https://docs.github.com/en/rest/using-the-rest-api/best-practices-for-using-the-rest-api).

## Historical First Contact — 11 December 2026

The retired [byte-only procedure](docs/history/first-contact-llm.md) is archived for reference; it is not an active TX procedure. In the original experiment, both stations booted before transmitting. A sends 05, B reads 05 and sends 06 after the required interval, A reads its 05 echo then 06. No automatic response. Both receptions must come from the actual shared log. The empty initial channel is not evidence of contact.

Previous on-device observations: local BroadcastChannel loopback and same-chat previews succeeded; independent Chrome chats and native-to-Chrome delivery failed. The GitHub connector POC achieved First Contact on 11 December 2026: two independent chats exchanged ENQ and ACK, with both bytes verified in the public channel. No WASM module or native HTTP adapter yet; no changes to ATUM or RAITH.

## HELLO WORLD — NULL target

A local Linux C++17 reference backend using a shared append-only binary file as cyberspace. No network or third-party transport. The original radio.h contract is unchanged. Each cooperating process has a private RX cursor initialized at the current tail, including its own TX echo. File locking serializes access; one thread per process, no external truncation, no crash-durability guarantee. The target is intentionally unthrottled for regression tests, not an RF transmitter.

Run locally on Linux with Python 3 and g++:

    python3 test/test.py

See [actual test output](test/result.txt) for the independent station PIDs, each received byte, raw channel hex read from disk, and the measured local exchange time. The test also covers reverse TX, three receivers, repeated bytes, late join and binary values 00/FF. Test data uses a temporary channel; the historical public First Contact channel remains untouched.

HELLO WORLD accepted locally on 11 December 2026. Cross-platform native-to-LLM and physical radio links remain future milestones.

## Historical Cyberspace Frame v0.1

See [the wire specification](FRAME.md), [portable frame layer](src/frame.h), and [native test evidence](test/frame-result.txt). Run `sh test/frame.sh`. The original radio contract and historical public channel are unchanged. Tested only on the local NULL backend.

## Historical First Broadcast — Station Zero

On 11 December 2026, the local NULL-target test transmitted exactly one Cyberspace Frame from EUID 00:00:00:00:00:00:00:00 to FF:FF:FF:FF:FF:FF:FF:FF with the 12-byte payload `Hello World!`. Three independent receiver processes with test EUIDs 1, 2 and 3 each decoded the broadcast once. The test read all 31 bytes back from the local binary channel and verified their exact contents. No real RF or online radio traffic occurred; the original public First Contact channel remains untouched. Zero is a test station identity, not a globally allocated address.

Run `sh test/broadcast.sh`; see [actual test evidence](test/broadcast-result.txt). Neither the byte contract nor the frame format changed.

## Current MAC v0.2 — LocalLink and monitor

See [FRAME.md](FRAME.md) and [LIVE.md](LIVE.md). The sections above describe the earlier experiments; their saved result files are historical. The current source uses source-first addressing and CRC16. Linux: `make test` runs only offline tests. `python3 tools/locallink.py --tx ./build/hello_world --rx ./build/monitor --rx ./build/monitor` connects independent processes with anonymous pipes and explicit fan-out. The initial LocalLink CLI is a finite one-transmitter POC; the newer local MAC suite supports multiple transmitters. Neither is an RF mesh. `python3 tools/cybernet_monitor.py` is a manually invoked RX-only public snapshot. The legacy channel is preserved; the MAC log now contains the first Station Zero broadcast.

## Local MAC service

See [MAC-COMPLETE.md](MAC-COMPLETE.md) for the three-function API, multi-TX LocalLink and local-only optional ACK acceptance. The public monitor remains RX-only; no automatic public replies.

## Explicit live MAC station

See [LIVE.md](LIVE.md). `make` builds a native one-shot MAC station and `tools/cybernet.py` supplies the GitHub transport. RX is explicit and TX requires deliberate confirmation plus repository-scoped credentials. Ordinary data frames only; ACK timing, RF and ATUM integration remain separate milestones. CI never uses the public channel.
