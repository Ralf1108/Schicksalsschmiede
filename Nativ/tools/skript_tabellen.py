"""Erzeugt aus Nativ/abenteuer/befehle.txt und den Kopfdateien des Spiels die Tabellen der Skriptsprache:
Nativ/abenteuer/skript_tabellen.c, in docs/dsa-script/ befehle.md, namen.md, intern.md und für die Erweiterung editor/vscode/befehle.json.

    python Nativ/tools/skript_tabellen.py                      prüft dabei die festgeschriebenen Fassungen schnittstelle_*.txt
    python Nativ/tools/skript_tabellen.py --festschreiben 1.1  legt die öffentliche Schnittstelle einer neuen Fassung fest"""
import re, sys
from pathlib import Path
N = Path(__file__).resolve().parents[1]; SRC = N / 'src'; DOCS = N.parent / 'docs/dsa-script'

def ascii_(s): return s.translate(str.maketrans({'ä': 'ae', 'ö': 'oe', 'ü': 'ue', 'ß': 'ss'}))   # so vergleicht auch das Spiel
ARTEN = {'gegenstand': 'g', 'talent': 't', 'eigenschaft': 'e', 'zauber': 'z', 'krankheit': 'k', 'blick': 'b', 'kartenart': 'K', 'klang': 's', 'gesicht': 'h', 'bild': 'a', 'fall': 'f', 'musikstück': 'u', 'rastplatz': 'r', 'inventarplatz': 'p'}   # Name der Angabe -> Art, siehe skript_angabearten
VORSATZ = {'gegenstand': 'gegenstände', 'talent': 'talente', 'eigenschaft': 'eigenschaften', 'krankheit': 'krankheiten', 'kartenart': 'kartenarten', 'klang': 'klänge', 'gesicht': 'gesichter', 'bild': 'bilder', 'fall': 'fälle', 'musikstück': 'musikstücke', 'rastplatz': 'rastplätze', 'inventarplatz': 'plätze'}   # Angabe -> Vorsatz ihrer Namen, Gruppen stehen in der Mehrzahl
def fassung(s): h, n = s.split('.'); return int(h) * 100 + int(n)
# Feste Namen zeigen wir mit Umlauten, auch wenn der C-Code ae, oe, ue schreibt (ITEM_KNUEPPEL -> knüppel). Das Spiel vergleicht ohne Umlaute, beide Schreibweisen gelten.
# ue bleibt nach a, e, q (feuer, mauer, blaue), dazu die Ausnahmen.
KEIN_UMLAUT = ('aeolitus', 'statuette')
def umlaute(n):
    def teil(t):
        if any(k in t for k in KEIN_UMLAUT): return t
        t = t.replace('ae', 'ä').replace('oe', 'ö'); t = re.sub(r'(?<![aeq])ue', 'ü', t)
        return {'grosse': 'große'}.get(t, t)
    return re.sub(r'[a-zäöüß]+', lambda m: teil(m[0]), n)

class Eintrag:
    """Zeile aus befehle.txt: [!|-]name [@ab[-bis]] = rest | text.  ! = intern, - = nur lesen"""
    def __init__(s, nr, zeile):
        kopf, _, s.text = zeile.partition('|'); s.text = s.text.strip(); m = re.fullmatch(r'([!-]?)(\S+)(?:\s+@(\d+\.\d+)(?:-(\d+\.\d+))?)?\s*=\s*(.*?)\s*', kopf)
        if not m: raise SystemExit(f'befehle.txt:{nr}: {zeile}')
        s.intern = m[1] == '!'; s.lesen = m[1] == '-'; s.name = m[2]; s.ab = fassung(m[3] or '0.9'); s.bis = fassung(m[4]) if m[4] else 0; s.rest = m[5]; s.gruppe = ''
    def gilt(s, v): return not s.intern and s.ab <= v and (not s.bis or v <= s.bis)
    def c(s): return f'{int(s.intern)}, {s.ab}, {s.bis}'

