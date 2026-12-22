# Befehle und Merker

Erzeugt von `Nativ/tools/skript_tabellen.py` aus `Nativ/abenteuer/befehle.txt`, nicht von Hand ändern. `ä` und `ae`, `ö` und `oe`, `ü` und `ue`, `ß` und `ss` sind in Namen gleich.

Alles hier gehört zur öffentlichen Schnittstelle, siehe [versionen.md](versionen.md). Einführung: [sprache.md](sprache.md), feste Namen wie `gegenstände.seil`: [namen.md](namen.md).

## Text und Fragen

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `entfällt(name)` |  | nur in umstellung: diesen Namen aus der alten Version braucht das Abenteuer nicht mehr, die Prüfung meldet seinen Verlust nicht |
| `alter_wert(name [, platz])` | Zahl | nur in umstellung: Wert eines Merkers im alten Spielstand, auch wenn es ihn nicht mehr gibt, sonst 0 |
| `format(vorlage, werte ...)` | Text | setzt Werte der Reihe nach in %s und %d ein |
| `eingabe_text()` | Text | der zuletzt eingetippte Text, immer in Großbuchstaben. Vergleichen: eingabe_text() = "Rabe", groß und klein zählt dabei nicht |
| `exakt_gleich(a, b)` | Zahl | 1 = beide Texte sind genau gleich, auch groß und klein. Sonst reicht = |
| `ausgabe(text)` |  | zeigt einen Text im Fenster und wartet auf eine Taste |
| `janein(frage)` | Zahl | Frage mit Ja und Nein, 1 = ja |
| `eingabe(frage, stellen)` | Zahl | der Spieler tippt eine Zahl oder einen Text mit höchstens so vielen Stellen. Den Text liefert danach eingabe_text(), -1 = abgebrochen |
| `frage(frage, antworten ...)` | Zahl | Auswahl, Ergebnis ab 1, -1 = abgebrochen |
| `frage_pflicht(frage, antworten ...)` | Zahl | wie frage, fragt aber, bis eine Antwort kommt |
| `gesicht(gesicht)` |  | lädt ein Porträt für den nächsten Dialog, gesichter.* |
| `dialog(porträt, name, text, antworten ...)` | Zahl | Gespräch mit Porträt und Antworten, ohne Antworten nur Text. porträt = mit_gesicht oder ohne_gesicht |
| `dialog_pflicht(porträt, name, text, antworten ...)` | Zahl | wie dialog, fragt aber, bis eine Antwort kommt |
| `dialog_kurz(gesicht, text)` |  | ein Satz mit Porträt ohne Antworten |
| `fürwort(geschlecht, fall)` | Text | ER, SIE, IHN ... |
| `sprache(sprache)` |  | wählt die Sprache der Texte aus texte_<sprache>.json, zum Beispiel "en". Was dort fehlt, bleibt deutsch |
| `sprache_jetzt()` | Text | Kürzel der gewählten Sprache, zum Beispiel de |
| `gesicht_von(held)` |  | nimmt das Porträt eines Helden für den nächsten Dialog |

## Bild und Ton

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `bild(bild)` |  | zeigt ein großes Bild des Spiels, bis bild_ende. bilder.* |
| `bild_ende()` |  | beendet das große Bild |
| `klang(klang)` |  | spielt ein Geräusch, klänge.* |
| `rastplatz(rastplatz)` |  | die Gruppe schlägt ein Lager auf, wie im Lager-Menü: rastplätze.einfach, rastplätze.jagd (Vorräte auffüllen um 3 leichter) oder rastplätze.kräuter (Kräuter suchen um 3 leichter). Gedacht für eine stelle am Weg |
| `musik(musikstück)` |  | wechselt die Musik, musikstücke.*. Betritt die Gruppe danach ein Haus, eine Stadt, einen Dungeon oder einen Kampf, wählt das Spiel wieder selbst |
| `warte(bilder)` |  | wartet so viele Bilder lang oder bis eine Taste kommt |

