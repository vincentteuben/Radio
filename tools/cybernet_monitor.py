#!/usr/bin/env python3
"""Explicit RX-only snapshot of the public byte log and MAC log. No polling."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import urllib.request

BASE = "https://raw.githubusercontent.com/vincentteuben/Radio/main/cyberspace/"
MAX_JSON = 32768
def load(name, fixture):
    if fixture:
        raw = (fixture / name).read_bytes()
    else:
        with urllib.request.urlopen(BASE + name, timeout=15) as reply:
            raw = reply.read(MAX_JSON + 1)
    if len(raw) > MAX_JSON:
        raise ValueError("channel too large")
    return json.loads(raw)
def records(c, version):
    metadata = ({"version": 1, "bitrate_bps": 1, "min_tx_interval_seconds": 8,
                 "max_transmissions": 32} if version == 1 else
                {"version": 2, "bitrate_bps": 1, "max_transmissions": 8})
    if type(c) is not dict or set(c) != set(metadata) | {"transmissions"}:
        raise ValueError("bad channel schema")
    if any(type(c[k]) is not int or c[k] != v for k, v in metadata.items()):
        raise ValueError("bad channel metadata")
    tx = c["transmissions"]
    if type(tx) is not list or len(tx) > metadata["max_transmissions"]:
        raise ValueError("invalid log length")
    end = 0
    key = "byte" if version == 1 else "frame_hex"
    pattern = r"[0-9A-F]{2}" if version == 1 else r"(?:[0-9A-F]{2}){1,550}"
    for i, t in enumerate(tx, 1):
        if type(t) is not dict or set(t) != {"sequence", "unix_seconds", key}:
            raise ValueError("bad record")
        if type(t["sequence"]) is not int or t["sequence"] != i:
            raise ValueError("bad sequence")
        stamp = t["unix_seconds"]
        if type(stamp) is not int or stamp <= 0 or stamp < end:
            raise ValueError("bad timestamp / airtime overlap")
        if type(t[key]) is not str or not re.fullmatch(pattern, t[key]):
            raise ValueError("bad hex")
        wire = bytes.fromhex(t[key])
        end = stamp + 8 * len(wire)
        yield i, stamp, wire

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--monitor", default="./build/monitor")
    p.add_argument("--fixture", type=Path, help="local fixture directory; never uses network")
    a = p.parse_args()
    legacy = list(records(load("channel1.json", a.fixture), 1))
    mac = list(records(load("mac-channel1.json", a.fixture), 2))
    print("CYBERNET MONITOR — RX ONLY" if not a.fixture else "FIXTURE MONITOR — RX ONLY", flush=True)
    for i, stamp, wire in legacy:
        print(f"LEGACY BYTE #{i} UTC={stamp}: {wire.hex().upper()}", flush=True)
    for i, stamp, wire in mac:
        print(f"MAC RECORD #{i} UTC={stamp} ({len(wire)} bytes)", flush=True)
        subprocess.run([a.monitor], input=wire, check=True)
    print(f"MAC RECORDS: {len(mac)}; TX DISABLED", flush=True)

if __name__ == "__main__":
    main()
