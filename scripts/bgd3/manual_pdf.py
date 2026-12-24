#!/usr/bin/env python3
"""Builds tmp/pdf/BGD3-Manual.pdf from docs/manual. Needs pandoc and chromium.

With the argument "es", builds the Spanish edition from docs/manual/es.
Version and date are those of the first row of REVISION.md."""
import os, re, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
LANG = 'es' if sys.argv[1:] == ['es'] else 'en'
M = os.path.join(ROOT, 'docs', 'manual', 'es' if LANG == 'es' else '')
T = {'en': dict(title='BGD3 Manual', version='Version', contents='Contents', syntax='Syntax', example='Example',
                commit='This edition describes the sources at commit', pdf='BGD3-Manual.pdf'),
     'es': dict(title='Manual de BGD3', version='Versión', contents='Índice', syntax='Sintaxis', example='Ejemplo',
                commit='Esta edición describe las fuentes en el commit', pdf='BGD3-Manual-es.pdf')}[LANG]
OUT = os.path.join(ROOT, 'tmp', 'pdf')
DECLARATION_GAP = re.compile(r'(?<=\S)\s{3,}(?=(?:(?:int|float|double|string|void|char|pointer|qword|int64_t|size_t)\s+\*?\w+\(|bgc_\w+\(|\.\.\._))')
LANGS = {'bgd': 'BGDScript', 'c': 'C', 'sh': 'Shell'}

def read(stem):
    return open(f'{M}/{stem}.md').read()

def labelled(label, lang, lines, kind):
    return [f'<div class="code {kind}">', f'<p class="label">{label}</p>', '', f'```{lang}', *lines, '```', '', '</div>']

def split_signature(lines):
    """Separates a signature block, written in two columns or in two groups of lines, into BGDScript and C."""
    m = re.match(r'(BGDScript.*?\S\s{3,})C\s{2,}', lines[0])
    col = len(m.group(1)) if m else None
    bgd, c, side = [], [], 'bgd'
    for line in lines:
        if line.startswith('BGDScript'):
            side, line = 'bgd', ' ' * 12 + line[12:]
        elif re.match(r'C\s{2,}', line):
            side, line = 'c', ' ' * 12 + line[12:]
        both = side == 'bgd' and re.match(r'(.*?\S)\s{3,}(?:C\s{2,})?((?!also|también)\S.*)$', line)
        if col and side == 'bgd' and len(line) > col and not line[:col].strip():
            c.append(re.sub(r'^C\s+', '', line[col:].strip()))
        elif both and (col or 'bgc_' in both.group(2)):
            bgd.append(both.group(1))
            c.append(both.group(2))
        else:
            (bgd if side == 'bgd' else c).append(line.rstrip())
    def dedent(block):
        block = [x for x in block if x.strip()]
        n = min((len(x) - len(x.lstrip()) for x in block), default=0)
        return [x[n:] for x in block]
    def one_per_line(block):
        # several declarations written side by side go one under the other; notes stay beside theirs
        return [y for x in block for y in DECLARATION_GAP.split(x.strip() if DECLARATION_GAP.search(x) else x)]
    return dedent(one_per_line(dedent(bgd))), dedent(one_per_line(dedent(c)))

def prepare(text, declarations=False):
    """Puts a header on every code block. With `declarations`, C blocks without a program are syntax, not examples."""
    out, lines, i = [], text.split('\n'), 0
    while i < len(lines):
        m = re.match(r'^```(\w*)$', lines[i])
        if not m:
            out.append(lines[i])
            i += 1
            continue
        j = lines.index('```', i + 1)
        lang, body = m.group(1), lines[i + 1:j]
        if not lang and body and body[0].startswith('BGDScript'):
            bgd, c = split_signature(body)
            if bgd:
                out += labelled(T['syntax'] + ' · BGDScript', '', bgd, 'syntax')
            if c:
                out += labelled(T['syntax'] + ' · C', '', c, 'syntax')
        elif declarations and lang == 'c' and not any('int main' in x for x in body):
            out += labelled(T['syntax'] + ' · C', lang, body, 'syntax')
        elif lang in LANGS:
            out += labelled(LANGS[lang] if lang == 'sh' else T['example'] + ' · ' + LANGS[lang], lang, body, 'example')
        else:
            out += lines[i:j + 1]
        i = j + 1
    return '\n'.join(out)

def slug(heading):
    return re.sub(r'[^\w\- ]', '', heading.lstrip('# ').strip().lower()).replace(' ', '-')

def fit_tables(html):
    """Columns take the width of their words: long names may only be cut at _ . -> or (, short cells not at all."""
    def names(m):
        text = m.group(2).replace('-&gt;', '<wbr>-&gt;').replace('_', '_<wbr>').replace('.', '<wbr>.').replace('(', '(<wbr>')
        return m.group(1) + text + '</code>'

    def cell(m):
        tag, attrs, inner = m.group(1), m.group(2), m.group(3)
        if len(re.sub(r'<[^>]*>', '', inner)) <= 14:
            attrs += ' class="short"'
        return f'<{tag}{attrs}>' + re.sub(r'(<code[^>]*>)(.*?)</code>', names, inner, flags=re.S) + f'</{tag}>'

    return re.sub(r'<table>.*?</table>', lambda t: re.sub(r'<(t[hd])\b([^>]*)>(.*?)</\1>', cell, t.group(0), flags=re.S), html, flags=re.S)

def convert(markdown):
    return subprocess.run(['pandoc', '-f', 'gfm', '-t', 'html5'], input=markdown, capture_output=True, text=True, check=True).stdout

