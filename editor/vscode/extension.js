// DSA Script für VS Code: verbindet kern.js mit dem Editor, startet Prüfung und Spiel. Beschreibung: README.md, Plan: docs/live-skript.md
'use strict';
const vscode = require('vscode'), path = require('path'), fs = require('fs'), { spawn } = require('child_process');
const K = require('./kern'), NEU = require('./anlegen'), { packe } = require('./packe');

let L, kanal, meldungen, leiste, merken, spiel = null, protokoll = '', geladenAus = null, imSpiel = null;   // imSpiel: Ordner des laufenden Abenteuers
const infos = new Map(), laeufe = new Map(), wartende = new Map(), stand = new Map();   // je Ordner: eigene Namen, laufende Prüfung, letztes Ergebnis
const cfg = () => vscode.workspace.getConfiguration('dsaScript');
const SPRACHE = { language: 'dsa-script' };
const DOKU = 'https://github.com/Ralf1108/Schicksalsschmiede/blob/modularisierung/docs/';
const seite = s => vscode.env.openExternal(vscode.Uri.parse(DOKU + s));
const kontext = (name, wert) => vscode.commands.executeCommand('setContext', 'dsaScript.' + name, wert);   // für "when" und die Einführung in package.json
const WORTBEREICH = new RegExp(`[${'A-Za-z0-9_äöüÄÖÜß'}]+(?:\\.[${'A-Za-z0-9_äöüÄÖÜß'}]+)*`);

// Ungespeicherte Dateien des Abenteuers: Umbenennen, Verweise und Gehe zu müssen die Zeilen treffen, die im Editor stehen
const offeneTexte = o => new Map(vscode.workspace.textDocuments.filter(d => d.isDirty && d.uri.scheme === 'file' && /\.(abt|json)$/i.test(d.uri.fsPath) && K.ordnerVon(d.uri.fsPath) === o).map(d => [path.relative(o, d.uri.fsPath).replace(/\\/g, '/'), d.getText()]));
const infoVeraltet = datei => { const o = K.ordnerVon(datei); if (o) infos.delete(o); };
function info(dok) {
  const o = K.ordnerVon(dok.uri.fsPath) || path.dirname(dok.uri.fsPath);
  if (!infos.has(o)) { const i = K.abenteuer(o, null, offeneTexte(o)); i.bildUrl = d => eigenesBild(path.join(o, d)); i.rohBildUrl = rohBildUrl; infos.set(o, i); }   // bildUrl: Vorschau in der Hilfe zu ressourcen.x
  return infos.get(o);
}

/* Bilder des Spiels (Gesichter, Gegenstände) für die Hilfe: als PNG in einen Ordner auf Zeit, vergrößert. Sie stammen aus SCHICK.DAT und bleiben auf diesem Rechner */
const BILDORDNER = path.join(require('os').tmpdir(), 'dsa-script-hilfe');
function rohBildUrl(name, b) {
  if (b.gif) {   // schon fertig, etwa das sich drehende Monster
    const g = path.join(BILDORDNER, name + '.gif');
    try { if (!fs.existsSync(g) || fs.statSync(g).size !== b.gif.length) { fs.mkdirSync(BILDORDNER, { recursive: true }); fs.writeFileSync(g, b.gif); } } catch { return null; }   // neu schreiben, wenn sich das Bild geändert hat
    return vscode.Uri.file(g).toString();
  }
  const f = path.join(BILDORDNER, name + '.png');
  if (!fs.existsSync(f)) {
    const z = b.zoom || (b.w < 32 ? 3 : 2), w = b.w * z, h = b.h * z, roh = Buffer.alloc((w * 4 + 1) * h);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const q = ((y / z | 0) * b.w + (x / z | 0)) * 4; roh.set(b.rgba.subarray(q, q + 4), y * (w * 4 + 1) + 1 + x * 4); }
    const zlib = require('zlib'), crc = s => { let c = ~0; for (const x of s) { c ^= x; for (let k = 0; k < 8; k++) c = c >>> 1 ^ (0xEDB88320 & -(c & 1)); } return ~c >>> 0; };
    const stueck = (art, d) => { const l = Buffer.alloc(4), a = Buffer.concat([Buffer.from(art), d]), c = Buffer.alloc(4); l.writeUInt32BE(d.length); c.writeUInt32BE(crc(a)); return Buffer.concat([l, a, c]); };
    const kopf = Buffer.alloc(13); kopf.writeUInt32BE(w, 0); kopf.writeUInt32BE(h, 4); kopf[8] = 8; kopf[9] = 6;
    try { fs.mkdirSync(BILDORDNER, { recursive: true }); fs.writeFileSync(f, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), stueck('IHDR', kopf), stueck('IDAT', zlib.deflateSync(roh)), stueck('IEND', Buffer.alloc(0))])); } catch { return null; }
  }
  return vscode.Uri.file(f).toString();
}

/* PNG des Abenteuers (ressourcen.x) für die Hilfe: gelesen, kleine vergrößert, als Kopie neben die Bilder des Spiels gelegt.
   Ein Verweis auf die Datei im Abenteuerordner zeigt VS Code im Tooltip nicht zuverlässig an */
const { pngLesen } = require('./hausbilder');   // liest jede Art von PNG
function eigenesBild(datei) {
  try {
    const st = fs.statSync(datei); if (st.size > 2000000) return null;
    const b = pngLesen(fs.readFileSync(datei)); if (!b || b.w > 640) return b ? vscode.Uri.file(datei).toString() : null;   // große Quellbilder unverändert
    b.zoom = b.w <= 32 ? 4 : b.w <= 100 ? 2 : 1;   // Icons 16 × 16 und Gesichter 32 × 32 groß genug zum Erkennen
    const name = 'eigen_' + require('crypto').createHash('md5').update(datei + st.mtimeMs).digest('hex').slice(0, 12);
    return rohBildUrl(name, b);
  } catch { return null; }
}

/* Prüfung, Vorlage, Beispiele und Spiel: aus dem Ordner Schicksalsschmiede, wenn es ihn gibt und er gebaut ist, sonst aus dem Paket (packen.py --release) */
const MIT = path.join(__dirname, 'mit'), PRUEFER = ['test', 'abenteuer', 'build', 'spiel', 'spiel.mjs'], da = (...t) => fs.existsSync(path.join(...t));
function repo(ordner) {   // Ordner Schicksalsschmiede oder null
  const r = cfg().get('repo');
  if (r && da(r, 'abenteuer', 'pruefen.mjs')) return r;
  return K.repoVon(ordner) || (vscode.workspace.workspaceFolders || []).map(w => K.repoVon(w.uri.fsPath)).find(Boolean) || null;
}
const quellen = ordner => [repo(ordner), MIT].filter(r => r && da(r, 'abenteuer', 'pruefen.mjs'));
function pruefer(ordner) { const q = quellen(ordner); return q.find(r => da(r, ...PRUEFER)) || q[0] || null; }
function programm(ordner) {   // SCHICK_PORT.EXE oder null
  if (cfg().get('programm')) return cfg().get('programm');
  return quellen(ordner).flatMap(r => r === MIT ? [path.join(r, 'SCHICK_PORT.EXE')] : [path.join(r, 'Nativ', 'build', 'SCHICK_PORT.EXE')]).find(p => fs.existsSync(p)) || null;
}
/* Darin der Ordner Spielstaende des mitgelieferten Spiels. Nie in den Ordner der Erweiterung: VS Code löscht ihn bei jeder neuen Version.
   Neue Abenteuer und Beispiele kommen dorthin, wo der Nutzer es beim Anlegen wählt (ordnerWaehlen) */
