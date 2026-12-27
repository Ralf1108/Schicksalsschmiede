"""Packt die Erweiterung zu einer .vsix-Datei und installiert sie, ohne npm und vsce.

    python editor/vscode/packen.py              schreibt editor/vscode/build/dsa-script-<version>.vsix
    python editor/vscode/packen.py --einbauen   dazu: code --install-extension, danach VS Code neu laden
    python editor/vscode/packen.py --release    für andere: baut Spiel und Prüfung neu und packt sie mit Vorlage und Beispielen ein

Ohne --release endet der Name auf -entwicklung, und dieses Repo steht als Vorgabe für die Einstellung dsaScript.repo im Paket, so finden
Prüfung und Spiel es auch bei Abenteuern außerhalb des Repos. Mit --release bleibt die Vorgabe leer, alles Nötige liegt im Ordner mit/. befehle.json kommt aus Nativ/tools/skript_tabellen.py und wird vorher neu erzeugt.
Die Icons (Logo „Das Schwarze Auge“ und „Die Schicksalsklinge“) schneidet icon.py aus den Spieldaten im Ordner DSA_GAME_DIR,
sonst im Ordner von GOG. Sie stehen nur in der .vsix, nie im Repo. Ohne Spieldaten gibt es kein Icon."""
import json, os, re, shutil, subprocess, sys, zipfile
from urllib.parse import quote, unquote
from pathlib import Path
from xml.sax.saxutils import escape

HIER = Path(__file__).resolve().parent; REPO = HIER.parents[1]
DATEIEN = ['package.json', 'extension.js', 'kern.js', 'befehle.json', 'language-configuration.json', 'README.md', 'syntaxes/dsa-script.tmLanguage.json', 'snippets/dsa-script.json', 'anlegen.js', 'packe.js', 'hausbilder.js', 'bild.js', 'jpeg.js', 'CHANGELOG.md', 'LICENSE.txt', *sorted(p.relative_to(HIER).as_posix() for p in (HIER / 'einfuehrung').glob('*.md'))]
NETZ = 'https://github.com/Ralf1108/Schicksalsschmiede/blob/modularisierung/'

def mit_adressen(text):
    """Verweise auf Dateien im Repo werden zu Adressen im Netz: In VS Code liegt die README allein, ../../docs/... führt dort ins Leere"""
    def neu(m):
        ziel, _, anker = m[2].partition('#')
        if not ziel or re.match(r'\w+:', ziel): return m[0]
        pfad = (HIER / unquote(ziel)).resolve()
        if not pfad.exists(): raise SystemExit(f'README.md: {ziel} gibt es nicht')
        netz = NETZ.replace('/blob/', '/raw/') if m[1].startswith('!') else NETZ
        return f"{m[1]}({netz}{quote(pfad.relative_to(REPO).as_posix())}{'#' + anker if anker else ''})"
    return re.sub(r'(!?\[[^\]]*\])\(([^)\s]+)\)', neu, text)

PNG_ABT = ('.abt', '.json', '.png', '.jpg', '.jpeg', '.txt', '.md')   # .jpg: Ausgangsbilder für Hausbilder (vorne.jpg, seite.jpg)
def mitgeliefert():
    """Was ohne Repo gebraucht wird: Name im Paket -> Datei. Abenteuer nur, was in Git steht, nie private aus dem Arbeitsordner"""
    git = lambda *a: subprocess.run(['git', '-C', str(REPO), *a], check=True, capture_output=True, text=True, encoding='utf-8').stdout
    offen = git('status', '--porcelain', '--untracked-files=no').strip()
    if offen: raise SystemExit('Erst committen, sonst passt das Paket nicht zum Quelltext:\n' + offen)
    for bau in ('Nativ/bauen_port.py alles', 'test/abenteuer/bauen.py'):
        print('Baue:', bau, flush=True); subprocess.run([sys.executable, *bau.split()], cwd=REPO, check=True, stdout=subprocess.DEVNULL)
    m = {'SCHICK_PORT.EXE': REPO / 'Nativ/build/SCHICK_PORT.EXE', 'SCHICK.DAT.ndp': REPO / 'Nativ/SCHICK.DAT.ndp', 'HERKUNFT.txt': REPO / 'Nativ/COPYING', 'BIBLIOTHEKEN.txt': HIER / 'lizenzen/bibliotheken.txt'}
    for f in ('spiel.mjs', 'spiel.wasm'): m['test/abenteuer/build/spiel/' + f] = REPO / 'test/abenteuer/build/spiel' / f
    for f in ('pruefen.mjs', 'versionen.mjs', 'nutzung.mjs'): m['abenteuer/' + f] = REPO / 'abenteuer' / f
    for o in ('schicksalsklinge', 'vorlage', 'muehle', 'sonnenkoenig', 'suedweg'):
        for f in git('ls-files', '-z', 'abenteuer/' + o).split('\0'):
            if f.endswith(PNG_ABT): m[f] = REPO / f
    m['QUELLTEXT.txt'] = f"""Das Spiel und die Prüfung in diesem Ordner stehen unter der GNU General Public License, Version 3 (../LICENSE.txt).
Der Quelltext dazu, genau in diesem Stand:
https://github.com/Ralf1108/Schicksalsschmiede/tree/{git('rev-parse', 'HEAD').strip()}

Herkunft und Mitwirkende: HERKUNFT.txt, BIBLIOTHEKEN.txt. Inoffizielles Fanprojekt, keine Spieldaten enthalten.
Alle Rechte am Spiel „Das Schwarze Auge: Die Schicksalsklinge“ liegen bei den jeweiligen Rechteinhabern.
"""
    return m

