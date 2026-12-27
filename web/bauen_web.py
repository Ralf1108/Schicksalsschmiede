#!/usr/bin/env python3
"""Baut die Browser-Fassung (WebAssembly) aus Nativ/ mit Emscripten.

    python web/bauen_web.py [--stufe 0|1|2] [--debug] [--oeffentlich]

--oeffentlich: nur Abenteuer und Dateien, die im Repo eingecheckt sind (keine privaten), nach web/pages/ statt web/dist/.

Emscripten: EMSDK=<Ordner> oder ../emsdk neben diesem Repo. Ergebnis: web/dist/ (statische Dateien, ohne Spieldaten)."""
import argparse, json, os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

WEB = Path(__file__).resolve().parent; ROOT = WEB.parent; N = ROOT / 'Nativ'
EMSDK = Path(os.environ.get('EMSDK') or next((p for p in (ROOT / 'Compiler' / 'emsdk', ROOT.parent / 'emsdk') if p.exists()), ROOT / 'Compiler' / 'emsdk')); EM = EMSDK / 'upstream' / 'emscripten'
A = argparse.ArgumentParser(); A.add_argument('--stufe', type=int, default=2); A.add_argument('--debug', action='store_true'); A.add_argument('--oeffentlich', action='store_true'); a = A.parse_args()
BAU = WEB / 'build' / f'stufe{a.stufe}{"d" if a.debug else ""}'; DIST = WEB / ('pages' if a.oeffentlich else 'dist')
if a.oeffentlich: shutil.rmtree(DIST, ignore_errors=True)
BAU.mkdir(parents=True, exist_ok=True); DIST.mkdir(exist_ok=True)
ENV = {**os.environ, 'EM_CONFIG': str(EMSDK / '.emscripten')}
OPT = ['-O1', '-g2'] if a.debug else ['-O2']

