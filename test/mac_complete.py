#!/usr/bin/env python3
"""Independent byte oracle, actual Linux station processes, no public I/O."""
import binascii
from collections import Counter
import itertools
from pathlib import Path
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from localbus import exchange


def address(n):
    return b'\xff'*8 if n == 255 else n.to_bytes(8, 'big')


def payload(seq, mode='f'):
    return bytes(range(seq % 256)) if mode == 's' else seq.to_bytes(4, 'big') + b'\x7d\x7e'


def wire(src, dst, data):
    body = address(src) + address(dst) + bytes([len(data)]) + data
    body += binascii.crc_hqx(body, 0xffff).to_bytes(2, 'big')
    return b'\x7e' + body.replace(b'\x7d', b'\x7d\x5d').replace(b'\x7e', b'\x7d\x5e') + b'\x7e'


def report(src, dst, data):
    return 'RX ' + address(src).hex().upper() + ' ' + address(dst).hex().upper() + ' ' + data.hex().upper()


def plan_commands(plans):
    commands, expected = [], []
    for src, groups in plans.items():
        cmd = ['./build/mac_station', str(src)]
        seq = 0
        for dst, count, mode in groups:
            cmd.extend((str(dst), str(count), mode))
            for _ in range(count):
                expected.append((src, dst, payload(seq, mode)))
                seq += 1
        commands.append(cmd)
    return commands, expected


def run_case(name, plans, collision=False):
    commands, expected = plan_commands(plans)
    start = time.monotonic()
    air, reports, monitor, pids = exchange(commands, ['./build/monitor'], collision)
    mixed = None
    if collision:
        dropped = [next(x for x in expected if x[0] == src) for src in list(plans)[:2]]
        expected = [x for x in expected if x not in dropped]
        a, b = [wire(*x)[1:-1] for x in dropped]
        mixed = b'\x7e' + bytes(v for pair in itertools.zip_longest(a,b)
                                  for v in pair if v is not None) + b'\x7e'
        assert air.startswith(mixed)
    raw = [bytes.fromhex(line[5:]) for line in monitor.splitlines() if line.startswith('RAW: ')]
    assert b''.join(raw) == air, 'sniffer must account for every wire byte'
    oracle = Counter(wire(*x) for x in expected)
    if mixed is not None:
        oracle[mixed] += 1
    assert Counter(raw) == oracle, 'wire differs from independent CRC/escaping oracle'
    assert monitor.count('FRAME VALID') == len(expected)
    assert monitor.count('FRAME INVALID') == int(collision)
    for own, log in zip(plans, reports):
        wanted = Counter(report(*x) for x in expected if x[1] in (own, 255))
        assert Counter(log.splitlines()) == wanted, f'address filtering / payload mismatch at {own}'
    elapsed = time.monotonic() - start
    print(f'PASS {name}: valid={len(expected)} collision={int(collision)} bytes={len(air)} '
          f'PIDs={pids} time={elapsed:.3f}s', flush=True)
    if len(expected) <= 5:
        print(monitor, end='')
    return len(expected)


def null_case():
    with tempfile.TemporaryDirectory() as tmp:
        nodes = []
        try:
            for own in (1, 2, 3):
                p = subprocess.Popen(['./build/mac_null_station', str(Path(tmp)/'air'), str(own)],
                                     stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
                nodes.append(p)
                assert p.stdout.readline().strip() == 'ONLINE'
            def cmd(p, s):
                p.stdin.write(s+'\n')
                p.stdin.flush()
                return p.stdout.readline().rstrip('\n')
            def rx(p):
                lines = []
                line = cmd(p, 'RX')
                while line != 'DONE':
                    assert line.startswith('RX ')
                    lines.append(line)
                    line = p.stdout.readline().rstrip('\n')
                return lines
            for index, dst, seq in [(0,2,0), (1,1,1), (0,255,2)]:
                assert cmd(nodes[index], f'TX {dst} {seq}') == 'TX OK'
                for own, p in enumerate(nodes, 1):
                    assert rx(p) == ([report(index+1,dst,payload(seq))] if dst in (own,255) else [])
            assert (Path(tmp)/'air').read_bytes() == b''.join(
                wire(src,dst,payload(seq)) for src,dst,seq in [(1,2,0),(2,1,1),(1,255,2)])
            print('PASS NULL MAC: A->B, B->A, broadcast, filtering, exact file bytes; PIDs='
                  +str([p.pid for p in nodes]), flush=True)
        finally:
            for p in nodes:
                if p.poll() is None:
                    p.stdin.write('QUIT\n')
                    p.stdin.flush()
                    assert p.wait(timeout=5) == 0


if __name__ == '__main__':
    assert binascii.crc_hqx(b'123456789', 0xffff) == 0x29b1
    null_case()
    run_case('LocalLink unicast + reverse + broadcast + sniffer',
             {1:[(2,1,'f'),(255,1,'f')],2:[(1,1,'f')],3:[]})
    run_case('all 256 lengths + escaped bytes', {1:[(2,256,'s')],2:[],3:[]})
    run_case('controlled collision + recovery',
             {1:[(2,2,'f')],2:[(1,2,'f')],3:[]}, collision=True)
    assert run_case('100000-frame multi-TX stress',
                    {1:[(2,25000,'f'),(255,25000,'f')],
                     2:[(1,25000,'f')],3:[(2,25000,'f')]}) == 100000
    print('MAC COMPLETE: all offline integration cases PASS', flush=True)