NUMMERN = {}   # Abschnitt [nummern]
def lies_befehle():
    R = {k: [] for k in ('befehle', 'merker', 'namen', 'truhen', 'ereignisse')}; D = {}; teil = 'befehle'; gruppe = ''
    for nr, z in enumerate((N / 'abenteuer/befehle.txt').read_text(encoding='utf-8').splitlines(), 1):
        z = z.strip()
        if z.startswith('## '): gruppe = z[3:]; continue
        if not z or z.startswith('#'): continue
        if z[0] == '[': teil = z.strip('[]'); continue
        if teil == 'deutsch': k, v = (x.strip() for x in z.split('=')); D[k] = v; continue
        if teil == 'nummern': k, v = (x.strip() for x in z.split('=')); NUMMERN[k] = int(v); continue
        e = Eintrag(nr, z); e.gruppe = gruppe
        if teil == 'befehle':
            m = re.fullmatch(r'(\*?\w+)\s*(\S*)\s*>\s*([-zhit])', e.rest)
            if not m: raise SystemExit(f'befehle.txt:{nr}: {z}')
            e.f, e.muster, e.erg = m.groups(); w = re.search(r'\(([^()]*)\)$', e.text); w = [x.split()[0] for x in w[1].split(', ')] if w else []; n = len(re.sub('[?*]', '', e.muster))
            if not e.intern and len(w) != n and not (len(w) == n + 1 and e.muster[-1] == '*'): raise SystemExit(f'befehle.txt:{nr}: {n} Angaben, aber {len(w)} Namen: {z}')
            e.arten = ''.join(ARTEN.get(x, '-') for x in w[:n])
        elif teil == 'merker': m = re.fullmatch(r'(\S+?)(?:\s+(\d+))?(?:\s+(\d+))?', e.rest); e.f, e.n, e.m = m[1], int(m[2] or 1), int(m[3] or 1)
        elif teil == 'ereignisse': e.rest, _, e.sonst = (x.strip() for x in e.rest.partition('>')); w = e.rest.split(); e.nummer = '' if w[0] == '-' else w[0]; e.angaben = w[1:]
        R[teil].append(e)
    for a in ('befehle', 'merker'):   # derselbe Name nur in getrennten Fassungen
        for i, x in enumerate(R[a]):
            for y in R[a][:i]:
                if ascii_(x.name) == ascii_(y.name) and not (x.bis and x.bis < y.ab or y.bis and y.bis < x.ab): raise SystemExit(f'befehle.txt: {x.name} gibt es doppelt')
    return R, D

def spielmerker():
    """Alle gespeicherten Merker mit Zahlen: name -> (typ, anzahl)"""
    D = {}; d = (SRC / 'datseg.h').read_text(encoding='latin-1')
    for m in re.finditer(r'^extern\s+(?:volatile\s+)?((?:unsigned |signed )?\w+)\s+(gs_\w+)((?:\[[^\]]+\])*)\s*;', d, re.M): D[m[2]] = (m[1], m[3])
    G = {'int8_t': (1, 1), 'signed char': (1, 1), 'uint8_t': (1, 0), 'unsigned char': (1, 0), 'char': (1, 1), 'int16_t': (2, 1), 'uint16_t': (2, 0), 'int32_t': (4, 1), 'uint32_t': (4, 0)}
    return {v: G[D[v][0]] + (D[v][1],) for v in re.findall(r'^STATUS_VAR\([^,]+,[^,]+, (\w+)\)', (SRC / 'datseg_status.h').read_text(encoding='latin-1'), re.M) if v in D and D[v][0] in G}

def deutsch(vorsatz, n, D):
    if f'{vorsatz}.{n}' in D: return D[f'{vorsatz}.{n}']
    if f'*.{n}' in D: return D[f'*.{n}']
    for k, v in D.items():
        if k.startswith('*_') and k.endswith('_*'): n = ('_' + n).replace(k[1:-1], v)[1:]
        elif k.startswith('*_') and n.endswith(k[1:]): n = n[:-len(k) + 1] + v
    return n

