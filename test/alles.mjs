// Alle nötigen Tests auf einmal, parallel (so viele gleichzeitig wie logische Kerne, weniger zwei).
//   node test/alles.mjs                 testet, was die Änderungen seit dem letzten Commit betreffen (samt neuen Dateien)
//   node test/alles.mjs --seit <ref>    ebenso seit <ref>, etwa origin/modularisierung vor dem Pushen
//   node test/alles.mjs --alle          alles, etwa vor einem Release
//   node test/alles.mjs --zeige         nur zeigen, was liefe
//   --parallel <n>                      andere Zahl gleichzeitiger Läufe
// Ausgabe jedes Laufs: test/ausgabe/<name>.txt. Am Ende eine Tabelle, Rückgabe 1, wenn etwas nicht bestanden ist.
import { spawn, execSync } from 'node:child_process';
import fs from 'node:fs'; import path from 'node:path'; import http from 'node:http'; import os from 'node:os';
import { fileURLToPath } from 'node:url';

const REPO = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const arg = (n, v) => { const i = process.argv.indexOf('--' + n); return i < 0 ? v : process.argv[i + 1]; }, hat = n => process.argv.includes('--' + n);
const PARALLEL = Number(arg('parallel', Math.max(1, os.availableParallelism() - 2))),	// zwei Kerne bleiben für die Arbeit am Rechner
  AUSGABE = path.join(REPO, 'test/ausgabe');

/* ---------- Was hat sich geändert ---------- */
const git = c => execSync(`git ${c}`, { cwd: REPO, encoding: 'utf8' }).split('\n').filter(Boolean);
const geaendert = [...new Set([...git('diff --name-only HEAD'), ...git('ls-files -o --exclude-standard'), ...(arg('seit') ? git(`diff --name-only ${arg('seit')}`) : [])])];
const trifft = re => hat('alle') || geaendert.some(f => re.test(f));
const SPIELCODE = /^(Quelle|Nativ)\//, ABENTEUER = /^(abenteuer|test\/abenteuer)\//, VORLAGE = /^abenteuer\/vorlage\//,
  ERWEITERUNG = /^editor\/vscode\//, WEB = /^web\//, DOKU = /\.md$/;
const spiel = trifft(SPIELCODE), abenteuer = spiel || trifft(ABENTEUER), erweiterung = spiel || trifft(ERWEITERUNG) || trifft(VORLAGE),
  web = spiel || trifft(WEB) || trifft(ERWEITERUNG) || trifft(VORLAGE), doku = abenteuer || erweiterung || trifft(DOKU);

/* ---------- Die Läufe: name, Befehl, braucht (Bauten), schwer (zählt als Spiel) ---------- */
const N = ['node'], L = [];
const lauf = (name, befehl, braucht = [], extra = {}) => L.push({ name, befehl, braucht, ...extra });
if (spiel || abenteuer || erweiterung || doku) lauf('bau: Spiel für Tests', ['python', 'test/abenteuer/bauen.py'], [], { bau: true });
if (web) lauf('bau: Browser', ['python', 'web/bauen_web.py'], [], { bau: true });
if (spiel) lauf('bau: Windows', ['python', 'Nativ/bauen_port.py', 'alles'], [], { bau: true, warnungen: true });
const T = 'bau: Spiel für Tests';
if (abenteuer) {
  for (const a of ['', '--leer', '--ergaenzung', '--daten', '--umstellung', '--helden', '--menue', '--neuladen', '--pruefung'])
    lauf('prüfe ' + (a || 'Standard'), [...N, 'test/abenteuer/pruefe.mjs', ...(a ? [a] : [])], [T]);
  lauf('Skript gegen C', [...N, 'test/abenteuer/pruefe.mjs', '--gegen', 'spiel'], [T]);
  lauf('Quelle wie Hauptprojekt', ['python', 'Nativ/tools/haken_pruefen.py'], [], { gut: t => /für Borland anders: 0,/.test(t) });
  lauf('alle Abenteuer', [...N, 'abenteuer/pruefen.mjs'], [T], { gut: t => (t.match(/In Ordnung, 0 Hinweise/g) || []).length >= 7 && !/Fehler|Hinweis:/.test(t.replace(/0 Hinweise/g, '')) });
  for (const a of ['abenteuer/sonnenkoenig', 'abenteuer/muehle', 'abenteuer/suedweg', 'abenteuer/vorlage', 'test/abenteuer/bausteine', 'test/abenteuer/uebergabe'])
    lauf('Lösung ' + path.basename(a), [...N, 'test/abenteuer/pruefe.mjs', '--loesung', '--abenteuer', a], [T]);
}
if (doku) lauf('prüfe --sprache', [...N, 'test/abenteuer/pruefe.mjs', '--sprache'], [T]);
if (erweiterung) { lauf('Erweiterung: Kern', [...N, 'editor/vscode/test/kern_test.js'], []); lauf('Erweiterung: VS Code', [...N, 'editor/vscode/test/vscode_test.js'], [T]); }
if (web) { lauf('Browser: Spielstände', [...N, 'web/test/staendetest.js'], ['bau: Browser'], { seite: true }); for (const g of ['pc', 'handy']) lauf(`Browser: Knöpfe und ZIP, ${g}`, [...N, 'web/test/bedientest.js', g], ['bau: Browser'], { seite: true }); }
if (web) lauf('Browser: Original in C', [...N, 'web/test/rauchtest.js', 'original'], ['bau: Browser'], { seite: true, gut: t => /^in Ordnung/m.test(t) && !/FEHLER/.test(t) });
if (web) lauf('Browser: Sonderoptionen', [...N, 'web/test/rauchtest.js', 'original', 'sonder', 'abenteuer=muehle'], ['bau: Browser'], { seite: true, gut: t => /^in Ordnung/m.test(t) && !/FEHLER/.test(t) });
if (web) { lauf('Editor im Browser: PC', [...N, 'web/test/editortest.js'], ['bau: Browser'], { seite: true }); lauf('Editor im Browser: Handy', [...N, 'web/test/editortest.js', 'handy'], ['bau: Browser'], { seite: true }); }

