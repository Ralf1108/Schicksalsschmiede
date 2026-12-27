// Vergleichstests fuer das Abenteuer. Aufruf siehe test/README.md.
//   node pruefe.mjs                     alle Faelle gegen referenz.tsv
//   node pruefe.mjs --aufnehmen         referenz.tsv neu schreiben
//   node pruefe.mjs --gegen NAME        zwei gebaute Fassungen direkt vergleichen, zeigt den ersten Unterschied je Fall
//   node pruefe.mjs --gegen spiel --wild --saaten 60   Skript gegen C mit seltenen Lagen (volle Rucksaecke, geteilte Gruppe ...)
//   node pruefe.mjs --leer              Basissystem mit leerem Abenteuer (bauen.py --leer --ziel leer): nichts darf abstuerzen
//   node pruefe.mjs --loesung --abenteuer ../../abenteuer/sonnenkoenig    Abenteuer bis zum Ende spielen (loesung.mjs)
//   node pruefe.mjs --pruefung              abenteuer/pruefen.mjs: Einstieg und was nur zusammen stimmt
//   node pruefe.mjs --umstellung            alter Spielstand in neuer Version eines Abenteuers, Gebäude und Dungeonausgang (umstellung.mjs)
//   node pruefe.mjs --neuladen              neu laden im laufenden Spiel (F9): neue Fassung, Fehler im Skript (neuladen.mjs)
//   node pruefe.mjs --zeige ART A B S   Protokoll eines Falls ausgeben
//   Auswahl: --art feld,reise  --nur 4  --saaten 8  --ziel NAME
import fs from 'node:fs'; import os from 'node:os'; import { spawn } from 'node:child_process'; import path from 'node:path'; import { fileURLToPath, pathToFileURL } from 'node:url';
const skriptDateien = o => ['start.abt', ...(fs.existsSync(`${o}/skripte`) ? fs.readdirSync(`${o}/skripte`).filter(f => f.endsWith('.abt')).sort().map(f => 'skripte/' + f) : [])].filter(f => fs.existsSync(`${o}/${f}`));   // start.abt oben, alle weiteren in skripte/
const HIER = path.dirname(fileURLToPath(import.meta.url));
const arg = (n, v) => { const i = process.argv.indexOf('--' + n); return i < 0 ? v : process.argv[i + 1]; }, hat = n => process.argv.includes('--' + n);
const SPIEL = process.env.DSA_GAME_DIR || 'C:/Program Files/GOG Galaxy/Games/Realms of Arkania';
const ARTEN = ['feld', 'truhe', 'reise', 'gebaeude', 'auskunft', 'gespraech', 'daspota', 'kampftext', 'gegenstand', 'stunden', 'kneipe', 'nsc', 'betreten', 'begegnung', 'sonder',
  'kampf', 'tuer', 'schritt', 'schmied', 'abschied', 'karte', 'ablegen', 'hafen', 'reiseweg', 'todesfalle', 'dialog', 'frage'];
const HELDEN = ['ARBOSH', 'HJALDIS', 'RHENAYA', 'TALIMEE', 'TAMION', 'YARANO'];
const EBENEN = [0, 6, 2, 2, 1, 1, 2, 3, 1, 2, 3, 1, 2, 1, 5, 4];   // je Dungeon 1..15
const bis = (a, b) => Array.from({ length: b - a + 1 }, (_, i) => a + i);

