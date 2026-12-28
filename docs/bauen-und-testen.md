# Bauen und testen

Für Entwickler, mit den Pfaden auf dem Rechner, auf dem dieses Repo entsteht. Anleitung für alle anderen: [installieren.md](installieren.md).

## Spieldaten

GOG-Fassung, deutsch, V3.02: `C:\Program Files\GOG Galaxy\Games\Realms of Arkania`. Geprüft am 14.12.2026: `SCHICKM.EXE` hat die verlangte Prüfsumme `4ce035f95ead01a8b2553b4487544e5d`. Nie ins Repo kopieren.

## Browser-Fassung

Emscripten 7.0.5 liegt in `Compiler/emsdk` im Repo (seit 17.12.2026, eine Kopie von `D:\Projects\DSA1\src\emsdk`). `Compiler/` schließt `.gitignore` aus. `bauen_web.py` und `test/abenteuer/bauen.py` suchen in dieser Reihenfolge: `EMSDK`, `Compiler/emsdk`, `../emsdk` neben dem Repo.

```powershell
python web/bauen_web.py
python -m http.server 8085 --bind 127.0.0.1 -d web/dist
```

Im Browser `http://127.0.0.1:8085/` öffnen, Spielordner wählen, starten. Port 8080 war am Rechner schon belegt. Einzelheiten: [web/CLAUDE.md](../web/CLAUDE.md).

## Rauchtest (PC und Handygröße)

```powershell
npm install --prefix web/test playwright-core      # einmalig
$env:CHROME = "$env:LOCALAPPDATA/ms-playwright/chromium-1234/chrome-win64/chrome.exe"
node web/test/rauchtest.js
node web/test/rauchtest.js handy
node web/test/rauchtest.js original  # die C-Fassung statt des Skripts
node web/test/rauchtest.js quer      # dazu abenteuer=sonnenkoenig für das Wüstengrab
```

Lädt die Originaldateien, startet das Spiel bis in den Travia-Tempel, Bilder in `web/test/bilder/`. Server muss laufen.

## Desktop-Bau

`Nativ/bauen_port.py` und `Nativ/CMakeLists.txt` lassen auf Stufe 2 den Abenteuercode weg und legen `abenteuer/` neben das Programm. Ohne diesen Ordner startet das Spiel nicht.

**Windows, geprüft am 16.12.2026:** mit WinLibs GCC 16.2, 32 Bit (`winlibs-i686-posix-dwarf-gcc-16.2.0-mingw-w64ucrt-14.0.0-r3.zip` von github.com/brechtsanders/winlibs_mingw), ausgepackt nach `Compiler/mingw32` im Repo (seit 17.12.2026, von `.gitignore` ausgeschlossen; der alte Ort neben dem Repo war versehentlich gelöscht). `bauen_port.py` nimmt `SCHICK_MINGW_BIN`, sonst `Compiler/mingw32/bin`. Zwischendateien ohne `SCHICK_BUILD_DIR` in `C:\Windows\Temp\schick_port_build`. Visual Studio geht hier nicht, das Windows SDK fehlt.

```bash
python Nativ/bauen_port.py alles
```

- Ergebnis: `Nativ/build/SCHICK_PORT.EXE` mit `Nativ/build/abenteuer/`. Braucht nur DLLs von Windows, GCC-Bibliotheken sind fest eingebunden (`-static`).
- Starten: `DSA_GAME_DIR` auf den GOG-Ordner, `DSA_SAVE_DIR` auf einen beschreibbaren Ordner, dann `SCHICK_PORT.EXE --abenteuer <Ordner>`. Geprüft: startet mit der Mühle, Intro läuft. Weiter gespielt hat niemand.
- Die Pfade nur über die Umgebung setzen. `--build-dir` und `--mingw-bin` wirken nicht überall.
- Im Git-Repo erzeugt `bauen_port.py` die Quellen über `quellen_neu.py`, seit dem 16.12.2026 auch mit `--prep`. Vorher rief es `prepare_sources.py` direkt auf und änderte unter Windows alle Zeilenenden in `Nativ/src/`. Das geschah auch ohne `--prep`, wenn nach einem frischen Klon die Dateizeiten durcheinander waren. Geprüft: frischer Klon, Bau aus der PowerShell in 28 Sekunden, danach keine Änderung in `git status`.
- Unter Windows ruft das Skript den Compiler direkt auf. `bash` war in der PowerShell das von WSL, der Bau brach ab.
- GCC 16 ist strenger als Emscripten: `return;` in einer Funktion mit Rückgabewert und fehlende `#include` sind Fehler. Gefunden und behoben: `town_step()` in `seg066.c`, `toupper` in `seg002.c`.

