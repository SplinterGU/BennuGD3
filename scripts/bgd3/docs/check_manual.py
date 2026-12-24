#!/usr/bin/env python3
"""Lists the public symbols the manual does not name.

C: every header of libbgdcore (functions, exported variables, inline functions, constants, enum values, types).
BGDScript: what every libmod_* exports (constants, types, globals, locals and each overload of each function).
A symbol counts when it appears as code (backticks or a fenced block) in the manual, in the language being checked.
Every name has to be written: a BGDScript constant does not stand for its C one.

Usage: python3 scripts/bgd3/docs/check_manual.py [en|es] [-v]
"""
import collections, glob, os, re, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../../..'))
INC = ROOT + '/bgdcore/include/bgdcore'
# not part of the API a program calls: build plumbing and the support header of the generated C
SKIP_HEADERS = {'export.h', 'native.h', 'native_compat.h', 'config.h', 'gfx/state_layout.h', 'gfx/render_layout.h',
                'header_layout.h'}
# helpers of the SDL_Renderer backend
SKIP_NAMES = {'bgc_gfx___Get_SDL_BlendFactor', 'bgc_gfx___Get_SDL_BlendOperation'}
TYPES = {'I': 'int', 'B': 'byte', 'W': 'word', 'Q': 'int64', 'F': 'float', 'D': 'double', 'S': 'string', 'P': 'pointer'}


def read(path):
    return open(path, encoding='utf-8', errors='replace').read()


def c_symbols():
    out = {}
    for h in sorted(glob.glob(INC + '/**/*.h', recursive=True)):
        rel = os.path.relpath(h, INC)
        if rel in SKIP_HEADERS:
            continue
        src = re.sub(r'/\*.*?\*/|//[^\n]*', ' ', read(h), flags=re.S)
        src = src.replace('\\\n', ' ')
        src = re.sub(r'^[ \t]*#[ \t]*if 0\b.*?^[ \t]*#[ \t]*endif[^\n]*', ' ', src, flags=re.S | re.M)
        found = []
        for m in re.finditer(r'\bBGC_API\b([^;{(]*?)\(', src):
            name = re.findall(r'\w+', m.group(1))
            if name and name[-1] == 'BGC_RE_ARGS':           # regex.h: name BGC_RE_ARGS ((parameters))
                name.pop()
            if name:
                found.append(('function', name[-1]))
        for m in re.finditer(r'\bBGC_API\b([^;{(]*?);', src):
            for decl in m.group(1).split(','):
                name = re.findall(r'\b(\w+)\s*(?:\[[^\]]*\]\s*)*$', decl.strip())
                if name:
                    found.append(('variable', name[0]))
        for m in re.finditer(r'\bstatic\s+inline\b[^;{(]*?\b(\w+)\s*\(', src):
            found.append(('inline function', m.group(1)))
        for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)', src, re.M):
            n = m.group(1)
            if not (n in ('BGC_RE_ARGS', 'SDL_MAIN_HANDLED') or (n.endswith("_H") and not n.startswith("BGC_KEY_")) or n.startswith("_") or n.lower().startswith("bgc__")):
                found.append(('macro', n))
        for m in re.finditer(r'\benum\b[^;{(]*\{(.*?)\}', src, re.S):
            body = re.sub(r'^[ \t]*#.*$', '', m.group(1), flags=re.M)
            for n in re.findall(r'(?:^|,)\s*(\w+)', body):
                found.append(('enum value', n))
        for m in re.finditer(r'\}\s*(bgc_\w+)\s*;|\btypedef\b[^;{}]*?\(\s*\*\s*(bgc_\w+)\s*\)|\btypedef\s+(?:struct|union|enum)?\s*\w+\s+(bgc_\w+)\s*;', src):
            found.append(('type', next(g for g in m.groups() if g)))
        seen = set()
        for kind, name in found:
            if name not in seen and name not in SKIP_NAMES:
                seen.add(name)
                out.setdefault(rel, []).append((kind, name))
    return out


def preprocess(path):
    src = re.sub(r'^[ \t]*#[ \t]*include.*$', '', read(path), flags=re.M)
    head = ('#include "bgdcore/gfx/state_layout.h"\n#include "bgdcore/gfx/render_layout.h"\n'
            '#define FUNC(n,p,r,f) @F@ n | p | r @\n#define __bgdexport(m,n) n\n')
    r = subprocess.run(['gcc', '-E', '-P', '-x', 'c', '-I' + ROOT + '/bgdcore/include', '-'],
                       input=head + src, capture_output=True, text=True)
    if r.returncode:
        sys.exit('gcc -E %s:\n%s' % (path, r.stderr))
    return r.stdout


