# Neues in DSA Script für VS Code

## 0.9.5 (28.12.2026)

Nichts zum Umstellen.

**Spiel**
- Ohne Tonausgabe startet das Spiel jetzt stumm. Bisher startete es gar nicht.

**Webseite**
- Safari: Der Knopf „Löschen“ im Editor war verdeckt.
- Safari: Dateien, die du auf die Seite ziehst, liest sie zuverlässiger.
- Das Spiel beenden, während die Seite gerade sichert, löst keinen Fehler mehr aus.

## 0.9.4 (28.12.2026)

Auf dem Stand des Hauptprojekts, Version 1.5w mit nativ 1.9. Nichts zum Umstellen.

**Spielstände eigener Abenteuer (Fehler behoben)**
- Eigene Abenteuer speicherten im Ordner der Schicksalsklinge und überschrieben dort die Namen ihrer fünf Plätze. Nach einem Neustart fehlte der Stand des Abenteuers in seiner Liste. Jetzt hat jedes Abenteuer wirklich seinen eigenen Ordner.
- Stände am falschen Platz ziehen beim nächsten Start des Abenteuers um, und die Schicksalsklinge findet ihre wieder. Gelöscht wird nichts.

**Spiel**
- Ohne VS Code gestartet, läuft das Original in C. Eigene Abenteuer stehen im Startmenü unter „Sonderoptionen“ → „Skript-Modus“.
- Viele Schreibfehler in den Texten des Originals sind berichtigt, ebenso die Magieresistenz von 19 Gegnern und die Karte des Totenschiffs. Deine Spieldateien bleiben unverändert, das Spiel legt eine berichtigte Kopie zu den Spielständen.
- Mit einer eigenen Musikdatei läuft auf Schiffsreisen das Schiffsstück. F10 schaltet zwischen CD-Musik, General MIDI, AdLib und aus um.
- Die Heldenerschaffung würfelt wie das Original: „Neue Werte“ ergab bisher etwas zu gute Helden, und jede Zaubersteigerung gelang. Gaukler und Zwerge haben die richtigen Mindestwerte. Vorhandene Helden bleiben, wie sie sind.
- Laufen geht auch mit W, A, S und D.
- Der Mauszeiger hält am Bildrand an.
- Ohne die Erweiterung gestartet, liegen Spielstände jetzt immer in `Spielstaende` neben dem Programm. Vorhandene kopiert das Spiel beim ersten Start dorthin.
- Unter Windows konnte das Spiel Änderungen an Dateien übersehen, wenn es den Ordner beobachtet.

**Webseite**
- Spielstände als ZIP sichern und einspielen, zum Beispiel vom PC aufs Handy.
- Probenlog neben dem Spiel: jede Probe mit allen Würfeln, mit Filter und Suche.
- Lautstärke und Vollbild, auf dem Handy hinter „Mehr“.
- Die Dateien des Originalspiels gehen auch als ZIP. Am PC lassen sich Spielordner, Abenteuer und Spielstände auf die Seite ziehen.

## 0.9.3 (24.12.2026)

Zweite Durchsicht. Nichts zum Umstellen.

**Spiel**
- Speichern ersetzt den alten Spielstand erst, wenn der neue ganz geschrieben ist. Bei voller Platte blieb bisher eine unbrauchbare Datei zurück, jetzt bleibt der alte Stand, und die Helden verlieren keine Abenteuerpunkte.
- Unter Windows konnte ein Virenscanner oder Cloud-Abgleich das Ersetzen einer Datei stören, und sie fehlte danach ganz.
- Lässt sich die Gruppe am Ende eines Abenteuers nicht aufheben, sagt es das Spiel. Bisher bot es dann die Helden eines früheren Durchgangs für den Original-Spielstand an.
- Neu laden: Lassen sich die Merker nicht sichern, läuft die alte Fassung weiter. Bisher konnte ein alter Stand der Merker zurückkommen.
- Neue Hausbilder und Wandbilder erscheinen im laufenden Spiel von selbst, bisher erst nach F9.
- Ein beschädigtes Bild beendet das laufende Spiel nicht mehr, es zeigt Ersatz.
- Der Name eines Dungeons wechselt mit der Sprache.

**Prüfung**
- Benutzte Häuser in `bilder/gebaeude/` heißen nicht mehr „ungenutzt“, wenn `ressourcen.json` nichts aus `bilder/` nennt.
- Bricht die Prüfung ab, zeigt die Erweiterung das und nicht „in Ordnung“.

