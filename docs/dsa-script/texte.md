# Texte und Sprachen

Alle Texte eines Abenteuers können in einer eigenen Datei stehen statt im Skript. Das hält das Skript kurz, macht Korrekturlesen leichter und erlaubt Übersetzungen.

## allgemein/texte_de.json

Im Ordner des Abenteuers, ein Name je Text:

```json
{
 "notiz": "Alle Texte des Abenteuers",
 "ankunft": "Euer Weg führt in ein kleines Dorf. In einem Haus am Platz brennt noch Licht.",
 "spuren_gefunden": "%s kniet nieder. Klebrige Fäden, ganz frisch.",
 "ende": "Die Witwe bewirtet euch.\n\nIhr habt das Abenteuer bestanden!"
}
```

Im Skript steht dann `texte.` und der Name, überall wo ein Text hingehört:

```
bei neues_spiel
  ausgabe texte.ankunft

  ausgabe format(texte.spuren_gefunden, name(held))
```

- `\n` ist ein Zeilenwechsel im Textfenster, `%s` und `%d` füllt `format` aus, wie im Skript.
- `"notiz"` ist ein Kommentar, JSON kennt sonst keine.
- Texte direkt im Skript (`ausgabe "…"`) gehen weiter. Beides darf gemischt sein.
- Die Prüfung beim Laden meldet einen Fehler, wenn ein `texte.name` in `texte_de.json` fehlt, und einen Hinweis, wenn ein Text nirgends benutzt wird.
- In den JSON-Dateien steht `"texte.name"` als Wert, wo ein Text hingehört, zum Beispiel bei `haustür` und `gerüchte` im Stadtplan.

Alle Abenteuer in `abenteuer/` außer der Schicksalsklinge sind so gebaut. Die Schicksalsklinge liest ihre Texte aus den Dateien des Originalspiels, siehe [intern.md](intern.md).

## allgemein/namen.json

Namen, die das Spiel zeigt, stehen in `namen.json`: Orte, Gebäude, Personen, Gegenstände, Begleiter, Monster, Dungeons. Sie werden nicht übersetzt, darum gibt es nur eine Datei.

```json
{
 "birkenau": "Birkenau",
 "haus_der_witwe": "Haus der Witwe",
 "witwe_alruna": "Witwe Alruna"
}
```

Im Skript und in den JSON-Dateien heißen sie `namen.` und der Name:

```
ort dorf namen.birkenau, 200, 150
  gebäude namen.haus_der_witwe
    gesicht gesichter.alte_frau
    dialog mit_gesicht, namen.witwe_alruna, texte.witwe_bitte
```

```json
"W": {"art": "sonder", "name": "namen.haus_der_witwe"}
```

- Erlaubt bei `ort`, `kreuzung`, `gegenstand`, `begleiter`, `monster`, `gebäude` und überall, wo das Skript einen Text braucht. Im Stadtplan bei `name` der Gebäude, im Dungeon bei `name`.
- Der Titel bei `abenteuer` bleibt in Anführungszeichen: Die Startseite und die Werkzeuge lesen ihn direkt aus `start.abt`.
- Die Grenzen bleiben: ein Gegenstand höchstens 25 Zeichen, ein Monster 20, ein Begleiter 15.
- Fehlt ein Name in `namen.json`, ist das ein Fehler, wird einer nirgends genannt, ein Hinweis.

## Alles in den Tabellen

Hat ein Abenteuer `texte_de.json` oder `namen.json`, meldet die Prüfung jeden Text, der noch direkt im Skript oder in einer JSON-Datei steht, als Hinweis mit Datei und Zeile: „Text direkt im Skript“, „Name direkt im Skript“, „Text direkt in der Datei“. So sieht man, was vor einer Übersetzung noch fehlt. Ein Fehler ist es nicht, beides darf gemischt sein.