## Zufall und Proben

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `zufall(hoch)` | Zahl | 1 bis hoch |
| `zufall_von(niedrig, hoch)` | Zahl | niedrig bis hoch |
| `würfle(anzahl, seiten)` | Zahl | Summe mehrerer Würfel, kurz 2W6 |
| `talentprobe(held, talent, erschwernis)` | Zahl | würfelt eine Probe auf ein Talent. 1 = gelungen, 0 = misslungen, als Bedingung reicht sie allein: wenn talentprobe(...). Erschwernis 0 = normal, darüber schwerer, darunter leichter |
| `eigenschaftsprobe(held, eigenschaft, erschwernis)` | Zahl | würfelt eine Probe auf eine Eigenschaft. 1 = gelungen, 0 = misslungen |
| `zauberprobe(held, zauber, erschwernis)` | Zahl | würfelt eine Probe auf einen Zauber. 1 = gelungen, 0 = misslungen |
| `gruppenprobe(talent, erschwernis)` | Held | die Helden der Gruppe versuchen es der Reihe nach. Ergebnis: der erste, dem es gelingt, -1 = keinem |
| `gruppenprobe_eigenschaft(eigenschaft, erschwernis)` | Held | wie gruppenprobe mit einer Eigenschaft |
| `war_patzer()` | Zahl | 1 = die letzte Probe war ein Patzer, sonst 0. Gleich nach der Probe fragen, am besten im sonst. Nach einer Gruppenprobe: einem der Helden, die es versucht haben, ist ein Patzer passiert. Patzer: eine 20, bei Talenten und Zaubern mit drei Würfeln zwei Zwanzigen |
| `zauberkosten(zauber, halb)` | Zahl | Astralpunkte |

## Helden

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `erster_held()` | Held | erster handlungsfähiger Held |
| `bester_held(talent)` | Held | handlungsfähiger Held mit dem höchsten Wert in diesem Talent |
| `zufallsheld()` | Held | irgendein lebender Held der Gruppe |
| `wähle_held(frage)` | Held | der Spieler wählt, -1 = abgebrochen |
| `wähle_held_pflicht(frage)` | Held | der Spieler muss wählen |
| `name(held)` | Text | Name des Helden |
| `handlungsfähig(held)` | Zahl | 1 = lebt, schläft nicht, nicht versteinert ... |
| `gehört_zur_gruppe(held, gruppe)` | Zahl | 1 = auf dem Platz steht ein Held, und er gehört zu dieser Gruppe, auch tot oder bewusstlos. Die aktive Gruppe ist gruppe |
| `kann_zaubern(held)` | Zahl | 1 = der Held kann zaubern: Hexe, Druide, Magier oder Elf |
| `lebt_in_gruppe(held)` | Zahl | 1 = der Platz ist besetzt, der Held lebt und gehört zur aktiven Gruppe, auch wenn er schläft |
| `helden_zahl()` | Zahl | lebende Helden der Gruppe |
| `schaden(held, punkte)` |  | Held verliert Lebenspunkte |
| `schaden_gruppe(punkte)` |  | jeder Held der Gruppe verliert Lebenspunkte |
| `heilung(held, punkte)` |  | Held erhält Lebenspunkte |
| `heilung_gruppe(punkte)` |  | jeder Held der Gruppe erhält Lebenspunkte |
| `astral_verlust(held, punkte)` |  | Held verliert Astralpunkte |
| `ap(held, punkte)` |  | Abenteuerpunkte für einen Helden |
| `ap_jeder(punkte)` |  | jeder Held erhält so viele Abenteuerpunkte |
| `ap_verteilt(punkte)` |  | Abenteuerpunkte werden auf die Gruppe verteilt |
| `krankheit(held, krankheit, prozent)` |  | Held wird vielleicht krank |
| `eigenschaft_ändern(held, eigenschaft, änderung, dauer)` |  | verändert eine Eigenschaft auf Zeit |
| `kletterzeug()` | Zahl | 1 = Gruppe hat Seil und Haken |
| `begleiter_kommt(begleiter)` | Zahl | ein eigener Begleiter schließt sich an, 1 = ja, 0 = der Platz ist besetzt |
| `begleiter_geht(text)` |  | der eigene Begleiter verlässt die Gruppe, mit Abschiedstext |
| `begleiter_da(begleiter)` | Zahl | 1 = dieser eigene Begleiter ist in der Gruppe |

