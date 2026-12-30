"""Build the Half-Life mod (hl.dll + client.dll) with TDM-GCC (MinGW-w64, -m32).

Usage: python tools/build_mod.py [server|client|all] [--out DIR] [--clean]
Sources are taken from the VS2019 projects (projects/vs2019/*.vcxproj) so the
file lists stay in sync with the SDK.
"""
import os, sys, subprocess, shutil, time, xml.etree.ElementTree as ET
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'src')
GCC_DIR = r'D:\MAXIS OS\GCC\bin'
CXX = os.path.join(GCC_DIR, 'g++.exe')
OUT = os.path.join(ROOT, 'build_out')

NS = '{http://schemas.microsoft.com/developer/msbuild/2003}'
COMMON_FLAGS = ['-m32', '-Os', '-std=gnu++17', '-w', '-fpermissive', '-fno-strict-aliasing', '-fno-exceptions',
                '-fno-asynchronous-unwind-tables', '-ffunction-sections', '-fdata-sections', '-DNDEBUG', '-DWIN32', '-D_WINDOWS',
                '-D_CRT_SECURE_NO_WARNINGS', '-D_MBCS', '-DGNUC']

TARGETS = {
    'server': {
        'vcxproj': 'hldll.vcxproj',
        'out': 'hl.dll',
        'def': None,
        'def_file': os.path.join(ROOT, 'tools', 'mingw_hl.def'),
        'defines': ['-DVALVE_DLL', '-DCLIENT_WEAPONS', '-DQUIVER', '-DVOXEL', '-DQUAKE2'],
        'includes': ['dlls', 'engine', 'common', 'pm_shared', 'game_shared', 'public'],
        'libs': ['-luser32', '-lkernel32', '-lwinmm', '-lwsock32'],
        'ldflags': ['-Wl,--kill-at', '-Wl,--enable-stdcall-fixup'],
        'extra': ['dlls/cs2hl_econ.cpp', 'dlls/cs2hl_weapon.cpp'],
    },
    'client': {
        'vcxproj': 'hl_cdll.vcxproj',
        'out': 'client.dll',
        'def': None,
        'defines': ['-DCLIENT_DLL', '-DCLIENT_WEAPONS', '-DHL_DLL', '-DNO_VGUI'],
        'includes': ['dlls', 'cl_dll', 'cl_dll/particleman', 'public', 'common', 'pm_shared', 'engine',
                     'utils/vgui/include', 'game_shared', 'external'],
        'libs': ['lib/public/SDL2.lib', '-lwsock32', '-luser32', '-lgdi32', '-lwinmm'],
        'ldflags': [],
        'exclude': ['cl_dll/vgui_', 'cl_dll/voice_status.cpp', 'game_shared/vgui_'],
        'extra': ['cl_dll/no_vgui_glue.cpp', 'cl_dll/cs2hl_hud.cpp'],
    },
}


def sources_from_vcxproj(name):
    tree = ET.parse(os.path.join(SRC, 'projects', 'vs2019', name))
    res = []
    for e in tree.getroot().iter(NS + 'ClCompile'):
        inc = e.get('Include')
        if not inc:
            continue
        p = os.path.normpath(os.path.join(SRC, 'projects', 'vs2019', inc.replace('\\', '/')))
        if not os.path.exists(p):
            print('MISSING SOURCE:', p)
            continue
        res.append(p)
    return res


def run(cmd, cwd=None):
    p = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace')
    return p.returncode, p.stdout


def rsp_quote(a):
    a = a.replace('\\', '/')
    return '"%s"' % a if ' ' in a else a


def build_target(tname, out_dir, jobs=None):
    t = TARGETS[tname]
    objdir = os.path.join(out_dir, 'obj', tname)
    os.makedirs(objdir, exist_ok=True)
    srcs = sources_from_vcxproj(t['vcxproj'])
    excludes = t.get('exclude', [])
    if excludes:
        srcs = [s for s in srcs if not any(x in os.path.relpath(s, SRC).replace('\\', '/') for x in excludes)]
    for extra in t.get('extra', []):
        srcs.append(os.path.join(SRC, extra))
    includes = []
    for inc in t['includes']:
        includes += ['-I', os.path.join(SRC, inc)]
    base = [CXX] + COMMON_FLAGS + t['defines'] + includes
    # unique object names (same basename may exist in different dirs)
    objs = []
    cmds = []
    for s in srcs:
        rel = os.path.relpath(s, SRC).replace('\\', '_').replace('/', '_')
        o = os.path.join(objdir, os.path.splitext(rel)[0] + '.o')
        objs.append(o)
        if os.path.exists(o) and os.path.getmtime(o) >= os.path.getmtime(s):
            continue
        cmds.append((s, o))

    def compile_one(pair):
        s, o = pair
        rsp = o + '.rsp'
        args = [CXX] + COMMON_FLAGS + t['defines'] + includes + ['-c', s, '-o', o]
        with open(rsp, 'w', encoding='utf-8') as f:
            f.write('\n'.join(rsp_quote(a) for a in args[1:]))
        rc, out = run([CXX, '@' + rsp])
        if rc != 0:
            return (s, rc, out)
        return (s, 0, '')

    t0 = time.time()
    fails = []
    with ThreadPoolExecutor(max_workers=jobs or os.cpu_count() or 8) as ex:
        for i, (s, rc, out) in enumerate(ex.map(compile_one, cmds)):
            if rc != 0:
                fails.append((s, out))
    print('[%s] compiled %d files (+%d up to date) in %.1fs, errors: %d' % (tname, len(cmds), len(srcs) - len(cmds), time.time() - t0, len(fails)))
    for s, out in fails[:3]:
        print('--- FAIL', os.path.relpath(s, SRC))
        print(out[-4000:])
    if fails:
        return False

    outfile = os.path.join(out_dir, t['out'])
    link = [CXX, '-m32', '-shared', '-s', '-static-libgcc', '-static-libstdc++', '-Wl,--gc-sections', '-o', outfile] + t['ldflags'] + objs
    if t.get('def_file'):
        link.append(t['def_file'])
    elif t['def']:
        link.append(os.path.join(SRC, t['def']))
    for lib in t['libs']:
        if lib.startswith('-l'):
            link.append(lib)
        else:
            link.append(os.path.join(SRC, lib))

    rsp = os.path.join(out_dir, tname + '_link.rsp')
    with open(rsp, 'w', encoding='utf-8') as f:
        f.write('\n'.join(rsp_quote(a) for a in link[1:]))
    rc, out = run([CXX, '@' + rsp])
    if rc != 0:
        print('[%s] LINK FAILED' % tname)
        print(out[-6000:])
        return False
    print('[%s] linked -> %s (%d bytes)' % (tname, outfile, os.path.getsize(outfile)))
    return True


def main():
    args = sys.argv[1:]
    out_dir = OUT
    clean = '--clean' in args
    if '--out' in args:
        out_dir = args[args.index('--out') + 1]
    which = [a for a in args if a in ('server', 'client', 'all')]
    which = which or ['all']
    os.makedirs(out_dir, exist_ok=True)
    if clean:
        shutil.rmtree(os.path.join(out_dir, 'obj'), ignore_errors=True)
    ok = True
    if 'all' in which or 'server' in which:
        ok = build_target('server', out_dir) and ok
    if 'all' in which or 'client' in which:
        ok = build_target('client', out_dir) and ok
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
