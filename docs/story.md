# Wie die Schicksalsschmiede entstand

Die Geschichte des Projekts in zwölf Bildern, vom alten DOS-Spiel bis zum Abenteuer-Baukasten. Gebaut in vier Tagen, im Dezember 2026, zusammen mit der KI Claude.

<img src="story/01.jpg" width="270" alt="1. Finde altes DOS-Spiel: DSA – Das Schwarze Auge: Die Schicksalsklinge (RPG)"><img src="story/02.jpg" width="270" alt="2. Wurde bereits von jemandem per Reverse Engineering in Code zerlegt (GitHub)"><img src="story/03.jpg" width="270" alt="3. Nach WebAssembly kompiliert, läuft jetzt auch im Browser (benötigt trotzdem Originalspiel wegen Copyright auf Spieldaten)"><img src="story/04.jpg" width="270" alt="4. Spiellogik vom Abenteuerinhalt getrennt"><img src="story/05.jpg" width="270" alt="5. Schnittstelle durch neue Skriptsprache ersetzt: DSA-Skript"><img src="story/06.jpg" width="270" alt="6. DSA-Skript erlaubt Anpassungen: Grafik, Verhalten, Story"><img src="story/07.jpg" width="270" alt="7. Original-Abenteuerinhalt Schicksalsklinge von C-Code nach DSA-Skript portiert"><img src="story/08.jpg" width="270" alt="8. VS-Code-Erweiterung für DSA-Skript generiert"><img src="story/09.jpg" width="270" alt="9. Erstelle neue Abenteuer mit Live-Reload, IntelliSense und Codevervollständigung in VS Code"><img src="story/10.jpg" width="270" alt="10. Jetzt auch im Browser mit Live-Reload möglich"><img src="story/11.jpg" width="270" alt="11. 4 Tage Vibe Coding, Schicksalsschmiede fertig"><img src="story/12.jpg" width="270" alt="12. Bin beeindruckt. Keine einzige Zeile Code geschrieben. KI kann was">

Zahlen auf Bild 12: Codezeilen ohne Leerzeilen, Doku und Daten, nur was zum Fork dazugekommen ist. Bild 1 zeigt die Verpackung des Originalspiels von 1992 und eine Szene daraus.

**Neu bauen:** Die Skripte liegen in `story/`, das nicht eingecheckt wird (`.git/info/exclude`). `node story/bauen.js` baut `story/fertig/*.png` (1080 x 1920, für den WhatsApp-Status), danach als JPG nach `docs/story/` kopieren. Eingecheckt sind nur die JPG.

[Zurück zur Startseite](../README.md)