**Webseite**
- Kann der Browser deine Änderungen nicht speichern, warnt der Editor und bietet sie nach dem Ende als ZIP an.
- „Spiel starten“ blieb ohne Meldung wirkungslos, wenn der Browserspeicher einmal nicht antwortete.
- Das Original eines bearbeiteten Abenteuers bleibt in der Liste. Neuer Titel und `ergänzt` gelten auch für den gemerkten Stand.
- ZIP aus dem Windows-Explorer: Umlaute in Dateinamen stimmen. Beschädigte und mit Passwort geschützte ZIPs nennt die Seite beim Namen.
- Ein Absturz heißt Absturz und nicht „beendet“.
- Tablet hochkant: Editor oben, Spiel darunter, beide in voller Breite. Handy hochkant: Der Editor beginnt mit dem Text, ☰ zeigt die Dateien.

## 0.9.2 (24.12.2026)

Eine Durchsicht von Spiel, Erweiterung und Webseite. Nichts zum Umstellen.

**Spiel**
- Helden zurück in den Original-Spielstand: Die Sicherung `.BAK` konnte in seltenen Ordnern den neuen statt den alten Stand enthalten. Hatte ein Held dort mehr Erfahrung, etwa nach einmal Speichern, fehlte der Spielstand ohne ein Wort in der Liste. Jetzt fragt das Spiel nach.
- Lassen sich die Merker nicht speichern, etwa weil die Platte voll ist, bleibt der alte Spielstand stehen.
- Ein angezeigter Text war danach manchmal nicht mehr `=` demselben Text im Skript.
- `gegenstandsname()` geht auch bei eigenen Gegenständen, ihr Name erscheint nicht mehr doppelt.
- Ein Ort mit dem Plan des Spiels behält nach dem Laden, was erkundet ist.
- Die Prüfung meldet `dungeon` mit falscher Nummer, Felder neben der Karte und Würfel mit 0 Seiten. Viele lange, unübersetzte Texte brachten sie zum Absturz.
- Beim Entfernen oder Umsortieren eigener Gegenstände warnt sie nicht mehr falsch: Alte Spielstände finden sie über den Namen.

**Erweiterung**
- Umbenennen und Verweise beachten Text, der noch nicht gespeichert ist.
- `Als Spielbild umrechnen` und die Häuser als Vorlage überschreiben nichts mehr ohne Rückfrage. Schreibfehler nennen die Datei.
- `Als ZIP` fragt nach, wenn die Prüfung nicht laufen konnte.
- Pfade mit Zeichen, die das Spiel nicht lesen kann (etwa „Ł“), meldet die Erweiterung vor dem Start.

**Webseite**
- Spielstände gehen nicht mehr verloren, wenn das Spiel in zwei Tabs offen ist oder der Spielordner noch einmal gewählt wird.
- Mehrere bearbeitete Abenteuer nebeneinander, bisher merkte sich der Browser nur eines.
- Handy: größeres Steuerkreuz, „Menü“ und „Beenden“, im Querformat ein größeres Bild, Dateiliste zum Ausblenden.
- Editor: „Löschen“, neue Dateien kommen in den richtigen Ordner.

## 0.9.1 (24.12.2026)

Helden wandern zwischen der Schicksalsklinge und eigenen Abenteuern, hin und zurück. Nichts zum Umstellen, alte Abenteuer laufen unverändert.

- **Helden aus der Schicksalsklinge mitbringen:** `HELDEN ÜBERNEHMEN` beim Start eines Abenteuers bietet jetzt auch Spielstände der Schicksalsklinge an, auch die des Originals im Spielordner. Sie werden nur gelesen.
- **Und zurück:** Nach dem Abenteuer bietet die Schicksalsklinge beim Laden `HELDEN ZURÜCKHOLEN` an, mit Erfahrung, Steigerungen, Gegenständen und Geld.
- **Auch fürs Original:** Am Ende eines Abenteuers fragt das Spiel, ob es die Helden in einen Spielstand der Schicksalsklinge schreiben soll, den auch das Original unter DOSBox lädt (mit der Fassung von GOG geprüft). Die alte Datei bleibt als `.BAK`.
- **Befehl `Schicksalsklinge spielen`:** startet das Hauptspiel aus VS Code, mit demselben Ordner für Spielstände.
- **`stufe 3`** in `start.abt`: für Helden ab dieser Stufe. Zu schwache nennt das Spiel beim Start, gesperrt wird niemand.

