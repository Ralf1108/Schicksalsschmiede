# Im Editor, während das Spiel läuft

Links der Editor, rechts das Spiel. Du speicherst, und das Spiel zeigt die Änderung sofort. Das geht in VS Code und im Browser.

## In VS Code

1. Den Ordner deines Abenteuers öffnen und **F5** drücken oder auf **▶** klicken. Noch keins? Strg+Umschalt+P, `Neues Abenteuer`.
2. Das Spielfenster neben VS Code schieben (Windows-Taste und Pfeil).
3. Ändern und speichern. Im Spiel zur Stelle laufen und ansehen.

Im Ausgabefenster „DSA Script“ steht beim Spielen, was im Abenteuer geschieht: Ereignisse, Antworten, Proben mit jedem Würfelwurf, Kämpfe, Gegenstände und gesetzte Merker, je mit Datei und Zeile zum Anklicken. Ohne VS Code schaltet `DSA_PROTOKOLL=1` dasselbe ein, die Zeilen beginnen mit `Protokoll:` und gehen in die Fehlerausgabe.

Tasten, Hilfe unter der Maus, Einstellungen und was tun, wenn etwas klemmt: alles in [der README der Erweiterung](../../editor/vscode/README.md). Einbau: [Installieren](../installieren.md), eine Datei genügt.

## Im Browser

1. Die Browser-Fassung starten, siehe [Installieren](../installieren.md#im-browser-spielen).
2. Spielordner wählen, das Abenteuer wählen und **Live-Edit** einschalten.
3. Rechts stehen die Dateien des Abenteuers. Ändern, Strg+S, das Spiel lädt neu.

- **Eigenes Abenteuer:** „Eigenes Abenteuer als ZIP wählen“ neben der Auswahl. Das ZIP macht VS Code mit Strg+Umschalt+P, `Als ZIP`.
- **Bilder und Dateien:** in den Editor ziehen oder „Hochladen“. Bilder landen in `bilder/`.
- **Sichern:** „Als ZIP herunterladen“. Der Stand jedes bearbeiteten Abenteuers bleibt außerdem im Browser und steht beim nächsten Besuch als „bearbeitet“ in der Liste, solange du die Daten des Browsers nicht löschst.
- **Editor ausblenden:** „Ausblenden“ oben, „Editor“ unten holt ihn zurück. Auf dem Handy liegt der Editor über dem Spiel.
- **Prüfen:** läuft beim Öffnen und nach jedem Speichern, auch von Hand mit „Prüfen“. Fehler und Hinweise wie in VS Code, als Marke im Text und als Liste. Der Knopf zeigt das Ergebnis: ✓, ⚠ mit der Zahl der Hinweise oder ✕ mit der Zahl der Fehler.
- **Springen:** Strg+Klick oder F12 springt zur Stelle, wo ein Name steht, auch in eine andere Datei. ◀ und ▶ (Alt+← und Alt+→, auch die Maustasten zurück und vor) gehen die Stellen zurück und wieder vor.
- **Suchen:** das Feld oben sucht in allen Dateien (Enter, Strg+Umschalt+F). Ein Klick auf einen Treffer öffnet die Stelle.
- **Vorlagen:** am Anfang einer Zeile `ort`, `stelle`, `dungeon`, `wenn` … tippen und die Vorlage aus der Liste wählen, wie in VS Code.

Vorschläge, Hilfe und Vorlagen sind dieselben wie in VS Code. Neben der Vorschlagsliste steht gleich die Hilfe zum markierten Eintrag, Strg+Leertaste klappt sie zu und wieder auf. Das Speichern schreibt `meta/nutzung.json` hier wie in VS Code neu und legt sie an, wenn sie fehlt. Nur in VS Code und in der Konsole: der Vergleich mit `versionen.json`. Nur in der Konsole: die Übersicht `--nutzung` als Text.

## Regeln beim Neuladen

- Neu geladen wird erst an einer **ruhigen Stelle**: in einem Ort oder Dungeon, ohne Kampf und ohne laufendes Ereignis. In einem Gebäude oder auf Reisen wartet das Spiel, bis die Gruppe wieder draußen steht.
- Danach steht drei Sekunden lang **„NEU GELADEN.“** in der Ortszeile.
- **Alles bleibt:** Merker, Gegenstände und Lage, wie nach Speichern und Laden mit der neuen Fassung. Orte und Dungeons finden ihren Platz über den Namen. Steht die Gruppe auf einem Feld, das es nicht mehr gibt, kommt sie an den Eingang.
- **Fehler im Skript:** Das Spiel zeigt ihn mit Datei und Zeile und spielt die alte Fassung weiter.
- **Umbenannter Merker:** verliert seinen Wert, wie bei einer neuen Version ohne `umstellung`.
- **F9** lädt von Hand neu.

## Ohne Editor

Mit dem [selbst gebauten](../installieren.md#selbst-bauen) Spiel:

```powershell
$env:DSA_GAME_DIR = "C:\Program Files\GOG Galaxy\Games\Realms of Arkania"
$env:DSA_BEOBACHTEN = "1"
Nativ\build\SCHICK_PORT.EXE --abenteuer abenteuer\muehle --fenstermodus
```

Mit `DSA_BEOBACHTEN=1` lädt das Spiel neu, sobald eine Datei im Ordner gespeichert ist und eine Sekunde lang gleich bleibt. Ohne nur mit F9.

## Beispiel: eine Pistole in der Mühle

Die Gruppe soll am Ende der Gasse in Schwarzbach etwas finden. In der mitgelieferten Mühle ist die Pistole schon eingebaut, dort kannst du das Ergebnis ansehen. Zum Nachmachen nimm dein eigenes Abenteuer.

1. Das Bild auf 16 × 16 bringen: Rechtsklick auf das Bild (PNG oder JPG), `Als Spielbild umrechnen`, `Gegenstand`. Die Meldung danach nennt die neue Datei. Ohne VS Code: `node editor/vscode/bild.js gegenstand <Bild> bilder/pistole_klein.png`.
2. In `allgemein/ressourcen.json` einen Namen geben, mit genau dieser Datei: `"pistole": "bilder/pistole_klein.png"`.
3. Im Skript den Gegenstand anlegen und finden lassen:

```
gegenstand pistole namen.pistole
  wie gegenstände.armbrust
  icon ressourcen.pistole

ort dorf namen.schwarzbach, 226, 172
  plan "dorf"
  stelle 12,4 einmal
    ausgabe texte.am_ende_der_gasse
    gib gegenstände.pistole
```

Zuerst Bild und `ressourcen.json` speichern, dann das Skript, sonst meldet das Speichern dazwischen ein fehlendes Bild. Die Mühle ist schon herausgegeben, und eine neue `einmal`-Stelle ändert den Aufbau der Spielstände: Darum braucht es `version 2`, sonst meldet die Prüfung einen Fehler. Mehr dazu in [Versionen und Spielstände](spielstaende.md).
