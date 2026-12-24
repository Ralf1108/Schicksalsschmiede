# Erste Schritte: dein erstes Abenteuer

In sechs kleinen Schritten wird aus der Vorlage dein eigenes Abenteuer. Vorher einmal [installieren](../installieren.md).

## 1. Ein neues Abenteuer anlegen

In VS Code **Strg+Umschalt+P** drücken, `Neues Abenteuer` tippen, Enter. Als Titel zum Beispiel `Mein Abenteuer` eingeben. Dann wählen, wohin: Vorgeschlagen wird der Ordner, der gerade in VS Code offen ist, mit „Anderen Ordner wählen …“ geht es überallhin. Ein leerer Ordner nimmt das Abenteuer direkt auf, sonst entsteht darin der neue Ordner `mein_abenteuer`. Im Repo schlägt die Erweiterung `abenteuer/` vor. Fragt es, ob du den Autoren vertraust: Ja.

Darin liegt eine Kopie der Vorlage, schon spielbar:

| Datei | Inhalt |
|---|---|
| `start.abt` | die Geschichte, als Skript |
| `orte/dorf.json` | der Plan des Dorfs |
| `orte/keller.json` | die Karte des Kellers mit Kämpfen und Truhen |
| `allgemein/texte_de.json`, `allgemein/texte_en.json` | alle Texte, deutsch und englisch |
| `allgemein/namen.json` | Namen von Orten, Häusern und Personen |
| `andere/loesung.json`, `andere/tests.json` | zum automatischen Durchspielen |
| `meta/` | schreiben die Werkzeuge, nach dem ersten Speichern oder beim Herausgeben einer Version. Hier änderst du nichts |
| `skripte/spielressourcen.abt` | Namen des Spiels zum Nachschlagen: Monster, Zauber, Talente, Gegenstände, Bilder. Darf weg, dann auch `lade "spielressourcen"` |

<details><summary>Ohne VS Code: von Hand kopieren</summary>

Im Ordner des Repos:

```powershell
Copy-Item -Recurse abenteuer\vorlage abenteuer\mein_abenteuer
Remove-Item -Recurse abenteuer\mein_abenteuer\meta
```

Der gelöschte Ordner `meta` gehört zur Vorlage. Den Titel änderst du in `start.abt` in der Zeile `abenteuer "…"`.

</details>

## 2. Starten

1. `start.abt` ist schon offen. **F5** drücken oder oben rechts auf **▶** klicken.
2. Im Spiel „Neu beginnen“ wählen. Du stehst im Dorf Birkenau.

Das Spiel bleibt ab jetzt offen. Nach jedem Speichern lädt es dein Abenteuer neu.

## 3. Etwas finden lassen

Ein Feld im Dorf soll ein Geheimnis haben. Im Block `ort dorf`, unter die Stelle am Brunnen:

```
  stelle 10,5 einmal
    ausgabe "Im Gras blinkt etwas. Ihr findet ein altes Hufeisen!"
    gib gegenstände.glücksbringer
```

- `stelle 10,5` ist das Feld in Spalte 10, Zeile 5 von `orte/dorf.json`. Gezählt wird ab 0.
- `einmal`: nur beim ersten Betreten.
- **Die Einrückung zählt:** Was weiter rechts steht, gehört zur Zeile darüber.

Das Hufeisen gibt es im Spiel noch nicht. Deshalb kommt es weiter oben dazu, unter die Zeilen mit `merker`:

```
gegenstand glücksbringer "Altes Hufeisen"
  wie gegenstände.kristall
  gewicht 20
  preis 50
  genus sächlich
```

