#!/usr/bin/env python3
"""Actual independent stations; wire checked against independent CRC oracle."""
import binascii
from pathlib import Path
import subprocess
import sys
import tempfile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from localbus import exchange

def wire(src, dst, payload, control, seq=1):
    b = src.to_bytes(8,'big') + dst.to_bytes(8,'big') + bytes([len(payload)]) + payload
    b += bytes([control]) + seq.to_bytes(4,'big')
    b += binascii.crc_hqx(b,0xffff).to_bytes(2,'big')
    return b'\x7e' + b.replace(b'\x7d',b'\x7d\x5d').replace(b'\x7e',b'\x7d\x5e') + b'\x7e'

request = wire(1,2,b'\x00\x7d\x7e\xff',1)
ack = wire(2,1,b'',2)
air, reports, monitor, pids = exchange([['./build/ack_station','tx'],['./build/ack_station','rx']], ['./build/monitor'])
assert air == request + ack and reports == ['TX ACK OK\n','RX PAYLOAD OK\n']
assert monitor.count('FRAME VALID') == 2 and 'CONTROL: ACK SEQ: 1' in monitor
print(monitor, end='')
print('PASS LocalLink actual ACK exchange', pids)
air, reports, monitor, pids = exchange([['./build/ack_station','timeout']], ['./build/monitor'])
assert air == request and reports == ['TX ACK TIMEOUT\n']
print('PASS LocalLink missing ACK: one request, no retry', pids)
with tempfile.TemporaryDirectory() as tmp:
    path = str(Path(tmp)/'air')
    procs = []
    try:
        for role in ('rx','tx'):
            p = subprocess.Popen(['./build/ack_null_station',role,path],
                                 stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
            procs.append(p)
            assert p.stdout.readline() == b'ONLINE\n'
        for p in procs:
            p.stdin.write(b'GO\n'); p.stdin.flush()
        for p, expected in zip(procs, (b'RX PAYLOAD OK\n',b'TX ACK OK\n')):
            _, err = p.communicate(timeout=5)
            assert p.returncode == 0 and err == expected
        assert Path(path).read_bytes() == request + ack
        print('PASS NULL actual ACK exchange', [p.pid for p in procs])
    finally:
        for p in procs:
            if p.poll() is None: p.kill(); p.wait()
