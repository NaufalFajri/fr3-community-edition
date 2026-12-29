"""Build build/fr3.exe: compile src/**/*.c and link/*.c (as libraries), link with Watcom's wlink.
The compiler is 3rdparty/watcom11c (tools/get_watcom.sh downloads it).
Usage: python tools/build.py [folder of the game to copy the exe to]"""
import concurrent.futures, csv, os, pathlib, re, shutil, subprocess, sys, time

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / 'build'
WATCOM = ROOT / '3rdparty' / 'watcom11c'
DIRECTX = ['dxguid', 'strmiids', 'dinput8']  # as libraries: an object file would put its data in front of the C library's
FLAGS = ['-zq', '-5r', '-s', '-otexanhl+', '-of', '-fp5', '-zw', '-ei', f'-fi={ROOT / "src" / "include" / "common.h"}',
         f'-i={ROOT / "src" / "include"}']


def run(tool, args, cwd):
    env = dict(os.environ, WATCOM=str(WATCOM), INCLUDE=f'{WATCOM / "h"};{WATCOM / "h" / "nt"}')
    return subprocess.run([str(WATCOM / 'binnt' / tool), *args], cwd=cwd, env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True,
                          errors='replace')


def parallel(function, items):
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        return list(pool.map(function, items))


def compile_c(job):
    src, obj = job
    r = run('wcc386.exe', [*FLAGS, f'-i={src.parent}', f'-fr={obj.with_suffix(".err")}', f'-fo={obj}', str(src)], OUT)
    return f'{src}\n{r.stdout}{r.stderr}' if r.returncode else None


def imports(objects):
    """wlink's import lines for the Windows functions the objects call, from docs/imports.csv."""
    sizes = {m[1].decode(): m[2].decode() for o in objects for m in re.finditer(rb'_(?:_imp__)?(\w+?)@(\d+)', o)}
    return [f"import '_{r['name']}@{sizes[r['name']]}' '{r['dll']}'.{r['ordinal'] or repr(r['name'])}"
            for r in csv.DictReader(open(ROOT / 'docs' / 'imports.csv')) if r['name'] in sizes]


def link_order(src):
    """The original's, by address; new files come last."""
    m = re.search(r'// (?:FUNCTION|LINK): 0x([0-9a-fA-F]+)', src.read_text('latin1'))
    return int(m[1], 16) if m else 1 << 32


def main():
    if not WATCOM.exists():
        sys.exit('3rdparty/watcom11c not found: run tools/get_watcom.sh')
    start = time.time()
    shutil.rmtree(OUT, ignore_errors=True)
    (OUT / 'obj').mkdir(parents=True)
    sources = sorted((s for s in (ROOT / 'src').rglob('*.c') if s.parent.name not in ('x64', 'linux')), key=link_order)  # those: build64.py's, buildlinux.py's
    jobs = [(src, OUT / 'obj' / f'{i:03}_{src.stem}.obj') for i, src in enumerate(sources)]
    directx = [(ROOT / 'link' / f'{name}.c', OUT / 'obj' / f'{name}.obj') for name in DIRECTX]
    errors = [e for e in parallel(compile_c, jobs + directx) if e]
    if errors:
        sys.exit('\n'.join(errors))
    for name in DIRECTX:
        run('wlib.exe', ['-q', '-b', '-c', '-n', f'{name}.lib', f'+{name}.obj'], OUT / 'obj').check_returncode()
    libs = [WATCOM / 'lib386' / 'nt' / 'clib3r.lib', WATCOM / 'lib386' / 'math387r.lib']
    objects = [obj.read_bytes() for _, obj in jobs + directx]
    (OUT / 'fr3.lnk').write_text('\n'.join([
        'format windows nt', 'runtime windows=4.0', 'name fr3.exe', 'option quiet, caseexact, nodefaultlibs, stack=128000, map=fr3.map',
        *(f"file 'obj\\{obj.name}'" for _, obj in jobs), *(f"library '{lib}'" for lib in libs), *(f"library 'obj\\{n}.lib'" for n in DIRECTX),
        *imports([*objects, *(lib.read_bytes() for lib in libs)]), '']))
    r = run('wlink.exe', ['@fr3.lnk'], OUT)
    if r.returncode or not (OUT / 'fr3.exe').exists():
        sys.exit(f'{r.stdout}{r.stderr}\nLink failed.')
    print(f'{OUT / "fr3.exe"}: {len(jobs)} files, {time.time() - start:.0f} s')
    for folder in sys.argv[1:]:
        print('Copied to', shutil.copy2(OUT / 'fr3.exe', pathlib.Path(folder) / 'fr3_de.exe'))


if __name__ == '__main__':
    main()
