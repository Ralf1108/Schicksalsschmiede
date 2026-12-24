# Bilder

Eigene Bilder sind normale PNG-Dateien im Ordner deines Abenteuers. So geht es:

1. **Umwandeln:** In VS Code Rechtsklick auf ein JPG oder PNG im Abenteuer, `Als Spielbild umrechnen`, dann die Art wählen (Ortsbild, Porträt, Gegenstand, Landkarte). Daneben entsteht ein PNG in Größe und Farben des Spiels, aus `tempel.jpg` wird `tempel.png`, aus einem PNG `<name>_spiel.png`. Ohne VS Code: `node editor/vscode/bild.js ort tempel.jpg bilder/tempel.png`, oder mit Python `python abenteuer/bild.py ort …` (`pip install pillow`). Ins Spiel kommt nur PNG, das JPG darf liegen bleiben (die Prüfung nennt es dann als ungenutzt, das stört nicht).
2. **Eintragen:** in `allgemein/ressourcen.json` einen Namen geben: `"tempel_alt": "bilder/tempel.png"`, mit genau der Datei aus Schritt 1.
3. **Benutzen:** im Skript `bild ressourcen.tempel_alt`.

| Was | `bild.py` mit | Größe |
|---|---|---|
| Ortsbild, zum Beispiel beim Betreten eines Hauses | `ort` | 208 × 135 |
| Porträt für Gespräche | `portraet` | 32 × 32 |
| Gegenstand im Gepäck | `gegenstand` | 16 × 16 |
| Landkarte | `karte` | 320 × 200 |

