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
| **Wiki auf GitHub** (seit 18.12.2026): kurze Anleitung für Spieler, 16 Seiten mit Bildern. Eigenes Git-Repo `Schicksalsschmiede.wiki.git`, lokal geklont nach `D:\Projects\wiki_schmiede`. Fasst `docs/dsa-script/` zusammen und verlinkt dorthin: nach Änderungen an Sprache, Ordnern oder Editor mit anpassen. Beispiele vor dem Hochladen mit `node abenteuer/pruefen.mjs` prüfen (in eine Kopie der Vorlage setzen), Bilder ohne Fenster mit Playwright gegen die Browser-Fassung, das Bild von VS Code aus einer eigenen VS-Code-Instanz mit leerem Profil (Playwright `_electron`, nie das VS Code des Nutzers). Issues und Diskussionen sind seit 18.12.2026 an, das Wiki verweist in „Fragen und Probleme“ darauf | https://github.com/Ralf1108/Schicksalsschmiede/wiki |
| Story in zwölf Bildern (WhatsApp-Status, 1080x1920), verlinkt von der README. Eingecheckt sind nur die fertigen Bilder als JPG in `docs/story/`. Die Skripte zum Aufnehmen und Bauen liegen in `story/`, das nicht eingecheckt wird (`.git/info/exclude`): `node story/bauen.js` baut `story/fertig/*.png` neu, danach als JPG nach `docs/story/` kopieren | [docs/story.md](docs/story.md) |
| README des Hauptprojekts, unverändert | [README_HAUPTPROJEKT.md](README_HAUPTPROJEKT.md) |
| Bauen, Testen, Pfade | [docs/bauen-und-testen.md](docs/bauen-und-testen.md) |
| Idee, Prototyp, Paketformat, Skriptsprache | [docs/dsa-extensions.md](docs/dsa-extensions.md) |
| Eigene Welt statt Thorwal: Stand, offen ist die eigene Landkarte | [docs/welt.md](docs/welt.md) |
| **DSA Script**: Anleitung für Autoren, Übersicht aller Seiten | [docs/dsa-script/README.md](docs/dsa-script/README.md) |
| An der Sprache arbeiten: Regeln und Tests | [dsa-script.md](dsa-script.md) |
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
- `Nativ/abenteuer/`: Schnittstelle zum Abenteuer und die Schicksalsklinge dahinter, von Hand gepflegt. Neue Sonderfälle nie ins Basissystem, sondern als Frage in `abenteuer.h`.
- `abenteuer/schicksalsklinge/*.abt`: die Schicksalsklinge als Skript. Der Standardbau (Stufe 2) enthält ihren C-Code nicht mehr, Stufe 0 und 1 nutzen nur ihn. Liste: `Nativ/tools/module.py`.
- `abenteuer/sonnenkoenig/`: eigenständiges Abenteuer, ein Dungeon.
- **Feste Ordner je Abenteuer** (seit 17.12.2026): oben nur `start.abt`, weitere Skripte in `skripte/`, Karten in `orte/`, Texte, Namen, Ressourcen und Kämpfe in `allgemein/`, Lösung und Tests in `andere/`, `versionen.json` und `nutzung.json` in `meta/`. Die Zuordnung steht einmal in `daten_ordner()` (`Nativ/abenteuer/daten.c`), die Werkzeuge in JS folgen ihr.
- `abenteuer/vorlage/`: kleinstes vollständiges Abenteuer zum Kopieren, steht auch in `docs/dsa-script/abenteuer-bauen.md` (gleich halten). `docs/dsa-script/erste-schritte.md` baut darauf auf: nach Änderungen an der Vorlage nachspielen. Ihr Ordner `meta/` wird beim Kopieren nicht mitgenommen. `skripte/spielressourcen.abt` darin wird geladen und gibt Namen des Spiels als `nenne` eigene Namen, zum Nachschlagen mit Farbe und Hilfe im Editor. Dateien nur mit Kommentaren meldet die Prüfung nicht als „nicht geladen“.
- `abenteuer/muehle/`: Beispielabenteuer „Die Mühle am Schwarzbach“, Dorf bis Dungeon, vier Enden. Entwurf von einer KI.
- `abenteuer/suedweg/`: Testabenteuer für die eigene Welt: Thorwal, neuer Weg, eigene Stadt Flomersheim.
- DSA Script, Dateiformate und Schnittstelle: vor jeder Änderung [dsa-script.md](dsa-script.md) lesen.
- `web/`: Browser-Fassung mit Emscripten.

## Regeln

