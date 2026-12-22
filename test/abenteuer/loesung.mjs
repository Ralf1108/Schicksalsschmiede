// Spielt ein eigenes Abenteuer durch: node abenteuer/spielen.mjs <Ordner>
//   loesung.json: der kürzeste Weg zum Sieg, nur Handlungen. Am Ende muss abenteuer_ende gelaufen sein.
//   tests.json: benannte Tests, dazu erwarte und prüfe. Beides beschrieben in docs/dsa-script/testen.md, Abschnitt Durchspielen
// Laufen, Türen, Treppen, Truhen, Speichern und Laden macht das Spiel selbst. Nur Bedienung kommt von hier.
import fs from 'node:fs'; import path from 'node:path';
const HOCH = 0x48, LINKS = 0x4b, RECHTS = 0x4d, SYMBOL7 = 135, RICHTUNG = [[0, -1], [1, 0], [0, 1], [-1, 0]];
const CP437 = b => [...b].map(c => ({ 0x84: 'ä', 0x94: 'ö', 0x81: 'ü', 0x8e: 'Ä', 0x99: 'Ö', 0x9a: 'Ü', 0xe1: 'ß' })[c] ?? String.fromCharCode(c)).join('');   // die Umlaute des Spiels
const gross = s => s.replace(/[a-zäöü]/g, c => c.toUpperCase());   // das Spiel hält Texte in Großbuchstaben
const HANDLUNG = ['übernimm', 'geh', 'ebene', 'truhe', 'stadt', 'hinein', 'warte', 'benutze', 'antworte', 'proben', 'kampf'], PRUEFUNG = ['erwarte', 'prüfe'], PROBEN = { gelingen: 1, misslingen: -1, würfeln: 0 }, KAMPF = { gewonnen: 0, verloren: 1, geflohen: 2, ausspielen: -1 };