function* faelle() {
  const D = bis(1, 15), ort = (t, l) => l.map(i => [t, i]);
  const L_feld = function* () { for (const d of D) for (let p = 0; p < EBENEN[d] * 256; p++) yield [d, p]; };
  const L = {
    feld: L_feld, truhe: L_feld,
    reise: () => [...bis(1, 146).map(i => [i, 0]), [71, 40]] /* 71 auf Oberorken-Felsteyn (Landweg 40): Kraeuterplatz, Fix 464 */, gebaeude: () => [...ort(1, bis(1, 48)), ...ort(GEB.phex, bis(1, 28)), ...ort(GEB.see, [1])],
    auskunft: () => bis(1, 15).map(i => [i, 0]), gespraech: () => [[0, 0], [12, 1], [17, 0], [18, 0], [19, 0], [19, 1], [6, 0], [6, 1], [7, 0], [7, 1], [7, 2], [8, 0], [8, 1], [8, 2], [9, 0], [9, 1], [10, 0], [10, 1], [11, 0], [11, 2], [12, 0]],
    daspota: () => bis(0, 30).map(i => [i, 0]), kampftext: function* () { for (const d of D) for (let f = 1; f < 200; f++) yield [d, f]; },
    gegenstand: function* () { for (let i = 1; i < 254; i++) { yield [i, 0]; yield [i, 7]; } }, stunden: () => D.flatMap(d => [1, 5, 30].map(h => [d, h])),
    kneipe: () => [...bis(1, 52).map(t => [t, 1 + t % 80]), ...NSC, ...KNEIPEN], nsc: () => [...bis(1, 52).map(t => [t, 0]), ...NSC], betreten: () => D.map(d => [d, 0]), begegnung: () => bis(1, 59).map(i => [i, 0]), sonder: () => [[0, 0], [1, 0], [10, 0], [10, 1]],
    kampf: () => bis(1, 257).map(f => [f, f % 4 ? 0 : 15]), tuer: L_feld, schritt: L_feld, schmied: () => bis(0, 41).map(i => [i, 0]), abschied: () => bis(1, 6).flatMap(n => [1, 5, 39, 49].map(t => [n, t])),
    karte: () => bis(1, 52).map(t => [t, 0]), ablegen: () => bis(1, 253).flatMap(i => [[i, 2 * 256 + 153], [i, 256 + 226], [i, 40]]), hafen: () => bis(1, 52).map(t => [t, 0]),
    reiseweg: () => bis(1, 52).flatMap(t => [1, 2, 3].map(w => [t, w])), todesfalle: () => [[1, 1], [3, 2], [3, 0]],
    dialog: function* () { for (const [g, n] of [[0, 1], [3, 8], [4, 8], [5, 8], [6, 2], [7, 3], [8, 3], [9, 2], [10, 2], [11, 3], [12, 3], [17, 1], [18, 1]]) for (let p = 0; p < n; p++) for (let z = 0; z < 60; z++) yield [g * 8 + p, z]; },
    frage: function* () { const bereich = [257, 1, 77, 52, 52, 14, 41, 41, 0, 59, 59, 59, 52, 45, 0, 0, 0, 0, 15, 0, 1, 0, 257, 1]; for (let a = 0; a < bereich.length; a++) for (let b = 0; b <= bereich[a]; b++) yield [a, b]; for (const [o, k] of KNEIPEN) yield [19, o * 100 + k]; },
  };
  const art = arg('art'), nur = arg('nur');
  for (const a of art ? art.split(',') : ARTEN) for (const [x, y] of L[a]()) if (!nur || nur.split(',').includes(String(x))) yield [a, x, y];
}
const GEB = { phex: 49, see: 0 };
let NSC = [], KNEIPEN = [];   // Kneipen, in denen Begleiter sitzen oder die Handlung weitergeht
const SAAT = { feld: 3, truhe: 16, reise: 24, gebaeude: 24, auskunft: 48, gespraech: 48, daspota: 8, kampftext: 1, gegenstand: 2, stunden: 6, kneipe: 12, nsc: 8, betreten: 2, begegnung: 24, sonder: 24,
  kampf: 4, tuer: 8, schritt: 2, schmied: 24, abschied: 12, karte: 1, ablegen: 2, hafen: 12, reiseweg: 4, todesfalle: 8, dialog: 4, frage: 4 };
{ const t = fs.readFileSync(HIER + '/../../Nativ/src/common.h', 'latin1'); GEB.phex = +t.match(/TOWN_ID_PHEXCAER\s*=\s*(\d+)/)[1]; GEB.see = +t.match(/TOWN_ID_EINSIEDLERSEE\s*=\s*(\d+)/)[1];
  const ort = l => l.map(([n, w]) => [+t.match(new RegExp(`TOWN_ID_${n}\\s*=\\s*(\\d+)`))[1], w]);
  NSC = ort([['CLANEGH', 48], ['PHEXCAER', 40], ['OVERTHORN', 60], ['THORWAL', 6], ['PREM', 74], ['MANRIN', 87]]);
  KNEIPEN = ort([['SKJAL', 69], ['VIDSAND', 84], ['ANGBODIRTAL', 27], ['ANGBODIRTAL', 28], ['BREIDA', 14], ['BREIDA', 15], ['HJALSINGOR', 61], ['HJALSINGOR', 62], ['PHEXCAER', 35]]); }