Borland: weiter ungeprüft, der Compiler fehlt auf diesem Rechner.

**Linux** baut in einem leeren `ubuntu:24.04` (Docker) mit `gcc g++ libsdl2-dev python3`, geprüft am 28.12.2026 in allen drei Stufen. Das Repo dabei nur lesend einhängen und im Container kopieren:

```
python3 Nativ/bauen_port.py alle_stufen --linux --build-dir=/tmp/b --out-dir=/bau/aus
```

**Ohne Fenster bedienen** (Windows und Linux): `SDL_VIDEODRIVER=dummy`, `DSA_SAVE_DIR=<leerer Ordner>` und `--kein-intro --replay datei.rpl`. Zeilen der Datei: `K +10 1C0D` (Taste, hier Eingabe, nach 10 Schritten), `S +80 C:/bild.bmp` (Bild), `Q +5` (Ende). Unter Linux landen die Bilder in `DSA_SCREENSHOT_DIR`. Zuerst fragt das Spiel nach dem Schwierigkeitsgrad.

## Spielcode ändern

1. In `Quelle/` den Originalcode stehen lassen und eine Zeile aus `haken.h` davorsetzen, siehe [modularisierung.md](modularisierung.md#haken-statt-umbau). Dateien sind Latin-1 oder CP437, mit Python und `encoding='latin-1', newline=''` bearbeiten.
2. `python Nativ/tools/quellen_neu.py` erzeugt `Nativ/src/` neu. Nicht `prepare_sources.py` direkt aufrufen, das ändert unter Windows alle Zeilenenden.
3. `node test/alles.mjs` (baut und testet, siehe unten), Rauchtest, `python Nativ/tools/haken_pruefen.py` (sieht Borland dasselbe wie beim Hauptprojekt?).

## Alle Tests auf einmal

```powershell
node test/alles.mjs            # was die Änderungen seit dem letzten Commit betreffen, samt neuen Dateien
node test/alles.mjs --alle     # alles, etwa vor einem Release
node test/alles.mjs --zeige    # nur zeigen, was laufen würde
```

Baut zuerst Testspiel, Browser-Fassung und bei Spielcode die Windows-Fassung, dann laufen Prüfungen, Lösungen, Editortests (PC und Handy) und der Test in VS Code gleichzeitig, so viele wie logische Kerne weniger zwei. Die ganze Reihe dauert gut zwei Minuten (137 s am 20.12.2026), am längsten brauchen Browser-Bau und danach die Editortests. Ausgaben in `test/ausgabe/`, Einzelheiten in [test/README.md](../test/README.md).

## Speicherfehler finden

Geprüft am 15.12.2026: Bricht ein Test nach einer harmlosen Änderung plötzlich ab, verschiebt die Änderung oft nur die Speicherbelegung, und ein alter Überlauf trifft jetzt etwas anderes. So war es beim zu kleinen Bildschirmpuffer (251 Kampftests brachen ab, Ursache war ein Byte hinter dem Bildschirm).

- Erst eingrenzen: alten Stand in einem eigenen Worktree bauen (`git worktree add --detach <ordner> HEAD`), dann die neuen Dateien einzeln hinüberkopieren.
- Ändert schon eine anders angelegte Liste das Ergebnis, liegt es nicht an der Logik: AddressSanitizer einschalten. In `test/abenteuer/bauen.py` (nur in einer Kopie) `-fsanitize=address -g` zu den Compiler-Schaltern, beim Linken `-fsanitize=address -sINITIAL_MEMORY=1073741824 -sALLOW_MEMORY_GROWTH -sMAXIMUM_MEMORY=2147483648`, dann mit `--ziel asan` bauen und den Fall mit `--zeige … --ziel asan --laut` laufen lassen. Die Adresse liefert `emsdk/upstream/bin/llvm-symbolizer --obj=build/asan/spiel.wasm 0x…`.
- Mit 512 MB Speicher bricht ASan mit „OOM“ ab, es braucht die Werte oben.
- Den Aufrufer zeigt ein `__builtin_trap()` an der verdächtigen Stelle: Node gibt dann den Stapel mit Funktionsnamen aus (der Testbau hat `--profiling-funcs`).

## In einem eigenen Worktree arbeiten

Geprüft am 16.12.2026 mit dem Spielstand über 64 KB: Arbeiten zwei Sitzungen gleichzeitig, bekommt jede einen eigenen Ordner mit eigenem Branch.

1. Anlegen: `git worktree add -b <branch> ../Schicksalsschmiede_<name> modularisierung`.
2. Was Git nicht verfolgt, fehlt dort: private Abenteuer wie `abenteuer/al_anfa/` und `web/test/node_modules` mit `web/test/package.json` hinüberkopieren. `.git/info/exclude` gilt für alle Worktrees, private Ordner bleiben also auch dort draußen.
3. Bauten landen im eigenen Ordner (`test/abenteuer/build/`, `web/build/`, `web/dist/`) und stören den anderen nicht. Nur der Desktop-Bau legt seine Zwischendateien außerhalb ab: dafür ein eigenes `SCHICK_BUILD_DIR` setzen.
4. Fertig: im Worktree auf den neuesten Stand setzen (`git rebase modularisierung`), dann neu bauen (`bauen.py`, sonst prüfen die Tests den alten Bau) und alle Tests laufen lassen, dann im Hauptordner `git merge --ff-only <branch>`. Weil der Branch auf `modularisierung` aufsetzt, ist das ein reines Vorspulen ohne Merge-Commit.
5. Aufräumen: `git worktree remove ../Schicksalsschmiede_<name>`, dann `git branch -d <branch>`.

Das Vorspulen ändert die Dateien im Hauptordner. Arbeitet dort gerade eine andere Sitzung, vorher fragen.

## Neues vom Hauptprojekt holen

Zuletzt am 27.12.2026: Version 1.5w mit nativ 1.9 (`a116518`).

1. `git fetch https://github.com/MeowMuhMuhCow/schicksalsklinge main:refs/remotes/upstream/main`, dann `git merge --no-ff --no-commit upstream/main`. **Nie als Squash:** nur ein echter Merge-Commit lässt GitHub „0 commits behind“ zeigen.
2. Konflikte in `Quelle/`: seine Korrekturen nehmen, unsere Zeilen aus `haken.h` behalten. `README.md` bleibt unseres, sein README kommt nach `README_HAUPTPROJEKT.md`. Danach `quellen_neu.py`.
3. **Abenteuercode** (Orte, Gespräche, Dungeons, Reiseereignisse): Die C-Fassung hat jede Änderung sofort, das Skript unter `abenteuer/schicksalsklinge/` braucht sie von Hand. Beweis: `python test/abenteuer/bauen.py`, dann `node test/abenteuer/pruefe.mjs --gegen spiel --saaten 3`.
4. `node test/alles.mjs --alle`. Weicht nur „prüfe Standard“ ab, den alten Stand in einem Worktree bauen und beide vergleichen. Erst wenn jeder Unterschied erklärt ist: `pruefe.mjs --aufnehmen`. Fälle, die es nicht mehr gibt, von Hand aus `referenz.tsv` nehmen.

Aus 1.5w dabei gelernt (geprüft):
- **Datenpatch:** Beim Start entsteht aus `SCHICK.DAT` und `SCHICK.DAT.ndp` (neben der EXE, im Browser eingebettet) eine `SCHICK_FIX.DAT` mit Textkorrekturen, Magieresistenz der Gegner und der berichtigten Karte des Totenschiffs. Fehlt der Patch, nimmt das Spiel das Original.
- **Spielstandordner:** Das Hauptprojekt schreibt nie mehr in den Spielordner. Im Browser bleibt es bei uns bei `/spiel`, das ist schon eine eigene Kopie. Unter Windows nimmt `staende_mitnehmen()` in `paket.c` alte Stände eigener Abenteuer mit.
- **`struct stat` und `-fpack-struct`:** Das Spiel wird gepackt übersetzt, unter Windows las `stat()` deshalb falsche Größen und Zeiten. `sys/stat.h` steht darum in `#pragma pack(push, 8)`.

Aus nativ 1.9 dabei gelernt (geprüft):
- **`dsa_platform_sync_savegames`** steht jetzt im Kopf des Hauptprojekts und liefert dort `void`. Unsere Plattformdatei, `paket.c` und `test/abenteuer/plattform.c` folgen dem, sonst bricht der Bau oder WebAssembly ab.
- **`Browser/`** (Browserfassung des Hauptprojekts) und `Quelle/GEN/` liegen nur daneben. Unsere Seite ganz dorthin umzuziehen lohnt nicht: Ihre sichert keine Stände eigener Abenteuer, hat keine Abenteuerauswahl und pflegt eine eigene Kopie der Plattformdatei.
- Zwei Läufe von `test/alles.mjs` nie zugleich starten: Der zweite baut `web/dist` neu, während der erste daraus testet.

## Weitere Fundstellen

- `D:\Projects\DSA1\LLM-Wiki\`: Regeln, Formate, Daten als JSON, alle Dungeons, Handlung. Nicht veröffentlichen.
- `D:\Projects\DSA1\src\schicksalsklinge`, Branch `wuestendungeon`: Prototyp mit eigenem Dungeon (`probe/`).