def string_of(text, name):
    m = re.search(r'\b%s\s*=\s*((?:"(?:\\.|[^"\\])*"\s*)+);' % name, text)
    if not m:
        return ''
    return ''.join(re.findall(r'"((?:\\.|[^"\\])*)"', m.group(1))).replace('\\n', '\n')


def members(defs):
    """Names declared by a block of BGDScript declarations, members of structs and types included."""
    out = []
    for piece in re.split(r'[\n;]', defs):
        t = piece.split('=')[0].strip()
        if not t or re.match(r'END\b', t, re.I):
            continue
        names = re.findall(r'[A-Za-z_]\w*', re.sub(r'\[[^\]]*\]', '', t))
        if names:
            out.append(names[-1])
    return out


def script_symbols():
    out, funcs = {}, collections.defaultdict(set)
    for h in sorted(glob.glob(ROOT + '/bgdmodules/libmod_*/libmod_*_exports.h')):
        mod = os.path.basename(h)[:-len('_exports.h')]
        if mod == 'libmod_example':          # the sample of how to write a module, not part of the language
            continue
        t = preprocess(h)
        found = []
        m = re.search(r'\bconstants_def\s*\[\s*\]\s*=\s*\{(.*?)\n?\}\s*;', t, re.S)
        found += [('constant', n) for n in re.findall(r'\{\s*"(\w+)"\s*,\s*TYPE_\w+', m.group(1) if m else '')]
        for kind, var in (('type or member', 'types_def'), ('global', 'globals_def'), ('local', 'locals_def')):
            found += [(kind, n) for n in members(string_of(t, var))]
        for n, p, r in re.findall(r'@F@\s*"(\w+)"\s*\|\s*"(\w*)"\s*\|\s*(\w+)\s*@', t):
            funcs[n.lower()].add(len(p))
            found.append(('function', n))
        out[mod] = list(dict.fromkeys(found))
    return out, funcs


def manual(lang):
    pages = glob.glob(ROOT + '/docs/manual/%s*.md' % ('es/' if lang == 'es' else ''))
    words, arities = set(), collections.defaultdict(set)
    for p in pages:
        text = read(p)
        blocks = re.findall(r'```.*?```', text, re.S)
        rest = re.sub(r'```.*?```', '', text, flags=re.S)
        code = blocks + re.findall(r'`[^`\n]+`', rest)
        for c in code:
            words.update(w.lower() for w in re.findall(r'[A-Za-z_]\w*', c))
            for m in re.finditer(r'\b([A-Za-z_]\w*)\s*\(', c):
                depth, i, args, some = 1, m.end(), 0, False
                while i < len(c) and depth:
                    if c[i] in '([':
                        depth += 1
                    elif c[i] in ')]':
                        depth -= 1
                    elif c[i] == ',' and depth == 1:
                        args += 1
                    if depth and not c[i].isspace():
                        some = True
                    i += 1
                arities[m.group(1).lower()].add(args + 1 if some else 0)
    return words, arities


def main():
    lang = 'es' if 'es' in sys.argv[1:] else 'en'
    verbose = '-v' in sys.argv
    words, arities = manual(lang)

    script, funcs = script_symbols()
    total = missing = 0
    for where, data in (('C', c_symbols()), ('BGDScript', script)):
        for group, syms in data.items():
            miss = [(k, n) for k, n in syms if n.lower() not in words]
            total += len(syms)
            missing += len(miss)
            if miss:
                print('%s %s: %d missing' % (where, group, len(miss)))
                for kind in dict.fromkeys(k for k, _ in miss):
                    names = [n for k, n in miss if k == kind]
                    print('    %s: %s' % (kind, ' '.join(names if verbose else names[:8]) + ('' if verbose or len(names) <= 8 else ' ...')))
    over = sorted('%s(%s)' % (n, ', '.join(map(str, sorted(a - arities[n])))) for n, a in funcs.items()
                  if n in arities and a - arities[n])
    if over:
        print('BGDScript overloads not shown, name(number of parameters): %d' % len(over))
        print('    ' + ' '.join(over))
    print('manual %s: %d symbols, %d missing, %d functions with overloads not shown' % (lang, total, missing, len(over)))
    return 1 if missing or over else 0


if __name__ == '__main__':
    sys.exit(main())
