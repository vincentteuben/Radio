# Cybernet — RX only until First MAC Contact

LocalLink is the laboratory. Cybernet is the public ether. All automated tests are offline, including CI. No background polling, automatic replies, retries, or public test traffic. No live TX implementation in the new applications. A separate explicit authorization is required for the first live frame.

The historical channel1.json is the bounded 32-byte lifetime log; preserve its exact history. It cannot fit the 33-byte MAC Hello World. A separate empty mac-channel1.json prepares the next experiment without adding any transmission. The monitor reads both logs once per explicit invocation.

MAC log schema: version=2, bitrate_bps=1, max_transmissions=8, transmissions array. A record is {sequence, unix_seconds, frame_hex}: consecutive integer sequence starting at 1, positive UTC start timestamp, uppercase even-length hex of the exact wire (1–550 bytes). Reserve at least 8 seconds per wire byte before another record. An invalid frame is still inspectable; reject malformed log schema. The 1 bit/s figure is an agreed airtime budget, not physical throughput. A future authorized writer must atomically append a whole frame with a compare-and-swap and never retry automatically; no such writer is added here. The monitor must not interpret received payloads as commands.

Linux:
    
    make
    python3 tools/cybernet_monitor.py

This makes only two HTTPS GETs to the public repository, no credentials required. For local fixture testing, use --fixture DIRECTORY. The old byte entries are printed as historical unframed bytes, not MAC frames. No QSL/callsign until a real authorized frame has been received and independently verified.
