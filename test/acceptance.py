import binascii
import json
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
def run(*args, **kw):
    return subprocess.run(args, cwd=root, check=True, stdout=subprocess.PIPE, timeout=20, **kw).stdout
body = bytes(8) + b'\xff'*8 + b'\x0cHello World!'
crc = binascii.crc_hqx(body, 0xffff)
assert crc == 0xe4d5
reference = b'\x7e' + body + crc.to_bytes(2, 'big') + b'\x7e'
assert run('./build/hello_world') == reference
report = run(sys.executable, 'tools/locallink.py', '--tx', './build/hello_world',
             *(['--rx', './build/monitor'] * 3)).decode()
assert report.count('FRAME VALID') == 3 and report.count('MSG: Hello World!') == 3
assert report.count('CRC RX: E4D5') == 3 and report.count('CRC CALC: E4D5') == 3
assert report.count('RAW: '+reference.hex().upper()) == 3
print(report)
bad = bytearray(reference); bad[18] ^= 1
report = run('./build/monitor', input=bytes(bad)+reference+b'\x7e\x7d\x01\x7e'+reference[:-1]).decode()
assert report.count('FRAME VALID') == 1
assert 'CRC: FAIL' in report and 'INVALID: escape' in report and 'INVALID: truncated' in report
overflow = run('./build/monitor', input=b'\x7e'+b'A'*600+reference).decode()
assert 'INVALID: oversize' in overflow and 'FRAME VALID' in overflow
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    (path/'channel1.json').write_text(json.dumps(dict(version=1,bitrate_bps=1,
        min_tx_interval_seconds=8,max_transmissions=32,transmissions=[
        dict(sequence=1,unix_seconds=100,byte='05'),dict(sequence=2,unix_seconds=108,byte='06')])))
    log = dict(version=2,bitrate_bps=1,max_transmissions=8,transmissions=[
        dict(sequence=1,unix_seconds=200,frame_hex=reference.hex().upper()),
        dict(sequence=2,unix_seconds=464,frame_hex=bytes(bad).hex().upper())])
    (path/'mac-channel1.json').write_text(json.dumps(log))
    report = run(sys.executable,'tools/cybernet_monitor.py','--fixture',tmp).decode()
    assert 'LEGACY BYTE #1' in report and 'LEGACY BYTE #2' in report
    assert report.count('FRAME VALID') == 1 and 'CRC: FAIL' in report
    assert 'MAC RECORDS: 2; TX DISABLED' in report
print('PASS: independent monitor, 3 pipe receivers, malformed frames, offline Cybernet snapshot fixture')
