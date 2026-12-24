# Plan: Abenteuer bearbeiten, während das Spiel läuft

Stand 16.12.2026. Stufe 1 und 2 sind gebaut und von Hand erprobt, Stufe 3 nicht. Was unter „Was es schon gibt“ über den Code steht, stammt aus dem Lesen von `Nativ/abenteuer/skript.c`, `skript.h`, `abenteuer.c`, `abenteuer/pruefen.mjs` und `web/seite/start.js`, nicht aus Versuchen.

## Ziel

Das Spiel läuft, daneben ist der Ordner des Abenteuers im Editor offen. Nach dem Speichern lädt das Spiel das Skript neu, die Gruppe bleibt, wo sie ist, und die Merker behalten ihre Werte. Fehler zeigt der Editor schon beim Speichern an der richtigen Zeile.

Heute heißt jede Änderung: Spiel beenden, prüfen, neu starten, Spielstand laden, zur Stelle laufen. Mit Neuladen fällt das weg, und man kann eine Szene ändern und gleich wieder ausprobieren.

## Was es schon gibt

| Baustein | Wo | Nutzen für das Neuladen |
|---|---|---|
| Skripte werden beim Start übersetzt und dann gedeutet, nicht in das Spiel gebaut | `skript.c` | Neuladen braucht keinen neuen Bau |
| Laden ganz oder gar nicht: bei einem Fehler gelten alle Dateien nicht, die Zähler werden zurückgesetzt | `lade_alle()` in `skript.c` | Die Zähler sind genau die Stellen, die ein Zurücksetzen braucht |
| Merker als Text sichern und zurücklesen, unbekannte Namen stören nicht, fehlende behalten ihren Startwert | `skript_sichern()`, `skript_lesen()` | Die Merker überleben das Neuladen |
| Fehlermeldung mit Datei und Zeile | `skript_meldung()` | Der Editor kann die Zeile markieren |
| Prüfung ohne Fenster, dieselbe wie beim Start des Spiels | `node abenteuer/pruefen.mjs <ordner>` (WebAssembly mit `DSA_PRUEFEN`) | Fehler im Editor, ohne das Spiel zu stören |
| Alle Befehle und Merker mit Angaben und Beschreibung | `Nativ/abenteuer/befehle.txt`, `Nativ/tools/skript_tabellen.py` | Grundlage für Vorschläge und Hilfe im Editor |
| Windows-Bau | `Nativ/build/SCHICK_PORT.EXE --abenteuer <ordner>` | Das Spiel läuft in einem eigenen Fenster neben dem Editor |

Eigene Gegenstände haben Nummern ab 254. Seit „Gegenstände über Abenteuer hinweg“ (16.12.2026) vergibt das Laden eines Spielstands sie über den vollen Namen neu, und das Neuladen nutzt denselben Weg. Eigene Gegenstände dürfen beim Arbeiten also umsortiert werden.

## Entscheidung: Visual Studio Code statt Browser

| | Erweiterung für VS Code | Browser: Spiel links, Editor rechts |
|---|---|---|
| Wo die Dateien liegen | im Ordner des Abenteuers auf der Platte, mit Git | im Speicher des Browsers (IndexedDB). Heute holt `start.js` das Abenteuer per `fetch` vom Server und schreibt es in den Speicher des Spiels. Zurück auf die Platte nur über Herunterladen oder die Dateizugriffs-Schnittstelle (nur Chrome und Edge) |
| Bilder, Karten, JSON | wie jede andere Datei im Ordner | Hochladen und Verwalten selbst bauen |
| Farben für die Sprache | eine Grammatikdatei (JSON) | Monaco einbauen, Sprache dort anmelden |
| Vorschläge und Hilfe | eine kleine Erweiterung liest eine aus `befehle.txt` erzeugte Liste | gleich viel Arbeit wie bei VS Code |
| Fehler beim Speichern | `pruefen.mjs` aufrufen, Zeilen „Datei, Zeile n“ in Markierungen umsetzen | dieselbe Prüfung im Hintergrund der Seite laufen lassen |
| Dateibaum, Suchen, Git, mehrere Dateien | hat VS Code | selbst bauen oder fehlt |
| Spiel und Editor verbinden | das Spiel beobachtet den Ordner oder lädt per Taste neu | beides auf einer Seite, direkt |
| Aufwand (geschätzt) | klein | deutlich größer |

