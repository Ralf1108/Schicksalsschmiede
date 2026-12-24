// Prüft Abenteuer, ohne sie zu spielen: Skripte, Karten, Kämpfe, Wege und ob alles zusammenpasst.
//   node abenteuer/pruefen.mjs abenteuer/suedweg [weitere Ordner]     ohne Ordner: alle in abenteuer/
//   --nutzung              schreibt nutzung.json: wie oft das Abenteuer Talente, Zauber und Eigenschaften nennt, und zeigt eine Übersicht
//   --version-festhalten   schreibt den Aufbau der Spielstände dieser Version nach versionen.json, wenn die Prüfung keine Fehler findet
// Es ist dieselbe Prüfung wie beim Start des Spiels, dazu Hinweise auf Verdächtiges. Ende mit 1, wenn ein Abenteuer Fehler hat.
// Braucht: python test/abenteuer/bauen.py (einmal) und eine eigene Kopie des Spiels (Ordner in DSA_GAME_DIR).
import fs from 'node:fs'; import path from 'node:path'; import { pathToFileURL } from 'node:url'; import { versionen } from './versionen.mjs'; import { nutzung } from './nutzung.mjs';
const HIER = import.meta.dirname, BAU = path.join(HIER, '../test/abenteuer/build/spiel/spiel.mjs'), GOG = ['C:/Program Files (x86)/GOG Galaxy/Games', 'C:/Program Files/GOG Galaxy/Games', 'C:/GOG Games', 'D:/GOG Games'].map(o => o + '/Realms of Arkania'),   // wie SPIELORTE in editor/vscode/kern.js
  SPIEL = process.env.DSA_GAME_DIR || GOG.find(o => fs.existsSync(o + '/SCHICK.DAT')) || GOG[1];
const ende = t => { console.error(t); process.exit(2); };
if (!fs.existsSync(BAU)) ende('Zuerst einmal bauen: python test/abenteuer/bauen.py');
if (!fs.existsSync(SPIEL + '/SCHICK.DAT')) ende(`Das Spiel liegt nicht in ${SPIEL}. Den Ordner in der Umgebungsvariablen DSA_GAME_DIR angeben`);
const { default: Fabrik } = await import(pathToFileURL(BAU));

async function pruefe(ordner) {
  const zeilen = [], aufbau = [], genutzt = [];
  const M = await Fabrik({ preRun: [m => { m.ENV.DSA_PRUEFEN = '1'; }], print: s => { if (s.startsWith('Aufbau: ')) aufbau.push(s.slice(8)); else if (s.startsWith('Nutzung: ')) genutzt.push(s.slice(9)); else if (/^(Hinweis:|In Ordnung|\d+ Fehler)/.test(s)) zeilen.push(s); }, printErr: s => { if (/^(Skript|Abenteuer|Kein Abenteuer)/.test(s)) zeilen.push(s.replace(/^Skript:/, 'Fehler: ').replace('  ', ' ')); } });
  const FS = M.FS; FS.mkdirTree('/spiel/TEMP'); FS.mkdir('/spiel/ABENTEUER');
  for (const f of fs.readdirSync(SPIEL)) if (/\.(DAT|LTX|NVF|CHR|GAM|CFG|EXE|NAM|ADV)$/i.test(f) && !/^unins/i.test(f)) FS.writeFile('/spiel/' + f.toUpperCase(), fs.readFileSync(`${SPIEL}/${f}`));
  const hinein = (von, nach, tiefe = 0) => { for (const f of fs.readdirSync(von)) { const p = path.join(von, f); if (fs.statSync(p).isFile()) FS.writeFile(`${nach}/${f}`, fs.readFileSync(p)); else if (tiefe < 3 && !(tiefe === 0 && f === 'quelle')) { FS.mkdir(`${nach}/${f}`); hinein(p, `${nach}/${f}`, tiefe + 1); } } };   // Unterordner: Bildersatz einer Stadt, bilder/ mit bilder/wand/
  hinein(ordner, '/spiel/ABENTEUER');
  const start = path.join(ordner, 'start.abt'), unten = fs.existsSync(start) && fs.readFileSync(start, 'utf8').match(/^erg(?:ä|ae)nzt "([\w-]+)"/m)?.[1];
  if (unten && fs.existsSync(path.join(HIER, unten))) { FS.mkdirTree('/spiel/abenteuer/' + unten); hinein(path.join(HIER, unten), '/spiel/abenteuer/' + unten); }
  FS.chdir('/spiel'); let schlecht = true;
  try { schlecht = M.callMain([]) !== 0; } catch (e) { if (e?.name !== 'ExitStatus') zeilen.push(!fs.existsSync(start) ? 'Fehler: start.abt fehlt. Dort beginnt jedes Abenteuer' : `Fehler: Die Prüfung ist abgebrochen (${e?.message ?? JSON.stringify(e)})`); else schlecht = e.status !== 0; }
  if (schlecht && !zeilen.some(z => z.startsWith('Fehler:'))) zeilen.push('Fehler: Das Spiel ließ sich nicht starten');
  const n = schlecht ? null : nutzung(ordner, genutzt, NUTZUNG);
  if (aufbau.length || n?.hinweise.length) {   // Spielstände: Vergleich mit versionen.json
    const v = aufbau.length ? versionen(ordner, aufbau, !schlecht && FESTHALTEN) : { fehler: [], hinweise: [] }; v.hinweise.push(...(n?.hinweise ?? []));
    const ende = zeilen.findIndex(z => /^(In Ordnung|\d+ Fehler)/.test(z)), alt = zeilen.splice(ende < 0 ? zeilen.length : ende);
    zeilen.push(...v.fehler.map(t => 'Fehler: ' + t), ...v.hinweise.map(t => 'Hinweis: ' + t)); if (v.fehler.length) schlecht = true;
    const f = zeilen.filter(z => z.startsWith('Fehler:')).length, h = zeilen.filter(z => z.startsWith('Hinweis:')).length;
    if (alt.length || v.fehler.length) zeilen.push(f ? `${f} Fehler, ${h} Hinweise` : `In Ordnung, ${h} Hinweise`);
    if (v.meldung) zeilen.push(v.meldung);
  }
  if (n?.meldung) zeilen.push(n.meldung);
  console.log([path.basename(path.resolve(ordner)), ...zeilen.map(z => '  ' + z)].join('\n')); if (n?.text) console.log(n.text.replace(/^/gm, '  '));
  return !schlecht;
}
const FESTHALTEN = process.argv.includes('--version-festhalten'), NUTZUNG = process.argv.includes('--nutzung'), ordner = process.argv.slice(2).filter(a => !a.startsWith('--')); let gut = true;
for (const o of ordner.length ? ordner : fs.readdirSync(HIER, { withFileTypes: true }).filter(d => d.isDirectory() && fs.existsSync(path.join(HIER, d.name, 'start.abt'))).map(d => path.join(HIER, d.name))) {
  if (!fs.existsSync(o) || !fs.statSync(o).isDirectory()) ende(`Kein Ordner: ${o}`);
  gut = await pruefe(o) && gut;
}
process.exitCode = gut ? 0 : 1;