def feste_namen(V, D):
    """-> {C-Name: (Skriptname, Wert, intern)}"""
    t = re.sub(r'/\*.*?\*/|//[^\n]*', '', (SRC / 'common.h').read_text(encoding='latin-1') + (N / 'abenteuer/abenteuer.h').read_text(encoding='utf-8'), flags=re.S); A = {}; W = {}
    for e in re.findall(r'\benum\s*\w*\s*\{(.*?)\}', t, re.S):
        naechster = 0
        for n, w in re.findall(r'(?:^|,)\s*([A-Za-z]\w*)\s*(?:=\s*([^,]+))?', e):
            if w.strip():
                try: naechster = eval(w, {}, W)
                except Exception: raise SystemExit(f'Wert von {n} nicht verstanden: {w.strip()}')
            W[n] = naechster; naechster += 1
            p = max((v for v in V if n.startswith(v.rest)), key=lambda v: len(v.rest), default=None)
            if p:
                d = deutsch(p.name, re.sub('_+', '_', n[len(p.rest):].lower()).strip('_'), D)
                if d != '-': A[n] = (f'{p.name}.{d}', W[n], p.intern)
    A |= {c: (n, w, False) for c, n, w in (('NORTH', 'nord', 0), ('EAST', 'ost', 1), ('SOUTH', 'süd', 2), ('WEST', 'west', 3), ('1', 'mit_gesicht', 1), ('0', 'ohne_gesicht', 0))}
    A |= {c: (n, int(re.search(rf'#define {c}\s+(\d+)', t)[1]), True) for c, n in (('KAMPF_ZWEIKAMPF', 'merkmale.zweikampf'), ('KAMPF_LAGER_WILDNIS', 'merkmale.lager_wildnis'), ('KAMPF_LAGER_DUNGEON', 'merkmale.lager_dungeon'), ('STADT_WACHE', 'merkmale.wache'), ('STADT_BREIT', 'merkmale.breit'))}
    A |= {f'{w} /* {n} */': (n, w, False) for n, w in NUMMERN.items()}
    A = {c: (umlaute(n), w, i) for c, (n, w, i) in A.items()}
    gesehen = {}
    for c, (n, _, _) in A.items():
        if gesehen.setdefault(ascii_(n), c) != c: raise SystemExit(f'{n} steht für {gesehen[ascii_(n)]} und {c}')
    unbenutzt = [k for k in D if '*' not in k and not any(k.startswith(v.name + '.') for v in V)]
    if unbenutzt: raise SystemExit(f'[deutsch]: Vorsatz fehlt: {unbenutzt}')
    return A

def schnittstelle(R, A, v):
    """Alles Öffentliche der Fassung v, eine Zeile je Zusage"""
    Z = [f'befehl {e.name} {e.muster or "-"} > {e.erg}' for e in R['befehle'] if e.gilt(v)]
    Z += [f'merker {e.name} {e.n} {e.m}{" lesen" if e.lesen else ""}' for e in R['merker'] if e.gilt(v)]
    Z += [f'ereignis {e.name} {e.nummer or "-"} {" ".join(e.angaben)}{" > " + e.sonst if e.sonst else ""}'.rstrip() for e in R['ereignisse'] if e.gilt(v)]
    Z += [f'truhenteil {e.name}' for e in R['truhen'] if e.gilt(v)]
    return [ascii_(z) for z in Z + [f'name {n} = {w}' for n, w, intern in A.values() if not intern]]

def pruefe_fassungen(R, A):
    for p in sorted((N / 'abenteuer').glob('schnittstelle_*.txt')):
        v = p.stem.split('_')[1]; alt = set(p.read_text(encoding='utf-8').splitlines()[1:]); neu = set(schnittstelle(R, A, fassung(v)))
        fehlt = sorted(alt - neu); zuviel = sorted(z for z in neu - alt if not z.startswith('name '))   # neue feste Namen stören niemanden
        if fehlt or zuviel: raise SystemExit(f'Die Schnittstelle {v} ist festgeschrieben.\n' + ''.join(f'  fehlt oder geändert: {z}\n' for z in fehlt) + ''.join(f'  neu, braucht @<Fassung>: {z}\n' for z in zuviel))

