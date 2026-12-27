# Installieren

Für Windows. Zum Schreiben von Abenteuern brauchst du nur drei Dinge, kein Git und keinen Compiler.

## Der einfache Weg

1. **Das Spiel:** [Realms of Arkania 1+2 bei GOG](https://www.gog.com/game/realms_of_arkania_1_2) kaufen und installieren. Nötig ist die deutsche Fassung V3.02, nicht die Neuauflage von 2013.
2. **VS Code:** von [code.visualstudio.com](https://code.visualstudio.com/) installieren.
3. **Die Erweiterung:** die Datei `dsa-script-….vsix` von [Releases](https://github.com/Ralf1108/Schicksalsschmiede/releases) laden. In VS Code Strg+Umschalt+P drücken, `VSIX` tippen, „Erweiterungen: Aus VSIX installieren“ (englisch „Extensions: Install from VSIX…“) wählen und die Datei nehmen.

VS Code ist nach dem Einbau oft englisch. Deutsch wird es mit dem „German Language Pack“ (Strg+Umschalt+X, `German` suchen), nötig ist das nicht. Fragt es, ob du den Autoren des Ordners vertraust: Ja, sonst laufen Prüfung und Spiel nicht.

VS Code bietet danach eine kurze Einführung an. Weiter geht es mit [Erste Schritte](dsa-script/erste-schritte.md). Eine neue Fassung baust du genauso ein, deine Abenteuer und Spielstände bleiben.

## Abenteuer weitergeben

In VS Code Strg+Umschalt+P, `Als ZIP`. Das prüft dein Abenteuer und legt die ZIP-Datei neben seinen Ordner. Von Hand geht es auch: den Ordner im Explorer als ZIP komprimieren.

Spielen kann es jeder, der das Originalspiel hat:

- **im Browser, ohne Installation:** auf der [Webseite](https://ralf1108.github.io/Schicksalsschmiede/) erst „Spielordner wählen“ (nur beim ersten Mal), dann „Eigenes Abenteuer als ZIP wählen“, dann starten. Alles bleibt im Browser, nichts wird hochgeladen.
- **in VS Code:** Erweiterung einbauen, ZIP auspacken, den Ordner öffnen, **F5**

## Was nur mit dem Repo geht

Schreiben, Prüfen und Spielen geht mit der Erweiterung allein. Einige Anleitungen nennen Befehle mit `node …` oder `python …`. Die brauchen den Ordner Schicksalsschmiede:

| Was | Befehl | Was du brauchst |
|---|---|---|
| Wandbilder und Bildersatz einer Stadt bauen | `wandbilder.py`, `stadtbilder.py` | Repo holen, Python mit Pillow. Einzelne Bilder (auch JPG) rechnet die Erweiterung um: Rechtsklick, `Als Spielbild umrechnen` |
| Kampfplätze ansehen | `python Nativ/tools/kampfplatz.py` | Repo holen, Python |
| automatisch durchspielen | `node abenteuer/spielen.mjs` | Repo holen, Node, Prüfung gebaut |
| eine herausgegebene Version festhalten | `node abenteuer/pruefen.mjs --version-festhalten` | Repo holen, Node, Prüfung gebaut |

„Repo holen“ ist Schritt 1 unten, „Prüfung gebaut“ Schritt 3. Dein Abenteuer darf bleiben, wo es ist. Statt `abenteuer/mein_abenteuer` gibst du seinen Ordner an, zum Beispiel `"$HOME\Documents\mein_abenteuer"`.

## Selbst bauen

Nur nötig, wenn du am Spiel selbst arbeiten willst oder etwas aus der Tabelle oben brauchst. Geprüft unter Windows 11 am 16.12.2026.

### Was du dafür brauchst

| Was | Wozu | Woher |
|---|---|---|
| Die Schicksalsklinge, **deutsche Fassung** V3.02 | Bilder, Musik und Daten des Spiels | [GOG, „Realms of Arkania 1+2“](https://www.gog.com/game/realms_of_arkania_1_2), nicht die Neuauflage von 2013 |
| Git | das Repo holen | [git-scm.com](https://git-scm.com/) |
| Python 3 | Bauskripte | [python.org](https://www.python.org/), erprobt mit 3.13 |
| Node | Prüfen und Durchspielen in der Konsole | [nodejs.org](https://nodejs.org/), erprobt mit 24 |
| VS Code | der Editor | [code.visualstudio.com](https://code.visualstudio.com/) |
| MinGW, **32 Bit** | baut das Spiel | [WinLibs GCC 16.2, i686 (ZIP, 283 MB)](https://github.com/brechtsanders/winlibs_mingw/releases/download/16.2.0posix-23.1.3-14.0.0-ucrt-r3/winlibs-i686-posix-dwarf-gcc-16.2.0-mingw-w64ucrt-14.0.0-r3.zip) |
| Emscripten | baut die Prüfung und die Browser-Fassung | siehe unten, erprobt mit 7.0.5 |

### Einrichten

**1. Das Repo holen**

```powershell
git clone https://github.com/Ralf1108/Schicksalsschmiede
cd Schicksalsschmiede
```

**2. Das Spiel bauen.** Das ZIP von MinGW auspacken, zum Beispiel nach `C:\mingw32`, und den Ordner `bin` angeben:

```powershell
$env:SCHICK_MINGW_BIN = "C:\mingw32\bin"
python Nativ/bauen_port.py alles
```

Nach etwa einer halben Minute liegt das Spiel in `Nativ\build\SCHICK_PORT.EXE`.

**3. Die Prüfung bauen.** Emscripten kommt in einen Ordner neben dem Repo:

```powershell
git clone https://github.com/emscripten-core/emsdk ..\emsdk
..\emsdk\emsdk.bat install 7.0.5
..\emsdk\emsdk.bat activate 7.0.5
python test/abenteuer/bauen.py
```

Liegt Emscripten woanders, den Ordner vorher angeben: `$env:EMSDK = "D:\emsdk"`.

**4. Die Erweiterung für VS Code einbauen**

```powershell
python editor/vscode/packen.py --einbauen
```

Danach VS Code neu starten. Es bietet eine kurze Einführung an, später findest du sie mit Strg+Umschalt+P, `Einführung öffnen`.

**5. Testen**

```powershell
node abenteuer/pruefen.mjs abenteuer/muehle
```

Steht dort „In Ordnung“, ist alles bereit. Weiter geht es mit [Erste Schritte](dsa-script/erste-schritte.md).

## Wenn das Spiel nicht gefunden wird

Alles sucht im üblichen Ordner von GOG (`C:\Program Files\GOG Galaxy\Games\Realms of Arkania`). Liegt das Spiel woanders:

- **In VS Code:** Strg+Umschalt+P, „DSA Script: Spielordner wählen“. Die Erweiterung fragt beim Start von selbst, wenn sie nichts findet.
- **In der Konsole:** den Ordner mit `SCHICK.DAT` angeben, zum Beispiel `$env:DSA_GAME_DIR = "D:\Spiele\Realms of Arkania"`. Das gilt nur in diesem Fenster, dauerhaft über „Umgebungsvariablen bearbeiten“ in Windows.

## Ohne VS Code starten

```powershell
Nativ\build\SCHICK_PORT.EXE --abenteuer abenteuer\muehle --fenstermodus
```

- Ohne `--abenteuer` startet die Schicksalsklinge im Original (C-Code). Eigene Abenteuer wählst du dann im Startmenü: **„Sonderoptionen“ → „Skript-Modus“**. Dort steht jeder Ordner mit einer `start.abt`, der unter `abenteuer` neben der EXE, im Spielordner oder im Ordner der Spielstände liegt.
- `--skript` startet gleich die Fassung der Schicksalsklinge als Skript. Sie spielt sich wie das Original und steht auch in der Auswahl.
- Spielstände liegen in `Spielstaende` neben der EXE, der Spielordner bleibt unberührt. Beim ersten Start kopiert das Spiel vorhandene Stände von dort. Ein eigener Ordner: `$env:DSA_SAVE_DIR = "D:\Spielstaende"`.

## Im Browser spielen

Einmal bauen, dann einen kleinen Server starten:

```powershell
cd web/editor; npm install; cd ../..      # nur für den Editor im Browser, einmal
python web/bauen_web.py
python -m http.server 8080 --bind 127.0.0.1 -d web/dist
```

1. `http://127.0.0.1:8080/` öffnen.
2. Den Ordner deines Spiels wählen. Die Dateien bleiben im Browser, nichts wird hochgeladen.
3. Ein Abenteuer wählen, dort steht jeder Ordner aus `abenteuer/`. Oder rechts daneben ein eigenes als ZIP.
4. Mit **Live-Edit** steht der Editor neben dem Spiel, siehe [Im Editor](dsa-script/editor.md#im-browser).

## Häufige Meldungen

| Meldung | Was tun |
|---|---|
| `gcc.exe nicht gefunden` | `SCHICK_MINGW_BIN` zeigt nicht auf den Ordner `bin` von MinGW |
| `Zuerst einmal bauen: python test/abenteuer/bauen.py` | Schritt 3 fehlt |
| `Das Spiel liegt nicht in …` | `DSA_GAME_DIR` setzen, siehe oben |
| VS Code: „Der Ordner der Schicksalsklinge ist nicht gefunden“ | „Spielordner wählen“ klicken |
| Windows oder der Virenschutz fragt beim Start des Spiels nach | Das Programm ist nicht signiert. Der Quelltext ist offen, du kannst es auch [selbst bauen](#selbst-bauen) |
| VS Code: „Vorlage und Prüfung fehlen“ | die fertige Erweiterung von [Releases](https://github.com/Ralf1108/Schicksalsschmiede/releases) nehmen |

Linux: Der Bau steht in [Nativ/START_HIER.md](../Nativ/START_HIER.md), mit dieser Fassung ist er nicht geprüft.
