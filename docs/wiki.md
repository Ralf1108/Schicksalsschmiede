# Wiki auf GitHub

Kurze Anleitung für Spieler, 16 Seiten mit Bildern: https://github.com/Ralf1108/Schicksalsschmiede/wiki (seit 18.12.2026, Issues und Diskussionen ebenso, „Fragen und Probleme“ verweist darauf).

- **Eigenes Git-Repo** `Schicksalsschmiede.wiki.git`, lokal geklont nach `D:\Projects\wiki_schmiede`.
- **Mitziehen:** Es fasst `docs/dsa-script/` zusammen und verlinkt dorthin. Nach Änderungen an Sprache, Ordnern, Editor oder Webseite anpassen. Hochladen erst mit dem Release, sonst beschreibt es, was die Erweiterung noch nicht kann.
- **Beispiele** vor dem Hochladen prüfen: in eine Kopie der Vorlage setzen, dann `node abenteuer/pruefen.mjs`.
- **Bilder** ohne Fenster: mit Playwright gegen die Browser-Fassung. Das Bild von VS Code aus einer eigenen VS-Code-Instanz mit leerem Profil (Playwright `_electron`), nie aus dem VS Code des Nutzers.
