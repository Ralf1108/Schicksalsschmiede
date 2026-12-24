# Bilder: die Technik dahinter

Nur nötig, wenn du Bilder des Spiels ersetzen oder eigene Wandbilder für Dungeons malen willst. Für eigene Ortsbilder, Porträts, Gegenstände und die Landkarte reicht [bilder.md](bilder.md).

Grundlage sind der Code des Originals und die Bilder in `SCHICK.DAT`. **Geprüft** heißt: im Code gelesen und an den Originalbildern nachgezählt. **Ausprobiert** im Spiel sind die Wandbilder der Dungeons, eigene PNG und ein Bildersatz je Stadt. Alle Fundstellen: [bilder-original.md](../bilder-original.md).

## Grundregeln

- Der Bildschirm hat 320 × 200 Punkte und 256 Farben. Ein Bildpunkt ist eine Farbnummer von 0 bis 255, kein RGB-Wert.
- Welche Farbe hinter einer Nummer steht, legt die Palette fest. Ihre Werte reichen je Grundfarbe von 0 bis 63, nicht bis 255.
- Die 256 Nummern sind fest aufgeteilt. Jede Bildart hat ihren eigenen Bereich und darf nur Farben daraus benutzen. Ein Bild mit fremden Nummern zeigt falsche Farben oder übermalt die Oberfläche.
- Durchsichtig ist eine feste Nummer, je nach Bildart **0** oder **128**. Es gibt keine halbe Durchsichtigkeit.
- Die Größe ist bei den meisten Bildarten fest. Die Lage auf dem Bildschirm und die Bedeutung jeder Bildnummer stehen im Code. Ein Ersatzbild muss Nummer und Größe behalten.

## Farbbereiche

Gemessen an den Originalbildern und im Code bestätigt:

| Nummern | Wofür | Palette kommt aus |
|---|---|---|
| 0 bis 31 | Szene: Ortsbild, Stadtboden, Landkarte, Buch, Schatzkarte, im Kampf die Figuren | Bilddatei bzw. Tabelle im Code |
| 32 bis 63 | Porträts und Köpfe | Code |
| 64 bis 95 | Gegenstandsbilder | Code |
| 96 bis 127 | im Kampf der Hintergrund | Kampfhintergrund |
| 128 bis 191 | 3D-Ansicht: Stadtgebäude und Himmel bzw. Dungeonwände | Bilddatei |
| 200 bis 223 | Schrift und Textfenster | Code |
| 224 bis 255 | Spielmaske, Kompass, Uhr | Code |

Ein Bild aus mehreren Teilen teilt sich den Bereich. Ein Vollbild (Abspann, Ende des Spiels) darf 0 bis 63 bzw. 0 bis 95 benutzen. Die Farben der Oberfläche ab 200 bleiben dabei stehen.

## Bildplätze

