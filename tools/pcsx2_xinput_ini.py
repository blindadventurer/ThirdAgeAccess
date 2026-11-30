"""pcsx2_xinput_ini.py: turns on PCSX2's XInput source and binds Pad1 to XInput-0 (our xinput1_3.dll's pad 0) next to
the existing keyboard and SDL bindings. Keeps a backup PCSX2.ini.before-xinput once. Idempotent.

  python -I tools\\pcsx2_xinput_ini.py <PCSX2.ini>
  python -I tools\\pcsx2_xinput_ini.py <PCSX2.ini> --undo     back to the backup
Binding names: pcsx2/Input/XInputSource.cpp (v2.8.2) s_button_setting_names / s_axis_setting_names; -LeftY = up.
"""
import os
import shutil
import sys

PAD = [('Up', 'DPadUp'), ('Right', 'DPadRight'), ('Down', 'DPadDown'), ('Left', 'DPadLeft'), ('Triangle', 'Y'),
       ('Circle', 'B'), ('Cross', 'A'), ('Square', 'X'), ('Select', 'Back'), ('Start', 'Start'),
       ('L1', 'LeftShoulder'), ('L2', '+LeftTrigger'), ('R1', 'RightShoulder'), ('R2', '+RightTrigger'),
       ('L3', 'LeftStick'), ('R3', 'RightStick'), ('LUp', '-LeftY'), ('LRight', '+LeftX'), ('LDown', '+LeftY'),
       ('LLeft', '-LeftX'), ('RUp', '-RightY'), ('RRight', '+RightX'), ('RDown', '+RightY'), ('RLeft', '-RightX')]


def main():
    ini = sys.argv[1]
    backup = ini + '.before-xinput'
    if '--undo' in sys.argv:
        shutil.copy2(backup, ini)
        print('restored', ini)
        return
    if not os.path.exists(backup):
        shutil.copy2(ini, backup)
    crlf = b'\r\n' in open(ini, 'rb').read()  # PCSX2 writes CRLF: keep it
    lines = open(ini, encoding='utf-8').read().split('\n')
    out, section = [], ''
    for i, line in enumerate(lines):
        s = line.strip()
        if s.startswith('['):
            section = s
        if section == '[InputSources]' and s.replace(' ', '') == 'XInput=false':
            line = 'XInput = true'
        out.append(line)
        if section == '[Pad1]':
            key = s.split('=')[0].strip() if '=' in s else ''
            nxt = lines[i + 1].strip() if i + 1 < len(lines) else ''
            nxt_key = nxt.split('=')[0].strip() if '=' in nxt else ''
            # after the last binding line of this button, add ours once
            if key and nxt_key != key and key in dict(PAD):
                ours = f'{key} = XInput-0/{dict(PAD)[key]}'
                if not any(l.strip() == ours for l in lines):
                    out.append(ours)
    open(ini, 'w', encoding='utf-8', newline='\r\n' if crlf else '').write('\n'.join(out))
    print('XInput on, Pad1 bound to XInput-0:', ini)


if __name__ == '__main__':
    main()
