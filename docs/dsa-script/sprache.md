# Die Sprache

Ein Abenteuer besteht aus Textdateien mit der Endung `.abt` (UTF-8). Es beginnt immer in `start.abt`. Weitere Dateien lädt `start.abt` mit `lade "name"`. Fehler meldet das Spiel mit Datei und Zeile. Alle Befehle und Merker: [befehle.md](befehle.md). Alle Stellen, an denen das Spiel das Skript fragt: [ereignisse.md](ereignisse.md). Vollständiges Beispiel: [start.abt](../../abenteuer/sonnenkoenig/start.abt) des Wüstengrabs.

```
dsa_script 0.9
abenteuer "Der Silberhelm"

merker helm_weg

bei neues_spiel
  dungeon_betreten grab

dungeon grab "grab"                   # Karte in orte/grab.json
  eingang 0,7,14, nord
  stelle 0,5,11                       # Ebene, x, y: jedes Mal, wenn die Gruppe das Feld betritt. Hat der Dungeon nur eine Ebene, reicht x, y: stelle 5,11
    wenn nicht helm_weg und janein("Im Staub liegt ein Helm. Mitnehmen?")
      helm_weg = gib(gegenstände.silberhelm)
  stelle 0,7,9 einmal                 # nur beim ersten Mal, das Spiel merkt es sich
    ausgabe "Es riecht nach Harz."
```

## Regeln

- Blöcke entstehen durch Einrücken mit Leerzeichen, wie in Python. `#` beginnt einen Kommentar.
- Werte sind ganze Zahlen oder Texte. Ein Held ist eine Zahl: sein Platz 0 bis 6, -1 = keiner. Als Bedingung gilt alles außer 0 als wahr. `wahr` ist 1, `falsch` ist 0: `tür_offen = wahr`.
- Namen schreibt man mit Umlauten: `gegenstände.knüppel`, `rätsel_gelöst`. Das Spiel liest `ae`, `oe`, `ue`, `ss` als dasselbe, `gegenstaende.knueppel` meint also denselben Namen. Diese Anleitung, der Editor und die Meldungen der Prüfung schreiben Umlaute.
- Texte stehen in `"..."`, `\n` trennt Zeilen. Wörtliche Rede steht in `„...“`. Die Schrift kennt nur Großbuchstaben, das Spiel wandelt beim Laden um. Höchstens 420 Zeichen. Möglich sind Zeichen, die das Spiel kennt, also auch Umlaute.
- Texte verbindet `+`, auch mit Zahlen: `ausgabe "Hallo " + name(held) + ", ihr habt noch " + tage + " Tage."`. Gerechnet wird von links nach rechts, Rechnungen darum in Klammern: `"Summe: " + (a + b)`.
- Texte vergleichen `=` und `!=`, groß und klein zählt dabei nicht: `wenn eingabe_text() = "Rabe"`. Soll auch das stimmen: `exakt_gleich(a, b)`. Was der Spieler eintippt und Namen von Helden liefert das Spiel immer in Großbuchstaben, dort passt nur `=`. `<` und Rechnen gehen mit Texten nicht.
- `format` setzt Werte in einen fertigen Satz: `ausgabe format("%s hat %d Dukaten.", name(held), 5)`. `%s` nimmt einen Text, `%d` eine Zahl. Das ist besser, wenn das Abenteuer übersetzt werden soll, denn der ganze Satz steht dann in `texte_de.json`.
- `2W6` würfelt. `=` vergleicht in Bedingungen, am Zeilenanfang setzt es.
- Steht ein Befehl allein in der Zeile, sind die Klammern freiwillig: `schaden held, 2` und `schaden(held, 2)` tun dasselbe. Wird sein Ergebnis gebraucht, müssen sie sein: `wenn nimm_held(held, gegenstände.seil)`.
- Eine Zahl beginnt nicht mit 0, also `7` statt `07`.
- Feste Namen des Spiels stehen in Gruppen, und die Gruppe steht in der Mehrzahl: `talente.klettern`, `gegenstände.seil`, `gesichter.ritter`. So heißt der Befehl `gesicht` nie wie die Gruppe. Bei `zauber` und `monster` sind Einzahl und Mehrzahl gleich. Alle Gruppen: [namen.md](namen.md). Die alte Einzahl (`talent.klettern`, bis 15.12.2026) meldet der Übersetzer mit dem neuen Namen.

