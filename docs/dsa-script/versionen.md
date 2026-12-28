# Fassungen der Schnittstelle

Hier geht es um die Sprache, also `dsa_script 0.9`. Die Version des einzelnen Abenteuers ist etwas anderes: [Neue Version, alte Spielstände](spielstaende.md).

Jedes Abenteuer sagt, womit es arbeitet:

```
dsa_script 0.9
```

Die Zeile muss in `start.abt` stehen und gilt für alle Dateien des Abenteuers. Andere Dateien dürfen sie wiederholen. Nennt eine davon eine andere Fassung, lädt das Spiel das Abenteuer nicht. Fehlt sie oder kennt das Spiel die Fassung nicht, lädt es das Abenteuer nicht und sagt warum.

## Heute: 0.9, eine Vorabfassung

Seit dem 17.12.2026 gibt es DSA Script zum Ausprobieren, mit der [Erweiterung für VS Code](https://github.com/Ralf1108/Schicksalsschmiede/releases). Festgeschrieben ist die Sprache noch nicht. Die Fassung heißt deshalb 0.9 und darf sich jederzeit ändern: Befehle, Namen und Dateiformate werden verbessert, ohne Rücksicht auf ältere Abenteuer. Es gibt keine alten Formen, die weiter gelten. Ändert sich etwas, werden alle Abenteuer im Repo mit umgestellt.

**Für dein Abenteuer heißt das:** Es läuft mit der Erweiterung, mit der du es geschrieben hast. Nach dem Einbau einer neuen kann die Prüfung Fehler melden. Was umzustellen ist, steht hier und im [CHANGELOG der Erweiterung](../../editor/vscode/CHANGELOG.md). Diese Anleitung beschreibt immer den neuesten Stand des Repos, er kann der veröffentlichten Erweiterung voraus sein.

## Was sich geändert hat

Die neueste Fassung zuerst.

### 0.9.5 (28.12.2026)

An der Sprache hat sich nichts geändert.

### 0.9.4 (28.12.2026)

An der Sprache ändert sich nichts. Eigene Abenteuer speichern jetzt wirklich im eigenen Ordner, vorhandene Stände ziehen beim nächsten Start um.

### 0.9.3 (24.12.2026)

Nichts umzustellen, an der Sprache hat sich nichts geändert.

### 0.9.2 (24.12.2026)

Nichts umzustellen. Die Prüfung meldet jetzt auch falsche Nummern bei `dungeon` (es gehen 1 bis 15), Felder neben der Karte und Würfel mit 0 Seiten.

### 0.9.1 (24.12.2026)

Nichts umzustellen. Neu: `stufe 3` in `start.abt`, für Helden ab dieser Stufe. Dazu [Helden mitbringen](gegenstaende-figuren.md#helden-mitbringen) aus der Schicksalsklinge und zurück.

### 0.9.0 (23.12.2026)

Umzustellen:

- `verbinde(a, b)` heißt `a + b`. `gleich(a, b)` heißt `a = b`, groß und klein zählt nicht. Genau vergleicht `exakt_gleich(a, b)`.
- `nimm` heißt `nimm_held` und nennt den Gegenstand statt einer Platznummer: `nimm_held(held, gegenstände.seil)`. Was auf einem bestimmten Platz liegt, nimmt `nimm_held(held, plätze.kopf)`. Der Platz muss mit seinem Namen dastehen. Steht er in einer Variable, nimm den Gegenstand dort: `nimm_held(held, held.gepäck[i])`. Sonst hielte das Spiel die Nummer des Platzes für einen Gegenstand, das meldet die Prüfung.
- Proben liefern 1 oder 0 statt eines Werts: `wenn talentprobe(...)`. `> 0` und `<= 0` gelten weiter, statt -99 fragt man nach der Probe `war_patzer()`.
- Fehler statt stillem Falschlauf: Suchen und Fragen ohne Vergleich als Bedingung (`wenn besitzer(...)` statt `>= 0`), `zeit 5` und `zeit_bis 8` ohne `stunden()` oder `minuten()`, `dialog` ohne `mit_gesicht` oder `ohne_gesicht`, Text statt Zahl und umgekehrt.

Neu dazu: Texte im `merker`, Kämpfe mit `"name"` (`kämpfe.name`), `gebäude "Name" einmal`, in der Truhe `geld dukaten(1W6) + silber(5)`.

### 0.8.0 (20.12.2026)

Umzustellen: `"haus": 1` bis `4` am Gebäude heißt `"aussehen": "aussehen.steinhaus"` (`blockhaus`, `fachwerk`, `ziegeldach`). Neu dazu: eigene Gebäudearten in `allgemein/gebaeudearten.json` mit eigenen Bildern in `bilder/gebaeude/` ([daten.md](daten.md#gebäudearten-und-aussehen)).

### 0.7.0 (18.12.2026)

Umzustellen: in `tests.json` heißt `"pruefe"` jetzt `"prüfe"`. `kampf()` vergleicht man mit `kampfausgang.gewonnen`, `.verloren` oder `.geflohen`, nicht mehr mit 0, 1 und 2. Im Block `gebäude` heißt `zurück 1` jetzt `bleibt_draußen`. `bilder` heißt im Dungeon `wände`, im Ort und im Stadtplan `häuser`. Werte eines Helden hängen am Namen, der ihn hält: `wer.le` statt `held.le[wer]`, `wer.talent[talente.klettern]` statt `held.talent[wer, talente.klettern]`. Gegner und Beute in Karten und `kaempfe.json` heißen wie im Skript: `"monster.oger"`, `"gegenstände.heiltrank"`.

Neu, nichts umzustellen: Im Skript reicht bei einem Dungeon mit nur einer Ebene `x,y` (`stelle 8,7`, `eingang 8,9, nord`). Felder mit Namen gehen auch bei `kartenfeld`, `kartenfeld_setze`, `versetze_stadt` und in `loesung.json` und `tests.json` (`"geh": "spinnen"`). In der Truhe geht `geld dukaten(2)` und `geld silber(25)`. Ein Kampf im Dungeon braucht `flucht` und `fluchtblick` nicht mehr: ohne Angabe flieht die Gruppe auf das Feld, von dem sie kam. Feste Namen stehen überall mit Umlauten (`gegenstände.knüppel`, `talente.sinnesschärfe`), auch in den Meldungen der Prüfung, die alte Schreibweise gilt weiter.

### 0.6.5 (17.12.2026)

Umzustellen: **weitere Skripte in `skripte/`.** Oben liegt nur noch `start.abt`, alle anderen `.abt`-Dateien kommen nach `skripte/`. `lade "name"` bleibt, wie es ist. **`andere/test.json` heißt `andere/tests.json`**, darin stehen ja mehrere Tests.
Ebenso: **`zahl` nur noch für Zahlen**, für Namen des Spiels `nenne`: `nenne mein_oger = monster.oger`. **`marken` in den Karten heißt `felder`**, die Art darin `art` statt `feld`: `"k": {"name": "kiste", "art": "truhe"}`. Links darf jetzt auch die Lage stehen, `"5,2": "spinnen"` (bei mehreren Ebenen `"0,5,2"`), ohne Buchstaben im Plan.

### 0.6.4 (17.12.2026)

Umzustellen:

- **Feste Ordner:** Karten nach `orte/`, `texte_*.json`, `namen.json`, `ressourcen.json` und `kaempfe.json` nach `allgemein/`, `loesung.json` und `test.json` nach `andere/`, `versionen.json` und `nutzung.json` nach `meta/`. Die `.abt`-Dateien bleiben oben.
- **`"feld"` einer Marke als Wort:** `gang`, `tür`, `säule`, `truhe`, `geheimwand`, `treppe_hinab`, `treppe_hinauf` statt `.`, `D`, `B`, `C`, `G`, `v`, `^`.
- **`genus` statt `artikel`:** `genus männlich`, `weiblich` oder `sächlich` statt `artikel der`, `die`, `das`.

Neu darin: `beute` bei Monstern, `kann_zaubern(held)`, `gehört_zur_gruppe(held, gruppe)`, in Tests `"ab"` und `"kampf": "ausspielen"`.

### Davor (17.12.2026)

Sechs Ortsbilder heißen jetzt nach dem, was sie zeigen: `bilder.heiler` → `bilder.herberge`, `bilder.feilscher` → `bilder.heiler`, `bilder.wirt` → `bilder.hausbewohner`, `bilder.boronstempel` → `bilder.altar_des_namenlosen`, `bilder.schlägerei` → `bilder.orkangriff`, `bilder.löwe_geflügelt` → `bilder.greif`. Die Nummern sind gleich geblieben.

Neu: `ohne_weg` in `truhe`, `stelle`, `ort` und `kreuzung` sagt der Prüfung, dass kein Weg dorthin Absicht ist ([sprache.md](sprache.md#ohne_weg-kein-weg-ist-absicht)).

Bilder einer Stadt liegen als PNG im Unterordner (`HOUSE1_00.png` …), Dateien des Spiels (`.NVF`) im Abenteuer liest das Spiel nicht mehr. Umstellen: `python abenteuer/stadtbilder.py auspacken <Ordner> <Ordner mit den NVF-Dateien>`, danach die NVF-Dateien löschen.

## Nachschlagen

Was es heute gibt, steht in [befehle.md](befehle.md), [namen.md](namen.md), [ereignisse.md](ereignisse.md) und [sprache.md](sprache.md).

## Ab 1.0: was dann zugesagt ist

Erst mit der Freigabe von 1.0 wird die Schnittstelle festgeschrieben, in `Nativ/abenteuer/schnittstelle_1.0.txt` (`python Nativ/tools/skript_tabellen.py --festschreiben 1.0`). Ab dann gilt:

| Änderung | Neue Fassung | Alte Abenteuer |
|---|---|---|
| neuer Befehl, Merker oder neues Ereignis | 1.1 | laufen unverändert. Sie sehen das Neue nicht, deshalb stören auch gleiche eigene Namen nicht |
| neuer fester Name (`gegenstände.…`) | keine | laufen unverändert |
| Befehl fällt weg, heißt anders, braucht andere Angaben oder tut etwas anderes | 2.0 | laufen unverändert, solange das Spiel 1.x noch anbietet |
| Fehler behoben | keine | verhalten sich richtig statt falsch |

In `Nativ/abenteuer/befehle.txt` steht Neues dann mit `@1.1`, Ersetztes mit `@1.0-1.4`. Der Mechanismus ist schon da und wird in `pruefe.mjs --sprache` mit gedachten Fassungen 1.0 und 2.0 geprüft.

Feste Felder wie `feld(1, 3, 4)` rechnet die Übersetzung gleich aus. Darum weiß die Prüfung, wohin ein `springe` führt, und meldet die Felder dort nicht als unerreichbar.
