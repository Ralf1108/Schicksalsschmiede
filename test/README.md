# Automatische Tests

**Alles auf einmal:** `node test/alles.mjs` wählt nach den Änderungen seit dem letzten Commit (samt neuen Dateien) aus, was zu bauen und zu testen ist, und lässt es parallel laufen, so viele gleichzeitig, wie der Rechner logische Kerne hat, weniger zwei (`--parallel <n>` wählt selbst). `--seit origin/modularisierung` nimmt alle Änderungen seit dem Push, `--alle` alles, `--zeige` zeigt nur die Auswahl. Spielcode (`Quelle/`, `Nativ/`) zieht alles nach sich, eine Änderung an der Erweiterung nur Kern, VS Code, Browser-Editor und `--sprache`, eine an der Doku nur `--sprache`. Die Ausgabe jedes Laufs liegt in `test/ausgabe/`, am Ende steht, was nicht bestanden hat. Den Editortest bedient es mit einem eigenen Server.

Zwei Arten, beide brauchen die eigenen Spieldateien (`DSA_GAME_DIR`, sonst der GOG-Ordner) und Emscripten (`EMSDK`).

| Test | Was er prüft | Dauer |
|---|---|---|
| `test/abenteuer/` | alle Abenteuer-Ereignisse ohne Bild und Ton, in Node | rund 35 Sekunden |
| `web/test/rauchtest.js` | Start bis in den Tempel im echten Browser, PC- und Handygröße | rund 2 Minuten |
| `web/test/staendetest.js` | Gehen Spielstände oder bearbeitete Abenteuer verloren? Ordnerwahl, zweiter Tab, mehrere Stände | rund 30 Sekunden |
| `web/test/bedientest.js [handy, quer, tablet]` | Lautstärke, Probenlog, Vollbild, Spieldateien und Spielstände als ZIP, Ziehen auf die Seite | rund 20 Sekunden |
| `web/test/editortest.js` | Editor neben dem Spiel: ZIP wählen, ändern, neu laden, Fehler an der Zeile, ZIP herunterladen | rund 1 Minute |

## Abenteuertest

```
python test/abenteuer/bauen.py          # baut Nativ/src mit Attrappen statt SDL, mit Skript und C-Fassung
node test/abenteuer/pruefe.mjs          # alle Fälle gegen referenz.tsv
```

