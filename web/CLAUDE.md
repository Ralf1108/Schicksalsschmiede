# Browser-Fassung

Übersetzt `Nativ/` mit Emscripten nach WebAssembly. Statische Dateien, keine Spieldaten im Ergebnis.

## Bauen und starten

```
python web/bauen_web.py              # Ergebnis: web/dist/ (Emscripten aus EMSDK=..., sonst Compiler/emsdk im Repo, sonst ../emsdk)
python -m http.server 8080 --bind 127.0.0.1 -d web/dist
```

`--stufe 0|1|2` wählt die Fehlerkorrekturen (Original, wichtig, alle; Standard 2). Stufe 2 lädt die Schicksalsklinge als Skript, 0 und 1 enthalten ihren C-Code. `--debug` schaltet Prüfungen ein. Nach geänderten Schaltern `web/build/` löschen.

## Im Netz (GitHub Pages)

https://ralf1108.github.io/Schicksalsschmiede/ baut die Action `.github/workflows/pages.yml` bei jedem Push nach `modularisierung`, der Spiel, Abenteuer, Editor oder Seite ändert (auch von Hand: Actions → „Browser-Fassung“ → Run workflow). Sie installiert Emscripten 7.0.5 (zwischengespeichert), holt Monaco mit `npm ci` und baut `python web/bauen_web.py --oeffentlich` nach `web/pages/`: nur Abenteuer und Dateien, die im Repo eingecheckt sind, keine Spieldaten. Quelle in den Einstellungen: Pages → „GitHub Actions“. Die Seite braucht keine besonderen Kopfzeilen (keine Threads), alle Adressen sind relativ, darum geht der Unterordner. Besucherzählung: GoatCounter (Konto `ralf1108`, wie CouchFight) als eigenes `async`-Skript am Ende von `seite/index.html`, von dem nichts abhängt; `count.js` zählt weder 127.0.0.1 noch Browser mit `navigator.webdriver` (Playwright). Rauchtest und Editortest brauchen Spieldaten und laufen nur lokal, gegen die echte Seite mit `SEITE=https://ralf1108.github.io/Schicksalsschmiede/`.

## Aufbau

- `bauen_web.py`: Übersetzen und Linken. `-fpack-struct=1` nur für die Spielmodule, nicht für die Plattformdateien.
- `seite/`: Startseite. Sucht im gewählten Ordner die nötigen Dateien und legt sie im Browser ab (IDBFS, `/spiel`). Es zählt nur die Ebene mit `SCHICK.DAT`, dazu die Musik: Unterordner wie `SPIELSTAND` oder `TEMP` überschrieben sonst Spielstände. Sind im Browser andere Spielstände oder Helden, fragt die Seite vor dem Ersetzen.
- Ein Spiel zur Zeit: `navigator.locks` (`dsa-spielstaende`). Ein zweiter Tab startet nicht, denn beide schrieben denselben Speicher ganz zurück.
- Knöpfe unter dem Bild auf dem Handy: Kreuz, „Menü“ (rechte Maustaste), „Beenden“ mit Rückfrage. Breiter, aber hochkant (Tablet): Editor oben, Spiel darunter, damit die Bildschirmtastatur das Spiel verdeckt und nicht den Text. Unter 760 Punkten Breite oder 500 Höhe liegt der Editor über dem Spiel (`SCHMAL` in `start.js`, dieselbe Grenze in `index.html`), ☰ blendet dort die Dateiliste ein und aus.
- `seite/extras.js` (nach dem Vorbild der Browserfassung des Hauptprojekts in `Browser/`): Lautstärke (`_dsa_web_set_volume`, `localStorage` `dsa-laut`), Vollbild (fehlt auf dem iPhone), Probenlog, Spielstände sichern und einspielen, Ziehen auf die Startseite. Am PC stehen die Knöpfe in der Leiste, auf dem Handy hinter „Mehr“.
- Probenlog: Das Spiel hängt jede Probe an `/spiel/PROBEN.CSV` an, sobald die Datei da ist; die Seite legt sie bei jedem Start leer an. Die Deutung schneidet `bauen_web.py` aus `Browser/src_web/index.html` nach `dist/proben_kern.js`, also **keine Kopie pflegen**. Baut das Hauptprojekt die Stelle um, bricht der Bau mit Hinweis ab. Namen von Kämpfen gelten nur für die Schicksalsklinge, bei eigenen Abenteuern steht nur „Kampf“.
- Spielstände als ZIP: `GAMES.NAM`, `*.GAM`, `*.CHR` oben und `SPIELSTAND/<abenteuer>/…`. Einspielen ersetzt je Abenteuer den ganzen Satz, sonst passten Plätze und Namen nicht zusammen, fragt vorher und stellt bei vollem Speicher den alten Stand wieder her. ZIPs der Browserfassung des Hauptprojekts haben dieselbe Form (im Code verglichen, nicht ausprobiert).
- `Nativ/platform/dsa_platform_sdl2.cpp`, Abschnitte `__EMSCRIPTEN__`: Kontrolle an den Browser abgeben (Asyncify), keine Signalbehandlung, Touch-Knöpfe, Sichern nach dem Speichern.

