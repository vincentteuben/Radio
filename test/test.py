from pathlib import Path
import subprocess, tempfile, time

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    exe = tmp / 'station'
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-O2',
                    '-I'+str(root/'src/target/null'), str(root/'test/station.cpp'),
                    str(root/'src/target/null/radio.cpp'),'-o',str(exe)],check=True)
    print('BUILD: PASS', flush=True)
    channel = tmp/'channel1.bin'
    processes = []
    def start():
        p = subprocess.Popen([str(exe),str(channel)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1)
        processes.append(p)
        assert p.stdout.readline().strip() == 'ONLINE'
        return p
    def cmd(p, command):
        p.stdin.write(command+'\n'); p.stdin.flush()
        return p.stdout.readline().strip()
    try:
        a, b = start(), start()
        print(f'STATION A PID={a.pid}, STATION B PID={b.pid}', flush=True)
        assert cmd(a,'RX') == cmd(b,'RX') == 'NO DATA'
        print('EMPTY CHANNEL: PASS', flush=True)
        payload = b'Hello World!'
        received = bytearray()
        t = time.monotonic()
        for byte in payload:
            h = f'{byte:02X}'
            assert cmd(a,'TX '+h) == 'TX OK'
            response = cmd(b,'RX')
            assert response == 'RX '+h
            received.append(int(response[3:],16))
            print(f'TX 0x{h} -> RX 0x{h} | {received.decode()}', flush=True)
        assert bytes(received) == payload
        elapsed = (time.monotonic()-t)*1000
        assert cmd(b,'RX') == 'NO DATA'
        for byte in payload:
            assert cmd(a,'RX') == f'RX {byte:02X}'
        print('INDEPENDENT CURSOR / OWN ECHO: PASS', flush=True)
        c = start()
        assert cmd(c,'RX') == 'NO DATA'
        for byte in [0x00,0xFF,0xFF,0x06]:
            h = f'{byte:02X}'
            assert cmd(b,'TX '+h) == 'TX OK'
            for p in (a,b,c): assert cmd(p,'RX') == 'RX '+h
        assert all(cmd(p,'RX') == 'NO DATA' for p in (a,b,c))
        air = channel.read_bytes()
        assert air == payload + bytes([0,255,255,6])
        print('CYBERSPACE HELLO HEX: ' + air[:len(payload)].hex(' ').upper(), flush=True)
        print('CYBERSPACE FULL HEX: ' + air.hex(' ').upper(), flush=True)
        print('STATION B RECEIVED: ' + received.decode('ascii'), flush=True)
        print('REVERSE TX / THREE RECEIVERS / 00 FF / REPEATS / LATE JOIN: PASS', flush=True)
        print('HELLO WORLD: PASS', flush=True)
        print(f'12-byte exchange: {elapsed:.3f} ms (local, unthrottled)', flush=True)
    finally:
        for p in processes:
            if p.poll() is None:
                p.stdin.write('QUIT\n'); p.stdin.flush(); p.wait(timeout=5)
