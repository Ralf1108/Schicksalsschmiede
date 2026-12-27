# Das Innere

Für die Arbeit am Spiel und an der Schicksalsklinge. **Neue Abenteuer brauchen nichts davon.**

**Keine Zusage:** Diese Befehle, Merker, Namen und Ereignisse gibt es nur mit der Zeile `nutzt intern` im Abenteuer, und sie können sich mit jeder Fassung des Spiels ändern. Ohne die Zeile meldet das Spiel beim Laden Datei, Zeile und Namen. Braucht ein neues Abenteuer etwas von hier, wird es öffentlich: in `befehle.txt` das `!` durch eine neue Fassung ersetzen.

## Die Schicksalsklinge ergänzen

Mit der Zeile `ergänzt "schicksalsklinge"` ändert der Ordner nur einzelne Teile der Schicksalsklinge. Wer an Merker ihrer Handlung will (`gs_...`), schreibt dazu `nutzt intern`. Sie wird zuerst geladen und muss im Nachbarordner, im Spielordner oder beim Programm unter `abenteuer/` liegen. Beispiel: `test/abenteuer/ergaenzung/`.

Ohne beide Zeilen läuft der Ordner als Hauptspiel mit den normalen Spielständen. Das nutzt nur die Schicksalsklinge selbst.

## Texte der Schicksalsklinge

Ihre Texte gehören zum Originalspiel und liegen nicht im Repo. Das Skript nennt sie nur mit Nummer: `text(n)` und `text2(n)` aus der Textdatei, die gerade geladen ist, `spieltext(n)` aus `TEXT.LTX`. Rund 1.440 verschiedene Texte an rund 2.100 Stellen. Welche Datei gilt, entscheidet das Spiel im Lauf:

| Stelle | `text` | `text2` |
|---|---|---|
| `dungeon n` | Textdatei des Dungeons (`DNGS.DTX` + n) | – |
| `bei reiseereignis n` | `FEATURE.LTX` | `FEATURE1.LTX` bis `FEATURE9.LTX`, so wie `TRV_load_textfile` sie wählt |
| Ort, Sondergebäude | Textdatei der Stadt (`CITY.LTX` + Ort) | `THORWAL1/2.LTX`, `PHEX1/2.LTX` je nach Haus, siehe `bei sondergebäude` in `handlung.abt` |
| sonst | das letzte `lade_text` oder `lade_text2` davor, auch in einer gerufenen Funktion wie `pause_traveling` | ebenso |

Die Editoren zeigen den Text, wenn die Maus über `text2(14)` steht. Sie lesen ihn aus der `SCHICK.DAT` des Spielers und raten die Datei mit diesen Regeln aus dem Skript (`textQuellen` in `editor/vscode/kern.js`). Geprüft am 16.12.2026: Von 2.088 Stellen ergeben 2.050 genau eine Datei, eine Stelle zwei, 35 keine (Gespräche und Ereignisse, deren Datei das Spiel selbst lädt). Stichproben passen zum Inhalt, etwa `text2(70)` beim Hjaldingard-Turm, wie ein Kommentar im C-Code. Ungeprüft: alle anderen Stellen einzeln.

## Die Schnittstelle ändern

Alles steht in `Nativ/abenteuer/befehle.txt`:

| Zeile | Bedeutung |
|---|---|
| `name = ...` | gibt es heute, in 0.9 |
| `name @1.1 = ...` | erst nach der Freigabe von 1.0: gibt es ab 1.1 |
| `name @1.0-1.4 = ...` | erst nach der Freigabe von 1.0: gibt es nur bis 1.4. Danach darf derselbe Name etwas anderes bedeuten |
| `!name = ...` | gehört zum Inneren |
| `-name = ...` | Merker, den nur `nutzt intern` ändern darf |
| `... > 0` bei einem Ereignis | das Spiel erwartet ein Ergebnis, die Zahl gilt ohne `zurück` |
| `name.x = 5` unter `[nummern]` | Name für eine Nummer, die im C-Code keinen hat, zum Beispiel `gesichter.ork` |

1. Zeile eintragen. Braucht der Befehl mehr als eine Funktion des Spiels, kommt der Code nach `skript_befehle.c`.
2. Bis zur Freigabe von 1.0 ändert sich 0.9 einfach mit, ohne `@`. Danach: neue Fassung in `skript.c` in die Liste `fassungen` eintragen.
3. `python Nativ/tools/skript_tabellen.py` erzeugt Tabellen und Beschreibung. Es bricht ab, wenn sich an einer festgeschriebenen Fassung etwas geändert hat.
4. Bei der Freigabe `python Nativ/tools/skript_tabellen.py --festschreiben 1.0`. Das legt `schnittstelle_1.0.txt` an. Nur auf ausdrücklichen Wunsch.

Geprüft sind die Regeln mit zwei Probebefehlen, die es nur in den Tests gibt (`pruefe.mjs --sprache`). Nicht abgedeckt: Änderungen an der Sprache selbst, also an Wörtern wie `wenn` oder `truhe`. Dafür gibt es noch keinen Schalter, `skript.c` müsste dann die Fassung abfragen.

**Heute gilt 0.9**, noch nicht festgeschrieben (seit 16.12.2026, vorher hieß der Stand schon 1.0 und 1.1). Geprüft: Die öffentlichen Befehle, Merker, Ereignisse und Namen setzen keine Orte, Wege, Personen oder Kämpfe Thorwals voraus. Was nur die Schicksalsklinge braucht (`orte.*`, `landwege.*`, `personen.*`, `kämpfe.*`, Begegnungen am Weg), ist innen.

## Wo was im Code steht

Diese Datei hat unten einen erzeugten Teil, eigene Abschnitte gehören über die Marke „Ab hier erzeugt“. Alles in `Nativ/abenteuer/`, wenn nichts anderes dabeisteht.