- `bauen_web.py` kopiert jeden Ordner aus `abenteuer/` nach `dist/abenteuer/` und schreibt `liste.json`. Die Startseite zeigt sie als Auswahl, übergeben wird `--abenteuer` (Umgebungsvariablen wirken nach dem Laden nicht mehr).
- `node web/test/rauchtest.js [handy] [quer] abenteuer=sonnenkoenig` prüft ein eigenes Abenteuer, `kaputt` die Meldung bei einem Skriptfehler, `sprache=en` wählt die Sprache auf der Startseite. `BROWSER=firefox` oder `BROWSER=webkit` (Technik von Safari) gilt für alle vier Tests (einmalig `npx playwright-core install firefox webkit` in `web/test`).
- Sprache: Hat das gewählte Abenteuer mehr als `allgemein/texte_de.json`, zeigt die Startseite die Auswahl „Sprache“ (aus `dateien` in `liste.json` oder der ZIP). Die Wahl gilt über `_dsa_web_sprache` (setzt `DSA_SPRACHE` vor `main`) und bleibt je Abenteuer in `localStorage`. Ein Spielstand bringt seine eigene Sprache mit.
- Editor neben dem Spiel: siehe unten.
- `-sEXIT_RUNTIME=1` ist nötig, sonst erfährt die Startseite nie vom Ende des Spiels und bleibt schwarz. Emscripten schließt dabei die Verbindung von IDBFS, auch mitten im Sichern („database connection is closing“). Darum ist `IDBFS.quit` in `start.js` leer; `bedientest.js` erzwingt den Fall.

Pflichtdateien: `SCHICK.DAT`, `SCHICKM.EXE` (Tabellen), `GAMES.NAM`. Optional: `DSAGEN.DAT`, Intro-Dateien, `MUSIC/`.

## Editor neben dem Spiel (ein Spielzeug, Stand 16.12.2026)

Auf der Startseite den Schalter „Live-Edit“ einschalten (daneben „Intro anzeigen“, beide mit Symbol, Erklärung im Tooltip; der Link zu GOG steckt im Einleitungstext): rechts Monaco (der Editor von VS Code) mit den Dateien des Abenteuers, links das Spiel. „Ausblenden“ gibt dem Spiel die ganze Breite, „Editor“ in der Leiste unten holt ihn zurück. Auf dem Handy liegt der Editor über dem Spiel, dort heißt der Knopf „Zum Spiel“.

