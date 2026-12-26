#!/usr/bin/env python3
"""Assembles a BGD3 SDK from the builds of this tree. Usage: make_sdk.py <new folder> [target...]
With BGD3_SDK_PARTIAL=1 the folder takes only the targets given (the machines of a CI build one each); the parts are
copied together and `make_sdk.py --finish <folder>` adds the tools' entry points and env.sh.
Targets: folders of build/, already built (default: all the known ones that are). The SDK keeps the layout of the source
tree (build/<target>, bgdcore/include, ...), so `bgd3c -t` works from wherever it is unpacked. Toolchains (compilers,
NDK, devkitPro, ps3dev, OpenOrbis...) and Sony's files are never included: each user installs their own."""
import glob, os, re, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
HOST = 'linux-gnu'
ANDROID = ['aarch64-linux-android', 'armv7a-linux-androideabi', 'x86_64-linux-android', 'i686-linux-android']
KNOWN = [HOST, 'x86_64-w64-mingw32', 'i686-w64-mingw32'] + ANDROID + [
         'aarch64-none-elf', 'x86_64-apple-darwin14', 'powerpc64-ps3-elf', 'x86_64-ps4-elf-vulkan',
         'wasm32-emscripten', 'arm64-apple-darwin21.4']
FORBIDDEN = ('.prx', '.sprx')     # console system modules: they belong to Sony

if len(sys.argv) < 2: sys.exit(__doc__)
ENV = r"""# BGD3 SDK: looks for the toolchains in their usual places; a variable you have already set is kept.
# The tools in bin/ read this file by themselves; to have them in the PATH:  . <sdk>/env.sh  (bash)
_sdk=$(cd "$(dirname "${BASH_SOURCE:-${ROOT:+$ROOT/env.sh}}")" 2>/dev/null && pwd)
[ -z "$_sdk" ] || PATH="$_sdk/bin:$PATH"
_first() { for _d in "$@"; do if [ -d "$_d" ]; then echo "$_d"; return; fi; done; }
: "${ANDROID_HOME:=$(_first "$HOME/Android/Sdk" /opt/android-sdk)}"
[ -z "$ANDROID_HOME" ] || : "${ANDROID_NDK:=$(ls -d "$ANDROID_HOME"/ndk/* 2>/dev/null | sort -V | tail -n 1)}"
: "${DEVKITPRO:=$(_first /opt/devkitpro)}"
: "${OSXCROSS:=$(_first /opt/osxcross)}"
if [ -z "$JAVA_HOME" ]; then _j=$(_first /usr/lib/jvm/java-17-openjdk*); [ -z "$_j" ] || JAVA_HOME=$_j; fi
if [ -n "$JAVA_HOME" ]; then PATH="$JAVA_HOME/bin:$PATH"; export JAVA_HOME; fi
if [ -n "$OSXCROSS" ]; then export OSXCROSS; PATH="$PATH:$OSXCROSS/target/bin"; fi
if ! command -v emcc >/dev/null 2>&1; then
    _e=${EMSDK:-$HOME/emsdk}
    if [ -x "$_e/upstream/emscripten/emcc" ]; then export EMSDK=$_e EM_CONFIG=$_e/.emscripten; PATH="$PATH:$_e/upstream/emscripten"; fi
fi
[ -z "$ANDROID_HOME" ] || export ANDROID_HOME ANDROID_NDK
[ -z "$DEVKITPRO" ] || export DEVKITPRO
export PATH
"""

def finish(out):
    """The entry points of the machine that runs the SDK, and env.sh."""
    if not os.path.isdir(os.path.join(out, 'build', HOST, 'bin')): sys.exit(out + ': the SDK has no ' + HOST + ' tools')
    os.makedirs(os.path.join(out, 'bin'), exist_ok=True)
    for tool in ('bgd3', 'bgd3c', 'bgd3i', 'moddesc'):
        p = os.path.join(out, 'bin', tool)
        with open(p, 'w') as f:
            f.write('#!/bin/sh\nROOT=$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)\n. "$ROOT/env.sh"\n'
                    'exec "$ROOT/build/linux-gnu/bin/%s" "$@"\n' % tool)
        os.chmod(p, 0o755)
    with open(os.path.join(out, 'env.sh'), 'w') as f: f.write(ENV)