- Arbeit nur im Branch `modularisierung`. `main` bleibt gleich dem Upstream, weil ein Pull Request möglich sein soll: kleine, thematische Commits. Seit 15.12.2026 liegt `modularisierung` auf `origin` (Ralf1108/Schicksalsschmiede) und ist dort Standardbranch, seit 16.12. ist das README unsere Startseite, das des Hauptprojekts liegt in `README_HAUPTPROJEKT.md`. Pushen und Releases weiter nur mit Freigabe.
- Spielcode in `Quelle/` hinter `#if !defined(__BORLANDC__)` ändern, danach `python Nativ/tools/quellen_neu.py`. Der Borland-Build muss bytegleich bleiben.
- **Tests:** `node test/alles.mjs` baut und testet parallel, was die Änderungen betreffen ([test/README.md](test/README.md)). Die Liste darunter ist, was es dabei aufruft.
- Nach jeder Änderung am Spielcode: `python test/abenteuer/bauen.py` und `node test/abenteuer/pruefe.mjs`, muss BESTANDEN melden. Ebenso ohne Abenteuer: `pruefe.mjs --leer`. Änderbare Teile: `pruefe.mjs --ergaenzung`. Gegen den C-Code des Originals: `bauen.py --mit-c --ziel c`, dann `pruefe.mjs --gegen c`. Die Sprache: `pruefe.mjs --sprache`, die JSON-Dateien: `pruefe.mjs --daten`, das Prüfwerkzeug: `pruefe.mjs --pruefung`, alte Spielstände in neuer Version: `pruefe.mjs --umstellung`, neu laden im laufenden Spiel: `pruefe.mjs --neuladen`, alle Abenteuer: `node abenteuer/pruefen.mjs`. Und das Wüstengrab: `pruefe.mjs --loesung --abenteuer abenteuer/sonnenkoenig`, ebenso `abenteuer/muehle`, `abenteuer/suedweg`, `abenteuer/vorlage`, `test/abenteuer/bausteine` und `test/abenteuer/uebergabe` (Übergabe der Gruppe, Truhen mit eigenen Gegenständen, Spielstand über 64 KB). Je Abenteuer stehen die kürzeste Lösung in `andere/loesung.json` und weitere Tests in `andere/tests.json`. `meta/versionen.json` schreibt nur `pruefen.mjs --version-festhalten`, bei einer herausgegebenen Version. `meta/nutzung.json` schreibt `pruefen.mjs --nutzung`, nach Änderungen an Proben neu schreiben.
- Nach jedem größeren Schritt: Browser-Build, Rauchtest in PC- und Handygröße. WebAssembly bricht bei falschem Funktionstyp ab, Windows nicht.
- Fortschritt der Trennung messen: `python Nativ/tools/kopplung.py`, steht seit 18.12.2026 überall auf 0 und muss dort bleiben. Größen wie `MONSTER_ID__PLATZ` (zwei Unterstriche) zählt es nicht.
- Neue Fehler des Originals: Schalter `FIX_nnnn` in `Quelle/s_fix.h` wie im Hauptprojekt, Eintrag in `docs/originalfehler.md`.
- Keine Originaldaten einchecken. Nicht pushen oder veröffentlichen ohne Freigabe.
- Alles Gelernte hier oder in `docs/` festhalten, dabei Geprüftes von Vermutetem trennen.

## Stand 17.12.2026

