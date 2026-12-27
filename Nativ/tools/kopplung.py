#!/usr/bin/env python3
"""Misst, wo der Originalcode fest mit dem Abenteuer "Schicksalsklinge" verbunden ist.

Seit dem 27.12.2026 nur noch zum Nachschlagen: Der Originalcode steht wieder ueberall in Quelle/ und wird beim Spielen von
einem Skript umgangen (Quelle/haken.h). Die Zaehler stehen deshalb nicht mehr auf 0. Stattdessen: haken_pruefen.py

    python Nativ/tools/kopplung.py            Zusammenfassung
    python Nativ/tools/kopplung.py --liste    dazu jede Fundstelle (Datei:Zeile)
    python Nativ/tools/kopplung.py --api      Engine-Funktionen, die das Abenteuer benutzt

Einordnung der Module: docs/modularisierung.md
gs_in_academy zaehlt nicht: der Wert 99 heisst fuer die Zauberregeln nur "Analues erkennt alles"."""
import collections, re, sys
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "src"
ABENTEUER = {f"{i:03d}" for i in (*range(68, 74), *range(77, 92), *range(109, 119))}

KONSTANTEN = re.compile(r"\b((?:TOWN_ID|DUNGEON_ID|FIGHT_ID|INFORMER_ID|LROUTE_ID|SEA_ROUTE_ID)_(?!NONE\b|_)\w+"
                        r"|NPC_(?:NARIELL|HARIKA|CURIAN|ARDORA|GARSVIK|ERWO)|MONSTER_ID_(?!NONE\b|_)\w+)")
MERKER = re.compile(r"\b(gs_(?:dng\d\d|tevent\d|teventu|daspota|quest_|unicorn|swafnild|olvir|tiomar|treasure_maps|find_hyggelik"
                    r"|got_main_quest|orcdocument|debtbook|deathtrap|drug_timer|academy)\w*)")


def ohne_kommentare(t):
    t = re.sub(r"/\*.*?\*/", lambda m: "\n" * m[0].count("\n"), t, flags=re.S)
    return re.sub(r"//.*", "", t)


def nur_nativ(t):
    """Borland-Zweige und die Testfassung (FIX_TESTCHANCEN) leeren, Zeilennummern bleiben."""
    aus, stapel = [], []            # je #if: True = Zeilen gelten, False = nicht, None = unbekannt (gilt)
    for z in t.split("\n"):
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|else|elif|endif)\b(.*)", z)
        if m:
            b = m[2].replace(" ", "")
            if m[1] in ("if", "ifdef", "ifndef"):
                stapel.append(False if b in ("defined(__BORLANDC__)", "FIX_TESTCHANCEN") or m[1] == "ifdef" and b == "__BORLANDC__"
                              else True if b in ("!defined(__BORLANDC__)", "!FIX_TESTCHANCEN") or m[1] == "ifndef" and b == "__BORLANDC__" else None)
            elif m[1] in ("else", "elif") and stapel[-1] is not None:
                stapel[-1] = not stapel[-1]
            elif m[1] == "endif":
                stapel.pop()
            aus.append("")
        else:
            aus.append("" if False in stapel else z)
    return "\n".join(aus)


T = {p.stem[3:]: nur_nativ(ohne_kommentare(p.read_text(encoding="latin-1"))) for p in sorted(SRC.glob("seg*.c"))}
# erzeugter Tabellenlader: kein von Hand geschriebener Zugriff
T["002"] = re.sub(r"static void schick_load_tables_from_exe.*?\n}\n", lambda m: "\n" * m[0].count("\n"), T["002"], flags=re.S)
DEF = {}
for n, t in T.items():
    for m in re.finditer(r"^(?:static )?[a-z][\w \*]*?\b(\w+)\([^;{]*\)\s*\{", t, re.M):
        DEF.setdefault(m[1], n)

F = collections.defaultdict(list)
for n, t in T.items():
    if n in ABENTEUER:
        continue
    for z, zeile in enumerate(t.split("\n"), 1):
        for w in re.findall(r"\b\w+\b", zeile):
            if DEF.get(w) in ABENTEUER:
                F["Funktionen des Abenteuers"].append((n, z, w))
        F["feste Orte, Kaempfe, Personen, Monster"] += [(n, z, w) for w in KONSTANTEN.findall(zeile)]
        F["Merker der Handlung"] += [(n, z, w) for w in MERKER.findall(zeile)]

print(f"Zeilen: Abenteuer {sum(T[n].count(chr(10)) for n in ABENTEUER)}, Basissystem {sum(t.count(chr(10)) for n, t in T.items() if n not in ABENTEUER)}")
for art, L in F.items():
    c = collections.Counter(n for n, _, _ in L)
    print(f"\n{art}: {len(L)} Stellen in {len(c)} Modulen, {len({w for *_, w in L})} verschiedene Namen")
    print("  " + ", ".join(f"seg{n}:{k}" for n, k in c.most_common()))
    if "--liste" in sys.argv:
        for n, z, w in L:
            print(f"    Nativ/src/seg{n}.c:{z} {w}")
if "--api" in sys.argv:
    c = collections.Counter(w for n in ABENTEUER for w in re.findall(r"\b(\w+)\s*\(", T[n]) if w in DEF and DEF[w] not in ABENTEUER)
    print(f"\nEngine-Funktionen im Abenteuercode: {len(c)}, Aufrufe {sum(c.values())}")
    print("  " + ", ".join(f"{w}:{k}" for w, k in c.most_common()))
