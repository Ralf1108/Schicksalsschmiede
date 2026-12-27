# Ein eigenes Abenteuer bauen

Ein Abenteuer ist ein Ordner mit Skripten, Karten und Bildern. Hier steht, was hineingehört und wie aus einer Geschichte ein Abenteuer wird. Zum ersten Ausprobieren besser: [Erste Schritte](erste-schritte.md).

Vorbilder: [abenteuer/muehle/](../../abenteuer/muehle/) (Dorf, Weg, Kreuzung, Dungeon, mehrere Lösungen), [abenteuer/sonnenkoenig/](../../abenteuer/sonnenkoenig/) (ein Dungeon, zwei Ebenen, drei Kämpfe, ein Rätsel) und [abenteuer/suedweg/](../../abenteuer/suedweg/) (eigene Stadt, eigene Wege).

## Aufbau des Ordners

| Datei | Inhalt |
|---|---|
| `start.abt` | **Pflicht**, der Einstieg: Fassung, Titel, Beginn. Kleine Abenteuer stehen ganz darin |
| `skripte/*.abt` | Teile größerer Abenteuer. `start.abt` lädt sie mit `lade "name"`, oben liegt nur `start.abt` |
| `orte/*.json` | Stadtpläne und Dungeonkarten, siehe [daten.md](daten.md). Der Name ist frei, `plan "dorf"` liest `orte/dorf.json` |
| `allgemein/texte_de.json`, `allgemein/texte_en.json` … | freiwillig: alle Texte mit Namen, je Sprache eine Datei, siehe [Texte und Sprachen](texte.md) |
| `allgemein/namen.json` | freiwillig: Namen von Orten, Gebäuden, Personen und Gegenständen, ohne Übersetzung, siehe [Texte und Sprachen](texte.md) |
| `allgemein/kaempfe.json` | freiwillig: Kämpfe außerhalb von Dungeons, siehe [daten.md](daten.md#kämpfe) |
| `allgemein/gebaeudearten.json`, `bilder/gebaeude/<name>/` | freiwillig: eigene Gebäudearten und Häuser mit eigenen Bildern, siehe [daten.md](daten.md#gebäudearten-und-aussehen) und [bilder.md](bilder.md) |
| `bilder/wand/` mit `wand_00.png` … | freiwillig: eigene Wandbilder eines Dungeons, `wände marmor ressourcen.wand`, siehe [bilder-technik.md](bilder-technik.md#wandbilder-der-dungeons) |
| `allgemein/ressourcen.json`, `bilder/` | freiwillig: Namen für eigene Bilder in `bilder/` (Pfade darin vom Ordner des Abenteuers aus, also `"bilder/x.png"`), im Skript `ressourcen.name` bei Ortsbild, Porträt, Gegenstand (`icon`), Landkarte (`karte`) und Wänden, siehe [bilder.md](bilder.md#eigene-bilder-und-porträts) |
| andere Unterordner | freiwillig: je einer ist ein Bildersatz für Städte, siehe [bilder.md](bilder.md#bildersatz-einer-stadt). Ausnahme `quelle/`: Rohmaterial, kommt nicht ins Spiel |
| `meta/versionen.json` | schreibt das Werkzeug: was die Spielstände jeder herausgegebenen Version enthalten, siehe [Neue Version](spielstaende.md). Nicht von Hand ändern |
| `meta/nutzung.json` | schreibt das Werkzeug: wie oft das Abenteuer Talente, Zauber und Eigenschaften nennt, siehe [Talente und Zauber zählen](talente.md). Nicht von Hand ändern |
| `andere/loesung.json`, `andere/tests.json` | freiwillig: Lösung und Tests zum automatischen [Durchspielen](testen.md#durchspielen). Das Spiel liest sie nicht |

Die Ordner sind fest: weitere Skripte nur in `skripte/`, Karten nur in `orte/`, Texte, Namen, Ressourcen und Kämpfe nur in `allgemein/`, Lösung und Tests in `andere/`, in `meta/` schreiben die Werkzeuge. Liegt eine Datei am falschen Ort, sagt die Prüfung, wohin sie gehört. Oben im Ordner des Abenteuers liegt nur `start.abt`.

Mehr braucht es nicht, auch keinen Übersetzungsschritt. Das Spiel prüft alles beim Start und nennt Fehler mit Datei und Zeile.

## Von der Geschichte zum Abenteuer

In dieser Reihenfolge:

1. Orte und Dungeons der Geschichte auflisten, je einen kurzen Namen vergeben.
2. Karten zeichnen (JSON), Felder mit Bedeutung unter [felder](daten.md#felder-mit-namen) benennen.
3. Merker festlegen: Was muss sich das Spiel für später merken? Je Faden der Geschichte einer, mit Stufen 0, 1, 2.
4. Handlung an `stelle`, `gebäude`, `ankunft`, `truhe` und `kampftext` hängen.
5. Ende mit `abenteuer_ende`.
6. Prüfen, Hinweise durchgehen.
7. `andere/loesung.json` (kürzester Weg zum Sieg) und `andere/tests.json` (andere Enden, Nebenwege) schreiben und [durchspielen](testen.md#durchspielen).

## Vorlage

Ein vollständiges kleines Abenteuer: Dorf, Auftrag, Keller, Kampf, Ende. Dazu ein Ostflügel im Keller mit verschlossener Tür, Zauber, Rätsel, zweitem Kampf und Schatz, für die Lösung nicht nötig. Die Dateien in einen neuen Ordner unter `abenteuer/` kopieren und umbauen. Es liegt auch in [abenteuer/vorlage/](../../abenteuer/vorlage/) und wird bei jedem Testlauf geprüft und durchgespielt. Dort liegen außerdem `andere/loesung.json` und `andere/tests.json` als Beispiel zum Anpassen und `meta/versionen.json`, die beim Kopieren wegbleibt: Sie gehört zur Vorlage, siehe [Version festhalten](spielstaende.md#version-festhalten). Dazu kommt `skripte/spielressourcen.abt`: Namen von Monstern, Zaubern, Talenten und anderem zum Nachschlagen, im Editor mit der Maus darüber. Wer sie nicht braucht, löscht die Datei und die Zeile `lade "spielressourcen"`.

`start.abt`, dazu gehören `orte/dorf.json` und `orte/keller.json`. Sie zeigt auch einen eigenen Begleiter (Jorgen) und ein eigenes Monster (die Spinnenmutter), siehe [Gegenstände und Figuren](gegenstaende-figuren.md). Die Texte stehen in `texte_de.json`, im Skript heißen sie `texte.name`, die Namen in `namen.json`, siehe [Texte und Sprachen](texte.md):

```
# Der Keller der Witwe: eine Vorlage für eigene Abenteuer. Karten: orte/dorf.json und orte/keller.json
# Lösung: im Haus der Witwe den Auftrag annehmen, im Keller die Spinnen besiegen, den Ring aus der Truhe holen, zurück zur Witwe.
# Dazu ein Ostflügel im Keller, für die Lösung nicht nötig: verschlossene Tür, Zauber, Rätsel, zweiter Kampf, Schatztruhe.
dsa_script 0.9
abenteuer "Der Keller der Witwe"
version 1
stufe 1                               # für Helden ab dieser Stufe, zu schwache bekommen beim Start eine Warnung
lade "spielressourcen"                # skripte/spielressourcen.abt: Namen des Spiels zum Nachschlagen

beginn dorf, platz, nord

merker auftrag                        # 0 = noch nicht gefragt, 1 = angenommen
merker ring_gefunden
merker zeichen_gelesen                # 1 = Odem Arcanum hat die Zeichen gedeutet
merker rätsel_gelöst
merker im_keller_gewesen
merker fackel_genommen

inhalt schatz = gegenstände.starker_heiltrank, gegenstände.dietriche

begleiter knecht namen.jorgen         # eigener Begleiter: kommt mit dem Auftrag und kämpft mit
  wie vorlagen.thorwaler              # Pflicht: Talente, Zauber und Ausrüstung von dieser Vorlage
  gesicht gesichter.junger_mann
  stufe 2
  le 30
  mu 14
  kk 15

monster spinnenmutter namen.spinnenmutter   # eigenes Monster: Figur und Angriffe von der Höhlenspinne, Werte eigene
  wie monster.höhlenspinne_stufe_2
  le 3W6+18                           # gewürfelt wie im Spiel
  at 10
  pa 5
  rs 3
  tp 1W6+3
  ap 20
  genus weiblich                      # grammatisches Geschlecht des Namens, für die Sätze des Spiels: „die Spinnenmutter greift an“
  beute gegenstände.amulett_einfach   # nach dem Sieg liegt es bereit, mehrere mit Komma

bei neues_spiel
  ausgabe texte.ankunft

funktion witwe(satz)
  gesicht gesichter.alte_frau
  dialog mit_gesicht, namen.witwe_alruna, satz

ort dorf namen.birkenau, 200, 150
  plan "dorf"

  stelle brunnen einmal
    ausgabe texte.brunnen_gerücht

  gebäude namen.haus_der_witwe
    wenn ring_gefunden
      witwe texte.witwe_dank
      ap_jeder 20
      wenn begleiter_da(begleiter.knecht)
        begleiter_geht texte.knecht_abschied
      abenteuer_ende texte.ende
    wenn nicht auftrag
      gesicht gesichter.alte_frau
      antwort = dialog_pflicht(mit_gesicht, namen.witwe_alruna, texte.witwe_bitte, texte.natürlich, texte.ein_andermal)
      wenn antwort = 2
        bleibt_draußen                # sie gehen wieder, ein andermal
      auftrag = 1
      wenn begleiter_kommt(begleiter.knecht)
        ausgabe texte.knecht_kommt
    wenn janein(texte.kellertür)
      dungeon_betreten keller

bei dungeon_betreten keller           # Ereignis: jedes Mal, wenn die Gruppe den Keller betritt
  wenn im_keller_gewesen
    zurück
  im_keller_gewesen = 1
  ausgabe texte.keller_grusel
  antwort = frage(texte.wie_weiter, texte.lauschen, texte.laut_rufen)
  wenn antwort = 1
    held = erster_held()
    wenn talentprobe(held, talente.sinnesschärfe, 0)
      ausgabe format(texte.lauschen_gelungen, name(held))
    sonst
      ausgabe texte.lauschen_nichts
  sonst wenn antwort = 2
    ausgabe texte.rufen

dungeon keller "keller"
  eingang eingang, nord
  wände stein

  stelle fackel                       # etwas finden: aufnehmen oder liegen lassen
    wenn fackel_genommen
      zurück
    wenn janein(texte.fackel_liegt_da)
      wenn gib(gegenstände.fackel)
        fackel_genommen = 1
        ausgabe texte.fackel_genommen
      sonst
        ausgabe texte.kein_platz

  stelle spuren einmal
    held = erster_held()
    wenn talentprobe(held, talente.fährtensuchen, 0)
      ausgabe format(texte.spuren_gefunden, name(held))
      ap_jeder 2
    sonst
      ausgabe texte.spuren_nichts

  kampftext (kampf)                   # vor jedem Kampf, die Namen der Kämpfe stehen in keller.json
    wenn kampf = kämpfe.spinnenmutter
      ausgabe texte.spinnenmutter
    sonst
      ausgabe texte.spinnen_greifen_an

  truhe kiste
    ap 5
    geld dukaten(1)
    beute
      wenn nicht ring_gefunden
        ring_gefunden = 1
        ausgabe texte.ring_in_der_truhe
      sonst
        ausgabe texte.truhe_leer

  # Ostflügel. Die Tür dorthin ist verschlossen (keller.json, "türen"). Das Spiel bietet selbst
  # Einschlagen (Körperkraft), Schloss knacken (Talent Schlösser) und den Zauber Foramen an.

  stelle zeichen                      # ein Zauber: Held wählen, Probe, Astralpunkte
    wenn zeichen_gelesen
      ausgabe texte.zeichen_erloschen
      zurück
    antwort = frage(texte.zeichen_an_der_wand, texte.odem_wirken, texte.zeichen_berühren, texte.weitergehen)
    wenn antwort = 1
      held = wähle_held(texte.wer_zaubert)
      wenn held = -1
        zurück
      wenn nicht kann_zaubern(held)     # Hexen, Druiden, Magier und Elfen zaubern
        ausgabe format(texte.kann_nicht_zaubern, name(held))
        zurück
      wenn held.ae < zauberkosten(zauber.odem_arcanum, 0)
        ausgabe format(texte.zu_wenig_astral, name(held))
        zurück
      wenn zauberprobe(held, zauber.odem_arcanum, 0)
        astral_verlust held, zauberkosten(zauber.odem_arcanum, 0)
        zeichen_gelesen = 1
        ausgabe format(texte.odem_gelungen, name(held))
        gib gegenstände.heiltrank
        ap held, 5
      sonst
        astral_verlust held, zauberkosten(zauber.odem_arcanum, 1)     # misslungen: halbe Kosten
        ausgabe format(texte.odem_misslungen, name(held))
    sonst wenn antwort = 2
      held = erster_held()
      schaden held, würfle(1, 6)
      ausgabe format(texte.zeichen_brennen, name(held))

  stelle tafel                        # ein Rätsel: Zahl eingeben, die Geheimwand (G in keller.json) öffnet sich
    wenn rätsel_gelöst
      zurück
    ausgabe texte.tafel_inschrift
    zahl = eingabe(texte.wie_viele_beine, 2)
    wenn zahl = 30                    # 3 mal 8 und 6
      rätsel_gelöst = 1
      kartenfeld_setze geheimwand, kartenarten.gang
      ausgabe texte.tafel_richtig
      ap_jeder 10
    sonst wenn zahl != -1             # -1 = abgebrochen
      ausgabe texte.tafel_falsch

  truhe schatz
    inhalt schatz
    geld silber(25)                   # ohne dukaten() oder silber() zählt das Spiel in Hellern
    ap 5
```

`allgemein/texte_de.json`:

```json
{
 "notiz": "Alle Texte des Abenteuers, im Skript texte.name. Übersetzungen: texte_en.json und so weiter, was dort fehlt, bleibt deutsch.",
 "ankunft": "Euer Weg führt in ein kleines Dorf. In einem Haus am Platz brennt noch Licht.",
 "brunnen_gerücht": "Am Brunnen hört ihr zwei Mägde flüstern: „Bei der Witwe Alruna rumort es nachts im Keller.“",
 "witwe_dank": "„Mein Ring! Dass ich den noch einmal sehe.“",
 "ende": "Die Witwe bewirtet euch, bis der Morgen graut.\n\nIhr habt das Abenteuer bestanden!",
 "witwe_bitte": "„In meinem Keller sind Spinnen, groß wie Hunde. Und irgendwo da unten liegt mein Ehering. Helft ihr mir?“",
 "natürlich": "„Natürlich.“",
 "ein_andermal": "„Ein andermal.“",
 "kellertür": "Die Kellertür steht offen. Hinabsteigen?",
 "spuren_gefunden": "%s kniet nieder. Klebrige Fäden, ganz frisch. Sie führen nach Westen.",
 "spuren_nichts": "Es knirscht unter euren Füßen, mehr könnt ihr nicht erkennen.",
 "spinnen_greifen_an": "Aus der Dunkelheit glitzern viele Augen. Die Spinnen greifen an!",
 "ring_in_der_truhe": "Zwischen Lumpen und alten Netzen glänzt ein schmaler Goldring.",
 "truhe_leer": "Hier ist nichts mehr zu holen.",
 "haustür_da": "Wir kaufen nichts!",
 "haustür_niemand": "Niemand öffnet.",
 "gerücht_1": "Die Witwe Alruna hat ihren Ehering verloren.",
 "gerücht_2": "Spinnen im Keller? Da hilft nur Feuer, sag ich.",
 "spinnenmutter": "Vor euch richtet sich eine Spinne auf, größer als alle anderen. Die Mutter der Brut!",
 "zeichen_an_der_wand": "In die Wand sind fremde Zeichen geritzt. Sie schimmern bläulich.",
 "odem_wirken": "Odem Arcanum wirken",
 "zeichen_berühren": "Die Zeichen berühren",
 "weitergehen": "Weitergehen",
 "wer_zaubert": "Wer zaubert?",
 "kann_nicht_zaubern": "%s versteht nichts von Magie.",
 "zu_wenig_astral": "%s fehlt die Kraft für diesen Zauber.",
 "odem_gelungen": "%s erkennt einen Schutzzauber. Er erlischt, und aus einer Ritze fällt ein Heiltrank.",
 "odem_misslungen": "%s spürt Magie, mehr nicht.",
 "zeichen_brennen": "Die Zeichen flammen auf und verbrennen %s die Finger.",
 "zeichen_erloschen": "Die Zeichen sind erloschen.",
 "tafel_inschrift": "Auf einer Steintafel steht: „Drei Spinnen laufen hier auf je acht Beinen. Einer vierten fehlen zwei.“",
 "wie_viele_beine": "Wie viele Beine laufen durch den Keller?",
 "tafel_richtig": "Mit einem Knirschen gleitet die Wand neben der Tafel zur Seite.",
 "tafel_falsch": "Nichts geschieht.",
 "keller_grusel": "Modriger Geruch schlägt euch entgegen. Irgendwo tropft Wasser, und an den Wänden hängen graue Schleier aus Spinnweben.",
 "wie_weiter": "Was tut ihr?",
 "lauschen": "Still stehen und lauschen",
 "laut_rufen": "Laut rufen",
 "lauschen_gelungen": "%s hört ein leises Kratzen, weit im Westen. Dort ist etwas.",
 "lauschen_nichts": "Nur das Tropfen des Wassers.",
 "rufen": "Eure Stimmen hallen von den Wänden. Aus der Tiefe antwortet ein Rascheln. Jetzt wissen sie, dass ihr kommt.",
 "fackel_liegt_da": "Neben der Treppe liegt eine alte Fackel. Nehmt ihr sie mit?",
 "fackel_genommen": "Ihr steckt die Fackel ein.",
 "kein_platz": "Ihr habt keinen Platz mehr dafür.",
 "knecht_kommt": "Ein kräftiger junger Mann tritt aus dem Stall. „Das ist Jorgen, mein Knecht“, sagt die Witwe. „Er geht mit euch in den Keller.“",
 "knecht_abschied": "Jorgen nickt euch zu. „Ich bleibe bei der Witwe. Gute Reise!“"
}
```

Die Vorlage bringt dazu `texte_en.json` mit, dieselben Namen auf Englisch. Im Browser erscheint deshalb auf der Startseite die Auswahl „Sprache“. Was in einer Übersetzung fehlt, bleibt deutsch. Wer nur Deutsch braucht, löscht die Datei.

Namen, die das Spiel zeigt (Ort, Gebäude, Personen), stehen in `allgemein/namen.json` und heißen `namen.name`. Auch `dorf.json` und `keller.json` nennen sie so, ebenso die Texte an der Haustür und die Gerüchte:

```json
{
 "notiz": "Namen, die das Spiel zeigt: Orte, Gebäude, Personen, Gegenstände. Im Skript und in den JSON-Dateien namen.name, ohne Übersetzung.",
 "witwe_alruna": "Witwe Alruna",
 "birkenau": "Birkenau",
 "haus_der_witwe": "Haus der Witwe",
 "zur_alten_birke": "Zur alten Birke",
 "krämerladen": "Krämerladen",
 "zum_trockenen_krug": "Zum trockenen Krug",
 "der_keller_der_witwe": "Der Keller der Witwe",
 "jorgen": "Jorgen",
 "spinnenmutter": "Spinnenmutter"
}
```

## Mehrere Dateien

Wird `start.abt` zu lang, teilst du sie auf:

```
dsa_script 0.9
abenteuer "Der Südweg"

lade "thorwal"          # skripte/thorwal.abt
lade "flomersheim"      # skripte/flomersheim.abt
```

- Fassung, `nutzt`, Titel, `kürzel`, `version`, `stufe`, `ergänzt` und `lade` stehen hier und gelten für alle Dateien.
- Andere Dateien dürfen `dsa_script` wiederholen. Eine abweichende Fassung ist ein Fehler, das Abenteuer lädt dann nicht.
- Namen aus einer Datei gelten in allen. Die Reihenfolge ist egal.
- Liegt eine `.abt` im Ordner, die niemand lädt, meldet das Prüfwerkzeug einen Hinweis. Fehlt eine genannte, startet das Spiel nicht.

## Eigenständig oder Ergänzung

Jedes Abenteuer nennt einmal die Fassung der Schnittstelle: `dsa_script 0.9`, siehe [versionen.md](versionen.md).

Mit der Zeile `abenteuer "Titel"` im Skript ist das Abenteuer eigenständig:

- Die Handlung der Schicksalsklinge ist abgeschaltet.
- Beim Start fragt das Spiel „Neu beginnen“ oder „Spielstand laden“. Neu beginnt die Gruppe aus `START___.GAM`, dann läuft `bei neues_spiel`. Gibt es Spielstände der Schicksalsklinge oder beendete Abenteuer, steht dort auch „Helden übernehmen“, siehe [Helden mitbringen](gegenstaende-figuren.md#helden-mitbringen).
- `stufe 3` sagt, ab welcher Stufe das Abenteuer gedacht ist. Zu schwache Helden nennt das Spiel beim Start.
- Spielstände liegen je Abenteuer getrennt in `SPIELSTAND/<Ordnername>`: beim Spiel aus der Erweiterung unter `DSA-Abenteuer\Spielstaende` in deinem Benutzerordner, sonst in `Spielstaende` neben dem Programm oder in `DSA_SAVE_DIR`.
- `merker name` legt eigene Merker an, die im Spielstand stehen.

Einzelne Teile der Schicksalsklinge lassen sich auch ändern, statt ein neues Abenteuer zu bauen: [intern.md](intern.md).

## Starten

| Wo | Wie |
|---|---|
| Browser | Auswahl „Abenteuer“ auf der Startseite. `web/bauen_web.py` nimmt jeden Ordner aus `abenteuer/` mit |
| Windows, Linux | `--abenteuer ORDNER`, sonst Umgebungsvariable `DSA_ABENTEUER`, sonst `ABENTEUER` im Spielordner. Ohne alles startet die Schicksalsklinge im Original, dort im Startmenü „Sonderoptionen“ → „Skript-Modus“, mit `--skript` als Skript aus `abenteuer/schicksalsklinge` |

## Stolperstellen

- Ein Text passt bis 420 Zeichen in ein Fenster, mehr meldet das Spiel beim Laden als Fehler.
- Die Schrift hat nur Großbuchstaben. Klein geschriebene Texte wandelt das Spiel selbst um, „ und “ werden zu seinen Anführungszeichen.
- Eigene Merker, `inhalt` und `einmal` haben keine feste Obergrenze, der Spielstand wächst mit (siehe [grenzen.md](grenzen.md#der-spielstand-keine-grenze-mehr-bei-64-kb)). Ein Merker hält eine ganze Zahl oder einen Text.
- Höchstens 15 Dungeons und 52 Orte, siehe [grenzen.md](grenzen.md).
- Wandbilder als PNG: 58 Stück (bei `stein` 61) genau in den Maßen des gewählten Satzes, zusammen höchstens 63 Farben.
- Die Startgruppe hat schon Ausrüstung dabei, zum Beispiel volle Wasserschläuche.