const ZIEL = arg('ziel', 'spiel');
const erreicht = new Set(), skriptzeilen = new Set(), laufzeitfehler = new Set();
const SKRIPTE = hat('ergaenzung') ? HIER + '/ergaenzung' : arg('abenteuer', HIER + '/../../abenteuer/schicksalsklinge');
async function lade(ziel, skript = !hat('leer') && !hat('ohne-skript'), SKRIPTE_ = SKRIPTE, vorab = null) {
  const SKRIPTE = SKRIPTE_;
  const { default: Fabrik } = await import(pathToFileURL(`${HIER}/build/${ziel}/spiel.mjs`));
  let zeilen = [], bereit = false, kaputt; const gesehen = new Set(), latin = new TextDecoder('latin1');
  const M = await Fabrik({ preRun: [m => { if ((hat('leer') || hat('sprache')) && m.ENV) m.ENV.DSA_FASSUNG = 'leer'; if (process.env.DSA_PROTOKOLL && m.ENV) m.ENV.DSA_PROTOKOLL = process.env.DSA_PROTOKOLL; if (hat('sprache') && m.ENV) m.ENV.DSA_TESTFASSUNGEN = '1'; }], print: s => hat('laut') && console.log(s), printErr: s => { if (s.startsWith('Skript:') && !bereit) kaputt ??= s; else if (s.startsWith('Skript:')) laufzeitfehler.add(s); if (hat('laut')) console.error(s); },
    zeile: p => { let e = p; while (M.HEAPU8[e]) e++; zeilen.push(latin.decode(M.HEAPU8.subarray(p, e))); },
    antwort: (k, l, wer) => (wer ?? M.spieler)(Buffer.from(M.HEAPU8.subarray(k, M.HEAPU8.indexOf(0, k))).toString('latin1'), l ? Buffer.from(M.HEAPU8.subarray(l, M.HEAPU8.indexOf(0, l))).toString('latin1').split('\n').slice(0, -1) : []),
    eingabe: (k, z) => { const l = p => Buffer.from(M.HEAPU8.subarray(p, M.HEAPU8.indexOf(0, p))).toString('latin1'), t = Buffer.from(M.eintippen?.(l(k)) ?? 'TEST', 'latin1'); M.HEAPU8.set(t, z); M.HEAPU8[z + t.length] = 0; },
    skriptzeile: (p, z) => { const k = p * 65536 + z; if (!gesehen.has(k)) { gesehen.add(k); skriptzeilen.add(M.UTF8ToString(p) + ':' + z); } },
    funktion: p => erreicht.add(M.UTF8ToString(p)),
    held: (i, z, n) => { const d = fs.readFileSync(`${SPIEL}/${HELDEN[i]}.CHR`); M.HEAPU8.set(d.subarray(0, n), z); return 1; } });
  const FS = M.FS; FS.mkdir('/spiel');
  for (const f of fs.readdirSync(SPIEL)) if (/\.(DAT|LTX|NVF|CHR|GAM|CFG|EXE|NAM|ADV)$/i.test(f) && !/^unins/i.test(f)) FS.writeFile('/spiel/' + f.toUpperCase(), fs.readFileSync(`${SPIEL}/${f}`));
  if (!FS.analyzePath('/spiel/TEMP').exists) FS.mkdir('/spiel/TEMP');
  for (const f of skript && fs.existsSync(SKRIPTE) ? skriptDateien(SKRIPTE) : []) {   // baut auf einem anderen Abenteuer auf
    const g = fs.readFileSync(`${SKRIPTE}/${f}`, 'utf8').match(/^ergänzt "(.+)"/m)?.[1]; if (!g) continue;
    FS.mkdirTree(`/spiel/abenteuer/${g}/skripte`); for (const n of skriptDateien(`${HIER}/../../abenteuer/${g}`)) FS.writeFile(`/spiel/abenteuer/${g}/${n}`, fs.readFileSync(`${HIER}/../../abenteuer/${g}/${n}`));
  }
  if (skript && fs.existsSync(SKRIPTE)) { FS.mkdir('/spiel/ABENTEUER'); const hinein = (von, nach, tiefe) => { for (const f of fs.readdirSync(von)) { const p = `${von}/${f}`; if (fs.statSync(p).isFile()) FS.writeFile(`${nach}/${f}`, fs.readFileSync(p)); else if (tiefe < 3 && !(tiefe === 0 && f === 'quelle')) { FS.mkdir(`${nach}/${f}`); hinein(p, `${nach}/${f}`, tiefe + 1); } } }; hinein(SKRIPTE, '/spiel/ABENTEUER', 0); }   // Unterordner: Bildersatz einer Stadt, bilder/ mit bilder/wand/
  FS.chdir('/spiel'); vorab?.vorher(M);   // menue.mjs: Abenteuer hinlegen, Antworten fürs Startmenü
  const stapel = M.stackSave();
  try { M.callMain([]); throw new Error('Spiel endete, bevor ein Ort betreten wurde'); } catch (e) { if (e?.abbruch !== 1) throw kaputt && !vorab?.fehler ? new Error(kaputt) : e; }
  if (kaputt && !vorab?.fehler) { console.error(kaputt); process.exit(3); }
  bereit = true; process.exitCode = 0;   // Emscripten hat beim gewollten Abbruch 1 gesetzt
  M.stackRestore(stapel);
  if (M._gruppe() < 1) throw new Error('keine Helden');
  const ende = M._speicherende(), bild = M.HEAPU8.slice(0, ende), TEMP = FS.cwd() + '/TEMP/', temp = new Map(FS.readdir(TEMP).filter(f => f[0] !== '.').map(f => [f, FS.readFile(TEMP + f)]));
  const ruecksetzen = () => {
    { const jetzt = M._speicherende(); M.HEAPU8.set(bild); if (jetzt > ende) M.HEAPU8.fill(0, ende, jetzt); } M.stackRestore(stapel);
    for (const f of FS.readdir(TEMP)) if (f[0] !== '.' && !temp.has(f)) FS.unlink(TEMP + f);
    for (const [f, d] of temp) FS.writeFile(TEMP + f, d);
    for (let i = 3; i < FS.streams.length; i++) if (FS.streams[i]) FS.close(FS.streams[i]);
  };
  if (hat('laut')) console.error('Speicherbild', ende);
  return { M, ruecksetzen, latin, sprache(t) { ruecksetzen(); M._fenster_umbrechen(1); const p = M.stringToNewUTF8(t), r = Buffer.from(M.HEAPU8.slice(M._sprache(p)).subarray(0, 600)).toString('latin1').split('\0')[0]; M.stackRestore(stapel); return r; },
  lauf(art, a, b, saat, mit) {
    ruecksetzen(); zeilen = []; let schluss = '';
    try { if (!M._fall(ARTEN.indexOf(art), a, b, saat, mit ? 1 : 0)) return null; }
    catch (e) { schluss = e?.abbruch === 2 ? 'ENDLOS' + (mit ? '\n' + M.UTF8ToString(M._zuletzt()) + '\n' + e.ort : '') : e instanceof WebAssembly.RuntimeError || e instanceof RangeError ? 'ABSTURZ ' + e.message + (mit ? '\n' + e.stack : '') : e?.name === 'ExitStatus' ? 'ENDE' : null; if (schluss === null) throw e; }
    M.stackRestore(stapel); M._ende();
    return { h: (M._summe1() >>> 0).toString(16).padStart(8, '0') + (M._summe2() >>> 0).toString(16).padStart(8, '0') + (schluss ? '!' + schluss.split('\n')[0] : ''), zeilen, schluss };
  } };
}