| Thema | Stelle |
|---|---|
| Feste Namen mit Umlauten | `umlaute()` in `Nativ/tools/skript_tabellen.py` macht sie aus den Namen des C-Codes (Ausnahmen dort). Meldungen gehen durch `skript_mit_umlauten()` (`skript.c`) und zeigen eigene Namen so, wie der Autor sie schreibt |
| Werte eines Helden (`wer.le`, `wer.talent[…]`) | Übersetzer: `suche_wert()` und `platz()` in `skript.c`, dahinter die Merker `held.*` |
| Texte | jeder liegt doppelt da: in Großbuchstaben zum Anzeigen, dahinter wie geschrieben (`skript_text_roh()`). Text im `merker`: `dauertext()` in `skript.c`, im Spielstand als `$` und Hex |
| Art eines Werts (Text, Zahl, keiner) | `typ` im Übersetzer. Fehlende Vergleiche bei Suchen und Fragen meldet `kein_nackter_wert()` |
| Platz statt Gegenstand (`plätze.kopf`) | der Übersetzer macht aus `nimm_held` den inneren Befehl `nimm_vom_platz`. Kommt die Nummer über Variable, Schleife, Funktion oder Merker, meldet es `struct herkunft` in `skript.c` |
| Schreibweisen anderer Sprachen (`==`, `&&`, `else`) | `falsches_zeichen()` und `unbekannt()` in `skript.c`, neue dort ergänzen |
| Kämpfe mit Namen | Nummern vergibt `daten_kampfnummern()` (`daten.c`), der Spielstand findet sie über den Namen |
| Proben | liefern Skripten 1 oder 0, den Wert des Spiels nur innere Befehle wie `talentprobe_wert`. `war_patzer()` liest die Würfe in `abenteuer_wuerfel()` mit, weil der Rückgabewert es bei Zaubern und Fernkampf nicht sagt. `"proben"` in `tests.json` legt auch Zauber und den Patzer fest |
| Freiwilliges `flucht` im Kampf | Ersatz in `DNG_fight()`, `Quelle/seg076.c` |
| Eigene Gebäudearten und Aussehen | `daten.c` und `welt.c`, Puffer `g_town_tex[6..]`, bis zu 16 je Stadt |
| Helden mitbringen | `staende()` und `stand_helden()` in `paket.c`, nur lesend |
| Helden zurückholen | `abenteuer_rueckkehr()` in `paket.c`, Haken in `load_game_state()` (`Quelle/seg026.c`). Beides braucht denselben Ordner für Spielstände |
| Helden in den Original-Spielstand | `abenteuer_heimkehr()` in `paket.c`, tauscht nur die Heldenblöcke und ihre Zeitgeber, davor `.BAK` |
| Dateien sicher ersetzen | `datei_sicher_schreiben()` und `datei_ersetzen()` in `paket.c`, auch für den Spielstand selbst (`save_game_state()`, `Quelle/seg026.c`) |
| JPG als Eingabe | `editor/vscode/bild.js`, `hausbilder.js`, Decoder `jpeg.js` (aus jpeg-js). Im Spiel bleibt PNG |
| Fassungen 1.0 und 2.0 der Sprache | kennt nur der Test mit `DSA_TESTFASSUNGEN` |

## Technik

- `skript.c` übersetzt in einfache Anweisungen für einen Stapelrechner. Das Laden dauert Millisekunden.
- Was sich ohne neue Fassung ändern darf: [versionen.md](versionen.md).
- Ordner: `--abenteuer ORDNER`, sonst Umgebungsvariable `DSA_ABENTEUER`, sonst `ABENTEUER` im Spielordner. Ohne alles startet die Schicksalsklinge in C, mit `--skript` aus `abenteuer/schicksalsklinge`. Aus dem Original wechselt das Startmenü mit `abenteuer_wechseln()` (`menue.c`, `neuladen.c`) in ein Abenteuer. Was im Skript fehlt, beantwortet bei `ergänzt` das untere Abenteuer, sonst das Grundverhalten.
- Spielstände: Eigenständige Abenteuer arbeiten in `SPIELSTAND/<Ordnername>`. `prepare_dirs()` wechselt beim Start in den Ordner der Schicksalsklinge, `abenteuer_in_den_ordner()` danach wieder zurück.
- Ein Fehler beim Laden beendet das Spiel mit einer Meldung. Ein Fehler im Lauf beendet nur das laufende Ereignis.

Beim Ereignis `reiseereignis` gilt: Gibt es einen Block ohne Nummer, läuft immer nur der und startet das einzelne mit dem Befehl `reiseereignis`.

Zeilen, die es nur mit `nutzt intern` gibt: `wegweiser orte.prem, 3 [, wege]` und `hafen orte.prem, 4 [, wege]` (Nummer im Ort und Nummern der Wege. Ohne Wege gilt die nächste Liste der Spieldatei, deshalb dann alle in der Reihenfolge des Originals), `dungeon 4` ohne Karte, `plan orte.thorwal` (Stadtplan des Originals) und `beginn` mit allen 13 Werten: `stadt, ortsart, nummer, x, y, x_davor, y_davor, blick, stunde, wochentag, tag, monat, jahr`.

## Spielstand

Eigene Merker, Version, veränderte Karten und bestrittene Kämpfe stehen als Textdatei `PHEX2.LTX` im Spielstand, Aufbau: Kommentar in `Nativ/abenteuer/paket.c`. `alter_wert` liest daraus. Beim Laden gilt:

1. `abenteuer_passt()` liest nur den Kopf und lehnt fremde und neuere Stände ab, bevor etwas überschrieben ist.
2. Merker kommen über ihren Namen zurück. `stelle ... einmal` hat einen versteckten Merker `*orte.feld`.
3. Orte und Dungeons sind im Spiel Nummern. Sie werden über den Namen auf die heutige Nummer gebracht.
4. Eigene Karten entstehen neu aus den heutigen Dateien. Darauf kommt, was der Spieler verändert hat (offene Tür, erkundetes Feld), außer die neue Version hat genau dieses Feld geändert.
5. Eigene Kämpfe ebenso: Schon bestrittene bleiben, wie sie sind.
6. Die Blöcke `umstellung` laufen. Steht die Gruppe danach in einer Wand oder an einem Ort, den es nicht mehr gibt, kommt sie zum Eingang des Dungeons oder an den Beginn.

Test: `pruefe.mjs --umstellung`.

Die Schicksalsklinge hat kein `abenteuer "Titel"` und speichert wie das Original im GAM-Spielstand, damit dessen Spielstände weiter passen. Darum gilt dort:

| Zeile | Bedeutung |
|---|---|
| `merker leiche_elf = gs_dng04_corpse2_flag` | kein neuer Merker, nur ein kürzerer Name für den gespeicherten Merker `gs_...` des Originals |
| `variable g_dng05_trash_flag = 0` | ein Wert, den auch das Original nicht speichert (`g_...` statt `gs_...`). Nach dem Laden beginnt er wieder bei 0, genau wie dort |
| eigener `merker name` ohne `= gs_...` | geht nicht, die Prüfung meldet es. Der GAM-Spielstand hat keinen Platz dafür |

Eigene Spielstände, `versionen.json`, `umstellung`, `stelle … einmal` und `loesung.json` gibt es deshalb nur in eigenständigen Abenteuern.

## Innere Ereignisse

Wie in [ereignisse.md](ereignisse.md). Maßgeblich ist `Nativ/abenteuer/abenteuer.h`.