console.log(hat('alle') ? 'Alles.' : `${geaendert.length} geänderte Dateien${geaendert.length ? ': ' + geaendert.slice(0, 8).join(', ') + (geaendert.length > 8 ? ', …' : '') : ''}`);
if (!L.length) { console.log('Nichts zu testen.'); process.exit(0); }
console.log(`${L.length} Läufe, höchstens ${PARALLEL} gleichzeitig: ${L.map(l => l.name).join(' · ')}`);
if (hat('zeige')) process.exit(0);

/* ---------- Server für den Editortest (web/dist) ---------- */
let SEITE = null;
if (L.some(l => l.seite)) {
  const wurzel = path.join(REPO, 'web/dist');
  const ART = { '.html': 'text/html', '.js': 'text/javascript', '.mjs': 'text/javascript', '.wasm': 'application/wasm', '.json': 'application/json', '.css': 'text/css', '.png': 'image/png', '.svg': 'image/svg+xml' };
  const server = http.createServer((req, res) => {
    let p = decodeURIComponent(new URL(req.url, 'http://x').pathname); if (p.endsWith('/')) p += 'index.html';
    const d = path.join(wurzel, p); if (!d.startsWith(wurzel) || !fs.existsSync(d) || fs.statSync(d).isDirectory()) { res.writeHead(404); res.end(); return; }
    res.writeHead(200, { 'Content-Type': ART[path.extname(d)] || 'application/octet-stream' }); fs.createReadStream(d).pipe(res);
  });
  await new Promise(f => server.listen(0, '127.0.0.1', f)); SEITE = `http://127.0.0.1:${server.address().port}/`; server.unref();
}

/* ---------- Ausführen ---------- */
fs.mkdirSync(AUSGABE, { recursive: true });
const datei = n => path.join(AUSGABE, n.replace(/[^\wäöüß-]+/g, '_') + '.txt');
const start = Date.now(), fertig = new Map(); let laufend = 0;
const bestanden = (l, code, t) => code === 0 && !/NICHT BESTANDEN|FEHLGESCHLAGEN/.test(t) && (!l.warnungen || !/warning/i.test(t)) && (l.gut ? l.gut(t) : !l.bau ? /BESTANDEN/.test(t) : true);
function starte(l) {
  laufend++; const t0 = Date.now(); let text = '';
  const env = { ...process.env, ...(SEITE ? { SEITE } : {}) };
  const p = spawn(l.befehl[0], l.befehl.slice(1), { cwd: REPO, env, windowsHide: true });
  p.stdout.on('data', d => text += d); p.stderr.on('data', d => text += d);
  const ende = code => {
    laufend--; fs.writeFileSync(datei(l.name), text);
    const ok = bestanden(l, code, text), letzte = text.trim().split('\n').filter(z => z.trim()).at(-1) ?? '';
    fertig.set(l.name, { ok, s: Math.round((Date.now() - t0) / 1000), letzte: letzte.replace(/\s+/g, ' ').slice(0, 90) });
    console.log(`${ok ? 'ok  ' : 'NEIN'} ${l.name} (${fertig.get(l.name).s} s)${ok ? '' : ': ' + fertig.get(l.name).letzte}`);
    weiter();
  };
  p.on('close', ende); p.on('error', e => { text += String(e); ende(1); });
}
const bereit = l => l.braucht.every(b => fertig.has(b) || !L.some(x => x.name === b));
const kaputt = l => l.braucht.some(b => fertig.has(b) && !fertig.get(b).ok);
let warteschlange = [...L];
function weiter() {
  for (const l of warteschlange.filter(kaputt)) { fertig.set(l.name, { ok: false, s: 0, letzte: 'nicht gelaufen, ein Bau ist fehlgeschlagen' }); console.log(`NEIN ${l.name}: nicht gelaufen, Bau fehlgeschlagen`); }
  warteschlange = warteschlange.filter(l => !fertig.has(l.name));
  for (const l of [...warteschlange]) { if (laufend >= PARALLEL) break; if (bereit(l)) { warteschlange.splice(warteschlange.indexOf(l), 1); starte(l); } }
  if (!laufend && !warteschlange.length) schluss();
}
function schluss() {
  const alle = [...fertig.values()], schlecht = [...fertig].filter(([, e]) => !e.ok);
  console.log(`\n${schlecht.length ? 'NICHT BESTANDEN' : 'BESTANDEN'}: ${alle.length - schlecht.length} von ${alle.length} Läufen in ${Math.round((Date.now() - start) / 1000)} s. Ausgaben: test/ausgabe/`);
  for (const [n, e] of schlecht) console.log(`  ${n}: ${e.letzte}`);
  process.exit(schlecht.length ? 1 : 0);
}
weiter();
