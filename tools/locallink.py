#!/usr/bin/env python3
"""Finite local pipe LAN: one TX process, independent RX pipes, no network."""
import argparse
import subprocess
import sys
import tempfile

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--tx", required=True, help="LocalLink executable")
    p.add_argument("--rx", required=True, action="append", help="RX-only executable; repeat")
    a = p.parse_args()
    receivers = []
    sender = None
    with tempfile.TemporaryDirectory() as tmp:
        logs = []
        try:
            for i, exe in enumerate(a.rx):
                log = open(f"{tmp}/{i}.log", "w+b")
                logs.append(log)
                receivers.append(subprocess.Popen([exe], stdin=subprocess.PIPE, stdout=log))
            sender = subprocess.Popen([a.tx], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE)
            # Every station sees the same stream; backpressure instead of dropped bytes.
            while True:
                data = sender.stdout.read1(4096)
                if not data:
                    break
                for rx in receivers:
                    rx.stdin.write(data)
                    rx.stdin.flush()
            sender.stdout.close()
            for rx in receivers:
                rx.stdin.close()
            ok = sender.wait(timeout=10) == 0
            for i, (rx, log) in enumerate(zip(receivers, logs), 1):
                ok = (rx.wait(timeout=10) == 0) and ok
                log.seek(0)
                print(f"LOCALLINK RX {i}", flush=True)
                sys.stdout.buffer.write(log.read())
                sys.stdout.flush()
            return 0 if ok else 1
        finally:
            for proc in ([sender] if sender is not None else []) + receivers:
                if proc.poll() is None:
                    proc.kill()
                    proc.wait()
            for log in logs:
                log.close()

if __name__ == "__main__":
    sys.exit(main())
