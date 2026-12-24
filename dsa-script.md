# An DSA Script arbeiten

**Du willst ein Abenteuer schreiben?** Dann ist das hier die falsche Seite, beginne mit der [Anleitung](docs/dsa-script/README.md).

Diese Seite ist für die Arbeit an der Sprache selbst.

| Was | Datei |
|---|---|
| Anleitung für Autoren, mit Übersicht aller Seiten | [docs/dsa-script/](docs/dsa-script/README.md) |
| Was zugesagt ist und wie sich die Sprache ändern darf | [versionen.md](docs/dsa-script/versionen.md) |
| Innere Befehle, Technik, Schicksalsklinge ergänzen | [intern.md](docs/dsa-script/intern.md) |
| Grenzen des heutigen Spiels und woher sie kommen | [grenzen.md](docs/dsa-script/grenzen.md) |
| Was wir gelernt haben, geprüft und ungeprüft | [docs/gelerntes.md](docs/gelerntes.md) |
| Alle Tests | [test/README.md](test/README.md) |

## Für die Arbeit an der Sprache

- **Wo was steht:** `Nativ/abenteuer/skript.c` übersetzt und führt aus, `daten.c` liest JSON, `pruefung.c` prüft das Zusammenspiel, `befehle.txt` nennt alle Befehle. Aus `befehle.txt` entstehen `skript_tabellen.c`, `befehle.md`, `namen.md`, das Ende von `intern.md` und `editor/vscode/befehle.json` (samt der Hilfe aus `editor/vscode/hilfe/*.json`) mit `python Nativ/tools/skript_tabellen.py`.
- **Editoren:** Neue Befehle und Namen kennen VS Code und der Browser-Editor über `befehle.json` von selbst. Eine neue Gruppe fester Namen bekommt eine Datei in `editor/vscode/hilfe/`, selbst geschrieben nach dem Quelltext, nie aus dem Handbuch. Tests: `node editor/vscode/test/kern_test.js`, `node editor/vscode/test/vscode_test.js`, `node web/test/editortest.js`.
- **Seit 17.12.2026 benutzen Fremde die Sprache** (Release der Erweiterung, DSA Script 0.9). Sie darf sich weiter ohne alte Formen ändern. Was alte Abenteuer bricht, mit der Umstellung in [versionen.md](docs/dsa-script/versionen.md) und ins [CHANGELOG der Erweiterung](editor/vscode/CHANGELOG.md) schreiben. Beim Nutzer kommt eine Änderung erst mit dem nächsten Release an.
- **Öffentliche Schnittstelle:** so wenig wie möglich, nur was ein neues Abenteuer braucht. Anderes mit `!` kennzeichnen, es steht dann nur in [intern.md](docs/dsa-script/intern.md). Vor jeder Änderung [versionen.md](docs/dsa-script/versionen.md) und „Die Schnittstelle ändern“ in `intern.md` lesen.
- **So früh wie möglich prüfen:** Was beim Laden feststeht, gehört in die Prüfung beim Laden, nicht erst in den Ablauf. Sicher falsch ist ein Fehler, nur verdächtig ist ein Hinweis.
- **Jede neue Regel** bekommt einen Fall in `test/abenteuer/pruefung.mjs` und darf in der Schicksalsklinge keinen Fehler melden. Meldet sie dort einen, ist meist die Regel falsch.
- **Karten** liest `pruefung.c` so, wie das Spiel sie sieht. Deshalb gilt dieselbe Regel für eigene und für Originalkarten.
- **Die Sprache beschreibt das Abenteuer, nicht das Spiel von heute:** Grenzen des alten Codes, etwa vier Hausformen, ein Byte je Gegenstand in Truhen oder 20 Einträge in einer Auswahl, gehören nicht in die Sprache. Das Skript darf mehr verlangen. Kann das Spiel es noch nicht, meldet die Prüfung einen **Hinweis**, und das Spiel nimmt einen Ersatz, zum Beispiel wieder die erste Hausform. Es gibt keinen Fehler und keinen Absturz. Später kann das Spiel aufholen, ohne dass sich ein Abenteuer ändert.
- **Quelle/** bleibt unberührt, wenn es anders geht. Das Werkzeug schaltet die Prüfung deshalb mit der Umgebungsvariablen `DSA_PRUEFEN` ein und nicht mit einem neuen Schalter im Spiel.

Tests nach einer Änderung, alle müssen BESTANDEN melden. `node test/alles.mjs` wählt sie nach den geänderten Dateien und lässt sie parallel laufen, einzeln:

```
python test/abenteuer/bauen.py
node test/abenteuer/pruefe.mjs --sprache
node test/abenteuer/pruefe.mjs --daten
node test/abenteuer/pruefe.mjs --pruefung
node test/abenteuer/pruefe.mjs --umstellung
node test/abenteuer/pruefe.mjs --helden
node test/abenteuer/pruefe.mjs --neuladen
node abenteuer/spielen.mjs test/abenteuer/bausteine     # ebenso muehle, vorlage, sonnenkoenig, suedweg
node abenteuer/pruefen.mjs
```

## Die Vorlage

`abenteuer/vorlage/` ist das kleinste vollständige Abenteuer zum Kopieren und steht auch in [abenteuer-bauen.md](docs/dsa-script/abenteuer-bauen.md) (gleich halten). [erste-schritte.md](docs/dsa-script/erste-schritte.md) baut darauf auf: nach Änderungen an der Vorlage nachspielen. Ihr Ordner `meta/` wird beim Kopieren nicht mitgenommen. `skripte/spielressourcen.abt` darin wird geladen und gibt Namen des Spiels als `nenne` eigene Namen, zum Nachschlagen mit Farbe und Hilfe im Editor. Dateien nur mit Kommentaren meldet die Prüfung nicht als „nicht geladen“.
