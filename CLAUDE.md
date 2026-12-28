# Schicksalsschmiede

Bis 17.12.2026 hieß das Repo `RealmsOfArkaniaMod`. Auf GitHub jetzt `Ralf1108/Schicksalsschmiede`, Webseite https://ralf1108.github.io/Schicksalsschmiede/. Der lokale Ordner heißt weiter `D:\Projects\RealmsOfArkaniaMod`, die Werkzeuge erkennen das Repo am Inhalt. Die ID der Erweiterung bleibt `realms-of-arkania-mod.dsa-script`, sonst stünde sie nach einem Update doppelt in VS Code.

Fork des rekonstruierten Quelltexts von „Das Schwarze Auge 1: Die Schicksalsklinge“ (Upstream: MeowMuhMuhCow/schicksalsklinge).

**Ziel:** Das Spiel in ein schlankes Basissystem (Regeln, Kampf, Magie, Helden, Oberfläche) und ein Abenteuermodul trennen. Die Schicksalsklinge wird das erste Modul, später folgen eigene Abenteuer.

## Lesen

| Thema | Datei |
|---|---|
| Analyse: Module, Extension Points, Stufenplan | [docs/modularisierung.md](docs/modularisierung.md) |
| Startseite für Anfänger: Schnellstart bleibt ganz oben, kurz halten, Einzelheiten in die Unterseiten | [README.md](README.md), [docs/installieren.md](docs/installieren.md), [docs/dsa-script/erste-schritte.md](docs/dsa-script/erste-schritte.md) |
| Übersicht für Entwickler | [docs/README.md](docs/README.md) |
| **Wiki auf GitHub**, Anleitung für Spieler, eigenes Git-Repo in `D:\Projects\wiki_schmiede`: nach Änderungen an Sprache, Editor oder Webseite mit anpassen | [docs/wiki.md](docs/wiki.md) |
| Story in zwölf Bildern, verlinkt von der README, und wie man sie baut | [docs/story.md](docs/story.md) |
| README des Hauptprojekts, unverändert | [README_HAUPTPROJEKT.md](README_HAUPTPROJEKT.md) |
| Bauen, Testen, Pfade | [docs/bauen-und-testen.md](docs/bauen-und-testen.md) |
| Idee, Prototyp, Paketformat, Skriptsprache | [docs/dsa-extensions.md](docs/dsa-extensions.md) |
| Eigene Welt statt Thorwal: fertig samt eigener Landkarte. Offen: Karte größer als der Bildschirm, Seewege | [docs/welt.md](docs/welt.md) |
| **DSA Script**: Anleitung für Autoren, Übersicht aller Seiten | [docs/dsa-script/README.md](docs/dsa-script/README.md) |
| An der Sprache arbeiten: Regeln und Tests. Wo was im Code steht: [intern.md](docs/dsa-script/intern.md#wo-was-im-code-steht) | [dsa-script.md](dsa-script.md) |
| Gelerntes, geprüft und ungeprüft. Neues dort festhalten, nicht hier | [docs/gelerntes.md](docs/gelerntes.md) |
| Alle Bilder des Originals: Format, Größe, Palette, Durchsichtigkeit, Puffer | [docs/bilder-original.md](docs/bilder-original.md) |
| Gefundene Fehler des Originals, für den Upstream | [docs/originalfehler.md](docs/originalfehler.md) |
| Automatische Tests | [test/README.md](test/README.md) |
| Browser-Fassung | [web/CLAUDE.md](web/CLAUDE.md) |
| Idee, zurückgestellt: Umstellung auf Englisch (Sprache, feste Dateinamen und Doku Englisch, Editor zweisprachig). Erst wenn das Projekt Nutzer findet | [docs/englisch.md](docs/englisch.md) |
| Plan: Abenteuer bearbeiten, während das Spiel läuft (Neuladen, Erweiterung für VS Code) | [docs/live-skript.md](docs/live-skript.md) |
| Erweiterung für VS Code: README für Einsteiger (erscheint in VS Code), Aufbau, Tests (`node editor/vscode/test/kern_test.js`, `vscode_test.js`), Packen und **Release herausgeben**, Neues je Version | [README.md](editor/vscode/README.md), [ENTWICKELN.md](editor/vscode/ENTWICKELN.md), [CHANGELOG.md](editor/vscode/CHANGELOG.md) |

## Aufbau

- `Quelle/`: der Spielcode, einzige Stelle für Änderungen.
- `Nativ/src/`: daraus erzeugt, **nie von Hand ändern**. `Nativ/platform/`: SDL2-Schicht, von Hand gepflegt.
- `Nativ/abenteuer/`: Schnittstelle zum Abenteuer und der Interpreter, von Hand gepflegt. Neue Sonderfälle nie ins Basissystem, sondern als Frage in `abenteuer.h`.
- **Zwei Fassungen der Schicksalsklinge in einem Programm:** das Original in C (Standard, `Quelle/`) und als Skript (`abenteuer/schicksalsklinge/*.abt`, Schalter `--skript`). Im Startmenü des Originals führt „Sonderoptionen“ → „Skript-Modus“ zu allen Abenteuern (`Nativ/abenteuer/menue.c`). Erweiterung und Webseite starten immer das Skript. Siehe [modularisierung.md](docs/modularisierung.md#haken-statt-umbau).
- `abenteuer/sonnenkoenig/`: eigenständiges Abenteuer, ein Dungeon.
- **Feste Ordner je Abenteuer:** oben nur `start.abt`, dazu `skripte/`, `orte/`, `allgemein/`, `andere/`, `meta/`, `bilder/`. Zuordnung einmal in `daten_ordner()` (`Nativ/abenteuer/daten.c`), die Werkzeuge in JS folgen ihr.
- `abenteuer/vorlage/`: kleinstes vollständiges Abenteuer zum Kopieren. Nach Änderungen daran `abenteuer-bauen.md` angleichen und `erste-schritte.md` nachspielen, siehe [dsa-script.md](dsa-script.md#die-vorlage).
- `abenteuer/muehle/`: Beispielabenteuer „Die Mühle am Schwarzbach“, Dorf bis Dungeon, vier Enden. Entwurf von einer KI.
- `abenteuer/suedweg/`: Testabenteuer für die eigene Welt: Thorwal, neuer Weg, eigene Stadt Flomersheim.
- DSA Script, Dateiformate und Schnittstelle: vor jeder Änderung [dsa-script.md](dsa-script.md) lesen.
- `web/`: Browser-Fassung mit Emscripten.

## Regeln

- Arbeit nur im Branch `modularisierung`. `main` bleibt gleich dem Upstream, weil ein Pull Request möglich sein soll: kleine, thematische Commits. Seit 15.12.2026 liegt `modularisierung` auf `origin` (Ralf1108/Schicksalsschmiede) und ist dort Standardbranch, seit 16.12. ist das README unsere Startseite, das des Hauptprojekts liegt in `README_HAUPTPROJEKT.md`. Pushen und Releases weiter nur mit Freigabe.
- **So wenig Änderungen am Original wie möglich**, damit der Skriptteil einmal zum Hauptprojekt kann: In `Quelle/` den Originalcode stehen lassen und davor eine Zeile aus `Quelle/haken.h` setzen, längeren Code nach `Nativ/abenteuer/haken.c`. Danach `python Nativ/tools/quellen_neu.py` und `python Nativ/tools/haken_pruefen.py`: „für Borland anders“ muss 0 bleiben.
- **Tests:** `node test/alles.mjs` baut und testet parallel, was die Änderungen betreffen.
- Nach jeder Änderung am Spielcode muss `node test/alles.mjs` BESTANDEN melden, vor einem Release mit `--alle`. Einzelne Läufe, Lösungen je Abenteuer, `--version-festhalten` und `--nutzung`: [test/README.md](test/README.md).
- Nach jedem größeren Schritt: Browser-Build, Rauchtest in PC- und Handygröße. WebAssembly bricht bei falschem Funktionstyp ab, Windows nicht.
- Neue Haken immer in beiden Fassungen prüfen: `pruefe.mjs --gegen spiel` vergleicht Skript und C, `rauchtest.js original` startet die C-Fassung im Browser.
- Neue Fehler des Originals: Schalter `FIX_nnnn` in `Quelle/s_fix.h` wie im Hauptprojekt, Eintrag in `docs/originalfehler.md`.
- Keine Originaldaten einchecken. Nicht pushen oder veröffentlichen ohne Freigabe.
- Alles Gelernte hier oder in `docs/` festhalten, dabei Geprüftes von Vermutetem trennen.

## Stand 28.12.2026

**Hauptprojekt:** auf dessen Version 1.5w mit nativ 1.9, per echtem Merge. `Browser/` ist seine Browserfassung und bleibt unverändert, unsere ist `web/`. Wie man Neues holt: [bauen-und-testen.md](docs/bauen-und-testen.md#neues-vom-hauptprojekt-holen).

**Trennung:** seit 27.12.2026 als Haken vor dem Originalcode, seit 28.12.2026 in `modularisierung` und im Release 0.9.4. `Quelle/` weicht vom Hauptprojekt nur noch um rund 200 neue und 76 ersetzte Zeilen ab (vorher 1.190). Windows-Bau mit MinGW startet in beiden Fassungen, nicht durchgespielt. Linux-Bau (alle drei Stufen) und Windows-Bau am 28.12.2026 bis in ein Abenteuer bedient. Ungeprüft: Borland-Bau, der Compiler fehlt hier.

**DSA Script 0.9:** Vorabfassung, nicht festgeschrieben. Ändert sich ohne Rücksicht auf Altes: alte Formen fliegen raus, alle Abenteuer im Repo werden mit umgestellt, Brüche stehen in [versionen.md](docs/dsa-script/versionen.md) und im [CHANGELOG](editor/vscode/CHANGELOG.md). **1.0 erst festschreiben, wenn der Nutzer es ausdrücklich sagt.** Namen und Beispiele immer mit Umlauten schreiben.

**Grenzen** des heutigen Spiels werden Hinweis und Ersatz, nicht Fehler: [grenzen.md](docs/dsa-script/grenzen.md).

**Veröffentlicht:** Erweiterung 0.9.5 als [GitHub-Release](https://github.com/Ralf1108/Schicksalsschmiede/releases), läuft unter Windows ohne Repo und Compiler. Was je Version neu war: CHANGELOG. Noch nie auf einem fremden PC erprobt, nicht im Marketplace. Fertige Programme stehen unter GPL 3 ([RECHTE.md](RECHTE.md)). Neues Release: [ENTWICKELN.md](editor/vscode/ENTWICKELN.md#ein-release-herausgeben).

**Editoren:** VS-Code-Erweiterung und Editor im Browser teilen `editor/vscode/kern.js`. Beispiele zu Befehlen in `hilfe/beispiele.txt` prüft `pruefe.mjs --sprache`. Häuser des Spiels als Vorlage (`bilder/gebaeude/vorlage_*`) sind Spieldaten: `.gitignore`, ZIP und Prüfung lassen sie aus.

Erprobt auch mit einem privaten Abenteuer aus einem gekauften Heft, das nur lokal liegt und **nie eingecheckt wird**. Die Schicksalsklinge bleibt nicht eigenständig und speichert wie das Original.