def beschreibung(R, A, GS, T):
    KOPF = 'Erzeugt von `Nativ/tools/skript_tabellen.py` aus `Nativ/abenteuer/befehle.txt`, nicht von Hand ändern. `ä` und `ae`, `ö` und `oe`, `ü` und `ue`, `ß` und `ss` sind in Namen gleich.'
    def seit(e): return (f' (ab {e.ab // 100}.{e.ab % 100})' if e.ab > 9 else '') + (f' (bis {e.bis // 100}.{e.bis % 100})' if e.bis else '')
    def befehle(L):
        Z = []; g = None
        for e in L:
            if e.gruppe != g: Z += ['', f'## {e.gruppe}', '', '| Befehl | Ergebnis | Wirkung |', '|---|---|---|']; g = e.gruppe
            m = re.match(r'(.*?)\s*\(([^()]*)\)$', e.text); w = m[2] if m else ''; i = e.muster.find('?'); w = w if i < 0 or ' ...' in w else ', '.join(w.split(', ')[:i]) + ' [, ' + ', '.join(w.split(', ')[i:]) + ']'; Z.append(f'| `{e.name}({w})`{seit(e)} | {dict(zip("-zhit", ("", "Zahl", "Held", "Held", "Text")))[e.erg]} | {m[1] if m else e.text} |')
        return Z
    def held(e): return e.name.startswith('held.') and e.n == 7
    def merker(L): return ['| Merker | Bedeutung |', '|---|---|'] + [f'| `{"wer." + e.name[5:] + ("[j]" if e.m > 1 else "") if e.name.startswith("held.") and e.n == 7 else e.name + ("[i, j]" if e.m > 1 else "[i]" if e.n > 1 else "")}`{seit(e)} | {"nur lesen. " if e.lesen else ""}{e.text} |' for e in L]
    oeffentlich, innen = ([e for e in R['befehle'] if e.intern == i] for i in (False, True))
    D = ['# Befehle und Merker', '', KOPF, '', 'Alles hier gehört zur öffentlichen Schnittstelle, siehe [versionen.md](versionen.md). Einführung: [sprache.md](sprache.md), feste Namen wie `gegenstände.seil`: [namen.md](namen.md).', *befehle(oeffentlich)]
    D += ['', '## Merker', '', 'Lesen und setzen wie eine Variable. Bei „nur lesen“ meldet das Spiel ein Setzen beim Laden als Fehler, dafür gibt es Befehle: `versetze`, `zeit`, `schaden`, `heilung`.', '', *merker([e for e in R['merker'] if not e.intern and not held(e)]), '', '## Werte eines Helden', '', 'Hängen mit einem Punkt an dem Namen, der den Helden hält: `wer.le`, `wer.talent[talente.klettern]`. `wer` steht hier für einen beliebigen Namen, etwa aus `für jeden wer`, `wer = wähle_held(...)` oder dem Ereignis `bei gegenstand_benutzt (wer)`. Der Begleiter steht auf Platz 6: `zahl begleiter_platz = 6`, dann `begleiter_platz.le`.', '', *[z.replace('| Merker |', '| Wert |') for z in merker([e for e in R['merker'] if not e.intern and held(e)])], '', '## Fertige Truhenteile', '', 'Für `öffnen` und `falle` in einer [Truhe](sprache.md#truhen). Schaden trifft den ersten handlungsfähigen Helden.', '', '| Teil | Wirkung |', '|---|---|', *[f'| `{e.name}` | {e.text} |' for e in T], '']
    (DOCS / 'befehle.md').write_text('\n'.join(D), encoding='utf-8', newline='\n')
    D = ['# Feste Namen', '', KOPF, '', 'Sie stehen für Nummern des Spiels: `gegenstände.seil` statt 121. Im Skript gehen nur die Namen, eine Zahl an ihrer Stelle ist ein Fehler (außer bei der Blickrichtung).', '', 'Was hinter einem Namen steckt (Probe eines Talents, Wirkung eines Zaubers, Werte und Bild eines Gegenstands, Porträt), zeigt der Editor, wenn die Maus darüber steht: [Im Editor](editor.md).', '']; G = {}
    for n, w, intern in A.values():
        if not intern: G.setdefault(n.partition('.')[0] if '.' in n else '', []).append((w, n))
    for g, L in G.items(): D += [f'## {g or "Ohne Vorsatz"}', '', ', '.join(f'`{n}` {w}' for w, n in sorted(L)), '']
    (DOCS / 'namen.md').write_text('\n'.join(D), encoding='utf-8', newline='\n')
    MARKE = '<!-- Ab hier erzeugt von Nativ/tools/skript_tabellen.py -->'; hand, _, _ = (DOCS / 'intern.md').read_text(encoding='utf-8').partition(MARKE)
    D = [hand + MARKE, *[z.replace('## ', '## Innere Befehle: ') for z in befehle(innen)]]
    D += ['', '## Innere Merker', '', f'Dazu kommen alle {len(GS)} gespeicherten Merker des Spiels unter ihrem Namen `gs_...` (`Nativ/src/datseg_status.h`).', '', *merker([e for e in R['merker'] if e.intern]), '', '## Innere feste Namen', '']
    G = {}
    for n, w, intern in A.values():
        if intern: G.setdefault(n.partition('.')[0], []).append((w, n))
    for g, L in G.items(): D += [f'**{g}:** ' + ', '.join(f'`{n}` {w}' for w, n in sorted(L)), '']
    (DOCS / 'intern.md').write_text('\n'.join(D), encoding='utf-8', newline='\n')
    for datei, intern in (('ereignisse.md', False), ('intern.md', True)):   # die Tabellen der Ereignisse sind von Hand
        soll = {e.name for e in R['ereignisse'] if e.intern == intern}; ist = set(re.findall(r'(?m)^\| `(\w+)` \|(?:[^|\n]*\|){4}$', (DOCS / datei).read_text(encoding='utf-8')))
        if soll != ist: print(f'{datei}: Ereignisse fehlen oder sind zu viel: {sorted(soll ^ ist)}')