function abenteuerordner() {
  const e = cfg().get('abenteuerordner'), r = repo('');
  return e || (r ? path.join(r, 'abenteuer') : path.join(require('os').homedir(), 'DSA-Abenteuer'));
}
/* Spielstände: Das Spiel schreibt sonst neben die EXE, beim mitgelieferten also in den Ordner der Erweiterung */
function spielstaende(exe) {
  if (cfg().get('spielstaende')) return cfg().get('spielstaende');
  return !process.env.DSA_SAVE_DIR && path.dirname(exe) === MIT ? path.join(abenteuerordner(), 'Spielstaende') : '';
}
function spielordner() { return cfg().get('spielordner') || process.env.DSA_GAME_DIR || ''; }
const KAUFEN = 'https://www.gog.com/game/realms_of_arkania_1_2', kaufen = () => vscode.env.openExternal(vscode.Uri.parse(KAUFEN));   // ohne das Originalspiel läuft nichts
const hatSpiel = o => !!o && fs.existsSync(path.join(o, 'SCHICK.DAT')) && fs.existsSync(path.join(o, 'SCHICKM.EXE'));
function spielordnerGefunden() { return [cfg().get('spielordner'), process.env.DSA_GAME_DIR, ...K.SPIELORTE].find(hatSpiel) || null; }   // dieselbe Reihenfolge wie kern.spielDatenAus

/* Befehl „Spielordner wählen“: Ordner mit SCHICK.DAT und SCHICKM.EXE, landet als dsaScript.spielordner in den Benutzereinstellungen (settings.json) */
async function spielordnerWaehlen() {
  const w = await vscode.window.showOpenDialog({ canSelectFolders: true, canSelectFiles: false, title: 'Ordner der Schicksalsklinge (mit SCHICK.DAT und SCHICKM.EXE)', openLabel: 'Spielordner wählen',
    defaultUri: spielordnerGefunden() ? vscode.Uri.file(spielordnerGefunden()) : undefined });
  if (!w?.length) return;
  const o = w[0].fsPath;
  if (!hatSpiel(o)) { const n = await vscode.window.showErrorMessage(`In ${o} fehlt ${fs.existsSync(path.join(o, 'SCHICK.DAT')) ? 'SCHICKM.EXE' : 'SCHICK.DAT'}. Gebraucht wird die deutsche Fassung 3.02 (bei GOG: Realms of Arkania 1+2).`, 'Anderen Ordner wählen', 'Spiel bei GOG ansehen'); if (n === 'Anderen Ordner wählen') spielordnerWaehlen(); else if (n) kaufen(); return; }
  await cfg().update('spielordner', o, vscode.ConfigurationTarget.Global);
  geladenAus = null; kontext('spielGefunden', true);
  vscode.window.showInformationMessage(`DSA Script: Spielordner ist ${o}.`);
}
async function spielordnerPruefen() {   // beim Start: ohne Spieldaten fehlen Werte, Bilder und Texte in der Hilfe, und das Spiel startet nicht
  if (spielordnerGefunden()) return;
  const w = await vscode.window.showWarningMessage(cfg().get('spielordner') ? `DSA Script: Im Spielordner ${cfg().get('spielordner')} fehlen SCHICK.DAT oder SCHICKM.EXE.` : 'DSA Script: Der Ordner der Schicksalsklinge ist nicht gefunden. Ohne ihn fehlen Werte und Bilder in der Hilfe, und das Spiel startet nicht.', 'Spielordner wählen', 'Spiel bei GOG ansehen');
  if (w === 'Spielordner wählen') spielordnerWaehlen(); else if (w) kaufen();
}

const gemeldet = new Set();   // beim Speichern jede Meldung nur einmal, sonst stört sie bei jedem Strg+S
async function pruefungFehlt(text, laut) {   // die Prüfung selbst läuft nicht
  if (!spielordnerGefunden()) { if (laut) spielordnerPruefen(); return; }   // beim Start fragt schon spielordnerPruefen
  if (!laut && gemeldet.has(text)) return; gemeldet.add(text);
  const w = await vscode.window.showWarningMessage('DSA Script: ' + text, 'Installieren: Anleitung', 'Einstellungen öffnen');
  if (w === 'Einstellungen öffnen') vscode.commands.executeCommand('workbench.action.openSettings', 'dsaScript'); else if (w) seite('installieren.md#einrichten');
}