**Trennung:** alle fünf Schritte fertig ([docs/modularisierung.md, Abschnitt 7](docs/modularisierung.md#7-fünf-schritte)). Das Basissystem baut ohne Abenteuercode und lädt die Schicksalsklinge wie jedes andere Abenteuer. Windows-Bau mit MinGW geht (startet, nicht durchgespielt, [bauen-und-testen.md](docs/bauen-und-testen.md)). Ungeprüft: Linux- und Borland-Bau, Stufe 0 und 1.

**DSA Script 0.9** (seit 16.12.2026, vorher 1.0 und 1.1 genannt): seit 17.12.2026 als Vorabfassung mit der Erweiterung veröffentlicht, nicht festgeschrieben. Ändert sich weiter ohne Rücksicht auf Altes (Brüche in `versionen.md` und CHANGELOG der Erweiterung nennen), alte Formen fliegen raus, alle Abenteuer im Repo werden mit umgestellt. **1.0 erst festschreiben, wenn der Nutzer es ausdrücklich sagt** (`skript_tabellen.py --festschreiben 1.0`, [versionen.md](docs/dsa-script/versionen.md)). Inhalt: Orte, Wege, Dungeons, Gruppe, Geld, Zeit, eigene Spielstände mit Version und `umstellung`, automatisches Durchspielen (`loesung.json`, `tests.json`), eigene Gegenstände (ab 254), Begleiter, Monster (ab 79), Gelände, Überfälle, Rastplätze, `musik`, eigene Landkarte und Bilder als PNG, Bildersatz je Stadt.

**Dazu:** Protokoll beim Spielen im Ausgabefenster der Erweiterung (Ereignisse, Antworten, jeder Würfelwurf, Kampf mit Schaden, `DSA_PROTOKOLL`), `beute` und `genus` bei Monstern, `kann_zaubern`, `gehört_zur_gruppe`, Tests mit `"ab"` und `"kampf": "ausspielen"`, `springe` auf jede Dungeonebene, Block `bilder` im Dungeon, `kürzel`, `kennt`, Texte in `texte_de.json` mit Übersetzungen und `sprache`, Namen in `namen.json`, `ressourcen.json` gibt Dateien nur Namen (`ressourcen.x` bei `bild`, `gesicht`, `icon`, `karte`, Wandbildern), Wandbilder als PNG in `bilder/wand/`, Bilder einer Stadt als PNG (`HOUSE1_00.png` …), im Abenteuer nur PNG, keine Dateien des Spiels (`.NVF`), die gewählte Sprache steht im Spielstand und lässt sich auf der Startseite im Browser wählen, `ohne_weg` für Absicht ohne Weg (Truhe, Stelle, Ort, Kreuzung), Helden übernehmen samt Gegenständen, Eigenschaften nur ausgeschrieben (`eigenschaften.gewandtheit`). Einzelheiten: [dsa-script.md](dsa-script.md), [versionen.md](docs/dsa-script/versionen.md).

**Seit 18.12.2026 (Erweiterung 0.7.0):** Namen stehen überall mit Umlauten. Feste Namen macht `umlaute()` in `Nativ/tools/skript_tabellen.py` aus den Namen des C-Codes (Ausnahmen dort), Meldungen der Prüfung gehen durch `skript_mit_umlauten()` (`skript.c`) und zeigen auch eigene Namen so, wie der Autor sie schreibt. Neue Namen und Beispiele also immer mit Umlauten schreiben, `ae`/`oe`/`ue` gilt nur weiter als gleich. Felder mit Namen gehen überall (Skript, Karten, `tests.json`), im Skript reicht bei einer Ebene `x,y`, `geld dukaten(2)` in der Truhe, `flucht` im Kampf ist freiwillig (Standard in `DNG_fight`, `Quelle/seg076.c`), `tests.json` schreibt `prüfe`. Dazu aus der Durchsicht der Sprache: Werte eines Helden hängen am Namen, der ihn hält (`wer.le`, `wer.talent[talente.klettern]`, im Compiler `suche_wert()` und `platz()` in `skript.c`, dahinter weiter die Merker `held.*`), `kampf()` liefert `kampfausgang.*`, `bleibt_draußen` im Gebäude, Ausgang eines Dungeons als `art` `ausgang` unter `felder`, `kampfplatz` freiwillig mit Namen `kampfplätze.*`, Gegner und Beute in Karten mit Gruppe (`monster.x`, `gegenstände.x`), `wände` (Dungeon) und `häuser` (Ort, Stadtplan) statt `bilder`.

**Seit 20.12.2026 (Erweiterung 0.8.0):** eigene Gebäudearten in `allgemein/gebaeudearten.json` (`"wie"`, `"aussehen"`), im Plan `"art": "gebäudearten.x"`, eigene Bilder je Haus in `bilder/gebaeude/<name>/`, bis zu 16 je Stadt (Puffer `g_town_tex[6..]`, `daten.c` und `welt.c`). `"haus"` heißt `"aussehen": "aussehen.steinhaus"` usw. Beispiel: die Mühle, Bilder von `abenteuer/muehle/quelle/muehle_bilder.py` neu gemalt.

**Seit 21.12.2026 (Erweiterung 0.8.1):** nur Werkzeuge. JPG geht als Eingabe (`editor/vscode/bild.js` „Als Spielbild umrechnen“, `hausbilder.js` nimmt `vorne.jpg`/`seite.jpg`, Decoder `jpeg.js` aus jpeg-js), im Spiel bleibt PNG. Häuser des Spiels als Vorlage `bilder/gebaeude/vorlage_*` (Spieldaten: `.gitignore`, ZIP und Prüfung lassen sie aus). Hausbilder über 64000 Bytes gepackt werden geglättet, kleine und schräge Bilder zuerst. Die Mühle hat drei eigene Häuser.

**Seit 23.12.2026 (Erweiterung 0.9.0):** Texte mit `=`, `!=` (groß und klein zählt nicht) und `+` statt `gleich()` und `verbinde()`, genau vergleicht `exakt_gleich()`. Jeder Text liegt dafür doppelt da, in Großbuchstaben zum Anzeigen und dahinter wie geschrieben (`skript_text_roh()`), Texte im `merker` (im Spielstand als `$` und Hex, `dauertext()` in `skript.c`), Kämpfe mit `"name"` (`kämpfe.x`, Nummer vergibt `daten_kampfnummern()`, Spielstand findet sie über den Namen), `gebäude "Name" einmal`, Truhengeld als Summe und gewürfelt, `nimm_held` statt `nimm`, mit Gegenstand oder Platz (`plätze.kopf`; den Platz macht der Übersetzer zu `nimm_vom_platz`, innerer Befehl). Proben liefern 1 oder 0, den Wert des Spiels nur innere Befehle wie `talentprobe_wert`. `war_patzer()` liest die Würfe in `abenteuer_wuerfel()` mit, weil der Rückgabewert es bei Zaubern und Fernkampf nicht sagt. In `tests.json` legt `"proben"` auch Zauber und den Patzer fest (`"patzer"`). Kommt die Nummer eines Platzes über Variable, Schleife, Funktion oder Merker dorthin, wo ein Gegenstand steht, meldet es der Übersetzer (`struct herkunft` in `skript.c`). Der Übersetzer kennt die Art eines Werts (`typ`: Text, Zahl, keiner) und meldet fehlende Vergleiche bei Suchen und Fragen (`kein_nackter_wert()`). Schreibweisen anderer Sprachen: `falsches_zeichen()` und `unbekannt()`, neue dort ergänzen. Fassungen 1.0 und 2.0 kennt nur noch der Test mit `DSA_TESTFASSUNGEN`.

**Seit 0.9.0, noch nicht veröffentlicht:** Helden aus einem Spielstand der Schicksalsklinge in ein eigenes Abenteuer (`staende()`, `stand_helden()` in `paket.c`, nur lesend) und zurück (`abenteuer_rueckkehr()`, Haken in `load_game_state()`, `Quelle/seg026.c`). Beides braucht denselben Ordner für Spielstände. Oder am Ende gleich in den Original-Spielstand (`abenteuer_heimkehr()`, tauscht nur die Heldenblöcke und ihre Zeitgeber, davor `.BAK`). VS Code: Befehl `dsaScript.klingeStarten`. Zeile `stufe 3` warnt nur. Test: `pruefe.mjs --helden`.

**Grenzen** des heutigen Spiels werden Hinweis und Ersatz, nicht Fehler, gesammelt in [grenzen.md](docs/dsa-script/grenzen.md). Der Spielstand nimmt Dateien über 64 KB auf.

**Veröffentlicht:** Erweiterung 0.9.0 als [GitHub-Release](https://github.com/Ralf1108/Schicksalsschmiede/releases) (Tag `dsa-script-0.9.0`, Beispiele samt JPG), läuft unter Windows ohne Repo und Compiler: Spiel, Prüfung, Vorlage und Beispiele sind im Paket, Abenteuer liegen, wo der Nutzer sie anlegt, Spielstände des mitgelieferten Spiels in `DSA-Abenteuer` im Benutzerordner. Nur mit Repo: `spielen.mjs`, `--version-festhalten`, `bild.py`. Noch nie auf einem fremden PC erprobt, nicht im Marketplace. Fertige Programme stehen unter GPL 3 ([RECHTE.md](RECHTE.md)). Neues Release: [ENTWICKELN.md](editor/vscode/ENTWICKELN.md#ein-release-herausgeben).

**Editoren:** VS-Code-Erweiterung (neues Abenteuer anlegen, Beispiel öffnen, als ZIP packen für Webseite und Mitspieler, Einführung in sechs Schritten) und Editor im Browser teilen `editor/vscode/kern.js`: Vorschläge, Hilfe, Verweise, Umbenennen (F2), Hilfe zu jedem festen Namen mit Werten und Bildern aus den Spieldateien des Nutzers (Beschreibungen selbst geschrieben in `editor/vscode/hilfe/*.json`), Beispiele zu Befehlen und Stichwörtern (`hilfe/beispiele.txt`, geprüft von `pruefe.mjs --sprache`), Spielordner wählbar, die volle Hilfe schon neben dem markierten Vorschlag, Felder mit Namen (`felder` in den Karten) mit Vorschlägen, F12 und Verweisen zu `stelle`/`truhe`. Browser: Live-Edit neben dem Spiel, ZIP, Hochladen per Ziehen ([web/CLAUDE.md](web/CLAUDE.md)).

Erprobt auch mit einem privaten Abenteuer aus einem gekauften Heft, das nur lokal liegt und nie eingecheckt wird. Die Schicksalsklinge bleibt nicht eigenständig und speichert wie das Original.