const t0 = Date.now(), datei = HIER + '/referenz.tsv';
if (hat('ergaenzung')) {   // ersetzt Eingang und Schritt der Wolfshöhle, alles andere bleibt
  const M = await lade(ZIEL); let schlecht = 0;
  const pruef = (was, gut) => { if (!gut) { schlecht++; console.log('FEHLER: ' + was); } };
  const zeilen = (...f) => M.lauf(...f, true).zeilen.join('\n');
  pruef('neuer Eingang', /gs_x\[0\] 9->3\b/.test(zeilen('betreten', 4, 0, 0)) && /gs_y\[0\] 8->5\b/.test(zeilen('betreten', 4, 0, 0)));
  pruef('anderer Eingang unverändert', /gs_x\[0\] 9->6\b/.test(zeilen('betreten', 5, 0, 0)));
  pruef('neuer Schritt', /gs_dng04_corpse0_flag/.test(zeilen('feld', 4, 136, 1)));
  console.log(`Ergänzung: ${schlecht ? 'NICHT ' : ''}BESTANDEN`); process.exitCode = schlecht ? 1 : 0;
}
else if (hat('sprache')) { const { sprachtest } = await import('./sprache.mjs'); sprachtest(await lade(arg('ziel', 'spiel'), false)); }
else if (hat('pruefung')) { const { pruefung } = await import('./pruefung.mjs'); pruefung(); }
else if (hat('neuladen')) { const { neuladen } = await import('./neuladen.mjs'); await neuladen(o => lade(ZIEL, true, o), laufzeitfehler, `${HIER}/umstellung/alt`, `${HIER}/umstellung/neu`); }
else if (hat('menue')) { const { menue } = await import('./menue.mjs'); await menue(lade, ZIEL, HIER); }
else if (hat('helden')) { const { helden } = await import('./helden.mjs'); await helden(o => lade(ZIEL, true, o), laufzeitfehler, HIER); }
else if (hat('umstellung')) { const { umstellung } = await import('./umstellung.mjs'); await umstellung(v => lade(ZIEL, true, `${HIER}/umstellung/${v}`), laufzeitfehler); }
else if (hat('daten')) { const { datentest } = await import('./daten.mjs'); await datentest((await lade(ZIEL)).M, () => lade(ZIEL, true, `${HIER}/../../abenteuer/sonnenkoenig`), () => lade(ZIEL, true, `${HIER}/../../abenteuer/vorlage`)); }
else if (hat('loesung')) { const { loesung } = await import('./loesung.mjs'); await loesung(o => lade(ZIEL, undefined, o ?? SKRIPTE), skriptzeilen, laufzeitfehler, SKRIPTE); }
else if (hat('zeige')) {
  const i = process.argv.indexOf('--zeige'), [art, a, b, s] = process.argv.slice(i + 1), r = (await lade(ZIEL)).lauf(art, +a, +b, +s, true);
  console.log(r ? r.zeilen.join('\n') + '\n' + r.schluss + '\n' + r.h : 'gibt es nicht');
} else if (hat('teil')) { await arbeite(...arg('teil').split('/').map(Number)); } else await leite();

