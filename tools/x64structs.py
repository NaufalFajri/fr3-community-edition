"""Compare the structs of our own Windows headers, as the 64-bit build sees them, with the Windows SDK's: size, and offset of every member with the
same name. Usage: python tools/x64structs.py (after build64.py)"""
import re, subprocess, sys
import build64, x64ptr

SDK = '''#define DIRECTINPUT_VERSION 0x0800
#define INITGUID
#include <winsock2.h>
#include <ws2ipdef.h>
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <objbase.h>
#include <d3d9.h>
#include <dinput.h>
#include <dsound.h>
#include <dshow.h>
'''
UNUSED = {'EXCEPTION_RECORD', 'CONTEXT', 'FLOATING_SAVE_AREA'}  # only in winmain.c's crash handler, which isn't installed


def run(env, name, text, include):
    folder = build64.OUT / 'structs'
    folder.mkdir(exist_ok=True)
    (folder / f'{name}.c').write_text(text)
    r = subprocess.run([build64.compiler(env), '/nologo', '/TC', '/w', f'/Fe{name}.exe', *include, f'{name}.c'], cwd=folder, env=env, capture_output=True, text=True, errors='replace')
    if r.returncode:
        return None, r.stdout
    return dict(line.split() for line in subprocess.run([folder / f'{name}.exe'], capture_output=True, text=True).stdout.splitlines()), ''


def main():
    env = build64.environment()
    source = build64.OUT / 'src'
    structs = {}
    for name in sorted(x64ptr.NATIVE):
        if name.endswith('.h'):
            code = x64ptr.code_only((source / name).read_text('latin1'))
            for m in re.finditer(r'\btypedef\s+(?:struct|union)\s*\w*\s*\{([^{}]*)\}\s*(\w+)', code):
                members = re.findall(r'(\w+)\s*(?:\[[^\]]*\])*\s*(?=[;,])', m[1])
                if m[2] not in UNUSED and not re.search(r'__stdcall|WINAPI', m[1]):
                    structs[m[2]] = name, members

    def program(headers, wanted):
        lines = [f'printf("{s} %d\\n", (int)sizeof({s}));' for s in wanted]
        lines += [f'printf("{s}.{m} %d\\n", (int)offsetof({s}, {m}));' for s in wanted for m in wanted[s]]
        return headers + '#include <stdio.h>\n#include <stddef.h>\nint main(void)\n{\n' + '\n'.join(lines) + '\nreturn 0;\n}\n'

    ours, theirs, bad = {}, {}, 0
    for name in sorted({h for h, _ in structs.values()}):
        wanted = {s: list(dict.fromkeys(m)) for s, (h, m) in structs.items() if h == name}
        got, error = run(env, 'ours', program(f'#include <{name[8:]}>\n', wanted), [f'/I{source / "include"}'])
        if got is None:
            print(name, error[:500])
        ours.update(got or {})
        # the names the SDK doesn't have are dropped one compile at a time
        while wanted:
            got, error = run(env, 'sdk', program(SDK, wanted), [])
            if got is not None:
                theirs.update(got)
                break
            lines = (build64.OUT / 'structs' / 'sdk.c').read_text().splitlines()
            dropped = False
            for number in {int(n) for n in re.findall(r'sdk\.c\((\d+)\): error', error)}:
                m = re.search(r'printf\("(\w+)(?:\.(\w+))? ', lines[number - 1])
                if m and m[1] in wanted:
                    dropped = True
                    if not m[2]:
                        del wanted[m[1]]
                    elif m[2] in wanted[m[1]]:
                        wanted[m[1]].remove(m[2])
            if not dropped:
                sys.exit(error[:1500])
    for key in ours:
        if key in theirs and ours[key] != theirs[key]:
            bad += 1
            print(f'{structs[key.split(".")[0]][0]}: {key} is {ours[key]}, in the SDK {theirs[key]}')
    print(f'{sum("." not in k for k in theirs)} structs compared, {bad} differences. Not in the SDK by that name:',
          ', '.join(s for s in structs if s not in theirs))
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