VS Code ist kostenlos und hat schon alles außer der Sprache. Zu bauen ist nur, was DSA Script betrifft. Der Browser lohnt sich erst, wenn jemand ohne Installation Abenteuer schreiben soll. Er bleibt ein späterer Schritt und nutzt dann dieselbe Grammatik und dieselbe Liste der Befehle.

**Nachtrag 16.12.2026:** Als Spielzeug gibt es ihn inzwischen: Monaco neben dem Spiel, mit `kern.js` der Erweiterung, Speichern lädt neu, Abenteuer als ZIP hinein und heraus. Siehe [web/CLAUDE.md](../web/CLAUDE.md#editor-neben-dem-spiel-ein-spielzeug-stand-16122026). Die Erweiterung für VS Code bleibt der Weg für ernsthafte Arbeit.

## Stufen

### Stufe 1: Neuladen im Spiel (gebaut am 16.12.2026)

Bedienung für Autoren: [editor.md](dsa-script/editor.md). Code: `Nativ/abenteuer/neuladen.c`, Test: `pruefe.mjs --neuladen`.

**Auslöser:** F9 (`dsa_platform_sdl2.cpp` setzt `abenteuer_neuladen_taste`) oder, mit `DSA_BEOBACHTEN=1`, eine geänderte Datei im Ordner. Das Spiel vergleicht höchstens einmal je Sekunde Name, Größe und Zeit aller Dateien, drei Ebenen Unterordner eingeschlossen (`bilder/gebaeude/<name>/`, seit 24.12.2026), und lädt erst, wenn der Ordner eine Sekunde lang gleich bleibt. Nach dem Laden steht drei Sekunden lang „NEU GELADEN.“ in der Ortszeile, ohne Wegklicken; ein Fehler kommt weiter als Fenster.

**Ruhige Stelle:** zu Beginn eines Durchgangs von `game_loop()` (`Quelle/seg002.c`), wenn kein Kampf läuft und die Gruppe in einem Ort oder Dungeon steht. In Gebäuden und auf Reisen laufen eigene Schleifen, dort wartet der Wunsch.

**Ablauf:** Neu laden ist Speichern und Laden ohne Datei dazwischen. Das Laden eines Spielstands kann eigenständige Abenteuer schon in einer neueren Fassung öffnen (`paket.c`), genau das wird hier genutzt.
1. `load_area_description(0)` schreibt Karte, Automap und Orte des Gebiets nach `TEMP`, `abenteuer_sichern()` den Stand des Abenteuers nach `TEMP/PHEX2.LTX`. Geht das nicht, bleibt es bei der alten Fassung.
2. Jedes Modul nennt in einer Liste die Variablen, die das geladene Abenteuer bestimmen (`zustand.h`: `skript.c`, `skript_abenteuer.c`, `daten.c`, `welt.c`, `ressourcen.c`, `abenteuer.c`, `pruefung.c`). Ihr Abbild vom Programmstart wird eingesetzt, das aktuelle beiseitegelegt. Dann lädt `abenteuer_neu_einlesen()` wie beim Start: ergänztes Abenteuer, Skripte, JSON-Dateien, Prüfung.
3. Gelungen: `abenteuer_lesen()` und `abenteuer_geladen()` wie nach dem Laden eines Spielstands. Fehler: das beiseitegelegte Abbild zurück, dazu die Tabellen des Spiels, die das Laden füllt (Orte und Wege der Landkarte), Meldung im Spiel.

**Fehler, die sonst das Spiel beenden** (`stirb()` in `welt.c`, zu viele Wegweiser in `skript_abenteuer.c`), rufen vorher `abenteuer_neuladen_fehler()`. Während des Neuladens kehrt das mit `longjmp` zurück. `daten_laden_versuch()` und `pruefung_versuch()` geben Fehler zurück statt zu beenden.

**Speicher:** Die alte Fassung wird nie freigegeben, Zeiger darauf können noch im Spiel stehen. Das kostet einige hundert KB je Neuladen.

**Geprüft:** `pruefe.mjs --neuladen` mit dem Abenteuer aus `test/abenteuer/umstellung/`: unverändert neu laden, Fehler im Skript, neue Fassung mit `umstellung`, verschobenen Dungeonnummern und geänderter Karte. Die Windows-Exe startet mit `DSA_BEOBACHTEN=1` und meldet den beobachteten Ordner. **Von Hand erprobt (16.12.2026):** Windows-Spiel aus VS Code gestartet, in der Mühle eine neue `einmal`-Stelle mit eigenem Gegenstand und Bild gespeichert, das Spiel lud neu, und die Gruppe fand den Gegenstand. Browser-Fassung: `web/test/editortest.js` (16.12.2026). **Nicht geprüft:** F9 für sich, eigene Welt mit geänderten Wegen, der Hinweis im Dungeon.

**Grenzen:**
- Ein Abenteuer, das die Schicksalsklinge ergänzt, hat keinen eigenen Stand. Neu geladen werden nur seine Skripte, Merker gehören dort dem Spiel und bleiben ohnehin.
- Wird ein Bild (PNG) geändert, ohne neu zu laden, und ist es kaputt, zeigt das Spiel Ersatz (schwarzes Ortsbild, leeres Porträt, Karte des Spiels) und schreibt die Ursache ins Protokoll. Neu laden prüft alle Bilder vorher.
- Fallen Wege der eigenen Welt weg, bleiben ihre alten Einträge in der Tabelle des Spiels stehen, erreichbar sind sie nicht mehr.

### Stufe 2: Erweiterung für VS Code (gebaut am 16.12.2026)

Ordner `editor/vscode/`, Bedienung und Einstellungen in seiner [README](../editor/vscode/README.md), Aufbau, Tests und Packen in [ENTWICKELN.md](../editor/vscode/ENTWICKELN.md). Reines JavaScript ohne fremde Pakete und ohne Übersetzen. `kern.js` enthält alles, was VS Code nicht braucht, `extension.js` verbindet es mit dem Editor.

- **Farben:** TextMate-Grammatik `syntaxes/dsa-script.tmLanguage.json`. Einrücken nach Blockzeilen und Falten nach Einrückung in `language-configuration.json`.
- **Vorschläge, Hilfe, Angaben:** `Nativ/tools/skript_tabellen.py` schreibt `editor/vscode/befehle.json` mit allen Befehlen, Merkern, Ereignissen (Beschreibung aus `ereignisse.md`), Namen und Teilen von Truhen. Was die Fassung aus `dsa_script` noch nicht kennt oder `nutzt intern` braucht, schlägt die Erweiterung nicht vor. Eigene Namen (Merker, Funktionen mit Angaben, Orte, Wege, Dungeons, Gegenstände) liest sie aus den `.abt`-Dateien des Ordners, dazu „Gehe zu Definition“.
- **Prüfung:** nach jedem Speichern einer `.abt`-, `.json`- oder `.png`-Datei `abenteuer/pruefen.mjs <ordner>` mit dem Node von VS Code (`ELECTRON_RUN_AS_NODE`). Fehler rot, Hinweise gelb, Ergebnis in der Statusleiste. Eine neue Prüfung bricht die laufende ab.
- **Spiel:** `SCHICK_PORT.EXE --abenteuer <ordner> --fenstermodus` mit `DSA_BEOBACHTEN=1`, Ausgabe im Bereich „DSA Script“. Speichern löst so das Neuladen aus Stufe 1 aus.
- **Bausteine:** `snippets/dsa-script.json`.
- **Installieren:** `python editor/vscode/packen.py --einbauen` packt eine `.vsix` ohne npm und schreibt das Repo als Vorgabe für `dsaScript.repo` hinein. Für andere baut `packen.py --release` seit dem 17.12.2026 ein Paket, das ohne Repo läuft ([ENTWICKELN.md](../editor/vscode/ENTWICKELN.md)). Die Icons (Logo „Das Schwarze Auge“, Schriftzug „Die Schicksalsklinge“) schneidet `icon.py` dabei aus den Spieldaten, ins Repo kommen sie nicht.

**Geprüft:** `node editor/vscode/test/kern_test.js` (Vorschläge, Hilfe, Angaben, eigene Namen, Meldungen, Grammatik, Einrücken). `node editor/vscode/test/vscode_test.js` startet ein echtes VS Code mit leerem Profil: Sprache, Farben (über den inneren Befehl `_workbench.captureSyntaxTokens`), Vorschläge, Bausteine, Angaben, Hilfe, Definition, Fehler nach Speichern und wieder weg, mit `DSA_PROGRAMM` auch Spiel starten und beenden, mit `DSA_PAKET` das fertige Paket ohne Repo. Von Hand: eine kurze Sitzung mit der Mühle (Starten, Speichern, Neuladen), siehe Stufe 1. **Nicht geprüft:** eine längere Sitzung, ein fremder PC, Linux und macOS.

**Grenzen:** Die eigenen Namen kommen aus einfachen Mustern je Zeile, nicht aus dem Übersetzer des Spiels. Werte, die erst in einem Block entstehen (`held = …`), kennt die Erweiterung nicht. Ein Sprachserver mit dem Übersetzer des Spiels (als WebAssembly) würde das lösen, lohnt aber erst, wenn das hier nicht reicht.

### Stufe 3: Komfort (Ideen)

- Aus dem Editor an eine Stelle springen: Ort, Dungeonebene, Feld (`versetze`, `springe` auf jede Dungeonebene). Der Editor schreibt den Wunsch in eine Datei, die das Spiel beobachtet.
- Merker live ansehen und ändern.
- Klick auf eine Fehlermeldung im Spiel öffnet die Zeile im Editor.

## Offene Punkte und Risiken

- Zeiger auf Texte oder Tabellen des alten Skripts: Neu geladen wird nur in der Hauptschleife, also ohne offenes Menü oder laufendes Ereignis, und der alte Speicher bleibt liegen. Ein Zeiger auf die alte Fassung zeigt also auf Gültiges, nur Veraltetes. Nicht vollständig durchsucht.
- Neue Variablen in den Modulen gehören in deren Liste für `zustand.h`. Fehlt eine, behält sie nach dem Neuladen den alten Wert. `pruefe.mjs --neuladen` merkt das nur, wenn der Test sie berührt.
- Merker, die beim Bearbeiten umbenannt werden, verlieren ihren Wert. Wie bei einer neuen Version, nur ohne `umstellung`.
- Fällt der Ort oder Dungeon weg, in dem die Gruppe steht, setzt `abenteuer_geladen()` sie an den Anfang, wie beim Laden eines Spielstands.
- Wie lange `pruefen.mjs` für ein Abenteuer braucht, ist nicht gemessen. Bei mehr als etwa einer Sekunde nur beim Speichern prüfen, nicht beim Tippen.

## Arbeitsweise

Im Repo arbeiten mehrere Sessions gleichzeitig. Diese Arbeit läuft deshalb in einem eigenen Worktree auf einem eigenen Branch, der von `modularisierung` abzweigt und nach jeder Stufe dorthin zurückgeführt wird. Für Stufe 1 gelten die Tests aus [CLAUDE.md](../CLAUDE.md), dazu der Rauchtest im Browser.