Nicht gemeldet wird, was das Spiel nicht zeigt: `sprache "en"`, Texte rechts von `=` oder `!=` (`sprache_jetzt() = "de"`), Namen von Dateien und Ordnern (`lade`, `dungeon … "keller"`, `zurück "holz"` im Block `wände`), Texte ohne Buchstaben und der Titel bei `abenteuer`. Abenteuer ohne diese Dateien bekommen keinen Hinweis, wie die ersten Schritte der Anleitung.

## Andere Sprachen

Eine Übersetzung ist eine weitere Datei mit denselben Namen, zum Beispiel `texte_en.json`:

```json
{
 "ankunft": "Your path leads into a small village. A light is still burning in a house on the square."
}
```

- Was in der Übersetzung fehlt, bleibt deutsch. So lässt sich nach und nach übersetzen. Die Prüfung nennt je Sprache als Hinweis, welche Texte noch fehlen: die ersten 20 mit Namen, dann nur noch „und N weitere“.
- Ein Name, den es in `texte_de.json` nicht gibt, ist ein Fehler.
- Das Kürzel ist frei, üblich sind die zwei Buchstaben der Sprache: `en`, `fr`, `nl`.

Welche Sprache gilt:

| Wie | Wirkung |
|---|---|
| Auswahl „Sprache“ auf der Startseite im Browser | erscheint, sobald das Abenteuer eine zweite `texte_xx.json` hat, gilt vom Start an. Die Seite merkt sich die Wahl je Abenteuer |
| Umgebungsvariable `DSA_SPRACHE=en` vor dem Start | ebenso, für die Windows-Fassung und die Tests |
| `sprache "en"` im Skript | wechselt sofort, zum Beispiel nach einer Frage zu Beginn. `sprache "de"` schaltet zurück |
| `sprache_jetzt()` | das Kürzel der gewählten Sprache, groß geschrieben wie alle Texte: `DE`, `EN` |

Beispiel, eine Frage beim Start:

```
bei neues_spiel
  wenn frage_pflicht("Sprache / Language", "Deutsch", "English") = 2
    sprache "en"
  ausgabe texte.ankunft
```

Haustür und Gerüchte einer Stadt wechseln die Sprache, wenn die Gruppe die Stadt das nächste Mal betritt.

Der Spielstand merkt sich die Sprache (Zeile `*sprache en` in seiner Datei des Abenteuers): Nach dem Laden gilt die Sprache, in der gespielt wurde, auch wenn auf der Startseite eine andere gewählt war. Das Neuladen im laufenden Spiel behält die zuletzt gewählte. Geprüft in `pruefe.mjs --umstellung`.

Geprüft mit `test/abenteuer/bausteine` (Test „Sprache“: umschalten, Übersetzung, fehlender Text bleibt deutsch) und den Fällen in `pruefe.mjs --pruefung`.

## Im Editor

Die Erweiterung für VS Code und der Editor im Browser:

- schlagen nach `texte.` und `namen.` alle Einträge vor, auch in den JSON-Dateien (`"texte.` tippen),
- zeigen den Text, wenn die Maus über dem Verweis steht, mit Übersetzungen und der Zahl der Stellen,
- springen mit F12 zum Eintrag und zeigen mit Umschalt+F12 alle Stellen, die ihn nennen: Skripte, JSON-Dateien, Übersetzungen,
- benennen mit F2 einen Eintrag überall um: im Skript, in den JSON-Dateien, den Eintrag selbst und jede Übersetzung. Ebenso `ressourcen.`,
- schreiben in `texte_de.json` und `namen.json` über jeden Eintrag, wie oft er benutzt wird („2 Verweise“, „nirgends benutzt“). Ein Klick zeigt die Stellen,
- schlagen in den JSON-Dateien feste Werte vor: Blickrichtungen (`nord`, `ost`, `süd`, `west`), Gebäudearten, Götter, Monster bei `art` im Kampf, Gegenstände bei `beute`.