## 0.9.0 (23.12.2026)

Die Sprache ist auf naheliegende Schreibfehler durchgesehen: Was früher still das Falsche tat, meldet jetzt die Prüfung und nennt die richtige Schreibweise. Mehrere Brüche, siehe **Bruch**: Ältere Abenteuer müssen umgestellt werden, die Prüfung nennt jeweils die neue Form.

- **Texte mit `=` und `+`:** `wenn eingabe_text() = "Rabe"`, groß und klein zählt nicht. Genau vergleicht `exakt_gleich(a, b)`. `ausgabe "Hallo " + name(held)` verbindet, auch mit Zahlen. **Bruch:** `gleich()` und `verbinde()` entfallen.
- Die Hilfe zu `zeit`, `zeit_bis`, `stunden`, `minuten` und `tage` nennt die Schritte der Uhr: 1 Minute = 90.
- **Texte im `merker`:** `merker losung = "Rabe"`, sie stehen im Spielstand. `tests.json` prüft sie: `"prüfe": {"losung": "Rabe"}`.
- **Kämpfe mit Namen:** `"name": "räuber"` in der Karte, im Skript `kampf(kämpfe.räuber)`. Die `nummer` darf dann fehlen. Mit Vorschlägen, Hilfe, F12 und Umbenennen.
- `gebäude "Name" einmal`: der Block läuft nur beim ersten Betreten.
- Truhe: `geld dukaten(1) + silber(5)`, auch gewürfelt: `geld dukaten(1W6)`.
- **Bruch: `nimm` heißt `nimm_held`** und nennt den Gegenstand statt einer Platznummer: `nimm_held(held, gegenstände.seil)`. Mit einem Platz, `nimm_held(held, plätze.kopf)`, nimmt es weg, was dort liegt. Die Plätze haben Namen, der Editor schlägt sie vor. Landet die Nummer eines Platzes über eine Variable, eine Schleife, eine Funktion oder einen Merker dort, wo ein Gegenstand stehen muss, meldet es die Prüfung.
- **Proben sind ja oder nein:** `wenn talentprobe(held, talente.klettern, 0)` heißt „wenn sie gelingt“, ebenso `eigenschaftsprobe` und `zauberprobe`. Vorher galt das auch bei misslungener Probe. `> 0` geht weiter. **Bruch:** Der Wert -99 für einen Patzer ist weg, dafür gibt es `war_patzer()`, gleich nach der Probe zu fragen. Es stimmt auch bei Zaubern sowie Schuss- und Wurfwaffen, wo das Spiel nie -99 lieferte.
- **Bruch: Fehler, wo ein Vergleich fehlt:** `wenn besitzer(...)` übersah den ersten Helden, jetzt `>= 0`. Ebenso `zeit 5` und `zeit_bis 8` ohne `stunden()` oder `minuten()` und `dialog` ohne `mit_gesicht` oder `ohne_gesicht`.
- Meldungen für Anfänger: `==`, `&&`, `else`, `if`, `ja`, ein Doppelpunkt am Zeilenende, falsche Anführungszeichen, vergessene Gruppe (`seil` statt `gegenstände.seil`) und vieles mehr nennen, wie es richtig heißt. Nach einem Fehler folgt keine zweite, falsche Meldung mehr.
- `tests.json`: `"proben": "patzer"` lässt jede Probe mit einem Patzer misslingen. Die Vorgaben gelten jetzt auch für Zauber, und `war_patzer()` hängt dabei nicht mehr vom Zufall ab. Die Mühle zeigt es beim Schleichen.
- Hinweis bei einem Dungeon, aus dem nichts hinausführt.
- Die Prüfung nimmt nur noch `dsa_script 0.9` an, wie das Spiel selbst.

## 0.8.2 (21.12.2026)

- Die mitgelieferten Beispiele enthalten jetzt auch ihre JPG-Bilder, etwa `vorne.jpg` und `seite.jpg` des Stellmachers in der Mühle. So lassen sich die Hausbilder auch dort neu rechnen.

## 0.8.1 (21.12.2026)

JPG in den Werkzeugen, die Häuser des Spiels als Vorlage, feine Hausbilder passen jetzt ins Spiel. Nichts an der Sprache, alte Abenteuer laufen unverändert.