**Nicht wundern:** Unter deinen neuen Zeilen erscheint eine gelbe Linie, „Text direkt im Skript“. Das ist nur ein Hinweis, das Abenteuer läuft. Was er bedeutet, steht in [Schritt 5](#5-prüfen).

`wie` nennt ein Vorbild aus dem Spiel. Von ihm kommt alles, was du nicht selbst angibst. Speichern, im Spiel zum Feld laufen, fertig.

## 4. Ein Haus mit einer Figur

**Im Plan:** In `orte/dorf.json` steht in der Zeile `",,,......p.a,,,,",` ein Wohnhaus `a`. Mach daraus ein `M`:

```
    ",,,......p.M,,,,",
```

Darunter, bei `"gebäude"`, erklärst du das `M`:

```
    "M": {"art": "sonder", "name": "Haus des Müllers"},
```

**Im Skript:** Oben einen neuen Merker anlegen:

```
merker mehl_bekommen
```

Und im Block `ort dorf` das Gespräch:

```
  gebäude "Haus des Müllers"
    wenn mehl_bekommen
      ausgabe "„Mehr kann ich euch nicht geben“, brummt der Müller."
      zurück
    antwort = frage("Der Müller mustert euch. „Was wollt ihr?“", "Um Essen bitten", "Wieder gehen")
    wenn antwort = 1
      held = bester_held(talente.feilschen)
      wenn talentprobe(held, talente.feilschen, 0)
        mehl_bekommen = 1
        gib gegenstände.proviantpaket
        ausgabe format("%s findet die richtigen Worte. Der Müller gibt euch ein Proviantpaket.", name(held))
      sonst
        ausgabe "„Bettler habe ich genug“, knurrt der Müller."
```

- Ein `merker` merkt sich eine Zahl, auch im Spielstand. Er beginnt mit 0, also „nein“.
- `frage` zeigt Antworten und liefert die Nummer der gewählten.
- `talentprobe` würfelt: ja, wenn die Probe gelingt.
- `zurück` beendet den Besuch vorzeitig. Am Ende des Blocks steht die Gruppe wieder vor dem Haus.

## 5. Prüfen

VS Code prüft bei jedem Speichern, mehr musst du nicht tun. Wer das [Repo selbst gebaut](../installieren.md#selbst-bauen) hat, kann auch in der Konsole prüfen, im Ordner des Repos:

```powershell
node abenteuer/pruefen.mjs abenteuer/mein_abenteuer
```

Die Prüfung nennt Datei und Zeile und oft gleich die Lösung:

```
Fehler: start.abt, Zeile 44: unbekannt: talente.feilshen. Meinst du talente.feilschen?
```

- **Fehler** musst du beheben, sonst startet das Abenteuer nicht.
- **Hinweise** sind nur verdächtig. Lies sie und entscheide selbst.

**„Text direkt im Skript“:** Die Vorlage sammelt ihre Texte in `allgemein/texte_de.json`, damit man sie übersetzen kann. Deine neuen Texte stehen noch im Skript, darum der Hinweis. Zum Ausprobieren ist das in Ordnung. So räumst du auf:

1. In `allgemein/texte_de.json` einen Eintrag anlegen, am einfachsten gleich unter der ersten `{`. Zwischen zwei Einträgen steht immer ein Komma, nach dem letzten keins:
   ```
    "hufeisen": "Im Gras blinkt etwas. Ihr findet ein altes Hufeisen!",
   ```
2. Im Skript den Namen benutzen:
   ```
    ausgabe texte.hufeisen
   ```

Mit Namen geht es ebenso: `"haus_des_müllers": "Haus des Müllers"` in `allgemein/namen.json`. Im Skript steht dann `namen.haus_des_müllers`, in `orte/dorf.json` mit Anführungszeichen `"namen.haus_des_müllers"`. Danach erinnert ein Hinweis daran, dass der neue Text in `allgemein/texte_en.json` noch fehlt. Willst du keine englische Fassung, lösch diese Datei einfach. Mehr in [Texte und Sprachen](texte.md).

## 6. Automatisch durchspielen

Lass den Rechner testen. Ersetze den Inhalt von `andere/tests.json`:

```json
{
  "tests": {
    "Müller und Hufeisen": [
      {"stadt": [10, 5], "erwarte": "HUFEISEN"},
      {"proben": "gelingen", "hinein": [11, 5], "antworte": {"WAS WOLLT IHR": "ESSEN"}, "erwarte": "PROVIANTPAKET"}
    ]
  }
}
```

Das automatische Durchspielen gibt es bisher nur im [selbst gebauten Repo](../installieren.md#selbst-bauen), die Erweiterung allein kann es nicht:

```powershell
node abenteuer/spielen.mjs abenteuer/mein_abenteuer
```

Am Ende steht „BESTANDEN“. `andere/loesung.json` spielt dabei die Geschichte der Vorlage bis zum Schluss. Baust du sie um, passe auch die Lösung an.

## Fertig? Im Browser spielen und weitergeben

Strg+Umschalt+P, `Als ZIP`. Auf der [Webseite](https://ralf1108.github.io/Schicksalsschmiede/) wählst du deinen Spielordner und das ZIP, dann startest du. Freunden schickst du das ZIP und den Link, mehr brauchen sie außer ihrem eigenen Originalspiel nicht. Einzelheiten: [Abenteuer weitergeben](../installieren.md#abenteuer-weitergeben).

## Wie weiter?

| Du willst | Lies |
|---|---|
| deine Geschichte planen | [Ein Abenteuer bauen](abenteuer-bauen.md) |
| die Sprache richtig verstehen | [Die Sprache](sprache.md) |
| Karten zeichnen und Kämpfe aufstellen | [Karten und Kämpfe](daten.md) |
| eigene Bilder | [Bilder](bilder.md) |
| ein größeres Beispiel lesen | [Die Mühle am Schwarzbach](../../abenteuer/muehle/start.abt) |