Ein Abenteuer bringt Bilder nur als PNG mit, nie als Datei des Spiels (`.NVF`, seit 17.12.2026; eine solche Datei im Ordner liest das Spiel nicht, die Prüfung gibt einen Hinweis). Aus den PNG baut das Spiel beim Laden selbst die Datei, die es sonst aus `SCHICK.DAT` liest. Das geht heute für Ortsbilder, Porträts, Gegenstände, die Landkarte, die Wände eines Dungeons (`holz`, `marmor` oder `stein`) und die Bilder einer Stadt, siehe [Bildersatz einer Stadt](bilder.md#bildersatz-einer-stadt). Die übrigen Bildplätze unten sind mögliche Erweiterungen.

Ortsbilder und Porträts ersetzt man besser nicht, sondern ergänzt sie als PNG, siehe unten.

| Datei | Inhalt | Größe | Farben | Durchsichtig |
|---|---|---|---|---|
| `SHIPSL.NVF`, `MARBLESL.NVF`, `STONESL.NVF` | Dungeonwände, 58 Bilder, siehe [bilder-technik.md](bilder-technik.md#wandbilder-der-dungeons) | Decke 208 × 79, Boden 208 × 56, die übrigen wie im Original | 128 bis 191, Palette 64 Farben in der Datei | 128 |
| `KARTE.DAT` | Landkarte | 320 × 200 | 0 bis 31, Palette 32 Farben in der Datei. Nummer 28 ist die rote Reisespur, mit ihr malt das Spiel auch die Punkte eigener Orte | – |
| `ANIS` | Ortsbilder (Tempel, Händler, Kneipe, Reiseereignisse), 36 Stück, mit Bewegung | 208 × 135 | 0 bis 31 | – |
| `KDBACK.DAT` bis `KSBACK.DAT`, `KDLBACK.DAT` bis `KSLBACK.DAT` | Kampfhintergründe, 8 Stück | 320 × 200 | 96 bis 127, Palette in der Datei | – |
| `MONSTER`, `MFIGS`, `WFIGS` | Figuren im Kampf | je Bild 32 × 40 | 0 bis 31 | 0 |
| `GGSTS.NVF` | Gegenstände, 165 Bilder | 16 × 16 | 64 bis 95 | – |
| `IN_HEADS.NVF` | Köpfe in Gesprächen, 71 Stück | 32 × 32 | 32 bis 63 | – |
| `TEMPICON` | Gottessymbole im Tempel, 13 Stück | 41 × 23 | 0 bis 31 | – |
| `TDIVERSE.NVF`, `HOUSE1.NVF` bis `HOUSE4.NVF`, `TFLOOR1.NVF`, `TFLOOR2.NVF` | Städte: Himmel, Häuser, Boden | Himmel 208 × 67, Boden 208 × 68, sonst wie im Original | Häuser und Himmel 128 bis 191, Boden 0 bis 31 | Häuser 128, Boden 0 |
| `SKARTE.NVF`, Befehl `teilebild` | Schatzkarte aus bis zu 10 Teilen | wie im Original | 0 bis 31, Palette in der Datei | – |
| `SKULL.NVF`, `OUTRO1.NVF` bis `OUTRO3.NVF` | Ende des Spiels, Abspann | 320 × 200 bzw. wie im Original | 0 bis 63, Palette in der Datei | – |

### Grenzen

Feste Puffer im Code. Eine größere Datei überschreibt anderen Speicher, ohne dass das Spiel es merkt:

| Datei | höchstens |
|---|---|
| `GGSTS.NVF` | 16771 Bytes, genau die Größe des Originals |
| `WEAPONS.NVF`, `SPELLOBJ.NVF`, `FIGHTOBJ.NVF` | 6483, 3935, 16919 Bytes, ebenso |
| eine Kampffigur | 20000 Bytes |
| Kampfhintergrund, gepackt | 30000 Bytes |
| `SKARTE.NVF` und `teilebild` | 30000 Bytes, 10 Teile |
| `TEMPICON` | 7000 Bytes |
| Ortsbilder `ANIS` | 36 Stück, je 10 bewegte Bereiche mit 20 Bildern |
| Städte: alle Stadtbilder zusammen | etwa 223000 Bytes (gerechnet, nicht ausprobiert) |

Die Dungeonwände dürfen größer sein als im Original, dafür hat das Basissystem eigenen Speicher.

## PNG

**Gebaut für Ortsbilder, Porträts, Gegenstände, die Landkarte und die Wandbilder der Dungeons:** [Eigene Bilder und Porträts](bilder.md#eigene-bilder-und-porträts), [Wandbilder](#wandbilder-der-dungeons). Stadtbilder sind PNG mit Farbtabelle ([Bildersatz](bilder.md#bildersatz-einer-stadt)), die Dateien im Format des Spiels baut es daraus beim Laden selbst. Für alle übrigen Bildplätze ist PNG **geplant**. Die Regeln dafür stehen hier, damit Bilder von Anfang an passen:

- Einzelne Bilder heißen, wie du willst, `ressourcen.json` gibt ihnen einen Namen. Nur Sätze sind nummeriert: `wand_00.png` bis `wand_57.png`, `HOUSE1_00.png` bis `HOUSE1_19.png`.
- Die Größe muss genau stimmen. Sonst meldet die Prüfung einen **Fehler** mit dem Sollmaß.
- Ein Bild darf höchstens so viele verschiedene Farben haben, wie sein Bereich fasst, zum Beispiel 32 für die Landkarte. Sonst meldet die Prüfung einen **Fehler** und schlägt vor, das Bild auf diese Zahl Farben zu reduzieren. Das Spiel rechnet nicht selbst um, damit das Bild genau so aussieht, wie es geprüft wurde.
- Völlig durchsichtige Punkte werden zur Farbe „durchsichtig“ des Bildplatzes. Halb durchsichtige Punkte sind ein **Fehler**.
- Die Palette entsteht aus den Farben des Bildes. Bilder, die sich einen Bereich teilen, zum Beispiel alle Dungeonwände, dürfen zusammen nicht mehr Farben haben als der Bereich.
- Die Prüfung ist dieselbe im Werkzeug und beim Start des Spiels.

## Wandbilder der Dungeons

Das Spiel hat drei Sätze Wandbilder: Holz, Marmor und Stein. Im Skript wählt `wände` beim Dungeon einen davon. Dahinter darf ein Name aus `ressourcen.json` stehen, der einen Ordner nennt, dann kommen die Bilder als PNG aus diesem Ordner:

```
dungeon grab "grab"
  wände marmor ressourcen.wand
```

In `allgemein/ressourcen.json` steht dazu `"wand": "bilder/wand"`.

- Im Ordner liegen `wand_00.png` bis `wand_57.png`, bei `stein` bis `wand_60.png`. Was jedes Bild zeigt, steht in der Tabelle unten.
- Jedes Bild hat genau die Größe des Bildes im gewählten Satz. Sonst meldet die Prüfung einen **Fehler** mit dem Sollmaß. `holz`, `marmor` und `stein` haben verschiedene Maße, das Wort bestimmt also, welche gelten, und wie das Spiel die Bilder anordnet.
- Alle Bilder zusammen haben höchstens 63 Farben, dazu kommt „durchsichtig“: jeder Punkt mit Alpha unter 128. Mehr Farben sind ein **Fehler**. `python abenteuer/wandbilder.py farben <Ordner>` bringt alle Bilder auf gemeinsame 63 Farben (überschreibt sie).
- Beim Laden baut das Spiel daraus im Speicher die Datei, die es sonst aus `SCHICK.DAT` liest (`SHIPSL.NVF`, `MARBLESL.NVF` oder `STONESL.NVF`). Diese Datei taucht nirgends auf. Die Farben nummeriert es in der Reihenfolge, in der sie vorkommen; im Spiel kann jede Farbe noch je nach Licht abgedunkelt werden.
- Einen Satz des Spiels als Vorlage zum Übermalen auspacken: `python abenteuer/wandbilder.py auspacken marmor <Ordner>`. Das sind Originaldaten, nur für dich, nicht veröffentlichen.
- Mehrere Dungeons dürfen denselben Namen nennen. Andere Dateien im Ordner meldet die Prüfung als Hinweis.
- Neu laden im laufenden Spiel (F9, Editor) baut die Bilder neu, sie gelten beim nächsten Betreten des Dungeons.

Das Wüstengrab (`abenteuer/sonnenkoenig`) nutzt das. Seine Bilder malt `abenteuer/sonnenkoenig/quelle/bilder.py` mit Formeln: `python abenteuer/sonnenkoenig/quelle/bilder.py abenteuer/sonnenkoenig/bilder/wand`.

**Geprüft:** Aus den 58 PNG des Wüstengrabs baut das Spiel eine Datei, die Punkt für Punkt dieselben Farben zeigt wie die frühere `MARBLESL.NVF` (`pruefe.mjs --daten`), die Lösung läuft durch den Dungeon. **Nicht geprüft:** `holz` und `stein` mit eigenen Bildern im Spiel angesehen.

Das Spiel lädt die Wandbilder über die Nummer der Datei in `SCHICK.DAT` (181 Holz, 182 Stein, 183 Marmor, `seg028.c`), nicht über einen Namen. Darum heißt die gebaute Datei im Speicher wie die des Originals. Eine gleichnamige Datei im Ordner des Abenteuers gilt seit 17.12.2026 nicht mehr.

Aufbau der Datei, alle Zahlen Little Endian:

| Bytes | Inhalt |
|---|---|
| 1 | Art, hier 5 |
| 2 | Zahl der Bilder: 58 |
| 58 x 8 | je Bild: Breite (2), Höhe (2), Länge der Daten (4) = Breite x Höhe |
| ... | die Bildpunkte aller Bilder, zeilenweise, 1 Byte je Punkt. 128 = durchsichtig, 129 bis 191 = Farbe 1 bis 63 |
| 2 | Zahl der Farben: 64 |
| 64 x 3 | Palette: Rot, Grün, Blau, je 0 bis 63 |

Die Reihenfolge der 58 Bilder. Drei Bilder bedeuten dasselbe in drei Entfernungen, von nah nach fern:

| Bild | Inhalt |
|---|---|
| 0 | Decke |
| 1, 2 | Boden, abwechselnd bei jedem Schritt |
| 3, 4 und 20, 21 | schmale Wandstreifen am linken und rechten Bildrand |
| 5 bis 7 | Wand von vorn |
| 8 bis 13, 14 bis 19 | Seitenwände links, rechts |
| 22 bis 24 | Türrahmen von vorn |
| 25 bis 30 | Seitenwände mit Tür |
| 31 bis 33, 34 bis 36 | Tür geschlossen, eingeschlagen |
| 37 bis 40, 41 bis 44 | Grube im Boden, Loch in der Decke |
| 45 bis 47, 48 bis 50 | Treppe hinauf, hinab |
| 51 bis 53 | Säule |
| 54 | Türpfosten von der Seite |
| 55 bis 57 | Truhe |

Die Maße je Satz stehen in `Nativ/abenteuer/ressourcen.c` (Tabelle `wandsatz`, gezählt in `SCHICK.DAT`), die von Marmor auch in der Liste `MASSE` in [abenteuer/sonnenkoenig/quelle/bilder.py](../../abenteuer/sonnenkoenig/quelle/bilder.py). Am einfachsten sieht man sie an einem ausgepackten Satz. `stein` hat drei Bilder mehr (58 bis 60), was sie zeigen, ist nicht untersucht.