- Die Mühle hat ein drittes eigenes Haus, das des Stellmachers, aus zwei JPGs einer KI.
- **JPG:** Rechtsklick auf ein JPG oder PNG, `Als Spielbild umrechnen`: wählt die Art (Ortsbild, Porträt, Gegenstand, Landkarte) und schreibt daneben ein PNG in Größe und Farben des Spiels, ohne Python. Die Hausbilder nehmen auch `vorne.jpg` und `seite.jpg`. Im Abenteuer und im Spiel bleibt es bei PNG.
- Der Befehl heißt jetzt „Hausbilder aus vorne und seite rechnen“, denn beide dürfen PNG oder JPG sein.
- Hausbilder: Sind die Bilder für das Spiel zu fein (gepackt über 64.000 Bytes, das Spiel liest dann nicht), fasst das Werkzeug ähnliche Farben nebeneinander zusammen und meldet es, zuerst in den kleinen und schrägen Bildern, die großen Ansichten von vorn zuletzt. Vorher fiel das erst der Prüfung auf.
- **Häuser des Spiels als Vorlage:** Rechtsklick auf `bilder/gebaeude`, `Häuser des Spiels als Vorlage auspacken`. Legt `vorlage_steinhaus` bis `vorlage_ziegeldach` an, je mit den 20 Bildern und `vorne.png`/`seite.png` zum Übermalen, aus dem eigenen Spiel. ZIP und Git lassen `vorlage_*` aus.

## 0.8.0 (20.12.2026)

Eigene Häuser: jede Stadt kann Gebäude mit eigenem Aussehen haben, ein Haus entsteht aus zwei Bildern. Ein Bruch, siehe **Bruch**: wer in 0.7.0 `"haus"` am Gebäude schrieb, stellt auf `"aussehen"` um. Die Prüfung nennt das neue Wort.

- F5 startet das Spiel aus jeder Datei des Abenteuers, auch wenn ein Bild offen ist. Vorher kannte die Erweiterung nur den Texteditor, bei einem Bild geschah nichts.
- **Eigene Gebäudearten und Aussehen:** In `allgemein/gebaeudearten.json` stehen eigene Arten wie `"mühle": {"wie": "sonder", "aussehen": "muehle"}`, im Stadtplan als `"art": "gebäudearten.mühle"`. Ein Aussehen ist eines der vier Häuser des Spiels (`aussehen.steinhaus`, `.blockhaus`, `.fachwerk`, `.ziegeldach`) oder ein Ordner mit eigenen Bildern in `bilder/gebaeude/`. Bis zu 16 eigene in einer Stadt, die anderen Häuser behalten ihr Aussehen. Wohnhäuser mit eigenem Aussehen bekommen einen Kleinbuchstaben von `e` bis `z`. Vorschläge, Hilfe und F12 dazu im Editor. Beispiel: die Mühle in „Die Mühle am Schwarzbach“.
- **Bruch:** `"haus": 1` bis `4` am Gebäude heißt jetzt `"aussehen": "aussehen.steinhaus"` (`blockhaus`, `fachwerk`, `ziegeldach`). Die Prüfung nennt das neue Wort.
- **Hausbilder aus zwei Bildern:** `vorne.png` (Seite mit der Tür) und `seite.png` (die anderen Seiten) in `bilder/gebaeude/<name>/`, dann Rechtsklick auf den Ordner, `Hausbilder … rechnen`. Daraus werden alle 20 Bilder, auch die kleineren und schrägen. Farben werden die Hausfarben. Das Haus füllt das ganze Bild, das Dach als Streifen oben: schräg zeigt das Spiel jedes Haus als volles Viereck, ein Bild mit durchsichtigen Stellen oben meldet das Werkzeug. Ohne VS Code: `node editor/vscode/hausbilder.js <Ordner>`. Beispiel: das Haus der Kräuterfrau neben der Mühle.
- Im Browser gehen Bilder jetzt bis drei Ordner tief (`bilder/gebaeude/muehle/`).
- Neu für `nutzt intern`: `landweg()` liefert den Landweg, auf dem die Gruppe reist (`landwege.*`, 0 = keiner). Die Schicksalsklinge entscheidet damit selbst, dass Ereignis 71 auf Oberorken–Felsteyn der Kräuterplatz ist. Das Basissystem kennt keinen Ort, Kampf, Weg oder Monster des Abenteuers mehr.

## 0.7.0 (18.12.2026)

Die Sprache ist durchgesehen und an sieben Stellen einfacher und einheitlicher. Eigene Abenteuer aus 0.6.5 müssen umgestellt werden, siehe die Punkte mit **Bruch**. Die Prüfung nennt bei jeder alten Form die neue.