## Außerhalb von Blöcken

| Zeile | Bedeutung |
|---|---|
| `dsa_script 0.9` | **Pflicht**: mit welcher Fassung der Sprache das Abenteuer arbeitet, siehe [versionen.md](versionen.md) |
| `abenteuer "Titel"` | **Pflicht** für ein neues Abenteuer |
| `kürzel al_anfa` | Kürzel des Abenteuers, nur Kleinbuchstaben, Ziffern und `_`. Ohne die Zeile kommt es aus dem Titel: „Die Mühle am Schwarzbach“ wird `die_muehle_am_schwarzbach`. Siehe [Gegenstände über Abenteuer hinweg](gegenstaende-figuren.md#gegenstände-über-abenteuer-hinweg) |
| `version 2` | Version des Abenteuers, ohne die Zeile 1. Siehe [Neue Version](spielstaende.md) |
| `stufe 3` | Das Abenteuer ist für Helden ab Stufe 3, ohne die Zeile 1. Höchstens 20. Zu schwache Helden nennt das Spiel beim Start, gespielt werden kann trotzdem. Siehe [Helden mitbringen](gegenstaende-figuren.md#helden-mitbringen) |
| `umstellung 2` | Block: bringt Spielstände der Version 1 auf Version 2 |
| `lade "thorwal"` | lädt `skripte/thorwal.abt`, nur in `start.abt` |
| `beginn ort, x, y, blick` | Anfang eines neuen Spiels auf einer Straße. Statt `x, y` geht auch ein [Feld mit Namen](#felder-mit-namen) |
| `beginn ort, x, y, blick, stunde, wochentag, tag, monat, jahr` | dazu die Zeit. Ohne sie 8 Uhr am ersten Tag des Originals |
| `merker harun`, `merker preis = 5`, `merker tür[4] = 1, 2` | eigener Merker: eine Zahl oder ein Text (`merker losung = "Rabe"`), steht im Spielstand und ist nach dem Laden wieder da. Alles, was die Geschichte sich merken muss. Umbenennen braucht eine [Umstellung](spielstaende.md) |
| `variable tür = 0`, `variable liste[4] = 1, 2` | wird **nicht** gespeichert: Nach dem Laden eines Spielstands oder einem Neustart beginnt sie wieder mit ihrem Anfangswert. Für Tabellen und Zwischenstände einer Sitzung. Darf auch Text sein |
| `zahl preis = 20` | feste Zahl. Für Dinge des Spiels gibt es `nenne` |
| `nenne mein_oger = monster.oger` | eigener Name für ein Ding des Spiels: Monster, Zauber, Talent, Gegenstand, Bild … Steht überall, wo der Name des Spiels stehen kann, mit derselben Hilfe und Prüfung |
| `merker tageszeit = uhr` | kürzerer oder eigener Name für einen Merker des Spiels |
| `inhalt kiste = gegenstände.seil, gegenstände.heiltrank` | Inhalt einer Truhe, auch mit eigenen Gegenständen |
| `gegenstand feuerauge "Feuerauge"` | Block: eigener Gegenstand, siehe [Eigene Gegenstände](gegenstaende-figuren.md#eigene-gegenstände) |
| `kennt al_anfa.feuerauge "Feuerauge"` | Block: Gegenstand eines anderen Abenteuers, siehe [Gegenstände über Abenteuer hinweg](gegenstaende-figuren.md#gegenstände-über-abenteuer-hinweg) |
| `begleiter pokallos "Pokallos"` | Block: eigener Begleiter, siehe [Eigene Begleiter](gegenstaende-figuren.md#eigene-begleiter) |
| `monster gubbruz "Ogerfürst"` | Block: eigenes Monster, siehe [Eigene Monster](gegenstaende-figuren.md#eigene-monster) |
| `funktion name(a, b)` | Block: eigener Befehl, Ergebnis mit `zurück` |
| `ort`, `kreuzung`, `weg` | Blöcke der eigenen Welt, siehe [welt.md](welt.md). Im `ort` dazu `häuser`: welcher Bildersatz gerade gilt, siehe [bilder.md](bilder.md#bildersatz-einer-stadt) |
| `dungeon grab "grab"` | Block: eigener Dungeon mit Namen und Karte, siehe unten |
| `bei ereignis [nummer] [(angaben)]` | Block: jede andere Stelle, an der das Spiel das Abenteuer fragt |

`nutzt`, `abenteuer`, `kürzel`, `version`, `stufe`, `ergänzt` und `lade` stehen nur in `start.abt` und gelten für alle Dateien. `dsa_script` muss dort stehen. Weitere Dateien dürfen die Zeile wiederholen, dann muss die Fassung gleich sein.

Die Reihenfolge ist egal, auch über Dateien hinweg.

## Dungeon

| Zeile im Block `dungeon` | Bedeutung |
|---|---|
| `eingang ebene,x,y, blick` | **Pflicht.** Hier steht die Gruppe nach `dungeon_betreten`. Wie überall in dieser Tabelle: bei nur einer Ebene reicht `x,y` (`eingang 8,9, nord`), und statt der Zahlen geht ein [Feld mit Namen](#felder-mit-namen) |
| `stelle ebene,x,y` | Block: beim Betreten des Felds, jedes Mal |
| `stelle ebene,x,y einmal` | Block: nur beim ersten Mal |
| `ausgang ebene,x,y` | wer das Feld betritt, verlässt den Dungeon und steht wieder dort, wo er ihn betrat. Nicht nötig, wenn das Feld in der Karte schon `"art": "ausgang"` hat ([daten.md](daten.md#felder-mit-namen)) |
| `truhe ebene,x,y` | Block, siehe [Truhen](#truhen) |
| `kampftext (kampf)` | Block: vor jedem Kampf in diesem Dungeon. Welcher es ist: `wenn kampf = kämpfe.spinnenmutter` ([Namen der Kämpfe](daten.md#kämpfe)) |
| `schritt` | Block: nach jedem Schritt, auf jedem Feld. Meist reicht `stelle` |
| `wände holz`, `marmor`, `stein` | Aussehen der Wände. Mit Ordner eigener PNG: `wände marmor ressourcen.wand`, siehe [Wandbilder](bilder-technik.md#wandbilder-der-dungeons) |
| `wände` als Block | welcher der drei Sätze gerade gilt, `zurück "marmor"`. Ohne `zurück` gilt die Zeile `wände`, sonst Stein. Das Spiel fragt bei jedem Schritt, ein Wechsel wirkt sofort |
| `abblenden` | Bild beim Betreten langsam aufblenden |

Treppen und Gruben verbinden benachbarte Ebenen. `springe feld(ebene, x, y), blick` stellt die Gruppe auf jedes Feld, auch auf eine ganz andere Ebene. So kann jeder Raum eine eigene Ebene haben, und das Skript entscheidet, wohin eine Tür führt. Mit dem Block `wände` sieht dann jede Ebene anders aus:

```
dungeon schloss "schloss"
  eingang zelle, nord
  wände stein
  wände
    wenn ebene = 1
      zurück "marmor"
```

## Felder mit Namen

Statt Feldnummern abzuzählen, gibt man dem Feld in der Karte unter `felder` einen Namen ([daten.md](daten.md#felder-mit-namen)) und benutzt ihn im Skript:

| Schreibweise | Wo |
|---|---|
| `stelle harun`, `eingang tor, nord`, `truhe kiste` | im Block des eigenen Dungeons oder Orts |
| `beginn dorf, platz, nord` | Feld des genannten Orts |
| `springe schatz, nord`, `kartenfeld_setze geheimwand, kartenarten.gang`, `kartenfeld(schatz)` | in Anweisungen im Block des eigenen Dungeons oder Orts, ohne den Namen davor |
| `versetze_stadt dorf, dorf.brunnen, nord` | Feld eines Orts statt x, y |
| `grab.harun` | überall, als Zahl: so viel wie `feld(0,3,7)`. In einem Ort so viel wie `x * 256 + y` |

`kartenfeld` und `kartenfeld_setze` gelten für die Ebene, auf der die Gruppe steht. Liegt das genannte Feld auf einer anderen, bricht das Ereignis mit einer Meldung ab.

## Ereignisse

Angaben und Ergebnis jedes Ereignisses stehen in [ereignisse.md](ereignisse.md). Steht eine Nummer dabei, gilt der Block nur dafür. Ohne Nummer gilt er für alle übrigen und bekommt die Nummer als erste Angabe.

Dasselbe Ereignis darf mehrere Blöcke haben, zum Beispiel `bei zeit_tag` in zwei Dateien. Sie laufen der Reihe nach. Erwartet das Spiel ein Ergebnis, gilt der erste Block, der etwas anderes liefert als „Ohne Block“. `stelle`, `truhe`, `gebäude`, `schritt` und `kampftext` gibt es je Platz nur einmal.

## In Blöcken

| Anweisung | Bedeutung |
|---|---|
| `wenn` … `sonst wenn` … `sonst` | Bedingung |
| `für jeden wer` | Schleife über alle lebenden Helden der Gruppe. Der Name ist frei wählbar |
| `wer.le`, `wer.ae`, `wer.typ`, `wer.talent[talente.klettern]` | Wert eines Helden: mit Punkt an dem Namen, der den Helden hält. Alle Werte: [befehle.md](befehle.md#werte-eines-helden) |
| `für i von 0 bis 6` | Schleife, beide Grenzen gehören dazu |
| `solange bedingung` | prüft vor jedem Durchlauf |
| `wiederhole` … `bis bedingung` | prüft nach jedem Durchlauf |
| `abbruch`, `weiter` | Schleife verlassen, nächster Durchlauf |
| `name = wert` | setzt einen Merker oder legt einen Wert an, der bis zum Ende des Blocks `stelle`, `funktion` usw. gilt, auch nach der Schleife oder dem `wenn`, in dem er entstand |
| `zurück wert` | beendet die Funktion oder den ganzen Block, auch mitten in einer Schleife. Ohne Wert ist das Ergebnis 0 |
| `bleibt_draußen` | nur im Block `gebäude`: beendet ihn, und die Gruppe geht nicht hinein, siehe [welt.md](welt.md) |
| `nichts` | tut nichts, für leere Blöcke |

Eine Probe ist ja oder nein: `wenn talentprobe(held, talente.klettern, 0)`, misslungen: `wenn nicht talentprobe(...)`. Ob es sogar ein Patzer war, sagt danach `war_patzer()`, am besten im `sonst`. Suchen dagegen nennen einen Helden, und 0 ist der erste, -1 keiner. Dort gehört der Vergleich dazu: `wenn besitzer(gegenstände.seil) >= 0`. Fehlt er, sagt es die Prüfung.

Rechnen: `+ - * / %`, Vergleiche `= != < > <= >=`, Verknüpfung `und oder nicht`. `(name := wert)` setzt mitten in einer Bedingung. `wahl(bedingung, dann, sonst)` wählt einen Wert, nur der passende Teil wird berechnet.

Vertippt man sich links vom `=`, entsteht ein neuer Wert, den niemand liest. Das Prüfwerkzeug meldet das als Hinweis. Einige Merker des Spiels lassen sich nur lesen, zum Beispiel `x`. Zum Ändern gibt es Befehle, die Meldung nennt sie.

## Geld, Zeit und Gruppe

Hier verrechnet man sich leicht, und keine Prüfung merkt es. Deshalb diese Befehle benutzen:

| Aufgabe | So |
|---|---|
| 15 Dukaten geben | `gib_geld dukaten(15)`. 1 Dukat = 10 Silber = 100 Heller, ohne `dukaten()` oder `silber()` zählt das Spiel in Hellern |
| 5 Silber verlangen | `wenn bezahle(silber(5))` … `sonst` zu wenig Geld |
| Gegenstand abgeben | `wenn nimm_gruppe(gegenstände.weinflasche)` … `sonst` niemand hat einen. Von einem bestimmten Helden: `nimm_held(held, gegenstände.weinflasche)`. Was er an einer Stelle trägt, egal was: `nimm_held held, plätze.kopf` ([alle Plätze](namen.md#plätze)) |
| Irgendein Held schafft es | `held = gruppenprobe(talente.sinnesschärfe, 0)`, dann `wenn held >= 0` |
| Jeder Held muss es schaffen | `für jeden held` und darin `wenn nicht talentprobe(held, talente.klettern, 2)` |
| Der Beste versucht es | `talentprobe(bester_held(talente.feilschen), talente.feilschen, 0)` |
| Nachts | `wenn stunde() >= 20 oder stunde() < 6` |
| Frist von 7 Tagen | beim Auftrag `auftrag_tag = heute()`, dann `bei zeit_tag` prüfen: `wenn auftrag_tag und heute() - auftrag_tag > 7` |
| Zeit vergeht | `zeit stunden(2)`, `zeit minuten(30)`, `zeit_bis stunden(8)`. Eine nackte Zahl meldet die Prüfung |
| Unterwegs umkehren | `umkehren` in der `stelle` eines Wegs |

## Truhen

```
dsa_script 0.9
abenteuer "Die Kiste"

inhalt kiste = gegenstände.seil, gegenstände.heiltrank

bei neues_spiel
  dungeon_betreten keller

dungeon keller "keller"
  eingang 0,3,14, nord
  truhe 1,6,1
    schloss 3
    öffnen dietrich
    falle gift
    inhalt kiste
    geld 500
```

Alle Angaben sind freiwillig: `schloss` (Erschwernis -100 bis 100 oder `schlüssel.*`), `ap`, `geld` in Hellern oder lesbarer `geld dukaten(2) + silber(5)`, auch gewürfelt (`geld dukaten(1W6) + 2W6`, bis zu 6 Würfe, gewürfelt wird beim Öffnen), `proviant`, `inhalt`. `öffnen` und `falle` nehmen ein fertiges Teil (Liste am Ende von [befehle.md](befehle.md)) oder einen eigenen Block. `beute` ist ein eigener Block statt `inhalt`.

### ohne_weg: kein Weg ist Absicht

Die Prüfung meldet einen Hinweis, wenn vom Eingang kein Weg zu einer `truhe` oder `stelle` führt, wenn vom Beginn kein Weg zu einem `ort` führt oder wenn es an einer `kreuzung` nicht weitergeht. Oft ist das ein Fehler. Manchmal entsteht der Weg aber erst im Spiel, etwa weil ein Hebel eine Wand öffnet oder das Skript die Gruppe mit `auf_karte` hinsetzt. Dann sagt `ohne_weg` im Block, dass es Absicht ist, und der Hinweis entfällt. Den Grund als Kommentar dahinter schreiben:

```
  truhe 1,1,5
    ohne_weg   # erreichbar, wenn der Hebel die Wand öffnet
    schloss 8

kreuzung zizirie namen.zizirie, 176, 168
  ohne_weg   # auf_karte setzt die Gruppe hierher
```

`ohne_weg` ändert am Spiel nichts. Führt doch ein Weg dorthin, meldet die Prüfung, dass `ohne_weg` unnötig ist. So bleibt keine veraltete Markierung stehen. Andere Stellen als diese vier sind ein Fehler.
