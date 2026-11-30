"""tdev.py: talk to the mod's dev server inside the running game (127.0.0.1:27150, only while access\\dev.on exists).

  python -I tools\\tdev.py state
  python -I tools\\tdev.py "pad CROSS 6" "strings 20"     several commands in order
Commands: ping, state, r32 ADDR [N], rf ADDR [N], str ADDR, strings [N], log [N], say TEXT, pad BUTTONS FRAMES,
stick LX LY FRAMES, call ADDR [args], reload.
"""
import os
import socket
import sys

PORT = int(os.environ.get('THIRDAGE_ACCESS_DEVPORT', '27150'))


def ask(command, timeout=8.0):
    with socket.create_connection(('127.0.0.1', PORT), timeout=timeout) as s:
        s.sendall(command.encode('utf-8') + b'\n')
        data = b''
        while not data.endswith(b'\n.\n'):
            chunk = s.recv(65536)
            if not chunk:
                break
            data += chunk
    return data.decode('utf-8', errors='replace')[:-3] if data.endswith(b'\n.\n') else data.decode('utf-8', 'replace')


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    for cmd in sys.argv[1:]:
        print(ask(cmd))
