# Grenzen des heutigen Spiels

Was noch nicht geht, welche Zahlen das Spiel begrenzt und woher das kommt. Für die meisten Abenteuer reicht der erste Abschnitt.

Stand 16.12.2026. Die Sprache beschreibt das Abenteuer, nicht das Spiel von heute (Grundsatz in [dsa-script.md](../../dsa-script.md#für-die-arbeit-an-der-sprache)). Manche Zahlen begrenzt aber noch das Spiel darunter. Hier steht jede solche Grenze und woher sie kommt. Gesammelt aus den Fehlermeldungen des Übersetzers und der Datenprüfung.

**Wie damit umgehen:** Erst ändern, wenn ein Abenteuer sie braucht. Dann wird aus dem Fehler ein Hinweis mit Ersatz, und das Spiel darunter lernt mehr. Ein Abenteuer muss dafür nicht geändert werden. Bisher so umgebaut: die Häuser einer Stadt (siehe unten).

## Was noch nicht geht

| Teil | Stand |
|---|---|
| Landkarte | eigene als PNG, siehe [bilder.md](bilder.md#eigene-bilder-und-porträts). Größer als der Bildschirm, mit Ausschnitt, der der Gruppe folgt, geht noch nicht |
| Startgruppe | immer die des Originals, oder [mitgebrachte Helden](gegenstaende-figuren.md#helden-mitbringen) aus der Schicksalsklinge oder einem anderen Abenteuer. Eigene Startgruppen und Heldenerschaffung fehlen |
| Musik | die 12 Stücke des Spiels. Das Skript wählt eines mit `musik musikstücke.kampf`, bis das Spiel beim nächsten Haus, Ort, Dungeon oder Kampf selbst wechselt. Eigene Stücke gehen noch nicht |
| Aussehen der Städte | ein eigener Satz je Stadt geht, siehe [bilder.md](bilder.md#bildersatz-einer-stadt), und bis zu 16 eigene Aussehen je Stadt für einzelne Häuser, siehe [Gebäudearten](daten.md#gebäudearten-und-aussehen). Die Gestalt bleibt eine der vier des Spiels, nur die Bilder sind eigene |
| Gegenstände | eigene mit Name, Gewicht, Preis und Wirkung, Bild und Art von einem des Spiels, siehe [gegenstaende-figuren.md](gegenstaende-figuren.md#eigene-gegenstände). Eigene Bilder als PNG in `ressourcen.json` |
| Begleiter | eigene mit Name, Porträt, Stufe, LE, AE und Eigenschaften, alles Übrige von einem der sechs Begleiter des Spiels, siehe [gegenstaende-figuren.md](gegenstaende-figuren.md#eigene-begleiter) |
| Monster | eigene mit Name und Werten, Figur und Zauber von einem Monster des Spiels, siehe [gegenstaende-figuren.md](gegenstaende-figuren.md#eigene-monster) |
| Waren der Läden | fest im Basissystem |
| Seewege und Herbergen am Weg | fehlen für eigene Orte |
| Eigene Kampfplätze | nicht vorgesehen, es gibt 251 |
| Proben auf Kampftalente | `talentprobe` mit `talente.waffenlos` bis `talente.zweihänder` misslingt immer: Das Spiel würfelt diese Talente nicht (`test_talent()` in `seg103.c`). Schuss- und Wurfwaffen gehen. Die Hilfe im Editor warnt |
| Zauber ohne Wirkung | 28 Zauber tun im Spiel nichts, die Hilfe im Editor nennt sie. `zauberprobe` geht mit allen |
| Lindwurm und Höhlendrache | haben keine eigene Figur, im Kampf sehen sie aus wie eine Harpyie (so steht es in `MONSTER.DAT`). Die Schicksalsklinge lässt sie nie kämpfen |

Dateien aus `SCHICK.DAT` ersetzt ein Abenteuer nur über PNG (Ortsbilder, Porträts, Gegenstände, Landkarte, Wände, Bilder einer Stadt). Eine gleichnamige Datei des Spiels im Ordner des Abenteuers liest das Spiel nicht. Was jedes Bild erfüllen muss: [bilder.md](bilder.md).

## Technische Grenzen

Diese kommen aus dem Spiel, nicht aus den Regeln. Heute sind sie Fehler beim Übersetzen, wenn nichts anderes dasteht.

| Grenze | Woher | Wo im Code | Möglicher Ersatz |
|---|---|---|---|
| **Aussehen der Häuser:** die 4 des Spiels und bis zu 16 eigene je Stadt (`aussehen` in `gebaeudearten.json` oder am Gebäude) | eigene Puffer `g_town_tex[6..21]` neben `[2..5]`, je Feld welches (`g_visual_square_aussehen`); das Byte im Stadtplan kennt weiter nur 4 Formen | `Nativ/abenteuer/daten.c`, `welt.c`, `Quelle/seg028.c`, `seg066.c`, `seg003.c` | **umgebaut** (20.12.2026): mehr als 16 eigene in einer Stadt meldet die Prüfung |
| Gebäude in einem Stadtplan: Buchstaben `A` bis `Z` | Zeichen im Plan | `daten.c` | mehr Zeichen erlauben |
| 149 Felder mit Gebäuden je Stadt, je Art eine feste Zahl | Größe der Ortsliste einer Stadt im Original | `GEBAEUDE_MAX`, `daten.c` | eigene, größere Liste |
| 255 Gebäude im ganzen Abenteuer | Nummer als ein Byte | `skript.c` | 2 Bytes |
| 5400 Zeichen Text je Stadt | Textpuffer, der längste des Originals hat 5413 | `STADTTEXT_MAX`, `daten.c` | größerer Puffer |
| 52 Orte und Kreuzungen | Ortstabelle des Originals | `skript.c` | größere Tabelle |
| 59 Wege, 15 Stellen je Weg, 150 an allen Wegen | Wegetabelle `struct_land_route` und Ereignistabelle des Originals | `skript.c` | größere Tabellen |
| 15 Dungeons, 15 Ebenen je Dungeon | Dungeontabellen des Originals (Grund nicht im Einzelnen geprüft) | `skript.c`, `daten.c` | größere Tabellen |
| Türen: `einschlagen`, `schloss`, `foramen` wirken nur bis 127 | ein Byte mit Vorzeichen (`int8_t` in `struct dungeon_door`), darüber wäre es negativ und die Tür ginge immer auf | `tuerwert`, `daten.c` | **schon umgebaut:** über 127 nimmt das Spiel 127 und meldet einen Hinweis. Einschlagen schafft dann keine Gruppe, Schloss und Foramen kaum jemand |
| 44 Türen, 19 Treppen, 44 Kämpfe je Dungeon | feste Listen je Dungeon im Original | `TUEREN_MAX`, `TREPPEN_MAX`, `KAEMPFE_MAX`, `daten.c` | längere Listen |
| Dungeonwände: `holz`, `marmor`, `stein` | drei Wandsätze des Originals | `skript.c` | unbekannter Name wird `stein` mit Hinweis, später eigene Sätze wie bei Städten |
| 20 Antworten bei `frage` und `dialog` | Auswahlfenster `GUI_radio` | `skript.c` | seitenweise wie bei Truhen |
| 420 Zeichen je Textfenster | Größe des Textfensters | `daten.c`, `skript.c` | auf mehrere Fenster verteilen |
| Namen: Gegenstand 25, Monster 20, Begleiter 15 Zeichen | feste Felder in den Listen des Spiels | `skript.c` | kürzen mit Hinweis |
| 256 eigene Gegenstände (mit `kennt`), 40 eigene Monster, 16 Begleiter | Platz hinter den Tabellen des Originals, im neuen Bau freigemacht | `SKRIPT_EIGENE_*`, `skript.h`, `ITEM_ID__PLATZ` in `Quelle/common.h` | größerer Platz |
| 100 eigene Bilder je Gruppe in `ressourcen.json` | Nummern hinter denen des Spiels | `SKRIPT_EIGENE_BILDER`, `skript.h` | größerer Platz |
| 1000 Dinge in einem `inhalt` | Puffer der Truhe | `SKRIPT_INHALT`, `skript.h` | größer |
| 64 eigene Werte in einem Block | Platz für lokale Werte | `MAX_LOKAL`, `skript.c` | größer |
| `merker name[n]`: 1 bis 128 Plätze | Festlegung der Sprache | `skript.c` | mehr erlauben |
| Farben: Ortsbild 31 und Schwarz, Porträt 32 feste, Gegenstand 31 feste | Bildschirm mit 256 Farben, jede Bildart hat ihren Bereich in der Palette | `ressourcen.c`, [bilder.md](bilder.md) | bleibt, solange das Spiel 256 Farben zeigt |
| Landkarte höchstens 320 × 200 | Bildschirm | `ressourcen.c` | Ausschnitt, der der Gruppe folgt |
| Karte 320 × 200: Orte bei 0 bis 318, 0 bis 198 | ebenso | `skript.c` | ebenso |
| 256 Skriptdateien | Tabelle der Dateien | `skript.c` | größer |

## Der Spielstand: keine Grenze mehr bei 64 KB

**Aufgehoben am 16.12.2026.** Das Spiel hält, was sich im Spiel ändert, in Dateien im Ordner `TEMP/`: Stadtpläne, Dungeonkarten, Kämpfe und bei eigenen Abenteuern `TEMP/PHEX2.LTX` mit Merkern, Truheninhalten und Steckbriefen. Beim Speichern schreibt das Original alle diese Dateien hintereinander in die Spielstanddatei, davor eine Tabelle mit ihren Längen.

Die Längen stehen dort als 32 Bit, beim Kopieren nahm das Original aber nur die unteren 16 Bit (`(uint16_t)g_saved_files_buf[i]` in `Quelle/seg026.c`) und las jede Datei in einem Zug in einen Puffer von 65000 Bytes. Unter DOS war das der größte Block, den man auf einmal lesen konnte. Eine Datei über 65535 Bytes wäre abgeschnitten worden. Deshalb hatte der eigene Spielstand eine feste Grenze von 60000 Bytes, Merker höchstens 4000 Werte und Gegenstandsbilder höchstens 4 KB.

**Jetzt:** Im neuen Bau kopiert `datei_kopieren()` in `seg026.c` jede Datei mit voller 32-Bit-Länge in Stücken von 32000 Bytes. Der Borland-Bau bleibt wie das Original.
- Alte Spielstände bleiben lesbar: Keine ihrer Dateien ist größer als 64 KB, die Länge ist dieselbe.
- Spielstände mit einer Datei über 64 KB kann das Original nicht lesen. Das betrifft nur eigene Abenteuer, die laufen im Original ohnehin nicht.
- `TEMP/PHEX2.LTX` wächst, so weit es nötig ist (`abenteuer_sichern()` in `Nativ/abenteuer/paket.c`). Die Grenzen 4000 Merker und 4 KB je Gegenstandsbild sind weg.
- `abenteuer_passt()` in `paket.c` liest die Längen ebenfalls ganz.
- Geprüft mit dem Test „großer Spielstand über 64 KB“ in `test/abenteuer/uebergabe`: 60 Merker mit je 128 Plätzen, zusammen 85 KB. Das Werkzeug speichert und lädt nach jedem Schritt und vergleicht alle Merker. Schneidet man probehalber beim Speichern oder beim Laden wieder auf 16 Bit ab, schlägt der Test fehl.

## Spielregeln

Diese Bereiche sind gewollt und bleiben, sie gehören zum Regelwerk, nicht zur Technik:

| Angabe | Bereich |
|---|---|
| Begleiter | `stufe` 1 bis 20, `le` 1 bis 200, `ae` 0 bis 200, Eigenschaften 1 bis 30 |
| Monster | `at` und `pa` 0 bis 30, `rs` 0 bis 20, `ap` 0 bis 127, `bp` 1 bis 20, Würfel 1 bis 15 |
| Kampf | `gegner` 1 bis 20 |
| Weg | `länge` 1 bis 255 Meilen, `tempo` -50 bis 100 %, `begegnungen` 0 bis 100 %, `überfälle` 0 bis 85 % am Tag |
| Gegenstand | `gewicht` 0 bis 32767 Unzen, `preis` 0 bis 3276700 Heller |
| Stadt | `gerüchte` 1 bis 10 |
