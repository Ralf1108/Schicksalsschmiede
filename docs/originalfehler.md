# Fehler des Originals, hier gefunden

Das Hauptprojekt hat alle fünf am 22.12.2026 in Version 1.5t übernommen, unter denselben Nummern und auch für DOS. Seit dem Merge von 1.5w (27.12.2026) gilt hier seine Fassung. Neue Funde: nächste freie Nummer in dessen `BUGFIXES.md` und `FIX_nnnn` in `Quelle/s_fix.h`.

| Nr. | Stufe | Fehler | Stelle |
|---|---|---|---|
| 461 | wichtig | Zwei Helden mit demselben Startfeld: einer fehlt im Kampf, der Kampf kann endlos laufen | `FIG_init_heroes`, `seg039.c` |
| 462 | alles | Lindwurm beginnt mit negativer Lebensenergie | `fill_enemy_sheet`, `seg039.c` |
| 463 | wichtig | Kukrisdolch bei vollem Rucksack: Zugriff auf Inventarplatz -1 | `FIG_get_hero_weapon_attack_damage`, `seg041.c` |
| 464 | alles | Kräuterplatz am Hjaldorval kommt nie vor, auf Oberorken–Felsteyn steht ein zweites Mal der Monolith (71) | `tevent_071`, `seg112.c` |
| 465 | alles | „Der Kampf möge beginnen!“ vor dem Endkampf wird nie gezeigt | `tevent_144`, `seg116.c` |

## 461: Ein Held fehlt auf dem Kampffeld

**Ursache:** In `FIGHT.LST` haben in vier Kämpfen zwei Helden dasselbe Startfeld. `place_obj_on_cb` lehnt den zweiten ab, das Ergebnis prüft niemand. Er wird gezeichnet, steht aber nicht auf dem Feld.

| Kampf | Wo | Doppeltes Feld | Helden |
|---|---|---|---|
| 71 `F046_27` | Verfallene Herberge (5,14), zwei Zombies | 15,7 | 3. und 6. |
| 116 `F129_28` | Drachenhort (9,8), drei Zombies | 10,7 | 4. und 6. |
| 121 `F131_04` | Piratenhöhle (4,13), ein Pirat | 10,6 | 4. und 6. |
| 170 `DTHO56` | wird im Spiel nicht ausgelöst | 16,9 | 5. und 6. |

**Wirkung:** Der 6. Held kommt in diesem Kampf nie zum Zug und kann nicht angegriffen werden. Sind alle anderen tot oder bewusstlos, endet der Kampf nie.

**So prüfst du es:** Mit sechs Helden in der Piratenhöhle Feld (4,13) betreten. Ohne Korrektur ist der 6. Held nie an der Reihe.

**Behebung:** Ist das Startfeld belegt, nimmt der Held das nächste freie. Die Spieldaten bleiben unverändert. Alternative: die vier Felder in `FIGHT.LST` ändern.

## 462: Lindwurm mit -85 Lebensenergie

**Ursache:** `dice_template` liest den festen Teil der Würfelformel als Byte mit Vorzeichen. Beim Lindwurm steht dort 150 (0x96), daraus wird -106, nach der Kürzung auf 5/6 -85.

**Wirkung:** Er will sofort fliehen und fällt beim ersten Treffer. Erreicht ihn niemand, endet der Kampf nie. Betroffen sind die Kämpfe 146 (`DOBE22`) und 187 (`F080`). Für beide fand sich keine Stelle, die sie auslöst, der Fehler trifft also nur eigene Abenteuer.

**Behebung:** Negative Werte um 256 erhöhen. Er hat dann 125 LE. Dass 150 gemeint war, ist eine Vermutung aus dem Bytewert.

## 463: Kukrisdolch und voller Rucksack

**Ursache:** Nach einem Treffer mit Kukrisdolch oder Kukrismengbilar legt das Spiel eine normale Waffe in den Rucksack und nimmt sie in die Hand. Ist der Rucksack voll oder der Held überladen, gibt es keine, `inv_slot_of_item` liefert -1 und `move_item` arbeitet mit Platz -1. Im Quelltext stand dort schon „what if no free knapsack slot?“.

**Wirkung:** Das Spiel liest vor dem Inventar des Helden und kann dort auch schreiben. In der Browserfassung stürzt es ab, was unter DOS geschieht, ist nicht geprüft.

**So prüfst du es:** Rucksack füllen, mit dem Kukrisdolch treffen.

**Behebung:** Die Ersatzwaffe kommt dann direkt in die leere Hand.

## 464: Kräuterplatz am Hjaldorval

**Befund:** `tevent_unused_herb_swim` (`seg112.c`) ist ein fertiges Reiseereignis mit Texten in `FEATURE4.LTX` (29 bis 41) und eigenem Merker, aber niemand ruft es auf. Zugleich steht Ereignis 71, der Ork-Monolith am Thossel, zweimal in `g_tevents_tab`: auf Thoss–Liskor und auf Oberorken–Felsteyn, Meile 7, wo der Hjaldorval fließt.