const skriptDateien = o => ['start.abt', ...(fs.existsSync(`${o}/skripte`) ? fs.readdirSync(`${o}/skripte`).filter(f => f.endsWith('.abt')).sort().map(f => 'skripte/' + f) : [])].filter(f => fs.existsSync(`${o}/${f}`));   // start.abt oben, alle weiteren in skripte/
/* Zeilen mit Anweisungen, die kein Weg erreicht hat. Angaben wie eingang oder plan zählen nicht */
const ANGABE = /^(sonst$|gelände |begegnungen |überfälle |tempo |über |stelle |gebäude |gebaeude |truhe |eingang |ausgang |plan |von |länge |laenge |kampftext\b|ankunft|schritt$|bilder |abblenden|schloss |öffnen\b|oeffnen\b|falle\b|beute$|inhalt |proviant |geld \d|ap \d+$|wiederhole$|nichts$|bis |abbruch$|weiter$)/;
function unerreicht(ordner, erreicht) {
  return skriptDateien(ordner).flatMap(f => {
    let kampf = -1; const z = fs.readFileSync(`${ordner}/${f}`, 'utf8').split('\n').flatMap((t, i) => { const tief = t.search(/\S/); if (tief < 0) return []; if (tief <= kampf) kampf = -1; if (/^(\s*kampftext\b|bei neues_spiel|gegenstand |kennt |monster |begleiter )/.test(t)) kampf = tief; if (kampf >= 0) return []; /* Kämpfe finden hier nicht statt, der Anfang läuft vor dem ersten Schritt, Gegenstände, kennt, Monster und Begleiter sind nur Angaben */ const a = t.replace(/\s#[^"]*$/, '').trim(); return /^\s/.test(t) && a && a[0] !== '#' && !ANGABE.test(a) && !erreicht.has(`${f}:${i + 1}`) ? [i + 1] : []; }), r = [];
    for (const n of z) if (r.length && r.at(-1)[1] === n - 1) r.at(-1)[1] = n; else r.push([n, n]);
    return r.length ? [`  ${f}: Zeile ${r.map(([a, b]) => a === b ? a : `${a}–${b}`).join(', ')}`] : [];
  });
}

/* Liest loesung.json oder tests.json. Ergebnis: [[Name, Schritte], ...], null = Datei fehlt. Fehler in falsch */
function lies(ordner, datei, falsch) {
  const p = `${ordner}/andere/${datei}`; if (!fs.existsSync(p)) return [null, {}];   // Lösung und Tests liegen in andere/
  let L; try { L = JSON.parse(fs.readFileSync(p, 'utf8')); } catch (e) { falsch.push(`${datei}: ${e.message}`); return [[], {}]; }
  const test = datei === 'tests.json', W = test ? Object.entries(L.tests ?? {}) : [['Lösung', L.schritte ?? []]], erlaubt = test ? [...HANDLUNG, ...PRUEFUNG] : HANDLUNG;
  for (const k of Object.keys(L)) if (!['sonst', test ? 'tests' : 'schritte'].includes(k)) falsch.push(`${datei}: ${k} gibt es nicht. Möglich: sonst, ${test ? 'tests' : 'schritte'}`);
  if (!W.length || !W[0][1].length) falsch.push(`${datei}: ${test ? '"tests" ist leer' : '"schritte" ist leer'}`);
  for (const [w, S] of W) S.forEach((s, i) => {
    const wo = `${datei}, ${test ? `Test ${w}, ` : ''}Schritt ${i + 1}`;
    for (const k of Object.keys(s))
      if (k === 'ab') { if (!test) falsch.push(`${wo}: ab gibt es nur in tests.json`); else if (i) falsch.push(`${wo}: ab steht nur im ersten Schritt eines Tests`); else if (!(s.ab in (L.tests ?? {}))) falsch.push(`${wo}: ab: den Test ${JSON.stringify(s.ab)} gibt es nicht`); }
      else if (k === 'pruefe') falsch.push(`${wo}: pruefe heißt jetzt prüfe`);
      else if (k === 'speichern_laden') falsch.push(`${wo}: speichern_laden entfällt, das geschieht nach jedem Schritt von selbst`);
      else if (!test && PRUEFUNG.includes(k)) falsch.push(`${wo}: ${k} gehört in tests.json. In loesung.json stehen nur Handlungen, das Ende prüft das Werkzeug selbst`);
      else if (!erlaubt.includes(k)) falsch.push(`${wo}: ${k} gibt es nicht. Möglich: ${erlaubt.join(', ')}`);
    if (s.proben && !(s.proben in PROBEN)) falsch.push(`${wo}: proben: ${Object.keys(PROBEN).join(', ')}`); if (s.kampf && !(s.kampf in KAMPF)) falsch.push(`${wo}: kampf: ${Object.keys(KAMPF).join(', ')}`);
  });
  if (test && !falsch.length) {   // "ab": erst die Schritte des anderen Tests, dann die eigenen
    const T = L.tests, auf = (w, kette) => {
      if (kette.includes(w)) { falsch.push(`${datei}: Test ${w}: ab im Kreis: ${[...kette, w].join(' → ')}`); return []; }
      const S = T[w], erster = S[0]?.ab; if (erster === undefined) return S;
      const { ab, ...rest } = S[0]; return [...auf(erster, [...kette, w]), ...(Object.keys(rest).length ? [rest] : []), ...S.slice(1)];
    };
    return [W.map(([w]) => [w, auf(w, [])]), L.sonst ?? {}];
  }
  return [W, L.sonst ?? {}];
}

/* übernimm: ein anderes Abenteuer bis abenteuer_ende spielen, seine Übergabe mitnehmen. Dort liegen die Gruppen */
const UEBERGABE = '/spiel/SPIELSTAND/UEBERGABE';
let lade_ordner, zeilen_alle;
export async function loesung(lade, skriptzeilen, laufzeitfehler, ordner) {
  lade_ordner = lade; zeilen_alle = skriptzeilen;
  const name = ordner.replace(/[\\/]+$/, '').split(/[\\/]/).pop(), falsch = []; process.exitCode = 1;
  if (fs.existsSync(`${ordner}/andere/test.json`)) falsch.push('andere/test.json heißt jetzt andere/tests.json, bitte umbenennen');
  const [L, sonstL] = lies(ordner, 'loesung.json', falsch), [T, sonstT] = lies(ordner, 'tests.json', falsch);
  if (!L && !T) return console.log(`In ${ordner} fehlen loesung.json und tests.json. Beschreibung: docs/dsa-script/testen.md, Abschnitt Durchspielen`);
  if (falsch.length) return console.log(falsch.join('\n'));
  const i = process.argv.indexOf('--test'), nur = i > 0 ? process.argv[i + 1] : null; let schlecht = 0, n = 0;
  const alle = [...(L ?? []).map(([w, S]) => [w, S, sonstL, true]), ...(T ?? []).map(([w, S]) => [w, S, sonstT, false])];
  for (const [w, S, sonst, ende] of alle) if (!nur || nur === w) { n++; if (!await ein_weg(() => lade(), w, S, sonst, laufzeitfehler, ordner, ende)) schlecht++; laufzeitfehler.clear(); }
  if (!n) return console.log(`den Test ${nur} gibt es nicht`);
  const u = nur ? [] : unerreicht(ordner, skriptzeilen); if (u.length) console.log(`Keine Lösung und kein Test kam zu diesen Anweisungen:\n${u.join('\n')}`);
  console.log(`${name}: ${L ? 'Lösung und ' : 'keine Lösung, '}${T ? T.length : 0} Tests, ${schlecht ? `${schlecht} NICHT BESTANDEN` : 'BESTANDEN'}`); process.exitCode = schlecht ? 1 : 0;
}

/* Spielt einen Weg eines anderen Abenteuers. Ergebnis: die Dateien in seiner Übergabe */
async function andere_gruppe(ordner, [o, test = 'Lösung'], laufzeitfehler) {
  const andere = path.resolve(ordner, o), falsch = [], [W, sonst] = lies(andere, test === 'Lösung' ? 'loesung.json' : 'tests.json', falsch), w = (W ?? []).find(([n]) => n === test);
  if (falsch.length || !w) throw new Error(`übernimm: in ${o} gibt es ${test === 'Lösung' ? 'keine loesung.json' : `keinen Test ${test}`}${falsch.length ? ': ' + falsch.join(', ') : ''}`);
  const vorher = new Set(zeilen_alle), dateien = new Map();
  const gut = await ein_weg(() => lade_ordner(andere), `${o}: ${test}`, w[1], sonst, laufzeitfehler, andere, false, M => { if (M.FS.analyzePath(UEBERGABE).exists) for (const f of M.FS.readdir(UEBERGABE)) if (f.endsWith('.GRP')) dateien.set(f, M.FS.readFile(`${UEBERGABE}/${f}`)); });
  zeilen_alle.clear(); vorher.forEach(z => zeilen_alle.add(z));   // was das andere Abenteuer erreicht, zählt hier nicht
  if (!gut) throw new Error(`übernimm: ${o}, ${test} ist nicht bestanden`);
  if (!dateien.size) throw new Error(`übernimm: ${o}, ${test} hat keine Gruppe übergeben. Endet der Weg mit abenteuer_ende?`);
  return dateien;
}

async function ein_weg(lade, name, SCHRITTE, sonst, laufzeitfehler, ordner, ende, danach) {
  const S = await lade(), M = S.M, log = []; let antworten = {}, fehler = 0, uebernehmen = false;
  const klar = s => s.replace(/[\x80-\xff]/g, c => ({ '\x8e': 'Ä', '\x99': 'Ö', '\x9a': 'Ü', '\x84': 'ä', '\x94': 'ö', '\x81': 'ü', '\xe1': 'ß' })[c] ?? c).replace(/@/g, ' ');
  M.spieler = (kopf, liste) => {
    kopf = klar(kopf); liste = liste.map(klar); log.push(kopf); if (process.argv.includes('--mit')) fs.writeSync(2, kopf + ' ' + liste.join('|') + '\n');
    if (!liste.length) return 0;
    const held = liste[0] === '\x02'; if (held) liste.shift();
    const A = { ...sonst, ...antworten }, k = Object.keys(antworten).find(k => kopf.includes(k)) ?? Object.keys(sonst).find(k => kopf.includes(k));
    if (k) { const w = Array.isArray(A[k]) ? A[k].length > 1 ? A[k].shift() : A[k][0] : A[k], i = liste.findIndex(a => a.includes(w)); if (i < 0) throw new Error(`Antwort ${w} fehlt bei: ${kopf} ${JSON.stringify(liste)}`); log.push('  > ' + liste[i]); return i + 1; }
    if (held) return 1;                                          // der erste Held
    if (/SPIELSTAND.*(ABSPEICHERN|LADEN)/.test(kopf)) return 1;
    if (kopf === klar(M.titel)) return uebernehmen ? 3 : 2;       // Spielstand laden oder Helden übernehmen
    if (/WELCHE GRUPPE KOMMT MIT/.test(kopf)) return 1;
    if (liste.length === 2 && liste[0] === 'JA') return 1;
    if (/LIEGT|LIEGEN|FOLGENDES/.test(kopf)) { log.push('  > ' + liste[0]); return 1; }                    // Truhe: immer das Erste nehmen
    if (/UMKEHREN ODER/.test(kopf)) return 1;
    if (/SEHR ERSCHÖPFT/.test(kopf)) return 0;
    throw new Error(`Frage ohne Antwort. In loesung.json fehlt bei diesem Schritt antworte: {"Teil der Frage": "Teil der Antwort"}\n  ${kopf} ${JSON.stringify(liste)}`);
  };
  M.eintippen = kopf => { kopf = klar(kopf); const k = Object.keys(antworten).find(k => kopf.includes(k)); if (!k && /SPIELSTAND/.test(kopf)) return 'TEST'; if (!k && /SEHR ERSCHÖPFT/.test(kopf)) return ''; if (!k) throw new Error('Eingabe ohne Antwort: ' + kopf); log.push(kopf, '  > ' + antworten[k]); return String(antworten[k]).toUpperCase().replace(/[ÄÖÜ]/g, c => ({ Ä: '\x8e', Ö: '\x99', Ü: '\x9a' })[c]); };
  M.titel = skriptDateien(ordner).map(f => fs.readFileSync(`${ordner}/${f}`, 'utf8').match(/^abenteuer "(.*)"/m)?.[1]).find(Boolean).toUpperCase();
  const wert = n => { const p = M.stringToNewUTF8(n); return M._spiel_wert(p); };
  const merkertext = n => { const p = M._spiel_text(M.stringToNewUTF8(n)); return p ? CP437(M.HEAPU8.subarray(p, M.HEAPU8.indexOf(0, p))) : wert(n); };   // Merker mit Text, sonst die Zahl
  const wo = () => [wert('ebene'), wert('x'), wert('y')], feld = (x, y) => M.HEAPU8[M._spiel_karte() + y * 16 + x] >> 4;
  const drehe = r => { for (let i = 0; i < 4 && wert('blick') !== r; i++) M._spiel_tun(0, (r - wert('blick') + 4) % 4 === 3 ? LINKS : RECHTS); };
  /* Lage eines Schritts: Zahlen oder ein Feld mit Namen aus felder der Karte, "schatz" oder "keller.schatz". Im Dungeon mit Ebene: auch [x, y], dann die Ebene, auf der die Gruppe steht */
  const KARTEN = [...new Set(skriptDateien(ordner).flatMap(f => [...fs.readFileSync(`${ordner}/${f}`, 'utf8').matchAll(/^(?:dungeon|ort)\s+([^\s",]+)/gm)].map(m => m[1])))];
  const lage = (v, wofuer, dungeon) => {
    if (typeof v !== 'string') return dungeon && v.length === 2 ? [wo()[0], ...v] : v;
    const N = v.includes('.') ? [v] : KARTEN.map(k => `${k}.${v}`), T = N.map(n => [n, wert(n)]).filter(([, w]) => w !== -9999);
    if (!T.length) throw new Error(`${wofuer}: das Feld ${v} gibt es in keiner Karte unter "felder"`);
    if (T.length > 1) throw new Error(`${wofuer}: das Feld ${v} gibt es mehrmals, schreib ${T.map(([n]) => n).join(' oder ')}`);
    const w = T[0][1]; return dungeon ? [w >> 12 & 15, w >> 8 & 15, w & 15] : [w >> 8 & 255, w & 255];
  };
  function weg(zx, zy) {   // Breitensuche; Treppen nur als Ziel
    const [, x, y] = wo(), von = new Map([[y * 16 + x, null]]), rand = [[x, y]];
    while (rand.length) { const [a, b] = rand.shift(); if (a === zx && b === zy) break;
      RICHTUNG.forEach(([dx, dy], r) => { const n = a + dx, m = b + dy, k = m * 16 + n; if (n < 0 || m < 0 || n > 15 || m > 15 || von.has(k) || [15, 7, 8, 10].includes(feld(n, m)) || [3, 4].includes(feld(n, m)) && (n !== zx || m !== zy)) return; von.set(k, [a, b, r]); rand.push([n, m]); }); }
    if (!von.has(zy * 16 + zx)) return null; const p = []; for (let k = zy * 16 + zx; von.get(k); k = von.get(k)[1] * 16 + von.get(k)[0]) p.unshift(von.get(k)[2]); return p;
  }
  let text = '';
  /* Nach jedem Schritt speichern und laden: Ort, Karte und alle eigenen Merker müssen danach gleich sein */
  const MERKER = skriptDateien(ordner).flatMap(f => [...fs.readFileSync(`${ordner}/${f}`, 'utf8').matchAll(/^merker\s+([^\s=\[]+)\s*(?:=\s*[-\w.]+\s*)?(?:#.*)?$/gm)].map(m => m[1]));
  const zustand = () => ({ ort: [wert('ort'), wert('dungeon_nr'), ...wo(), wert('blick')], karte: [...M.HEAPU8.slice(M._spiel_karte(), M._spiel_karte() + 512)], merker: MERKER.map(m => wert(m)) });
  const speichern_laden = () => {
    const vor = zustand(), l = log.length; M._spiel_tun(1, 0);
    if (log.slice(l).some(z => /SPEICHERFEHLER/.test(z))) throw new Error('Speichern schlug fehl: ' + log.slice(l).find(z => /SPEICHERFEHLER/.test(z)));   // sonst laedt das Laden einen alten Stand oder nichts, und der Vergleich merkt es nicht
    M._spiel_tun(2, 0); log.length = l; const nach = zustand();   // die Fragen beim Speichern gehören nicht ins Protokoll
    if (String(vor.ort) !== String(nach.ort)) throw new Error(`nach Speichern und Laden: Ort, Dungeon, Ebene, x, y, Blick sind ${nach.ort} statt ${vor.ort}`);
    const k = vor.karte.findIndex((v, i) => v !== nach.karte[i]); if (k >= 0) throw new Error(`nach Speichern und Laden ist die Karte anders: Feld ${k % 16},${k >> 4 & 15}`);
    MERKER.forEach((m, i) => { if (vor.merker[i] !== nach.merker[i]) throw new Error(`nach Speichern und Laden ist ${m} ${nach.merker[i]} statt ${vor.merker[i]}`); });
  };
  const geh = ([e, x, y], sonstEbene) => {
    for (let n = 0; n < 300; n++) {
      const [a, b, c] = wo(); if (b === x && c === y && a === e || sonstEbene !== undefined && a === sonstEbene || !wert('dungeon_nr')) { M._spiel_tun(0, 0); return; }
      if (a !== e) throw new Error(`auf Ebene ${a} statt ${e}`);
      const p = weg(x, y); if (!p) throw new Error(`kein Weg von ${wo()} nach ${[e, x, y]}`);
      drehe(p[0]); const [dx, dy] = RICHTUNG[p[0]];
      if (feld(b + dx, c + dy) === 1) { M._spiel_tun(0, 0); M._spiel_tun(0, SYMBOL7); if (feld(b + dx, c + dy) === 1) { M._spiel_tun(0, SYMBOL7); } }
      M._spiel_tun(0, HOCH);
      /* Versetzt das Skript die Gruppe, endet der Schritt dort: auf dem Ziel immer, unterwegs, wenn sie nicht einfach stehen blieb */
      const [a2, b2, c2] = wo(); if (a2 === a && (b2 !== b + dx || c2 !== c + dy) && (b2 !== b || c2 !== c || b + dx === x && c + dy === y)) { M._spiel_tun(0, 0); return; }
    }
    throw new Error('Ziel nicht erreicht: ' + [e, x, y]);
  };
  const breite = () => M._spiel_breite(), tun = k => M._spiel_tun(3, k);
  const stadt = (zx, zy) => {   // nur über Straßen, in einzelnen Schritten
    for (let n = 0; n < 200; n++) {
      const [, x, y] = wo(); if (x === zx && y === zy) { tun(0); if (wert('dungeon_nr')) M._spiel_tun(0, 0); return; }   // eine Stelle kann in einen Dungeon führen
      const B = breite(), von = new Map([[y * B + x, null]]), rand = [[x, y]], K = M._spiel_karte();
      while (rand.length) { const [a, b] = rand.shift(); RICHTUNG.forEach(([dx, dy], r) => { const p = a + dx, q = b + dy, k = q * B + p; if (p < 0 || q < 0 || p >= B || q > 15 || von.has(k) || M.HEAPU8[K + k]) return; von.set(k, [a, b, r]); rand.push([p, q]); }); }
      if (!von.has(zy * B + zx)) throw new Error(`keine Straße von ${x},${y} nach ${zx},${zy}`);
      let r, k = zy * B + zx; while (von.get(k)) { r = von.get(k)[2]; k = von.get(k)[1] * B + von.get(k)[0]; }
      drehe_stadt(r); tun(HOCH); if (String(wo()) === String([0, x, y])) throw new Error(`kein Schritt möglich von ${x},${y} Richtung ${r}`);
    }
  };
  const drehe_stadt = r => { for (let i = 0; i < 4 && wert('blick') !== r; i++) tun((r - wert('blick') + 4) % 4 === 3 ? LINKS : RECHTS); };
  const hinein = (zx, zy) => { const [, x, y] = wo(); drehe_stadt(RICHTUNG.findIndex(([a, b]) => x + a === zx && y + b === zy)); tun(HOCH); for (let i = 0; i < 4; i++) tun(0); };
  const draussen = () => { if (wert('dungeon_nr')) M._spiel_tun(0, 0); else for (let i = 0; i < 4 && !wert('dungeon_nr'); i++) tun(0); };   // Kreuzung, Reise, Ankunft
  const ohneDungeon = !wert('dungeon_nr');
  if (ohneDungeon) tun(0); else { M._spiel_tun(0, 0); M._spiel_tun(0, 0); }
  for (const [i, s] of SCHRITTE.entries()) {
    const ab = i ? log.length : 0, t = JSON.stringify(s); antworten = structuredClone(s.antworte ?? {});
    try {
      if (s['übernimm']) {
        const dateien = await andere_gruppe(ordner, [].concat(s['übernimm']), laufzeitfehler);
        M.FS.mkdirTree(UEBERGABE); for (const [f, d] of dateien) M.FS.writeFile(`${UEBERGABE}/${f}`, d);
        uebernehmen = true; try { M._spiel_tun(2, 0); } finally { uebernehmen = false; }
        if (M._gruppe_aus_uebergabe() < 1) throw new Error('übernimm: keine Helden aus der Übergabe angekommen');
      }
      if (s.proben) M._spiel_tun(6, PROBEN[s.proben]);
      if (s.kampf) M._spiel_tun(5, KAMPF[s.kampf]);
      if (s.warte) { for (let h = 0; h < s.warte; h++) M._spiel_tun(4, 1); draussen(); }
      if (s.geh) { geh(lage(s.geh, 'geh', true), s.ebene); if (!wert('dungeon_nr')) draussen(); }
      if (s.stadt) stadt(...lage(s.stadt, 'stadt', false));
      if (s.hinein) hinein(...lage(s.hinein, 'hinein', false));
      if (s.ebene !== undefined && wo()[0] !== s.ebene) throw new Error('Treppe führt nicht nach Ebene ' + s.ebene);
      if (s.benutze) { const g = wert(s.benutze); if (g === -9999) throw new Error(`benutze: ${s.benutze} gibt es nicht`); M._spiel_tun(7, g); }
      if (s.truhe) { const [, x, y] = wo(), [tx, ty] = lage(s.truhe, 'truhe', true).slice(-2); drehe(RICHTUNG.findIndex(([a, b]) => x + a === tx && y + b === ty)); M._spiel_tun(0, 0); M._spiel_tun(0, SYMBOL7); }
      const neu = log.slice(ab).join('\n');
      if (s.erwarte && !s.erwarte.split('|').some(t => neu.includes(t))) throw new Error(`Text fehlt: ${s.erwarte}\n  gelesen: ${neu}`);
      for (const [m, w] of Object.entries(s['prüfe'] ?? {})) { const ist = typeof w === 'string' ? merkertext(m) : wert(m); if (ist !== w && !(typeof w === 'string' && typeof ist === 'string' && gross(ist) === gross(w))) throw new Error(`${m} ist ${JSON.stringify(ist)} statt ${JSON.stringify(w)}`); }
      if (!M._spiel_ende()) speichern_laden();
    } catch (e) { fehler++; console.log(`${ende ? 'Lösung' : `Test ${name}`}, Schritt ${i + 1} ${t}\n  ${e instanceof WebAssembly.RuntimeError || !e.message ? e.abbruch ? 'Das Spiel kommt nicht weiter, vermutlich eine Endlosschleife' : e.stack ?? e : e.message}\n  Ort ${wo()} Blick ${wert('blick')}`); break; }
  }
  if (ende && !fehler && !M._spiel_ende()) { fehler++; console.log(`Lösung: nach dem letzten Schritt ist das Abenteuer nicht zu Ende. Kam abenteuer_ende?\n  zuletzt gelesen: ${log.slice(-3).join(' / ')}\n  Ort ${wo()}`); }
  if (danach && !fehler) danach(M);
  if (process.argv.includes('--laut')) console.log(log.join('\n'));
  for (const f of laufzeitfehler) { fehler++; console.log(f); }
  console.log(`${ende ? 'Lösung' : `Test ${name}`}: ${SCHRITTE.length} Schritte, ${fehler ? 'NICHT BESTANDEN' : 'BESTANDEN'}`); return !fehler;
}