| Ereignis | Nummer | Angaben | Wann, Ergebnis | Ohne Block |
|---|---|---|---|---|
| `zeit_tick` | – | – | jeder Zeitschritt, kurz halten | nichts |
| `zeit_5min` | – | anzahl | je 5 Minuten, `anzahl` auf einmal | nichts |
| `dungeon_untergang` | – | – | je Schritt, 1 = der Dungeon begräbt die Gruppe | 0 |
| `gruppen_vereinen` | – | – | 1 = statt der üblichen Vereinigung geschah etwas anderes | 0 |
| `kampf_merkmale` | Kampf | – | Summe aus `merkmale.zweikampf` (nur der Hauptheld kämpft), `merkmale.lager_wildnis`, `merkmale.lager_dungeon` | 0 |
| `kampf_ausfall` | Kampf | – | -1 = der Kampf findet statt, sonst sein Ergebnis | -1 |
| `lagerkampf` | 0 Wildnis, 1 Dungeon | – | Nummer des Kampfs beim Überfall auf das Lager, 0 = keiner | 0 |
| `kampf_waffenbonus` | – | held | Zuschlag in der Anzeige der TP | 0 |
| `gegner_harmlos` | Monster | – | 1 = seine Treffer richten keinen Schaden an | 0 |
| `nsc_kampfzug` | – | held, platz | Zug eines Begleiters | nichts |
| `auskunft` | Person ab 0 | – | Haus eines Informanten | nichts |
| `stadt_merkmale` | Stadt | – | Summe aus `merkmale.wache` (Stadtgarde), `merkmale.breit` (Karte 32 Felder breit) | 0 |
| `ort_betreten` | Stadt | – | jedes Ortsfeld, vor allem anderen: 0 oder 1 = das Skript hat es behandelt, auch Häuser öffnen sich dann nicht, -1 = wie üblich. Öffentlich: `stelle`, `gebäude` | -1 |
| `sondergebäude` | Nummer im Stadtplan | – | Sondergebäude betreten. Öffentlich: `gebäude` | nichts |
| `reiseereignis` | Ereignis | – | Ereignis auf dem Weg. Öffentlich: `stelle` im `weg` | nichts |
| `feldart` | Stadt | x, y | `stadtfelder.*`, Farbe auf der Stadtkarte, -1 = nach Ortsliste | -1 |
| `wunder_bonus` | Gott | – | Zuschlag auf Wunder im Tempel | 0 |
| `schmied_zu` | Schmied | – | 1 = geschlossen | 0 |
| `schmied_anfang` | Schmied | – | erster Gesprächszustand, -1 = üblich | -1 |
| `schmied_schritt` | Zustand | – | Schritt im Gespräch mit dem Schmied | nichts |
| `feilschen_bonus` | – | – | Zuschlag beim Feilschen | 0 |
| `schatzkarte` | – | – | Optionen: Karte ansehen | nichts |
| `nsc_treffen` | – | kneipe | 1 = in dieser Kneipe sprach ein möglicher Begleiter | 0 |
| `nsc_abschied` | Begleiter | – | täglich: will er gehen? | nichts |
| `gespräch_schritt` | Gespräch | person, zustand | bei jedem Zustand eines Gesprächs | nichts |
| `gespräch_text` | Gespräch | person, text, vorlage | fertiger Text, 0 = Vorlage unverändert | Vorlage |
| `kneipe_gerücht` | – | – | Nummer des Gerüchts | 0 |
| `kneipe_zechkumpan` | – | – | Name eines Zechkumpans | leerer Text |
| `kneipe_auftrag` | – | – | 1 = der Wirt hat etwas zur Handlung erzählt | 0 |
| `kneipe_folgen` | – | – | die Gruppe folgt einem Informanten | nichts |
| `weg_vorstrecke` | – | landweg, löschen | zusätzliche Strecke auf die Karte zeichnen | nichts |
| `weg_umkehr` | Landweg | – | 1 = Umkehren möglich | 1 |
| `weg_abzweig` | – | – | nach der Landreise: weiter auf einem abzweigenden Weg | nichts |
| `reise_treffen` | – | – | 1 = ein Treffen fand statt | 0 |
| `reise_kampf` | – | – | zufälliger Kampf mit Wild | nichts |
| `hafen_nummer` | – | von, nach | Ankunftshafen, wenn er in der Liste fehlt, 0 = keiner | 0 |
| `hafen_betreten` | – | – | 1 = die Gruppe ist schon abgereist | 0 |
| `seereise_beginn` | – | seeweg | Abfahrt | nichts |
| `seereise_treffen` | – | – | 1 = ein Treffen fand statt | 0 |
| `seeereignis` | 0 Krake, 1 Piraten | – | Ereignis auf See | nichts |

<!-- Ab hier erzeugt von Nativ/tools/skript_tabellen.py -->

## Innere Befehle: Text und Fragen

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `text(nummer)` | Text | Text aus der geladenen Ortsdatei |
| `text2(nummer)` | Text | Text aus der zweiten geladenen Datei |
| `spieltext(nummer)` | Text | Text aus TEXT.LTX |
| `landweg()` | Zahl | Landweg, auf dem die Gruppe gerade reist, landwege.*, 0 = keiner |
| `meldung_held(vorlage)` |  | Textfenster, setzt den ersten handlungsfähigen Helden für %s ein |
| `ortszeile(text)` |  | Text in die Zeile unter dem Bild |
| `frage_n(frage, anzahl, antworten ...)` | Zahl | wie frage, zeigt nur die ersten antworten |
| `dialog_n(porträt, name, text, anzahl, antworten ...)` | Zahl | wie dialog, zeigt nur die ersten antworten |
| `gespräch(datei, person)` |  | startet ein Gespräch |
| `artikel(geschlecht, fall)` | Text | DER, DIE, DAS ... |
| `beugung(form, nummer, art)` | Text | Name eines Gegenstands mit Artikel |
| `beugung_fürwort(form, nummer, art)` | Text | passendes Fürwort zu einem Gegenstand |
| `lade_text(datei)` |  | lädt eine Textdatei für text() |
| `lade_text2(datei)` |  | lädt eine Textdatei für text2() |
| `lade_gespräch(datei)` |  | lädt eine Gesprächsdatei |
| `lade_auskunft(datei)` |  | lädt eine Auskunftsdatei |
| `gesprächstitel()` | Text | Titel des laufenden Gesprächs |
| `gesprächstitel_setze(titel)` |  | Titel des laufenden Gesprächs ändern |
| `ohne_anfang(text, anfang)` | Text | schneidet den Anfang ab, wenn der Text so beginnt |

## Innere Befehle: Bild und Ton

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `bild_laden(nummer)` |  | lädt das große Bild |
| `bild_zeigen(art)` |  | zeigt das geladene Bild |
| `bild_aus()` |  | beendet die Bewegung im Bild |
| `hauptbild()` |  | zeichnet den Hauptbildschirm neu |
| `statuszeile()` |  | zeichnet die Heldenleiste neu |
| `schatzkarte()` |  | zeigt die Schatzkarte, startet den Block bei schatzkarte |
| `teilebild(datei, sichtbar, x, y, anzahl)` |  | schwarzer Bildschirm, darauf alle Teile aus einer NVF-Datei, deren Platz in sichtbar nicht 0 ist |
| `teilebild_ende()` |  | wartet kurz und stellt den Bildschirm wieder her |
| `maus_aus()` |  | Mauszeiger verstecken |
| `maus_an()` |  | Mauszeiger zeigen |
| `bedienung()` |  | wartet auf eine Bedienung, Ergebnis in aktion |
| `statusfenster(held)` |  | öffnet das Heldenfenster |
| `abspann_einleitung()` |  | Bildfolge vor dem Endkampf |
| `hyggelik()` |  | Bildfolge am Ende |

## Innere Befehle: Zufall und Proben

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `talentprobe_wert(held, talent, erschwernis)` | Zahl | wie talentprobe, liefert aber den Wert des Spiels: über 0 = gelungen, -99 = Patzer |
| `eigenschaftsprobe_wert(held, eigenschaft, erschwernis)` | Zahl | wie eigenschaftsprobe, liefert aber den Wert des Spiels: über 0 = gelungen, -99 = Patzer |
| `zauberprobe_wert(held, zauber, erschwernis)` | Zahl | wie zauberprobe, liefert aber den Wert des Spiels: über 0 = gelungen, -99 = Patzer |
| `zauberprobe_gruppe(zauber, erschwernis)` | Zahl | wie zauberprobe, aber irgendein Held |
| `probenlog(art, held, werte ...)` |  | schreibt eine Zeile in das Probenlog |
| `gunstlog(gott, vorher, grund)` |  | schreibt eine geänderte Göttergunst in das Probenlog |

