#!/usr/bin/env python3
"""Independent, offline judge of the receiver's raw 33-byte record."""
import argparse
import binascii

GOLDEN = bytes.fromhex(
    "7E 00 00 00 00 00 00 00 00 FF FF FF FF FF FF FF FF 0C "
    "48 65 6C 6C 6F 20 57 6F 72 6C 64 21 E4 D5 7E"
)


def valid(wire):
    if len(wire) != 33 or wire[0] != 0x7E or wire[-1] != 0x7E:
        return False
    body = wire[1:-1]
    if 0x7E in body or 0x7D in body:
        return False
    crc = binascii.crc_hqx(body[:-2], 0xFFFF)
    return (
        body[:8] == bytes(8)
        and body[8:16] == bytes([255]) * 8
        and body[16] == 12
        and body[17:-2] == b"Hello World!"
        and crc == int.from_bytes(body[-2:], "big")
        and wire == GOLDEN
    )


def self_test():
    assert binascii.crc_hqx(b"123456789", 0xFFFF) == 0x29B1
    assert valid(GOLDEN)
    for i in range(len(GOLDEN)):
        for bit in range(8):
            corrupt = bytearray(GOLDEN)
            corrupt[i] ^= 1 << bit
            assert not valid(corrupt), (i, bit)
    assert not valid(GOLDEN[:-1])
    assert not valid(GOLDEN + b"\x00")
    print("SELF-TEST PASS: reference, 264 single-bit mutations, truncation, surplus")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("capture", nargs="?", help="file with receiver RX hex lines")
    args = parser.parse_args()
    if args.self_test:
        self_test()
    if args.capture:
        with open(args.capture, encoding="utf-8") as capture:
            lines = [line.strip() for line in capture if line.startswith("RX ")]
        records = [line[3:] for line in lines if line[3:4] in "0123456789ABCDEF"]
        try:
            ok = len(records) == 1 and valid(bytes.fromhex(records[0]))
        except ValueError:
            ok = False
        print("PASS: exact 33-byte frame" if ok else "FAIL: expected one correct RX record")
        print("Capture provenance and physical RF must be verified by the operator.")
        return 0 if ok else 1
    if not args.self_test:
        parser.error("provide a capture or --self-test")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
