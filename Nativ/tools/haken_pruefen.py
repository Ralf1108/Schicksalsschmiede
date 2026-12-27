"""Prueft, dass der Borland-Compiler in Quelle/ dasselbe sieht wie beim Hauptprojekt.

    python Nativ/tools/haken_pruefen.py [Stand des Hauptprojekts, sonst main]

Setzt die Makros aus haken.h so ein, wie Borland sie sieht (meist: nichts), entfernt Kommentare und vergleicht die
Woerter jeder Datei. "nur Klammern" heisst: gleich bis auf Klammern, die ein Haken braucht. Ob sie etwas aendern, zeigt
nur ein Blick in den Diff."""
import re, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
STAND = sys.argv[1] if len(sys.argv) > 1 else 'main'
LEER = re.compile(r'\b(?:NATIV|NATIV_WERT|SKRIPT_[A-Z_]+)\(')
WOERTER = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|\w+|\S')
KOMMENTAR = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|/\*.*?\*/|//[^\n]*', re.S)
WERTE = {'ITEM_ID__PLATZ': '254', 'MONSTER_ID__PLATZ': '78', 'TOWN_TEX__PLATZ': '6', 'SPIELSTAND_SCHREIBEN': 'save_game_state'}

def borland(t):
    t = KOMMENTAR.sub(lambda m: m[0] if m[0][0] in '"\'' else ' ', t)
    t = t.replace('#include "haken.h"', '').replace('#if !defined(__BORLANDC__)\n#include "abenteuer.h"\n#endif', '')
    while m := LEER.search(t):
        tiefe, i = 0, m.end() - 1
        for w in WOERTER.finditer(t, i):   # Texte zaehlen nicht mit, auch wenn Klammern darin stehen
            tiefe += (w[0] == '(') - (w[0] == ')')
            if not tiefe: i = w.end(); break
        t = t[:m.start()] + ' ' + t[i:]
    t = re.sub(r'MONSTER_GENUS\((\w+)\)', r'g_monster_name_genders[\1]', t)
    w = ' '.join(WERTE.get(w, w) for w in WOERTER.findall(t))
    return w.replace('( 254 + 1 )', '255').replace('( 78 + 1 )', '79').replace('6 - 1', '5').split(' ')

KLAMMERN = {'(', ')', '{', '}'}
sys.stdout.reconfigure(encoding='utf-8')
anders = klammern = dateien = 0
for zeile in subprocess.run(['git', 'diff', '--name-status', STAND, '--', 'Quelle'], cwd=ROOT, capture_output=True, text=True, check=True).stdout.splitlines():
    art, name = zeile.split('\t')
    if art == 'A': print(f'neu: {name}'); continue
    dateien += 1
    alt = borland(subprocess.run(['git', 'show', f'{STAND}:{name}'], cwd=ROOT, capture_output=True, check=True).stdout.decode('latin1'))
    neu = borland((ROOT / name).read_bytes().decode('latin1'))
    if alt == neu: continue
    if [w for w in alt if w not in KLAMMERN] == [w for w in neu if w not in KLAMMERN]: klammern += 1; print(f'nur Klammern: {name}'); continue
    anders += 1; i = next((i for i, (a, b) in enumerate(zip(alt, neu)) if a != b), min(len(alt), len(neu)))
    print(f'ANDERS: {name}\n  Hauptprojekt: {" ".join(alt[i-5:i+12])}\n  hier:         {" ".join(neu[i-5:i+12])}')
print(f'{dateien} Dateien geändert, für Borland anders: {anders}, nur Klammern: {klammern}')
sys.exit(1 if anders else 0)