## Innere Befehle: Helden

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `zweiter_held()` | Held | zweiter handlungsfähiger Held |
| `schwerster_held()` | Held | Held mit dem größten Gewicht samt Gepäck |
| `gewicht(held)` | Zahl | Gewicht samt Gepäck |
| `in_gruppe(held)` | Zahl | 1 = handlungsfähig und in der aktiven Gruppe |
| `helden_handlungsfähig()` | Zahl | handlungsfähige Helden der Gruppe |
| `beste_charisma()` | Held | Held mit der höchsten CH |
| `beste_körperkraft()` | Held | Held mit der höchsten KK |
| `ap_verlust(punkte)` |  | jeder Held verliert Abenteuerpunkte |
| `betrinken(held)` |  | Held ist betrunken |
| `trinken(menge)` |  | Gruppe stillt Durst |
| `verschwinden(held, platz, rückkehr)` |  | Held verschwindet |
| `dietrich_platz(held)` | Zahl | Platz der Dietriche, -1 = keine, -2 = zerbrochen |
| `begleiter_dazu(nummer)` |  | ein Begleiter schließt sich an |
| `begleiter_weg(gesicht, tage, nummer, name, text)` |  | ein Begleiter geht |
| `gruppe_prüfen()` |  | prüft, ob noch jemand lebt |

## Innere Befehle: Gegenstände, Geld, Truhen

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `nimm_vom_platz(held, inventarplatz [, anzahl])` | Zahl | wie nimm_held mit einem Platz, auch wenn der in einer Variable steht |
| `stapel_held(held, gegenstand)` | Zahl | auf wie vielen Plätzen im Gepäck der Gegenstand liegt, gleich wie viele Stück |
| `stapel_gruppe(gegenstand)` | Zahl | wie stapel_held für die ganze Gruppe |
| `verlieren(held, prozent, meldung)` |  | Held verliert vielleicht etwas |
| `tauschen(von, nach, held)` |  | verschiebt Gepäck |
| `gefällt_ingerimm(gegenstand)` | Zahl | 1 = Waffe, die Ingerimm gefällt |
| `setze_geld(heller)` |  |  |
| `vorräte(erschwernis, versuche)` | Zahl | Jagd und Wasser |
| `kräuter(held, stunden, erschwernis)` | Zahl | Kräutersuche |
| `at_waffe(held)` | Zahl | Attacke mit der Waffe in der Hand |
| `pa_waffe(held)` | Zahl | Parade mit der Waffe in der Hand |
| `beute_menge(inhalt, text)` |  | Inhalt mit Stückzahlen |
| `leiche(text, merker)` |  | Leiche durchsuchen: Frage, Boron zürnt vielleicht, danach truhe_beute |
| `truhe_wähle(dungeon, feld)` |  | macht eine Truhe zur laufenden, auch außerhalb von Dungeons |
| `truhe_hat_falle()` | Zahl | 1 = die laufende Truhe hat eine Falle |
| `truhe_hier(davor)` |  | öffnet die Truhe auf dem eigenen Feld oder davor |
| `falle_verschlossen()` |  | Meldung: verschlossen |
| `falle_gift()` |  | Giftfalle |
| `falle_stein()` |  | Versteinerung |

## Innere Befehle: Kampf

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `helden_im_kampf(art)` | Zahl |  |
| `waffe_fernkampf(held)` | Zahl | Bildnummer der Fernwaffe, -1 = keine |

## Innere Befehle: Dungeon

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `position_neu()` |  | nach eigener Änderung von x, y, blick |
| `grubensturz(schaden)` | Zahl | Fallgrube |
| `weg_zeichnen(weg, punkte, rückwärts, löschen)` |  | zeichnet die ersten Punkte eines Landwegs auf die Reisekarte |
| `grubensturz_seil()` |  | Fallgrube, in die die Gruppe bei Dunkelheit mit dem Seil hinabsteigt |
| `wasserfass(merker)` |  | Wasserfass |
| `nahfelder()` |  | berechnet die sichtbaren Felder neu |
| `kartenart(wert aus karte[])` | Zahl | Art eines Kartenfelds, kartenarten.* |
| `karte_merken(x, y)` |  | trägt ein Feld in die Karte ein |
| `gruppe_ort_merken(gruppe)` |  |  |
| `gruppe_wechseln(art)` |  |  |
| `gruppen_vereinen()` |  |  |

## Innere Befehle: Orte

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `ort_besuchen()` |  | führt den Ort in ortsart, ortsnummer aus |
| `ort_verlassen()` |  |  |
| `händler()` |  |  |
| `händler_gespräch()` |  |  |
| `schmied()` |  |  |
| `tempel()` |  |  |
| `taverne()` |  |  |
| `herberge()` |  |  |
| `heiler()` |  |  |
| `auskunft()` |  |  |
| `zauber_analüs()` | Text | Zauber Analüs auf einen Gegenstand |
| `gebiet_laden(art)` |  |  |
| `dungeon_aus()` |  | verlässt den Dungeon, ohne die Gruppe irgendwohin zu stellen |
| `reiseereignis(nummer)` | Zahl | startet den Block bei reiseereignis mit dieser Nummer, 0 = gibt es nicht |
| `stadtfeld(wert)` | Zahl | Art eines Stadtfelds |

## Innere Befehle: Zeit und Reise

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `zeit_bis_mitternacht()` |  |  |
| `tagesuhr(dauer)` | Zahl | 1 = Tageszeit ist durch die Dauer teilbar |
| `reise(weg, rückwärts)` |  | reist auf einem Landweg |
| `zähler_spiel(schritte)` |  | Spielzähler weiterstellen |
| `zähler_wirkung(schritte)` |  | Wirkungen weiterstellen |
| `zähler_stab(minuten)` |  |  |
| `zähler_licht(viertelstunden)` |  | Lichtquellen weiterstellen |
| `auskunft_bekannt(person)` |  | eine Auskunftsperson ist ab jetzt bekannt |
| `auskunft_hier()` | Zahl | Auskunftsperson dieses Orts, -1 = keine |

## Innere Befehle: Rechnen

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `stadtort(x, y)` | Zahl | Feldnummer in der Stadt |
| `und_bits(a, b)` | Zahl |  |
| `oder_bits(a, b)` | Zahl |  |
| `xor_bits(a, b)` | Zahl |  |

## Innere Merker

Dazu kommen alle 552 gespeicherten Merker des Spiels unter ihrem Namen `gs_...` (`Nativ/src/datseg_status.h`).

