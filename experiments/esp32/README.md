# ESP32-S3 playground — FIRST RF FRAME

Status: candidate only; no physical RF acceptance recorded.

The first challenge uses the existing Radio v0.2 codec in src/frame.h.
ESP-NOW is a temporary standards-based vendor transport for a single
33-byte Radio datagram. This is not a bare-metal or IDF-free RF driver,
a production radio.h adapter, or a full MAC/ACK port. ESP-NOW provides
additional PHY/MAC bytes outside the Radio frame; they are not measured here.

## Two boards, one deliberate transmission

Use two owned ESP32-S3 Super Mini boards in a controlled local RF setup
with a clear/legal operating channel. The fixed Wi-Fi channel is 1.
No Internet connection, public Cybernet, GitHub channel write, automatic
retries, or application TX on boot. A lowercase t permits one explicit
application TX attempt per boot; leave all other boards in receive mode.

The PlatformIO configuration uses the generic S3 DevKitC board profile
and USB CDC; confirm the actual board's flash size and USB wiring first.
For a 4 MB board set board_upload.flash_size = 4MB and
board_build.partitions = default.csv in platformio.ini before building.
Do not assume all Super Mini clones have the same flash configuration.

From the repository root:

    cd experiments/esp32
    pio run
    pio run -t upload --upload-port /dev/ttyACM0
    pio run -t upload --upload-port /dev/ttyACM1

Use the actual USB device names. Open a terminal on each board:

    pio device monitor -p /dev/ttyACM0
    pio device monitor -p /dev/ttyACM1

Wait for READY on both. In the first terminal only, type lowercase t.
Capture the second board's raw RX line in receiver.txt (do not copy the
sender TX line). The receiver also prints the production codec result.
Use a fresh capture per attempt. Keep the two boards' USB identities
and serial logs as evidence.

    python3 judge.py --self-test
    python3 judge.py receiver.txt

The independent Python judge recomputes CRC using binascii and compares
the entire golden frame from FRAME.md. A PASS on a synthetic fixture is
not proof of physical RF.

## Expected wire, not a capture

    7E 00 00 00 00 00 00 00 00 FF FF FF FF FF FF FF FF 0C
    48 65 6C 6C 6F 20 57 6F 72 6C 64 21 E4 D5 7E

33 bytes / 264 Radio bits, CRC E4D5. Station Zero, broadcast destination,
12-byte Hello World! payload. One RF datagram, not a 1-baud physical link.

## Acceptance

- Host judge: self-test checks the reference, all 264 single-bit mutations,
  truncation and surplus; fixture CLI must reject duplicate records.
- Build: PlatformIO compile is required.
- Hardware: two independent devices, one manual TX, captured RX record,
  matching production decoder and independent judge.
- No QSL or physical winner until the hardware evidence exists.
- No changes to main, the public ether, or production Radio contracts.
