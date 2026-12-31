#!/usr/bin/env python3
"""Keeps a module's native manifest (<module>.bgdn and <module>.wrap.bgdn) up to date with its C sources.

Usage: gen_bgdn.py <module dir> [--build <build dir>] [--check] [--accept NAME[,NAME...]|all]

  --build   build tree, for config.h and the dependency include paths (default: $BGD_BUILD or build/linux-gnu)
  --check   only report, write nothing
  --accept  the listed functions (or @init, @fini, @hooks) were reviewed: record their current state

Translations are generated in a scratch directory (tmp/gen_bgdn/<module>) and then merged entry by entry, so
hand-written lines, @include, @init, @fini and @hook are never lost. <module>.bgdn.state keeps, for each function,
a fingerprint of the C code it uses and another of its translation:
  new function ............................ translation added
  C unchanged ............................. kept (hand edits are noted)
  C changed, translation was generated .... regenerated
  C changed, translation written by hand .. NOT touched, reported until --accept
  function no longer exported ............. reported
The first run of a module only records the current state.
Exit status 1 if something needs a person."""
import argparse, contextlib, glob, hashlib, io, os, re, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

def rd(path):
    return open(path, encoding='latin-1').read()

def wr(path, text):
    open(path, 'w', encoding='latin-1').write(text)

def strip_c(text):
    """C without comments and #if 0 blocks."""
    text = re.sub(r'("(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\')|/\*.*?\*/|//[^\n]*', lambda m: m.group(1) or ' ', text, flags=re.S)
    return re.sub(r'^[ \t]*#if 0\b.*?^[ \t]*#endif', '', text, flags=re.S | re.M)

# strings and chars whole, then names, numbers, operators (longest first) and any other single character
TOKEN = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*'
                   r'|<<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|##|\S')

def tokens(text):
    """The elements of some C code, comments apart: the same for any spacing or line breaks, and strings untouched."""
    return TOKEN.findall(strip_c(text))

def digest(text):
    return hashlib.sha1('\x1f'.join(tokens(text)).encode('latin-1', 'replace')).hexdigest()[:16]

def exports(moddir):
    """[(name, signature, return type, C symbol)] from the FUNC tables. A symbol may be a macro, like DRWFN_COLOR(lines)."""
    out = []
    for f in sorted(glob.glob(moddir + '/*exports*.h')):
        text = strip_c(rd(f))
        macros = {m.group(1): (m.group(2), m.group(3)) for m in re.finditer(r'^#define[ \t]+(\w+)\((\w+)\)[ \t]+(\S+)', text + ''.join(rd(h) for h in glob.glob(moddir + '/*.h')), re.M)}
        for m in re.finditer(r'FUNC\(\s*"([^"]*)"\s*,\s*"([^"]*)"\s*,\s*(\w+)\s*,\s*(\w+)\s*(?:\(\s*(\w+)\s*\))?\s*\)', text):
            name, sig, typ, sym, arg = m.groups()
            if arg is not None:
                if sym not in macros: continue
                par, body = macros[sym]
                sym = ''.join(arg if p.strip() == par else p.strip() for p in body.split('##'))
            out.append((name, sig or '-', typ, sym))
    return out

