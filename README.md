# RADIO — FIRST CONTACT

**1 baud. Open cyberspace. First Contact.**

A bounded public byte-radio experiment for the PocketOS / ATUM ecosystem. Every transmitted byte is human-readable in the public ether and its Git history.

## Boot

```text
Boot github.com/vincentteuben/Radio
```

See [llms.txt](llms.txt) for exact manual TX/RX semantics and acceptance steps. Inspect the live [public channel](cyberspace/channel1.json).

## Architecture

- [src/radio.h](src/radio.h): byte-level contract.
- [src/radio_github.cpp](src/radio_github.cpp): portable C++ protocol core, requiring a platform-provided GitHub read/CAS/clock adapter. Native REST implementation is not yet included.
- [cyberspace/channel1.json](cyberspace/channel1.json): ordered append-only public byte log, one independent cursor per receiver; local TX echo included.
- [boot.html](boot.html): previous local BroadcastChannel experiment, not the default.

Nominal maximum 1 bit/s: at least eight seconds between recorded bytes. This is not a continuous stream or guaranteed real-time speed. Manual explicit user commands only, no polling, at most 32 lifetime transmissions for this experiment. No automatic retries. Use non-sensitive test bytes only; everything is public. Follow [GitHub REST best practices](https://docs.github.com/en/rest/using-the-rest-api/best-practices-for-using-the-rest-api).

## First Contact

Boot both stations before transmitting. A sends 05, B reads 05 and sends 06 after the required interval, A reads its 05 echo then 06. No automatic response. Both receptions must come from the actual shared log. The empty initial channel is not evidence of contact.

Previous on-device observations: local BroadcastChannel loopback and same-chat previews succeeded; independent Chrome chats and native-to-Chrome delivery failed. This new GitHub connector POC has not yet been accepted. No WASM module or native HTTP adapter yet; no changes to ATUM or RAITH.