- Dungeon mit einer Ebene: Auch im Skript reicht x,y: `stelle 8,7`, `eingang 8,9, nord`, `ausgang 8,10`, `truhe 1,1`. Bei mehreren Ebenen sagt die Prüfung, dass die Ebene fehlt.
- Felder mit Namen gehen jetzt überall: `kartenfeld_setze geheimwand, kartenarten.gang`, `kartenfeld(schatz)`, `versetze_stadt dorf, dorf.brunnen, nord`, im Block des eigenen Dungeons oder Orts ohne den Namen davor (`springe schatz, nord`). Auch in `loesung.json` und `tests.json`: `"geh": "spinnen"`, `"stadt": "brunnen"`, `"hinein"`, `"truhe": "kiste"`.
- Truhe: `geld dukaten(2)` und `geld silber(25)` statt Heller abzuzählen.
- **Umlaute überall:** Feste Namen stehen in Vorschlägen, Hilfe und Doku mit Umlauten (`gegenstände.knüppel`, `talente.sinnesschärfe`, `monster.räuber_stufe_2`). Die Prüfung schreibt in ihren Meldungen Namen so, wie man sie schreibt, auch eigene (`rätsel_gelöst`). `ae`, `oe`, `ue` gelten weiter als dasselbe, umzustellen ist nichts. Vorlage und Beispiele sind umgestellt.
- **Bruch: in `tests.json` heißt `"pruefe"` jetzt `"prüfe"`.** Das Werkzeug sagt es beim Durchspielen.
- **Bruch: Gegner und Beute in den Karten heißen wie im Skript,** mit der Gruppe davor: `"gegner": ["monster.oger"]`, `"beute": ["gegenstände.heiltrank"]`. Die Prüfung nennt bei der alten Form den neuen Namen.
- **Bruch: `kampf()` liefert einen Namen,** `kampfausgang.gewonnen`, `.verloren` oder `.geflohen` (selten: `.abgebrochen`, wenn der Spieler mitten im Kampf lädt oder das Spiel verlässt). `wenn kampf(2)` ohne Vergleich und der Vergleich mit einer nackten Zahl sind Fehler: `wenn kampf(2) = kampfausgang.gewonnen`.
- **Bruch: Werte eines Helden hängen am Namen.** `wer.le`, `wer.ae`, `wer.typ`, `wer.talent[talente.klettern]` statt `held.le[wer]` und `held.talent[wer, talente.klettern]`. `wer` ist der Name, der den Helden hält, er darf heißen, wie man will. Der Editor schlägt nach dem Punkt die Werte vor. Die alte Form meldet die Prüfung mit der neuen.
- **Bruch: `wände` und `häuser` statt `bilder`.** Im Dungeon `wände stein` (auch als Block), im Ort der Block `häuser`, im Stadtplan `"häuser": "ordner"`. `bilder` bleibt für die Gruppe `bilder.x` und den Ordner.
- **Bruch: `bleibt_draußen` statt `zurück 1` im Block `gebäude`.** Bei Gebäuden der Art `sonder` steht am Ende nichts mehr, die Gruppe bleibt dort von selbst draußen, und `"nummer"` braucht es nicht mehr.
- Ausgang eines Dungeons mit einem Eintrag: `"t": {"name": "treppe", "art": "ausgang"}` unter `felder`. `tore` und die Zeile `ausgang` im Skript braucht es dafür nicht mehr, sie gehen weiter.
- `kampfplatz` ist freiwillig und geht mit Namen: `"kampfplatz": "kampfplätze.dungeon_gewölbe"`, mit Vorschlägen und Hilfe. Ohne Angabe nimmt das Spiel im Dungeon einen Raum, sonst Gelände.
- Kampf im Dungeon: `flucht` und `fluchtblick` sind freiwillig. Ohne `flucht` flieht die Gruppe auf das Feld, von dem sie kam. `fluchtblick` braucht nur, wer ein Feld nennt, das kein Nachbarfeld des Kampfs ist.

## 0.6.5 (17.12.2026)

Eigene Abenteuer aus 0.6.4 müssen umgestellt werden, siehe die Punkte mit **Bruch**. Die Prüfung sagt bei jeder Stelle, was zu tun ist.