## Gegenstände, Geld, Truhen

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `gib(gegenstand [, anzahl])` | Zahl | Gruppe erhält einen Gegenstand, 1 = angenommen |
| `gib_held(held, gegenstand [, anzahl])` | Zahl | Held erhält einen Gegenstand |
| `nimm_held(held, gegenstand [, anzahl])` | Zahl | nimmt einem Helden einen Gegenstand ab. 1 = abgegeben, 0 = er hat zu wenige, dann bleibt alles wie es ist |
| `leere_platz(held, inventarplatz [, anzahl])` | Zahl | nimmt weg, was auf einem Platz des Helden liegt, egal was es ist, zum Beispiel den Helm: leere_platz held, plätze.kopf. Ohne anzahl alles, was dort liegt. Einen bestimmten Gegenstand nimmt nimm_held |
| `nimm_gruppe(gegenstand [, anzahl])` | Zahl | nimmt der Gruppe einen Gegenstand ab, egal wer ihn trägt. 1 = abgegeben, 0 = zu wenige, dann bleibt alles wie es ist |
| `platz_von(held, gegenstand)` | Zahl | Platz im Gepäck, -1 = nicht dabei, auch wenn der Held -1 ist |
| `besitzer(gegenstand)` | Held | erster Held mit dem Gegenstand, -1 = keiner |
| `anzahl_held(held, gegenstand)` | Zahl | wie viele Stück der Held hat |
| `anzahl_gruppe(gegenstand)` | Zahl | wie viele Stück die Gruppe hat |
| `gegenstandsname(gegenstand)` | Text | Name des Gegenstands |
| `geld()` | Zahl | Geld der Gruppe in Hellern |
| `gib_geld(heller)` |  | Geld der Gruppe erhöhen oder senken, siehe dukaten() |
| `bezahle(heller)` | Zahl | zieht der Gruppe Geld ab. 1 = bezahlt, 0 = zu wenig Geld, dann bleibt alles wie es ist |
| `kräuter_suchen(erschwernis [, gegenstand])` |  | fragt, wer wie lange Kräuter sucht, und lässt die Zeit vergehen. gegenstand = dieses Kraut wächst hier besonders gut |
| `vorräte_suchen(erschwernis)` |  | fragt, wer Wasser und Wild sucht. Dauert eine Stunde |
| `beute(inhalt)` |  | Truhe mit diesem Inhalt zeigen |
| `beute_text(inhalt, text, text_leer)` |  | wie beute mit eigenem Text |
| `truhe_beute()` |  | Beute der laufenden Truhe zeigen |
| `truhe_falle()` |  | Falle der laufenden Truhe auslösen |
| `truhe_schloss()` |  | Dietriche an der laufenden Truhe versuchen |
| `truhe_schlüssel()` |  | Schlüssel an der laufenden Truhe versuchen |

## Kampf

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `kampf(nummer)` | Zahl | beginnt den Kampf mit dieser Nummer und liefert, wie er ausging: kampfausgang.gewonnen, kampfausgang.verloren, kampfausgang.geflohen oder kampfausgang.abgebrochen. Immer damit vergleichen: wenn kampf(2) = kampfausgang.gewonnen |
| `gegner_zahl()` | Zahl | kämpfende Gegner |

## Dungeon

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `versetze(x, y, blick)` |  | stellt die Gruppe auf ein anderes Feld derselben Ebene |
| `springe(feld, blick)` |  | stellt die Gruppe auf ein Feld des Dungeons, auch auf einer anderen Ebene. Feld aus feld() oder ein Name aus felder der Karte |
| `versetze_stadt(ort, x, y [, blick])` |  | stellt die Gruppe auf ein Feld einer Stadt, im Dungeon erst dungeon_verlassen. Statt x, y auch ein Feld mit Namen: versetze_stadt dorf, dorf.brunnen, nord |
| `flucht_nach(feld)` |  | wohin eine Flucht aus dem nächsten Kampf führt, in jede Richtung |
| `ebene_tiefer()` |  | eine Ebene hinab |
| `ebene_höher()` |  | eine Ebene hinauf |
| `dungeon_verlassen()` |  | die Gruppe verlässt den Dungeon und steht wieder dort, wo sie ihn betrat. Vom Weg aus betreten: am Ziel der Reise |
| `auf_karte(kreuzung)` |  | stellt die Gruppe auf die Landkarte an eine eigene Kreuzung, im Dungeon erst dungeon_verlassen |
| `dungeon_betreten(dungeon)` |  | die Gruppe betritt einen Dungeon an seinem Eingang |
| `grube(schaden)` |  | Fallgrube, bleibt auf der Karte |
| `kartenfeld(x [, y])` | Zahl | Art eines Felds auf der Karte der Ebene, kartenarten.*. Statt x, y auch ein Feld mit Namen: kartenfeld(schatz) |
| `kartenfeld_setze(x, y [, kartenart, zusatz])` |  | ändert ein Feld der Karte der Ebene, auf der die Gruppe steht. Statt x, y auch ein Feld mit Namen: kartenfeld_setze geheimwand, kartenarten.gang. zusatz = die Merkmale der Kartendatei, 0 bis 15, ohne Angabe wie bisher |

