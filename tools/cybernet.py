#!/usr/bin/env python3
"""Explicit, one-shot public MAC transport. No polling, ACK or retries."""
import argparse
import base64
import json
import os
import re
import subprocess
import sys
import time
import urllib.request

from cybernet_monitor import records, MAX_JSON

URL = "https://api.github.com/repos/vincentteuben/Radio/contents/cyberspace/mac-channel1.json"
STATION = "./build/cybernet_station"


def decode_json(raw):
    def unique(pairs):
        result = {}
        for key, value in pairs:
            if key in result:
                raise ValueError("duplicate JSON key")
            result[key] = value
        return result

    return json.loads(raw, object_pairs_hook=unique)


class Github:
    def __init__(self, token=None):
        self.token = token

    def request(self, method, url, body=None):
        headers = {"Accept": "application/vnd.github+json",
                   "X-GitHub-Api-Version": "2022-11-28",
                   "User-Agent": "Radio-explicit-MAC"}
        if self.token:
            headers["Authorization"] = "Bearer " + self.token
        if body is not None:
            headers["Content-Type"] = "application/json"
        request = urllib.request.Request(url, data=body, headers=headers, method=method)
        # No redirect following: never forward credentials to a different host.
        class NoRedirect(urllib.request.HTTPRedirectHandler):
            def redirect_request(self, *args, **kwargs):
                return None

        with urllib.request.build_opener(NoRedirect()).open(request, timeout=15) as reply:
            raw = reply.read(131073)
            if len(raw) > 131072:
                raise ValueError("oversized API response")
            return decode_json(raw)

    def read(self):
        obj = self.request("GET", URL + "?ref=main")
        sha = obj["sha"]
        if not re.fullmatch(r"[0-9a-f]{40}", sha) or obj["encoding"] != "base64":
            raise ValueError("invalid GitHub file response")
        raw = base64.b64decode("".join(obj["content"].split()), validate=True)
        if len(raw) > MAX_JSON:
            raise ValueError("oversized channel")
        channel = decode_json(raw)
        list(records(channel, 2))
        return sha, channel

    def write(self, sha, channel):
        if not self.token:
            raise ValueError("RADIO_GITHUB_TOKEN required for TX")
        body = {"message": "RADIO: explicit MAC frame",
                "content": base64.b64encode(
                    (json.dumps(channel, indent=2) + "\n").encode()).decode(),
                "sha": sha, "branch": "main"}
        result = self.request("PUT", URL, json.dumps(body).encode())
        commit = result["commit"]["sha"]
        if not re.fullmatch(r"[0-9a-f]{40}", commit):
            raise ValueError("unconfirmed write; inspect log before another TX")
        return commit


def address(value):
    if not re.fullmatch(r"[0-9a-fA-F]{16}", value):
        raise argparse.ArgumentTypeError("expected 16 hex digits")
    return value.upper()


def encode(station, source, destination, payload):
    if source == "FFFFFFFFFFFFFFFF":
        raise ValueError("invalid source")
    if not re.fullmatch(r"(?:[0-9a-fA-F]{2}){0,255}", payload):
        raise ValueError("expected 0..255 bytes of hex")
    wire = subprocess.run([station, "encode", source, destination, payload],
                          check=True, capture_output=True, timeout=5).stdout
    if not 1 <= len(wire) <= 550:
        raise ValueError("invalid native wire length")
    return wire


def transmit(host, wire, clock=time.time):
    sha, channel = host.read()
    history = list(records(channel, 2))
    if len(history) >= channel["max_transmissions"]:
        raise ValueError("channel full")
    stamp = int(clock())
    if stamp <= 0 or (history and stamp < history[-1][1] + 8 * len(history[-1][2])):
        raise ValueError("airtime reserved or clock reversed")
    sequence = len(history) + 1
    channel = dict(channel, transmissions=channel["transmissions"] + [
        {"sequence": sequence, "unix_seconds": stamp, "frame_hex": wire.hex().upper()}])
    list(records(channel, 2))
    return sequence, host.write(sha, channel)


def receive(host, station, own, after):
    _, channel = host.read()
    history = list(records(channel, 2))
    if not 0 <= after <= len(history):
        raise ValueError("invalid cursor / channel shrank")
    # Explicit cursor makes cold restart policy a caller decision.
    for sequence, _, wire in history[after:]:
        result = subprocess.run([station, "receive", own], input=wire,
                                capture_output=True, timeout=5)
        if result.returncode == 0:
            return sequence, result.stdout.decode("ascii").strip()
        if result.returncode not in (2, 3):
            raise ValueError("native station failure")
    return len(history), "NO DATA"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--station", default=STATION)
    commands = parser.add_subparsers(dest="command", required=True)
    tx = commands.add_parser("tx")
    tx.add_argument("--source", type=address, required=True)
    tx.add_argument("--destination", type=address, required=True)
    tx.add_argument("--hex", required=True, help="deliberately public test payload")
    tx.add_argument("--confirm-public", action="store_true", required=True)
    rx = commands.add_parser("rx")
    rx.add_argument("--own", type=address, required=True)
    rx.add_argument("--after", type=int, required=True)
    args = parser.parse_args()
    host = Github(os.environ.get("RADIO_GITHUB_TOKEN"))
    try:
        if args.command == "tx":
            if not host.token:
                raise ValueError("RADIO_GITHUB_TOKEN required for TX")
            wire = encode(args.station, args.source, args.destination, args.hex)
            sequence, commit = transmit(host, wire)
            print(f"TX CONFIRMED sequence={sequence} commit={commit}; RX NOT VERIFIED")
        else:
            if args.own == "FFFFFFFFFFFFFFFF":
                raise ValueError("invalid own address")
            cursor, message = receive(host, args.station, args.own, args.after)
            print(f"{message} CURSOR={cursor}")
        return 0
    except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError) as error:
        print(f"ERROR: {error}; no retry. Inspect channel if write outcome is uncertain.",
              file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