/* ---------- Einstieg: neues Abenteuer, Einführung ---------- */
const einfuehrung = () => vscode.commands.executeCommand('workbench.action.openWalkthrough', 'realms-of-arkania-mod.dsa-script#einstieg', false);
const OHNE_TEILE = 'DSA Script: Vorlage und Prüfung fehlen. Nimm die fertige Erweiterung von GitHub oder gib den Ordner Schicksalsschmiede in der Einstellung „dsaScript.repo“ an.';
async function oeffnen(o) {
  await merken.update('oeffnen', o);   // das neue Fenster zeigt gleich start.abt
  await vscode.commands.executeCommand('vscode.openFolder', vscode.Uri.file(o), { forceNewWindow: !!vscode.workspace.workspaceFolders?.length });
}
/* Wohin? Vorschläge aus den offenen Ordnern und „Anderen Ordner wählen“. Ohne offenen Ordner gleich die Auswahl. -> { wurzel, direkt } oder undefined */
const offeneOrdner = () => (vscode.workspace.workspaceFolders || []).map(w => w.uri.fsPath);
async function ordnerWaehlen(titel, name) {
  const v = NEU.vorschlaege(offeneOrdner(), cfg().get('abenteuerordner'), K.repoVon), ANDERER = { label: '$(folder) Anderen Ordner wählen …', detail: 'Ein leerer Ordner nimmt das Abenteuer direkt auf, sonst kommt es in einen neuen Ordner darin' };
  const w = v.length ? await vscode.window.showQuickPick([...v, ANDERER], { title: `${titel}: wohin?`, placeHolder: `Wo soll der Ordner ${name} liegen?`, ignoreFocusOut: true }) : ANDERER;
  if (!w) return;
  if (w !== ANDERER) return { wurzel: w.wurzel, direkt: w.direkt };
  const docs = path.join(require('os').homedir(), 'Documents'), start = offeneOrdner()[0] || (fs.existsSync(docs) ? docs : require('os').homedir());
  const d = await vscode.window.showOpenDialog({ canSelectFolders: true, canSelectFiles: false, title: `${titel}: Ordner wählen. Ein leerer Ordner nimmt es direkt auf`, openLabel: 'Hierhin', defaultUri: vscode.Uri.file(start) });
  if (!d?.length) return;
  return { wurzel: d[0].fsPath, direkt: NEU.leer(d[0].fsPath) };
}
async function nachDemAnlegen(o) {   // der offene Ordner selbst: nur start.abt zeigen, sonst den neuen Ordner öffnen
  if (offeneOrdner().some(w => path.relative(w, o) === '')) { await merken.update('oeffnen', o); await neuGeoeffnet(); }
  else await oeffnen(o);
}
async function neuesAbenteuer() {   // kopiert abenteuer/vorlage in den gewählten Ordner und öffnet die Kopie
  const r = quellen('')[0]; if (!r) { einrichten(OHNE_TEILE); return; }
  const titel = (await vscode.window.showInputBox({ title: 'Neues Abenteuer', prompt: 'Wie heißt dein Abenteuer? Der Titel lässt sich später ändern.', placeHolder: 'Der Schatz im Moor', ignoreFocusOut: true,
    validateInput: t => t ? NEU.pruefeTitel(t) : null }))?.trim();
  if (!titel) return;
  for (;;) {
    const ziel = await ordnerWaehlen('Neues Abenteuer', NEU.ordnername(titel)); if (!ziel) return;
    const f = NEU.pruefeTitel(titel, ziel);
    if (f) { if (await vscode.window.showWarningMessage('DSA Script: ' + f, 'Anderen Ort wählen')) continue; return; }
    let o; try { o = NEU.anlegen(path.join(r, 'abenteuer', 'vorlage'), ziel, titel); } catch (e) { vscode.window.showErrorMessage('DSA Script: ' + e.message); return; }
    return nachDemAnlegen(o);
  }
}
const BEISPIELE = [['muehle', 'Die Mühle am Schwarzbach', 'Dorf, Weg und Dungeon, vier Enden'], ['sonnenkoenig', 'Das Grab des Sonnenkönigs', 'ein Dungeon mit Rätsel und eigenen Wänden'], ['suedweg', 'Der Südweg', 'eine eigene Stadt und ein neuer Weg ab Thorwal']];
async function beispielOeffnen() {
  const r = quellen('')[0]; if (!r) { einrichten(OHNE_TEILE); return; }
  const w = await vscode.window.showQuickPick(BEISPIELE.map(([ordner, label, detail]) => ({ ordner, label, detail })), { title: 'Beispiel öffnen', placeHolder: 'Ein fertiges Abenteuer zum Ansehen, Spielen und Ändern' }); if (!w) return;
  const von = path.join(r, 'abenteuer', w.ordner);
  if (r !== MIT) { await oeffnen(von); return; }   // im Repo: das Beispiel selbst
  const ziel = await ordnerWaehlen(w.label, w.ordner); if (!ziel) return;   // aus dem Paket: eine Kopie, das Paket ersetzt VS Code bei jeder neuen Version
  try { await nachDemAnlegen(NEU.beispiel(von, ziel)); } catch (e) { vscode.window.showErrorMessage('DSA Script: ' + e.message); }
}
async function begruessen() {   // einmal nach dem Einbauen. -> true, wenn die Begrüßung erscheint
  if (merken.get('begruesst')) return false;
  await merken.update('begruesst', true);
  vscode.window.showInformationMessage('DSA Script ist bereit. Die Einführung zeigt in sechs Schritten, wie dein erstes Abenteuer entsteht.', 'Einführung ansehen', 'Später').then(w => { if (w === 'Einführung ansehen') einfuehrung(); });
  return true;
}
async function neuGeoeffnet() {   // Fenster eines gerade angelegten Abenteuers
  const o = merken.get('oeffnen'); if (!o || !(vscode.workspace.workspaceFolders || []).some(w => path.relative(w.uri.fsPath, o) === '')) return false;
  await merken.update('oeffnen', undefined);
  await vscode.window.showTextDocument(vscode.Uri.file(path.join(o, 'start.abt')), { preview: false });
  vscode.window.showInformationMessage('Das Abenteuer ist offen. F5 oder ▶ oben rechts startet es. Danach einen Text in allgemein/texte_de.json ändern und speichern.', 'Erste Schritte lesen').then(w => { if (w) seite('dsa-script/erste-schritte.md'); });
  return true;
}

async function einrichten(text) {
  const w = await vscode.window.showWarningMessage(text, 'Einstellungen öffnen');
  if (w) vscode.commands.executeCommand('workbench.action.openSettings', 'dsaScript');
}

/* ---------- Vorschläge, Hilfe, Angaben, Definition ---------- */
const ART = { befehl: 'Function', merker: 'Variable', stichwort: 'Keyword', ereignis: 'Event', name: 'EnumMember', gruppe: 'Module', teil: 'Value', text: 'Text' };
const EIGEN = { funktion: 'Function', merker: 'Variable', variable: 'Variable', zahl: 'Constant', nenne: 'Constant', ort: 'Class', kreuzung: 'Class', weg: 'Class', dungeon: 'Class', gegenstand: 'EnumMember', begleiter: 'EnumMember', monster: 'EnumMember', inhalt: 'Struct' };

