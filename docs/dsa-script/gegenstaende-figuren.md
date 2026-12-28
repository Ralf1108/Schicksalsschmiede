# Eigene Gegenstände, Begleiter und Monster

Ein Abenteuer kann eigene Dinge und Figuren mitbringen. Das Prinzip ist immer gleich:

1. Du nennst ein **Vorbild** aus dem Spiel mit `wie`, zum Beispiel `wie gegenstände.armbrust`.
2. Du schreibst nur auf, was **anders** ist: Name, Gewicht, Lebenspunkte …
3. Alles Übrige kommt vom Vorbild.

| Du willst | Abschnitt |
|---|---|
| ein neues Ding zum Finden, Tragen, Benutzen | [Eigene Gegenstände](#eigene-gegenstände) |
| jemanden, der mitreist und mitkämpft | [Eigene Begleiter](#eigene-begleiter) |
| einen neuen Gegner | [Eigene Monster](#eigene-monster) |
| Helden aus der Schicksalsklinge mitbringen und zurückholen | [Helden mitbringen](#helden-mitbringen) |
| einen Gegenstand ins nächste Abenteuer mitnehmen | [Gegenstände über Abenteuer hinweg](#gegenstände-über-abenteuer-hinweg) |

Alle Vorbilder stehen in [namen.md](namen.md).

## Eigene Gegenstände

```
gegenstand feuerauge "Feuerauge"       # Name im Skript, Name im Spiel (höchstens 25 Zeichen)
  wie gegenstände.kristall             # Pflicht: Bild, Art und Werte kommen von diesem Gegenstand des Spiels
  gewicht 3                            # Unzen, ohne die Zeile wie beim Vorbild
  preis 9000                           # Heller, ebenso
  genus sächlich                       # grammatisches Geschlecht des Namens: männlich, weiblich oder sächlich, ebenso
  benutzbar                            # Benutzen fragt das Skript
  icon ressourcen.feuerauge            # eigenes Bild, 16 x 16, Name aus ressourcen.json

bei neues_spiel
  gib gegenstände.feuerauge

bei gegenstand_benutzt gegenstände.feuerauge
  ausgabe "Das Feuerauge glüht in der Hand."
```

Im Skript heißt er dann `gegenstände.feuerauge`, wie die des Spiels: `gib`, `nimm_held`, `besitzer`, `bei gegenstand_benutzt` und alle anderen Befehle mit Gegenständen.

- **Vom Vorbild** kommen Bild, Art und Werte: Wie eine Waffe trifft, wie eine Rüstung schützt, ob er sich stapeln lässt. Ein Schwert als Vorbild gibt eine Waffe mit eigenem Namen.
- **Benutzen:** Ohne `benutzbar` sagt das Spiel „… kann nicht benutzt werden“, auch wenn das Vorbild eine Wirkung hat. Mit `benutzbar` läuft der Block `bei gegenstand_benutzt`. Kräuter und Tränke als Vorbild wirken wie dieses.
- **Händler** führen eigene Gegenstände nicht. Verkaufen kann man sie zum Preis aus dem Skript.
- **Truhen:** Eigene Gegenstände gehen in `inhalt` wie die des Spiels. Mehr als 20 Dinge in einer Truhe zeigt das Spiel seitenweise.
- **Bild:** Ein eigenes Bild, 16 × 16 Bildpunkte als PNG, mit `icon ressourcen.name` im Block des Gegenstands, siehe [bilder.md](bilder.md#eigene-bilder-und-porträts). Ohne das Bild des Vorbilds.
- **Voller Name:** Jeder eigene Gegenstand heißt auch `gegenstände.<kürzel>.<name>`, etwa `gegenstände.al_anfa.feuerauge`. Unter diesem Namen kennen ihn andere Abenteuer.
- **Nummern** vergibt das Spiel beim Laden. Im Spielstand steht zu jedem eigenen Gegenstand ein Steckbrief mit dem vollen Namen, darüber findet das Laden ihn wieder. Umsortieren und Entfernen schadet alten Spielständen also nicht: Ein entfernter Gegenstand bleibt bei den Helden, so wie er war.

## Eigene Begleiter

```
begleiter pokallos "Pokallos"          # Name im Skript, Name im Spiel (höchstens 15 Zeichen, unten in der Leiste passen 7)
  wie vorlagen.thorwaler               # Pflicht: Werte, Talente, Zauber und Ausrüstung kommen von dieser Vorlage
  gesicht gesichter.zwerg              # Pflicht: Porträt, auch ein eigenes aus ressourcen.json
  geschlecht männlich                  # ohne die folgenden Zeilen wie die Vorlage
  stufe 4
  le 32
  ae 0
  mu 13
  kk 16                                # ebenso kl, ch, ff, ge, in

bei zeit_tag
  wenn nicht begleiter_da(begleiter.pokallos)
    wenn begleiter_kommt(begleiter.pokallos)
      ausgabe "Pokallos schließt sich euch an."
```

| Befehl | Bedeutung |
|---|---|
| `begleiter_kommt(begleiter.pokallos)` | er schließt sich an, auf Platz 7 der Gruppe. 0 = der Platz ist schon besetzt |
| `begleiter_geht "Lebt wohl!"` | der eigene Begleiter geht, mit diesem Abschied. Ohne Text geht er still |
| `begleiter_da(begleiter.pokallos)` | 1 = er ist dabei |

- **Vorlagen** sind die sechs Begleiter des Spiels: `vorlagen.jägerin`, `vorlagen.streunerin`, `vorlagen.magier`, `vorlagen.kriegerin`, `vorlagen.thorwaler`, `vorlagen.streuner`. Von ihr kommen alles, was das Skript nicht nennt, und die Ausrüstung. Zwei eigene Begleiter mit derselben Vorlage gehen nicht gleichzeitig, es gibt ohnehin nur Platz 7.
- **Im Kampf** handelt ein Begleiter selbst, wie im Original. Seinen Namen kann der Spieler nicht ändern.
- **Er bleibt**, bis das Skript ihn gehen lässt, auch über Monate. Geht er und kommt später wieder, ist er so, wie er ging: mit Wunden, Ausrüstung und Stufe.
- **Stufe** setzt die Abenteuerpunkte passend, sonst stiege er gleich auf.
- Den Platz 7 liest das Skript mit einem eigenen Namen: `zahl begleiter_platz = 6`, dann `begleiter_platz.le`, `begleiter_platz.stufe` und die anderen Werte der Helden. Den Namen liefert `name(6)`.

## Eigene Monster

```
monster gubbruz "Ogerfürst"            # Name im Skript, Name im Spiel (höchstens 20 Zeichen)
  wie monster.oger                     # Pflicht: Figur, Angriffe, Zauber und alles Übrige von diesem Monster des Spiels
  le 3W20+40                           # Würfel wie im Spiel: W3, W4, W6, W20, dazu + oder - eine Zahl, oder nur eine Zahl
  ae 0
  mr 2W6
  at 14                                # Attacke, Parade, Rüstungsschutz, Bewegungspunkte: feste Zahlen
  pa 8
  rs 4
  bp 6
  tp 3W6+4                             # Trefferpunkte eines Schlags
  ap 60                                # Abenteuerpunkte beim ersten Sieg über diese Art
  genus männlich                       # grammatisches Geschlecht, sonst wie das Vorbild: „der Ogerfürst greift an“
  beute gegenstände.amulett_einfach, gegenstände.heiltrank   # liegt nach jedem gewonnenen Kampf mit ihm bereit
```

Im Kampf steht es wie die Monster des Spiels, mit `monster.` davor wie im Skript: in der Liste `kämpfe` eines Dungeons oder in `kaempfe.json`, zum Beispiel `"gegner": ["monster.gubbruz", "monster.oger"]`. Eigene Gegenstände gehen dort auch als `beute`.

- **genus:** Das Spiel bildet seine Sätze selbst und braucht dafür den Artikel des Namens: „**der** Ogerfürst greift an“, „Ihr findet **ein** Amulett“. Ohne die Zeile gilt der des Vorbilds, bei einem Oger als Vorbild für „Spinnenkönigin“ käme „der Spinnenkönigin“. Ebenso bei Gegenständen.
- **beute:** Gewinnt die Gruppe einen Kampf, in dem das Monster mitkämpft, kommt seine Beute zu der des Kampfs (`beute` in der Karte), zusammen höchstens 30 Gegenstände. Kämpfen zwei davon mit, liegt sie zweimal da. Höchstens 10 Gegenstände je Monster.

- **Ohne Zeile** gilt der Wert des Vorbilds.
- **Abenteuerpunkte:** Das Spiel merkt sich, welche Arten die Gruppe schon besiegt hat, und gibt beim zweiten Mal nur ein Zehntel. Ein eigenes Monster zählt dabei als sein Vorbild.
- **Nicht möglich:** eigene Figuren und eigene Zauber. Sie kommen vom Vorbild.

## Helden mitbringen

Ohne Wahl beginnt ein Abenteuer mit den Helden des Originals auf Stufe 1. Beim Start bietet das Spiel auch **HELDEN ÜBERNEHMEN** an, wenn es eine Gruppe findet:

- **aus einem anderen Abenteuer**, das mit `abenteuer_ende` zu Ende ging
- **aus einem Spielstand der Schicksalsklinge**, auch des Originals. Gesucht wird im Ordner für Spielstände und im Spielordner

Mit kommen Werte, Stufe, Erfahrung, Talente, Zauber, Geld und alles, was die Helden tragen. Ort, Zeit, Fortschritt und Begleiter bleiben zurück, Zauber und Tränke, die gerade wirken, enden. Hat sich die Gruppe getrennt, kommen alle mit. Der Spielstand wird nur gelesen.

**Für welche Helden?** Das sagt eine Zeile in `start.abt`:

```
stufe 3
```

Ohne sie gilt Stufe 1. Sind Helden schwächer, nennt das Spiel sie beim Start und bietet **TROTZDEM SPIELEN** und **ZURÜCK** an. Gesperrt wird niemand.

**Zurück in die Schicksalsklinge** geht es auf zwei Wegen. Ort, Zeit und Fortschritt bleiben dort jeweils, wie sie waren. Die Helden haben ihre neue Erfahrung, Steigerungen, Gegenstände und ihr Geld.

1. **Gleich am Ende des Abenteuers:** Das Spiel fragt, ob es die Helden in einen Spielstand der Schicksalsklinge schreiben soll. Danach lädt ihn auch das **Original unter DOSBox**. Die alte Datei liegt als `.BAK` daneben, zum Zurücknehmen wieder in `.GAM` umbenennen. Zur Wahl stehen nur Spielstände, in denen dieselben Helden stehen. Haben sie dort mehr Erfahrung als jetzt, fragt das Spiel vor dem Ersetzen nach.
2. **Später, beim Laden:** In unserer Schicksalsklinge **HELDEN ZURÜCKHOLEN** wählen, dann das Abenteuer, dann den Spielstand. Er ändert sich erst, wenn du neu speicherst. Beide Male muss derselbe Ordner für Spielstände gelten. Im Browser ist das immer so, in VS Code auch: dort startet der Befehl **Schicksalsklinge spielen** das Spiel.

Für beide gilt:

- Gefunden werden die Helden an Name, Typ und Geschlecht. Wer nicht in der Gruppe des Spielstands ist, bleibt weg.
- Eigene Gegenstände eines Abenteuers werden zu ihrem Vorbild, das Feuerauge also zu einem Kristall.
- Wer im Abenteuer gestorben ist, kommt tot zurück.

Ein Spielstand aus der Mitte eines Abenteuers lässt sich in der Schicksalsklinge nicht laden: Er steht an einem Ort und in einer Geschichte, die sie nicht kennt.

## Gegenstände über Abenteuer hinweg

Endet ein Abenteuer mit `abenteuer_ende`, legt das Spiel die Gruppe ab. Ein anderes Abenteuer kann sie beim Start mit **HELDEN ÜBERNEHMEN** aufnehmen, mit allem, was sie trägt, siehe [Helden mitbringen](#helden-mitbringen). Begleiter bleiben im alten Abenteuer.

Zu jedem eigenen Gegenstand reist ein **Steckbrief** mit: voller Name, Vorbild, Gewicht, Preis, Name im Spiel und das Bild als die PNG-Datei selbst, nicht umgewandelt. So zeigt das neue Abenteuer ihn richtig, auch ohne das alte. Was **Benutzen** bewirkt, reist nicht mit, denn das hängt an Merkern des alten Abenteuers. Ohne Weiteres ist ein fremder Gegenstand darum ein gewöhnlicher nach seinem Vorbild.

Soll er im neuen Abenteuer etwas können, nennt es ihn mit `kennt`:

```
dsa_script 0.9
abenteuer "Die Mühle am Schwarzbach"

kennt al_anfa.feuerauge "Feuerauge"   # voller Name: Kürzel des anderen Abenteuers und Name
  wie gegenstände.kristall            # Pflicht: so sieht er aus, wenn er ohne Steckbrief kommt
  benutzbar

bei gegenstand_benutzt gegenstände.al_anfa.feuerauge
  ausgabe "Das Feuerauge zeigt euch den Weg."
```

- Bringt die Gruppe ihn mit, gelten Aussehen und Werte aus dem Steckbrief, `benutzbar` und der Block aus diesem Abenteuer.
- Kommt er nicht mit, ist er ein Gegenstand wie aus `gegenstand`: `gib gegenstände.al_anfa.feuerauge` geht auch so.
- Das eigene Kürzel geht nach `kennt` nicht, dafür gibt es `gegenstand`.
- Im Test: Schritt `übernimm`, siehe [testen.md](testen.md#durchspielen).