- **Bruch: `marken` in den Karten heißt `felder`, die Art darin `art` statt `feld`.** Links steht ein Buchstabe aus dem Plan oder neu die Lage: `"5,2": "spinnen"` (Ebene,x,y nur bei Dungeons mit mehreren Ebenen; bei einer Ebene auch `"feld": [x, y]`), ganz ohne Buchstaben im Plan. Der Name gilt überall, wo ein Feld steht, etwa `"feld": "spinnen", "flucht": "vor_den_spinnen"` bei Kämpfen. Steht noch `marken` da, sagt die Prüfung, was umzustellen ist. Die Vorlage benennt so ihre Kampffelder.
- Neue Hinweise für Unbenutztes: `zahl` und `nenne`, die niemand benutzt (nicht in einer Datei nur mit Namen wie `spielressourcen.abt`), Felder mit Namen, die nichts bewirken, eigene Monster, die nirgends kämpfen, eigene Gegenstände, die nie vorkommen, und Begleiter, die nie dazukommen.
- `nutzung.json` zählt nur noch, was im Spiel wirkt: `nenne` und reine Zuweisungen wie `x = talente.klettern` zählen nicht, ein eigener Name aus `nenne` zählt dort, wo er wirkt. Das steht auch im Hinweis oben in der Datei.
- Editor im Browser: Die Hilfe neben der Vorschlagsliste ist von Anfang an offen.
- Vorschlagsliste: Der markierte Name (`monster.oger`, `gegenstände.seil`, eigene Namen aus `nenne`) zeigt rechts daneben dieselbe Hilfe wie die Maus darüber, mit Werten und Bildern aus den Spieldateien. Sieht man nur die Namen, blendet Strg+Leertaste (noch einmal) die Hilfe ein, VS Code merkt sich das. Im Editor im Browser ist die Hilfe neben der Liste gleich offen.
- Neu: `nenne mein_oger = monster.oger` gibt einem Ding des Spiels einen eigenen Namen. Er bekommt dieselbe Hilfe mit Bild und dieselbe Prüfung wie der Name des Spiels und zählt in `nutzung.json` mit. **Bruch:** `zahl` nimmt nur noch Zahlen, `zahl x = monster.oger` meldet die Prüfung und nennt `nenne`. Die Vorlage benutzt `nenne` in `skripte/spielressourcen.abt`.
- **Bruch: `andere/test.json` heißt `andere/tests.json`.** Darin stehen mehrere Tests. Liegt noch eine `test.json` da, sagt das Werkzeug beim Durchspielen, wie sie heißen muss.
- Vorlage: `hilfe_ansehen.abt` heißt jetzt `skripte/spielressourcen.abt` und wird geladen. Statt Kommentaren gibt sie Namen des Spiels mit `nenne` eigene Namen, mit Farbe und Hilfe im Editor, je Gruppe ein Beispiel, wie man sie benutzt.
- **Bruch: weitere Skripte in `skripte/`.** Oben im Abenteuer liegt nur `start.abt`, alle anderen `.abt`-Dateien kommen nach `skripte/`. `lade "name"` bleibt gleich und liest `skripte/name.abt`. Liegt ein Skript noch oben, sagt die Prüfung, wohin es gehört. Im Browser legen neue und hochgeladene Skripte sich selbst dort ab.
- **Felder mit Namen im Editor:** Nach `stelle ` und `truhe ` schlägt der Editor die Felder der Karte des Orts oder Dungeons vor. F12 springt von `stelle fackel` zum Namen in `orte/keller.json` und von dort zum Block, auch von `"feld": "treppe"` zum Namen. Umschalt+F12 zeigt alle Stellen, die Maus Buchstabe, Lage und Block. Strg+Klick auf den Buchstaben unter `felder` springt ins Feld im Plan und markiert es, umgekehrt springt Strg+Klick auf ein Zeichen im Plan zu seinem Namen. Die Hilfe zu einem Zeichen im Plan verlinkt die Liste aller Zeichen.

## 0.6.4 (17.12.2026)

Eigene Abenteuer aus 0.6.3 müssen umgestellt werden, siehe die ersten drei Punkte. Die Prüfung sagt bei jeder Stelle, was zu tun ist.