function vorschlaege(dok, pos, _t, ctx) {
  const vor = dok.lineAt(pos.line).text.slice(0, pos.character);
  if (/#/.test(vor.replace(/"[^"]*"/g, ''))) return;   // im Kommentar
  if ((vor.match(/"/g) || []).length % 2) return;      // im Text
  const i = info(dok), r = K.vorschlaege(vor, i, L, ctx.triggerCharacter === ' ', K.blockVon(dok.getText().split(/\r?\n/), pos.line), { datei: path.relative(i.ordner, dok.uri.fsPath).replace(/\\/g, '/'), zeile: pos.line });
  if (!r.liste.length) return;
  const bereich = r.teil !== undefined ? new vscode.Range(pos.line, pos.character - r.teil.length, pos.line, pos.character) : undefined;
  return r.liste.map(v => {
    const c = new vscode.CompletionItem(v.label, vscode.CompletionItemKind[v.art === 'eigen' ? (EIGEN[v.eigen] || 'Reference') : ART[v.art]]);
    if (v.detail) c.detail = v.detail;
    if (v.doku) c.documentation = new vscode.MarkdownString(v.doku);
    if (v.voll) c.voll = { name: v.voll, i, wo: { datei: path.relative(i.ordner, dok.uri.fsPath).replace(/\\/g, '/'), zeile: pos.line } };   // volle Hilfe erst beim Markieren (vorschauHolen)
    if (v.snippet) c.insertText = new vscode.SnippetString(v.snippet);
    if (bereich) c.range = bereich;
    if (v.nochmal) c.command = { command: 'editor.action.triggerSuggest', title: '' };
    if (v.art === 'eigen') c.sortText = '0' + v.label; else if (v.art === 'gruppe') c.sortText = '2' + v.label;
    return c;
  });
}

// Der markierte Vorschlag zeigt dieselbe Hilfe wie die Maus über dem Namen, mit Werten und Bildern aus den Spieldateien.
// Erst hier, nicht für alle Vorschläge vorab: die Bilder brauchen Zeit.
function vorschauHolen(c) {
  if (!c.voll) return c;
  if (spielordner() !== geladenAus) { geladenAus = spielordner(); K.spielDatenAus(geladenAus); }
  const t = K.hilfe(c.voll.name, '', c.voll.i, L, c.voll.wo);
  if (t) c.documentation = new vscode.MarkdownString(t);
  return c;
}

function hilfe(dok, pos) {
  const b = dok.getWordRangeAtPosition(pos, WORTBEREICH); if (!b) return;
  const i = info(dok); if (spielordner() !== geladenAus) { geladenAus = spielordner(); K.spielDatenAus(geladenAus); }   // SCHICK.DAT für text(n) der Schicksalsklinge
  const t = K.hilfe(dok.getText(b), dok.lineAt(pos.line).text, i, L, { datei: path.relative(i.ordner, dok.uri.fsPath).replace(/\\/g, '/'), zeile: pos.line, spalte: b.start.character });
  return t ? new vscode.Hover(new vscode.MarkdownString(t), b) : undefined;
}

function angaben(dok, pos) {
  const a = K.aufruf(dok.lineAt(pos.line).text.slice(0, pos.character), L, info(dok)); if (!a) return;
  const s = K.signatur(a.befehl), sig = new vscode.SignatureInformation(s.text + (a.befehl.ergebnis ? ' → ' + a.befehl.ergebnis : ''), new vscode.MarkdownString(a.befehl.text || ''));
  sig.parameters = s.teile.map(p => new vscode.ParameterInformation(p));
  const h = new vscode.SignatureHelp(); h.signatures = [sig]; h.activeSignature = 0;
  h.activeParameter = Math.min(a.aktiv, Math.max(0, s.teile.length - 1));
  return h;
}

function definition(dok, pos) {
  const b = dok.getWordRangeAtPosition(pos, WORTBEREICH);
  const i = info(dok), d = K.definition(b ? dok.getText(b) : '', dok.lineAt(pos.line).text, i, { datei: path.relative(i.ordner, dok.uri.fsPath).replace(/\\/g, '/'), zeile: pos.line });
  return d && fs.existsSync(d.datei) ? new vscode.Location(vscode.Uri.file(d.datei), new vscode.Position(d.zeile - 1, 0)) : undefined;
}

/* ---------- texte. und namen.: alle Verweise, auch aus den JSON-Dateien ---------- */
const JSON_DOK = [{ language: 'json', pattern: '**/*.json' }, { language: 'jsonc', pattern: '**/*.json' }];
const imAbenteuer = dok => !!K.ordnerVon(dok.uri.fsPath);
function wortBei(dok, pos) {   // -> {wort, bereich, wo}; wo sagt, wo das Wort steht, für die Marken einer Karte
  const i = info(dok), rel = path.relative(i.ordner, dok.uri.fsPath).replace(/\\/g, '/');
  if (dok.languageId === 'dsa-script') { const b = dok.getWordRangeAtPosition(pos, WORTBEREICH); return b && { wort: dok.getText(b), bereich: b, wo: { datei: rel, zeile: pos.line } }; }
  const zl = dok.getText().split(/\r?\n/), k = rel.match(/orte\/[^/]+\.json$/), pm = k && K.planMarke(zl, pos.line, pos.character);   // Zeichen im Plan: wie seine Marke
  if (pm) return { wort: pm.name, bereich: new vscode.Range(pos.line, pm.start, pos.line, pm.ende), wo: { json: k[0], zeile: pm.ziel.zeile } };
  const m = K.jsonMarke(rel, zl, pos.line, pos.character, i);
  if (m) return { wort: m.wort, bereich: new vscode.Range(pos.line, m.start, pos.line, m.ende), wo: { json: m.karte, zeile: pos.line } };
  const w = K.jsonWort(dok.uri.fsPath, dok.lineAt(pos.line).text, pos.character);
  return w && { wort: w.wort, bereich: new vscode.Range(pos.line, w.start, pos.line, w.ende) };
}
function orte(wort, i, wo) { return K.verweise(wort, i, wo).map(v => new vscode.Location(vscode.Uri.file(path.join(i.ordner, v.datei)), new vscode.Range(v.zeile - 1, v.spalte, v.zeile - 1, v.spalte + v.laenge))); }
function verweise(dok, pos) { if (!imAbenteuer(dok)) return; const w = wortBei(dok, pos); return w && orte(w.wort, info(dok), w.wo); }
function jsonHilfe(dok, pos) {
  if (!imAbenteuer(dok)) return;
  const k = K.kartenHilfe(dok.getText().split(/\r?\n/), pos.line, pos.character);   // Zeichen in Plan und Ebenen, "feld" einer Marke
  if (k) return new vscode.Hover(new vscode.MarkdownString(k), new vscode.Range(pos.line, pos.character, pos.line, pos.character + 1));
  const w = wortBei(dok, pos); if (!w) return;
  const t = K.hilfe(w.wort, '', info(dok), L, w.wo); return t ? new vscode.Hover(new vscode.MarkdownString(t), w.bereich) : undefined;
}
function jsonDefinition(dok, pos) {
  if (!imAbenteuer(dok)) return;
  const s = K.stelleBei(dok.lineAt(pos.line).text, pos.character, info(dok));   // "datei.abt:55" in nutzung.json
  if (s && fs.existsSync(s.datei)) return [{ originSelectionRange: new vscode.Range(pos.line, s.spalte, pos.line, s.spalte + s.laenge), targetUri: vscode.Uri.file(s.datei), targetRange: new vscode.Range(s.zeile - 1, 0, s.zeile - 1, 0) }];
  const zl = dok.getText().split(/\r?\n/), pm = K.planMarke(zl, pos.line, pos.character);   // Zeichen im Plan: zu seiner Marke, markiert
  if (pm) { const r = new vscode.Range(pm.ziel.zeile, pm.ziel.spalte, pm.ziel.zeile, pm.ziel.spalte + 1); return [{ originSelectionRange: new vscode.Range(pos.line, pm.start, pos.line, pm.ende), targetUri: dok.uri, targetRange: r, targetSelectionRange: r }]; }
  const p = K.markeImPlan(zl, pos.line, pos.character);   // Buchstabe einer Marke: ins Feld im Plan, markiert
  if (p) { const r = new vscode.Range(p.ziel.zeile, p.ziel.spalte, p.ziel.zeile, p.ziel.spalte + 1); return [{ originSelectionRange: new vscode.Range(pos.line, p.start, pos.line, p.ende), targetUri: dok.uri, targetRange: r, targetSelectionRange: r }]; }
  const w = wortBei(dok, pos); if (!w) return;
  const d = K.definition(w.wort, '', info(dok), w.wo); return d ? new vscode.Location(vscode.Uri.file(d.datei), new vscode.Position(d.zeile - 1, 0)) : undefined;
}
function jsonVorschlaege(dok, pos) {   // in "texte.| und "namen.|, feste Werte wie "blick": "|
  if (!imAbenteuer(dok)) return;
  const r = K.jsonVorschlaege(dok.getText().split(/\r?\n/), pos.line, pos.character, info(dok), L); if (!r) return;
  const bereich = new vscode.Range(pos.line, pos.character - r.teil.length, pos.line, pos.character);
  return r.liste.map(v => { const c = new vscode.CompletionItem(v.label, vscode.CompletionItemKind[v.art === 'name' ? 'EnumMember' : 'Text']); c.detail = v.detail; c.documentation = new vscode.MarkdownString(v.doku); c.range = bereich; return c; });
}
// über jedem Eintrag in texte_de.json, namen.json und ressourcen.json: wie viele Stellen ihn nennen, ein Klick zeigt sie
function zaehler(dok) {
  const n = path.basename(dok.uri.fsPath), art = n === 'namen.json' ? 'namen' : n === 'ressourcen.json' ? 'ressourcen' : /^texte_\w+\.json$/.test(n) ? 'texte' : null;
  if (!art || !imAbenteuer(dok)) return [];
  const i = info(dok), R = [];
  for (let z = 0; z < dok.lineCount; z++) {
    const m = /^\s*"([^"\\]+)"\s*:/.exec(dok.lineAt(z).text); if (!m || m[1] === 'notiz') continue;
    const s = dok.lineAt(z).text.indexOf('"') + 1, pos = new vscode.Position(z, s), L2 = orte(art + '.' + m[1], i).filter(l => l.uri.fsPath !== dok.uri.fsPath);
    R.push(new vscode.CodeLens(new vscode.Range(z, 0, z, 0), { title: L2.length ? `${L2.length} ${L2.length === 1 ? 'Verweis' : 'Verweise'}` : 'nirgends benutzt', command: L2.length ? 'editor.action.showReferences' : '', arguments: [dok.uri, pos, L2] }));
  }
  return R;
}

/* ---------- Umbenennen (F2): texte.x, namen.x, ressourcen.x in allen Dateien des Abenteuers ---------- */
function umbenennenVorbereiten(dok, pos) {
  if (!imAbenteuer(dok)) return; const w = wortBei(dok, pos);
  if (!w || !/^(texte|namen|ressourcen|kämpfe|kaempfe)\./i.test(w.wort)) throw new Error('Umbenennen geht bei texte., namen., ressourcen. und kämpfe.');
  const name = w.wort.slice(w.wort.indexOf('.') + 1), r = new vscode.Range(w.bereich.end.line, w.bereich.end.character - name.length, w.bereich.end.line, w.bereich.end.character);
  return { range: r, placeholder: name };
}
async function umbenennen(dok, pos, neu) {
  if (!imAbenteuer(dok)) return; const w = wortBei(dok, pos); if (!w) return;
  const i = info(dok), r = K.umbenennen(w.wort, neu, i); if (r.fehler) throw new Error(r.fehler);
  const e = new vscode.WorkspaceEdit();
  for (const a of r.aenderungen) e.replace(vscode.Uri.file(path.join(i.ordner, a.datei)), new vscode.Range(a.zeile - 1, a.spalte, a.zeile - 1, a.spalte + a.laenge), a.text);
  return e;
}

/* ---------- Prüfung: abenteuer/pruefen.mjs, Meldungen als Markierungen ---------- */
function pruefen(ordner, laut = false, wartet) {   // wartet(Zahl der Fehler, oder null, wenn die Prüfung nicht läuft). Löst eine neue Prüfung diese ab, wartet er auf deren Ergebnis
  if (wartet) wartende.set(ordner, [...(wartende.get(ordner) || []), wartet]);
  const fertig = f => { const W = wartende.get(ordner) || []; wartende.delete(ordner); for (const w of W) w(f); };
  const r = pruefer(ordner);
  if (!r) { if (laut) einrichten(OHNE_TEILE); fertig(null); return; }
  laeufe.get(ordner)?.kill();
  const env = { ...process.env, ELECTRON_RUN_AS_NODE: '1' };   // VS Code bringt Node mit
  const so = spielordnerGefunden() || spielordner(); if (so) env.DSA_GAME_DIR = so;
  const p = spawn(process.execPath, [path.join(r, 'abenteuer', 'pruefen.mjs'), '--nutzung', ordner], { cwd: r, env }); laeufe.set(ordner, p);
  let aus = ''; p.stdout.on('data', d => aus += d); p.stderr.on('data', d => aus += d);
  leiste.text = '$(sync~spin) DSA: prüfe'; leiste.show();
  p.on('close', code => {
    if (laeufe.get(ordner) !== p) return;   // abgelöst von einer neueren Prüfung, die meldet sich bei allen Wartenden
    laeufe.delete(ordner);
    if (code === 2 || code === null || (code && !/^\s*Fehler:/m.test(aus))) {   // auch ein Absturz der Prüfung: nie „in Ordnung“
      stand.set(ordner, { text: '$(warning) DSA: Prüfung geht nicht', tip: aus.trim() }); zeigeLeiste();
      kanal.appendLine(aus.trim()); if (code === 2) pruefungFehlt(aus.trim(), laut);
      fertig(null); return;
    }
    const M = K.meldungen(aus, ordner), je = new Map();
    for (const m of M) {
      let z = m.zeile - 1, von = 0, bis = 1;
      try { const t = fs.readFileSync(m.datei, 'utf8').split(/\r?\n/); z = Math.min(z, t.length - 1); von = t[z].length - t[z].trimStart().length; bis = Math.max(von + 1, t[z].length); } catch { /* Datei fehlt */ }
      const d = new vscode.Diagnostic(new vscode.Range(z, von, z, bis), m.text, m.fehler ? vscode.DiagnosticSeverity.Error : vscode.DiagnosticSeverity.Warning);
      d.source = 'DSA Script';
      if (!je.has(m.datei)) je.set(m.datei, []); je.get(m.datei).push(d);
    }
    meldungen.forEach(uri => { if (K.ordnerVon(uri.fsPath) === ordner && !je.has(uri.fsPath)) meldungen.delete(uri); });
    for (const [datei, D] of je) meldungen.set(vscode.Uri.file(datei), D);
    const f = M.filter(m => m.fehler).length, h = M.length - f;
    stand.set(ordner, f ? { text: `$(error) DSA: ${f} Fehler, ${h} Hinweise`, tip: 'Klick: neu prüfen' } : { text: `$(check) DSA: in Ordnung${h ? `, ${h} Hinweise` : ''}`, tip: 'Klick: neu prüfen' });
    zeigeLeiste(); fertig(f);
  });
}

/* Datei im aktiven Reiter: Text, aber auch Bilder und andere Ansichten (die haben keinen activeTextEditor) */
function aktiveDatei() {
  const t = vscode.window.tabGroups?.activeTabGroup?.activeTab?.input, u = t && (t.uri || t.modified);
  return u && u.scheme === 'file' ? u.fsPath : vscode.window.activeTextEditor?.document.uri.fsPath;
}
function zeigeLeiste() {
  const d = aktiveDatei(), o = d && K.ordnerVon(d);
  kontext('imAbenteuer', !!o); if (!o) { leiste.hide(); return; }
  const s = stand.get(o) || { text: '$(check) DSA: noch nicht geprüft', tip: 'Klick: prüfen' };
  leiste.text = s.text + (spiel ? '  $(play) Spiel läuft' : ''); leiste.tooltip = s.tip; leiste.show();
}

function ordnerJetzt() {
  const d = aktiveDatei();
  const o = d && K.ordnerVon(d);
  if (o) return o;
  return (vscode.workspace.workspaceFolders || []).map(w => w.uri.fsPath).find(p => fs.existsSync(path.join(p, 'start.abt')));
}

// Bildbefehle schreiben Dateien: schreibgeschützt, in einem anderen Programm offen, Platte voll
const mitMeldung = f => async (...a) => { try { return await f(...a); } catch (e) { vscode.window.showErrorMessage(`DSA Script: ${/^E[A-Z]+/.test(e.code || '') ? `Die Datei ${e.path || ''} lässt sich nicht schreiben. Ist sie schreibgeschützt oder in einem anderen Programm offen?` : e.message}`); } };

/* ---------- Hausbilder: aus vorne.png und seite.png die 20 Bilder eines Hauses rechnen (hausbilder.js) ---------- */
async function hausbilder(uri) {
  let ordner = uri && uri.fsPath;
  if (ordner && /\.(png|jpe?g)$/i.test(ordner)) ordner = path.dirname(ordner);   // Rechtsklick auf vorne.png oder seite.jpg
  if (!ordner) {
    const o = ordnerJetzt(); if (!o) { vscode.window.showWarningMessage('DSA Script: Kein Abenteuer offen.'); return; }
    const g = path.join(o, 'bilder', 'gebaeude'), da = fs.existsSync(g) ? fs.readdirSync(g).filter(n => fs.statSync(path.join(g, n)).isDirectory()) : [];
    const mit = da.filter(n => fs.readdirSync(path.join(g, n)).some(f => /^vorne\.(png|jpe?g)$/i.test(f)));
    if (!mit.length) { vscode.window.showInformationMessage(`DSA Script: Leg in bilder/gebaeude/<name>/ ein Bild vorne.png oder vorne.jpg (Seite mit der Tür) und seite.png oder seite.jpg (die anderen Seiten), dann rechnet dieser Befehl die 20 Bilder des Hauses.${da.length ? '' : ' Den Ordner bilder/gebaeude gibt es noch nicht.'}`); return; }
    const w = mit.length === 1 ? mit[0] : await vscode.window.showQuickPick(mit, { placeHolder: 'Welches Aussehen?' }); if (!w) return;
    ordner = path.join(g, w);
  }
  const r = require('./hausbilder').bauen(ordner, { spiel: spielordnerGefunden() || undefined });
  if (r.fehler) { vscode.window.showErrorMessage('DSA Script: ' + r.fehler); return; }
  const name = path.basename(ordner);
  for (const h of r.hinweise) vscode.window.showWarningMessage('DSA Script: ' + h);
  vscode.window.showInformationMessage(`DSA Script: ${r.dateien.length} Bilder für ${name} gerechnet (Haus ${r.form}).${r.ohneSeite ? ' seite.png fehlt, die anderen Seiten sehen aus wie vorne.' : ''} Im Plan: "aussehen": "${name}"`);
}

async function bildUmrechnen(uri) {   // JPG oder PNG in ein Bild des Spiels: Art wählen, PNG daneben
  let datei = uri && uri.fsPath;
  if (!datei) { const w = await vscode.window.showOpenDialog({ canSelectMany: false, filters: { Bilder: ['png', 'jpg', 'jpeg'] }, defaultUri: ordnerJetzt() ? vscode.Uri.file(ordnerJetzt()) : undefined }); if (!w) return; datei = w[0].fsPath; }
  const B = require('./bild'), arten = Object.entries(B.ARTEN).map(([art, a]) => ({ label: a.was, description: `${a.b} × ${a.h}`, art }));
  const w = await vscode.window.showQuickPick(arten, { placeHolder: `${path.basename(datei)}: wofür im Spiel?` }); if (!w) return;
  const ziel = B.zielVon(datei); if (fs.existsSync(ziel) && await vscode.window.showWarningMessage(`${path.basename(ziel)} gibt es schon. Ersetzen?`, { modal: true }, 'Ersetzen') !== 'Ersetzen') return;
  const r = B.umrechnen(w.art, datei); if (r.fehler) { vscode.window.showErrorMessage('DSA Script: ' + r.fehler); return; }
  const o = K.ordnerVon(r.ausgabe), rel = o ? path.relative(o, r.ausgabe).replace(/\\/g, '/') : path.basename(r.ausgabe);
  vscode.window.showInformationMessage(`DSA Script: ${rel} geschrieben, ${r.was} ${r.b} × ${r.h}, ${r.farben} Farben. In allgemein/ressourcen.json eintragen, etwa "${path.basename(r.ausgabe, '.png')}": "${rel}".`, 'Öffnen').then(x => { if (x) vscode.commands.executeCommand('vscode.open', vscode.Uri.file(r.ausgabe)); });
}
async function hausvorlagen(uri) {   // Häuser des Spiels in bilder/gebaeude/vorlage_* auspacken
  let g = uri && uri.fsPath;
  if (!g) { const o = ordnerJetzt(); if (!o) { vscode.window.showWarningMessage('DSA Script: Kein Abenteuer offen.'); return; } g = path.join(o, 'bilder', 'gebaeude'); }
  const r = require('./hausbilder').vorlagenAuspacken(g, { spiel: spielordnerGefunden() || undefined });
  if (r.fehler) { vscode.window.showErrorMessage('DSA Script: ' + r.fehler); return; }
  const da = r.da.length ? ` Schon da und nicht angerührt: ${r.da.join(', ')}. Wer sie neu will, löscht sie vorher.` : '';
  if (!r.ordner.length) { vscode.window.showInformationMessage('DSA Script:' + da); return; }
  vscode.window.showInformationMessage(`DSA Script: ${r.ordner.join(', ')} in bilder/gebaeude ausgepackt.${da} Ordner kopieren, umbenennen (ohne vorlage_), vorne.png und seite.png übermalen, dann Rechtsklick „Hausbilder … rechnen“. Die Vorlagen sind Bilder des Spiels: ZIP und Git lassen sie aus.`);
}

/* ---------- Weitergeben: prüfen, als ZIP neben den Ordner legen ---------- */
const WEBSEITE = 'https://ralf1108.github.io/Schicksalsschmiede/', webseite = () => vscode.env.openExternal(vscode.Uri.parse(WEBSEITE));
async function alsZip() {   // -> Pfad des ZIP oder undefined
  const o = ordnerJetzt(); if (!o) { vscode.window.showWarningMessage('DSA Script: Kein Abenteuer offen. Eine Datei aus einem Ordner mit start.abt öffnen.'); return; }
  await vscode.workspace.saveAll(false);
  const f = await new Promise(fertig => pruefen(o, false, fertig));
  if (f) {
    const w = await vscode.window.showWarningMessage(`Dein Abenteuer hat ${f} Fehler und startet so nicht. Trotzdem packen?`, 'Fehler zeigen', 'Trotzdem packen');
    if (w !== 'Trotzdem packen') { if (w) vscode.commands.executeCommand('workbench.actions.view.problems'); return; }
  }
  if (f === null && await vscode.window.showWarningMessage('Die Prüfung lief nicht, Fehler im Abenteuer fielen also nicht auf. Trotzdem packen?', 'Trotzdem packen') !== 'Trotzdem packen') return;
  let z; try { z = packe(o); } catch (e) { vscode.window.showErrorMessage('DSA Script: ' + e.message); return; }
  kontext('gepackt', true); kanal.appendLine(`ZIP: ${z.datei} (${z.anzahl} Dateien)`);
  vscode.window.showInformationMessage(`Gepackt: ${z.datei}. Auf der Webseite „Eigenes Abenteuer als ZIP wählen“ anklicken.`, 'Im Browser spielen', 'Ordner zeigen').then(w => {
    if (w === 'Im Browser spielen') webseite(); else if (w) vscode.commands.executeCommand('revealFileInOS', vscode.Uri.file(z.datei)); });
  return z.datei;
}

/* ---------- Spiel starten: SCHICK_PORT.EXE --abenteuer ordner, mit Neuladen ---------- */
const klingeOrdner = () => quellen('').map(r => path.join(r, 'abenteuer', 'schicksalsklinge')).find(o => da(o, 'start.abt')) || null;
/* Die Schicksalsklinge selbst, mit demselben Ordner für Spielstände wie die Abenteuer: nur so findet sie Helden, die zurückkehren */
const klingeStarten = () => spielStarten(klingeOrdner() || '');
async function spielStarten(klinge) {   // klinge: Ordner der Schicksalsklinge. Vom Menü kommt hier eine Uri
  if (klinge === '') { vscode.window.showWarningMessage('DSA Script: Die Skripte der Schicksalsklinge fehlen. Nimm die fertige Erweiterung von GitHub.'); return; }
  const o = typeof klinge === 'string' ? klinge : ordnerJetzt();
  if (!o) { vscode.window.showWarningMessage('DSA Script: Kein Abenteuer offen. Eine Datei aus einem Ordner mit start.abt öffnen.'); return; }
  const exe = programm(o);
  if (process.platform !== 'win32' && !cfg().get('programm')) { vscode.window.showWarningMessage('DSA Script: Das mitgelieferte Spiel läuft nur unter Windows. Schreiben und Prüfen geht auch hier, spielen kannst du im Browser.', 'Im Browser spielen').then(w => { if (w) webseite(); }); return; }
  if (!exe || !fs.existsSync(exe)) { einrichten(`DSA Script: Das Spiel ist noch nicht gebaut${exe ? ` (${exe} fehlt)` : ''}. Im Ordner Schicksalsschmiede „python Nativ/bauen_port.py alles“ ausführen. Liegt es woanders, den Pfad in „dsaScript.programm“ angeben.`); return; }
  if (spiel) {
    const w = await vscode.window.showInformationMessage('Das Spiel läuft schon. Neu starten?', 'Neu starten'); if (!w) return;
    spielBeenden(); await new Promise(f => setTimeout(f, 500));
  }
  if (!spielordnerGefunden()) { spielordnerPruefen(); return; }
  const fremd = [o, exe, spielordnerGefunden()].find(p => /[^\u0000-\u00ff€‚ƒ„…†‡ˆ‰Š‹ŒŽ‘’“”•–—˜™š›œžŸ]/.test(p));   // das Spiel liest Pfade in der Windows-Codepage
  if (fremd) { vscode.window.showErrorMessage(`DSA Script: Das Spiel kommt mit diesem Pfad nicht zurecht: ${fremd}. Leg den Ordner an einen Ort ohne solche Zeichen, etwa C:\\DSA-Abenteuer. Umlaute und Leerzeichen sind in Ordnung.`); return; }
  await vscode.workspace.saveAll(false);
  const env = { ...process.env, ...(o === klinge ? {} : { DSA_BEOBACHTEN: '1' }) }; if (cfg().get('protokoll', true)) env.DSA_PROTOKOLL = '1';
  env.DSA_GAME_DIR = spielordnerGefunden();
  const sp = spielstaende(exe); if (sp) { env.DSA_SAVE_DIR = sp; try { fs.mkdirSync(sp, { recursive: true }); } catch (e) { kanal.appendLine('Spielstände: ' + e.message); } }
  const args = ['--abenteuer', o, ...(cfg().get('fenster') ? ['--fenstermodus'] : [])];
  kanal.appendLine(`> ${exe} ${args.join(' ')}`); kanal.show(true);
  const p = spawn(exe, args, { cwd: path.dirname(exe), env }); spiel = p; imSpiel = o;
  kontext('spielLaeuft', true);
  protokoll = '';
  const lesen = () => { let rest = Buffer.alloc(0); return d => {   // ganze Zeilen: UTF-8, sonst Zeichen des Spiels (DOS)
    rest = Buffer.concat([rest, Buffer.from(d)]); const ende = rest.lastIndexOf(10); if (ende < 0) return;
    const t = K.ausgabeText(rest.subarray(0, ende + 1)); rest = rest.subarray(ende + 1); protokoll = (protokoll + t).slice(-20000); kanal.append(t); }; };
  p.stdout.on('data', lesen()); p.stderr.on('data', lesen());
  p.on('error', e => kanal.appendLine('Spiel: ' + e.message));
  p.on('close', code => {
    kanal.appendLine(`Spiel beendet${code ? ` (${code})` : ''}`);
    if (spiel === p) { spiel = null; kontext('spielLaeuft', false); zeigeLeiste(); }
  });
  zeigeLeiste();
}
function spielBeenden() { if (spiel) spiel.kill(); }

/* ---------- Anmelden ---------- */
function activate(ctx) {
  L = K.liste(); merken = ctx.globalState;
  kanal = vscode.window.createOutputChannel('DSA Script');
  ctx.subscriptions.push(vscode.languages.registerDocumentLinkProvider({ scheme: 'output' }, { provideDocumentLinks(dok) {   // start.abt:72 und start.abt, Zeile 72 springen ins Skript
    const o = imSpiel || ordnerJetzt(); if (!o || !/DSA Script|dsa/i.test(dok.uri.path + dok.getText(new vscode.Range(0, 0, 2, 0)))) return [];
    return K.stellenImText(dok.getText()).filter(s => fs.existsSync(path.join(o, s.datei))).map(s => new vscode.DocumentLink(new vscode.Range(dok.positionAt(s.von), dok.positionAt(s.bis)), vscode.Uri.file(path.join(o, s.datei)).with({ fragment: `L${s.zeile}` })));
  } }));
  meldungen = vscode.languages.createDiagnosticCollection('dsa-script');
  leiste = vscode.window.createStatusBarItem(vscode.StatusBarAlignment.Left, 50); leiste.command = 'dsaScript.pruefen';
  ctx.subscriptions.push(kanal, meldungen, leiste,
    vscode.languages.registerCompletionItemProvider(SPRACHE, { provideCompletionItems: vorschlaege, resolveCompletionItem: vorschauHolen }, '.', ' '),
    vscode.languages.registerHoverProvider(SPRACHE, { provideHover: hilfe }),
    vscode.languages.registerSignatureHelpProvider(SPRACHE, { provideSignatureHelp: angaben }, '(', ',', ' '),
    vscode.languages.registerDefinitionProvider(SPRACHE, { provideDefinition: definition }),
    vscode.languages.registerReferenceProvider([SPRACHE, ...JSON_DOK], { provideReferences: verweise }),
    vscode.languages.registerHoverProvider(JSON_DOK, { provideHover: jsonHilfe }),
    vscode.languages.registerDefinitionProvider(JSON_DOK, { provideDefinition: jsonDefinition }),
    vscode.languages.registerCompletionItemProvider(JSON_DOK, { provideCompletionItems: jsonVorschlaege }, '.', '"'),
    vscode.languages.registerCodeLensProvider(JSON_DOK, { provideCodeLenses: zaehler }),
    vscode.languages.registerRenameProvider([SPRACHE, ...JSON_DOK], { prepareRename: umbenennenVorbereiten, provideRenameEdits: umbenennen }),
    vscode.workspace.onDidChangeTextDocument(e => { if (e.contentChanges.length && /\.(abt|json)$/i.test(e.document.uri.fsPath)) infoVeraltet(e.document.uri.fsPath); }),
    (() => { const w = vscode.workspace.createFileSystemWatcher('**/*.{abt,json,png}'), weg = u => infoVeraltet(u.fsPath); w.onDidChange(weg); w.onDidCreate(weg); w.onDidDelete(weg); return w; })(),   // von außen geändert, etwa durch Git
    vscode.workspace.onDidSaveTextDocument(d => {
      const o = K.ordnerVon(d.uri.fsPath); if (!o) return;
      if (spiel) kontext('gespeichert', true);   // Schritt „Ändere etwas“ der Einführung
      infos.delete(o);   // eigene Namen, Texte, Verweise
      if (cfg().get('pruefenBeimSpeichern') && /\.(abt|json|png)$/i.test(d.uri.fsPath)) pruefen(o);
    }),
    vscode.window.onDidChangeActiveTextEditor(zeigeLeiste),
    ...(vscode.window.tabGroups ? [vscode.window.tabGroups.onDidChangeTabs(zeigeLeiste), vscode.window.tabGroups.onDidChangeTabGroups(zeigeLeiste)] : []),
    vscode.commands.registerCommand('dsaScript.pruefen', () => { const o = ordnerJetzt(); if (o) pruefen(o, true); else vscode.window.showWarningMessage('DSA Script: Kein Abenteuer offen.'); }),
    vscode.commands.registerCommand('dsaScript.spielStarten', spielStarten),
    vscode.commands.registerCommand('dsaScript.klingeStarten', klingeStarten),
    vscode.commands.registerCommand('dsaScript.spielBeenden', spielBeenden),
    vscode.commands.registerCommand('dsaScript.spielordnerWaehlen', spielordnerWaehlen),
    vscode.commands.registerCommand('dsaScript.neuesAbenteuer', neuesAbenteuer),
    vscode.commands.registerCommand('dsaScript.beispielOeffnen', beispielOeffnen),
    vscode.commands.registerCommand('dsaScript.alsZip', alsZip),
    vscode.commands.registerCommand('dsaScript.einfuehrung', einfuehrung),
    vscode.commands.registerCommand('dsaScript.hausbilder', mitMeldung(hausbilder)),
    vscode.commands.registerCommand('dsaScript.hausvorlagen', mitMeldung(hausvorlagen)),
    vscode.commands.registerCommand('dsaScript.bildUmrechnen', mitMeldung(bildUmrechnen)),
    vscode.commands.registerCommand('dsaScript.anleitung', () => seite('dsa-script/README.md')),
    vscode.workspace.onDidChangeConfiguration(e => { if (e.affectsConfiguration('dsaScript.spielordner')) { geladenAus = null; kontext('spielGefunden', !!spielordnerGefunden()); } }),
    { dispose: spielBeenden });
  kontext('spielLaeuft', false);
  const o = ordnerJetzt(); if (o && cfg().get('pruefenBeimSpeichern')) pruefen(o);
  zeigeLeiste(); kontext('spielGefunden', !!spielordnerGefunden());
  /* F5 startet das Spiel, sobald ein Abenteuer offen ist, auch ohne Cursor im Editor. Sonst greift das F5 von VS Code und sucht eine Erweiterung zum Debuggen */
  const offen = () => kontext('abenteuerOffen', offeneOrdner().some(w => fs.existsSync(path.join(w, 'start.abt'))));
  offen(); ctx.subscriptions.push(vscode.workspace.onDidChangeWorkspaceFolders(offen));
  (async () => { if (!await neuGeoeffnet() && !await begruessen()) spielordnerPruefen(); })();   // höchstens eine Meldung beim Start
  return { kern: K, pruefen, ordnerJetzt, stand: o2 => stand.get(o2), spiel: () => spiel, protokoll: () => protokoll, merken, neuGeoeffnet, orte: () => ({ pruefer: pruefer(''), programm: programm(''), abenteuer: abenteuerordner(), mit: MIT }) };   // für die Tests
}
function deactivate() { spielBeenden(); }
module.exports = { activate, deactivate };
