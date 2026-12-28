# Analyse: Basissystem und Abenteuer trennen

Stand 14.12.2026, Branch `modularisierung`. Grundlage ist der komplette Quelltext (110 Module `segNNN.c`, rund 91.000 Zeilen). Zahlen messbar mit `python Nativ/tools/kopplung.py` (`--liste` zeigt jede Fundstelle), seit dem [Umbau auf Haken](#haken-statt-umbau) steht er wieder auf den alten Werten. Idee und Prototyp: [dsa-extensions.md](dsa-extensions.md).

Abschnitte 1 bis 6 sind die Analyse **vor** dem Umbau. Was davon umgesetzt ist, steht in Abschnitt 7.

## 1. Ergebnis in Kürze

- Die Trennung ist machbar, ohne das Spiel neu zu schreiben. **31 Module (22.000 Zeilen) sind fast reines Abenteuer**, 69.000 Zeilen sind überwiegend Basissystem.
- Die Schnittstelle ist schmal. Das Abenteuer benutzt **132 Engine-Funktionen**, 40 davon decken 90 % der Aufrufe ab.
- In der Gegenrichtung springt die Engine an nur **73 Stellen in 11 Modulen** in Abenteuerfunktionen, fast alle in einer Handvoll Verteiler.
- Schwieriger ist, was verstreut ist: **372 feste Namen** (Orte, Kämpfe, Personen; davon 136 in der Wegetabelle `seg093`) und **183 Zugriffe auf Merker der Handlung** im Basissystem.
- Empfehlung: **eine Schnittstelle, zwei Arten von Abenteuern.** Die Schicksalsklinge wird das erste Modul dahinter (bestehender C-Code), neue Abenteuer sind Datenpakete mit Skript.

## 2. Wo geändert werden darf

| Regel | Grund |
|---|---|
| Spielcode nur in `Quelle/` ändern, nie in `Nativ/src/` | `Nativ/src/` wird daraus erzeugt (nachgeprüft: exakt gleich) |
| Danach `python Nativ/tools/quellen_neu.py` | erzeugt neu und behält die Zeilenenden, sonst gelten unter Windows 120 Dateien als geändert |
| Änderungen als Zeile aus `Quelle/haken.h` vor den Originalcode setzen | `Quelle/` ergibt mit Borland C++ 3.1 ein bytegleiches Original. Das ist der Kern des Upstream-Projekts. 60 Module haben solche Blöcke schon |
| Kein Aufruf über einen fremden Funktionstyp | WebAssembly bricht ab, Windows merkt nichts |

Damit ist Frage 4 aus `dsa-extensions.md` (Einhängepunkte oder eigene Quellen) beantwortbar: echte Änderungen in `Quelle/` hinter dem Schalter. Textersetzung wie im Prototyp trägt nicht bei Hunderten Stellen.

## 3. Einordnung der Module

| Gruppe | Module | Was geschieht |
|---|---|---|
| **Abenteuer** | `068`–`071` Sondergebäude, `072` Informanten, `073` Tavernengerüchte, `077`–`091` 15 Dungeons, `109`–`118` Reiseereignisse | ins Modul |
| **Gemischt, viel Abenteuer** | `093` Wegetabelle, `095` Mitreisende, `030` Gespräche, `065` Endkampf und Abspann, `066` Stadt, `075`/`076` Dungeon | Ablauf bleibt, Inhalt ins Modul |
| **Gemischt, Einzelstellen** | `002`, `025`, `028`, `032`, `033`, `036`, `037`, `039`, `041`–`043`, `055`, `058`–`060`, `062`–`064`, `074`, `094`, `097`, `099`, `103`, `105`, `107`, `120` | einzelne Abfragen ersetzen |
| **Basissystem** | Grafik und Ton `001`–`011`, Dateien und Anzeige `024`, `026`, `027`, `029`, Kampf `034`, `035`, `038`, `040`, `044`, `045`, Helden `046`–`050`, Lager `051`, `052`, Dienste `053`, `054`, `056`, `057`, `061`, Magie `098`–`102`, Talente und Gegenstände `103`–`108`, Krankheit und Gift `119`, `121` | bleibt |

Auch in den Abenteuermodulen steckt Allgemeines, das zurück ins Basissystem gehört: `hero_disappear()` (`seg113`), Jagd und Zufallsbegegnungen (`seg117`), Gasthaus-, Lager- und Kletterbausteine (`seg109`), Gerüchtemechanik (`seg073`).

## 4. Extension Points

Stellen relativ zu `Nativ/src/`, zu ändern in `Quelle/`.

| Nr. | Punkt | Heute | Künftig vom Modul |
|---|---|---|---|
| 1 | Dateien | `seg002.c` `open_and_seek_dat()`: einziger Zugriff auf `SCHICK.DAT`, Nummer 0–307 | Datei aus dem Paket, sonst Original |
| 2 | Tabellen | `seg002.c` `schick_load_tables_from_exe()`: 588 Tabellen aus der EXE | überschriebene Tabellen (Abschnitt 5) |
| 3 | Start | `seg120.c` `init_game_state()`: Travia-Tempel Thorwal, 17.1.15 Hal; `START___.GAM` | Ort, Datum, Gruppe |
| 4 | Orte in Städten | `seg066.c` `do_special_buildings()` (24 Aufrufe), `enter_location_daspota()` | `ort_betreten(stadt, typ, nummer)` |
| 5 | Stadteigenschaften | Thorwal, Prem, Phexcaer, Oberorken fest abgefragt in `seg025`, `seg055`, `seg066`, `seg095` (Wachen, Verhaftung) | Merkmal je Stadt in der Ortstabelle |
| 6 | Dungeon-Ereignisse | `seg076.c` `g_dng_handlers[15]` | `dungeon_schritt()` |
| 7 | Dungeon-Eingang, Bildersatz | `seg075.c` `DNG_enter_dungeon()`, `seg028.c` `prepare_dungeon_area()` | Startfeld, Blick, Ebene, Bildersatz je Dungeon |
| 8 | Türen, Hebel, Gruben | `seg076.c` `DNG_door()`, `DNG_see_lever()`, `DNG_step()` (Spiegelrätsel) | `tuer_pruefen()`, `hebel()` |
| 9 | Truhen | `seg092.c` `g_dng_specialchest_index[]` | Truhentabelle je Dungeon |
| 10 | Gespräche | `seg030.c` `talk_switch()` (18 Daspota-Kämpfe, 7 Informantenfunktionen), Textplatzhalter in `do_talk()`; `seg025.c` `do_informer()` | `dialog_schritt()`, `dialog_text()`, Zuordnung Person zu Gespräch |
| 11 | Reise | `seg109.c` `g_travel_event_handlers[146]`; `seg094.c` (Querweg, Olvir und Treborn) | `reiseereignis()`, `reise_schritt()` |
| 12 | Seereise | `seg059`, `seg063`: Geisterschiff, Piraten, Krake | `seereise_ereignis()` |
| 13 | Kampfregie | 8 Kämpfe fest im Code: F064, F084, F099, F122, F126_08, F144, DTHO05, DFIN28 (`seg032`, `033`, `036`, `037`, `039`, `041`, `042`) | `kampf_beginn()`, `kampf_gegnerzug()`, `kampf_gegner_tot()`, `kampf_ende()` |
| 14 | Kampfeinleitung | `seg097.c` `GUI_print_fight_intro_msg()` | Teil von `kampf_beginn()` |
| 15 | Mitreisende | `seg095.c` Treffpunkte, Abschied; `seg036.c` Fluchtregeln; `seg103.c` Harika beim Feilschen | Tabelle je Person, `npc_treffen()`, `npc_abschied()` |
| 16 | Handlungsgegenstände | `seg107.c` Schuldbuch, Orkdokument, Beutel; `seg105.c` Opfergaben beim Wegwerfen | `gegenstand_benutzt()`, `gegenstand_abgelegt()` |
| 17 | Zeit | `seg002.c` `do_timers()`: Einhorn, Sphärenriss, Orkmist, Giftfalle, Droge, Questmonate | `zeit_5min()`, `zeit_stunde()`, `zeit_tag()`, `zeit_monat()` |
| 18 | Ende | `seg002.c`: Frist Oktober 17 Hal; `seg065.c` Endkampf, Hyggelik, Abspann | Frist und `spielende(grund)` |
| 19 | Karten | `seg025.c` Schatzkarte, `seg074.c` `get_maploc()` | Karte des Abenteuers, Beschriftung |
| 20 | Spielstand | `seg026.c` | Kennung und eigene Merker (Abschnitt 5) |

Punkt 13 ist der unscheinbarste und fehlte in der bisherigen Liste: Die Regie einzelner Kämpfe steht mitten im Kampfsystem.

## 5. Daten, Tabellen, Spielstand

**Archiv `SCHICK.DAT`** – „auslagern“ heißt hier zuordnen, nicht kopieren. Die Originaldaten gehören nicht uns und bleiben beim Spieler.

| Zum Abenteuer | Zum Basissystem | Beides: Grundbestand plus Ergänzung |
|---|---|---|
| Stadtkarten 26–77, Stadttexte 78–129, Gespräche 156–175, Dungeons 242–286, Reisekarte und Wege 5, 8–10, 206, Ortsbeschreibungen 19, Reisetexte 190–198, 237, Sondergebäude 210, 211, 238, 239, Endszenen 135, 136, 138–140, Mitreisende 225–231, Geschichte 288 | Oberfläche, Schriften, Helden- und Waffenfiguren, Symbole, Zauber- und Kampfeffekte, Geräusche 289–306, Regeltexte | Gegenstände 208, 220; Gegner 209, 218 samt Figuren; Kämpfe 205; Kampfplätze 200; Porträts 179; Wandbilder 181–189; Musik |

**Tabellen, die zum Abenteuer gehören:** Informanten, Heiler, Herbergen, Händler, Schmiede, Tavernen, Märkte (`g_*_descr_table`, `g_informer_tab`), Land- und Seewege mit Wegweisern und Häfen, Ortspositionen, Reiseereignisse (`g_tevents_tab`), Zufallsbegegnungen, Feiertage (Aventurien, also Basis mit Ersatzmöglichkeit).

**Feste Obergrenzen durch den Spielstand:** 52 Städte, 94 Händler, 88 Tavernen, 74 Herbergen, 50 Schmiede, 15 Informanten, 160 Gesprächszustände, 78 Gegnerarten, 15 Ereignisse je Reise. Innerhalb dieser Grenzen geht Neubelegen ohne Codeänderung.

**Merker:** Der Block von 5.952 Byte enthält mindestens 1.132 Byte reine Handlung (Dungeons 737, Daspota 232, Reiseereignisse 163). Vorschlag: Der Block bleibt unverändert, damit Originalspielstände ladbar bleiben. Kennung und eigene Merker eines neuen Abenteuers kommen in eine Begleitdatei.

## 6. Vorgeschlagene Bauweise

```
        Basissystem (C)  --ruft-->  struct abenteuer (Schnittstelle, 20 Punkte)
              ^                         |                        |
              |                 schicksalsklinge.c         abenteuer_skript.c
       Engine-Funktionen        vorhandene 31 Module       Interpreter + Paket (.dsax)
       (132, davon 40 wichtig)  Verhalten wie Original     neue Abenteuer ohne C
```

- **Schnittstelle:** eine Struktur aus Funktionszeigern und Tabellen. Leere Einträge bedeuten „Basisverhalten“.
- **Schicksalsklinge als erstes Modul:** Nur so lässt sich beweisen, dass die Schnittstelle vollständig ist, denn das Original muss unverändert spielbar bleiben.
- **Neue Abenteuer als Paket mit Skript:** Der Interpreter ist nur eine zweite Umsetzung derselben Schnittstelle. Die 40 meistgenutzten Engine-Funktionen sind zugleich der Befehlssatz.
- **Verworfen: Abenteuer als nachladbares WebAssembly-Modul (dlopen).** Es müsste 132 Funktionen und rund 100 globale Variablen binär stabil halten, und das Zusammenspiel mit Asyncify ist ungeprüft. Für Autoren brächte es C statt lesbarer Skripte.
- **Beweis der Trennung:** Das Basissystem muss ohne die 31 Module linken, mit einem leeren Abenteuer.

## 7. Fünf Schritte

| Schritt | Inhalt | Fertig, wenn |
|---|---|---|
| 1. Trennen | Vergleichstests, dann Schnittstelle: Der C-Code der Schicksalsklinge kommt dahinter (alle Punkte aus Abschnitt 4) | Tests unverändert, Zähler von `kopplung.py` auf 0, leeres Abenteuer linkt |
| 2. Skriptsprache | eigene kleine Sprache, Probe am Original: Wolfshöhle (`seg080.c`) | C- und Skriptfassung liefern in allen Testfällen dasselbe |
| 3. Eigenes Abenteuer | Wüstengrab nur aus Daten und Skript, Paket mit Dateivorrang | ohne C-Änderung ladbar und durchspielbar |
| 4. Schicksalsklinge umstellen | übrige Dungeons, dann Gespräche und Sondergebäude, zuletzt Reiseereignisse | je Teil: gleiche Testergebnisse; nicht Umgestelltes läuft weiter in C |
| 5. Ziel | Basissystem ohne Abenteuercode, Schicksalsklinge wird geladen wie jedes andere Abenteuer | unsere Fassung baut ohne die 31 Abenteuermodule |

- Der C-Code in `Quelle/` bleibt erhalten, der Upstream braucht ihn für den bytegleichen Nachbau. Er fällt nur aus unserer Fassung heraus.
- Originaltexte und -grafiken kommen immer aus den Spieldateien des Spielers. Ein Skript verweist nur auf ihre Nummern.
- Geprüft wird jeder Schritt mit [test/](../test/README.md): gleiche Eingaben, gleiches Ergebnis vor und nach dem Umbau.

### Haken statt Umbau

Seit dem 27.12.2026. Ziel: so wenig Unterschied zum Hauptprojekt wie möglich, damit der Skriptteil dort einmal hineinpasst. **Ersetzt den Stand aus Schritt 5**, der weiter unten beschrieben ist.

- **Der Originalcode bleibt überall stehen.** Davor steht je Stelle eine Zeile aus `Quelle/haken.h`, etwa `SKRIPT_STATT(g_abenteuer.weg_abzweig())`. Sie fragt beim Spielen, ob ein Skript läuft (`g_skript_da`).
- **Umschalten beim Start:** ohne Angabe das Original in C, mit `--skript` die Schicksalsklinge als Skript, mit `--abenteuer ORDNER` ein anderes Abenteuer. Dasselbe geht im Startmenü des Originals über „Sonderoptionen“ → „Skript-Modus“ (`Nativ/abenteuer/menue.c`, ein Haken in `main()`). Lässt sich ein Abenteuer nicht laden, meldet es das Spiel, und das Original bleibt, wie es war. Erweiterung und Webseite übergeben immer `--abenteuer`, dort läuft also weiter das Skript.
- **Unsere Kopien des Originalcodes sind weg** (`schicksalsklinge.c`, `sk_*.c`, `module.py`, `--mit-c`). Korrekturen des Hauptprojekts wirken damit in der C-Fassung sofort. Im Skript müssen sie weiter nachgezogen werden.
- **Längerer Code** steht in `Nativ/abenteuer/haken.c`.

| Unterschied zum Hauptprojekt in `Quelle/` | vorher | jetzt |
|---|---|---|
| Dateien | 48 | 43 und `haken.h` |
| neue Zeilen | 1.190 | rund 200, dazu 60 in `haken.h` |
| ersetzte Zeilen | 13 | 76 |

| Makro | Bedeutung |
|---|---|
| `SKRIPT_WERT(neu) alt` | anderer Wert, auch in Bedingungen |
| `SKRIPT_STATT(x)` | statt der nächsten Anweisung |
| `SKRIPT_DAFUER(x)` | statt des Rests der Funktion |
| `SKRIPT_DAZU(x)` | zusätzlich |
| `NATIV(x)`, `NATIV_WERT(x)` | in beiden Fassungen, nur nicht unter DOS |

Geprüft: Skript gegen C in allen Fällen gleich (`pruefe.mjs --gegen spiel`), alle Abenteuer gelöst, Rauchtest beider Fassungen im Browser in PC- und Handygröße, Start unter Windows. `haken_pruefen.py` vergleicht, was Borland sieht: gleich, in fünf Dateien bis auf zusätzliche Klammern. Seit 28.12.2026 auch unter Linux in allen drei Stufen gebaut und bis in ein Abenteuer bedient. Ungeprüft: Borland-Bau.

**Dabei gelernt:** `init_game_state()` lässt zwischen Ort und Uhrzeit Zeit vergehen. Setzt ein Haken die Uhrzeit zu früh, läuft ein ganzer Tag ab und Fristen lösen aus.

### Stand

| Schritt | Stand |
|---|---|
| 1 | **fertig** (14.12.2026): Schnittstelle in `Nativ/abenteuer/`, `kopplung.py` damals überall 0, leeres Abenteuer linkt ohne die 31 Module |
| 2 | **fertig** (14.12.2026): [Skriptsprache](dsa-script/sprache.md), Wolfshöhle als Skript. Gleich der C-Fassung in 115 Feldern und 3 Truhen mit je 200 Zufallsfolgen, dabei lief jede Skriptzeile |
| 3 | **fertig** (14.12.2026): [Wüstengrab](../abenteuer/sonnenkoenig/) nur aus Daten und Skript, siehe [abenteuer-bauen.md](dsa-script/abenteuer-bauen.md). Automatisch vom Start bis zum Ende gespielt, mit zweimal Speichern und Laden. Im Browser geprüft: Start, Einleitung, Laufen. Seine drei Kämpfe liefen je 60-mal mit Computerkampf, aber nicht als Teil des Lösungswegs |
| 4 | **fertig** (14.12.2026): Dungeons, Orte, Gespräche, Kneipen, Reise und Sonderfälle stehen in `abenteuer/schicksalsklinge/*.abt`, rund 7.800 Skriptzeilen. Siehe unten |
| 5 | **fertig** (14.12.2026): Standardbau ohne die 31 Module, `schicksalsklinge.c` und `sk_*.c` (Schalter `ABENTEUER_LADEN`). Die Schicksalsklinge liegt als Ordner daneben. Siehe unten |

#### Geprüft in Schritt 4

- Skript gegen C mit zusammen über einer Million Zufallslagen: keine Abweichung, die am Skript liegt.
- Übrig bleiben 11 Abweichungen in unsinnigen Lagen (`--wild`): `reise 64` mit mehr als 20 Beutestücken stürzt in beiden Fassungen ab. Zehn Kämpfe lesen im Basissystem hinter eine Tabelle oder werden als Endlosschleife abgebrochen. Nachgestellt: vier davon, drei geben auch ohne jeden Kampfpunkt im Skript ein anderes Ergebnis, der vierte ist eine Endlosschleife.
- Nie gelaufen: 119 Zeilen außerhalb der Dungeons und 142 in den Dungeons. Einige sind schon im Original unerreichbar (`tevent_unused_…`).
- Schatzkarte im Browser angesehen: Teile, Hinweise, Rückkehr ins Bild. Im Test ist sie nur eine Attrappe.
- Die Skripte bilden Stufe 2 ab (alle Fehlerkorrekturen).

Zwei Fehler des Originals behoben, weil sie fremden Speicher lasen: Zauberprobe ohne Ziel (`test_spell` in `seg098.c`) und ein fehlendes Fürwort im Einhorn-Gespräch.

#### Schritt 5: was sich geändert hat (überholt, siehe [Haken statt Umbau](#haken-statt-umbau))

| Bau | Abenteuercode | Schicksalsklinge |
|---|---|---|
| Stufe 2 (Standard) | keiner, Liste damals in `module.py` | Skripte aus `abenteuer/schicksalsklinge/` |
| Stufe 0 und 1 | C-Code des Originals | C-Code, weil die Skripte alle Korrekturen enthalten |
| Test `bauen.py --mit-c --ziel c` | C-Code | Vergleichsfassung für `pruefe.mjs --gegen c` |

- Spielbeginn, Wegweiser und Häfen stehen in `welt.abt`. Die Listen der Wege kommen aus der Spieldatei (`wege_original.c`).
- Fehlt der Ordner oder enthält er einen Fehler, beendet sich das Spiel mit einer Meldung statt mit leerer Welt zu starten.
- Ein Abenteuer ohne Titel, das die Schicksalsklinge nur abändert, braucht jetzt die Zeile `ergänzt "schicksalsklinge"`.
- Gefunden: Der Wolfshöhle fehlte im Skript der Eingang. Bisher sprang unbemerkt der C-Code ein.

Dabei fielen drei Fehler des Originals auf, behoben und beschrieben in [originalfehler.md](originalfehler.md).

Damals nicht geprüft: Windows-, Linux- und Borland-Bau. Windows läuft seit 16.12.2026. `CMakeLists.txt` und `bauen_port.py` sind angepasst, aber nur Dateiliste und Kopieren der Skripte ausprobiert. Stufe 0 und 1 sind seit Schritt 2 nicht neu geprüft.

### Schnittstelle (Schritt 1)

| Datei in `Nativ/abenteuer/` | Inhalt |
|---|---|
| `abenteuer.h` | alle Fragen des Basissystems an das Abenteuer, mit Bedeutung der Antworten |
| `abenteuer.c` | Grundverhalten (`abenteuer_leer`), gemeinsame Schalter |
| `haken.c` | längerer Code zu den Haken in `Quelle/`, sicheres Speichern |

Geprüft: 14.449 Testfälle auf Stufe 2 unverändert, bis auf die Korrektur unten. Stufe 0 gleich dem Stand davor in 23 von 25 Arten; `gespraech` und `kneipe` hängen dort in beiden Fassungen gleich und sind deshalb nicht vergleichbar. Browser: Rauchtest PC und Handy. Ungeprüft: Windows-, Linux- und Borland-Bau (kein Compiler auf dem Rechner).

Gewollte Änderung: Fragt man in Serske den Wirt nach Neuigkeiten, sucht das Original endlos nach zwei verschiedenen Gerüchten, die Ortsdatei hat aber keine. Wir brechen nach 200 Versuchen ab. Die vier anderen Orte ohne Gerüchte (21, 40, 51, 52) verhalten sich im Test gleich.

Noch im Basissystem, ohne feste Nummern und deshalb vom Zähler nicht erfasst: Endbilder (`seg065`), Tabellen aus der Spieldatei (Landwege, Ortslage, Informanten).

## 8. Rückgabe an den Upstream

- Der Branch enthält drei trennbare Teile: Absturzkorrektur, Browser-Fassung, Modularisierung. Für einen Pull Request jeweils eigene Commits herauslösen.
- `docs/`, `CLAUDE.md` und lokale Pfade gehören nicht in den Pull Request.
- Das Projekt hat Bytegleichheit als Ziel. Vor einem Pull Request beim Entwickler nachfragen, ob eine Modularisierung erwünscht ist.

## 9. Offen

Entschieden: eigene kleine Sprache, Befehle deutsch (Code und Doku sind deutsch).

1. Startgruppe neuer Abenteuer: fest, Generator oder beides?

## Andere Gegend statt Thorwal

Fertig seit 15.12.2026: Orte, Wege, Kreuzungen, Stadtpläne und eine eigene Landkarte gehen allein mit Dateien und Skript. Offen sind Seewege und eine Karte, die größer als der Bildschirm ist. Stand und Umsetzung: [welt.md](welt.md).
