# Testen

Zwei Werkzeuge testen dein Abenteuer, ohne dass jemand spielt:

| Befehl | Frage, die er beantwortet |
|---|---|
| `node abenteuer/pruefen.mjs abenteuer/mein_abenteuer` | Ist alles richtig geschrieben und passt es zusammen? |
| `node abenteuer/spielen.mjs abenteuer/mein_abenteuer` | Ist es lösbar, und geschieht das Richtige? |

Nach jeder Änderung prüfen, vor allem wenn eine KI mitschreibt. VS Code prüft bei jedem Speichern von selbst, dafür genügt die Erweiterung. Die beiden Befehle in der Konsole brauchen das Repo mit gebauter Prüfung ([was nur mit dem Repo geht](../installieren.md#was-nur-mit-dem-repo-geht)).

## Prüfen

Dieselbe Prüfung läuft an zwei Stellen:

| Wo | Fehler | Hinweise |
|---|---|---|
| Werkzeug `abenteuer/pruefen.mjs` | ja, Ende mit 1 | ja |
| Spiel, bei jedem Start | ja, das Spiel beginnt nicht | nein |

Die Regeln gibt es nur einmal, in C: `skript.c`, `daten.c` und `pruefung.c` in `Nativ/abenteuer/`. `pruefen.mjs` enthält keine eigenen Regeln. Es startet das Spiel als WebAssembly in Node, ohne Fenster, mit der Umgebungsvariablen `DSA_PRUEFEN`. **DOSBox ist nicht nötig**, auch kein Browser. Damit lädt das Spiel das Abenteuer, gibt Fehler und Hinweise aus und endet. So können Werkzeug und Spiel nie verschieden urteilen.

Ohne Ordner prüft das Werkzeug alle Abenteuer.

| Voraussetzung | Wozu |
|---|---|
| Node | führt das Werkzeug aus |
| Testbau: `python test/abenteuer/bauen.py`, einmal und nach jeder Änderung am C-Code | das Spiel als WebAssembly. Dafür braucht es Python und Emscripten, siehe [bauen-und-testen.md](../bauen-und-testen.md) |
| eigene Kopie des Spiels | nur ihre Dateien, zum Beispiel `SCHICK.DAT` für Kampfplätze und Stadtpläne. Liegt sie nicht am üblichen Platz von GOG, den Ordner in `DSA_GAME_DIR` angeben |

### Fehler

| Bereich | Was geprüft wird |
|---|---|
| Dateien | `start.abt` und alle genannten Dateien sind da, keine doppelt, überall dieselbe Fassung |
| Sprache | Schreibweise, Einrückung, unbekannte Namen mit Vorschlag, Zahl der Angaben, Texte zu lang, unbekannte Zeichen, Merker, die sich nur lesen lassen |
| Feste Angaben | Held 0 bis 6, Nummern von Gesicht, Bild, Klang, Gegenstand, Talent und so weiter, falscher Vorsatz (`talente.` statt `gegenstände.`), eine Zahl, wo es Namen gibt (Talent, Zauber, Porträt, Bild, Klang …), außer bei der Blickrichtung, Text statt Zahl und umgekehrt, Platz einer Liste, Teilen durch 0, Platzhalter und Werte bei `format` |
| JSON | Schlüssel, Werte, Maße der Pläne, Grenzen wie 44 Türen |
| Stadt | `gebäude` im Skript steht im Stadtplan, Gebäude an einer Straße, Wegweiser aus `weg` im Stadtplan, `stelle` und `beginn` auf einer Straße. Gilt auch für Stadtpläne des Originals |
| Dungeon | Eingang, `stelle` und Treppenziel sind begehbar, `truhe` steht auf einer Truhe, Ebene vorhanden |
| Kampf | der Kampfplatz ist bekannt oder die Plätze sind genannt, niemand steht im Hindernis, auf einem anderen oder neben dem Brett |
| Aufrufe | `kampf`, `dungeon_betreten`, `versetze`, `versetze_stadt`, `auf_karte` und `kartenfeld` mit festen Zahlen zeigen auf etwas Vorhandenes |

### Hinweise

- Erreichbarkeit: Die Prüfung läuft die Karte vom Eingang aus in Gedanken ab, Feld für Feld und über Treppen. Was sie so nicht erreicht, meldet sie: Tür, Treppe, Truhe, `stelle`, Kampf. Türen und öffnende Wände (`G`) gelten als offen. Es bleibt ein Hinweis, weil das Skript die Gruppe auch mit `versetze` dorthin bringen kann.
- Ort ohne Verbindung zum Beginn, Kreuzung mit nur einem Weg, Wegweiser ohne Weg, Gebäude ohne Straße zum Wegweiser.
- Truhe ohne Eintrag im Skript, Kampf, den niemand beginnt, Kampf aus dem Original.
- Gebäude `sonder` ohne Block `gebäude`, Abenteuer ohne Beginn.
- Neue Version gegenüber `meta/versionen.json`: Merker, deren Wert verloren geht, neue Merker ohne Umstellung, fehlende Orte und Dungeons. Bei gleicher Version und anderem Spielstand ist es ein Fehler, siehe [Version festhalten](spielstaende.md#version-festhalten).
- Funktion, Merker oder Datei wird nicht benutzt, Zeile wird nie erreicht.
- Vereinbart, aber ohne Wirkung im Spiel: `zahl` und `nenne`, die niemand benutzt (nicht in einer Datei nur mit Namen, wie `spielressourcen.abt`), ein Feld mit Namen ohne `art`, `stelle`, `truhe` und `"feld"`, ein eigenes Monster, das nirgends kämpft, ein eigener Gegenstand, der nie vorkommt, ein Begleiter, der nie dazukommt.
- `meta/nutzung.json` veraltet.
- Ein Wert wird gesetzt, aber nie gelesen (meist ein Tippfehler), ein Merker wird nie gesetzt.
- `%s` oder `%d` in einem Text ohne `format`.
- Zwei Felder lange Tiere (Hund, Wolf, Tiger, Löwe) mit dem hinteren Feld im Hindernis.

### Was sie nicht findet

- Angaben, die erst beim Spielen entstehen, zum Beispiel `schaden held, 1` mit `held = -1`. Dann endet nur das laufende Ereignis, mit einer Meldung.
- Rätsel ohne Lösung, zu schwere Kämpfe. Dafür gibt es den [Lösungsweg](testen.md#durchspielen), der das Abenteuer automatisch durchspielt.
- Endlosschleifen. Im Spiel bricht eine nach 30 Millionen Anweisungen ohne Frage an den Spieler ab, mit Meldung.
- Alle Fehler auf einmal, wenn einer außerhalb eines Blocks steht. Fehler in Blöcken nennt sie bis zu 40 zusammen. Fehler im Zusammenspiel kommen erst, wenn die Sprache stimmt.

## Durchspielen

```
node abenteuer/spielen.mjs abenteuer/mein_abenteuer
```

Die Prüfung sagt nicht, ob sich das Abenteuer lösen lässt. Das zeigt dieser Befehl: Er spielt ohne Fenster die Lösung und alle Tests aus dem Ordner des Abenteuers und nennt am Ende die Skriptzeilen, zu denen keiner kam. Kein Raten, keine KI: Das Werkzeug führt die Angaben genau so aus, wie sie dastehen. **Wer das Abenteuer mit einer KI schreibt, lässt sie beide Dateien gleich mitschreiben.**

| Datei | Inhalt |
|---|---|
| `andere/loesung.json` | der kürzeste Weg zum Sieg, nur Handlungen. Nach dem letzten Schritt muss `abenteuer_ende` gelaufen sein, das prüft das Werkzeug selbst |
| `andere/tests.json` | benannte Tests: andere Enden, Nebenwege, Fallen. Dazu, was dabei geschehen muss |

Beide sind freiwillig, das Spiel liest sie nicht, und in die Browser-Fassung kommen sie nicht mit.

```
{
  "schritte": [
    {"stadt": [6, 4]},
    {"hinein": [6, 3], "antworte": {"EHERING": "NATÜRLICH", "WAS TUT IHR": "LAUSCHEN"}},
    {"geh": [0, 2, 1], "truhe": [1, 1]},
    {"geh": [0, 8, 10]},
    {"hinein": [6, 3]}
  ]
}
```

Der zweite Test hier stammt aus einem Abenteuer mit Frist, die Vorlage hat keine:

```
{
  "tests": {
    "Auftrag ablehnen": [
      {"stadt": [6, 4]},
      {"hinein": [6, 3], "antworte": {"EHERING": "EIN ANDERMAL"}, "prüfe": {"auftrag": 0, "dungeon_nr": 0}}
    ],
    "zu spät": [
      {"warte": 200, "erwarte": "ZU SPÄT"}
    ]
  }
}
```

Jeder Test und die Lösung beginnen ein neues Spiel. Ein Schritt enthält eine oder mehrere dieser Angaben, in dieser Reihenfolge ausgeführt:

| Angabe | Bedeutung |
|---|---|
| `"ab": "Name"` | nur im ersten Schritt eines Tests: erst die Schritte des Tests „Name“, dann diese. So zweigen mehrere Tests von einem gemeinsamen Anfang ab, siehe unten |
| `"proben": "gelingen"` | ab hier gelingt jede Probe auf Talente, Eigenschaften und Zauber. Sonst `"misslingen"`, `"patzer"` (misslingt, und `war_patzer()` sagt 1) oder `"würfeln"` (Anfang). Wer nicht zaubern kann oder zu wenig Astralpunkte hat, dem misslingt der Zauber immer |
| `"kampf": "gewonnen"` | ab hier das Ergebnis jedes Kampfs (Anfang). Sonst `"verloren"` oder `"geflohen"`. `"ausspielen"` kämpft wirklich, als Computerkampf ohne Magie, mit den Würfeln des Spiels |
| `"warte": 12` | so viele Stunden vergehen |
| `"benutze": "gegenstände.feuerauge"` | der erste Held, der ihn trägt, benutzt den Gegenstand |
| `"geh": [ebene, x, y]` | im Dungeon dorthin laufen, den Weg sucht das Werkzeug. Türen öffnet die Gruppe selbst. `[x, y]` meint die Ebene, auf der die Gruppe steht |
| `"geh": "spinnen"` | ebenso zu einem Feld mit Namen aus `felder` der Karte. Das geht auch bei `stadt`, `hinein` und `truhe`. Gibt es den Namen in zwei Karten: `"keller.spinnen"` |
| `"geh": …, "ebene": 1` | auf eine Treppe laufen, die auf Ebene 1 führt, oder auf ein Feld, dessen `stelle` mit `springe` dorthin bringt |
| `"stadt": [x, y]` | in der Stadt dorthin laufen, nur über Straßen |
| `"hinein": [x, y]` | das Haus oder den Wegweiser auf dem Nachbarfeld betreten. Ein Wegweiser führt auf die Reise, sie läuft bis zur Ankunft |
| `"truhe": [x, y]` | die Truhe auf dem Nachbarfeld öffnen und alles nehmen |
| `"übernimm": "../anderes"` | erst ein anderes Abenteuer bis `abenteuer_ende` spielen, nach seiner `loesung.json`, dann hier mit HELDEN ÜBERNEHMEN beginnen. Mit einem Test von dort: `["../anderes", "Name des Tests"]`. Steht als erster Schritt |
| `"antworte": {"Teil der Frage": "Teil der Antwort"}` | gilt für diesen Schritt, alles in Großbuchstaben. Kommt dieselbe Frage mehrmals: `["erste", "zweite"]`. Gilt auch für „Wer feilscht?“ und Eingaben. Ja-Nein-Fragen ohne Angabe bekommen Ja, Heldenwahlen den ersten Helden |
| `"erwarte": "TEXT"` | nur in `tests.json`: dieser Text muss in diesem Schritt erscheinen. `A\|B`: einer davon. Ein Kampf meldet sich als `KAMPF` und seine Nummer. Kämpfe mit `name` bekommen sie vom Spiel, und sie verschiebt sich, wenn einer dazukommt. Schreib dann nur `KAMPF` |
| `"prüfe": {"merker": 1}` | nur in `tests.json`: danach muss der Merker diesen Wert haben, auch ein Text: `{"losung": "Rabe"}`. Auch `ort`, `x`, `y`, `dungeon_nr` |

Versetzt eine `stelle` die Gruppe auf derselben Ebene, endet `geh` dort. Auf dem Zielfeld gilt das immer, auch für das Zurückschieben auf das Feld davor („Die Tür ist verschlossen“). Unterwegs gilt es, wenn die Gruppe woanders steht als vorher. Ein Weg, den nur das Skript kennt, etwa eine Rutsche, ist also ein `geh` auf das Feld, das sie auslöst.

**Verzweigen:** Ein Test, der mit `"ab"` beginnt, spielt zuerst einen anderen Test und macht dort weiter. So steht ein gemeinsamer Anfang nur einmal da:

```
{
  "tests": {
    "Im Keller": [
      {"stadt": [6, 4]},
      {"hinein": [6, 3], "antworte": {"EHERING": "NATÜRLICH", "WAS TUT IHR": "LAUSCHEN"}}
    ],
    "Fackel mitnehmen": [
      {"ab": "Im Keller", "geh": [0, 8, 8], "antworte": {"ALTE FACKEL": "JA"}, "prüfe": {"fackel_genommen": 1}}
    ],
    "Fackel liegen lassen": [
      {"ab": "Im Keller", "geh": [0, 8, 8], "antworte": {"ALTE FACKEL": "NEIN"}, "prüfe": {"fackel_genommen": 0}}
    ]
  }
}
```

Auch ein Test mit `"ab"` kann Anfang eines anderen sein. Jeder Test spielt trotzdem von vorn: Die Schritte des Anfangs laufen in jedem Test erneut, und die Nummern der Schritte in Meldungen zählen ab dem Anfang.

Antworten für alle Schritte stehen einmal unter `"sonst"` neben `"schritte"` oder `"tests"`. Eine Frage, auf die keine Antwort passt, beendet den Lauf mit einer Meldung.

Nach jedem Schritt speichert und lädt das Werkzeug von selbst. Danach müssen Ort, Karte und alle eigenen Merker gleich sein, sonst meldet es einen Fehler. Meldet das Spiel beim Speichern „SPEICHERFEHLER“, bricht es gleich ab.

`--test "Name"` spielt nur einen Test, die Lösung heißt `Lösung`. `--mit` zeigt jeden Text und jede Antwort.

Kämpfe enden dabei sofort, wie unter `kampf` angegeben, `kampftext` läuft dann nicht. Nur mit `"kampf": "ausspielen"` finden sie statt, als Computerkampf. Ob sie einem Spieler zu schwer sind, zeigt erst das echte Spiel.