- Einmalig: `npm install` in `web/editor/` (Monaco, MIT). `bauen_web.py` kopiert `node_modules/monaco-editor/min/vs` nach `dist/monaco/vs` (18 MB, lädt erst mit dem Editor) und `editor/vscode/kern.js` und `befehle.json` nach `dist/editor/`. Ohne Monaco baut alles, nur der Editor meldet sich ab.
- `seite/editor.js`: Dateien als Baum (oben `start.abt`, dann `skripte/`, `orte/`, `allgemein/`, die übrigen Ordner, `meta/` zuletzt; Ordner zum Auf- und Zuklappen, zwei Ebenen wie beim Spiel, etwa `bilder/wand/`), ein Modell je Datei, PNG als Vorschau. DSA Script mit Farben, Vorschlägen, Hilfe, Signaturen und „Gehe zu“ aus `kern.js`, also wie in VS Code, auch für `texte.name`, `namen.name` und `ressourcen.name` (Hilfe mit dem Bild als data:-Adresse), mit Umschalt+F12 (alle Verweise), F2 (umbenennen in allen Dateien) und Zählern über den Einträgen in `texte_de.json`, `namen.json` und `ressourcen.json`; in JSON-Dateien Hilfe, Gehe zu und Vorschläge. Die Texte der Schicksalsklinge (`text2(14)`) liest die Hilfe aus `/spiel/SCHICK.DAT`, den Spieldateien im Browser. Ebenso die Werte und Bilder zu festen Namen (`gegenstände.schwert`, `gesichter.x`) aus `/spiel/SCHICK.DAT` und `/spiel/SCHICKM.EXE`, die Bilder per Canvas vergrößert als data:-Adresse. JSON mit der Prüfung von Monaco.
- Speichern (Strg+S) schreibt in den Speicher des Spiels (`/abenteuer/<ordner>`) und ruft `_dsa_web_neuladen` auf, das wie F9 wirkt. Das Spiel lädt an der nächsten ruhigen Stelle neu (Ort oder Dungeon, kein Kampf). Seine Ausgabe „Neu geladen“ oder „Neu laden: Fehler …“ wird zur Statuszeile, ein Fehler mit Zeile zur roten Marke.
- Hochladen: Knopf „Hochladen“ oder Dateien in den Editor ziehen (Bilder, Skripte, JSON). Das Ziel bestimmt `zielordner()` wie `daten_ordner()` im Spiel, ebenso bei „Neue Datei“: Skripte nach `skripte/`, Karten nach `orte/`, Texte und Namen nach `allgemein/`, Bilder nach `bilder/`, nur `start.abt` nach oben. Gleicher Name ersetzt nach Rückfrage, danach lädt das Spiel neu. Nur Dateien, keine Ordner. Kleine Bilder zeigt die Vorschau vergrößert in ganzen Schritten. „Löschen“ entfernt die offene Datei nach Rückfrage.
- Nach jedem Neuladen steht im Spiel drei Sekunden lang „NEU GELADEN.“ in der Ortszeile, dann wieder der Ortsname (`neuladen.c`, gilt auch für F9 und das Beobachten in der Windows-Fassung).
- „ZIP herunterladen“: der Stand im Speicher als `<ordner>.zip`, darin der Ordner.
- „Hauptmenü“: beendet das Spiel wie Fenster schließen (`_dsa_web_beenden`, SDL_QUIT) und zeigt die Startseite, dort ein anderes Abenteuer wählen. Bei Ungespeichertem fragt ein `<dialog>`: Speichern, Nicht speichern (Editor bekommt den gespeicherten Text zurück) oder Abbrechen (auch Esc).
- Gemerkte Stände: nach jedem Speichern oder Hochladen legt `start.js` alle Dateien des Abenteuers in IndexedDB (`dsa-editor`, je bearbeitetem Abenteuer ein Schlüssel `stand:<ordner>:<zeit>`, der alte einzelne `zuletzt` wird noch gelesen). Beim Laden der Seite stehen sie als „… (bearbeitet, Datum)“ in der Liste, der neueste schon gewählt, Editor an, mit Knopf „Stand verwerfen“ für den gewählten. Sie überleben also auch versehentliches Neuladen; die Seite warnt bei ungespeicherten Änderungen und wenn das Merken misslingt.
- Spiel beendet (auch abgestürzt): Editor zu, Ungespeichertes wird in den Speicher geschrieben, gemerkt und in der Liste als „bearbeitet“ gewählt. Die letzten Fehlerzeilen zeigt die Seite nur bei einem Ende mit Fehler. „Spiel starten“ bleibt drückbar: Emscripten läuft nach `exit` nicht wieder an, darum legt die Seite die Wahl (Abenteuer, Editor, Intro, ein gewähltes ZIP-Abenteuer samt Dateien) unter dem Schlüssel `neustart` in IndexedDB, lädt sich neu und startet dort gleich.
- Rechts neben der Auswahl „Eigenes Abenteuer als ZIP wählen“. Ist der bearbeitete Stand gewählt, stehen darunter „Als ZIP herunterladen“ und „Stand verwerfen“ (`zipAusListe` kann auch Abenteuer vom Server packen, wird aber nur für den Stand angeboten).
- Jeder Knopf hat einen Tooltip (`title`), der Editortest prüft das.
- „Eigenes Abenteuer als ZIP wählen“ (Startseite, auch ohne Editor): `seite/zip.js` liest ZIP mit oder ohne Packen (deflate über `DecompressionStream`) und schreibt ungepackt. `start.abt` darf in einem Ordner der ZIP liegen, der wird zum Namen des Abenteuers; `quelle/` und Ordner tiefer als zwei Ebenen fallen weg wie beim Bauen. `ergänzt` holt das andere Abenteuer vom Server.
- Zeile unter dem Kopf: ◀ ▶ (Alt+←/→, Maustasten 4/5) gehen gemerkte Stellen zurück und vor, gemerkt werden Dateiwechsel und Sprünge ab 10 Zeilen wie in VS Code (Gehe zu, Strg+Klick, Treffer, Meldungen; je Datei bleibt die Ansicht). Suchfeld: alle Textdateien, ohne Groß/klein, höchstens 500 Treffer, Liste unter dem Editor. „Prüfen“: ein zweites Spiel im Speicher (`Schick()` mit `DSA_PRUEFEN`, Spieldateien aus `/spiel`, das Abenteuer samt Ungespeichertem nach `/spiel/ABENTEUER`, `ergänzt` aus `/abenteuer/<name>`), Meldungen über `DSAKern.meldungen` als Marken (Besitzer `pruefung`) und Liste; läuft beim Start, nach Speichern und Hochladen. Das zweite Spiel endet in `abenteuer_start` vor `SDL_Init`, braucht aber kurz eigene 128 MB. Ohne `versionen.json` und `--nutzung`. Vorlagen: `bauen_web.py` kopiert `editor/vscode/snippets/dsa-script.json` nach `dist/editor/snippets.json`, angeboten am Zeilenanfang.
- Die Hilfe neben der Vorschlagsliste ist von Anfang an offen (in VS Code muss man sie einmal mit Strg+Leertaste aufklappen). Monaco hat dafür keine Einstellung, es merkt sich den Zustand im Speicher der Seite unter `expandSuggestionDocs`; `editor.js` setzt ihn nach dem Anlegen über `getContribution('editor.contrib.suggestController').widget.value._setDetailsVisible(true)`, eine innere Schnittstelle von Monaco 0.58. Bricht sie bei einem neuen Monaco, steht nur eine Warnung in der Konsole, und der Editortest meldet es.
- Mit Editor nimmt nur das Spielbild Tasten an (`_dsa_web_tasten_am_bild`, setzt den SDL-Hint vor `main`).

