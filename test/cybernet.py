#!/usr/bin/env python3
"""Offline transport acceptance. No network or credentials."""
import copy
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from cybernet import encode, transmit, receive, decode_json

STATION = "./build/cybernet_station"
ZERO = "0000000000000000"
ONE = "0000000000000001"
TWO = "0000000000000002"
ALL = "FFFFFFFFFFFFFFFF"
HELLO = "48656C6C6F20576F726C6421"


class Host:
    def __init__(self):
        self.channel = dict(version=2, bitrate_bps=1, max_transmissions=8,
                            transmissions=[])
        self.reads = self.writes = 0
        self.conflict = False

    def read(self):
        self.reads += 1
        return "old-sha", copy.deepcopy(self.channel)

    def write(self, sha, channel):
        self.writes += 1
        assert sha == "old-sha"
        if self.conflict:
            raise OSError("CAS conflict")
        self.channel = copy.deepcopy(channel)
        return "new-sha"


class Acceptance(unittest.TestCase):
    def test_reference_and_exchange(self):
        host = Host()
        wire = encode(STATION, ZERO, ALL, HELLO)
        self.assertEqual(wire.hex().upper(),
                         "7E0000000000000000FFFFFFFFFFFFFFFF0C" + HELLO + "E4D57E")
        self.assertEqual(transmit(host, wire, lambda: 1000), (1, "new-sha"))
        self.assertEqual(host.reads, 1)
        self.assertEqual(host.writes, 1)
        self.assertEqual(receive(host, STATION, ZERO, 0), (1, "SOURCE=" + ZERO +
                         " DEST=" + ALL + " PAYLOAD=" + HELLO))
        self.assertEqual(receive(host, STATION, ONE, 0)[0], 1)
        reply = encode(STATION, ONE, ZERO, "7E7D00FF")
        with self.assertRaises(ValueError):
            transmit(host, reply, lambda: 1263)
        self.assertEqual(host.writes, 1)
        transmit(host, reply, lambda: 1264)
        self.assertEqual(receive(host, STATION, ZERO, 1)[1],
                         "SOURCE=" + ONE + " DEST=" + ZERO + " PAYLOAD=7E7D00FF")
        self.assertEqual(receive(host, STATION, TWO, 1), (2, "NO DATA"))
        self.assertEqual(receive(host, STATION, ZERO, 2), (2, "NO DATA"))
        self.assertEqual(receive(host, STATION, ZERO, 1)[0], 2)  # restart / replay
        self.assertEqual(host.writes, 2)

    def test_conflict_and_full(self):
        host = Host()
        wire = encode(STATION, ZERO, ALL, "")
        host.conflict = True
        with self.assertRaises(OSError):
            transmit(host, wire, lambda: 1)
        self.assertEqual((host.reads, host.writes), (1, 1))
        self.assertEqual(host.channel["transmissions"], [])
        host.conflict = False
        for i in range(8):
            transmit(host, wire, lambda: 10000 + 10000 * i)
        with self.assertRaises(ValueError):
            transmit(host, wire, lambda: 100000)
        self.assertEqual(host.writes, 9)
        with self.assertRaises(ValueError):
            receive(host, STATION, ZERO, 9)

    def test_corruption_and_schema(self):
        host = Host()
        wire = bytearray(encode(STATION, ONE, ZERO, "AB"))
        wire[-2] ^= 1
        transmit(host, wire, lambda: 1000)
        self.assertEqual(receive(host, STATION, ZERO, 0), (1, "NO DATA"))
        self.assertEqual(host.writes, 1)
        with self.assertRaises(ValueError):
            decode_json('{"version":2,"version":1}')
        for count in (0, 1, 255):
            payload = "7E" * count
            wire = encode(STATION, ZERO, ALL, payload)
            other = Host()
            transmit(other, wire, lambda: 1000)
            self.assertTrue(receive(other, STATION, ONE, 0)[1].endswith("PAYLOAD=" + payload))


if __name__ == "__main__":
    unittest.main()