// Ein Kindprozess: jeder n-te Fall, Ergebnis als JSON-Zeilen
async function arbeite(k, n) {
  const S = await lade(ZIEL), T = hat('gegen') ? await lade(arg('gegen'), false) : null; let nr = 0;
  for (const [art, a, b] of faelle()) {
    if (nr++ % n !== k) continue;
    const e = { k: `${art} ${a} ${b}`, laeufe: 0, endlos: 0, absturz: 0, anders: 0, text: [] }; let h = 5381n;
    const von = hat('wild') ? 100000 : 0; for (let s = von; s < von + +arg('saaten', SAAT[art]); s++) {
      const r = S.lauf(art, a, b, s); if (!r) { if (s === von && art !== 'tuer') break; continue; }   // gibt es den Fall mit der ersten Saat nicht (etwa keine Truhe), dann mit keiner. Nur Türen hängen von der Saat ab
      e.laeufe++; if (r.schluss.startsWith('ENDLOS')) e.endlos++; else if (r.schluss.startsWith('ABSTURZ')) { e.absturz++; e.text.push(`${art} ${a} ${b} ${s}: ${r.schluss}`); }
      for (const c of r.h.slice(0, 16)) h = (h * 33n + BigInt(c.charCodeAt(0))) & 0xffffffffffffffffn;
      if (T && T.lauf(art, a, b, s)?.h !== r.h && e.anders++ < 1) {
        const x = S.lauf(art, a, b, s, true).zeilen, y = T.lauf(art, a, b, s, true)?.zeilen ?? []; let i = 0; while (i < x.length && x[i] === y[i]) i++;
        e.text.push(`UNTERSCHIED --zeige ${art} ${a} ${b} ${s}, Zeile ${i}\n  vorher: ${x[i - 1]}\n  ${ZIEL}: ${x[i]}\n  ${arg('gegen')}: ${y[i]}`);
      }
    }
    if (e.laeufe) { e.h = h.toString(16); process.stdout.write(JSON.stringify(e) + '\n'); }
  }
  process.stdout.write(JSON.stringify({ erreicht: [...erreicht], skriptzeilen: [...skriptzeilen], laufzeitfehler: [...laufzeitfehler] }) + '\n');
}

