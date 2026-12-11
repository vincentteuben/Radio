# RADIO

A tiny local byte radio transport experiment for the PocketOS / ATUM ecosystem.

## Boot

```text
Boot github.com/vincentteuben/Radio
```

See [llms.txt](llms.txt) for the launch contract and [boot.html](boot.html) for the canonical dependency-free radio.

## Acceptance

Open two independent chats in the same compatible host. Boot the radio in each, power both on, send hex 41 from one and hex 42 from the other. Each must receive the opposite byte. If either does not, cross-chat delivery has not been demonstrated.

## Scope

- Local BroadcastChannel only, fixed test channel, manual one-byte transmission (00–FF).
- TX counts successful local post operations, not delivery acknowledgments. RX counts actual received valid bytes.
- No network, server, persistent storage, user/chat data, or model automation. Use test bytes only.
- Same-origin/storage-partition and lifecycle restrictions apply. Do not circumvent host restrictions.
- JavaScript transport probe only. No WASM module or changes to ATUM, RAITH or PocketOS contracts yet.

Observed before this release: local loopback and bidirectional communication between two previews in one native iPad ChatGPT conversation. This canonical launcher and cross-chat delivery still require on-device acceptance.
