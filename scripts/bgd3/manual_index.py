#!/usr/bin/env python3
"""Writes docs/manual/08-index.md: every BGDScript function of the modules, linked to its entry in the manual."""
import glob, os, re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
MANUAL = os.path.join(ROOT, 'docs', 'manual')

def exported():
    names = set()
    for f in glob.glob(os.path.join(ROOT, 'bgdmodules', '*', '*_exports.h')):
        if 'libmod_example' in f:
            continue
        s = open(f, errors='replace').read()
        s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
        s = re.sub(r'//[^\n]*', '', s)
        s = re.sub(r'#if 0.*?#endif', '', s, flags=re.S)
        names.update(n.lower() for n in re.findall(r'FUNC\(\s*"([A-Za-z_0-9]+)"', s))
    return names

def slug(heading):
    return re.sub(r'[^\w\- ]', '', heading.strip().lower()).replace(' ', '-')

def sections(manual=MANUAL):
    """(file, title of the file, anchor, heading, text) of every section of parts 2, 3 and 4."""
    for path in sorted(glob.glob(os.path.join(manual, '0[234]-*.md'))):
        lines = open(path).read().split('\n')
        title = re.sub(r'(Reference|Referencia): ', '', lines[0].lstrip('# '))
        seen, current, body, fence = {}, None, [], False
        for line in lines + ['## end']:
            if line.startswith('```'):
                fence = not fence
            m = None if fence else re.match(r'#{2,3} (.*)', line)
            if not m:
                body.append(line)
                continue
            if current:
                yield os.path.basename(path), title, current[0], current[1], '\n'.join(body)
            a = slug(m.group(1))
            n = seen.get(a, 0)
            seen[a] = n + 1
            current, body = (a if not n else f'{a}-{n}', m.group(1)), []

def signatures(text):
    """Names declared in the BGDScript column of the signature blocks."""
    names = set()
    for block in re.findall(r'^```\n(BGDScript.*?)^```', text, flags=re.S | re.M):
        inside = True
        for line in block.split('\n'):
            if line.startswith('C '):
                inside = False
            elif line.startswith('BGDScript'):
                inside = True
            if inside:
                left = re.split(r'\s{3,}C\s{2,}', line)[0]
                names.update(re.findall(r'(\w+)\(', left))
                for also in re.findall(r'also:? ([\w, ]+)', left):
                    names.update(re.findall(r'\w+', also))
    return names

def main():
    secs = list(sections())
    where, missing = {}, []
    for name in sorted(exported()):
        word = re.compile(r'(?<![\w])' + name + r'(?![\w])')
        found = ([s for s in secs if name in signatures(s[4])]
                 or [s for s in secs if word.search(s[3])]
                 or [s for s in secs if re.search(r'`' + name + r'[`(]', s[4])]
                 or [s for s in secs if word.search(s[4])])
        if not found and name.endswith('_filled'):
            found = [s for s in secs if word.search(s[4].replace('`..._filled`', name))
                     or name[:-7] in s[4]]
        if found:
            where[name] = found[0]
        else:
            missing.append(name)
    # the Spanish pages have the same sections in the same order
    spanish = os.path.join(MANUAL, 'es')
    translated = {(a[0], a[2]): b for a, b in zip(secs, sections(spanish))}
    write(MANUAL, where, '# Index of functions', 'Every BGDScript function, with the entry that describes it.', '| Function | Topic |')
    write(spanish, {n: translated[s[0], s[2]] for n, s in where.items()},
          '# Índice de funciones', 'Todas las funciones de BGDScript, con la entrada que las describe.', '| Función | Tema |')
    print(len(where), 'functions;', 'not found:', missing)

def write(manual, where, heading, intro, header):
    out = [heading, '', intro]
    letter = None
    for name, (f, title, anchor, _, _) in where.items():
        if name[0] != letter:
            letter = name[0]
            out += ['', f'## {letter.upper()}', '', header, '|---|---|']
        out.append(f'| [`{name}`]({f}#{anchor}) | {title} |')
    open(os.path.join(manual, '08-index.md'), 'w').write('\n'.join(out) + '\n')

if __name__ == '__main__':
    main()