if sys.argv[1] == '--finish':
    finish(os.path.abspath(sys.argv[2])); sys.exit(0)
PARTIAL = os.environ.get('BGD3_SDK_PARTIAL') == '1'
OUT = os.path.abspath(sys.argv[1])
if os.path.exists(OUT): sys.exit(OUT + ' already exists: give a new folder')

def built(t):
    b = os.path.join(ROOT, 'build', t)
    return any(os.path.isfile(os.path.join(b, d, 'bgdcore/config.h')) for d in ('bgdcore/include', 'include'))

TARGETS = sys.argv[2:] or [t for t in KNOWN if built(t)]
if HOST not in TARGETS and not PARTIAL: TARGETS.insert(0, HOST)

def skip(folder, names):
    return [n for n in names if n in ('__pycache__', '.git', '.gradle', 'local.properties', 'CMakeFiles') or n.endswith(FORBIDDEN)]

def copy(src, dst=None):
    """src relative to the tree (or absolute, with dst). Links are followed."""
    s = os.path.join(ROOT, src)
    d = os.path.join(OUT, dst or src)
    os.makedirs(os.path.dirname(d), exist_ok=True)
    if os.path.isdir(s): shutil.copytree(s, d, dirs_exist_ok=True, ignore=skip)
    else: shutil.copy2(s, d)

def relocate(path, build):
    """Rewrites the paths of this machine in a file of the SDK, copying what they point to."""
    with open(path) as f: text = f.read()
    here = os.path.relpath(OUT, os.path.dirname(path))
    for ref in sorted(set(re.findall(re.escape(ROOT) + r'/[^;"\s)]*', text))):
        rel = os.path.relpath(ref, ROOT)
        if os.path.exists(ref) and rel not in ('.', 'build', build): copy(rel)
    if path.endswith('.cmake'): base = '${CMAKE_CURRENT_LIST_DIR}/' + here
    elif path.endswith('.pc'): base = '${pcfiledir}/' + here
    else: base = '$ROOT/' + os.path.relpath(OUT, os.path.join(OUT, build))     # sourced with ROOT = the build folder
    text = text.replace(ROOT, base)
    # Emscripten's sysroot is elsewhere on each computer, and emcc finds its own headers
    text = re.sub(r'[^;"\s()]*/sysroot/include(/SDL2)?', '', text)
    # toolchain files recorded by their full path: each user's NDK and OpenOrbis are elsewhere
    text = re.sub(r'[^;"\s()]*/toolchains/llvm/prebuilt/[^;"\s()]*/lib(z)\.so', r'\1', text)     # the NDK's zlib, by name
    if path.endswith('.cmake'): text = re.sub(r'[^;"\s()]*/openorbis(?=/usr/)', '$ENV{OPENORBIS}', text)
    # the PS4 kit is the user's: BGD_PS4_KIT, by default $HOME/ps4dev/ps4kit
    env = dict(l.split('=', 1) for l in re.findall(r'^export ((?:BGD_PS4_KIT|OPENORBIS)=.*)$', text, re.M))
    kit = os.environ.get('BGD_PS4_KIT') or os.path.expanduser('~/ps4dev/ps4kit')
    if path.endswith('.cmake'): text = text.replace(kit, '$ENV{BGD_PS4_KIT}')
    elif path.endswith('.env'):
        text = re.sub(r'^export BGD_PS4_KIT=.*$', 'export BGD_PS4_KIT="${BGD_PS4_KIT:-$HOME/ps4dev/ps4kit}"', text, flags=re.M)
        text = re.sub(r'^export OPENORBIS=.*\n', '', text, flags=re.M)      # env.sh finds it
    if path.endswith('.cmake'):
        for var in ('DEVKITPRO', 'PS3DEV', 'OSXCROSS'):     # installed elsewhere on each computer
            if os.environ.get(var): text = text.replace(os.environ[var].rstrip('/') + '/', '$ENV{%s}/' % var)
    with open(path, 'w') as f: f.write(text)