| Merker | Bedeutung |
|---|---|
| `ortsart` | ortsarten.* |
| `ortsnummer` | Nummer des Gebäudes |
| `ortstext` | Textnummer des Gebäudes |
| `gruppe` | aktive Gruppe |
| `blick_davor` | Blick vor dem letzten Schritt |
| `gruppen_größe[i]` | Helden je Gruppe |
| `karte[i]` | Dungeonkarte der Ebene, Platz y * 16 + x |
| `karte_gruppe[i]` |  |
| `sicht[i]` | sichtbare Felder, 1 = direkt davor |
| `bild_x` |  |
| `bild_y` |  |
| `neu_zeichnen` |  |
| `überblenden` |  |
| `ereignisbild` |  |
| `sonderbild` |  |
| `bild_nummer` |  |
| `combo` |  |
| `gebiet_bereit` |  |
| `fluchtfeld[i]` | wohin die Gruppe nach einer Flucht kommt, je Himmelsrichtung |
| `kampf_ohne_beute` |  |
| `kampf_vorrang` | wer beginnt |
| `kampf_höchstens` | Zahl der Gegner, 0 = alle |
| `kampf_tumult` |  |
| `gesprächspartner.gesicht[i]` | Porträt der Personen im laufenden Gespräch |
| `gesprächsschritt` | nächster Schritt des Gesprächs |
| `gesprächsdatei` |  |
| `gesprächsperson` |  |
| `gespräch_fertig` |  |
| `dialog_sperre` |  |
| `textdatei` |  |
| `reise_ereignis` |  |
| `reise_abzweig` |  |
| `reise_x` |  |
| `uhr_läuft` |  |
| `spielzustand` |  |
| `schlafgüte` |  |
| `guter_lagerplatz` |  |
| `vorräte_zuschlag` |  |
| `kräuter_zuschlag` |  |
| `kräuter_besonders` |  |
| `lager_vorräte[i]` |  |
| `lager_kräuter[i]` |  |
| `lager_magie[i]` |  |
| `lager_wache[i]` |  |
| `markt` |  |
| `dungeon_geladen` |  |
| `dungeon_drehen` |  |
| `gruppe_umsehen` |  |
| `aktion` | letzte Bedienung |
| `mausklick` |  |
| `zauberer` | Held, der zaubert |
| `zauberziel` |  |
| `haupt_held` | Held, um den es gerade geht |
| `ruinen_held` |  |
| `einhorn_held` |  |
| `gesprächs_held` |  |
| `begegnungen[i, j]` |  |
| `ortsliste.feld[i]` | Gebäude des Orts, Ende -1 |
| `ortsliste.art[i]` |  |
| `ortsliste.nummer[i]` |  |
| `ortsliste.text[i]` |  |
| `wer.gruppe` |  |
| `wer.nsc` | Nummer des Begleiters |
| `wer.eigenschaft_zuschlag[j]` |  |
| `wer.eigenschaft_grund[j]` |  |
| `wer.versteinert` |  |
| `wer.verwandelt` |  |
| `wer.abtrünnig` |  |
| `wer.ermutigt` |  |
| `wer.götter_zürnen` |  |
| `wer.sah_phantom` |  |
| `wer.waffenart` |  |
| `wer.at_bonus[j]` |  |
| `wer.pa_bonus[j]` |  |
| `wer.steigerungen` |  |
| `wer.stab` |  |
| `wer.belohnung` |  |
| `wer.aktion` |  |
| `wer.gepäck_rs_verlust[j]` |  |
| `gegner.bild[i]` |  |
| `ware.preis[i]` |  |
| `ware.einheit[i]` |  |
| `ware.werte[i]` |  |
| `rüstung.rs[i]` |  |

## Innere feste Namen

**begleiter:** `begleiter.kein` 0, `begleiter.nariell` 1, `begleiter.harika` 2, `begleiter.curian` 3, `begleiter.ardora` 4, `begleiter.garsvik` 5, `begleiter.erwo` 6

**figuren:** `figuren.kein` 0, `figuren.gaukler_mann` 1, `figuren.jäger_mann` 2, `figuren.krieger_mann` 3, `figuren.streuner_mann` 4, `figuren.thorwaler_mann` 5, `figuren.zwerg_mann` 6, `figuren.hexe_mann` 7, `figuren.druide_mann` 8, `figuren.magier_mann` 9, `figuren.elf_mann` 10, `figuren.gaukler_frau` 12, `figuren.jäger_frau` 13, `figuren.krieger_frau` 14, `figuren.streuner_frau` 15, `figuren.thorwaler_frau` 16, `figuren.zwerg_frau` 17, `figuren.hexe_frau` 18, `figuren.druide_frau` 19, `figuren.magier_frau` 20, `figuren.elf_frau` 21, `figuren.oger` 23, `figuren.ork` 24, `figuren.goblin` 25, `figuren.heshthot` 26, `figuren.tiger` 27, `figuren.skelett` 28, `figuren.waldschrat` 29, `figuren.mumie` 30, `figuren.harpyie` 31, `figuren.spinne` 32, `figuren.käfer` 33, `figuren.zombie` 34, `figuren.pirat` 35, `figuren.räuber` 36, `figuren.zauberer` 37, `figuren.hund` 38, `figuren.löwe` 39, `figuren.wolf` 40

**kampfaktionen:** `kampfaktionen.kein` 0, `kampfaktionen.move` 1, `kampfaktionen.melee_attack` 2, `kampfaktionen.guard` 3, `kampfaktionen.spell` 4, `kampfaktionen.use_item` 5, `kampfaktionen.drop_item` 6, `kampfaktionen.change_weapon` 7, `kampfaktionen.change_item` 8, `kampfaktionen.check_valüs` 9, `kampfaktionen.wait` 10, `kampfaktionen.computer_fight` 11, `kampfaktionen.quit_and_load` 12, `kampfaktionen.repeat_option` 13, `kampfaktionen.range_attack` 15, `kampfaktionen.flee` 16, `kampfaktionen.parry` 100, `kampfaktionen.use_herb_potion` 102, `kampfaktionen.use_other_item` 103

**waffenbilder:** `waffenbilder.kein` -1, `waffenbilder.melee_knife` 0, `waffenbilder.melee_blunt` 1, `waffenbilder.melee_blade` 2, `waffenbilder.ranged_missile` 3, `waffenbilder.ranged_throw` 4, `waffenbilder.ranged_spear` 5

**ortsarten:** `ortsarten.kein` 0, `ortsarten.tempel` 2, `ortsarten.taverne` 3, `ortsarten.heiler` 4, `ortsarten.händler` 5, `ortsarten.wildnislager` 6, `ortsarten.herberge` 7, `ortsarten.schmied` 8, `ortsarten.markt` 9, `ortsarten.bürger` 10, `ortsarten.hafen` 11, `ortsarten.wegweiser` 12, `ortsarten.auskunft` 13, `ortsarten.dungeoneingang` 14, `ortsarten.haus` 16, `ortsarten.sondergebäude` 17, `ortsarten.dungeonlager` 18

**händler:** `händler.markt` 90, `händler.treborn_kolberg` 91, `händler.thorwal_zeughaus` 92, `händler.straßenhändler` 93

**zustände:** `zustände.main` 0, `zustände.dead` 1, `zustände.unknown` 2, `zustände.quit` 3, `zustände.timeup` 4, `zustände.outro` 5, `zustände.figquit` 7, `zustände.victory` 99