async function leite() {
  for (const z of [ZIEL, arg('gegen')]) if (z && !fs.existsSync(`${HIER}/build/${z}/spiel.mjs`)) { console.log(`${z} ist nicht gebaut: python test/abenteuer/bauen.py --ziel ${z}`); process.exit(2); }
  const n = +arg('prozesse', Math.max(1, Math.min(12, os.cpus().length - 2))), alles = []; let kaputt = 0;
  await Promise.all(bis(0, n - 1).map(k => new Promise(fertig => {
    const c = spawn(process.execPath, [fileURLToPath(import.meta.url), ...process.argv.slice(2), '--teil', `${k}/${n}`], { stdio: ['ignore', 'pipe', 'inherit'] }); let t = '';
    c.stdout.setEncoding('utf8'); c.stdout.on('data', d => t += d);
    c.on('close', rc => { if (rc) kaputt++; for (const z of t.split('\n')) if (z) alles.push(JSON.parse(z)); fertig(); });
  })));
  const ref = new Map(), vergleich = !hat('gegen') && !hat('aufnehmen') && !hat('saaten') && !hat('leer');
  if (vergleich || hat('aufnehmen') && fs.existsSync(datei)) for (const z of fs.readFileSync(datei, 'utf8').split('\n')) { const [k, h] = z.split('\t'); if (h) ref.set(k, h); }
  const erg = new Map(), stat = {}, text = []; let fehler = 0;
  for (const e of alles) { if (e.erreicht) { e.erreicht.forEach(f => erreicht.add(f)); e.skriptzeilen.forEach(f => skriptzeilen.add(f)); e.laufzeitfehler.forEach(f => laufzeitfehler.add(f)); continue; } erg.set(e.k, e); }
  for (const [art, a, b] of faelle()) {
    const k = `${art} ${a} ${b}`, e = erg.get(k); if (!e) { if (vergleich && ref.has(k)) { fehler++; text.push(`FEHLT ${k}`); } continue; }
    const st = stat[art] ??= { orte: 0, laeufe: 0, anders: 0, endlos: 0, absturz: 0 };
    st.orte++; st.laeufe += e.laeufe; st.endlos += e.endlos; st.absturz += e.absturz; if (hat('leer') && e.absturz) fehler++; text.push(...e.text);
    if (e.anders || vergleich && ref.get(k) !== e.h) { st.anders++; fehler++; if (vergleich) text.push(`ABWEICHUNG ${k}: ${ref.get(k) ?? 'fehlt in der Referenz'} -> ${e.h}`); }
  }
  if (!hat('leer') && !hat('ohne-skript') && fs.existsSync(SKRIPTE)) {   // welche Skriptzeilen liefen
    let alle = 0; const offen = [];
    for (const f of skriptDateien(SKRIPTE)) fs.readFileSync(`${SKRIPTE}/${f}`, 'utf8').split(/\r?\n/).forEach((z, i) => {
      if (/^\s+\S/.test(z) && !/^\s+(#|sonst\s*$|wiederhole\s*$|schritt\s*$|kampftext|truhe |öffnen|falle\b|beute\s*$|inhalt|schloss|ap \d|geld \d|proviant)/.test(z)) { alle++; if (!skriptzeilen.has(`${f}:${i + 1}`)) offen.push(`${f}:${i + 1}: ${z.trim()}`); }
    });
    console.log(`Skriptzeilen erreicht: ${alle - offen.length} von ${alle}`); if (hat('zeilen')) console.log(offen.join('\n'));
  }
  if (hat('ohne-skript') && !hat('art') && !hat('nur')) {   // Abdeckung der Abenteuermodule in C
    const M = [...bis(68, 73), ...bis(77, 91), ...bis(109, 118)].map(m => String(m).padStart(3, '0')), fehlt = []; let alle = 0;
    for (const m of M) for (const [, f] of fs.readFileSync(`${HIER}/../../Nativ/src/seg${m}.c`, 'latin1').matchAll(/dsa_trace_enter\(\d+, "([^"]+)"/g)) { alle++; if (!erreicht.has(f)) fehlt.push(f); }
    console.log(`Abenteuerfunktionen erreicht: ${alle - fehlt.length} von ${alle}${hat('laut') ? '; nicht erreicht: ' + fehlt.join(' ') : ''}`);
  }
  if (laufzeitfehler.size) { fehler += laufzeitfehler.size; text.unshift(...laufzeitfehler); }
  console.table(stat); for (const t of text.slice(0, +arg('max', 10))) console.log(t);
  if (hat('aufnehmen')) { for (const [k, e] of erg) ref.set(k, e.h); fs.writeFileSync(datei, [...ref].map(z => z.join('\t')).join('\n') + '\n'); }
  console.log(`${kaputt ? 'FEHLER: ' + kaputt + ' Prozesse abgebrochen' : fehler ? 'NICHT BESTANDEN: ' + fehler + ' Abweichungen' : hat('aufnehmen') ? 'aufgenommen' : 'BESTANDEN'} (${((Date.now() - t0) / 1000).toFixed(0)} s)`);
  process.exitCode = fehler || kaputt ? 1 : 0;
}