| Aufruf | Zweck |
|---|---|
| `--art feld,reise --nur 4` | Auswahl: Art, erste Nummer |
| `--zeige feld 4 136 1` | Protokoll eines Falls: Dungeon 4, Feld 136, Saat 1 |
| `--gegen NAME` | zwei gebaute Fassungen vergleichen, zeigt je Fall den ersten Unterschied (`bauen.py --ziel NAME`) |
| `--leer` | Basissystem ohne Abenteuer, darf nirgends abstürzen |
| `--ergaenzung` | lädt `ergaenzung/` über die Schicksalsklinge: Ersetztes ist neu, alles andere gleich |
| `--daten` | JSON-Dateien: Fehlermeldungen und die Beispiele aus `daten.md` (`daten.mjs`) |
| `--pruefung` | das Werkzeug `abenteuer/pruefen.mjs`: zu jeder Regel ein Abenteuer, das sie verletzt (`pruefung.mjs`) |
| `--umstellung` | alter Spielstand in neuer Version: Merker, Karten, verschobene Nummern, Ablehnung fremder Stände. Dazu `gebäude`, `einmal`, Felder mit Namen, `ausgang` (`umstellung.mjs`, Abenteuer in `umstellung/`) |
| `--menue` | Startmenü des Originals: „Sonderoptionen“ in ein Abenteuer, gleicher Zustand wie mit `--abenteuer`, fehlerhafte Abenteuer, eigener Ordner für Spielstände und Umzug alter Stände (`menue.mjs`) |
| `--helden` | Helden aus einem Spielstand der Schicksalsklinge in ein eigenes Abenteuer und zurück, Zeile `stufe` (`helden.mjs`) |
| `--neuladen` | neu laden im laufenden Spiel (F9): neue Fassung wie nach Speichern und Laden, ein Fehler im Skript lässt die alte weiterlaufen (`neuladen.mjs`, Abenteuer aus `umstellung/`) |
| `--sprache` | Tests der Skriptsprache: Rechnen, Schleifen, Fehlermeldungen (`sprache.mjs`) |
| `--loesung --abenteuer abenteuer/sonnenkoenig` | spielt `andere/loesung.json` und die Tests aus `andere/tests.json` eines eigenen Abenteuers (`loesung.mjs`), dasselbe wie `abenteuer/spielen.mjs`. Ebenso `muehle`, `suedweg` (Stadt und Reise), `vorlage`, `test/abenteuer/bausteine` (Kräuter, Vorräte, Umkehren) und `test/abenteuer/uebergabe` (Gruppe aus einem anderen Abenteuer, eigene Gegenstände in Truhen, Spielstand über 64 KB). Nach jedem Schritt wird gespeichert und geladen, ein „SPEICHERFEHLER“ bricht ab. `--mit` zeigt jeden Text |
| `--gegen c --wild --saaten 60` | Skript gegen C in seltenen Lagen: volle Rucksäcke, geteilte Gruppe, seltene Merkerwerte, Lösungswörter |
| `--zeilen` | nennt die Skriptzeilen, die kein Fall erreicht hat |
| `--ohne-skript` | ohne `abenteuer/schicksalsklinge/`, also die C-Fassung |
| `--aufnehmen` | Referenz neu schreiben. Nur bei gewollter Verhaltensänderung, im Commit begründen |

**Je Abenteuer** stehen die kürzeste Lösung in `andere/loesung.json`, weitere Tests in `andere/tests.json`. `node abenteuer/pruefen.mjs` prüft alle. `meta/versionen.json` schreibt nur `pruefen.mjs --version-festhalten`, bei einer herausgegebenen Version. `meta/nutzung.json` schreibt `pruefen.mjs --nutzung`, nach Änderungen an Proben neu schreiben.

**So arbeitet er:** Das Spiel startet bis zum ersten Ort, dann wird der Speicher gesichert. Jeder Fall beginnt auf diesem Bild, bekommt aus einer Saat Zufallszahlen, Merker, Lebenspunkte und Gegenstände und springt direkt in ein Ereignis (`einstiege.h`). Bedienung und Orte sind Attrappen, Kämpfe nur innerhalb anderer Ereignisse (die Art `kampf` spielt alle 257 Kämpfe wirklich durch, meist mit Computerkampf) (`attrappen.c`), sie antworten wiederholbar und schreiben mit. Zum Schluss kommen alle Änderungen an Spielstand, Helden und Karte ins Protokoll. Verglichen wird dessen Prüfsumme, die Referenz enthält deshalb keine Originaltexte.

Skripte aus `abenteuer/schicksalsklinge/` lädt der Test mit. Bei `--gegen NAME` läuft NAME ohne sie: So vergleicht `pruefe.mjs --gegen spiel --saaten 200` Skript und C mit beliebig vielen Zufallsfolgen. Ein Skriptfehler lässt den Test scheitern.

**Grenzen:**
- Nicht geprüft: Grafik, Ton, Bedienung, Borland-Bau.
- Die Schatzkarte ist eine Attrappe, sie braucht den Blick in den Browser.
- 6.380 von 7.789 Skriptzeilen laufen im Normalfall, mit `--wild` fast alle (`--zeilen` nennt die übrigen).
- `--wild` meldet auch Fehler des Basissystems in unmöglichen Lagen. Dann prüfen, ob das Ergebnis nur an der Speicherbelegung hängt: ein Skript ohne den betroffenen Punkt mit `--abenteuer` laden.
- Stufe 0 (`--stufe 0`) hängt bei `gespraech` und `kneipe`: Endlosschleifen des Originals. Dort nur einzelne Arten vergleichen.