**personen:** `personen.jurge` 0, `personen.hjore` 1, `personen.yasma` 2, `personen.umbrik` 3, `personen.isleif` 4, `personen.ragna` 5, `personen.beorn` 6, `personen.asgrimm` 7, `personen.eliane` 8, `personen.olvir` 9, `personen.swafnild` 10, `personen.treborn` 11, `personen.unicorn` 12, `personen.algrid` 13, `personen.tiomar` 14, `personen.anzahl` 15

**kämpfe:** `kämpfe.zufall1_land` 0, `kämpfe.land_fight1_1` 1, `kämpfe.zufall2_land` 2, `kämpfe.zufall3_land` 3, `kämpfe.zufall4_land` 4, `kämpfe.ship3` 5, `kämpfe.ship4` 6, `kämpfe.ship5` 7, `kämpfe.ship6` 8, `kämpfe.ship8` 9, `kämpfe.ship9` 10, `kämpfe.ship12` 11, `kämpfe.ship14` 12, `kämpfe.ship15` 13, `kämpfe.ship17` 14, `kämpfe.ship18` 15, `kämpfe.ship19` 16, `kämpfe.ship21` 17, `kämpfe.ship22` 18, `kämpfe.ship23a` 19, `kämpfe.ship23b` 20, `kämpfe.ship24` 21, `kämpfe.ship10` 22, `kämpfe.f061_2` 23, `kämpfe.f061_3` 24, `kämpfe.f061_4b` 25, `kämpfe.f061_4a` 26, `kämpfe.f061_5` 27, `kämpfe.f061_6a` 28, `kämpfe.f108_1` 29, `kämpfe.f108_2` 30, `kämpfe.f108_3a` 31, `kämpfe.f108_3b` 32, `kämpfe.f108_3c` 33, `kämpfe.f108_4` 34, `kämpfe.f108_6` 35, `kämpfe.f108_9` 36, `kämpfe.f108_7` 37, `kämpfe.f051_05_4` 38, `kämpfe.f051_05_3` 39, `kämpfe.f051_05_2` 40, `kämpfe.f051_05_1` 41, `kämpfe.f051_07` 42, `kämpfe.f051_09` 43, `kämpfe.f051_13` 44, `kämpfe.f108_15` 45, `kämpfe.f051_15` 46, `kämpfe.f051_16` 47, `kämpfe.f051_16_1` 48, `kämpfe.f051_03` 49, `kämpfe.f051_04` 50, `kämpfe.f051_17` 51, `kämpfe.f051_18` 52, `kämpfe.f051_19` 53, `kämpfe.f051_20_2` 54, `kämpfe.f051_18_3` 55, `kämpfe.f046_01` 56, `kämpfe.f046_04` 57, `kämpfe.f046_06` 58, `kämpfe.f046_07` 59, `kämpfe.f046_10` 60, `kämpfe.f046_12` 61, `kämpfe.f046_13` 62, `kämpfe.f046_15` 63, `kämpfe.f046_16` 64, `kämpfe.f046_18` 65, `kämpfe.f046_22` 66, `kämpfe.f046_24` 67, `kämpfe.f046_25` 68, `kämpfe.f046_26` 69, `kämpfe.f046_26_5` 70, `kämpfe.f046_27` 71, `kämpfe.f046_28` 72, `kämpfe.f046_31` 73, `kämpfe.f076_04` 74, `kämpfe.f076_06` 75, `kämpfe.f076_07` 76, `kämpfe.f076_10` 77, `kämpfe.f076_11` 78, `kämpfe.f076_13` 79, `kämpfe.f094_02` 80, `kämpfe.f094_05` 81, `kämpfe.f094_10` 82, `kämpfe.f094_13` 83, `kämpfe.f094_17` 84, `kämpfe.f094_19` 85, `kämpfe.f094_22` 86, `kämpfe.f100_01` 87, `kämpfe.f100_03` 88, `kämpfe.f100_05` 89, `kämpfe.f100_12` 90, `kämpfe.f100_13` 91, `kämpfe.f126_03` 92, `kämpfe.f126_07` 93, `kämpfe.f126_08` 94, `kämpfe.f126_09` 95, `kämpfe.f126_11` 96, `kämpfe.f126_12` 97, `kämpfe.f126_13` 98, `kämpfe.f126_17` 99, `kämpfe.f126_18` 100, `kämpfe.f126_20` 101, `kämpfe.f126_22` 102, `kämpfe.f126_23` 103, `kämpfe.f126_25` 104, `kämpfe.f126_27` 105, `kämpfe.f126_28` 106, `kämpfe.f129_05` 107, `kämpfe.f129_08` 108, `kämpfe.f129_09` 109, `kämpfe.f129_18` 110, `kämpfe.f129_21` 111, `kämpfe.f129_23` 112, `kämpfe.f129_24` 113, `kämpfe.f129_25` 114, `kämpfe.f129_27` 115, `kämpfe.f129_28` 116, `kämpfe.f129_29` 117, `kämpfe.f129_30` 118, `kämpfe.f131_01a` 119, `kämpfe.f131_01b` 120, `kämpfe.f131_04` 121, `kämpfe.f131_05` 122, `kämpfe.f131_06` 123, `kämpfe.f131_07` 124, `kämpfe.f131_08` 125, `kämpfe.f131_10` 126, `kämpfe.f131_11_1` 127, `kämpfe.f131_14a` 128, `kämpfe.f131_14b` 129, `kämpfe.f131_16` 130, `kämpfe.dfin12` 131, `kämpfe.dfin16` 132, `kämpfe.dfin18a` 133, `kämpfe.dfin18b` 134, `kämpfe.dfin26` 135, `kämpfe.dfin27a` 136, `kämpfe.dfin27b` 137, `kämpfe.dfin28` 138, `kämpfe.dfin30` 139, `kämpfe.dpre10_1` 140, `kämpfe.dobe07` 141, `kämpfe.dobe09` 142, `kämpfe.dobe11` 143, `kämpfe.dobe20` 144, `kämpfe.dobe19` 145, `kämpfe.dobe22` 146, `kämpfe.dtho03` 147, `kämpfe.dtho05` 148, `kämpfe.dtho06` 149, `kämpfe.dtho09` 150, `kämpfe.dtho10` 151, `kämpfe.dtho13` 152, `kämpfe.dtho15` 153, `kämpfe.dtho16` 154, `kämpfe.dtho18` 155, `kämpfe.dtho19` 156, `kämpfe.dtho20` 157, `kämpfe.dtho20_1` 158, `kämpfe.dtho21a` 159, `kämpfe.dtho21b` 160, `kämpfe.dtho23` 161, `kämpfe.dtho25` 162, `kämpfe.dtho27` 163, `kämpfe.dtho43` 164, `kämpfe.dtho48_1` 165, `kämpfe.dtho49` 166, `kämpfe.dtho50` 167, `kämpfe.dtho53` 168, `kämpfe.dtho55` 169, `kämpfe.dtho56` 170, `kämpfe.dtho57` 171, `kämpfe.dtho57_1` 172, `kämpfe.dtho58` 173, `kämpfe.dtho59` 174, `kämpfe.dtho60` 175, `kämpfe.dtho61` 176, `kämpfe.f031` 177, `kämpfe.f035` 178, `kämpfe.f046` 179, `kämpfe.f064` 180, `kämpfe.f066` 181, `kämpfe.f074` 182, `kämpfe.f075_a` 183, `kämpfe.f075_b` 184, `kämpfe.f075_c` 185, `kämpfe.f077` 186, `kämpfe.f080` 187, `kämpfe.f084` 188, `kämpfe.f099` 189, `kämpfe.f101` 190, `kämpfe.f122` 191, `kämpfe.f144` 192, `kämpfe.dasp1a` 193, `kämpfe.dasp1b` 194, `kämpfe.dasp2` 195, `kämpfe.dasp3` 196, `kämpfe.dasp4` 197, `kämpfe.dasp5` 198, `kämpfe.dasp6a` 199, `kämpfe.dasp6b` 200, `kämpfe.dasp7` 201, `kämpfe.dasp8` 202, `kämpfe.dasp9` 203, `kämpfe.dasp10` 204, `kämpfe.dasp11` 205, `kämpfe.dasp12a` 206, `kämpfe.dasp12b` 207, `kämpfe.dasp13` 208, `kämpfe.dasp14` 209, `kämpfe.dasp16` 210, `kämpfe.dasp17` 211, `kämpfe.dasp18` 212, `kämpfe.thor8` 213, `kämpfe.stadt_1` 214, `kämpfe.stadt_2` 215, `kämpfe.stadt_3` 216, `kämpfe.lager_wildnis_1` 217, `kämpfe.lager_wildnis_2` 218, `kämpfe.lager_wildnis_3` 219, `kämpfe.ship10_1` 220, `kämpfe.f061_6b` 221, `kämpfe.f051_16a` 222, `kämpfe.f051_16b` 223, `kämpfe.f051_14a` 224, `kämpfe.f051_14b` 225, `kämpfe.f051_117` 226, `kämpfe.f129_124` 227, `kämpfe.f131_08a` 228, `kämpfe.f131_08b` 229, `kämpfe.f031_14a` 230, `kämpfe.dth021a` 231, `kämpfe.lager_wildnis_4` 232, `kämpfe.ship10_2` 233, `kämpfe.f051_02` 234, `kämpfe.f051_5` 235, `kämpfe.phex3` 236, `kämpfe.phex22` 237, `kämpfe.phex23` 238, `kämpfe.phex24` 239, `kämpfe.f131_01` 240, `kämpfe.f129_08a` 241, `kämpfe.dtho14` 242, `kämpfe.wild1` 243, `kämpfe.wild2` 244, `kämpfe.wild3` 245, `kämpfe.wild4` 246, `kämpfe.wild5` 247, `kämpfe.wild6` 248, `kämpfe.wild7` 249, `kämpfe.wild8` 250, `kämpfe.s001` 251, `kämpfe.f051_14c` 252, `kämpfe.f129_17` 253, `kämpfe.lager_dungeon_1` 254, `kämpfe.lager_dungeon_2` 255, `kämpfe.lager_dungeon_3` 256, `kämpfe.lager_dungeon_4` 257

