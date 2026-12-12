#!/usr/bin/env python3
"""Offline full-duplex LocalLink hub, with explicit frame arbitration.

Each station has independent binary stdin/stdout pipes and a separate RX report.
All complete TX frames are serialized in hub arrival order. Every station sees
every wire byte, including its own echo. Collision mode is a test-only model.
No network, clock throttling, retransmission or physical RF.
"""
import itertools
import os
import selectors
import subprocess
import tempfile

FLAG = b'\x7e'
MAX_WIRE = 550


def exchange(commands, monitor, collision=False):
    """Run finite stations until all TX pipes close; return reports and raw air."""
    if collision and len(commands) < 2:
        raise ValueError('collision requires two stations')
    processes = []
    air = bytearray()
    first = {}
    pending = []
    collided = False
    with tempfile.TemporaryDirectory() as tmp, selectors.DefaultSelector() as sel:
        logs = []
        try:
            for i, command in enumerate(commands):
                log = open(f'{tmp}/{i}.log', 'w+b')
                logs.append(log)
                proc = subprocess.Popen(command, stdin=subprocess.PIPE,
                                        stdout=subprocess.PIPE, stderr=log)
                processes.append(proc)
                sel.register(proc.stdout, selectors.EVENT_READ, i)
            log = open(f'{tmp}/monitor.log', 'w+b')
            logs.append(log)
            sniffer = subprocess.Popen(monitor, stdin=subprocess.PIPE,
                                       stdout=log)
            processes.append(sniffer)
            buffers = [bytearray() for _ in commands]

            def deliver(wire):
                air.extend(wire)
                for proc in processes:
                    proc.stdin.write(wire)
                    proc.stdin.flush()

            def frame(index, wire):
                nonlocal collided
                if not collision or collided:
                    deliver(wire)
                    return
                if index in (0, 1) and index not in first:
                    first[index] = wire
                else:
                    pending.append(wire)
                if len(first) == 2:
                    # Strip outer flags; byte-interleave escaped bodies. No ACK
                    # or retries. Subsequent complete frames restore sync.
                    mixed = bytearray(FLAG)
                    for pair in itertools.zip_longest(first[0][1:-1], first[1][1:-1]):
                        mixed.extend(b for b in pair if b is not None)
                    mixed.extend(FLAG)
                    deliver(mixed)
                    collided = True
                    for item in pending:
                        deliver(item)
                    pending.clear()

            while sel.get_map():
                events = sel.select(timeout=30)
                if not events:
                    raise TimeoutError('LocalLink TX stalled')
                for key, _ in events:
                    i = key.data
                    data = os.read(key.fd, 65536)
                    if not data:
                        sel.unregister(key.fileobj)
                        key.fileobj.close()
                        if buffers[i]:
                            raise ValueError('partial TX frame')
                        continue
                    buf = buffers[i]
                    buf.extend(data)
                    while buf:
                        if buf[0] != 0x7E:
                            raise ValueError('TX must start with flag')
                        end = buf.find(FLAG, 1)
                        if end < 0:
                            if len(buf) >= MAX_WIRE:
                                raise ValueError('TX frame too long')
                            break
                        if end + 1 > MAX_WIRE or end == 1:
                            raise ValueError('invalid TX frame boundary')
                        wire = bytes(buf[:end+1])
                        del buf[:end+1]
                        frame(i, wire)
            if collision and not collided:
                raise ValueError('collision not exercised')
            for proc in processes:
                proc.stdin.close()
            for proc in processes:
                if proc.wait(timeout=30):
                    raise RuntimeError(f'LocalLink process {proc.pid} failed')
            reports = []
            for log in logs:
                log.seek(0)
                reports.append(log.read().decode('utf-8'))
            return bytes(air), reports[:-1], reports[-1], [p.pid for p in processes]
        finally:
            for proc in processes:
                if proc.poll() is None:
                    proc.kill()
                    proc.wait()
                if proc.stdin and not proc.stdin.closed:
                    proc.stdin.close()
                if proc.stdout and not proc.stdout.closed:
                    proc.stdout.close()
            for log in logs:
                log.close()
