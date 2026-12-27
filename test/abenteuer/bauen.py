"""Baut das Testprogramm (WebAssembly fuer Node): Spielcode aus Nativ/src, Plattform und Bedienung durch Attrappen ersetzt.

    python test/abenteuer/bauen.py [--stufe 0|1|2] [--ziel NAME] [--mit-c] [--def NAME ...]

Emscripten: EMSDK=<Ordner>, sonst Compiler/emsdk im Repo, sonst ../emsdk neben dem Repo. Ergebnis: test/abenteuer/build/<ziel>/spiel.mjs"""
import argparse, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HIER = Path(__file__).resolve().parent; ROOT = HIER.parents[1]; N = ROOT / 'Nativ'
EMSDK = Path(os.environ.get('EMSDK') or next((p for p in (ROOT / 'Compiler' / 'emsdk', ROOT.parent / 'emsdk') if p.exists()), ROOT / 'Compiler' / 'emsdk')); EM = EMSDK / 'upstream' / 'emscripten'
A = argparse.ArgumentParser(); A.add_argument('--stufe', type=int, default=2); A.add_argument('--ziel', default='spiel'); A.add_argument('--mit-c', action='store_true', help='mit dem C-Code der Schicksalsklinge, zum Vergleich mit den Skripten'); A.add_argument('--def', dest='defs', nargs='*', default=[]); a = A.parse_args()
BAU = HIER / 'build' / a.ziel; BAU.mkdir(parents=True, exist_ok=True)
for f in ('spiel.mjs', 'spiel.wasm'): (BAU / f).unlink(missing_ok=True)   # nach einem Baufehler nie die alte Fassung pruefen
ENV = {**os.environ, 'EM_CONFIG': str(EMSDK / '.emscripten')}

def emcc(*args):
    r = subprocess.run([sys.executable, str(EM / 'emcc.py'), *map(str, args)], capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV, stdin=subprocess.DEVNULL)
    return r.returncode, r.stdout + r.stderr

FLAGS = ['-std=gnu99', '-O1', '-fno-strict-overflow', '-fno-strict-aliasing', '-fpack-struct=1', '-fsigned-char', '-w', '-Werror=incompatible-function-pointer-types',
         '-Wno-implicit-function-declaration', '-Wno-int-conversion', '-Wno-incompatible-pointer-types', '-Wno-return-type',
         f'-DFIX_BUGS={a.stufe}', '-DSKIP_COPY_PROTECTION=1', '-DSKRIPT_PRUEFUNG', *[f'-D{d}' for d in a.defs], f'-I{N}/src', f'-I{N}/src/AIL', f'-I{N}/platform', f'-I{N}/abenteuer']
SPIEL = [p for p in sorted((N / 'src').glob('*.c')) if p.name != 'ngen_embed.c']   # Heldenerschaffung wird nicht gebraucht
SPIEL += sorted((N / 'abenteuer').glob('*.c'))
sys.path.insert(0, str(N / 'tools')); import module
if not a.mit_c: SPIEL = module.ohne_abenteuer(SPIEL); FLAGS += [module.SCHALTER]
EIGENE = [*sorted(HIER.glob('*.c')), HIER / 'archiv.cpp']
KOPF = max(p.stat().st_mtime for d in (N / 'src', N / 'platform', N / 'abenteuer', HIER) for p in (*d.glob('*.h'), *d.glob('*.inc')))

_schalter = BAU / 'schalter.txt'   # andere Schalter: alles neu uebersetzen
if not _schalter.exists() or _schalter.read_text(encoding='utf-8') != ' '.join(FLAGS):
    for o in BAU.glob('*.o'): o.unlink()
    _schalter.write_text(' '.join(FLAGS), encoding='utf-8')

def uebersetze(p):
    o = BAU / (p.stem + '.o')
    if o.exists() and o.stat().st_mtime > max(KOPF, p.stat().st_mtime): return o, 0, ''
    if p.suffix == '.cpp': return o, *emcc('-O1', '-w', '-fno-exceptions', f'-DFIX_BUGS={a.stufe}', f'-I{N}/platform', '-c', p, '-o', o)
    f = [x for x in FLAGS if x != '-fpack-struct=1'] if p.stem in ('vgalib', 'plattform') else FLAGS
    if p.parent.name == 'abenteuer': f = [x for x in f if x != '-Wno-implicit-function-declaration'] + ['-Werror=implicit-function-declaration']   # eigener Code: strenger
    return o, *emcc(*f, '-c', p, '-o', o)

with ThreadPoolExecutor(os.cpu_count()) as ex: R = list(ex.map(uebersetze, [*SPIEL, N / 'platform/vgalib.c', *EIGENE]))
F = [(o, aus) for o, rc, aus in R if rc]
for o, aus in F: print(f'--- {o.stem}\n{aus[:3000]}')
if F: sys.exit(f'{len(F)} von {len(R)} Dateien fehlerhaft')
T = (HIER / 'attrappen.c').read_text(encoding='utf-8')
WRAP = sorted(set(re.findall(r'__wrap_(\w+)\(', T)) | set(re.findall(r'\bST(?:UMM|ILL)\w\((\w+)\)', T)) - {'n'})
(BAU / 'link.rsp').write_text('\n'.join([f'"{o.as_posix()}"' for o, _, _ in R] + [f'-Wl,--wrap={w}' for w in WRAP]))
rc, aus = emcc('-O1', '-Wl,--fatal-warnings', '-sSTACK_SIZE=2097152', '-sINITIAL_MEMORY=33554432', '-sFORCE_FILESYSTEM', '-sINVOKE_RUN=0', '-sEXIT_RUNTIME=0', '-sMODULARIZE', '-sEXPORT_ES6', '-sENVIRONMENT=node',
               '-sEXPORTED_RUNTIME_METHODS=FS,ENV,callMain,stackSave,stackRestore,UTF8ToString,stringToNewUTF8,HEAPU8', '-sEXPORTED_FUNCTIONS=_main', '--profiling-funcs', '-sDEFAULT_TO_CXX', '-lc++', '-lc++abi', '--embed-file', f'{(N / "SCHICK.DAT.ndp").as_posix()}@/SCHICK.DAT.ndp', f'@{(BAU / "link.rsp").as_posix()}', '-o', BAU / 'spiel.mjs')
print(aus[:6000])
if rc: sys.exit('Linken fehlgeschlagen')
print(f'{BAU / "spiel.mjs"}: {len(R)} Dateien, {len(WRAP)} Attrappen')