def main():
    release = '--release' in sys.argv; mit = mitgeliefert() if release else {}
    subprocess.run([sys.executable, str(REPO / 'Nativ/tools/skript_tabellen.py')], check=True, stdout=subprocess.DEVNULL)
    p = json.loads((HIER / 'package.json').read_text(encoding='utf-8'))
    if not release: p['contributes']['configuration']['properties']['dsaScript.repo']['default'] = REPO.as_posix()
    bilder = HIER / 'build' / 'bilder'; spiel = Path(os.environ.get('DSA_GAME_DIR') or 'C:/Program Files/GOG Galaxy/Games/Realms of Arkania')
    icons = (spiel / 'DSAGEN.DAT').exists() and subprocess.run([sys.executable, str(HIER / 'icon.py'), str(spiel), str(bilder)], stdout=subprocess.DEVNULL).returncode == 0
    if icons:
        p['icon'] = 'icon.png'
        for s in p['contributes']['languages']: s['icon'] = {'light': './datei.png', 'dark': './datei.png'}
    else: print(f'Ohne Icon: keine Spieldaten in {spiel} (DSA_GAME_DIR setzen)')
    v, name, wer = p['version'], p['name'], p['publisher']
    manifest = f'''<?xml version="1.0" encoding="utf-8"?>
<PackageManifest Version="2.0.0" xmlns="http://schemas.microsoft.com/developer/vsx-schema/2011" xmlns:d="http://schemas.microsoft.com/developer/vsx-schema-design/2011">
  <Metadata>
    <Identity Language="en-US" Id="{name}" Version="{v}" Publisher="{wer}" />
    <DisplayName>{escape(p['displayName'])}</DisplayName>
    <Description xml:space="preserve">{escape(p['description'])}</Description>
    <Tags>{escape(','.join(p['keywords']))}</Tags>
    <Categories>{','.join(p['categories'])}</Categories>
    <GalleryFlags>Public</GalleryFlags>
    <License>extension/LICENSE.txt</License>{'<Icon>extension/icon.png</Icon>' if icons else ''}
    <Properties>
      <Property Id="Microsoft.VisualStudio.Code.Engine" Value="{p['engines']['vscode']}" />
      <Property Id="Microsoft.VisualStudio.Code.ExtensionKind" Value="workspace" />
      <Property Id="Microsoft.VisualStudio.Services.Links.Source" Value="{p['repository']['url']}" />
      <Property Id="Microsoft.VisualStudio.Services.Links.Learn" Value="{p['homepage']}" />
    </Properties>
  </Metadata>
  <Installation><InstallationTarget Id="Microsoft.VisualStudio.Code" /></Installation>
  <Dependencies />
  <Assets>
    <Asset Type="Microsoft.VisualStudio.Code.Manifest" Path="extension/package.json" Addressable="true" />
    <Asset Type="Microsoft.VisualStudio.Services.Content.Details" Path="extension/README.md" Addressable="true" />
    <Asset Type="Microsoft.VisualStudio.Services.Content.Changelog" Path="extension/CHANGELOG.md" Addressable="true" />
    <Asset Type="Microsoft.VisualStudio.Services.Content.License" Path="extension/LICENSE.txt" Addressable="true" />{'<Asset Type="Microsoft.VisualStudio.Services.Icons.Default" Path="extension/icon.png" Addressable="true" />' if icons else ''}
  </Assets>
</PackageManifest>
'''
    typen = '''<?xml version="1.0" encoding="utf-8"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension=".json" ContentType="application/json" /><Default Extension=".js" ContentType="application/javascript" />
  <Default Extension=".md" ContentType="text/markdown" /><Default Extension=".vsixmanifest" ContentType="text/xml" /><Default Extension=".png" ContentType="image/png" /><Default Extension=".jpg" ContentType="image/jpeg" /><Default Extension=".jpeg" ContentType="image/jpeg" />
  <Default Extension=".txt" ContentType="text/plain" /><Default Extension=".abt" ContentType="text/plain" /><Default Extension=".mjs" ContentType="application/javascript" />
  <Default Extension=".wasm" ContentType="application/wasm" /><Default Extension=".exe" ContentType="application/octet-stream" />
</Types>
'''
    ziel = HIER / 'build' / f"{name}-{v}{'' if release else '-entwicklung'}.vsix"; ziel.parent.mkdir(exist_ok=True)
    with zipfile.ZipFile(ziel, 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('[Content_Types].xml', typen); z.writestr('extension.vsixmanifest', manifest)
        for d in DATEIEN:
            if d == 'package.json': z.writestr('extension/package.json', json.dumps(p, ensure_ascii=False, indent=1))
            elif d == 'README.md': z.writestr('extension/README.md', mit_adressen((HIER / d).read_text(encoding='utf-8')))
            else: z.write(HIER / d, 'extension/' + d)
        for n, d in mit.items(): z.writestr('extension/mit/' + n, d if isinstance(d, str) else d.read_bytes())
        if icons:
            for b in ('icon.png', 'datei.png'): z.write(bilder / b, 'extension/' + b)
    print(f'{ziel} ({ziel.stat().st_size // 1024} KB)')
    if '--einbauen' in sys.argv:
        code = shutil.which('code') or shutil.which('code.cmd')
        if not code: raise SystemExit('VS Code (Befehl code) nicht gefunden. In VS Code: Erweiterungen, ..., „Aus VSIX installieren“')
        subprocess.run([code, '--install-extension', str(ziel), '--force'], check=True)
        print('Installiert. In VS Code: „Developer: Reload Window“ oder neu starten.')

if __name__ == '__main__': main()
