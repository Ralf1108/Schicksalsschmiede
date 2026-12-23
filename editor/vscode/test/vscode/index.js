// Läuft in VS Code, gestartet von test/vscode_test.js. Schreibt die gefundenen Fehler als JSON nach DSA_TEST_ERGEBNIS.
'use strict';
const vscode = require('vscode'), path = require('path'), fs = require('fs');
const warte = ms => new Promise(f => setTimeout(f, ms));
async function bis(was, sek) { for (let i = 0; i < sek * 4; i++) { const r = await was(); if (r) return r; await warte(250); } return null; }

exports.run = async function () {
  const ordner = vscode.Uri.file(process.env.DSA_TEST_ORDNER).fsPath, F = [], schritte = [];   // so schreibt VS Code den Pfad (c:\...)
  const pruef = (was, gut, zeig) => { schritte.push(was); if (!gut) F.push(was + (zeig !== undefined ? ': ' + JSON.stringify(zeig).slice(0, 400) : '')); };
  try {
    const ext = vscode.extensions.getExtension('realms-of-arkania-mod.dsa-script');
    pruef('Erweiterung da', !!ext); await ext.activate();
    const uri = vscode.Uri.file(path.join(ordner, 'start.abt')), alt = fs.readFileSync(uri.fsPath, 'utf8');
    const dok = await vscode.workspace.openTextDocument(uri), ed = await vscode.window.showTextDocument(dok);
    pruef('Sprache .abt', dok.languageId === 'dsa-script', dok.languageId);
    const zeilen = () => dok.getText().split(/\r?\n/), suche = re => zeilen().findIndex(s => re.test(s));
    const ende = () => new vscode.Position(dok.lineCount - 1, dok.lineAt(dok.lineCount - 1).text.length);
    const setzeLetzte = async t => { const z = dok.lineCount - 1; await ed.edit(e => e.replace(dok.lineAt(z).range, t)); };

    const befehle = await vscode.commands.getCommands(true);
    for (const b of ext.packageJSON.contributes.commands) pruef('Befehl ' + b.command, befehle.includes(b.command));

    // Farben: wie VS Code die Wörter einordnet (innerer Befehl, den VS Code für seine eigenen Tests nutzt)
    const T = await vscode.commands.executeCommand('_workbench.captureSyntaxTokens', uri) || [];
    const art = (wort, nr = 0) => (T.filter(t => t.c.trim() === wort)[nr] || {}).t || '';
    const farbe = { ausgabe: 'support.function', wenn: 'keyword.control', merker: 'storage.type', '# 0 = noch nicht gefragt, 1 = angenommen': 'comment', dorf: 'entity.name', seil: '', 'gesichter': 'support.class', alte_frau: 'variable.other.constant', zurück: 'keyword.control', ort: 'storage.type' };
    for (const [w, sc] of Object.entries(farbe)) if (sc) pruef('Farbe ' + w, art(w).includes(sc), art(w));
    pruef('Farbe Text', T.some(t => t.c.startsWith('"Der Keller') && t.t.includes('string.quoted')), T.find(t => t.c.includes('Der Keller')));

    // erste Prüfung beim Öffnen: in Ordnung
    const leiste = await bis(() => ext.exports.stand(ordner), 30);
    pruef('Prüfung beim Start', leiste && leiste.text.includes('in Ordnung'), leiste);

    await ed.edit(e => e.insert(ende(), '\n\nbei zeit_tag\n  gib gegenstände.se'));
    let v = await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', uri, ende(), '.');
    const namen = v.items.map(i => i.label.label || i.label);
    pruef('Vorschlag gegenstände.seil', namen.includes('seil') && !namen.includes('ausgabe'), namen.slice(0, 8));
    const seil = (await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', uri, ende(), '.', 1000)).items.find(i => (i.label.label || i.label) === 'seil');
    const seilDoku = seil && (seil.documentation?.value || seil.documentation || '');
    pruef('Markierter Vorschlag zeigt die volle Hilfe', /\*\*gegenstände\.seil\*\* = /.test(seilDoku), seilDoku && seilDoku.slice(0, 80));
    await setzeLetzte('  aus');
    v = await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', uri, ende());
    const aus = v.items.find(i => (i.label.label || i.label) === 'ausgabe');
    pruef('Vorschlag ausgabe mit Angabe', aus && (aus.insertText.value || aus.insertText) === 'ausgabe ${1:text}', aus && aus.insertText);
    pruef('Vorschlag eigene Funktion', v.items.some(i => (i.label.label || i.label) === 'witwe'));
    await setzeLetzte('  wen');
    v = await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', uri, ende());
    pruef('Baustein wennsonst', v.items.some(i => i.kind === vscode.CompletionItemKind.Snippet && (i.label.label || i.label) === 'wennsonst'), v.items.filter(i => i.kind === vscode.CompletionItemKind.Snippet).map(i => i.label.label || i.label));

    await setzeLetzte('  x = dialog(mit_gesicht, "Alte", ');
    const s = await vscode.commands.executeCommand('vscode.executeSignatureHelpProvider', uri, ende(), ',');
    pruef('Angaben zu dialog', s && s.signatures[0].label.startsWith('dialog(porträt') && s.activeParameter === 2, s && { l: s.signatures[0]?.label, a: s.activeParameter });

    const za = suche(/^\s*ausgabe texte\.ankunft/);
    const h = await vscode.commands.executeCommand('vscode.executeHoverProvider', uri, new vscode.Position(za, dok.lineAt(za).firstNonWhitespaceCharacterIndex + 2));
    const ht = h.flatMap(x => x.contents.map(c => c.value || String(c))).join('\n');
    pruef('Hilfe zu ausgabe', ht.includes('wartet auf eine Taste') && ht.includes('Beispiel'), ht);
    const h2 = await vscode.commands.executeCommand('vscode.executeHoverProvider', uri, new vscode.Position(za, dok.lineAt(za).text.indexOf('ankunft')));
    const ht2 = h2.flatMap(x => x.contents.map(c => c.value || String(c))).join('\n');
    pruef('Hilfe zu texte.ankunft zeigt den Text', ht2.includes('Euer Weg'), ht2);
    const ref = await vscode.commands.executeCommand('vscode.executeReferenceProvider', uri, new vscode.Position(za, dok.lineAt(za).text.indexOf('ankunft')));
    pruef('Verweise auf texte.ankunft', ref.some(l => l.uri.fsPath.endsWith('texte_de.json')) && ref.some(l => l.uri.fsPath.endsWith('start.abt')), ref.map(l => path.basename(l.uri.fsPath) + ':' + l.range.start.line));
    const nj = vscode.Uri.file(path.join(path.dirname(uri.fsPath), 'allgemein', 'namen.json')); await vscode.workspace.openTextDocument(nj);
    const lens = await vscode.commands.executeCommand('vscode.executeCodeLensProvider', nj);
    pruef('Zähler über namen.json', lens && lens.some(l => /2 Verweise/.test(l.command?.title || '')), lens && lens.map(l => l.command?.title));
    const re = await vscode.commands.executeCommand('vscode.executeDocumentRenameProvider', uri, new vscode.Position(za, dok.lineAt(za).text.indexOf('ankunft')), 'ankommen');
    const reDateien = re ? re.entries().map(([u, E]) => path.basename(u.fsPath) + ':' + E.map(e => e.newText).join()) : [];
    pruef('Umbenennen texte.ankunft', reDateien.some(x => x.startsWith('start.abt:ankommen')) && reDateien.some(x => x.startsWith('texte_de.json:ankommen')), reDateien);
    const dj = vscode.Uri.file(path.join(path.dirname(uri.fsPath), 'orte', 'dorf.json')), dd = await vscode.workspace.openTextDocument(dj), dk = dd.getText().split(/\r?\n/).findIndex(s => s.includes('"K"'));
    const hj = await vscode.commands.executeCommand('vscode.executeHoverProvider', dj, new vscode.Position(dk, dd.lineAt(dk).text.indexOf('namen.') + 3));
    pruef('Hilfe zu namen. im Stadtplan', hj.flatMap(x => x.contents.map(c => c.value || String(c))).join().includes('Krämerladen'));
    const mu = vscode.Uri.file(path.resolve(__dirname, '../../../../abenteuer/muehle/start.abt')), md = await vscode.workspace.openTextDocument(mu), mz = md.getText().split(/\r?\n/).findIndex(s => /icon ressourcen\.pistole/.test(s));
    const hm = (await vscode.commands.executeCommand('vscode.executeHoverProvider', mu, new vscode.Position(mz, md.lineAt(mz).text.indexOf('pistole') + 2))).flatMap(x => x.contents.map(c => c.value || String(c))).join();
    const bm = /\]\((file:[^)]+)\)/.exec(hm), bf = bm && vscode.Uri.parse(bm[1]).fsPath, bgr = bf && fs.existsSync(bf) ? fs.readFileSync(bf).readUInt32BE(16) : 0;
    const nu = vscode.Uri.file(path.resolve(__dirname, '../../../../abenteuer/schicksalsklinge/meta/nutzung.json')), nd = await vscode.workspace.openTextDocument(nu), nz = nd.getText().split(/\r?\n/).findIndex(s => /"skripte\/reise_\d+_\d+\.abt:\d+"/.test(s));
    const nziel = /"(skripte\/reise_\d+_\d+\.abt):(\d+)"/.exec(nd.lineAt(nz).text), ns = await vscode.commands.executeCommand('vscode.executeDefinitionProvider', nu, new vscode.Position(nz, nd.lineAt(nz).text.indexOf('reise_') + 3));
    pruef('Strg+Klick auf eine Stelle in nutzung.json', ns && ns.some(l => (l.targetUri || l.uri).fsPath.endsWith(path.join(...nziel[1].split('/'))) && (l.targetRange || l.range).start.line === nziel[2] - 1), ns && ns.map(l => (l.targetUri || l.uri).fsPath + ':' + (l.targetRange || l.range).start.line));
    const ku = vscode.Uri.file(path.join(ordner, 'orte', 'keller.json')), kd = await vscode.workspace.openTextDocument(ku), kz = kd.getText().split(/\r?\n/).findIndex(z => /"f"\s*:/.test(z));
    const ks = await vscode.commands.executeCommand('vscode.executeDefinitionProvider', ku, new vscode.Position(kz, kd.lineAt(kz).text.indexOf('"f"') + 1)), kr = ks && ks[0] && (ks[0].targetSelectionRange || ks[0].range);
    pruef('Strg+Klick auf den Buchstaben einer Marke markiert ihr Feld', kr && kd.getText(kr) === 'f' && kd.lineAt(kr.start.line).text.includes('"########f#######"'), kr && [kr.start.line, kr.start.character]);
    const pzn = kd.getText().split(/\r?\n/).findIndex(z => z.includes('"########f#######"')), pp = new vscode.Position(pzn, kd.lineAt(pzn).text.indexOf('f'));
    const ps = await vscode.commands.executeCommand('vscode.executeDefinitionProvider', ku, pp), pr = ps && ps[0] && (ps[0].targetSelectionRange || ps[0].range);
    pruef('Strg+Klick auf ein Zeichen im Plan markiert seine Marke', pr && kd.getText(pr) === 'f' && pr.start.line === kz, pr && [pr.start.line, pr.start.character]);
    const pv = await vscode.commands.executeCommand('vscode.executeReferenceProvider', ku, pp);
    pruef('Verweise vom Zeichen im Plan: Marke, Feld und Block', pv && pv.some(l => l.uri.fsPath.endsWith('start.abt')) && pv.some(l => l.range.start.line === kz) && pv.some(l => l.range.start.line === pzn), pv && pv.map(l => path.basename(l.uri.fsPath) + ':' + l.range.start.line));
    pruef('Hilfe zu ressourcen.pistole zeigt das Bild vergrößert', bgr === 64, { hm, bf, bgr });
    const vj = await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', dj, new vscode.Position(dk, dd.lineAt(dk).text.indexOf('krämer')));
    const vl = vj.items.map(i => String(i.label.label || i.label).replace(/"/g, ''));
    pruef('Gebäudearten im Stadtplan, keine doppelt', vl.includes('schmied') && vl.filter(x => x === 'herberge').length <= 1, vl.slice(0, 12));

    const zw = suche(/^\s+witwe /);
    const d = await vscode.commands.executeCommand('vscode.executeDefinitionProvider', uri, new vscode.Position(zw, dok.lineAt(zw).firstNonWhitespaceCharacterIndex + 1));
    pruef('Gehe zur Funktion witwe', d.length && d[0].range.start.line === suche(/^funktion witwe/), d.map(x => x.range?.start.line ?? x.targetRange?.start.line));

    // Fehler beim Speichern
    await setzeLetzte('  unbekannt 3'); await dok.save();
    const fz = dok.lineCount - 1;
    const diag = await bis(() => { const D = vscode.languages.getDiagnostics(uri).filter(x => x.message.includes('unbekannt')); return D.length && D; }, 60);
    pruef('Fehler als Markierung', diag && diag[0].range.start.line === fz && diag[0].severity === vscode.DiagnosticSeverity.Error, diag && diag.map(x => [x.range.start.line, x.message]));
    pruef('Leiste zeigt Fehler', /1 Fehler/.test(ext.exports.stand(ordner)?.text || ''), ext.exports.stand(ordner));

    fs.mkdirSync(path.join(ordner, 'meta'), { recursive: true }); fs.writeFileSync(path.join(ordner, 'meta', 'nutzung.json'), '{}\n');   // veraltet: das Speichern schreibt sie neu
    await ed.edit(e => e.replace(new vscode.Range(0, 0, dok.lineCount, 0), alt)); await dok.save();
    const weg = await bis(() => !vscode.languages.getDiagnostics(uri).length && /in Ordnung/.test(ext.exports.stand(ordner)?.text || ''), 60);
    pruef('Fehler weg nach Korrektur', weg, vscode.languages.getDiagnostics(uri).map(x => x.message));
    const nuNeu = await bis(() => /"hinweis": "Welche Talente/.test(fs.readFileSync(path.join(ordner, 'meta', 'nutzung.json'), 'utf8')), 30);
    pruef('nutzung.json beim Speichern neu geschrieben', nuNeu, fs.readFileSync(path.join(ordner, 'meta', 'nutzung.json'), 'utf8').slice(0, 200));

    // als ZIP packen: prüft zuerst, schreibt neben den Ordner
    const zipPfad = await vscode.commands.executeCommand('dsaScript.alsZip');
    pruef('Als ZIP gepackt', zipPfad === ordner + '.zip' && fs.readFileSync(zipPfad).toString('latin1').includes(path.basename(ordner) + '/start.abt'), zipPfad);

    // Einstieg: Einführung öffnen, Fenster eines neu angelegten Abenteuers zeigt start.abt
    const reiter = () => vscode.window.tabGroups.all.flatMap(g => g.tabs.map(t => t.label));
    await vscode.commands.executeCommand('workbench.action.closeAllEditors');
    await vscode.commands.executeCommand('dsaScript.einfuehrung');
    pruef('Einführung geöffnet', await bis(() => reiter().length === 1 && !reiter()[0].endsWith('.abt'), 10), reiter());
    await vscode.commands.executeCommand('workbench.action.closeAllEditors');
    await ext.exports.merken.update('oeffnen', ordner);
    pruef('Neues Abenteuer zeigt start.abt', await ext.exports.neuGeoeffnet() && vscode.window.activeTextEditor?.document.uri.fsPath === uri.fsPath, vscode.window.activeTextEditor?.document.uri.fsPath);
    pruef('nur beim ersten Öffnen', !await ext.exports.neuGeoeffnet());

    // F5 auch aus einem Bild: das Abenteuer folgt dem aktiven Reiter, nicht nur dem Texteditor (bilder/gebaeude/<name>/ liegt drei Ordner tief)
    const bildOrdner = path.join(ordner, 'bilder', 'gebaeude', 'probe'), bild = vscode.Uri.file(path.join(bildOrdner, 'vorne.png'));
    fs.mkdirSync(bildOrdner, { recursive: true });
    fs.writeFileSync(bild.fsPath, Buffer.from('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mP8z8DwHwAFBQIAX8jx0gAAAABJRU5ErkJggg==', 'base64'));
    await vscode.commands.executeCommand('workbench.action.closeAllEditors');
    await vscode.commands.executeCommand('vscode.open', bild);
    const imBild = await bis(() => ext.exports.ordnerJetzt() === ordner, 10);
    pruef('Bild offen: Abenteuer erkannt, F5 startet es', imBild && !vscode.window.activeTextEditor, [ext.exports.ordnerJetzt(), vscode.window.tabGroups.activeTabGroup.activeTab?.label]);
    await vscode.commands.executeCommand('workbench.action.closeAllEditors');
    fs.rmSync(path.join(ordner, 'bilder'), { recursive: true, force: true });

    // Spiel starten und beenden, wenn ein Programm eingetragen ist
    const heim = process.env.DSA_TEST_HEIM;
    if (heim) {   // fertiges Paket: nichts darf aus dem Repo kommen, nichts in den Ordner der Erweiterung
      const O = ext.exports.orte(), gleich = (a, b) => !!a && path.relative(a, b) === '', mit = path.join(ext.extensionPath, 'mit');
      pruef('Paket: Prüfung und Spiel sind dabei', gleich(O.pruefer, mit) && gleich(O.programm, path.join(mit, 'SCHICK_PORT.EXE')), O);
      pruef('Paket: Abenteuer im Benutzerordner', gleich(O.abenteuer, path.join(heim, 'DSA-Abenteuer')), O);
      pruef('Paket: keine Vorgabe für das Repo', !vscode.workspace.getConfiguration('dsaScript').get('repo'));
    }
    if (heim || vscode.workspace.getConfiguration('dsaScript').get('programm')) {
      await vscode.commands.executeCommand('dsaScript.spielStarten');
      const lauf = await bis(() => ext.exports.protokoll().includes('Neu laden: beobachte'), 30);
      pruef('Spiel gestartet, beobachtet den Ordner', lauf && ext.exports.protokoll().includes(path.basename(ordner)), ext.exports.protokoll().slice(-500));
      await vscode.commands.executeCommand('dsaScript.spielBeenden');
      pruef('Spiel beendet', await bis(() => !ext.exports.spiel(), 15));
      await vscode.commands.executeCommand('dsaScript.klingeStarten'); await new Promise(f => setTimeout(f, 6000));   // läuft sie nach sechs Sekunden noch, sind Skripte und Spieldaten geladen
      pruef('Schicksalsklinge läuft', !!ext.exports.spiel() && !/Fehler|nicht gefunden/.test(ext.exports.protokoll()), ext.exports.protokoll().slice(-500));
      await vscode.commands.executeCommand('dsaScript.spielBeenden'); pruef('Schicksalsklinge beendet', await bis(() => !ext.exports.spiel(), 15));
      if (heim) pruef('Paket: Spielstände im Benutzerordner, nicht im Paket', fs.existsSync(path.join(heim, 'DSA-Abenteuer/Spielstaende/TEMP')) && !fs.existsSync(path.join(ext.extensionPath, 'mit/Spielstaende')), fs.readdirSync(heim));
    }
  } catch (e) { F.push('Abbruch: ' + (e.stack || e)); }
  fs.writeFileSync(process.env.DSA_TEST_ERGEBNIS, JSON.stringify({ fehler: F, schritte }, null, 1));
};