## Zeit und Reise

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `zeit(dauer)` |  | lässt Zeit vergehen, zum Beispiel zeit stunden(2). Siehe auch minuten() und tage(). Die Uhr des Spiels zählt in Schritten: 1 Minute = 90, 1 Stunde = 5400, 1 Tag = 129600 |
| `stunde()` | Zahl | jetzige Stunde, 0 bis 23 |
| `heute()` | Zahl | fortlaufende Nummer des Tages. Für Fristen: beim Auftrag in einem Merker festhalten und später abziehen |
| `umkehren()` |  | auf einem Weg: die Gruppe geht zurück, woher sie kam |
| `zeit_bis(uhrzeit)` |  | lässt Zeit vergehen bis zu dieser Tageszeit, zum Beispiel zeit_bis stunden(8) für 8 Uhr. Die Uhr des Spiels zählt in Schritten: 1 Minute = 90, 1 Stunde = 5400, 1 Tag = 129600 |
| `jahreszeit()` | Zahl | jahreszeiten.* |

## Ende

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `abenteuer_ende( [, text])` |  | das Abenteuer ist zu Ende: zeigt den Text, danach fragt das Spiel „Neu beginnen“ oder „Spielstand laden“ |

## Rechnen

| Befehl | Ergebnis | Wirkung |
|---|---|---|
| `betrag(zahl)` | Zahl | ohne Vorzeichen |
| `stunden(zahl)` | Zahl | Dauer für zeit und zeit_bis. Die Uhr des Spiels zählt in Schritten: 1 Minute = 90, 1 Stunde = 5400, 1 Tag = 129600 |
| `minuten(zahl)` | Zahl | Dauer für zeit und zeit_bis. Die Uhr des Spiels zählt in Schritten: 1 Minute = 90, 1 Stunde = 5400, 1 Tag = 129600 |
| `tage(zahl)` | Zahl | Dauer für zeit und zeit_bis. Die Uhr des Spiels zählt in Schritten: 1 Minute = 90, 1 Stunde = 5400, 1 Tag = 129600 |
| `dukaten(zahl)` | Zahl | Geld in Hellern: 1 Dukat = 10 Silber = 100 Heller |
| `silber(zahl)` | Zahl | Geld in Hellern: 1 Silber = 10 Heller |
| `feld(ebene, x, y [, blick])` | Zahl | Feldnummer im Dungeon |

## Merker

Lesen und setzen wie eine Variable. Bei „nur lesen“ meldet das Spiel ein Setzen beim Laden als Fehler, dafür gibt es Befehle: `versetze`, `zeit`, `schaden`, `heilung`.

| Merker | Bedeutung |
|---|---|
| `x` | nur lesen. Spalte der Gruppe, 0 = Westen |
| `y` | nur lesen. Zeile der Gruppe, 0 = Norden |
| `ebene` | nur lesen. Dungeonebene ab 0 |
| `blick` | nur lesen. 0 Nord, 1 Ost, 2 Süd, 3 West |
| `dungeon_nr` | nur lesen. 0 = in keinem Dungeon |
| `ort` | nur lesen. 0 = in keinem Ort |
| `uhr` | nur lesen. Tageszeit in Zeitschritten, zum Vergleich mit stunden(). Einfacher: stunde() |
| `x_davor` | nur lesen. Spalte vor dem letzten Schritt |
| `y_davor` | nur lesen. Zeile vor dem letzten Schritt |
| `datum.tag` | nur lesen. 1 bis 30 |
| `datum.monat` | nur lesen. 1 = Praios |
| `datum.jahr` | nur lesen. Jahre Hal |
| `datum.wochentag` | nur lesen. Nummer des Wochentags |
| `göttergunst[i]` | Ansehen bei den Göttern, götter.* |
| `feld_davor` | nur lesen. Feld des letzten Schritts, siehe feld() |
| `textbreite` | Breite der Textfenster |
| `kampf_nummer` | nur lesen. Nummer des laufenden Kampfs |
| `kampf_läuft` | 0 setzen beendet den Kampf |
| `kampfrunde` | nur lesen. Runde ab 0 |
| `extra_beute` | 1 = Geld und Punkte der Truhe gibt es auch |
| `nutzer` | nur lesen. Held, der den Gegenstand benutzt |
| `gegner.art[i]` | nur lesen. monster.* |
| `gegner.mr[i]` | Magieresistenz |
| `gegner.bp[i]` | Bewegungspunkte |
| `gegner.furcht[i]` | 1 = flieht |
| `gegner.gefesselt[i]` | 1 = gefesselt |
| `gegner.tot[i]` | nur lesen. 1 = tot |

