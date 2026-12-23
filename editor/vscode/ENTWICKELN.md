# An der Erweiterung arbeiten

Bedienung: [README.md](README.md). Wie das Neuladen im Spiel funktioniert: [live-skript.md](../../docs/live-skript.md).

| Was | Wie |
|---|---|
| Befehlsliste und Hilfe neu | `python Nativ/tools/skript_tabellen.py` schreibt `befehle.json` aus `befehle.txt`, `hilfe/*.json` und `hilfe/beispiele.txt` |
| Test ohne VS Code | `node editor/vscode/test/kern_test.js` |
| Test in VS Code | `node editor/vscode/test/vscode_test.js`, mit `DSA_PROGRAMM=<SCHICK_PORT.EXE>` auch Spiel starten und beenden. Eigenes, leeres Profil |
| Packen und einbauen | `python editor/vscode/packen.py --einbauen`, dann „Developer: Reload Window“ |
| Fertiges Paket für andere | alles committen, dann `python editor/vscode/packen.py --release` (Umgebung wie beim [Desktop-Bau](../../docs/bauen-und-testen.md#desktop-bau)). Prüfen: `DSA_PAKET=editor/vscode/build/dsa-script-<version>.vsix node editor/vscode/test/vscode_test.js` |
| Ohne Einbauen ausprobieren | diesen Ordner öffnen und F5, oder `code --extensionDevelopmentPath=editor/vscode abenteuer/muehle` |

**Aufbau:**
- `kern.js` enthält alles ohne VS Code: Vorschläge, Hilfe, eigene Namen, Verweise, Umbenennen, Meldungen der Prüfung. Den Kern nutzt auch der Editor im Browser (`web/seite/editor.js`).
- `extension.js` verbindet ihn mit VS Code und startet Prüfung und Spiel.
- `anlegen.js` kopiert `abenteuer/vorlage` für den Befehl „Neues Abenteuer anlegen“.
- `packe.js` schreibt das ZIP für „Abenteuer als ZIP packen“. Gegenstück beim Lesen: `zipWaehlen` in `web/seite/start.js`.
- `einfuehrung/*.md` sind die Seiten der Einführung in VS Code. Ihre Schritte stehen in `package.json` unter `walkthroughs`.
- Keine fremden Pakete, nichts zu übersetzen.

**Beispiele in der Hilfe:** `hilfe/beispiele.txt`, ein Abschnitt je Befehl, Stichwort oder Ereignis. Danach `python Nativ/tools/skript_tabellen.py`. Der Test `node test/abenteuer/pruefe.mjs --sprache` übersetzt jedes Beispiel und jeden Baustein mit dem Übersetzer des Spiels.

**README und Links:** Diese README erscheint in VS Code unter „Erweiterungen“. Dort führen Verweise wie `../../docs/` ins Leere, darum macht `packen.py` daraus Adressen auf GitHub (Branch `modularisierung`). Sie zeigen also den zuletzt gepushten Stand. Neues für Nutzer gehört dazu in [CHANGELOG.md](CHANGELOG.md), mit neuer Nummer in `package.json`.

**Hilfe zu Namen des Spiels:**
- `hilfe/*.json` enthält je Gruppe die Felder `text`, `wirkung` oder `im_spiel`, `nutzen`, `unsicher` und `code` (Fundstelle im Quelltext). Die Texte sind selbst geschrieben, nichts aus dem Handbuch.
- Zahlen und Bilder liest `kern.js` zur Laufzeit: Tabellen aus `SCHICKM.EXE`, `ITEMS.DAT`, `MONSTER.DAT`, `FIGHT.LST`, `GGSTS.NVF`, `IN_HEADS.NVF`, `ANIS` (Ortsbilder), `TEMPICON` und den Kampffiguren (`MONSTER`, `MFIGS`, `WFIGS`) aus `SCHICK.DAT`. Die drehende Figur ist ein GIF aus den vier Blickrichtungen, gebaut in `kern.js`. Die Adressen stehen in [gelerntes.md](../../docs/gelerntes.md).
- Die Bilder legt die Erweiterung vergrößert in `%TEMP%/dsa-script-hilfe/` ab.

**Icons:** `icon.py` schneidet sie beim Packen aus den Spieldaten: die Kugel aus dem Logo „Das Schwarze Auge“ (`DSALOGO.DAT` in `DSAGEN.DAT`) und den Schriftzug aus dem Intro (`TLOGO.ULI`). Sie stehen nur in der `.vsix`, nie im Repo.

**Das fertige Paket** bringt im Ordner `mit/` alles mit, was sonst aus dem Repo kommt: `SCHICK_PORT.EXE`, die Prüfung, die Schicksalsklinge als Skript, Vorlage und Beispiele.
- Es nimmt nur Abenteuer, die in Git stehen. Private Ordner unter `abenteuer/` kommen nicht hinein.
- Es baut Spiel und Prüfung vorher neu und nennt in `mit/QUELLTEXT.txt` den Commit. Die GPL verlangt den passenden Quelltext, deshalb den Commit vor dem Veröffentlichen pushen.
- Ein gebautes Repo hat Vorrang vor `mit/`. In den Ordner der Erweiterung schreibt nichts: VS Code löscht ihn bei jeder neuen Version. Deshalb setzt `extension.js` beim mitgelieferten Spiel `DSA_SAVE_DIR`.

## Ein Release herausgeben

Nur mit Freigabe. Bisher: [0.6.0](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.6.0), [0.6.1](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.6.1), [0.6.2](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.6.2), [0.6.3](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.6.3) und [0.6.4](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.6.4), [0.6.5](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.6.5), alle vom 17.12.2026, und [0.7.0](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.7.0), [0.8.0](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.8.0), [0.8.1](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.8.1), [0.8.2](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.8.2) vom 21.12.2026, [0.9.0](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.9.0), [0.9.1](https://github.com/Ralf1108/Schicksalsschmiede/releases/tag/dsa-script-0.9.1) vom 23.12.2026.

1. Neue Nummer in `package.json`, Eintrag in [CHANGELOG.md](CHANGELOG.md). Was alte Abenteuer bricht, mit der Umstellung nennen.
2. Alle Tests aus [CLAUDE.md](../../CLAUDE.md), dann committen.
3. `packen.py --release`, danach der Test mit `DSA_PAKET` (siehe oben). Nach einem weiteren Commit neu packen, sonst nennt `mit/QUELLTEXT.txt` den falschen.
4. Entwurf anlegen: `gh release create dsa-script-<version> editor/vscode/build/dsa-script-<version>.vsix --draft --target modularisierung --title "DSA Script <version> für VS Code (inoffizielles Fanprojekt)" --notes-file <Text>`. Nie die Datei mit `-entwicklung` im Namen, sie enthält den Pfad dieses Rechners. Als Text taugt der des letzten Releases.
5. Nach der Freigabe pushen, dann `gh release edit dsa-script-<version> --draft=false --target <Commit> --latest`. `<Commit>` ist der aus `mit/QUELLTEXT.txt`, damit der Tag zum Paket passt.
6. Die Datei öffentlich herunterladen und mit der getesteten vergleichen (`sha256sum`).

**Anleitung und Release:** Die Links der Erweiterung zeigen auf den Branch `modularisierung`, also auf den neuesten Stand, auch bei alten Releases. Ändert sich die Sprache, passt die Anleitung erst nach dem nächsten Release wieder zur veröffentlichten Erweiterung.

**Marketplace:** noch nicht dort. Offen sind ein Herausgeber mit Microsoft-Konto (legt der Nutzer an, die ID lässt sich nicht mehr ändern), das Logo aus den Spieldaten als Icon und eine Probe auf einem fremden PC. Anleitung: [Publishing Extensions](https://code.visualstudio.com/api/working-with-extensions/publishing-extension).

## Sonstiges

**Häkchen „Automatische Aktualisierung“:** Nach jedem `packen.py --einbauen` ist es aus. Das macht VS Code selbst (gelesen im Programmcode von 1.151): Wer eine `.vsix` einbaut, legt damit diese Version fest (`pinned` in `~/.vscode/extensions/extensions.json`). Ohne Folgen, weil die Erweiterung nicht im Marketplace steht und es dort nichts zu aktualisieren gibt.
