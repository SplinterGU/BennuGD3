#!/usr/bin/env python3
"""Empaqueta cada programa de examples/ y games/ traducido a C como una carpeta autonoma lista para probar o pasar en un zip.
   release/native/<nombre>/
       start.sh        lanza el programa (usa ./lib; no hace falta instalar nada salvo los drivers de video/GL del sistema)
       <nombre>        ejecutable (generado con `bgd3c -t c` + gcc, enlazado solo con libbgd3core)
       lib/            libbgd3core.so y las bibliotecas que no son del sistema grafico (SDL2, SDL2_gpu, imagen, audio...)
       data/           recursos (ver abajo); el ejecutable corre desde aqui
       src/            el .prg y el .c generado
Uso: package_all.py [--zip] [--only nombre] [--out dir] [--from carpeta] [--project-layout]
   --from carpeta      empaqueta los .prg de esa carpeta en lugar de examples/ y games/
   --project-layout    deja ademas en <paquete>/project/ el proyecto de `bgd3c -t c --project` (CMakeLists.txt, Makefile, README-build.txt,
                       scripts por plataforma); el .c generado es el mismo del que sale el ejecutable. Las rutas a libbgd3core del proyecto
                       son las del build usado (BGD_BUILD), asi que sirve para recompilar en esta maquina o con -DBGDCORE_ROOT=<otra>.
Recursos: los que decide `bgd3c --project` (cadenas del programa que son ficheros + resources.list - resources-ignore.list), nunca la carpeta entera.
   BGD_BUILD=<dir>     build de BGD3 a usar en lugar de build/linux-gnu"""
import os, sys, re, glob, shutil, subprocess, zipfile, stat
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
B = os.environ.get('BGD_BUILD') or ROOT + '/build/linux-gnu'
out = ROOT + '/release/native'; only = None; dozip = False; srcdir = None; layout = False
a = sys.argv[1:]
while a:
    x = a.pop(0)
    if x == '--zip': dozip = True
    elif x == '--only': only = a.pop(0)
    elif x == '--out': out = os.path.abspath(a.pop(0))
    elif x == '--from': srcdir = os.path.abspath(a.pop(0))
    elif x == '--project-layout': layout = True
os.makedirs(out, exist_ok=True)
env = dict(os.environ, LD_LIBRARY_PATH=B + '/bin')

# bibliotecas: todo lo que necesita libbgd3core menos lo que pone el sistema (libc, GL, X11...)
SYS = re.compile(r'/(libc|libm|libdl|libpthread|librt|ld-linux.*|libGL.*|libOpenGL|libGLX|libGLU|libGLdispatch|libX.*|libxcb.*|libstdc\+\+|libgcc_s)\.so')
pool = out + '/.libs'; os.makedirs(pool, exist_ok=True)
libs = [B + '/bin/libbgd3core.so']
for ln in subprocess.check_output(['ldd', B + '/bin/libbgd3core.so'], text=True).split('\n'):
    m = re.search(r'=> (/\S+)', ln)
    if m and not SYS.search(m.group(1)): libs.append(m.group(1))
for l in libs: shutil.copy2(os.path.realpath(l), pool + '/' + os.path.basename(l))

progs = []
for f in (sorted(glob.glob(srcdir + '/*.prg')) if srcdir else sorted(glob.glob(ROOT + '/examples/*/*.prg') + glob.glob(ROOT + '/games/*/*.prg'))): progs.append(f)
skipped = []; made = []
for prg in progs:
    d = os.path.dirname(prg); name = os.path.basename(prg)[:-4]; group = os.path.basename(d)
    if only and only not in (name, group): continue
    pk = out + '/' + re.sub(r'[^A-Za-z0-9._-]+', '_', name)
    work = ROOT + '/tmp/native/pkg/' + os.path.basename(pk); os.makedirs(work, exist_ok=True)
    c = work + '/' + name + '.c'
    # el proyecto (y su .c) se genera siempre en el directorio de trabajo: bgd3c decide ademas que recursos lleva (resources-auto.list)
    pj = work + '/project'
    r = subprocess.run([B + '/bin/bgd3c', '-t', 'c', '--project', pj, '--platform', 'linux', '--bgdcore', B, '--data', d, os.path.basename(prg)], cwd=d, env=env, capture_output=True, text=True)
    if os.path.exists(pj + '/' + name + '.c'): shutil.copy2(pj + '/' + name + '.c', c)
    if not os.path.exists(c):
        skipped.append((name, (r.stdout + r.stderr).strip().split('\n')[-1][:120])); continue
    if os.path.exists(pk): skipped.append((name, 'ya existe %s (no se sobrescribe: usar --out con una carpeta nueva)' % pk)); continue
    os.makedirs(pk + '/lib'); os.makedirs(pk + '/src')
    exe = pk + '/' + re.sub(r'[^A-Za-z0-9._-]+', '_', name)
    g = subprocess.run(['gcc', '-O2', '-fwrapv', '-w', '-I' + ROOT + '/bgdcore/include', '-I' + B + '/bgdcore/include', c, '-o', exe, '-L' + B + '/bin', '-lbgd3core', '-lm',
                        '-Wl,-rpath,$ORIGIN/lib', '-Wl,--disable-new-dtags'], capture_output=True, text=True)
    if g.returncode: skipped.append((name, 'gcc: ' + g.stderr.strip().split('\n')[0][:110])); continue
    for l in os.listdir(pool): os.link(pool + '/' + l, pk + '/lib/' + l)
    os.makedirs(pk + '/data')
    for ln in open(pj + '/resources-auto.list', encoding='latin-1').read().splitlines():
        os.makedirs(os.path.dirname(pk + '/data/' + ln), exist_ok=True); shutil.copy2(d + '/' + ln, pk + '/data/' + ln)
    shutil.copy2(prg, pk + '/src/'); shutil.copy2(c, pk + '/src/')
    if layout: shutil.copytree(work + '/project', pk + '/project', ignore=shutil.ignore_patterns('build*', '*.o'))
    start = pk + '/start.sh'
    open(start, 'w').write('#!/bin/sh\n# %s: ejecuta el programa desde su carpeta de datos (las rutas res/... son relativas a ella)\nHERE="$(cd "$(dirname "$0")" && pwd)"\n'
                           'export LD_LIBRARY_PATH="$HERE/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"\ncd "$HERE/data" || exit 1\nexec "$HERE/%s" "$@"\n'
                           % (name, os.path.basename(exe)))
    os.chmod(start, 0o755)
    open(pk + '/LEEME.txt', 'w').write('%s\n\nEjecutar:  ./start.sh   (o: sh start.sh)\nRequisitos: Linux x86_64 con drivers de video/OpenGL y X11 o Wayland. Las demas bibliotecas van en lib/.\n'
                                       'Esc cierra casi todos los programas. Compilado con bgd3c -t c (BennuGD3, rama bgd3); fuentes en src/.\n' % name)
    made.append(pk)
    if dozip:
        zp = pk + '.zip'
        with zipfile.ZipFile(zp, 'w', zipfile.ZIP_DEFLATED) as z:
            for dp, dn, fn in os.walk(pk):
                for f in fn:
                    full = os.path.join(dp, f); zi = zipfile.ZipInfo.from_file(full, os.path.join(os.path.basename(pk), os.path.relpath(full, pk)))
                    zi.compress_type = zipfile.ZIP_DEFLATED
                    with open(full, 'rb') as fh: z.writestr(zi, fh.read())
print('empaquetados: %d  en %s' % (len(made), out))
for n, why in skipped: print('  no se pudo: %s - %s' % (n, why))
