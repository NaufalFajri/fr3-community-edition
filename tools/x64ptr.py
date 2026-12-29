"""Give every pointer of the game's code 4 bytes in the 64-bit build (Visual C++'s __ptr32), so that all structs keep the layout of the data files,
of the partial declarations in other files and of the sizes written as numbers. What they point to has to be below 2 GB, which x64_low checks. Windows and COM
declarations keep their 8 bytes: the headers in NATIVE, and everything declared __stdcall."""
import re

NATIVE = {f'include/{n}.h' for n in ('windows', 'winbase', 'winreg', 'winsock2', 'objbase', 'mmsystem', 'mmreg', 'gdi', 'd3d9', 'dinput', 'dsound', 'dshow',
                                     'dmusici', 'wmsdkidl')} | {'unnamed/getdxver.c'}
BASE = {'void', 'char', 'short', 'int', 'long', 'float', 'double', 'unsigned', 'signed', '__int64', 'wchar_t', 'size_t', 'FILE', 'va_list'}
SKIP = r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|^[ \t]*#[ \t]*(?:include|error|pragma)[^\n]*'
STDCALL = re.compile(r'\b(?:__stdcall|WINAPI|CALLBACK|PASCAL|lpVtbl)\b')


def code_only(text):
    """The text with comments and strings blanked out, at the same positions."""
    return re.sub(SKIP, lambda m: re.sub(r'[^\n]', ' ', m[0]), text, flags=re.S | re.M)


def type_names(texts):
    names = set(BASE)
    for text in map(code_only, texts):
        for m in re.finditer(r'\btypedef\b', text):
            at, depth = m.end(), 0
            while text[at] != ';' or depth:
                depth += {'{': 1, '}': -1}.get(text[at], 0)
                at += 1
            tail = text[m.end():at].rpartition('}')[2]
            function = re.search(r'\(\s*(?:\w+\s*)?\*\s*(\w+)\s*\)', tail)
            names |= {function[1]} if function else set(re.findall(r'(\w+)\s*(?:\[[^\]]*\]\s*)*(?=,|$)', tail))
    return names


def shrink(text, names):
    code = code_only(text)
    kind = r'(?:\b(?:struct|union|enum)\s+\w+|\b(?:' + '|'.join(sorted(names, key=len, reverse=True)) + r')\b)(?:\s+(?:const|volatile|FAR)\b)*'
    stars = re.compile(kind + r'\s*(\*(?:\s*(?:\*|const\b|volatile\b))*)')
    function = re.compile(r'(?:' + kind + r'|\*)\s*\(\s*(\*+)\s*(?:const\s+)?\w*\s*(?:\[[^\]]*\]\s*)*\)\s*\(')
    array = re.compile(kind + r'\s*\(\s*(\*+)\s*\w+\s*(?:\[[^\]]*\]\s*)*\)\s*\[')  # int (*a[3])[2];
    plain = re.compile(r'(?<=[;{}])\s*(?:(?:static|extern|const|register)\s+)*' + kind + r'([^;(){}=]*);')  # int *a, *b;
    places = {m.start(1) + i for r in (stars, function, array, plain) for m in r.finditer(code) for i, c in enumerate(re.sub(r'\[[^\]]*\]', lambda b: ' ' * len(b[0]), m[1])) if c == '*'}

    for m in re.finditer(r'\b(?:struct|union|enum)\b\s*\w*\s*\{', code):  # struct { ... } *a, *b;
        at, depth = m.end(), 1
        while depth:
            depth += {'{': 1, '}': -1}.get(code[at], 0)
            at += 1
        places |= {i for i in range(at, at + len(re.match(r'[^;={(\[]*', code[at:at + 200])[0])) if code[i] == '*'}

    def native(at):
        start = max(code.rfind(c, 0, at) for c in ';{}') + 1
        end = min((e for c in ';{' if (e := code.find(c, at)) >= 0), default=len(code))
        return STDCALL.search(code, start, end)

    out, last = [], 0
    for at in sorted(places):
        if not native(at):
            out += [text[last:at + 1], ' __ptr32 ']
            last = at + 1
    return ''.join(out) + text[last:]