## Werte eines Helden

Hängen mit einem Punkt an dem Namen, der den Helden hält: `wer.le`, `wer.talent[talente.klettern]`. `wer` steht hier für einen beliebigen Namen, etwa aus `für jeden wer`, `wer = wähle_held(...)` oder dem Ereignis `bei gegenstand_benutzt (wer)`. Der Begleiter steht auf Platz 6: `zahl begleiter_platz = 6`, dann `begleiter_platz.le`.

| Wert | Bedeutung |
|---|---|
| `wer.typ` | nur lesen. typen.*, 0 = Platz ist leer |
| `wer.geschlecht` | nur lesen. 0 = männlich, 1 = weiblich |
| `wer.stufe` | nur lesen. Stufe |
| `wer.le` | nur lesen. Lebenspunkte |
| `wer.le_max` | höchste Lebenspunkte |
| `wer.ae` | Astralpunkte |
| `wer.ae_max` | höchste Astralpunkte |
| `wer.mr` | Magieresistenz |
| `wer.hunger` | 0 bis 100 |
| `wer.durst` | 0 bis 100 |
| `wer.eigenschaft[j]` | jetziger Wert, in der Klammer: eigenschaften.* |
| `wer.talent[j]` | Talentwert, in der Klammer: talente.* |
| `wer.tot` | nur lesen. 1 = tot |
| `wer.rs` | nur lesen. Rüstungsschutz |
| `wer.be` | nur lesen. Behinderung |
| `wer.gepäck[j]` | Gegenstand, 0 = leer. in der Klammer: plätze.* |
| `wer.gepäck_anzahl[j]` | Stückzahl |
| `wer.gepäck_zerbrochen[j]` | 1 = zerbrochen |
| `wer.gepäck_leer[j]` | 1 = leer, zum Beispiel ein Wasserschlauch |
| `wer.gepäck_halbleer[j]` | 1 = halb leer |

## Fertige Truhenteile

Für `öffnen` und `falle` in einer [Truhe](sprache.md#truhen). Schaden trifft den ersten handlungsfähigen Helden.

| Teil | Wirkung |
|---|---|
| `dietrich` | der erste handlungsfähige Held knackt das Schloss mit Dietrichen: Probe auf Schlösser, erschwert um `schloss`. Misslingt sie, löst die Falle aus. Ohne Dietriche geht es nicht |
| `schlüssel` | der erste handlungsfähige Held braucht den Schlüssel aus `schloss schlüssel.…`. Hat er ihn nicht, löst die Falle aus |
| `gesichert` | Falle: 1W6 Schaden |
| `schwer_gesichert` | Falle: Giftdorn, 2W6 Schaden, ohne Vergiftung |
| `sehr_schwer_gesichert` | Falle: Giftdorn, 4W6 Schaden, ohne Vergiftung |
| `verschlossen` | kein Schaden, die Truhe bleibt nur zu |
| `verflucht` | Falle: verwandelt den Helden, alle guten Eigenschaften sinken um 1 |
| `fulminictus` | Falle: Zauber Fulminictus, 4W6+5 Schaden |
| `gift_leicht` | Falle: 2W6 Schaden und Shurinknollengift |
| `gift` | Falle: 2W6 Schaden und das Gift Arax |
| `gift_stark` | Falle: 1W6 Schaden und das Gift Kukris |
| `versteinert` | Falle: Giftnadel, der Held versteinert |
| `ignifax` | Falle: Zauber Ignifax, 2W6 Schaden |
| `ignifax_stark` | Falle: Zauber Ignifax, 3W6 Schaden |
| `ignifax_sehr_stark` | Falle: Zauber Ignifax, 4W6 Schaden |
| `bolzen` | Falle: zwei Armbrustbolzen, 2W6+6 Schaden |
