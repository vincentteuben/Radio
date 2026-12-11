# Cyberspace Frame v0.1

A transport-independent experimental wire format above the unchanged radio.h byte contract.

## Body (before escaping)

| Offset | Bytes | Field |
|---|---:|---|
| 0 | 8 | Destination EUID |
| 8 | 8 | Source EUID |
| 16 | 1 | Payload length N, 0–255 |
| 17 | N | Opaque payload |

EUID octets are transmitted in displayed order, not as host-endian integers. All-FF destination denotes broadcast. Addresses are identifiers, not authentication. The decoder returns all valid frames; application-level destination filtering is separate. The header is 17 bytes; the unescaped body is 17–272 bytes.

## Wire framing

A frame starts and ends with 7E. In the body, encode 7E as 7D 5E and 7D as 7D 5D; all other octets pass unchanged. No raw 7E can appear within an encoded body. Every delimiter resets the decoder and can start the next frame. Ignore data before the first delimiter, empty delimited segments, invalid escapes, oversize bodies, and bodies whose actual length differs from the declared length. After a malformed segment, recover at the next delimiter. Maximum wire size is 546 bytes (conservative bound).

Broadcast example, source 13:37:F7:4A:49:AF:75:4D:

    7E FF FF FF FF FF FF FF FF 13 37 F7 4A 49 AF 75 4D 0C
    48 65 6C 6C 6F 20 57 6F 72 6C 64 21 7E

31 wire bytes, 248 seconds at a nominal 1 bit/s. No checksum, authentication, retries, routing or fragmentation in v0.1. Structural validation is not integrity validation; bit errors may yield valid-looking frames. Simultaneous senders may interleave bytes; use one transmitter at a time for this POC. A failed send can leave a partial frame. A later delimiter re-synchronizes the parser, not a guarantee of delivery. The receiver consumes one byte per receive call; false can mean partial frame or no data. No automatic retries.

## Responsible operation

Use only authorized transports. Do not treat the payload limit as permission to transmit continuously. Preserve provider limits and privacy; no automatic execution of payloads. Test locally first. The historical GitHub channel is not a frame transport and remains unchanged. This implementation is tested on the NULL backend only.

Run: sh test/frame.sh

See test/frame-result.txt for native two-process test output and the actual local channel bytes.