def definitions(sources):
    """{name: [text]} of the macros, functions, variables and types defined at the top level of some C sources."""
    index = {}
    def add(name, text):
        if text not in index.setdefault(name, []): index[name].append(text)
    for src in sources:
        src = strip_c(src)
        for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)(?:[^\n]*\\\n)*[^\n]*', src, re.M): add(m.group(1), m.group(0))
        code = re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', lambda m: ' ' * len(m.group(0)), src, flags=re.M)
        flat = re.sub(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', lambda m: ' ' * len(m.group(0)), code)
        depth, start, brace, is_func = 0, 0, 0, False
        for m in re.finditer(r'[{};]', flat):
            c, end = m.group(0), m.end()
            if c == '{':
                if depth == 0:
                    brace = m.start(); is_func = flat[start:brace].rstrip().endswith(')')
                depth += 1
                continue
            if c == '}':
                depth -= 1
                if depth or not is_func: continue
                head = re.search(r'(\w+)\s*\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\s*$', flat[start:brace])
                if head: add(head.group(1), code[start:end])
            else:
                if depth: continue
                decl = flat[start:m.start()]
                decl = decl[decl.rindex('}') + 1:] if '}' in decl else decl.split('=')[0]
                names = re.findall(r'\b[A-Za-z_]\w*\b', re.sub(r'\[[^\]]*\]', '', decl))
                if names and '(' not in decl: add(names[-1], code[start:end])
            start = end
    return index

# step 1: a wrapper that is just `return f(params...)` on a core function becomes a direct call; the rest is @pending
def step_templates(d, mod):
    core = ''.join(strip_c(rd(f)) for f in glob.glob(ROOT + '/bgdcore/include/**/*.h', recursive=True))
    declared = set(re.findall(r'\b([A-Za-z_]\w*)\s*\(', core))
    text = '\n'.join(rd(f) for f in sorted(glob.glob(d + '/*.c') + glob.glob(d + '/*.h')))
    def body(sym):
        m = re.search(r'\b' + re.escape(sym) + r'\s*\(\s*INSTANCE\s*\*\s*\w+\s*,\s*int64_t\s*\*\s*\w+\s*\)\s*\{', text)
        if not m: return None
        i, dp = m.end(), 1
        while dp and i < len(text):
            dp += (text[i] == '{') - (text[i] == '}'); i += 1
        b = text[m.end():i - 1]
        b = re.sub(r'/\*.*?\*/', '', b, flags=re.S); return re.sub(r'//[^\n]*', '', b).strip()
    def template(name, sig, typ, sym):
        if typ not in ('TYPE_INT', 'TYPE_DWORD', 'TYPE_QWORD') or not re.fullmatch(r'[IB]*', sig): return None
        b = body(sym)
        if not b: return None
        m = re.fullmatch(r'return\s+(\w+)\s*\(([^;]*)\)\s*;', b, flags=re.S)
        if not m or m.group(1) not in declared or m.group(1) in text.split(sym)[0].split('static')[-1:]: return None
        args = [a.strip() for a in m.group(2).split(',')] if m.group(2).strip() else []
        used = []
        for a in args:
            p = re.fullmatch(r'params\[(\d+)\]', a)
            if p: used.append(int(p.group(1)))
            elif not re.fullmatch(r'-?\d+', a): return None
        if used != list(range(len(used))) or len(used) != len(sig): return None
        return '%s(%s)' % (m.group(1), ', '.join('$' + a[7:-1] if a.startswith('params') else a for a in args))

    lines = ['@include <bgdcore/bgdcore.h>', '']
    for name, sig, typ, sym in exports(d):
        t = template(name, '' if sig == '-' else sig, typ, sym)
        lines.append('%-26s %-24s : %s' % (name, sig, t or '@pending ' + sym))
    wr(os.path.join(d, mod + '.bgdn'), '\n'.join(lines) + '\n')

# step 2: copy the other wrappers, with what they need from the module, to <module>.wrap.bgdn
def step_wrappers(d, mod, build, root, why):
    srcs = {f: open(f, encoding='latin-1').read() for f in sorted(glob.glob(d + '/*.c'))}
    KNOWN = {'__ANDROID__': False, 'ENABLE_MULTIDRAW': True}

    def resolve_platform(text):
        out, stack = [], []                   # stack: (known, active)
        for ln in text.split('\n'):
            m = re.match(r'\s*#\s*(ifdef|ifndef|if|else|endif)\b\s*(!?)\s*(\w*)\s*$', ln) or re.match(r'\s*#\s*(ifdef|ifndef|if|else|endif)\b()\s*(\w*)', ln)
            if m:
                kw, neg, nm = m.groups()
                if kw == 'if':
                    if nm in KNOWN and m.re.pattern.endswith('$'):
                        v = KNOWN[nm] != bool(neg); stack.append((True, v)); continue
                    stack.append((False, True))
                if kw in ('ifdef', 'ifndef'):
                    if nm in KNOWN:
                        v = KNOWN[nm] if kw == 'ifdef' else not KNOWN[nm]; stack.append((True, v)); continue
                    stack.append((False, True))
                elif kw == 'else' and stack:
                    k, a = stack[-1]
                    if k: stack[-1] = (k, not a); continue
                elif kw == 'endif' and stack:
                    k, a = stack.pop()
                    if k: continue
            if all(a for k, a in stack if k): out.append(ln)
        return '\n'.join(out)

    hdrs = {f: open(f, encoding='latin-1').read() for f in sorted(glob.glob(d + '/*.h'))}
    short = mod.replace('libmod_', '')
    cfg = subprocess.check_output(['find', build, '-name', 'config.h', '-path', '*bgdcore*']).decode().split()[0]
    cache = open(os.path.join(build, 'CMakeCache.txt')).read() if os.path.exists(os.path.join(build, 'CMakeCache.txt')) else ''
    backend = ['-DUSE_SDL2=1'] if re.search(r'USE_SDL2:\w+=(ON|1)', cache) and not re.search(r'USE_SDL2_GPU:\w+=(ON|1)', cache) else ['-DUSE_SDL2_GPU=1']
    deps_file = os.path.join(build, 'bgdcore/include/bgdcore/deps.cmake')
    sdl = re.search(r'DEP_INCLUDE_DIRS "(.*?)"', rd(deps_file)).group(1).split(';') if os.path.exists(deps_file) else []
    inc = ['-I' + p for p in sdl if p] + backend + ['-DENABLE_MULTIDRAW=1', '-I' + root + '/bgdcore/include', '-I' + os.path.dirname(os.path.dirname(cfg))]
    def split_args(a):
        res, dp, cur = [], 0, ''
        for c in a:
            if c in '([{': dp += 1
            if c in ')]}': dp -= 1
            if c == ',' and dp == 0: res.append(cur.strip()); cur = ''
            else: cur += c
        res.append(cur.strip()); return res

    def expand_fn_macros(text):
        """Expands the file level invocations of function-like macros that generate functions (int64_t libmod_...); the result is appended."""
        out = ''
        for m in re.finditer(r'^#define\s+(\w+)\(([^)]*)\)((?:[^\n]*\\\n)*[^\n]*)', text, flags=re.M):
            name, params, body = m.group(1), [x.strip() for x in m.group(2).split(',')], m.group(3)
            if 'int64_t' not in body or 'INSTANCE' not in body: continue
            body = body.replace('\\\n', '\n')
            for im in re.finditer(r'^' + name + r'\s*\(', text, flags=re.M):
                i, dp = im.end(), 1
                while dp and i < len(text): dp += (text[i] == '(') - (text[i] == ')'); i += 1
                args = split_args(text[im.end():i - 1])
                if len(args) != len(params): continue
                b = body
                for pn, av in zip(params, args): b = re.sub(r'\b' + re.escape(pn) + r'\b', lambda _m, av=av: av, b)
                b = re.sub(r'\s*##\s*', '', b)
                out += '\n' + b + '\n'
        return out

    # code of the bgdrtm layer (not of the module) that some wrappers need: copied as a dependency too
    EXTRA = {'libmod_misc': ['bgdapps/bgdrtm/varspace_file.c', 'bgdapps/include/varspace_file.h']}
    for _x in EXTRA.get(mod, []):
        _p = os.path.join(root, _x)
        (srcs if _x.endswith('.c') else hdrs)[_p] = open(_p, encoding='latin-1').read()

    for _f in list(srcs): srcs[_f] = resolve_platform(srcs[_f])
    for _f in list(hdrs): hdrs[_f] = resolve_platform(hdrs[_f])
    for _f in list(srcs): srcs[_f] += expand_fn_macros(srcs[_f])
    includes = sorted({m for t in srcs.values() for m in re.findall(r'#include\s+(<bgdcore/[^>]+>)', t)} | set({'libmod_gfx': ['<bgdcore/gfx/drawobj.h>']}.get(mod, [])))

    def macros_of(text, upto):
        """File level #define before `upto`: name -> whole text."""
        res = {}
        pre = text[:upto]
        for m in re.finditer(r'^#define\s+(\w+)[^\n]*(?:\\\n[^\n]*)*', pre, flags=re.M):
            res[m.group(1)] = m.group(0)
        return res

    def func_text(text, sym):
        m = re.search(r'^(?:static\s+)?int64_t\s+' + re.escape(sym) + r'\s*\(\s*INSTANCE\s*\*\s*\w+\s*,\s*int64_t\s*\*\s*\w+\s*\)\s*\{', text, flags=re.M)
        if not m: return None
        i, dp = m.end(), 1
        while dp and i < len(text):
            c = text[i]
            if c == '"' or c == "'":                      # skip literals
                q = c; i += 1
                while i < len(text) and text[i] != q:
                    i += 2 if text[i] == '\\' else 1
            elif text.startswith('/*', i): i = text.index('*/', i) + 1
            elif text.startswith('//', i): i = text.index('\n', i)
            else: dp += (c == '{') - (c == '}')
            i += 1
        return m.start(), i

    def enum_index(name):
        """Position of `name` inside its enum in the headers and sources of the module."""
        for f, t in list(hdrs.items()) + list(srcs.items()):
            for m in re.finditer(r'enum\s*\w*\s*\{([^}]*)\}', t):
                idx = 0
                for item in re.sub(r'/\*.*?\*/|//[^\n]*', '', m.group(1), flags=re.S).split(','):
                    item = item.strip()
                    if not item: continue
                    nm, _, val = item.partition('=')
                    if val.strip().isdigit(): idx = int(val.strip())
                    if nm.strip() == name: return idx
                    idx += 1
        return None

    def fixup_names(kind):
        for f, t in srcs.items():
            m = re.search(kind + r'_fixup\s*\)?\s*\[\s*\]\s*=\s*\{(.*?)\n\}\s*;', t, flags=re.S)
            if m: return [x for x in re.findall(r'\{\s*"([^"]*)"', m.group(1))]
        return []

    CT = dict(QWORD='uint64_t', DWORD='uint32_t', WORD='uint16_t', BYTE='uint8_t', INT64='int64_t', INT32='int32_t', INT16='int16_t', INT8='int8_t',
              UINT64='uint64_t', UINT32='uint32_t', UINT16='uint16_t', UINT8='uint8_t', FLOAT='float', DOUBLE='double')

    def rewrite_vars(text):
        """GLO*(mod, X) / LOC*(mod, my, X): the offset of the variable is resolved when the program is compiled ($glo/$loc of bgdc)."""
        gl, lc = fixup_names('globals'), fixup_names('locals')
        def sub(m):
            kind, ty, args = m.group(1), m.group(2), [a.strip() for a in m.group(3).split(',')]
            if kind == 'GLO': name = args[1]; table = gl; base = 'bgdn_glo'
            else:             name = args[2]; table = lc; base = '(uint8_t *)( ' + args[1] + ' )->h'
            i = enum_index(name)
            if i is None or i >= len(table): return m.group(0)
            tok = ('$glo(' if kind == 'GLO' else '$loc(') + table[i] + ')'
            addr = '( ' + base + ' + ' + tok + ' )'
            return addr if ty == 'ADDR' else '(*(' + CT[ty] + ' *)' + addr + ')'
        return re.sub(r'\b(GLO|LOC)(ADDR|' + '|'.join(CT) + r')\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)', sub, text)

    REWRITES = [
        (r'\b(TOUPPER|TOLOWER)\(', r'BGC_\1('),
        (r'\bsystem_paused\s*=\s*[01]\s*;', ''),                       # set by bgc_pause_all / bgc_resume_all
        (r'(?m)^(\s*)string_concat\(\s*(\w+)\s*,', r'\1\2 = string_concat( \2,'),   # BGD concatenates on the id itself; native code returns the new string
        (r'string_get\(\s*\*\(\s*int\s*\*\s*\)', 'string_get( *( int64_t * )'),      # string ids are 64-bit pointers in native code
        (r'SDL_Log\([^;]*\);', ''),                                  # SDL traces of the module
        (r'\b(dh)->path\b', r'bgc_dir_path( \1 )'),      # __DIR_ST->path is an opaque structure in the core; below, interpreter globals -> core calls
        (r'exit_value\s*=\s*([^;]+);\s*must_exit\s*=\s*1\s*;', r'bgc_quit( \1 );'),
    ]

    def build_helper(sym):
        for f, t in srcs.items():
            r = func_text(t, sym)
            if not r: continue
            body = t[r[0]:r[1]]
            body = re.sub(r'^(?:static\s+)?int64_t\s+' + re.escape(sym), 'static inline int64_t bgdn_w_' + sym, body, count=1)
            mac = macros_of(t, r[0]); used = []
            todo = [body]
            while todo:
                txt = todo.pop()
                for n, mt in mac.items():
                    if n not in used and re.search(r'\b' + n + r'\b', txt): used.append(n); todo.append(mt)
            pre = '\n'.join(mac[n] for n in used); post = '\n'.join('#undef ' + n for n in used)
            res = (pre + '\n' if pre else '') + body + ('\n' + post if post else '')
            for rx, rp in REWRITES: res = re.sub(rx, rp, res)
            res = rewrite_vars(res)
            return res
        return None

    def compile_errors(text):
        text = re.sub(r'\$(?:glo|loc)\([^)]*\)', '0', text)
        src = '#include <bgdcore/native_compat.h>\n' + ''.join('#include %s\n' % i for i in includes) + 'extern uint8_t bgdn_glo[];\n' + text + '\n'
        name = os.path.join(d, 'probe.c'); wr(name, src)
        r = subprocess.run(['gcc', '-fsyntax-only', '-w', '-Werror=implicit-function-declaration', '-Werror=incompatible-pointer-types', '-Werror=return-type'] + inc + [name],
                               capture_output=True, text=True, env=dict(os.environ, LC_ALL='C'))
        return r.returncode == 0, r.stderr

    def compiles(text): return compile_errors(text)[0]

    # ---- dependencies: what a wrapper needs from the module is copied as a @helper of its own, prefixed with the module ----
    def balanced(text, i):
        """Index after the brace that closes the one opened at text[i-1]."""
        dp = 1
        while dp and i < len(text):
            c = text[i]
            if c == '"' or c == "'":
                q = c; i += 1
                while i < len(text) and text[i] != q: i += 2 if text[i] == '\\' else 1
            elif text.startswith('/*', i): i = text.index('*/', i) + 1
            elif text.startswith('//', i): i = text.index('\n', i)
            else: dp += (c == '{') - (c == '}')
            i += 1
        return i

    def find_def(name):
        """(text, file text, position) of the definition of `name` in the module: function, variable, typedef/struct. None if absent."""
        n = re.escape(name)
        for f, t in list(srcs.items()) + list(hdrs.items()):
            m = re.search(r'^(?!typedef)(?:static\s+|inline\s+|extern\s+)*[A-Za-z_][\w\s\*]*?[\s\*]' + n + r'\s*\([^;{}]*\)\s*\{', t, flags=re.M)
            if m and not re.search(r'\(\s*INSTANCE\s*\*\s*\w+\s*,\s*int64_t\s*\*\s*\w+\s*\)', m.group(0)):
                return t[m.start():balanced(t, m.end())], t, m.start()
            m = re.search(r'^typedef\s+(?:struct|union|enum)\s*\w*\s*\{', t, flags=re.M)
            for m in re.finditer(r'^typedef\s+(?:struct|union|enum)\s*\w*\s*\{', t, flags=re.M):
                e = balanced(t, m.end()); tail = re.match(r'\s*(\w+)\s*;', t[e:])
                if tail and tail.group(1) == name: return t[m.start():e + tail.end()], t, m.start()
            m = re.search(r'^typedef\s[^;{}]*\b' + n + r'\s*;', t, flags=re.M)
            if m: return m.group(0), t, m.start()
            m = re.search(r'^(?:static\s+|const\s+|extern\s+)*[A-Za-z_][\w\s\*]*?[\s\*]' + n + r'\s*(?:\[[^\]]*\])*\s*(?:=[^;]*)?;', t, flags=re.M)
            if m and '(' not in m.group(0).split('=')[0] and not m.group(0).lstrip().startswith('extern'): return m.group(0), t, m.start()
        return None

    def find_macro(name):
        for f, t in list(srcs.items()) + list(hdrs.items()):
            m = re.search(r'^#define\s+' + re.escape(name) + r'\b[^\n]*(?:\\\n[^\n]*)*', t, flags=re.M)
            if m: return m.group(0), t, m.start()
        return None

    def rename(text, old, new):
        return re.sub(r'("(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\')|\b' + re.escape(old) + r'\b', lambda m: m.group(1) or new, text)

    def with_macros(body, t, at):
        mac = macros_of(t, at); used = []; todo = [body]
        while todo:
            txt = todo.pop()
            for n, mt in mac.items():
                if n not in used and re.search(r'\b' + n + r'\b', txt): used.append(n); todo.append(mt)
        pre = '\n'.join(mac[n] for n in used); post = '\n'.join('#undef ' + n for n in used)
        return (pre + '\n' if pre else '') + body + ('\n' + post if post else '')

    def proto_of(name, text):
        m = re.search(r'((?:static\s+|inline\s+)*[A-Za-z_][\w\s\*]*?[\s\*]' + re.escape(name) + r'\s*\([^;{}]*\))\s*\{', text)
        return m.group(1) + ';' if m else None

    def add_protos(deps):
        """Puts before each dependency the prototypes of the other functions it names (mutual recursion)."""
        protos = {k: proto_of(k, t) for k, t in deps.items()}
        out = {}
        for k, t in deps.items():
            pre = [protos[o] for o in deps if o != k and protos.get(o) and re.search(r'\b' + re.escape(o) + r'\b', t) and protos[o] not in t]
            out[k] = ('\n'.join(pre) + '\n' if pre else '') + t
        return out

    def resolve(sym, helper_text):
        """(wrapper text, {helper name: text}, order) with the dependencies copied, or None if one cannot be."""
        wrapper = helper_text; deps = {}; ren = {}
        for _ in range(60):
            order = toposort(deps)
            pd = add_protos(deps)
            ok, err = compile_errors('\n'.join(pd[k] for k in order) + '\n' + wrapper)
            if ok: return wrapper, deps, order
            miss = None
            for ln in err.split('\n'):
                m = re.search(r"implicit declaration of function '(\w+)'|'(\w+)' undeclared|unknown type name '(\w+)'", ln)
                if m: miss = next(g for g in m.groups() if g); break
            if not miss:
                why[sym] = next((l.split('error: ')[1] for l in err.split('\n') if 'error: ' in l), 'does not compile'); return None
            if miss.startswith('libmod_') and build_helper(miss):          # another wrapper of the module: use its copy
                new = 'bgdn_w_' + miss
                wrapper = rename(wrapper, miss, new)
                for k in list(deps): deps[k] = rename(deps[k], miss, new)
                deps[new] = build_helper(miss)
                continue
            if 'fixup' in miss:
                why[sym] = "uses '%s', filled by the interpreter at load time" % miss; return None                       # tables the interpreter fills when it loads the module: they do not exist in the generated C
            r = find_macro(miss) or find_def(miss)
            if not r or 'fixup' in r[0]:
                why[sym] = "'%s' cannot be taken from the module" % miss; return None
            text, t, at = r
            new = 'bgdn_' + short + '_' + miss
            body = text if text.startswith('#define') else rewrite_vars(with_macros(text, t, at))
            if not text.startswith('#define'):
                for rx, rp in REWRITES: body = re.sub(rx, rp, body)
            wrapper = rename(wrapper, miss, new)
            for k in list(deps): deps[k] = rename(deps[k], miss, new)
            ren[miss] = new
            for o, nw in ren.items(): body = rename(body, o, nw)
            deps[new] = body
        return None

    def toposort(deps):
        order = []; seen = set()
        def visit(k):
            if k in seen: return
            seen.add(k)
            for o in deps:
                if o != k and re.search(r'\b' + re.escape(o) + r'\b', deps[k]): visit(o)
            order.append(k)
        for k in deps: visit(k)
        return order

    bg = d + '/' + mod + '.bgdn'
    lines = open(bg, encoding='latin-1').read().split('\n')
    helpers = []; depall = {}; done = fail = 0; out = []
    for ln in lines:
        m = re.match(r'(\S+)\s+(\S+)\s*:\s*@(?:pending|wrap) (\w+)\s*$', ln)
        if not m: out.append(ln); continue
        name, sig, sym = m.groups()
        h = build_helper(sym)
        r = None
        if h:
            if compiles(h): r = (h, {}, [])
            else: r = resolve(sym, h)
        if r:
            h, deps, order = r
            for k in order:
                if k not in depall: depall[k] = deps[k]
            if not any(x[0] == sym for x in helpers): helpers.append((sym, h))
            out.append('%-26s %-24s : @wrap %s' % (name, sig, sym)); done += 1
        else:
            out.append('%-26s %-24s : @pending %s' % (name, sig, sym)); fail += 1
    open(bg, 'w', encoding='latin-1').write('\n'.join(out))
    # ---- per-frame hooks of the module (HOOK handler_hooks[]): copied as @helper and registered with @hook ----
    hooklines = []
    EXTRA_FUNCS = {'libmod_input': ['key_init', 'mouse_init', 'touch_init', 'joy_init', 'sensors_init', 'key_exit', 'joy_exit', 'sensors_exit', 'touch_exit', 'mouse_exit']}
    def copy_func(fn):
        r = find_def(fn)
        if not r: return False
        text, tt, at = r
        hn = 'bgdn_hk_' + short + '_' + fn
        body = with_macros(text, tt, at)
        for rx, rp in REWRITES: body = re.sub(rx, rp, body)
        res = resolve(fn, rename(rewrite_vars(body), fn, hn))
        if not res: print('  funcion %s: no se puede copiar' % fn); return False
        wrap, deps, order = res
        for k in order:
            if k not in depall: depall[k] = deps[k]
        depall[hn] = wrap
        return True
    for _fn in EXTRA_FUNCS.get(mod, []): copy_func(_fn)
    if mod in ('libmod_input',):
        for f, t in srcs.items():
            m = re.search(r'handler_hooks\s*\)\s*\[\]\s*=\s*\{(.*?)\}\s*;', t, flags=re.S)
            if not m: continue
            for pr, fn in re.findall(r'\{\s*(\d+)\s*,\s*(\w+)\s*\}', m.group(1)):
                r = find_def(fn)
                if not r: print('  gancho %s: sin definicion' % fn); continue
                text, tt, at = r
                body = rewrite_vars(with_macros(text, tt, at))
                hn = 'bgdn_hk_' + short + '_' + fn
                body = rename(body, fn, hn)
                res = resolve(fn, body)
                if not res: print('  gancho %s: no se puede copiar' % fn); continue
                wrap, deps, order = res
                for k in order:
                    if k not in depall: depall[k] = deps[k]
                depall[hn] = wrap
                hooklines.append('@hook %s %s()' % (pr, hn))
    w = ['# %s.wrap.bgdn - wrappers of %s copied from its C sources (generated by scripts/bgd3/native/gen_bgdn.py)' % (mod, mod),
         '@include <bgdcore/native_compat.h>'] + ['@include ' + i for i in includes] + ['']
    _pd = add_protos(depall)
    for k in toposort(depall): w += ['@helper ' + k, _pd[k], '@end', '']
    for sym, h in helpers:
        if 'bgdn_w_' + sym not in depall: w += ['@helper bgdn_w_' + sym, h, '@end', '']
    w += hooklines
    open(d + '/' + mod + '.wrap.bgdn', 'w', encoding='latin-1').write('\n'.join(w))
    print('%s: %d con @wrap, %d siguen @pending' % (mod, done, fail))

    index = definitions(list(srcs.values()) + list(hdrs.values()))

    def closure(sym):
        """The C text a translation of `sym` depends on: the function and everything of the module it names."""
        seen, todo, parts = {sym}, [sym], []
        while todo:
            for t in index.get(todo.pop(), []):
                parts.append(t)
                for n in re.findall(r'\b[A-Za-z_]\w*\b', re.sub(r'"(?:\\.|[^"\\])*"', '""', t)):
                    if n not in seen: seen.add(n); todo.append(n)
        return '\n'.join(sorted(parts, key=tokens))

    return closure

# step 3: a wrapper that is a thin layer over one core function becomes a direct call
def step_thin(d, mod):
    apply_ = True
    wrap = open(f'{d}/{mod}.wrap.bgdn', encoding='latin-1').read()
    bgdn = open(f'{d}/{mod}.bgdn', encoding='latin-1').read()
    funcs = dict(re.findall(r'@helper (bgdn_w_\w+)\n(.*?)\n@end', wrap, re.S))
    BAD = re.compile(r'\bmy\b|bgdn_(?!w_)|\bstatic\b(?! inline int64_t bgdn_w_)|GLO|\$glo|string_(new|use|newa|itoa|ftoa|concat)|appexepath|\bfree\b|libmod_|\bD\(|RET_D|\bF\(|double|float|#define|\bif\b|\bfor\b|\bwhile\b|\{[^}]*\{')
    out = {}
    def convert(name, body):
        m = re.match(r'static inline int64_t %s\( INSTANCE ?\* ?my, int64_t ?\* ?params ?\) \{(.*)\}\s*$' % name, body, re.S)
        if not m: return None
        inner = m.group(1)
        if BAD.search(inner): return None
        stm = [x.strip() for x in inner.replace('\n', ' ').split(';') if x.strip()]
        locs = {}; call = None; rv = None; ret = None
        for x in stm:
            if re.fullmatch(r'string_discard\(\s*params\[\s*\d+\s*\]\s*\)', x): continue
            mm = re.fullmatch(r'(?:const )?char ?\* ?(\w+) ?= ?\( ?(?:const )?char ?\* ?\) ?string_get\( ?params\[ ?(\d+) ?\] ?\)|(?:const )?char ?\* ?(\w+) ?= ?string_get\( ?params\[ ?(\d+) ?\] ?\)', x)
            if mm:
                locs[mm.group(1) or mm.group(3)] = '$s' + (mm.group(2) or mm.group(4)); continue
            mm = re.fullmatch(r'(?:int64_t|int) (\w+) ?= ?(.+)', x)
            if mm and call is None: rv = mm.group(1); call = mm.group(2); continue
            mm = re.fullmatch(r'return ?(.+)', x)
            if mm:
                e = mm.group(1).strip()
                if rv and re.fullmatch(r'\(? ?%s ?\)?' % rv, e): ret = rv
                elif call is None: call = e; ret = 'call'
                elif re.fullmatch(r'-?\d+', e): ret = e
                else: return None
                continue
            if call is None and re.match(r'[\w]+ ?\(', x): call = x; rv = None; continue
            return None
        if call is None or ret is None: return None
        if re.search(r'params\[ ?\d\d', call + ' '.join(locs.values())): return None      # the backend only expands $0..$9
        for k, v in locs.items(): call = re.sub(r'\b%s\b' % k, v, call)
        call = re.sub(r'string_get\( ?params\[ ?(\d+) ?\] ?\)', r'$s\1', call)
        call = re.sub(r'params\[ ?(\d+) ?\]', r'$\1', call)
        if re.search(r'\bparams\b|string_get', call): return None
        call = re.sub(r'\s+', ' ', call).strip()
        while call.startswith('(') and call.endswith(')') and re.fullmatch(r'\( ?[^()]*(\([^()]*\)[^()]*)*\)', call): call = call[1:-1].strip()
        if rv is None and ret not in ('call',): call = '( %s, %s )' % (call, ret)      # void call followed by a constant return
        return call
    EXCLUDE = re.compile(r'mem_(alloc|calloc|realloc)$')      # their behaviour is going to change (calloc of the language): touched only once, in the core
    res = {}
    for n, b in funcs.items():
        t = None if EXCLUDE.search(n) else convert(n, b)
        if t: res[n[len('bgdn_w_'):]] = t
    lines = bgdn.split('\n'); n_conv = 0
    for i, l in enumerate(lines):
        m = re.match(r'^(\S+\s+\S+\s*:\s*)@wrap (\w+)\s*$', l)
        if m and m.group(2) in res:
            n_conv += 1
            print(f'{m.group(2)}: {res[m.group(2)]}')
            lines[i] = m.group(1) + res[m.group(2)]
    print(f'-- convertibles: {n_conv} de {sum(1 for l in lines if "@wrap" in l) + n_conv}')
    if apply_: open(f'{d}/{mod}.bgdn', 'w', encoding='latin-1').write('\n'.join(lines))


# step 4: the remaining wrappers get real C parameters instead of the params[] array of the interpreter
def step_typed(d, mod):
    apply_, verbose = True, False
    wrap = rd(f'{d}/{mod}.wrap.bgdn'); bgdn = rd(f'{d}/{mod}.bgdn')
    exports = ''.join(rd(p) for p in glob.glob(f'{d}/*exports*.h'))
    rettype = {m.group(2): m.group(1) for m in re.finditer(r'FUNC\(\s*"[^"]*"\s*,\s*"[^"]*"\s*,\s*(TYPE_\w+)\s*,\s*(\w+)\s*\)', exports)}
    hbody = {m.group(1): m.group(2) for m in re.finditer(r'@helper (\w+)\n(.*?)\n@end\n?', wrap, re.S)}
    sigs = {}
    for l in bgdn.split('\n'):
        m = re.match(r'^(\S+)\s+(\S+)\s*:\s*@wrap (\w+)\s*$', l)
        if m: sigs.setdefault(m.group(3), set()).add(m.group(2))
    CT = {'D': 'double', 'F': 'float', 'S': 'const char *'}
    used_names = set(re.findall(r'\bbgdn_\w+', wrap + bgdn))
    memo = {}; stack = []

    def convert(wname):
        if wname in memo: return memo[wname]
        if wname in stack: return None, 'recursion'
        stack.append(wname)
        try: r = _convert(wname)
        finally: stack.pop()
        memo[wname] = r; return r

    def _convert(wname):
        full = 'bgdn_w_' + wname
        b = hbody.get(full)
        if b is None: return None, 'no esta el helper'
        ss = sigs.get(wname)
        if not ss or len(ss) != 1: return None, 'firmas distintas para el mismo wrap'
        sig = next(iter(ss))
        rt = rettype.get(wname, 'TYPE_INT')
        if rt == 'TYPE_STRING': return None, 'devuelve cadena'
        m = re.search(r'static inline int64_t %s\s*\(\s*INSTANCE ?\* ?my, int64_t ?\* ?params ?\)\s*\{' % full, b)
        if not m: return None, 'forma de cabecera no reconocida'
        pre = b[:m.start()]; body = b[m.end():]
        body = body[:body.rindex('}')]
        types = [] if sig == '-' else list(sig); n = len(types)
        keep = []
        for ln in pre.split('\n'):                     # before the function: #define/#undef (those of D and RET_D are expanded) and forward declarations
            if not ln.strip() or re.match(r'#(define|undef)\s+(D|RET_D)\b', ln): continue
            if re.match(r'#(define|undef)\b', ln): keep.append(re.sub(r'params\[\s*(\w+)\s*\]', r'p##\1', ln)); continue
            if re.match(r'static inline [^{}]*\);\s*$', ln): keep.append(ln); continue
            return None, 'codigo previo a la funcion'
        # calls to other wrappers: bgdn_w_x( my, params ) -> bgdn_x( [my,] params[o], ... )
        bad = []
        def call(mm):
            cw = mm.group(1)[len('bgdn_w_'):]; first = mm.group(2).strip(); arr = mm.group(3).strip()
            cr, why = convert(cw)
            if cr is None: bad.append('llama a %s (%s)' % (cw, why)); return mm.group(0)
            off = 0
            if arr.startswith('&'): off = int(re.search(r'\d+', arr).group())
            elif arr == 'NULL':
                if cr['n']: bad.append('llama a %s con NULL' % cw)
            elif arr != 'params': bad.append('llamada rara a ' + cw)
            args = ([first] if cr['uses_my'] else []) + ['params[ %d ]' % (off + i) for i in range(cr['n'])]
            return '%s( %s )' % (cr['nm'], ', '.join(args))
        body = re.sub(r'(bgdn_w_\w+)\(\s*([^,()]+?)\s*,\s*(&\s*params\[\s*\d+\s*\]|params|NULL)\s*\)', call, body)
        if bad: return None, '; '.join(bad)
        uses_my = bool(re.search(r'\bmy\b', body))
        def ptype(k): return CT.get(types[k], 'int64_t')
        raw_array = bool(re.search(r'&\s*params\b|\bparams\s*[,)]', body))
        if raw_array and 'S' in types: return None, 'pasa params como array y tiene cadenas'
        for mm in re.finditer(r'\bD\(\s*(\d+)\s*\)', body):                  # D(k) only on D parameters
            if int(mm.group(1)) >= n or types[int(mm.group(1))] != 'D': return None, 'D(%s) sobre un parametro que no es D' % mm.group(1)
        for mm in re.finditer(r'\*\s*\(\s*(float|double) ?\* ?\)\s*\(?\s*(?:intptr_t\)?\s*)?&\s*params\[\s*(\d+)\s*\]', body):
            k = int(mm.group(2))
            if k >= n or types[k] != ('F' if mm.group(1) == 'float' else 'D'): return None, 'lectura %s sobre un parametro que no es %s' % (mm.group(1), mm.group(1))
        if not raw_array:
            body = re.sub(r'D\(\s*(\d+)\s*\)', lambda mm: 'p%s' % mm.group(1), body)
            for k, t in enumerate(types):
                if t == 'S':
                    body = re.sub(r'(?:\(\s*(?:const )?char ?\* ?\)\s*)?string_get\(\s*params\[\s*%d\s*\]\s*\)' % k, 'p%d' % k, body)
                    body = re.sub(r'string_discard\(\s*params\[\s*%d\s*\]\s*\)\s*;' % k, '', body)
                if t == 'F': body = re.sub(r'\*\s*\(\s*float ?\* ?\)\s*\(?\s*(?:intptr_t\)?\s*)?&\s*params\[\s*%d\s*\]' % k, 'p%d' % k, body)
                if t == 'D': body = re.sub(r'\*\s*\(\s*double ?\* ?\)\s*&\s*params\[\s*%d\s*\]' % k, 'p%d' % k, body)
            body = re.sub(r'params\[\s*(\d+)\s*\]', lambda mm: 'p' + mm.group(1), body)
            if re.search(r'\bparams\b', body): return None, 'queda un uso de params'
            ks = [int(x) for x in re.findall(r'\bp(\d+)\b', body)]
            if ks and max(ks) >= n: return None, 'usa mas parametros (%d) que la firma (%d)' % (max(ks) + 1, n)
        else:
            for k, t in enumerate(types):
                if t in 'DF': return None, 'pasa params como array y tiene double/float'
            mx = max([int(x) for x in re.findall(r'params\[\s*(\d+)\s*\]', body)] + [-1]) + 1
            if mx > n: return None, 'usa mas parametros (%d) que la firma (%d)' % (mx, n)
            body = re.sub(r'D\(\s*(\d+)\s*\)', lambda mm: '(*(double*)&params[%s])' % mm.group(1), body)
            body = '\n    int64_t params[%d] = { %s };' % (max(n, 1), ', '.join('p%d' % k for k in range(n)) or '0') + body
        # return value
        if rt in ('TYPE_DOUBLE', 'TYPE_FLOAT'):
            ct = 'double' if rt == 'TYPE_DOUBLE' else 'float'
            nret = len(re.findall(r'\breturn\b|RET_D\(', body))
            for pat, rep in ((r'RET_D\(', 'return/*T*/ ('),
                             (r'return\s*\*\s*\(\s*\(?\s*int64_t ?\* ?\)\s*&\s*(\w+)\s*\)?\s*;', r'return/*T*/ \1;'),
                             (r'return(\s+bgdn_gfx___get_distance\()', r'return/*T*/\1'),
                             (r'return\s+bgdn_gfx_float_slot\(\s*(.*?)\s*\)\s*;', r'return/*T*/ ( \1 );'),
                             (r'return\s+bgdn_(?:bits|fb)\(\s*(.*?)\s*\)\s*;', r'return/*T*/ ( \1 );')):
                body = re.sub(pat, rep, body, flags=re.S)
            if len(re.findall(r'return/\*T\*/', body)) != nret: return None, 'retornos mezclados (%s)' % rt
            body = body.replace('return/*T*/', 'return')
        else: ct = 'int64_t'
        plist = (['INSTANCE * my'] if uses_my else []) + ['%s p%d' % (ptype(k), k) for k in range(n)]
        nm = 'bgdn_' + re.sub(r'^libmod_', '', wname)
        while nm in used_names: nm += '_c'
        used_names.add(nm)
        defs = [k for k in keep if k.startswith('#define') or k.startswith('static')]; undefs = [k for k in keep if k.startswith('#undef')]
        fn = '\n'.join(defs + ['static inline %s %s( %s ) {%s}' % (ct, nm, ', '.join(plist) or 'void', body)] + undefs)
        args = (['me'] if uses_my else []) + [('$s%d' if types[k] == 'S' else '$%d') % k for k in range(n)]
        return {'nm': nm, 'fn': fn, 'uses_my': uses_my, 'n': n, 'tpl': '%s( %s )' % (nm, ', '.join(args))}, None

    lines = bgdn.split('\n'); done = {}; ok = 0; bad = {}
    for i, l in enumerate(lines):
        m = re.match(r'^(\S+)(\s+)(\S+)(\s*:\s*)@wrap (\w+)\s*$', l)
        if not m: continue
        name, sp, sig, colon, w = m.groups()
        r, why = convert(w)
        if r is None: bad[name + ' ' + sig] = why; continue
        done[w] = r; lines[i] = name + sp + sig + colon + r['tpl']; ok += 1
        if verbose: print(r['tpl'])
    print(f'-- {mod}: convertidas {ok}; manuales {len(bad)}')
    for k, v in sorted(bad.items()): print('   MANUAL', k, '->', v)
    if apply_ and ok:
        out = '\n'.join(lines)
        block = '\n'.join('@helper %s\n%s\n@end\n' % (r['nm'], r['fn']) for r in done.values())
        first = re.search(r'^[A-Z_0-9]+\s+\S+\s*:\s', out, re.M)
        out = out[:first.start()] + '# --- wrappers with real C signatures ---\n' + block + '\n' + out[first.start():]
        # other texts that called the converted wrappers: bgdn_w_x( a, NULL|params ) -> bgdn_x( ... )
        def fix(text):
            def call(mm):
                cw = mm.group(1)[len('bgdn_w_'):]
                if cw not in done: return mm.group(0)
                r = done[cw]; first_ = mm.group(2).strip(); arr = mm.group(3).strip()
                if arr == 'NULL' and r['n'] == 0: return '%s( %s )' % (r['nm'], first_ if r['uses_my'] else '')
                return mm.group(0)
            return re.sub(r'(bgdn_w_\w+)\(\s*([^,()]+?)\s*,\s*(NULL|params)\s*\)', call, text)
        out = fix(out); t = fix(wrap)
        for w in done:
            full = 'bgdn_w_' + w
            if not re.search(r'@wrap %s\b' % w, out) and not re.search(r'\b%s\b' % full, out.replace('@helper ' + full, '')) and not re.search(r'\b%s\b' % full, re.sub(r'@helper %s\n.*?\n@end' % full, '', t, flags=re.S)):
                t = re.sub(r'@helper %s\n.*?\n@end\n\n?' % full, '', t, flags=re.S)
        open(f'{d}/{mod}.bgdn', 'w', encoding='latin-1').write(out)
        open(f'{d}/{mod}.wrap.bgdn', 'w', encoding='latin-1').write(t)


# step 5: program memory may be unaligned (BGD does not pad), so it is accessed through bgdn_i64
RULES = [
    # program pointers received as a parameter (p0, p1...) or as the address of a global (bgdn_glo + ...)
    (re.compile(r'\(\s*(const\s+)?int64_t\s*\*\s*\)\s*\(\s*(intptr_t|bgdn_glo)'), lambda m: '( ' + (m.group(1) or '') + 'bgdn_i64 * )( ' + m.group(2)),
    # parameters of helpers that receive variables or arrays of the program
    (re.compile(r'\b(const\s+)?int64_t\s*\*\s*(slot|arr|args|out|reg)\b'), lambda m: (m.group(1) or '') + 'bgdn_i64 * ' + m.group(2)),
]

def unalign(text):
    n = 0
    for rx, fn in RULES:
        text, k = rx.subn(fn, text); n += k
    return text, n


# ---------------------------------------------------------------------------------------------- merge and change detection
ENTRY = re.compile(r'^([A-Za-z_]\w*)[ \t]+(\S+)[ \t]+:[ \t]*(.*?)[ \t]*$', re.M)
HELPER = re.compile(r'^@helper[ \t]+(\w+)[ \t]*\n(.*?)^@end[ \t]*\n?', re.M | re.S)

def helpers_of(*texts):
    return {m.group(1): m.group(2) for t in texts for m in HELPER.finditer(t)}

def entries_of(text):
    return {(m.group(1), m.group(2)): m.group(3) for m in ENTRY.finditer(HELPER.sub('', text))}

def closure_of(tpl, helpers):
    """names of the helpers a template uses, dependencies first"""
    order, seen = [], set()
    def visit(text):
        if text.startswith('@wrap '): text = 'bgdn_w_' + text[6:]
        for n in re.findall(r'\b[A-Za-z_]\w*\b', text):
            if n in helpers and n not in seen:
                seen.add(n); visit(helpers[n]); order.append(n)
    visit(tpl)
    return order

def translation(tpl, helpers):
    return tpl + '\n' + '\n'.join(sorted((helpers[n] for n in closure_of(tpl, helpers)), key=tokens))

# a FLOAT or DOUBLE read or written straight through a program pointer: it may be unaligned, and the PS3 stops there
# (integers are read at any address). Use bgc_ld_* / bgc_st_* of bgdcore/unaligned.h.
FP_CAST = r'\(\s*(?:const\s+)?(?:float|double)\s*\*\s*\)\s*\(\s*intptr_t\s*\)'
FP_ACCESS = re.compile(r'\*\s*' + FP_CAST + r'|\(\s*' + FP_CAST + r'\s*(?:\([^()]*\)|[\w$]+)\s*\)\s*\[')

def float_accesses(*texts):
    return sum(len(FP_ACCESS.findall(strip_c(t))) for t in texts)

def module_blocks(moddir, mod):
    """C code behind @hook, @init and @fini: {key: (function names, their bodies, names they use)}"""
    text = '\n'.join(strip_c(rd(f)) for f in sorted(glob.glob(moddir + '/*.c')))
    out = {}

    def body(rx):
        """(name, body) of the function whose header matches `rx`, also as written with __bgdexport( module, name )()"""
        m = re.search(rx, text)
        if not m: return None
        i, depth = m.end(), 1
        while depth and i < len(text):
            depth += (text[i] == '{') - (text[i] == '}'); i += 1
        return m.group(1), text[m.end():i - 1]

    m = re.search(r'handler_hooks\s*\)\s*\[\s*\]\s*=\s*\{(.*?)\}\s*;', text, re.S)
    fns = [f for _, f in re.findall(r'\{\s*(-?\w+)\s*,\s*(\w+)\s*\}', m.group(1)) if f != 'NULL'] if m else []
    def entry(key, found):
        bodies = [b for _, b in found if b.strip()]
        if bodies: out[key] = ([n for n, _ in found], '\n'.join(bodies), re.findall(r'\b[A-Za-z_]\w*\b', ' '.join(bodies)))

    entry('@hooks', list(filter(None, (body(r'\b(%s)\s*\([^;{)]*\)\s*\{' % f) for f in fns))))
    for key, sym in (('@init', 'module_initialize'), ('@fini', 'module_finalize')):
        entry(key, list(filter(None, [body(r'\b(\w*' + sym + r'\w*)(?:\s*\))?\s*\([^;{)]*\)\s*\{')])))
    return out

def generate(moddir, mod, build, work):
    """runs the five steps on a blank manifest in `work`"""
    os.makedirs(work, exist_ok=True)
    for f in glob.glob(moddir + '/*.[ch]'): shutil.copyfile(f, os.path.join(work, os.path.basename(f)))
    main, wrap = os.path.join(work, mod + '.bgdn'), os.path.join(work, mod + '.wrap.bgdn')
    why = {}
    with contextlib.redirect_stdout(io.StringIO()):
        step_templates(work, mod)
        closure = step_wrappers(work, mod, build, ROOT, why)
        step_thin(work, mod)
        step_typed(work, mod)
    for p in (main, wrap): wr(p, unalign(rd(p))[0])
    return rd(main), rd(wrap), closure, why

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('module'); ap.add_argument('--build', default=os.environ.get('BGD_BUILD') or os.path.join(ROOT, 'build/linux-gnu'))
    ap.add_argument('--check', action='store_true'); ap.add_argument('--accept', default='')
    a = ap.parse_args()
    moddir = os.path.abspath(a.module); mod = os.path.basename(moddir); build = os.path.abspath(a.build)
    if not glob.glob(build + '/bgdcore/include/**/config.h', recursive=True):
        sys.exit('gen_bgdn: no build tree at %s (use --build)' % build)
    accept = set(filter(None, a.accept.split(',')))
    paths = [os.path.join(moddir, mod + s) for s in ('.bgdn', '.wrap.bgdn', '.bgdn.state')]
    main_t, wrap_t, state_t = [rd(p) if os.path.exists(p) else '' for p in paths]
    created = not main_t
    if created:
        main_t = ('# %s.bgdn - native translation manifest (format: docs/bgd3/NATIVE.md)\n'
                  '# Maintained with scripts/bgd3/native/gen_bgdn.py; hand-written lines are kept.\n'
                  '@include <bgdcore/bgdcore.h>\n\n') % mod
    state = {}
    for line in state_t.split('\n'):
        f = line.split()
        if len(f) == 4 and f[0] != '#': state[(f[0], f[1])] = (f[2], f[3])
    work = os.path.join(ROOT, 'tmp', 'gen_bgdn', mod)
    new_main, new_wrap, closure, why = generate(moddir, mod, build, work)
    cand_entries, cand_helpers = entries_of(new_main), helpers_of(new_main, new_wrap)
    cur, helpers = entries_of(main_t), helpers_of(main_t, wrap_t)

    funcs = {}
    for name, sig, typ, sym in exports(moddir): funcs.setdefault((name, sig), (typ, sym))
    chash = {k: digest(typ + '\n' + closure(sym)) for k, (typ, sym) in funcs.items()}

    report = {'added': [], 'regenerated': [], 'hand edit noted': [], 'pending': []}
    problems, todo, record, baseline = [], {}, {}, 0
    for k, (typ, sym) in funcs.items():
        label = '%s(%s)' % (k[0], k[1])
        cand = cand_entries.get(k, '@pending ' + sym)
        tpl = cur.get(k)
        if tpl is None or (tpl.startswith('@pending') and not cand.startswith('@pending')):
            todo[k] = ('added', cand); continue
        now = digest(translation(tpl, helpers))
        gen = 'gen' if tokens(translation(tpl, helpers)) == tokens(translation(cand, cand_helpers)) else 'hand'
        if tpl.startswith('@pending'):
            report['pending'].append('%s: %s' % (label, why.get(sym, 'not translatable')))
            record[k] = (chash[k], now); continue
        if k not in state:
            baseline += 1; record[k] = (chash[k], now + ':' + gen); continue
        old_c, old_t = state[k]; old_t, _, origin = old_t.partition(':')
        if k[0] in accept or 'all' in accept:
            record[k] = (chash[k], now + ':' + (origin if now == old_t else 'hand')); continue
        if old_c == chash[k]:
            if now != old_t: report['hand edit noted'].append(label); origin = 'hand'
            record[k] = (chash[k], now + ':' + origin)
        elif now == old_t and origin == 'gen' and not cand.startswith('@pending'):
            todo[k] = ('regenerated', cand)
        else:
            record[k] = state[k]
            why_not = ('its translation changed too' if now != old_t else 'its translation is hand-written' if origin != 'gen'
                       else 'it can no longer be generated (%s)' % why.get(sym, '?'))
            problems.append('%s: the C code of %s changed and %s. Current: %s | generated from the new code: %s\n'
                            '    review it, then: --accept %s' % (label, sym, why_not, tpl, cand, k[0]))

    # apply what can be applied
    changed_keys = set(todo)
    users = {}
    for k, tpl in cur.items():
        for n in closure_of(tpl, helpers): users.setdefault(n, set()).add(k)
    for k, (kind, cand) in todo.items():
        label = '%s(%s)' % (k[0], k[1])
        need = closure_of(cand, cand_helpers)
        clash = [n for n in need if n in helpers and tokens(helpers[n]) != tokens(cand_helpers[n])
                 and not (users.get(n) and users[n] <= changed_keys)]
        if clash:
            problems.append('%s: needs a new version of helper %s, shared with code that is not being regenerated '
                            '(see %s)' % (label, ', '.join(clash), work))
            if k in state: record[k] = state[k]
            continue
        for n in need:
            block = '@helper %s\n%s@end\n' % (n, cand_helpers[n])
            if n not in helpers:
                if HELPER.search(new_wrap) and n in helpers_of(new_wrap):
                    if not wrap_t:
                        wrap_t = new_wrap[:new_wrap.index('@helper ')]
                    wrap_t = wrap_t.rstrip('\n') + '\n\n' + block
                else:
                    m = ENTRY.search(HELPER.sub(lambda x: ' ' * len(x.group(0)), main_t))
                    at = m.start() if m else len(main_t)
                    main_t = main_t[:at] + block + '\n' + main_t[at:]
            elif tokens(helpers[n]) != tokens(cand_helpers[n]):
                rx = re.compile(r'^@helper[ \t]+%s[ \t]*\n.*?^@end[ \t]*\n?' % n, re.M | re.S)
                if rx.search(main_t): main_t = rx.sub(lambda _: block, main_t, 1)
                else: wrap_t = rx.sub(lambda _: block, wrap_t, 1)
            helpers[n] = cand_helpers[n]
        line = '%-26s %-24s : %s' % (k[0], k[1], cand)
        rx = re.compile(r'^%s[ \t]+%s[ \t]+:.*$' % (re.escape(k[0]), re.escape(k[1])), re.M)
        if rx.search(main_t): main_t = rx.sub(lambda _: line, main_t, 1)
        else: main_t = main_t.rstrip('\n') + '\n' + line + '\n'
        record[k] = (chash[k], digest(translation(cand, helpers)) + ('' if cand.startswith('@pending') else ':gen'))
        if cand.startswith('@pending'): report['pending'].append('%s: %s' % (label, why.get(funcs[k][1], 'not translatable')))
        else: report[kind].append(label)
    for t in (new_main, new_wrap):
        for inc in re.findall(r'^@include .*$', t, re.M):
            if (report['added'] or report['regenerated']) and inc not in main_t and inc not in wrap_t:
                main_t = inc + '\n' + main_t

    for k in cur:
        if k not in funcs: problems.append('%s(%s): in the manifest but the module no longer exports it' % k)

    # @hook, @init, @fini
    have = {'@hooks': '@hook ', '@init': '@init', '@fini': '@fini'}
    for key, (names, bodies, used) in module_blocks(moddir, mod).items():
        h = digest(bodies + '\n' + '\n'.join(sorted({closure(n) for n in used}, key=tokens)))
        k = (key, '-'); written = re.search('^' + have[key], main_t + '\n' + wrap_t, re.M)
        if key in accept or 'all' in accept or (k not in state and written):
            record[k] = (h, '-')
        elif k not in state:
            problems.append('%s: the module has this code (%s) and the manifest has no %s line. Write it, or if it is not needed: '
                            '--accept %s' % (key, ', '.join(names), have[key].strip(), key))
        else:
            record[k] = state[k]
            if state[k][0] != h: problems.append('%s: its C code changed, review the manifest, then: --accept %s' % (key, key))

    floats = float_accesses(main_t, wrap_t)
    if not a.check:
        for p, t in zip(paths, (main_t, wrap_t)):
            if t and (not os.path.exists(p) or rd(p) != t): wr(p, t)
        out = '# fingerprints kept by gen_bgdn.py: function, signature, C code, translation\n'
        wr(paths[2], out + ''.join('%s %s %s %s\n' % (k + v) for k, v in sorted(record.items())))

    print('%s: %d functions%s' % (mod, len(funcs), ', %d recorded for the first time' % baseline if baseline else ''))
    for title, items in report.items():
        if not items: continue
        print('  %s%s: %d' % (title, ' (not written)' if a.check and title in ('added', 'regenerated') else '', len(items)))
        if title != 'added' or len(items) <= 10:
            for i in items: print('    ' + i)
    if floats: print('  warning: %d direct FLOAT/DOUBLE accesses through program pointers (use bgc_ld_* / bgc_st_*)' % floats)
    if problems:
        print('  NEEDS REVIEW: %d' % len(problems))
        for p in problems: print('  * ' + p)
    return 1 if problems else 0

if __name__ == '__main__':
    sys.exit(main())