def beispiele(R):
    """editor/vscode/hilfe/beispiele.txt -> {art: {name ohne Umlaute: Text}}, für die Hilfe unter der Maus"""
    gibt = {'befehl': {ascii_(e.name) for e in R['befehle']}, 'ereignis': {ascii_(e.name) for e in R['ereignisse']}}; D = {}
    for stueck in re.split(r'(?m)^== ', (N.parent / 'editor/vscode/hilfe/beispiele.txt').read_text(encoding='utf-8'))[1:]:
        kopf, _, text = stueck.partition('\n'); art, name = kopf.split(); name = ascii_(name)
        if name not in gibt.get(art, {name}) or name in D.setdefault(art, {}): raise SystemExit(f'beispiele.txt: {kopf}: unbekannt oder doppelt')
        D[art][name] = text.strip('\n')
    return D

def editor(R, A):
    """Liste aller Befehle, Merker, Ereignisse und Namen für die Erweiterung in editor/vscode/ (Vorschläge und Hilfe)"""
    import json
    def f(v): return f'{v // 100}.{v % 100}' if v else ''
    def grund(e): return {'name': e.name, 'ab': f(e.ab), 'bis': f(e.bis), 'intern': e.intern}
    B = []
    for e in R['befehle']:
        m = re.match(r'(.*?)\s*\(([^()]*)\)$', e.text); w = m[2].split(', ') if m and m[2] else []; n = len(re.sub('[?*]', '', e.muster)); i = e.muster.find('?')
        B.append(grund(e) | {'angaben': w, 'pflicht': n if i < 0 else len(re.sub('[?*]', '', e.muster[:i])), 'mehr': e.muster.endswith('*'), 'ergebnis': {'-': '', 'z': 'Zahl', 'h': 'Held', 'i': 'Zahl', 't': 'Text'}[e.erg],
                              'text': m[1] if m else e.text, 'gruppe': e.gruppe})
    M = [grund(e) | {'text': e.text, 'lesen': e.lesen, 'anzahl': [e.n, e.m]} for e in R['merker']]
    W = {}
    for z in (DOCS / 'ereignisse.md').read_text(encoding='utf-8').splitlines() + (DOCS / 'intern.md').read_text(encoding='utf-8').splitlines():
        m = re.fullmatch(r'\| `(\w+)` \|([^|]*)\|([^|]*)\|([^|]*)\|([^|]*)\|', z)
        if m: W[m[1]] = [x.strip() for x in m.groups()[1:]]
    E = [grund(e) | {'nummer': e.nummer, 'angaben': e.angaben, 'sonst': e.sonst} | dict(zip(('nummer_text', 'angaben_text', 'wann', 'ergebnis'), W.get(e.name, ['', '', e.text, '']))) for e in R['ereignisse']]
    G = {}
    for n, w, intern in A.values():
        if '.' in n: g, _, k = n.partition('.'); G.setdefault(g, []).append([k, w, intern])
    D = {'erzeugt': 'Nativ/tools/skript_tabellen.py aus Nativ/abenteuer/befehle.txt, nicht von Hand ändern', 'befehle': B, 'merker': M, 'ereignisse': E,
         'namen': {g: sorted(L, key=lambda x: (x[1], x[0])) for g, L in G.items()}, 'truhenteile': [grund(e) | {'text': e.text} for e in R['truhen']]}
    # selbst geschriebene Hilfe zu den festen Namen (editor/vscode/hilfe/*.json), gegenstaende_1/_2 werden eins
    I = {}
    for f in sorted((N.parent / 'editor/vscode/hilfe').glob('*.json')):
        I.setdefault(f.stem.split('_')[0] if f.stem.startswith('gegenstaende') else f.stem, {}).update(json.loads(f.read_text(encoding='utf-8')))
    D['inhalt'] = I
    D['beispiele'] = beispiele(R)
    (N.parent / 'editor/vscode').mkdir(parents=True, exist_ok=True)
    (N.parent / 'editor/vscode/befehle.json').write_text(json.dumps(D, ensure_ascii=False, indent=0), encoding='utf-8', newline='\n')