def emcc(*args, cxx=False):
    r = subprocess.run([sys.executable, str(EM / ('em++.py' if cxx else 'emcc.py')), *map(str, args)], capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    return r.returncode, r.stdout + r.stderr

SPIEL = ['-std=gnu99', *OPT, '-fno-strict-overflow', '-fno-strict-aliasing', '-fpack-struct=1', '-fsigned-char', '-w', '-Werror=incompatible-function-pointer-types',
         '-Wno-implicit-function-declaration', '-Wno-int-conversion', '-Wno-incompatible-pointer-types', '-Wno-return-type', f'-DFIX_BUGS={a.stufe}', '-DSKIP_COPY_PROTECTION=1', f'-I{N}/src', f'-I{N}/src/AIL', f'-I{N}/platform', f'-I{N}/abenteuer', '-sUSE_SDL=2']
PLAT = [*OPT, f'-I{N}/src', f'-I{N}/platform', f'-I{N}/third_party/dbopl', '-sUSE_SDL=2']
J = [(p, SPIEL, False) for d in ('src', 'abenteuer') for p in sorted((N / d).glob('*.c'))]
J += [(N / 'platform/vgalib.c', ['-std=gnu99', *PLAT], False), (N / 'third_party/stb_vorbis/stb_vorbis.c', [*OPT, '-w'], False)]
J += [(N / x, PLAT, True) for x in ('third_party/dbopl/dbopl.cpp', 'platform/dsa_platform_sdl2.cpp', 'platform/dsa_intro.cpp')]
sys.path.insert(0, str(N / 'tools')); import module
if a.stufe == 2: J = [j for j in J if j[0].stem not in module.ABENTEUER]; SPIEL.append(module.SCHALTER)   # die Schicksalsklinge kommt als Skript
KOPF = max(p.stat().st_mtime for d in ('src', 'abenteuer', 'platform', 'third_party/dbopl') for p in (N / d).glob('*.h'))

def uebersetze(j):
    p, flags, cxx = j; o = BAU / (p.stem + '.o')
    if o.exists() and o.stat().st_mtime > max(KOPF, p.stat().st_mtime): return o, 0, ''
    rc, aus = emcc(*flags, '-c', p, '-o', o, cxx=cxx); return o, rc, aus

first = uebersetze(J[0])   # laedt beim ersten Mal SDL2 in den Cache
with ThreadPoolExecutor(os.cpu_count()) as ex: R = list(ex.map(uebersetze, J))
F = [(o, aus) for o, rc, aus in R if rc]
for o, aus in F: print(f'--- {o.stem}\n{aus[:3000]}')
if F: sys.exit(f'{len(F)} von {len(R)} Dateien fehlerhaft')
LINK = [*OPT, '-sUSE_SDL=2', '-sASYNCIFY', '-sASYNCIFY_STACK_SIZE=131072', '-sSTACK_SIZE=2097152', '-sINITIAL_MEMORY=134217728', '-sALLOW_MEMORY_GROWTH', '-sFORCE_FILESYSTEM', '-sINVOKE_RUN=0',
        '-sEXIT_RUNTIME=1', '-sMODULARIZE', '-sEXPORT_NAME=Schick', '-sENVIRONMENT=web', '-lidbfs.js', '-sEXPORTED_RUNTIME_METHODS=FS,IDBFS,callMain,ENV,ccall', '-sEXPORTED_FUNCTIONS=_main', '--profiling-funcs']
LINK += ['--embed-file', f'{(N / "SCHICK.DAT.ndp").as_posix()}@/SCHICK.DAT.ndp']   # Textkorrekturen fürs Spielarchiv (dsa_platform_archive)
if a.debug: LINK += ['-sASSERTIONS=1']
rsp = BAU / 'objekte.rsp'; rsp.write_text('\n'.join(f'"{o.as_posix()}"' for o, _, _ in R))
rc, aus = emcc(*LINK, f'@{rsp.as_posix()}', '-o', DIST / 'schick.js', cxx=True)
print(aus[:6000])
if rc: sys.exit('Linken fehlgeschlagen')
for p in (WEB / 'seite').iterdir(): shutil.copy(p, DIST / p.name)
# Probenlog: die Deutung der PROBEN.CSV kommt unverändert aus der Browserfassung des Hauptprojekts, so bleibt sie ohne Kopie auf dessen Stand
q = (ROOT / 'Browser' / 'src_web' / 'index.html').read_text(encoding='utf-8'); von, bis = q.find('const PROBEN_STAMMDATEN = {'), q.find('const probenFensterEl = ')
if not 0 <= von < bis or 'function parsiereProbenCsv(' not in q[von:bis]: sys.exit('Browser/src_web/index.html ist umgebaut: Stelle mit parsiereProbenCsv in bauen_web.py anpassen')
(DIST / 'proben_kern.js').write_text("// Aus Browser/src_web/index.html des Hauptprojekts (MeowMuhMuhCow/schicksalsklinge), GPL 3. Nicht von Hand ändern\n'use strict';\nconst ProbenKern = (() => {\n" + q[von:bis] + '\nreturn { lesen: parsiereProbenCsv };\n})();\n', encoding='utf-8')
# Editor neben dem Spiel: Monaco (web/editor, npm install), Kern und Befehlsliste der Erweiterung für VS Code
MONACO = WEB / 'editor' / 'node_modules' / 'monaco-editor' / 'min' / 'vs'
if MONACO.exists(): shutil.copytree(MONACO, DIST / 'monaco' / 'vs', dirs_exist_ok=True)
else: print('Hinweis: Monaco fehlt, der Editor geht nicht. Abhilfe: npm install in web/editor')
(DIST / 'editor').mkdir(exist_ok=True)
for n in ('kern.js', 'befehle.json'): shutil.copy(ROOT / 'editor' / 'vscode' / n, DIST / 'editor' / n)
shutil.copy(ROOT / 'abenteuer' / 'nutzung.mjs', DIST / 'editor' / 'nutzung.js')   # nutzung.json im Browser neu schreiben; .js, weil nicht jeder Server .mjs als JavaScript ausliefert
shutil.copy(ROOT / 'editor' / 'vscode' / 'snippets' / 'dsa-script.json', DIST / 'editor' / 'snippets.json')   # Vorlagen für den Editor
# Abenteuer: jeder Ordner in abenteuer/ mit Skripten, Titel aus der Zeile abenteuer "..."
shutil.rmtree(DIST / 'abenteuer', ignore_errors=True); LISTE = []
for d in sorted((ROOT / 'abenteuer').iterdir()):
    dateien = sorted(p.name for p in d.iterdir() if p.is_file()) if d.is_dir() else []
    dateien += sorted(p.relative_to(d).as_posix() for u in d.iterdir() if u.is_dir() and u.name != 'quelle' for p in u.rglob('*') if p.is_file() and len(p.relative_to(d).parts) <= 4) if d.is_dir() else []   # Bildersatz einer Stadt, bilder/ mit bilder/wand/, quelle/ nur zum Bauen
    if a.oeffentlich:   # nur, was im Repo steht: private Abenteuer und lokale Dateien bleiben draußen
        im_repo = set(subprocess.run(['git', 'ls-files', '--', f'abenteuer/{d.name}'], cwd=ROOT, capture_output=True, text=True, encoding='utf-8').stdout.split('\n'))
        dateien = [n for n in dateien if f'abenteuer/{d.name}/{n}' in im_repo]
    dateien = [n for n in dateien if not n.startswith(('andere/', 'meta/versionen.json'))]   # Lösung, Tests und Versionen nur für die Werkzeuge
    if 'start.abt' not in dateien: continue
    start = (d / 'start.abt').read_text(encoding='utf-8')   # Einstieg jedes Abenteuers
    if a.stufe < 2 and d.name == 'schicksalsklinge': dateien = [n for n in dateien if not n.endswith('.abt')]   # Stufe 0 und 1: C-Code, die Skripte enthalten alle Korrekturen
    t = m[1] if (m := re.search(r'^abenteuer "(.+)"', start, re.M)) else None
    g = m[1] if (m := re.search(r'^ergänzt "(.+)"', start, re.M)) else None   # baut auf einem anderen Abenteuer auf
    (DIST / 'abenteuer' / d.name).mkdir(parents=True)
    for n in dateien: (DIST / 'abenteuer' / d.name / n).parent.mkdir(parents=True, exist_ok=True); shutil.copy(d / n, DIST / 'abenteuer' / d.name / n)
    LISTE.append({'ordner': d.name, 'titel': t or ('Die Schicksalsklinge' if not g else f'{d.name} (ergänzt {g})'), 'eigen': bool(t), 'ergaenzt': g, 'dateien': dateien})
LISTE.sort(key=lambda a: (a['eigen'], bool(a['ergaenzt']))); (DIST / 'abenteuer' / 'liste.json').write_text(json.dumps(LISTE, ensure_ascii=False, indent=1), encoding='utf-8')
for p in sorted(p for p in DIST.rglob('*') if p.is_file() and 'monaco' not in p.parts): print(f'{p.relative_to(DIST).as_posix():40} {p.stat().st_size:>10,}')