**gebiete:** `gebiete.kein` -1, `gebiete.dungeon` 0, `gebiete.stadt` 1

**orte:** `orte.kein` 0, `orte.thorwal` 1, `orte.serske` 2, `orte.breida` 3, `orte.peilinen` 4, `orte.rovamund` 5, `orte.nordvest` 6, `orte.kravik` 7, `orte.skelellen` 8, `orte.merske` 9, `orte.efferdun` 10, `orte.tjoila` 11, `orte.rukian` 12, `orte.angbodirtal` 13, `orte.auplog` 14, `orte.vilnheim` 15, `orte.bodon` 16, `orte.oberorken` 17, `orte.phexcär` 18, `orte.grönvelden` 19, `orte.felsteyn` 20, `orte.einsiedlersee` 21, `orte.orkanger` 22, `orte.clanegh` 23, `orte.liskor` 24, `orte.thoss` 25, `orte.tjanset` 26, `orte.ala` 27, `orte.orvil` 28, `orte.overthorn` 29, `orte.rovik` 30, `orte.hjalsingor` 31, `orte.guddasunden` 32, `orte.kord` 33, `orte.treban` 34, `orte.aryn` 35, `orte.runinshaven` 36, `orte.ottarje` 37, `orte.skjal` 38, `orte.prem` 39, `orte.daspota` 40, `orte.rybon` 41, `orte.ljasdahl` 42, `orte.varnheim` 43, `orte.värmhag` 44, `orte.tyldon` 45, `orte.vidsand` 46, `orte.brendhil` 47, `orte.manrin` 48, `orte.fährstation_tjoila` 49, `orte.fähre_angbodirtal` 50, `orte.hjallander_hof` 51, `orte.leuchtturm_runin` 52

**stadtfelder:** `stadtfelder.straße` 0, `stadtfelder.tempel` 1, `stadtfelder.haus_1` 2, `stadtfelder.haus_2` 3, `stadtfelder.haus_3` 4, `stadtfelder.haus_4` 5, `stadtfelder.wasser` 6, `stadtfelder.gras` 7, `stadtfelder.wegweiser` 8, `stadtfelder.herberge_taverne` 9, `stadtfelder.händler` 10, `stadtfelder.schmied` 11, `stadtfelder.heiler` 12, `stadtfelder.schwarzer_finger` 13

**dungeons:** `dungeons.kein` 0, `dungeons.totenschiff` 1, `dungeons.verfallene_herberge` 2, `dungeons.spinnenhöhle` 3, `dungeons.wolfshöhle` 4, `dungeons.goblinhöhle` 5, `dungeons.daspotaschatz` 6, `dungeons.ruine_des_schwarzmagiers` 7, `dungeons.orkbehausung` 8, `dungeons.kultstätte_des_namenlosen` 9, `dungeons.drachenhort` 10, `dungeons.piratenhöhle` 11, `dungeons.zwergenfeste` 12, `dungeons.verlassene_mine` 13, `dungeons.zwingfeste` 14, `dungeons.hyggeliks_ruine` 15

**geheimtüren:** `geheimtüren.hidden` 0, `geheimtüren.discovered` 1, `geheimtüren.open` 2