def main():
    R, D = lies_befehle(); B, M, V, T, E = (R[k] for k in ('befehle', 'merker', 'namen', 'truhen', 'ereignisse')); GS = spielmerker(); A = feste_namen(V, D)
    if len(sys.argv) == 3 and sys.argv[1] == '--festschreiben':
        v = sys.argv[2]; p = N / f'abenteuer/schnittstelle_{v}.txt'
        if p.exists(): raise SystemExit(f'{p.name} gibt es schon und ändert sich nicht mehr')
        Z = schnittstelle(R, A, fassung(v)); p.write_text('\n'.join([f'# DSA Script {v}, festgeschrieben. Nicht ändern. Geprüft von Nativ/tools/skript_tabellen.py', *Z, '']), encoding='utf-8', newline='\n'); print(f'{p.name}: {len(Z)} Zusagen')
    pruefe_fassungen(R, A)
    KOPF = [f'#include "{h}"' for h in ('v302de.h', 'common.h', 'abenteuer.h', 'skript.h')]
    ABENTEUER = {f'seg{i:03d}.h' for i in (*range(68, 74), *range(77, 92), *range(109, 119))}
    braucht = {b.f for b in B if b.f[0] != '*'} | {e.rest for e in T}
    for h in sorted(SRC.glob('seg*.h')):
        if h.name not in ABENTEUER and braucht & set(re.findall(r'\b(\w+)\s*\(', h.read_text(encoding='latin-1'))): KOPF.append(f'#include "{h.name}"')
    Z = ['/* Automatisch erzeugt von Nativ/tools/skript_tabellen.py aus befehle.txt, datseg_status.h und common.h. Nicht von Hand aendern. */', *KOPF, '',
         '#define H(i) ((i) < 0 ? NULL : get_hero(i))', '#define HP(p) ((p) ? (int32_t)((struct struct_hero *)(p) - g_heroes) : -1)', '#define T(w) ((w) ? skript_text(w) : NULL)', '']
    L = []
    for k, e in enumerate(M):
        zeiger = e.f[0] == '*'; c = e.f.lstrip('*')
        if zeiger: Z.append(f'static int32_t l{k}(int i, int j) {{ return HP({c}); }} static void s{k}(int i, int j, int32_t w) {{ *(struct struct_hero **)&{c} = H(w); }}')
        else: Z.append(f'static int32_t l{k}(int i, int j) {{ return {c}; }} static void s{k}(int i, int j, int32_t w) {{ {c} = w; }}')
        L.append(f'\t{{ "{ascii_(e.name)}", NULL, {e.n * e.m}, 0, 0, {e.m}, l{k}, s{k}, {e.c()}, {int(e.lesen)} }},')
    for v, (g, s, dim) in GS.items(): L.append(f'\t{{ "{v}", (void *){v if dim else "&" + v}, sizeof({v}) / {g}, {g}, {s}, 1, NULL, NULL, 1, 9, 0 }},')
    Z += ['', '/* am Ende intern, ab, bis: siehe skript.h */', 'const struct skript_merker skript_merker_liste[] = {', *L, '\t{ NULL }', '};', '', 'const struct skript_name skript_namen[] = {']
    Z += [f'\t{{ "{n}", {c}, {i} }},' for n, c, i in sorted(((ascii_(n), c, int(i)) for c, (n, _, i) in A.items()), key=lambda z: z[0].encode())]
    U = sorted({n for _, (n, _, _) in A.items() if ascii_(n) != n} | {n.split('.')[0] for _, (n, _, _) in A.items() if '.' in n and ascii_(n.split('.')[0]) != n.split('.')[0]})
    Z += ['};', 'const int skript_namen_anzahl = sizeof(skript_namen) / sizeof(skript_namen[0]);', '', '/* fuer Meldungen: feste Namen und ihre Gruppen, wie man sie schreibt (skript_mit_umlauten) */', 'const char *const skript_umlautnamen[][2] = {', *[f'\t{{ "{ascii_(n)}", "{n}" }},' for n in U], '\t{ NULL, NULL }', '};', '', 'const struct skript_truhenteil skript_truhenteile[] = {', *[f'\t{{ "{ascii_(e.name)}", (void (*)(void)){e.rest} }},' for e in T], '\t{ NULL }', '};', '']
    W = {}
    for n, w, _ in A.values(): W.setdefault(n.partition('.')[0], []).append(w)
    W['blick'] = [0, 3]
    Z += ['/* Arten der Angaben: Buchstabe, Vorsatz der Namen, kleinster und groesster Wert */', 'const struct skript_angabeart skript_angabearten[] = {', *[f'\t{{ \'{b}\', "{ascii_(VORSATZ.get(v, v))}", {min(W[VORSATZ.get(v, v)])}, {max(W[VORSATZ.get(v, v)])} }},' for v, b in ARTEN.items()], '\t{ 0 }', '};', '']
    P = []
    for k, b in enumerate(B):
        if b.f[0] == '*': f = 'bf_' + b.f[1:]; Z.append(f'int32_t {f}(int n, const int32_t *w);')
        else:
            f = f'b{k}'; arg = [{'z': 'w[%d]', 'h': 'get_hero(w[%d])', 'H': 'H(w[%d])', 't': 'skript_text(w[%d])', 'T': 'T(w[%d])', 'm': 'skript_merker_zeiger(w[%d])'}[x] % i for i, x in enumerate(b.muster)]
            ruf = f'{b.f}({", ".join(arg)})'; Z.append(f'static int32_t {f}(int n, const int32_t *w) {{ ' + {'-': f'{ruf}; return 0;', 'z': f'return {ruf};', 'i': f'return {ruf};', 'h': f'return HP({ruf});', 't': f'return skript_text_neu((char *){ruf});'}[b.erg] + ' }')
        P.append(f'\t{{ "{ascii_(b.name)}", "{b.muster}", {f}, {b.c()}, "{b.arten}", \'{b.erg}\' }},')
    PROBE = ['#ifdef SKRIPT_PRUEFUNG\t/* nur Tests: ein Befehl, den es erst ab 1.1 gibt, und einer, der in 2.0 etwas anderes tut */', 'static int32_t p1(int n, const int32_t *w) { return 1; } static int32_t p2(int n, const int32_t *w) { return 2; }', '#endif']
    Z += ['', *PROBE, '', 'const struct skript_befehl skript_befehle[] = {', *P, '#ifdef SKRIPT_PRUEFUNG', '\t{ "probe_neu", "", p1, 0, 100, 0, "", \'z\' }, { "probe_alt", "", p1, 0, 9, 100, "", \'z\' }, { "probe_alt", "", p2, 0, 200, 0, "", \'z\' },', '#endif', '\t{ NULL }', '};', '']
    Z += ['/* Nummer ja/nein, Zahl der Angaben, intern, ab, bis, erwartet ein Ergebnis, Ergebnis ohne zurueck */', 'const struct skript_ereignisart skript_ereignisarten[EV_ZAHL] = {', *[f'\t[EV_{ascii_(e.name)}] = {{ {int(bool(e.nummer))}, {len(e.angaben)}, {e.c()}, {int(bool(e.sonst))}, {e.sonst or 0} }},' for e in E], '};', '']
    (N / 'abenteuer/skript_tabellen.c').write_text('\n'.join(Z), encoding='utf-8', newline='\n')
    beschreibung(R, A, GS, T)
    editor(R, A)
    print(f'{len(B)} Befehle, {len(M)} + {len(GS)} Merker, {len(E)} Ereignisse, {len(A)} Namen; intern: {sum(b.intern for b in B)} Befehle, {sum(m.intern for m in M)} + {len(GS)} Merker, {sum(e.intern for e in E)} Ereignisse')
if __name__ == '__main__': main()