Häuser und Himmel einer Stadt: [Bildersatz einer Stadt](#bildersatz-einer-stadt). Wände im Dungeon und alle technischen Einzelheiten: [bilder-technik.md](bilder-technik.md).

## Eigene Bilder und Porträts

Eigene Bilder kommen zu denen des Spiels dazu, sie ersetzen keines. Sie liegen am besten im Unterordner `bilder/`. `ressourcen.json` gibt jeder Datei nur einen Namen, wofür sie dient, sagt das Skript:

```json
{
 "landkarte": "bilder/karte.png",
 "borontempel": "bilder/borontempel.png",
 "gubbruz": "bilder/gubbruz.png",
 "feuerauge": "bilder/feuerauge.png",
 "wand": "bilder/wand"
}
```

```
karte ressourcen.landkarte              # oben im Skript, außerhalb von Blöcken

gegenstand feuerauge namen.feuerauge
  wie gegenstände.kristall
  icon ressourcen.feuerauge             # Bild im Gepäck

dungeon grab "grab"
  wände marmor ressourcen.wand          # Ordner mit Wandbildern

bei zeit_tag
  bild ressourcen.borontempel           # Ortsbild
  gesicht ressourcen.gubbruz            # Porträt, ebenso bei dialog, dialog_kurz und begleiter
```

- Pfade stehen mit `/`, ein `\` wird dazu. Ein Name ist ein Bild oder ein Ordner.
- Derselbe Name kann an mehreren Stellen stehen. Ob Größe und Farben zur Stelle passen, prüft das Spiel beim Laden.
- Im Editor (VS Code und Browser) schlägt `ressourcen.` die Namen vor, die Hilfe zeigt das Bild, F12 springt in `ressourcen.json`, Umschalt+F12 zeigt alle Stellen, F2 benennt überall um.
- Eine Datei in `bilder/`, die `ressourcen.json` nicht nennt, und ein Name, den das Skript nicht nutzt, sind Hinweise.

Was jede Stelle verlangt:

| Verwendung | Größe | Farben | Nummern |
|---|---|---|---|
| `bild` | 208 x 135, ganz deckend | höchstens 31 beliebige und Schwarz. Schwarz ist immer Farbe 0, mit ihr malt das Spiel die Oberfläche um das Bild | ab 37, hinter den 36 des Spiels |
| `gesicht` | 32 x 32 | jede Farbe wird zur nächsten der 32 festen Porträtfarben des Spiels | ab 71, hinter den 71 des Spiels |
| `icon` | 16 x 16, durchsichtig erlaubt | jede Farbe wird zur nächsten der 31 Farben der Gegenstandsbilder, durchsichtig bleibt durchsichtig | nur für Gegenstände aus `gegenstand`. Die Datei reist unverändert im Spielstand und in der Übergabe mit |
| `karte` | 320 x 200, ganz deckend | höchstens 31 beliebige, die 32. ist die rote Reisespur des Spiels | ersetzt die Landkarte des Spiels |

- **Namen:** Kleinbuchstaben, Ziffern und `_`. Je Art gehen 100 eigene Ortsbilder und Porträts.
- **Umwandeln:** `python abenteuer/bild.py ort <Bild> <Ausgabe.png>` schneidet jedes Bild mittig zu, verkleinert es und setzt es auf 31 Farben. `python abenteuer/bild.py portraet <Bild> <Ausgabe.png>` macht ein Porträt in den Farben des Spiels, `gegenstand` und `karte` ebenso. Braucht `pip install pillow`.
- **Prüfung:** Beim Start liest das Spiel jedes eingetragene PNG ganz. Falsche Größe, zu viele Farben oder ein unlesbares PNG sind Fehler mit Dateinamen. Ein PNG, das `ressourcen.json` nicht nennt, gibt einen Hinweis.
- **Landkarte:** ein einziges Bild, im Skript `karte ressourcen.name`. Das Spiel zeigt es überall, wo es die Landkarte zeigt: auf Reisen, an Kreuzungen und Wegweisern. Eigene Orte malt es als rote Punkte an ihre Lage aus dem Skript, die Reisespur ebenfalls rot. Namen der Orte, Flüsse und Gebirge malt man selbst ins Bild. Umwandeln: `python abenteuer/bild.py karte <Bild> <Ausgabe.png>`. Größer als der Bildschirm geht noch nicht.
- **Die Ortsbilder des Spiels** heißen `bilder.…`, alle stehen in [namen.md](namen.md). Welches Bild was zeigt und wo die Schicksalsklinge es benutzt, sagt die Hilfe im Editor, wenn die Maus über dem Namen steht. Vorsicht bei ähnlichen Namen: `bilder.herberge` ist der alte Mann aus der Herberge, `bilder.heiler` der Heiler, `bilder.hausbewohner` der Mann an der Tür eines Bürgerhauses.
- **Ortsbilder bewegen sich nicht.** Die des Spiels haben bewegte Teile, etwa Flammen. Eigene sind ein einziges Standbild.
- Das Spiel liest PNG mit `stb_image` (`Nativ/third_party/stb_image/`), umgewandelt wird beim Laden in `Nativ/abenteuer/ressourcen.c`.

## Bildersatz einer Stadt

Mit `"häuser": "alanfa_bilder"` im Stadtplan nimmt das Spiel die Bilder dieser Stadt zuerst aus dem Unterordner `alanfa_bilder/`. Darin liegen PNG mit Farbtabelle, benannt wie die Bilder des Spiels mit Nummer: `HOUSE1_00.png` bis `HOUSE1_19.png`, `TDIVERSE_00.png` und so weiter. Daraus baut das Spiel beim Laden die Dateien, die es braucht. Eine Datei des Spiels gilt nur, wenn alle ihre Bilder da sind, sonst und für alles, was fehlt, nimmt es die des Spiels. Andere Städte behalten ihre Bilder. Jeder Unterordner des Abenteuers gilt als Bildersatz und wird geprüft, außer `quelle/` und Ordnern, in denen Dateien aus `ressourcen.json` liegen (etwa `bilder/`).

**Wechsel während des Spiels:** Der Block `häuser` beim Ort im Skript sagt, welcher Satz gerade gilt:

```
merker brand

ort alanfa "Al'Anfa", 250, 190
  plan "alanfa"
  häuser
    wenn brand
      zurück "alanfa_brand"
  stelle 3,12
    brand = 1
```

`zurück "ordner"` nimmt diesen Satz, `zurück ""` die Bilder des Spiels, ohne `zurück` gilt der aus dem Stadtplan. Das Spiel fragt den Block bei jedem Schritt in der Stadt. Ändert sich die Antwort, lädt es die Bilder sofort neu, die Gruppe sieht den Wechsel ohne die Stadt zu verlassen. Weil die Antwort an Merkern hängt, gilt sie nach dem Laden eines Spielstands wieder. Ob es den genannten Ordner gibt, prüft erst das Spiel: Fehlt er, zeigt es die Bilder des Spiels.

| Bilder | Inhalt | Zahl |
|---|---|---|
| `HOUSE1_00.png` … bis `HOUSE4_19.png` | die vier Häuser (Steinhaus, Blockhaus, Fachwerk, Ziegeldach), `a` bis `d` und `aussehen.x`: 0 bis 9 die Seite mit der Tür, nah bis fern und schräg, 10 bis 19 die andere Seite | je 20 |
| `TDIVERSE_00.png` … | Himmel, Wegweiser, Tempel. Am Ende die Farben für Gebäude und Himmel | 9 |
| `TFLOOR1_00.png` …, `TFLOOR2_00.png` … | Boden: Straße, Wiese, Wasser. Die Farben des Bodens stehen in der Farbtabelle von `TFLOOR2_00.png`. Der Port nutzt nur `TFLOOR2` | je 31 |
| `FINGER_00.png` …, `LTURM_00.png` … | Schild an Gasthaus und Kneipe, Turm am Händler | je 4 |

Zahl und Größe der Bilder müssen bleiben wie im Spiel, denn wo das Spiel sie hinzeichnet, steht fest im Code. Das Spiel meldet beim Laden ein fehlendes Bild, eine falsche Größe und ein PNG ohne Farbtabelle als Fehler, die Prüfung eine fremde Datei im Ordner als Hinweis.

**Farben:** Alle Gebäudebilder teilen sich 32 Farben (0x80 bis 0x9f, 0x80 ist durchsichtig), der Himmel hat 32 eigene (0xa0 bis 0xbf), der Boden 32 (0x00 bis 0x1f). Nachts blendet das Spiel wie immer zu seinen Nachtfarben, am Morgen zurück zu denen des Satzes.

**Werkzeug:** `python abenteuer/stadtbilder.py auspacken <Abenteuer>/alanfa_bilder` packt die Bilder des Spiels als PNG mit Farbtabelle in den Ordner, zum Beispiel `HOUSE1_00.png`. Bearbeiten, dabei zählt die Nummer der Farbe, nicht die Farbe selbst. Die Farben nimmt das Spiel aus `TDIVERSE_00.png` (Gebäude, Himmel) und `TFLOOR2_00.png` (Boden). Am einfachsten ist ein anderer Farbton: nur diese beiden Farbtabellen ändern.

Ausgepackte Bilder sind Originaldaten. Ein Satz, der auf ihnen beruht, darf nicht veröffentlicht werden. Für ein Abenteuer zum Weitergeben braucht es selbst gemalte Bilder in denselben Maßen.

Ausprobiert mit Al'Anfa (nur lokal): weiß gekalkte Häuser, Sandstraße, türkises Wasser, violetter Himmel. Im Browser gesehen: die Ankunft, der Wechsel zu einem verrußten Satz mitten in der Stadt durch einen Merker und die Rückkehr nach Kuslik mit den Bildern des Spiels. Ungeprüft: der Morgen nach einer Nacht in der Stadt.

## Bilder eines Gebäudes

Ein einzelnes Haus bekommt eigene Bilder über eine [Gebäudeart](daten.md#gebäudearten-und-aussehen) mit `"aussehen": "<name>"`. Die Bilder liegen in `bilder/gebaeude/<name>/`, benannt wie die eines Hauses des Spiels: `HOUSE1_00.png` bis `HOUSE1_19.png` (oder `HOUSE2_…` bis `HOUSE4_…`). Maße und Farben wie beim [Bildersatz einer Stadt](#bildersatz-einer-stadt), fehlende Bilder nimmt das Spiel aus dem Haus des Spiels. Die übrigen Häuser der Stadt behalten ihr Aussehen.

### Aus zwei Bildern rechnen

Das Spiel zeigt ein Haus nur von zwei Seiten: der Seite mit der Tür (Bilder 0 bis 9) und einer für die drei anderen Seiten (10 bis 19). Darum reichen zwei eigene Bilder:

| Datei in `bilder/gebaeude/<name>/` | Was |
|---|---|
| `vorne.png` oder `vorne.jpg` | die Seite mit der Tür |
| `seite.png` oder `seite.jpg` | die anderen Seiten, freiwillig: fehlt sie, gilt `vorne` |

Dann in VS Code Rechtsklick auf den Ordner, auf `vorne` oder `seite` (PNG oder JPG), `Hausbilder aus vorne und seite rechnen`. Ist eins der beiden Bilder offen, steht der Befehl auch als Knopf oben rechts, sonst Strg+Umschalt+P, `Hausbilder`. Ohne VS Code: `node editor/vscode/hausbilder.js abenteuer/<abenteuer>/bilder/gebaeude/<name>`. Daraus werden `HOUSE1_00.png` bis `HOUSE1_19.png`: nah, drei kleiner, sechs schräg.

- **Das Haus füllt das ganze Bild,** das Dach als Streifen oben über die ganze Breite, wie bei den Häusern des Spiels. Ein dreieckiges Giebeldach geht nicht: Schräg zeigt das Spiel jedes Haus als volles Viereck, die leeren Ecken wären dort Löcher. Das Werkzeug füllt solche Lücken in den schrägen Bildern mit der Farbe darunter und meldet ein Bild, das oben durchsichtig ist. Durchsichtig darf höchstens der untere Rand sein.
- **Größe:** beliebig, am besten 340 × 230 Bildpunkte (das Doppelte von Bild 0). Ein großes Bild, etwa 1536 × 1024 von einer KI, geht auch.
- **Feine Bilder:** Das Spiel packt die 20 Bilder eines Hauses zeilenweise und liest davon höchstens 64.000 Bytes. Ein Bild mit Farbwechsel in fast jedem Bildpunkt (Stein, Stroh, Rauschen) wird zu groß. Dann fasst das Werkzeug ähnliche Farben nebeneinander in einer Zeile zusammen, bis es passt, und sagt es. Zuerst in den kleinen und schrägen Bildern, die großen Ansichten von vorn (Bild 0 und 10) zuletzt und nur schwach. Wer das selbst steuern will, malt größere einfarbige Flächen.
- **Farben:** beliebig, jede wird die nächste der 31 Hausfarben. Bei einem PNG mit Farbtabelle wie aus dem Spiel ist Farbe 128 durchsichtig.
- **Die schrägen Bilder** folgen den Umrissen der Häuser des Spiels und brauchen dafür `SCHICK.DAT` (Spielordner). Bildpunkte des Spiels kommen nicht hinein.
- Die Form wählt `--form 2` (Blockhaus) bis `4`, ohne Angabe die, deren Bilder schon im Ordner liegen, sonst 1.
- `vorne.png` und `seite.png` darf man liegen lassen, das Spiel liest nur `HOUSE…`. Nach einer Änderung einfach neu rechnen.

### Häuser des Spiels als Vorlage

Rechtsklick auf den Ordner `bilder/gebaeude`, `Häuser des Spiels als Vorlage auspacken` (ohne VS Code: `node editor/vscode/hausbilder.js <abenteuer>/bilder/gebaeude --vorlagen`). Das legt `vorlage_steinhaus`, `vorlage_blockhaus`, `vorlage_fachwerk` und `vorlage_ziegeldach` an, je mit den 20 Bildern des Spiels und `vorne.png` und `seite.png` in doppelter Größe zum Übermalen. So geht es weiter:

1. Einen Ordner kopieren und ohne `vorlage_` umbenennen, etwa `rote_schmiede`.
2. `vorne.png` und `seite.png` übermalen.
3. Rechtsklick, `Hausbilder … rechnen`. Die Form bleibt die der Vorlage.

Die Vorlagen kommen aus dem eigenen `SCHICK.DAT` und sind Bilder des Spiels: Git (`.gitignore`), das ZIP zum Weitergeben und das Paket der Erweiterung lassen `vorlage_*` aus, die Prüfung meldet sie nicht als ungenutzt. Ein umbenannter Ordner wird dagegen mitgegeben, also vor dem Weitergeben übermalen.

Beispiel: die Mühle in `abenteuer/muehle`, `bilder/gebaeude/muehle/`. Bild 0 zeigt die Seite mit Tür, Schild, Mahlstein und Säcken, Bild 10 die andere Seite mit dem Wasserrad. Gemalt sind sie von `abenteuer/muehle/quelle/muehle_bilder.py` ganz neu, ohne Bildpunkte des Spiels: Vom Spiel übernimmt es nur, wo die schrägen Wände im Bild liegen, und rechnet 1 bis 9 und 11 bis 19 aus 0 und 10.

Daneben steht das Haus der Kräuterfrau, gerechnet mit `hausbilder.js` aus `bilder/gebaeude/fachwerkhaus/vorne.png` und `seite.png`. Beim Hineingehen zeigt `gebäude namen.haus_der_kräuterfrau` in `start.abt` einen Text.

Das dritte, das Haus des Stellmachers, kommt aus zwei JPGs, die eine KI gemalt hat (1536 × 1024): `bilder/gebaeude/blockhaus_chatgpt/vorne.jpg` und `seite.jpg`. Es zeigt, was bei sehr feinen Bildern geschieht: Gepackt wären es 65.200 Bytes, das Werkzeug fasst ähnliche Farben zusammen, bis es unter 64.000 passt.