Gelernt (geprüft):
- SDL hört sonst im ganzen Fenster und verhindert `keypress`: Getipptes käme nie im Editor an. `ENV.SDL_EMSCRIPTEN_KEYBOARD_ELEMENT` vor `callMain` wirkt nicht, weil Emscripten die Umgebung schon beim Laden einliest. Darum `SDL_SetHint` aus einer exportierten Funktion.
- Die deutsche Sprachdatei von Monaco (`vs/nls/lang/de.js`) ist ein normales Skript, kein AMD-Modul. Über `require.config({'vs/nls': …})` bleibt der Lader hängen, darum vorher als `<script>` laden.
- Monaco nutzt in Chrome die EditContext-Schnittstelle; Playwright tippt dort nichts. `editContext: false` nimmt die Textarea.
- `TextDecoder('ibm850')` gibt es im Browser nicht.
- `python -m http.server` bricht unter Playwright manchmal ab (Verbindung zurückgesetzt, WASM nicht geladen). Ein kleiner Node-Server hält.

Test: `node web/test/editortest.js [handy]` (`SEITE=…`, `CHROME=…` wie beim Rauchtest). Er packt `abenteuer/vorlage` als ZIP, startet mit Editor, prüft Ausblenden, Tippen, Vorschläge, Fehler mit Marke, Korrektur mit Neuladen, den Hinweis im Spiel (Ortszeile vorher und nachher), Hochladen per Knopf und per Ziehen, Hauptmenü mit Abfrage, erst Abbrechen, dann Speichern, ZIP des gemerkten Stands, Tooltips, Spiel starten nach dem Ende mit dem gemerkten Stand, ZIP herunterladen (Inhalt mit Python geprüft) und dass das Spiel weiterläuft. Dazu Prüfen beim Start, ein Fehler und seine Marke, Gehe zu mit Zurück und Vor, Suche mit Klick auf einen Treffer, Vorlage `stelle`. Bestanden in PC- und Handygröße am 17.12.2026, in Chromium und in Firefox 162 (Playwright). Seit 28.12.2026 auch in WebKit 27.2. Ungeprüft: Safari auf einem echten Gerät, echte Handys, große Abenteuer wie die Schicksalsklinge im Editor.