def outputs(texts):
    """{(Windows function or ->COM method, number of parameters): the numbers of those through which it returns a pointer (T **)}"""
    found = {}
    for text in map(code_only, texts):
        for m in re.finditer(r'(?:\(\s*(?:__stdcall|WINAPI)\s*\*\s*(\w+)\s*\)|(?:__stdcall|WINAPI)\s+(\w+))\s*\(([^;]*?)\)\s*;', text, re.S):
            parameters = m[3].split(',')
            numbers = [i for i, p in enumerate(parameters) if re.search(r'\*\s*\*', p)]
            key = ('->' if m[1] else '') + (m[1] or m[2]), len(parameters)
            assert found.setdefault(key, numbers) == numbers, f'{key} is declared in two ways'
    return {key: numbers for key, numbers in found.items() if numbers}


def wrap_outputs(text, functions):
    code = code_only(text)
    edits = []
    names = '|'.join({f[2:] for f, _ in functions if f.startswith('->')}), '|'.join({f for f, _ in functions if not f.startswith('->')})
    for m in re.finditer(r'(?:[\w.\[\]]|->)+lpVtbl->(' + names[0] + r')\s*\(|(?<!\w )\b(' + names[1] + r')\s*\(', code):
        arguments, depth, at = [m.end()], 1, m.end()
        while depth:
            depth += {'(': 1, '[': 1, ')': -1, ']': -1}.get(code[at], 0)
            if code[at] == ',' and depth == 1:
                arguments.append(at + 1)
            at += 1
        arguments.append(at)
        numbers = functions.get(('->' + m[1] if m[1] else m[2], len(arguments) - 1))
        if not numbers:
            continue
        edits += [(m.start(), 'x64_done('), (at, ')')]
        for i in numbers:
            edits += [(arguments[i], ' x64_out('), (arguments[i + 1] - 1, ')')]
    for at, new in sorted(edits, key=lambda e: e[0], reverse=True):
        text = text[:at] + new + text[at:]
    return text


if __name__ == '__main__':
    names = type_names(['typedef struct { int a; } CAR; typedef void (*FN)(CAR *c); typedef struct V { int a; } VAN, *PVAN;'])
    for old, new in [('; CAR *a, *b;', '; CAR * __ptr32 a, * __ptr32 b;'), ('x = a * b;', None), ('n = sizeof(CAR) * n;', None), ('(char *)p', '(char * __ptr32 )p'),
                     ('CAR **c;', 'CAR * __ptr32 * __ptr32 c;'), ('typedef void (*FN)(CAR *c);', 'typedef void (* __ptr32 FN)(CAR * __ptr32 c);'),
                     ('(*fn)(3);', None), ('HRESULT (__stdcall *f)(void *a);', None), ('"int *"; /* int *a */', None),
                     ('; extern int a[2 * 3], *b;', '; extern int a[2 * 3], * __ptr32 b;'),
                     ('struct { struct { int x; } *a, *b; } c;', 'struct { struct { int x; } * __ptr32 a, * __ptr32 b; } c;'), ('if (a) { b(); } *c = 1;', None),
                     ('VAN *v;', 'VAN * __ptr32 v;'), ('CAR (*v[3])[2];', 'CAR (* __ptr32 v[3])[2];'), ('x = a * (*v)[2];', None)]:
        assert shrink(old, names) == (new or old), (old, shrink(old, names))
    f = outputs(['struct { long (__stdcall *Lock)(B *b, int n, void **data); }; long WINAPI Make(int a, void **p);'])
    assert f == {('->Lock', 3): [2], ('Make', 2): [1]}, f
    for old, new in [('if (d.b[1]->lpVtbl->Lock(b, f(1, 2), (void **)&x) < 0)', 'if (x64_done(d.b[1]->lpVtbl->Lock(b, f(1, 2), x64_out( (void **)&x))) < 0)'),
                     ('Make(1, &p);', 'x64_done(Make(1, x64_out( &p)));'), ('lock(1, &p);', None)]:
        assert wrap_outputs(old, f) == (new or old), wrap_outputs(old, f)