for d in ['bgdcore/include', 'bgdapps/bgdc/templates', 'scripts/bgd3/cross', 'android_template', 'docs/manual', 'examples',
          'vendor/sdl-gpu/include', 'LICENSE.md', 'WhatsNew.txt', 'README.md']:
    copy(d)

for t in TARGETS:
    b = 'build/' + t
    B = os.path.join(ROOT, b)
    if not built(t): sys.exit(b + ' is not built')
    desktop = t == HOST or t.endswith('-w64-mingw32') or 'apple' in t
    if desktop or t in ANDROID:
        copy(b + '/bin')
    elif os.path.isdir(B + '/bin'):              # consoles: only the static libraries are linked into the game
        for lib in glob.glob(B + '/bin/*.a'): copy(os.path.relpath(lib, ROOT))
    for d in ('bgdcore/include', 'include', 'ps3-gl', 'sdlgpu/SDL_gpu/include', 'sdlgpu/SDL_gpu/lib'):
        if os.path.isdir(os.path.join(B, d)): copy(b + '/' + d)
    for f in glob.glob(B + '/*.cmake') + glob.glob(B + '/*.env') + glob.glob(B + '/*.pc') + glob.glob(B + '/*.a'):
        if os.path.basename(f) != 'cmake_install.cmake': copy(os.path.relpath(f, ROOT))
    gpu = 'vendor/sdl-gpu/build/%s/SDL_gpu' % t
    for d in ('include', 'lib'):
        if os.path.isdir(os.path.join(ROOT, gpu, d)): copy(gpu + '/' + d)
    if t.endswith('-w64-mingw32'):
        # SDL2 headers and DLLs travel with the SDK: the user only needs the mingw-w64 compiler
        copy('/usr/%s/include/SDL2' % t, 'vendor/mingw/%s/include/SDL2' % t)
    if t in ANDROID:
        copy('vendor/android/' + t)
        for java in ('bgdmodules/libmod_ads/AdsModule.java', 'bgdmodules/libmod_iap/IAPModule.java'): copy(java)
    if t == 'x86_64-ps4-elf-vulkan':
        for d in ('scripts/bgd3/native/ps4_vulkan', 'scripts/bgd3/native/ps4_theora.sh', 'scripts/bgd3/native/ps4_sdl2_input.sh',
                  'vendor/patches'): copy(d)

    files = [os.path.join(dp, n) for dp, _, ns in os.walk(os.path.join(OUT, b)) for n in ns
             if n.endswith(('.cmake', '.env', '.pc'))]
    for f in files:
        if t.endswith('-w64-mingw32'):
            text = open(f).read().replace('/usr/%s/include' % t,
                       '${CMAKE_CURRENT_LIST_DIR}/%s/vendor/mingw/%s/include' % (os.path.relpath(OUT, os.path.dirname(f)), t))
            open(f, 'w').write(text)
        relocate(f, b)

    if t.endswith('-w64-mingw32'):
        subprocess.run(['bash', os.path.join(ROOT, 'scripts/bgd3/cross/mingw_deps.sh'), t, os.path.join(OUT, b, 'bin')],
                       check=True, stdout=subprocess.DEVNULL)
    if t == HOST:
        so = os.path.join(ROOT, gpu, 'lib/libSDL2_gpu.so')
        if os.path.exists(so): shutil.copy2(so, os.path.join(OUT, b, 'bin'))     # found through $ORIGIN

if not PARTIAL: finish(OUT)

left = [os.path.join(dp, n) for dp, _, ns in os.walk(OUT) for n in ns if n.endswith(FORBIDDEN)]
if left: sys.exit('files that must not be distributed: ' + ' '.join(left))
print('SDK in %s: %s' % (OUT, ' '.join(TARGETS)))
