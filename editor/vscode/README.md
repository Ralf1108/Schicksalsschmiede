# DSA Script für VS Code

*Inoffizielles Fanprojekt, nicht von den Rechteinhabern des Spiels.*

**Schreib dein eigenes Abenteuer für „Das Schwarze Auge: Die Schicksalsklinge“ (1992).** Links schreibst du, rechts läuft das Spiel. Du speicherst, und die Änderung ist im Spiel. Programmieren musst du nicht können.

![Links VS Code mit dem Skript eines Abenteuers, rechts das laufende Spiel mit einem selbst gemachten Gegenstand im Gepäck](../../docs/dsa-script/Example%20-%20Develop%20own%20adventures.png)

> **Du brauchst das Originalspiel.** Sonst ist alles dabei: Vorlage, Prüfung, Beispiele und das Programm, das dein Abenteuer startet. Spieldaten enthält die Erweiterung nicht, ohne das Original läuft kein Abenteuer. Kaufen kannst du das Spiel zum Beispiel bei GOG: **[Realms of Arkania 1+2](https://www.gog.com/game/realms_of_arkania_1_2)**. Darin steckt die Schicksalsklinge von 1992. Nötig ist die deutsche Fassung V3.02, die Neuauflage von 2013 passt nicht.

So sieht ein Stück Abenteuer aus:

```
stelle brunnen
  wenn janein("Am Brunnen sitzt ein Händler. Ansprechen?")
    ausgabe "„Räuber haben mein Seil gestohlen!“"
    wenn nimm_gruppe(gegenstände.seil)
      gib_geld dukaten(2)
      ausgabe "Er drückt euch zwei Dukaten in die Hand."
```

## In fünf Minuten zum ersten Abenteuer

Noch nicht eingebaut? Die Datei `dsa-script-….vsix` von [GitHub](https://github.com/Ralf1108/Schicksalsschmiede/releases) laden, in VS Code Strg+Umschalt+P drücken, `VSIX` tippen, „Erweiterungen: Aus VSIX installieren“ wählen. Danach:

1. **Anlegen:** Strg+Umschalt+P drücken, `Neues Abenteuer` tippen, Enter. Einen Titel eingeben. Dann wählen, wohin: in den Ordner, der gerade offen ist, oder einen anderen. Ein leerer Ordner nimmt das Abenteuer direkt auf. VS Code öffnet den neuen Ordner, darin ist schon ein kleines, spielbares Abenteuer. Fragt VS Code, ob du den Autoren vertraust: Ja.
2. **Spielen:** **F5** drücken oder oben rechts auf **▶** klicken. Das Spiel startet auf deinem Rechner in einem eigenen Fenster, mit den Daten aus deinem Spielordner. Im Spiel „Neu beginnen“ wählen.
3. **Nebeneinander stellen:** Das Spielfenster mit Windows-Taste und Pfeil neben VS Code schieben.
4. **Ändern:** In `allgemein/texte_de.json` den Satz bei `witwe_bitte` umschreiben und mit **Strg+S** speichern. Im Spiel steht kurz „NEU GELADEN.“. Geh ins Haus der Witwe, dort steht dein Satz.

5. **Im Browser spielen oder weitergeben:** Strg+Umschalt+P, `Als ZIP`. Das ZIP liegt danach neben dem Ordner deines Abenteuers. Auf der [Webseite](https://ralf1108.github.io/Schicksalsschmiede/) deinen Spielordner wählen, dann „Eigenes Abenteuer als ZIP wählen“ und starten. Nichts wird hochgeladen. Freunde brauchen nur das ZIP, die Webseite und ihr eigenes Originalspiel.

Weiter geht es mit [Erste Schritte](../../docs/dsa-script/erste-schritte.md): ein Fundstück, ein Haus mit einer Figur, ein eigener Gegenstand. Dieselben Schritte zeigt VS Code selbst: Strg+Umschalt+P, `Einführung öffnen`.

Nur mal ansehen? Strg+Umschalt+P, `Beispiel öffnen`: zum Beispiel die Mühle am Schwarzbach, ein fertiges Abenteuer mit Dorf, Dungeon und vier Enden.

## Die wichtigsten Tasten

| Taste | Wirkung |
|---|---|
| **F5** | Spiel starten, aus jeder Datei des Abenteuers, auch aus einem Bild. Umschalt+F5 beendet es |
| **Strg+Umschalt+P**, `Schicksalsklinge spielen` | startet das Hauptspiel, mit demselben Ordner für Spielstände. Helden kannst du [mitbringen und zurückholen](../../docs/dsa-script/gegenstaende-figuren.md#helden-mitbringen) |
| **Strg+S** | speichern, prüfen, im Spiel neu laden |
| **Strg+Leertaste** | zeigt, was an dieser Stelle möglich ist. Neben dem markierten Vorschlag steht seine Hilfe mit Werten und Bildern, noch einmal Strg+Leertaste blendet sie ein oder aus |
| **Maus über ein Wort** | erklärt es, bei Befehlen mit Beispiel |
| **F12** | springt dorthin, wo ein Name herkommt, von `stelle fackel` zum Feld in der Karte und zurück |
| **Umschalt+F12** | zeigt alle Stellen, die ihn benutzen |
| **F2** | benennt einen Text, Namen oder ein Bild überall um |
| **Strg+Umschalt+P**, dann `DSA` | alle Befehle der Erweiterung |
| **Rechtsklick auf ein JPG oder PNG** | `Als Spielbild umrechnen`: Ortsbild, Porträt, Gegenstand oder Landkarte in Größe und Farben des Spiels, als PNG daneben |
| **Rechtsklick auf `bilder/gebaeude`** | `Häuser des Spiels als Vorlage auspacken`: vier Ordner `vorlage_…` zum Übermalen, aus deinem Spiel, nie weitergegeben |
| **Rechtsklick auf `bilder/gebaeude/<name>`, `vorne` oder `seite`** | `Hausbilder … rechnen`: aus `vorne` und `seite` (PNG oder JPG) die 20 Bilder eines Hauses |

## Was sie für dich tut

**Sie erklärt.** Halte die Maus über ein Wort:

- `talentprobe`: was der Befehl tut, welche Angaben er braucht, ein Beispiel zum Abschreiben
- `gegenstände.schwert`: Bild, Schaden, Gewicht und Preis
- `monster.oger`: Kampfwerte, Zauber und die Figur in Bewegung
- `zauber.…` und `talente.…`: Probe, Kosten, Wirkung
- `gesichter.…` und `bilder.…`: das Porträt oder Ortsbild

Werte und Bilder kommen aus deinem eigenen Spiel und bleiben auf deinem Rechner.

**Sie schlägt vor.** Tippe `gegenstände.` und such dir etwas aus. Am Zeilenanfang gibt es fertige Bausteine: `ort`, `gebäude`, `stelle`, `frage`, `dialog`, `truhe`, `dungeon`, `weg`, `gegenstand`, `begleiter`, `monster`, `funktion` und mehr. Tab springt zur nächsten Lücke.

**Sie passt auf.** Nach jedem Speichern prüft sie das ganze Abenteuer:

- **Rot** ist ein Fehler. Das Spiel läuft mit der alten Fassung weiter, bis du ihn behebst.
- **Gelb** ist ein Hinweis. Etwas ist verdächtig, das Abenteuer läuft trotzdem.

Oft steht die Lösung gleich dabei: „unbekannt: talente.feilshen. Meinst du talente.feilschen?“ Das Ergebnis siehst du unten links.

**Sie schreibt mit.** Während das Spiel läuft, steht im Ausgabefenster „DSA Script“, was im Abenteuer geschieht, je mit Datei und Zeile:

```
Protokoll: start.abt:75  frage „Was tut ihr?“ → 1 „Still stehen und lauschen“
Protokoll: Arbosh Talentprobe Sinnenschärfe (TaW 5, +0): W20 4 gegen KL 13, W20 12 gegen IN 13, W20 9 gegen IN 13 → gelungen (6)
Protokoll: start.abt:78  talentprobe Arbosh, sinnesschaerfe, 0 → gelungen (6)
Protokoll: Kampf 1 beginnt, 2 Gegner
Protokoll: Kampf: Jorgen greift hoehlenspinne_stufe_1 an, AT 10, W20 1 → trifft
Protokoll: Schaden: Jorgen trifft hoehlenspinne_stufe_1 mit 1W6+5 = 11, KK +1, RS 1 → 11 TP
Protokoll: start.abt:63  merker auftrag = 1
```

Ein Klick auf `start.abt:75` springt an die Stelle. Mitgeschrieben werden Ereignisse (`bei …`), Fragen mit Antwort, jeder Wurf des Spiels (Proben, Zauber, Attacke und Parade, je mit Würfel und Zielwert, dazu der Schaden jedes Treffers mit Würfeln und Rüstungsschutz), Kampfbeginn und besiegte Gegner, Kämpfe, Gegenstände, Geld, Abenteuerpunkte, Begleiter und eigene Merker, wenn sich ihr Wert ändert. Sehr häufige Ereignisse wie jeder Schritt im Dungeon fehlen.

**Sie hält Ordnung.** Oben liegt nur `start.abt`, weitere Skripte in `skripte/`, Karten in `orte/`, Texte, Namen und Bilder in `allgemein/texte_de.json`, `namen.json` und `ressourcen.json`, Lösung und Tests in `andere/`. Liegt eine Datei falsch, sagt die Prüfung, wohin sie gehört. Über jedem Eintrag steht, wie oft er benutzt wird. Auch in den Karten (`dorf.json` und andere) gibt es Vorschläge und Hilfe.

## Wenn etwas nicht klappt

| Was du siehst | Was hilft |
|---|---|
| Keine Farben, kein ▶ | Die Datei muss auf `.abt` enden und in einem Ordner mit `start.abt` liegen |
| „Eingeschränkter Modus“ (Restricted Mode) | Oben auf „Verwalten“ klicken und dem Ordner vertrauen |
| „Der Ordner der Schicksalsklinge ist nicht gefunden“ | „Spielordner wählen“ klicken und den Ordner mit `SCHICK.DAT` nehmen. Noch kein Spiel? [Bei GOG kaufen](https://www.gog.com/game/realms_of_arkania_1_2) |
| In der Hilfe fehlen Bilder und Werte | ebenso: Strg+Umschalt+P, `Spielordner wählen` |
| „Das Spiel ist noch nicht gebaut“, „Zuerst einmal bauen“ oder „Vorlage und Prüfung fehlen“ | Du hast die Fassung für Entwickler. Nimm die fertige von [GitHub](https://github.com/Ralf1108/Schicksalsschmiede/releases) |
| Windows oder der Virenschutz fragt beim Start des Spiels nach | Das Programm ist nicht signiert. Der [Quelltext](https://github.com/Ralf1108/Schicksalsschmiede) ist offen, du kannst es auch [selbst bauen](../../docs/installieren.md#selbst-bauen) |
| Mac oder Linux | Schreiben und Prüfen sollte gehen, ausprobiert hat es niemand. Das mitgelieferte Spiel läuft nur unter Windows, sonst [im Browser spielen](https://ralf1108.github.io/Schicksalsschmiede/) |
| Gespeichert, aber im Spiel ändert sich nichts | Steht unten links ein Fehler? Sonst aus dem Haus gehen oder die Reise beenden: Das Spiel lädt nur in Orten und Dungeons neu |
| Das Spiel beendet sich gleich wieder | Ansicht, Ausgabe, rechts „DSA Script“ wählen: Dort steht, was das Spiel meldet |

## Einstellungen

Meist musst du nichts einstellen. Strg+Komma, dann `DSA Script` tippen:

| Einstellung | Bedeutung | Ohne Angabe |
|---|---|---|
| `dsaScript.spielordner` | Ordner mit `SCHICK.DAT` und `SCHICKM.EXE`, deutsche Fassung 3.02 | Umgebungsvariable `DSA_GAME_DIR`, sonst der Ordner von GOG |
| `dsaScript.pruefenBeimSpeichern` | bei jedem Speichern prüfen | ja |
| `dsaScript.protokoll` | im Ausgabefenster mitschreiben, was im Abenteuer geschieht | ja |
| `dsaScript.fenster` | Spiel im Fenster statt im Vollbild | ja |
| `dsaScript.spielstaende` | eigener Ordner für Spielstände | `Spielstaende` im Ordner für Abenteuer |
| `dsaScript.abenteuerordner` | wird beim Anlegen zusätzlich vorgeschlagen, darin liegen die Spielstände des mitgelieferten Spiels | für Spielstände: `DSA-Abenteuer` in deinem Benutzerordner |
| `dsaScript.repo` | nur für Entwickler: Ordner von Schicksalsschmiede | was die Erweiterung mitbringt |
| `dsaScript.programm` | nur für Entwickler: ein selbst gebautes `SCHICK_PORT.EXE` | das mitgelieferte Spiel |

## Weiterlesen

- [Erste Schritte](../../docs/dsa-script/erste-schritte.md): dein erstes Abenteuer, Schritt für Schritt
- [Anleitung zu DSA Script](../../docs/dsa-script/README.md): alle Themen
- [Alle Befehle](../../docs/dsa-script/befehle.md) zum Nachschlagen
- [Im Browser schreiben](../../docs/dsa-script/editor.md#im-browser), ganz ohne VS Code
- [An der Erweiterung arbeiten](ENTWICKELN.md)

## Rechte

Freie Software unter der [GNU GPL, Version 3](LICENSE.txt). Das Spiel beruht auf Bright-Eyes und MobileEyes, alle Beteiligten stehen in [Herkunft](../../Nativ/COPYING). Alle Rechte an „Das Schwarze Auge: Die Schicksalsklinge“, an Namen und Logos liegen bei den jeweiligen Rechteinhabern.
