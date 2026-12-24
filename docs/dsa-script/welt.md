# Eigene Welt: Orte, Wege, Städte

Nur in eigenständigen Abenteuern. Sobald ein Abenteuer einen `ort` hat, gelten nur noch seine eigenen Orte und Wege, die der Schicksalsklinge sind weg. Vorbild: [abenteuer/suedweg/](../../abenteuer/suedweg/).

Jeder Ort, jede Kreuzung, jeder Weg und jeder Dungeon bekommt einen Namen. Er gilt überall im Skript, egal in welcher Datei und Reihenfolge.

```
dsa_script 0.9
abenteuer "Der Salzpfad"

beginn flomersheim, 8, 4, nord              # Ort, Feld x, y und Blickrichtung

ort flomersheim "Flomersheim", 226, 172         # Name, Aufschrift, Lage auf der Landkarte
  plan "flomersheim"                        # Stadtplan, siehe unten
  stelle 8,4                            # beim Betreten dieses Felds, jedes Mal
    ausgabe "Am Brunnen steht ein Händler."
  stelle 8,5 einmal                     # nur beim ersten Mal
    ausgabe "Flomersheim riecht nach frischem Brot."
  gebäude "Rehkeule"                    # beim Betreten, Name wie im Stadtplan. Mit einmal dahinter nur beim ersten Mal
    ausgabe "Alle Gespräche verstummen."

kreuzung galgenberg "Galgenberg", 238, 185
  ankunft                               # danach wählt der Spieler den nächsten Weg
    wenn janein("Hier liegt ein altes Grab. Hineingehen?")
      dungeon_betreten grab

weg salzpfad
  von flomersheim nach galgenberg       # hat eine Stadt mehrere Wegweiser: „von flomersheim 2“ beginnt am zweiten
  länge 20                              # Meilen
  über 230,178, 236,180                 # freiwillig: Punkte auf der Karte, sonst gerade Linie
  gelände hügel                         # freiwillig: setzt tempo, begegnungen und überfälle, siehe unten
  tempo -20                             # freiwillig: Prozent, hier langsamer
  begegnungen 10                        # freiwillig: Prozent je Tag
  überfälle 5                           # freiwillig: Prozent je Tag, ein Kampf mit 5 bis 10 Gegnern
  stelle 12                             # nach 12 Meilen, vom ersten Ort aus gezählt, auf Hin- und Rückweg
    ausgabe "Ein Wagen liegt im Graben."
  stelle 15
    wenn janein("Am Wegrand liegt ein geschützter Platz. Hier rasten?")
      rastplatz rastplätze.kräuter     # Lager wie im Menü, Kräutersuche um 3 leichter

dungeon grab "grab"                     # Karte in orte/grab.json
  eingang 0,7,14, nord
  ausgang 0,7,15                        # zurück an die Kreuzung
  stelle 0,7,12                         # Ebene, x, y
    ausgabe "Der Boden knirscht."

bei weg_gesperrt salzpfad
  wenn jahreszeit() = jahreszeiten.winter
    ausgabe "Der Pfad ist verschneit."
    zurück 1
```

- **Gelände:** Die Landkarte ist nur ein Bild. Wie schnell und gefährlich ein Weg ist, steht beim Weg. `gelände` setzt Werte wie bei vergleichbaren Wegen des Originals, eigene Zeilen gehen vor:

  | gelände | tempo | begegnungen | überfälle |
  |---|---|---|---|
  | `straße` | 0 | 15 | 2 |
  | `wald` | 0 | 20 | 5 |
  | `hügel` | -10 | 25 | 6 |
  | `gebirge` | -20 | 40 | 17 |
  | `wildnis` | -30 | 45 | 6 |

  Eine Begegnung startet `bei reise_begegnung` mit dem Weg, ohne diesen Block geschieht nichts. Ein Überfall ist ein Kampf gegen 5 bis 10 Gegner wie in der Schicksalsklinge.
- **Rastplatz:** `rastplatz rastplätze.einfach`, `.jagd` oder `.kräuter` schlägt sofort das Lager auf, mit Wache, Kräutersuche und Vorräten wie im Menü. Bei `jagd` ist Vorräte auffüllen um 3 leichter, bei `kräuter` die Kräutersuche. Ob die Gruppe rasten will, fragt das Skript vorher selbst.
- `stelle` gilt bei jedem Betreten, mit `einmal` nur beim ersten Mal. Das geht im Ort, am Weg und im Dungeon.
- Felder im Ort lassen sich in der Karte benennen: `stelle brunnen`, siehe [Felder mit Namen](sprache.md#felder-mit-namen).
- `gebäude` läuft, bevor sich das Haus öffnet. Danach geht es wie üblich weiter. Mit der Zeile `bleibt_draußen` endet der Block, und die Gruppe geht nicht hinein. Ein Gebäude der Art `sonder` hat kein Inneres: dort ist der Block die einzige Handlung, und die Gruppe steht danach immer wieder vor dem Haus.
- In einen Dungeon kommt die Gruppe mit `dungeon_betreten` aus einem `gebäude`, einer `stelle` oder einer `ankunft`. `ausgang` und `dungeon_verlassen` bringen sie zurück: vor das Haus, an die Kreuzung oder, wenn es unterwegs war, ans Ziel der Reise. An der Kreuzung läuft `ankunft` dann noch einmal. Was dort nur einmal geschehen soll, braucht einen Merker.
- `auf_karte galgenberg` stellt die Gruppe an eine Kreuzung.
- `häuser` im Ort sagt, welcher Bildersatz gerade gilt, zum Beispiel nach einem Brand. Siehe [Bildersatz einer Stadt](bilder.md#bildersatz-einer-stadt).
- Die Landkarte (320 x 200 Punkte) ist die des Spiels oder eine eigene als PNG, eingetragen in `ressourcen.json` und im Skript mit `karte ressourcen.name`, siehe [bilder.md](bilder.md#eigene-bilder-und-porträts). Eigene Orte werden als rote Punkte eingezeichnet. Auf der Karte des Spiels bleiben die aufgemalten alten Orte sichtbar, haben aber keine Wirkung.

## Stadtplan

Der Plan einer Stadt ist eine JSON-Datei, hier `flomersheim.json`: 16 Zeilen mit 16 Zeichen, dazu die Gebäude als Bausteine. Beschreibung und Beispiel: [daten.md](daten.md#stadt).

Wohin ein Wegweiser führt, steht nur beim Weg: Jeder Weg, der an diesem Wegweiser beginnt oder endet, erscheint dort zur Auswahl.

## Grenzen

52 Orte und Kreuzungen zusammen, 59 Wege, 5 Wege je Wegweiser, 15 Stellen je Weg und 150 insgesamt, 255 Meilen je Weg, 15 Dungeons, 149 Gebäudefelder je Stadt. Seewege gibt es für eigene Orte noch nicht.

Geprüft durch automatisches Durchspielen: Reise, Stellen am Weg, in der Stadt und im Dungeon, `einmal`, Felder mit Namen, Kreuzung, Umkehren, Speichern und Laden, Herberge und Krämer betreten, `gebäude` mit `sonder`, Dungeon aus der Stadt betreten und über `ausgang` verlassen. Noch nicht ausprobiert: Dungeon von einer Kreuzung oder vom Weg aus, `auf_karte`, `tempo`, `begegnungen`, Einkaufen und Übernachten in eigenen Städten.
