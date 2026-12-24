# Schicksalsschmiede: Schreib dein eigenes Abenteuer für die Schicksalsklinge

![Links VS Code mit dem Skript eines Abenteuers, rechts das laufende Spiel mit einem selbst gemachten Gegenstand im Gepäck](docs/dsa-script/Example%20-%20Develop%20own%20adventures.png)

*Links das Skript, rechts das Spiel. Speichern genügt, und die neue Pistole ist im Spiel.*

## Schnellstart: dein Abenteuer in wenigen Minuten

**Einmal einrichten**

1. **Das Spiel** installieren: [Realms of Arkania 1+2 bei GOG](https://www.gog.com/game/realms_of_arkania_1_2), deutsche Fassung.
2. **[VS Code](https://code.visualstudio.com/)** installieren, den kostenlosen Editor.
3. **[Die Erweiterung laden](https://github.com/Ralf1108/Schicksalsschmiede/releases/latest)** (`dsa-script-….vsix`). In VS Code Strg+Umschalt+P drücken, `VSIX` tippen, „Erweiterungen: Aus VSIX installieren“ (englisch „Extensions: Install from VSIX…“) wählen.

**Abenteuer machen**

4. **Anlegen:** Strg+Umschalt+P, `Neues Abenteuer`, Titel eingeben. Es ist sofort spielbar.
5. **Schreiben und spielen:** **F5** startet das Spiel auf deinem Rechner, in einem Fenster neben VS Code. Text ändern, speichern, schon ist er im Spiel.

**Im Browser spielen und weitergeben**

6. **Packen:** Strg+Umschalt+P, `Als ZIP`.
7. **[Webseite öffnen](https://ralf1108.github.io/Schicksalsschmiede/)**, deinen Spielordner und das ZIP wählen, starten.

**Das ist alles.** Dieses Repo, Git, Python, Node oder einen Compiler brauchst du nicht. Auf der Webseite bleiben Spiel und Abenteuer in deinem Browser, nichts wird hochgeladen. Freunde brauchen nur dein ZIP, die Webseite und ihr eigenes Originalspiel.

Wie es weitergeht: [Erste Schritte](docs/dsa-script/erste-schritte.md). Erst mal ansehen? Strg+Umschalt+P, `Beispiel öffnen`. Schreiben geht auch ohne VS Code: Die Webseite hat mit „Live-Edit“ einen eigenen Editor.

## Was ist das?

**Das Schwarze Auge: Die Schicksalsklinge** (1992) ist hier in zwei Teile getrennt:

- **Das Basisspiel:** Regeln, Kampf, Magie, Helden, Reisen, Oberfläche.
- **Das Abenteuer:** ein Ordner mit Text, Karten und Bildern. Das Basisspiel lädt ihn beim Start. Oben liegt nur `start.abt`, die übrigen Skripte in `skripte/`, Karten in `orte/`, Texte und Namen in `allgemein/`, Lösung und Tests in `andere/`.

Die Schicksalsklinge selbst ist jetzt nur noch eines dieser Abenteuer. **Deins kann das nächste sein.** Du schreibst es in **DSA Script**, einer einfachen deutschen Skriptsprache. Programmieren in C oder ein Neubau des Spiels ist dafür nicht nötig.

*Inoffizielles Fanprojekt, nicht von den Rechteinhabern des Spiels.*

> **Du brauchst das Originalspiel.** Bilder, Musik und Daten der Schicksalsklinge sind nicht in diesem Repo. Nötig ist die deutsche Fassung V3.02, wie sie GOG verkauft. Wenn du sie nicht hast: [Realms of Arkania 1+2 bei GOG](https://www.gog.com/game/realms_of_arkania_1_2), darin ist die Schicksalsklinge von 1992. Die Neuauflage von 2013 passt nicht.

## So sieht das aus

```
dsa_script 0.9
abenteuer "Der Händler am Brunnen"

beginn dorf, platz, nord

merker geholfen                       # merkt sich das Spiel, auch im Spielstand

ort dorf "Birkenau", 200, 150         # Name und Lage auf der Landkarte
  plan "dorf"                         # Stadtplan aus orte/dorf.json
  stelle brunnen                      # wenn die Gruppe zum Brunnen kommt
    wenn nicht geholfen
      wenn janein("„Räuber haben mein Seil gestohlen! Habt ihr eins für mich?“")
        wenn nimm_gruppe(gegenstände.seil)
          geholfen = 1
          gib_geld dukaten(2)
          ausgabe "„Habt Dank!“ Der Händler drückt euch zwei Dukaten in die Hand."
        sonst
          ausgabe "Keiner von euch hat ein Seil."
```

## Was du bauen kannst

| | |
|---|---|
| **Orte und Reisen** | eigene Landkarte, Dörfer, Städte, Wege mit Ereignissen, Überfällen und Rastplätzen |
| **Dungeons** | mehrere Ebenen, Türen, Truhen, Fallen, Geheimgänge, Rätsel, eigene Wände |
| **Geschichten** | Gespräche mit Antworten, Talent- und Zauberproben, Aufträge, Fristen, mehrere Enden |
| **Figuren und Dinge** | eigene Gegenstände mit Bild, Begleiter, die mitkämpfen, Monster mit eigenen Werten und Beute |
| **Bilder** | Ortsbilder, Porträts, Gegenstände, Wände, Landkarte und eigene Häuser als PNG, ein Haus aus zwei Bildern gerechnet |
| **Sprachen** | alle Texte in `allgemein/texte_de.json`, Übersetzungen daneben, Umschalten im Spiel |
| **Helden mitnehmen** | aus der Schicksalsklinge in dein Abenteuer und mit neuer Erfahrung zurück, auch ins Original. Oder weiter ins nächste Abenteuer |

Was noch nicht geht: [Grenzen](docs/dsa-script/grenzen.md).

## Hilfen beim Schreiben

- **VS Code** färbt das Skript, schlägt Befehle und Namen vor und markiert Fehler beim Speichern. Schon in der Vorschlagsliste steht neben dem markierten Namen seine Hilfe mit Bild und Werten (in VS Code einmal mit Strg+Leertaste aufklappen, im Browser gleich offen).
- **Hilfe unter der Maus** zu jedem Befehl, meist mit Beispiel, und zu jedem Namen des Spiels: bei `gegenstände.schwert` Bild, Schaden und Gewicht, bei `zauber.…` Probe, Kosten und Wirkung, bei `gesichter.…` das Porträt. Die Werte kommen aus deinem Spiel.
- **Umbenennen und Verweise:** F2 benennt einen Text oder ein Bild in allen Dateien um, Umschalt+F12 zeigt, wo er benutzt wird. F12 springt von `stelle fackel` zum Feld in der Karte und zurück.
- **Eigene Namen statt Nummern:** `nenne mein_oger = monster.oger` gibt einem Ding des Spiels einen eigenen Namen, mit derselben Hilfe und Prüfung. Die Vorlage zeigt in `skripte/spielressourcen.abt`, welche Namen es gibt.
- **Die Prüfung** findet Tippfehler, fehlende Bilder, unerreichbare Truhen, Unbenutztes wie Felder, Kämpfe oder Namen ohne Wirkung und vieles mehr, ohne dass jemand spielt.
- **Das automatische Durchspielen** zeigt, ob dein Abenteuer lösbar ist. Tests können auf einem gemeinsamen Anfang aufbauen und Kämpfe wirklich auswürfeln.
- **Das Protokoll** zeigt beim Spielen, was im Abenteuer geschieht: Ereignisse, Antworten, jeden Würfelwurf mit Zielwert, Attacke, Parade und Schaden im Kampf. Ein Klick springt an die Stelle im Skript.
- **Im Browser** geht es auch ohne Installation von VS Code: Spiel und Editor nebeneinander, Bilder per Ziehen hochladen, Ergebnis als ZIP.
- **Eine KI kann mitschreiben:** Die Mühle entstand aus einer Geschichte von einer Seite, siehe [Mit KI schreiben](docs/dsa-script/mit-ki.md).

## Abenteuer zum Anschauen

| Ordner | Was es zeigt |
|---|---|
| [vorlage](abenteuer/vorlage/) | das kleinste vollständige Abenteuer, zum Kopieren: Dorf, Keller mit Kämpfen, Truhe, Rätsel, Zauber, Begleiter und eigenes Monster |
| [muehle](abenteuer/muehle/) | Dorf, Weg und Dungeon, mehrere Lösungen |
| [sonnenkoenig](abenteuer/sonnenkoenig/) | ein Dungeon mit Rätsel und eigenen Wänden aus PNG |
| [suedweg](abenteuer/suedweg/) | eine eigene Stadt und ein neuer Weg ab Thorwal |
| [schicksalsklinge](abenteuer/schicksalsklinge/) | das ganze Originalspiel als Skript |

## Weiterlesen

- **Wie das Projekt entstand:** [die Geschichte in zwölf Bildern](docs/story.md)
- **Kurz und für Einsteiger:** [das Wiki](https://github.com/Ralf1108/Schicksalsschmiede/wiki), Schritt für Schritt mit Bildern
- **Fragen, Ideen, eigene Abenteuer vorstellen:** [Diskussionen](https://github.com/Ralf1108/Schicksalsschmiede/discussions). **Fehler melden:** [Issues](https://github.com/Ralf1108/Schicksalsschmiede/issues)
- **Abenteuer schreiben:** [Anleitung zu DSA Script](docs/dsa-script/README.md)
- **Einrichten:** [Installieren](docs/installieren.md), auch zum Selbstbauen und für die Browser-Fassung
- **Die Erweiterung für VS Code:** [was sie kann](editor/vscode/README.md)
- **Am Spiel selbst arbeiten:** [Übersicht für Entwickler](docs/README.md)

## Herkunft und Rechte

- Dieses Repo ist ein Fork von [MeowMuhMuhCow/schicksalsklinge](https://github.com/MeowMuhMuhCow/schicksalsklinge), dem rekonstruierten Quelltext des Spiels. Ohne diese Arbeit und das Projekt Bright-Eyes, auf dem sie aufbaut, gäbe es das hier nicht. Dank und Einzelheiten: [README des Hauptprojekts](README_HAUPTPROJEKT.md).
- **Spieldaten sind nicht enthalten.** Du brauchst eine eigene Kopie des Spiels, etwa [von GOG](https://www.gog.com/game/realms_of_arkania_1_2).
- Die [Webseite](https://ralf1108.github.io/Schicksalsschmiede/) zählt Besuche anonym und ohne Cookies mit [GoatCounter](https://www.goatcounter.com).
- Lizenz: [LICENSE](LICENSE), Rechte Dritter: [RECHTE.md](RECHTE.md).