- **Bruch: feste Ordner im Abenteuer.** Karten liegen in `orte/`, Texte, Namen, Ressourcen und Kämpfe in `allgemein/`, Lösung und Tests in `andere/`, `versionen.json` und `nutzung.json` in `meta/`. Die `.abt`-Dateien bleiben oben. Liegt eine Datei am falschen Ort, sagt die Prüfung, wohin sie gehört. Eigene Abenteuer bitte umräumen.
- **Bruch: `"feld"` einer Marke als Wort:** `gang`, `tür`, `säule`, `truhe`, `geheimwand`, `treppe_hinab`, `treppe_hinauf` statt `.`, `D`, `B`, `C`, `G`, `v`, `^`. Der Editor bietet sie zur Auswahl an und erklärt jedes.
- **Bruch: `genus` statt `artikel`** bei Gegenständen und Monstern: `genus männlich`, `weiblich` oder `sächlich`, das grammatische Geschlecht des Namens.
- Neuer Befehl `gehört_zur_gruppe(held, gruppe)`: auf dem Platz steht ein Held, und er gehört zu dieser Gruppe, auch tot. Ersetzt `held.typ[held] != typen.kein und held.gruppe[held] = gruppe`, 21-mal in der Schicksalsklinge.
- Neuer Befehl `kann_zaubern(held)`: 1 für Hexe, Druide, Magier und Elfen. Ersetzt den Vergleich `held.typ[held] < typen.hexe`, in der Vorlage und der Schicksalsklinge. Die Vorlage testet auch einen Helden, der nicht zaubern kann.
- Tests (`andere/test.json`): `"ab": "Name"` im ersten Schritt baut auf einem anderen Test auf. So zweigen mehrere Tests von einem gemeinsamen Anfang ab, die Vorlage zeigt es mit „Im Keller“ und „Kampf ausgespielt“.
- Editor: Die Zeilen in `monster`, `begleiter` und `gegenstand` (`le`, `at`, `pa`, `mu` …) haben die Farbe der übrigen Stichwörter und eine Hilfe unter der Maus, passend zum Block. Ebenso `tempo`, `überfälle` und `proviant`. Ein Test hält fest, dass jedes farbige Stichwort eine Hilfe hat.
- Die Hilfe zu `"feld"` einer Marke sagt, dass im Plan der Buchstabe der Marke bleibt und das Zeichen nur ohne Marke gebraucht wird.
- Tests (`andere/test.json`): `"kampf": "ausspielen"` kämpft wirklich, als Computerkampf mit den Würfeln des Spiels. Die Vorlage hat dafür den Test „Kampf ausgespielt“.
- **Protokoll beim Spielen:** Das Ausgabefenster „DSA Script“ zeigt, was im Abenteuer geschieht: Ereignisse, Fragen mit Antwort, Proben mit Ergebnis, jeder Wurf des Spiels mit Würfel und Zielwert (Eigenschafts-, Talent- und Zauberproben, Attacke, Parade, Schaden jedes Treffers mit Würfeln und RS, Krankheit, Sturz, Überfall …), Kampfbeginn und besiegte Gegner, Gegenstände, Geld, Abenteuerpunkte, Begleiter und eigene Merker. Ein Klick auf `start.abt:72` springt hin. Einstellung `dsaScript.protokoll`.
- Meldungen des Spiels mit Umlauten erscheinen im Ausgabefenster richtig (UTF-8 statt Latin-1).
- `versionen.json` sagt oben unter `hinweis`, dass nur der Herausgeber sie mit `--version-festhalten` schreibt.
- `nutzung.json` ohne Stufe (selten, mittel, oft), nur die Zahl der Stellen.
- Browser-Editor: Dateien als Baum mit Ordnern zum Auf- und Zuklappen.
- **`beute` bei Monstern:** `beute gegenstände.x, gegenstände.y` liegt nach jedem gewonnenen Kampf mit dem Monster bereit. In der Vorlage bringt die Spinnenmutter ein Amulett.
- **Die Vorlage hat einen Begleiter und ein eigenes Monster:** Jorgen, der Knecht der Witwe, kommt mit dem Auftrag und kämpft mit (`begleiter`, `begleiter_kommt`, `begleiter_geht`). Die Spinnenmutter im Ostflügel ist eine Höhlenspinne mit eigenen Werten (`monster`).
- **Hilfe in den Karten:** Die Maus über einem Zeichen im Plan einer Stadt oder in den Ebenen eines Dungeons zeigt das Feld mit seinen Koordinaten und was das Zeichen bedeutet, auch bei Marken und Gebäuden. Ebenso über `"feld": "truhe"` einer Marke, dort schlägt der Editor auch die Zeichen vor.
- **Vorschläge je Block:** In `monster`, `begleiter`, `gegenstand` und `kennt` schlägt der Editor nur die Zeilen vor, die dort gelten.

## 0.6.3 (17.12.2026)