**landwege:** `landwege.thorwal_värmhag` 1, `landwege.värmhag_varnheim` 2, `landwege.varnheim_daspota` 3, `landwege.thorwal_serske` 4, `landwege.serske_merske` 5, `landwege.merske_efferdun` 6, `landwege.serske_breida` 7, `landwege.f_tjoila_tjoila` 8, `landwege.tjoila_breida` 9, `landwege.breida_peilinen` 10, `landwege.peilinen_rovamund` 11, `landwege.rovamund_nordvest` 12, `landwege.nordvest_kravik` 13, `landwege.kravik_skelelle` 14, `landwege.thorwal_f_tjoila` 15, `landwege.f_tjoila_rukian` 16, `landwege.rukian_f_angbod` 17, `landwege.f_angbod_auplog` 18, `landwege.f_angbod_angbodir` 19, `landwege.auplog_vilnheim` 20, `landwege.vilnheim_bodon` 21, `landwege.vilnheim_phexcär` 22, `landwege.phexcär_grönvel` 23, `landwege.phexcär_einsiedl` 24, `landwege.varnheim_auplog` 25, `landwege.daspota_rybon` 26, `landwege.daspota_ottarje` 27, `landwege.ottarje_skjal` 28, `landwege.skjal_prem` 29, `landwege.prem_kord` 30, `landwege.ottarje_orvil` 31, `landwege.orvil_ala` 32, `landwege.ala_tjanset` 33, `landwege.tjanset_liskor` 34, `landwege.liskor_clanegh` 35, `landwege.ala_thoss` 36, `landwege.thoss_liskor` 37, `landwege.tjanset_thoss` 38, `landwege.vilnheim_oberorke` 39, `landwege.oberorke_felsteyn` 40, `landwege.felsteyn_orkanger` 41, `landwege.orkanger_clanegh` 42, `landwege.clanegh_tyldon` 43, `landwege.tyldon_vidsand` 44, `landwege.oberorke_einsiedl` 45, `landwege.felsteyn_einsiedl` 46, `landwege.rybon_thoss` 47, `landwege.skjal_orvil` 48, `landwege.skelelle_phexcär` 49, `landwege.merske_rovamund` 50, `landwege.orvil_rovik` 51, `landwege.ljasdahl_circular` 52, `landwege.ljasdahl_hjalla_h` 53, `landwege.runinsha_l_runin_1` 54, `landwege.runinsha_l_runin_middle` 55, `landwege.brendhil_manrin` 56, `landwege.einsiedl_circular` 57, `landwege.l_runin_runinsha_2` 58, `landwege.crosslink` 59

**richtungen:** `richtungen.change_to_forward` -1, `richtungen.forward` 0, `richtungen.change_to_backward` 1, `richtungen.backward` 2

**abzweige:** `abzweige.kein` 0, `abzweige.from_kravik` 1, `abzweige.from_peilinen` 2, `abzweige.from_skelellen` 3, `abzweige.from_rovamund` 4

**dateien:** `dateien.playm_uk` 0, `dateien.kdback_dat` 1, `dateien.kcback_dat` 2, `dateien.klback_dat` 3, `dateien.ksback_dat` 4, `dateien.karte_dat` 5, `dateien.bicons` 6, `dateien.objects_nvf` 7, `dateien.lrout_dat` 8, `dateien.srout_dat` 9, `dateien.hsrout_dat` 10, `dateien.font6` 11, `dateien.font8` 12, `dateien.ggsts_nvf` 13, `dateien.text_ltx` 14, `dateien.icons` 15, `dateien.monster` 16, `dateien.monster_tab` 17, `dateien.compass` 18, `dateien.maptext_ltx` 19, `dateien.zusta_uk` 20, `dateien.fighttxt_ltx` 21, `dateien.anis` 22, `dateien.anis_tab` 23, `dateien.mfigs` 24, `dateien.mfigs_tab` 25, `dateien.city_dat` 26, `dateien.city_ltx` 77, `dateien.tavern_tlk` 130, `dateien.spstar_nvf` 131, `dateien.gürtel_nvf` 132, `dateien.hafen_ltx` 133, `dateien.face_nvf` 134, `dateien.hygback_nvf` 135, `dateien.hyggelik_nvf` 136, `dateien.skull_nvf` 137, `dateien.outro1_nvf` 138, `dateien.outro2_nvf` 139, `dateien.outro3_nvf` 140, `dateien.townpal_dat` 141, `dateien.thorwal_xmi` 142, `dateien.summary_xmi` 143, `dateien.temple_xmi` 144, `dateien.terms_xmi` 145, `dateien.smith_xmi` 146, `dateien.inn_xmi` 147, `dateien.healer_xmi` 148, `dateien.camp_xmi` 149, `dateien.victory_xmi` 150, `dateien.sample_ad` 151, `dateien.attic` 152, `dateien.popup_dat` 153, `dateien.154` 154, `dateien.155` 155, `dateien.dialogs_tlk` 156, `dateien.weapons_nvf` 176, `dateien.buch_dat` 177, `dateien.spellobj_nvf` 178, `dateien.in_heads_nvf` 179, `dateien.tempicon` 180, `dateien.shipsl_nvf` 181, `dateien.stonesl_nvf` 182, `dateien.marblesl_nvf` 183, `dateien.tfloor1_nvf` 184, `dateien.tdiverse_nvf` 185, `dateien.house1_nvf` 186, `dateien.house2_nvf` 187, `dateien.house3_nvf` 188, `dateien.house4_nvf` 189, `dateien.feature_ltx` 190, `dateien.feature1_ltx` 191, `dateien.feature2_ltx` 192, `dateien.feature3_ltx` 193, `dateien.feature4_ltx` 194, `dateien.feature5_ltx` 195, `dateien.feature6_ltx` 196, `dateien.feature7_ltx` 197, `dateien.feature8_ltx` 198, `dateien.fightobj_nvf` 199, `dateien.scenario_lst` 200, `dateien.kdlback_dat` 201, `dateien.kclback_dat` 202, `dateien.kllback_dat` 203, `dateien.kslback_dat` 204, `dateien.fight_lst` 205, `dateien.skarte_nvf` 206, `dateien.games_nam` 207, `dateien.itemname` 208, `dateien.monnames` 209, `dateien.thorwal1_ltx` 210, `dateien.thorwal2_ltx` 211, `dateien.dungeon_xmi` 212, `dateien.combat_xmi` 213, `dateien.playm_us` 214, `dateien.zusta_us` 215, `dateien.ani_dat` 216, `dateien.weapani_dat` 217, `dateien.monster_dat` 218, `dateien.bskills_dat` 219, `dateien.items_dat` 220, `dateien.chartext_ltx` 221, `dateien.spelltxt_ltx` 222, `dateien.wonder_ltx` 223, `dateien.strasse_ltx` 224, `dateien.nsc_ltx` 225, `dateien.npcs` 226, `dateien.finger_nvf` 232, `dateien.lturm_nvf` 233, `dateien.wfigs` 234, `dateien.wfigs_tab` 235, `dateien.splashes_dat` 236, `dateien.feature9_ltx` 237, `dateien.phex1_ltx` 238, `dateien.phex2_ltx` 239, `dateien.wild_ltx` 240, `dateien.waffinfo_ltx` 241, `dateien.dngs` 242, `dateien.dngs_ddt` 256, `dateien.dngs_dtx` 271, `dateien.tfloor2_nvf` 287, `dateien.story_ltx` 288, `dateien.outro_xmi` 307

**beugungen:** `beugungen.einzahl` 0, `beugungen.gegenstand` 0, `beugungen.geschlecht_des_worts` 0, `beugungen.nominativ` 0, `beugungen.unbestimmt` 0, `beugungen.genitiv` 1, `beugungen.monster` 1, `beugungen.akkusativ` 2, `beugungen.dativ` 3, `beugungen.mehrzahl` 4, `beugungen.männlich` 4096, `beugungen.weiblich` 8192, `beugungen.sächlich` 12288, `beugungen.ohne_artikel` 16384, `beugungen.bestimmt` 32768

**seen:** `seen.krake` 0, `seen.piraten` 1

**merkmale:** `merkmale.wache` 1, `merkmale.zweikampf` 1, `merkmale.breit` 2, `merkmale.lager_wildnis` 2, `merkmale.lager_dungeon` 4
