# Neue Version, alte Spielstände

Solange nur du dein Abenteuer spielst, brauchst du diese Seite nicht. Sie wird wichtig, **sobald andere es spielen** und du es danach änderst. In Kürze:

1. **Beim Herausgeben** den Stand festhalten: `node abenteuer/pruefen.mjs --version-festhalten abenteuer/mein_abenteuer`. Das geht bisher [nur mit dem Repo](../installieren.md#was-nur-mit-dem-repo-geht)
2. **Beim Ändern** die Zeile `version` erhöhen. Vergisst du es, meldet die Prüfung es, aber nur, wenn du den Stand davor festgehalten hast (Schritt 1). Ohne Repo musst du selbst daran denken.
3. **Merker umbenannt?** Den alten Wert in einem Block `umstellung` übernehmen.

## Was bei welcher Änderung zu tun ist

Wer ein Abenteuer ändert, das schon jemand spielt, erhöht seine Version. Im Spielstand stehen das Abenteuer, seine Version und jeder Merker mit Namen und Wert. Beim Laden bringt das Spiel einen alten Stand auf den heutigen:

```
dsa_script 0.9
abenteuer "Der Südweg"
version 3

merker tor_offen                      # hieß bis Version 1 schlüssel
merker ruf

umstellung 2                          # von 1 auf 2
  tor_offen = alter_wert("schlüssel")

umstellung 3                          # von 2 auf 3: ruf ist neu
  wenn tor_offen
    ruf = 5

bei neues_spiel
  ausgabe format("%d %d", tor_offen, ruf)
```

Ein Stand der Version 1 durchläuft `umstellung 2` und `umstellung 3`, einer der Version 2 nur die letzte. In einem Block ist alles erlaubt, auch `ausgabe` und `versetze_stadt`.

| Änderung am Abenteuer | Was zu tun ist |
|---|---|
| neuer Merker | nichts. Er beginnt mit seinem Anfangswert. Nur wenn er vom bisherigen Verlauf abhängt: `umstellung` |
| Merker entfernt | `entfällt "name"` in der Umstellung, sonst meldet die Prüfung den Verlust |
| Merker umbenannt oder anders gezählt | `umstellung` mit `alter_wert("alter_name")` |
| neuer Ort, Weg oder Dungeon, andere Reihenfolge | nichts |
| Ort oder Dungeon umbenannt (der Name im Skript) | vermeiden. Das gilt als entfernt: Wer dort stand, beginnt wieder am Anfang, offene Türen sind zu |
| Karte geändert | nichts. Offene Türen und Erkundetes bleiben, wo sich nichts geändert hat. Steht die Gruppe nun in einer Wand, kommt sie zum Eingang |
| Feld mit `einmal` verschoben | die Stelle läuft noch einmal |
| Kampf geändert | nichts. Wer ihn schon gewonnen hat, muss ihn nicht noch einmal bestreiten |
| nur Texte geändert | nichts, auch die Version kann bleiben |

Fremde Spielstände und solche einer neueren Version lehnt das Spiel mit einer Meldung ab. Erkannt wird das Abenteuer an seinem Ordnernamen.

## Version festhalten

Wird eine Version herausgegeben, also bekommen andere sie zum Spielen:

```
node abenteuer/pruefen.mjs --version-festhalten abenteuer/mein_abenteuer
```

Das schreibt nach `meta/versionen.json`, was ein Spielstand dieser Version enthält. Die Datei gehört ins Abenteuer und wird nicht von Hand geändert, nur wer das Abenteuer herausgibt, schreibt sie mit diesem Befehl. Das steht auch oben in der Datei unter `hinweis`. Funktionen, Bausteine, `variable`, `zahl`, Texte und Ereignisse stehen nicht darin: Sie sind Programm, kein Zustand, und passen nach jeder Änderung zu jedem alten Spielstand.

Jeder Eintrag ist dabei, weil der Spielstand ihn **unter seinem Namen oder seiner Nummer** wiederfindet. Ändert sich Name oder Nummer, findet das Laden den alten Zustand nicht mehr oder hängt ihn an das Falsche:

| Eintrag | Was der Spielstand sich merkt | Was ohne Umstellung passiert, wenn Name oder Nummer sich ändern |
|---|---|---|
| `merker` | den Wert, unter dem Namen. Dazu die Zahl der Plätze | Umbenannt: der Wert ist weg, der neue Merker beginnt mit seinem Anfangswert. Auftrag vergessen, Tür wieder zu |
| `inhalt` | was in der Truhe noch liegt | Umbenannt: die Truhe ist wieder voll, die Beute gibt es zweimal |
| `einmal` | dass die Stelle schon lief, unter Ort und Feld, zum Beispiel `muehle.409` (Dungeon `muehle`, Ebene 0, x 4, y 9) oder `strasse.6` (Weg, Meile 6), bei `gebäude` unter seinem Namen | Verschoben: sie läuft noch einmal, zum Beispiel eine Falle |
| `ort`, `kreuzung`, `dungeon` | wo die Gruppe steht und was sie an der Karte geändert hat: offene Türen, Erkundetes | Umbenannt oder entfernt: wer dort stand, beginnt am Anfang des Abenteuers, Türen sind wieder zu |
| `kampf` | nach einem Kampf, wer noch steht, unter seinem Namen oder, wenn er eine `nummer` hat, unter ihr. So kommen besiegte Gegner nicht wieder | Umbenannt: die Gegner stehen wieder. Entfernt: nichts Schlimmes. Gefährlich ist bei Nummern erst, **die Nummer für einen anderen Kampf wiederzuverwenden**: In alten Spielständen gilt dann die Aufstellung des alten Kampfs für den neuen, Gegner fehlen oder sind schon tot |
| `gegenstand` | eigene Gegenstände unter ihrem vollen Namen, siehe [Eigene Gegenstände](gegenstaende-figuren.md) | Umgestellt: nichts. Entfernt: Die Helden behalten ihn, so wie er war. Umbenannt: Der alte bleibt bei den Helden, gilt dort aber nicht als der neue, `benutzbar` wirkt nicht mehr |

Danach vergleicht jede Prüfung das Skript mit der letzten festgehaltenen Version:

| Lage | Meldung |
|---|---|
| gleiche Version, aber etwas davon hat sich geändert | **Fehler**: `version` erhöhen |
| kleinere Version als festgehalten | **Fehler** |
| neue Version, ein Merker fehlt und kein `alter_wert` liest ihn | Hinweis: der Wert geht verloren. Fehlt einer und kam einer dazu: Vorschlag für die Umbenennung |
| neue Version, neuer Merker ohne Zeile in `umstellung` | Hinweis: beginnt in alten Spielständen mit dem Anfangswert |
| neue Version, Merker mit anderer Zahl der Plätze, fehlender Inhalt, Ort, Kreuzung, Dungeon, `einmal` oder Kampf | Hinweis |

Braucht das Abenteuer etwas aus der alten Version nicht mehr, sagt man das in der Umstellung. Dann meldet die Prüfung den Verlust nicht mehr:

```
umstellung 2
  entfällt "schlüssel"                 # Merker aus Version 1, nicht mehr gebraucht
  entfällt "kampf 7"                   # Kampf, den es nicht mehr gibt, mit Namen: "kampf räuber"
```

`entfällt` nimmt den Namen so, wie der Hinweis ihn nennt. Im Spiel tut es nichts.

Bis zum nächsten Festhalten darf man frei ändern. Hinweise sind keine Fehler: Ob ein neuer Merker in alten Ständen 0 sein darf, weiß nur der Autor.

Wer ein Abenteuer kopiert, um ein neues zu bauen, löscht `meta/versionen.json`. Hat die Kopie einen anderen Titel, meldet die Prüfung das als Hinweis.