- **Die Vorlage hat einen kleinen Dungeon:** Beim Betreten des Kellers eine Meldung und eine Wahl, eine Fackel zum Aufnehmen und ein Ostflügel mit verschlossener Tür (Einschlagen, Schloss knacken, Foramen), magischen Zeichen für Odem Arcanum, einem Rechenrätsel vor einer Geheimwand, einem zweiten Kampf und einer Schatztruhe. Für die Lösung bleibt er freiwillig.
- Ein neues Abenteuer beginnt immer mit `version 1`.
- Verschlossene Türen: `einschlagen`, `schloss` und `foramen` über 127 öffneten die Tür sofort. Jetzt nimmt das Spiel 127, die Prüfung nennt es.

## 0.6.2 (17.12.2026)

- **Neues Abenteuer: du wählst, wohin.** Vorgeschlagen wird der Ordner, der gerade offen ist. Ein leerer Ordner nimmt das Abenteuer direkt auf, sonst kommt es in einen neuen Ordner darin. „Anderen Ordner wählen …“ geht überallhin. Ohne offenen Ordner erscheint gleich die Auswahl. Der Ordner `DSA-Abenteuer` im Benutzerordner entsteht nicht mehr von selbst für Abenteuer, nur noch für Spielstände des mitgelieferten Spiels. Ebenso bei „Beispiel öffnen“.
- **F5 startet das Spiel, sobald ein Abenteuer offen ist,** auch wenn der Cursor nicht im Editor steht. Vorher griff dann das F5 von VS Code und fragte nach einer Erweiterung zum Debuggen. Läuft das Spiel, fragt F5, ob es neu starten soll.
- Das Projekt heißt jetzt **Schicksalsschmiede**. Links zur Anleitung, zu GitHub und zur Webseite zeigen auf die neuen Adressen. Die Webseite liegt jetzt unter https://ralf1108.github.io/Schicksalsschmiede/, der Knopf „Webseite“ in 0.6.1 führt ins Leere.

## 0.6.1 (17.12.2026)

- Befehl „Abenteuer als ZIP packen“: prüft das Abenteuer und legt ein ZIP daneben, zum Spielen auf der Webseite und zum Weitergeben. Auch als neuer Schritt in der Einführung.

## 0.6.0 (17.12.2026)

- **Läuft ohne Repo:** Prüfung, Vorlage, Beispiele und das Spielprogramm (Windows) sind in der fertigen `.vsix` enthalten. Git, Python, Node und Compiler braucht nur noch, wer am Spiel selbst arbeitet.
- Neue Abenteuer und Spielstände liegen in `DSA-Abenteuer` im Benutzerordner, änderbar mit `dsaScript.abenteuerordner`. Wer das Repo hat, arbeitet weiter dort.
- Befehl „Beispiel öffnen“: drei fertige Abenteuer zum Ansehen, Spielen und Ändern.
- Als inoffizielles Fanprojekt gekennzeichnet, Lizenz GPL 3. Braucht VS Code 1.93 oder neuer.

## 0.5.1 (17.12.2026)

- Hinweis, dass man das Originalspiel braucht, mit Link zu GOG: in der Beschreibung, in der Einführung, in den Einstellungen und in der Meldung, wenn das Spiel nicht gefunden wird.

## 0.5.0 (17.12.2026)

- **Neues Abenteuer anlegen:** Titel eingeben, und ein spielbares Abenteuer liegt bereit. Auch unter Datei, Neue Datei.
- **Einführung** in fünf Schritten, direkt in VS Code (Strg+Umschalt+P, `Einführung öffnen`).
- **Beispiele in der Hilfe** zu den meisten Befehlen und zu allen wichtigen Stichwörtern, mit Link zur passenden Seite der Anleitung.
- Hilfe zu den fertigen Truhenteilen: was `gift`, `bolzen` oder `versteinert` anrichten.
- **F5** startet das Spiel, Umschalt+F5 beendet es. ▶ steht jetzt auch über den JSON-Dateien des Abenteuers.
- Neue Bausteine `begleiter` und `monster`. Der Baustein `funktion` ergab unverändert einen Fehler, weil sein Name schon ein Befehl war.
- Die Links dieser Seiten führen nicht mehr ins Leere.
- Fehlt die Prüfung, kommt die Meldung nur einmal statt bei jedem Speichern, mit Weg zur Anleitung.

## 0.4.0 und früher

Farben, Vorschläge, Hilfe mit Werten und Bildern des Spiels, Verweise, Umbenennen, Prüfung beim Speichern, Spiel starten mit Neuladen.