## Regeln

- Keine Spieldaten einchecken. Nicht pushen oder veröffentlichen ohne Freigabe.
- `Nativ/src/` wird von `Nativ/tools/prepare_sources.py` erzeugt, dort nichts von Hand ändern. Neu erzeugen mit `Nativ/tools/quellen_neu.py`.
- Funktionen ohne Deklaration müssen `int` liefern: WebAssembly bricht bei falscher Signatur ab.
- Oberfläche immer auch in Handygröße prüfen (hoch und quer).

Test der Knöpfe und ZIPs: `node web/test/bedientest.js [handy|quer|tablet]`. Rauchtest und Pfade auf diesem Rechner: [docs/bauen-und-testen.md](../docs/bauen-und-testen.md).

## Stand 28.12.2026

Geprüft in Edge (ohne Fenster): Start, Laden, Speichern über Neuladen hinweg, Stadt, Generator (Anfang), Tonausgabe, Touch in simulierter Handygröße, 30 Bilder/s. Kampf: Absturz beim Tod großer Gegner (fremder Funktionstyp, `Quelle/seg032.c`) behoben. Nachgestellt mit erzwungenem Wolfskampf F122: vorher Absturz in Runde 0, danach vier volle Runden ohne Fehler, nicht bis zum Sieg gespielt. Editor und Spiel auch in Firefox (Playwright). Startseite, Spiel und Editor in fünf Größen angesehen (360 × 640 bis 1280 × 800). WebKit (Playwright, PC- und Handygröße) seit 28.12.2026. Ungeprüft: lange Partien, Safari auf einem echten Gerät, echte Handys.

Andere Browser-Fassungen: MobileEyes (Kerygma83/mobile-eyes, GPL v3, mobile Oberfläche) und die des Hauptprojekts (`Browser/`, dort nichts ändern).