def main():
    version, date = re.search(r'^\| (\d[\w.]*) \| ([\d-]+) \|', read('REVISION'), re.M).groups()
    commit = subprocess.run(['git', '-C', ROOT, 'rev-parse', '--short', 'HEAD'], capture_output=True, text=True).stdout.strip()
    topics = re.findall(r'\]\((02-[\w-]+)\.md\)', read('README'))
    order = ['00-building', '01-language'] + topics + ['03-c', '03-c-api', '04-tools', '05-appendices'] + \
            ['05-reference-' + x for x in ('core', 'misc', 'input', 'graphics', 'sound', 'net', 'stores')] + \
            ['04-modules', '06-examples', '07-environment', '08-index']
    first = {s: slug(read(s).split('\n')[0]) for s in order}
    body, toc = [], []
    for stem in order:
        frag = fit_tables(convert(prepare(read(stem), stem == '03-c-api')))
        frag = re.sub(r'(<h[1-6][^>]*\sid=")', lambda m: m.group(1) + stem + '--', frag)

        def link(m):
            href, text = m.group(1), m.group(2)
            if href.startswith('http') or href.startswith('#cb'):
                return m.group(0)
            path, _, anchor = href.partition('#')
            target = path[:-3] if path.endswith('.md') else (stem if not path else None)
            if target not in order:
                return text
            return f'<a href="#{target}--{anchor or first[target]}">{text}</a>'

        frag = re.sub(r'<a\s+href="([^"]*)"[^>]*>(.*?)</a>', link, frag, flags=re.S)
        h = re.search(r'<h1[^>]*id="([^"]+)"[^>]*>(.*?)</h1>', frag, re.S)
        level = 'sub' if stem.startswith(('02-', '03-c-api', '05-reference')) else 'top'
        toc.append(f'<li class="{level}"><a href="#{h.group(1)}">{h.group(2)}</a></li>')
        body.append(f'<section>{frag}</section>')

    css = '''
@page { size: A4; margin: 18mm 15mm;
  @bottom-left { content: "TITLE VERSION · DATE"; font: 8pt "DejaVu Sans"; color: #666; }
  @bottom-right { content: counter(page); font: 8pt "DejaVu Sans"; color: #666; } }
@page :first { @bottom-left { content: ""; } @bottom-right { content: ""; } }
body { font: 9.5pt/1.45 "DejaVu Sans", sans-serif; color: #111; margin: 0; }
section, nav, .revision { break-before: page; }
.cover { padding-top: 80mm; text-align: center; } .cover p { font-size: 12pt; color: #444; }
h1 { font-size: 17pt; border-bottom: 2px solid #333; padding-bottom: 3px; } .cover h1 { font-size: 30pt; border: 0; }
h2 { font-size: 12.5pt; margin-top: 16px; } h3 { font-size: 10.5pt; } h1, h2, h3 { break-after: avoid; }
code, pre { font-family: "DejaVu Sans Mono", monospace; font-size: 8pt; }
pre { background: #f4f4f4; border: 1px solid #ddd; padding: 6px 8px; margin: 0; white-space: pre-wrap; overflow-wrap: anywhere; }
pre, .code { break-inside: avoid; }
p:has(+ .code), p:has(+ pre) { break-after: avoid; }
.code { margin: 8px 0; }
.label { margin: 0; padding: 2px 8px; font-size: 7.5pt; font-weight: bold; break-after: avoid; background: #e4e4e4; border: 1px solid #ddd; border-bottom: 0; }
.syntax .label { background: #d8e6f3; border-color: #b9cfe4; } .syntax pre { background: #eef4fa; border-color: #b9cfe4; }
table { border-collapse: collapse; width: 100%; margin: 8px 0; font-size: 8.5pt; } td code { font-size: 7.5pt; }
th, td { border: 1px solid #bbb; padding: 3px 4px; text-align: left; vertical-align: top; }
.short { white-space: nowrap; }
th { background: #eee; } tr { break-inside: avoid; }
a { color: #0b4f8a; text-decoration: none; }
nav ul { list-style: none; padding: 0; } nav li.top { font-weight: bold; margin-top: 6px; } nav li.sub { margin-left: 16px; }
'''.replace('TITLE', T['title']).replace('VERSION', version).replace('DATE', date)

    cover = f'<div class="cover"><h1>{T["title"]}</h1><p>{T["version"]} {version}</p><p>{date}</p></div>'
    revision = f'<div class="revision">{convert(read("REVISION"))}<p>{T["commit"]} <code>{commit}</code>.</p></div>'
    os.makedirs(OUT, exist_ok=True)
    page, pdf = os.path.join(OUT, 'manual.html'), os.path.join(OUT, T['pdf'])
    open(page, 'w').write(f'<!DOCTYPE html><html lang="{LANG}"><head><meta charset="utf-8"><title>{T["title"]} {version}</title>'
                          f'<style>{css}</style></head><body>{cover}{revision}<nav><h1>{T["contents"]}</h1><ul>{"".join(toc)}</ul></nav>'
                          f'{"".join(body)}</body></html>')
    subprocess.run(['chromium', '--headless=new', '--disable-gpu', f'--user-data-dir={OUT}/chromium-profile',
                    '--no-pdf-header-footer', f'--print-to-pdf={pdf}', 'file://' + page], check=True, capture_output=True, timeout=250)
    print(pdf, version, date)

if __name__ == '__main__':
    main()
