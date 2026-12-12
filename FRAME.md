# Radio MAC v0.2 — 64-bit addresses and CRC

This replaces the experimental v0.1 destination-first, checksum-free local format.
The byte-level radio.h contract is unchanged. No OS, heap allocation or host-endian integer layout is required by the MAC.

| Offset | Bytes | Field |
|---|---:|---|
| 0 | 8 | Source EUID |
| 8 | 8 | Destination EUID |
| 16 | 1 | Payload length N (0–255) |
| 17 | N | Payload |
| 17+N | 2 | CRC16, high byte first |

EUID octets are transmitted in displayed (big-endian) order. All-FF destination is broadcast; all-zero source is Station Zero (not a callsign). Addresses and CRC are not authentication.

CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF, refin/refout false, xorout 0. Check "123456789" -> 0x29B1. Cover source, destination, length and payload, before escaping. CRC is streamed on TX and verified on the bounded decoded body on RX.

Wire: 7E, escaped body, 7E. Encode 7E as 7D 5E and 7D as 7D 5D, including CRC. Ignore noise and empty segments; reject malformed escapes, wrong length, oversize and bad CRC. Recover at the next delimiter. Body 19–274 bytes; maximum wire 550 bytes (conservative). No retries, routing or fragmentation. Use one transmitter at a time until a medium access policy is implemented.

Station Zero Hello World!, reference (33 bytes, 264 seconds at nominal 1 bit/s):
    
    7E 00 00 00 00 00 00 00 00 FF FF FF FF FF FF FF FF 0C
    48 65 6C 6C 6F 20 57 6F 72 6C 64 21 E4 D5 7E

Run make test. The independent monitor deliberately does not link the production decoder and reports raw bytes, addresses, payload, received/calculated CRC and errors. Historical test-result files predate v0.2 and are not evidence of its acceptance.

## Local-only ACK extension

Ordinary data and broadcast wire bytes remain identical to v0.2.
An extended frame has exactly five additional bytes after the payload and
before the CRC: control (01=request, 02=ACK), nonzero 32-bit sequence in
big-endian order. CRC covers the extension. An ACK has zero payload, swaps
source and destination, and repeats the sequence. Broadcast and self-unicast
never request an ACK. Maximum extended body 279 bytes; wire bound 560.
Legacy decoders reject extended frames by length. Public log schema and its
550-byte limit remain unchanged; ACK extension is not authorized there.