**Vermutung:** Auf Oberorken–Felsteyn sollte der Kräuterplatz stehen. Dafür spricht: Im Quelltext liegt die Funktion genau zwischen Ereignis 71 und 72, und 72 folgt auf demselben Weg bei Meile 12. Belegt ist das nicht.

**Behebung:** `tevent_071` prüft den Weg und ruft auf Oberorken–Felsteyn den Kräuterplatz. Die Tabelle bleibt, denn der Port lädt sie aus der EXE. Im Skript prüft der allgemeine Block `bei reiseereignis` in `reise_allgemein.abt` mit `landweg()` den Weg und macht aus 71 die eigene Nummer 146 (`bei reiseereignis 146` in `reise_067_077.abt`, Texte aus `FEATURE4.LTX`). Das Basissystem kennt den Sonderfall nicht.

**Gefunden** hat es der Hinweis „die Funktion … wird nie aufgerufen“ von `abenteuer/pruefen.mjs`.

## 465: Satz vor dem Endkampf

**Befund:** `tevent_144_unused` (`seg116.c`) zeigt nur „<DER KAMPF MÖGE BEGINNEN!>“ (`FEATURE8.LTX` 16), niemand ruft es auf. Garzlokh gibt eine halbe Stunde zur Vorbereitung, danach fehlt der Satz.

**Behebung:** Aufruf direkt vor `final_intro()`, im Skript in `reise_130_144.abt` vor `abspann_einleitung`.

## Weitergabe als Pull Request

Am 14. und 15.12.2026 beim Hauptprojekt angelegt, alle in 1.5t übernommen.

| Fehler | Pull Request |
|---|---|
| 461 | https://github.com/MeowMuhMuhCow/schicksalsklinge/pull/6 |
| 462 | https://github.com/MeowMuhMuhCow/schicksalsklinge/pull/7 |
| 463 | https://github.com/MeowMuhMuhCow/schicksalsklinge/pull/8 |
| 464, 465 | https://github.com/MeowMuhMuhCow/schicksalsklinge/pull/10 (am 15.12.2026) |
| Bildschirm zu klein (Port) | https://github.com/MeowMuhMuhCow/schicksalsklinge/pull/9 (am 15.12.2026) |

In jedem PR steht ein Testpatch (`DSA_TESTKAMPF`, `DSA_TESTKUKRIS`), mit dem sich der Fehler im nativen Port zeigen lässt.

Drei eigene Branches, jeder direkt von `main` und nur mit einer Korrektur: `fix-461-startfeld`, `fix-462-lindwurm-le`, `fix-463-kukrisdolch`. Sie ändern in `s_fix.h` dieselbe Stelle, nach dem ersten Merge müssen die übrigen angepasst werden. Werkzeug: GitHub CLI (`gh`), einmal `gh auth login`.

## Stand der Prüfung

Automatisch, ohne Bild und Ton, nativer Port auf Stufe 2:

- Alle 257 Kämpfe in je 40 extremen Zufallslagen: vorher 2 endlos und 8 Abstürze, jetzt keiner.
- Alle 257 Kämpfe in je 12 Lagen: jeder Held und jeder Gegner der ersten Runde steht auf dem Feld. Versetzt wird nur in den vier genannten Kämpfen, immer um ein Feld.
- Jede Korrektur behebt allein ihren Fehler, ohne sie tritt er wieder auf (Kämpfe 121, 146 und 99, Saaten 100027, 100027, 100022 mit `--wild`).
- In der Referenz ändern sich genau sechs Kämpfe: 71, 116, 121, 146, 170 und 187.

Laut Hauptprojekt hat noch niemand die Korrekturen von Hand im Spiel getestet.

## Schon länger behoben, ohne eigene Nummer

Nur im nativen Port, hinter `#if !defined(__BORLANDC__)` oder `NATIV` aus `haken.h`:

- **Zauberprobe ohne Ziel:** `test_spell` in `seg098.c` las vor dem ersten Helden.
- **Gerüchte in Serske:** Der Wirt sucht endlos nach zwei verschiedenen Gerüchten, die Ortsdatei hat keine. Abbruch nach 200 Versuchen.
- **Einhorn-Gespräch:** Im Text fehlte das dritte Fürwort, das Spiel las fremden Speicher (`seg030.c`).
- **Tod großer Gegner:** Aufruf über einen fremden Funktionstyp in `seg032.c`, nur im Browser ein Absturz.
- **Bildschirm zu klein (Port):** Kampftexte in Zeile 194 (`fight_printer` in `seg005.c`, Zaubername in `seg042.c`) sind 7 Pixel hoch und reichen bis Zeile 200. Unter DOS liegt dort der Rest des 64-KB-Segments, im Port endete `g_vga_memstart` nach 64000 Bytes, die Zeile überschrieb den nächsten Speicherblock. Jetzt 64 KB. Als PR: https://github.com/MeowMuhMuhCow/schicksalsklinge/pull/9
