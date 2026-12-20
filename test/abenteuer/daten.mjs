// Tests der JSON-Dateien eines Abenteuers: node test/abenteuer/pruefe.mjs --daten
import fs from 'node:fs';
const ABENTEUER = new URL('../../abenteuer/', import.meta.url), roh = p => fs.readFileSync(new URL(p, ABENTEUER), 'utf8');
// "namen.x" und "texte.x" durch den Text ersetzen: die Proben hier laufen ohne Skript, also ohne namen.json und texte_de.json
const lies = p => { const o = p.split('/')[0], d = { namen: JSON.parse(roh(o + '/allgemein/namen.json')), texte: JSON.parse(roh(o + '/allgemein/texte_de.json')) }; return roh(p).replace(/"(namen|texte)\.([\wäöüß]+)"/g, (_, a, k) => JSON.stringify(d[a][k])); };
const GRAB = lies('sonnenkoenig/orte/grab.json'), STADT = lies('suedweg/orte/flomersheim.json');

// [Art, Ausgangsdatei, suchen, ersetzen, erwartete Meldung oder '' = in Ordnung]
const FAELLE = [
  ['dungeon', GRAB, '', '', ''], ['stadt', STADT, '', '', ''],
  // JSON
  ['stadt', STADT, '"art": "markt"}', '"art": "markt"},', 'Zeile 30: nach dem letzten Eintrag darf kein , stehen'],
  ['stadt', STADT, '"art": "markt"', '"art" "markt"', 'Zeile 29: nach "art" fehlt :'],
  ['stadt', STADT, '"art": "markt"}', '"art": "markt"', 'hier fehlt , oder }'],
  ['stadt', STADT, '"M": {', '// Markt\n"M": {', 'JSON kennt keine Kommentare'], ['stadt', STADT, '"M": {', '"E": {', '"E" gibt es schon in Zeile 28'],
  ['stadt', STADT, '"nummer": 1,', '"nummer": 1.5,', 'Zeile 21: hier geht nur eine ganze Zahl'], ['stadt', STADT, 'müden Wanderer"', 'müden Wanderer', 'Zeile 23: hier fehlt , oder }'],
  ['stadt', '{"plan": ["', '', '', 'Text endet nicht'], ['stadt', '{"plan": [', '', '', 'die Datei endet zu früh'], ['stadt', '[]', '', '', 'die Datei muss mit { beginnen'], ['stadt', STADT, 'müden', 'm\\u00fcden', ''],
  // Stadt
  ['stadt', STADT, ',,,,,,W,', ',,,,,,,W,', 'Zeile 5: eine Zeile des Plans hat 16 Zeichen, hier sind es 17'], ['stadt', STADT, '"art": "krämer"', '"art": "bäcker"', '"bäcker" gibt es nicht. Möglich: kneipe, heiler, krämer'],
  ['stadt', STADT, '"tür": "nord"', '"tür": "west"', 'K auf Feld 7,5: vor der Tür ist keine Straße'], ['stadt', STADT, '"aussehen": "aussehen.fachwerk"', '"hausnummer": 3', '"hausnummer" gibt es hier nicht'],
  ['stadt', STADT, ',,,,a.,K.S,', ',,,,a.,KXS,', 'Feld 8,5: das Zeichen X gibt es nicht'], ['stadt', STADT, '"gott": "peraine", ', '', 'hier fehlt "gott"'],
  ['stadt', STADT, '"name": "Rehkeule"', '"name": "Keule €"', 'ein Zeichen in diesem Text kennt das Spiel nicht'], ['stadt', STADT, 'W,,,,,,,,,"', ',,,,,,,,,,"', 'das Gebäude W steht nicht im Plan'],
  // Dungeon
  ['dungeon', GRAB, '"feld": [0, 8, 3]', '"feld": [0, 8, 4]', 'auf Feld 0,8,4 steht in der Karte keine Tür (D)'], ['dungeon', GRAB, '"ziel": [1, 2, 1]', '"ziel": [1, 0, 0]', 'ziel: dort ist eine Wand'],
  ['dungeon', GRAB, '"ziel": [1, 2, 1]', '"ziel": [0, 2, 1]', 'eine Treppe führt genau eine Ebene höher oder tiefer'], ['dungeon', GRAB, '"ziel": [1, 2, 1]', '"ziel": [2, 2, 1]', 'ziel: das Feld 2,2,1 gibt es nicht'],
  ['dungeon', GRAB, '{"notiz": "sieht aus wie eine Treppe, das Skript entscheidet", "feld": "tor", "bild": "nord"}', '', 'eine Treppe braucht einen Eintrag in treppen (zu einer anderen Ebene) oder in felder die art ausgang (hinaus)'],
  ['dungeon', GRAB, '#v..####C###.Bk#', '#v..D'.padEnd(14, 'D') + 'kD', 'höchstens 44 Türen', 'viele'],
  // Kampf
  ['dungeon', GRAB, '"monster.steppenhund", "x": 9', '"monster.steppenhunt", "x": 9', 'monster "monster.steppenhunt" gibt es nicht, alle Namen stehen in namen.md'], ['dungeon', GRAB, '["gegenstände.heiltrank"]', '["gegenstände.heiltrunk"]', 'gegenstand "gegenstände.heiltrunk" gibt es nicht'],
  ['dungeon', GRAB, '"monster.steppenhund", "x": 9', '"steppenhund", "x": 9', 'monster: "steppenhund" heißt wie im Skript "monster.steppenhund"'], ['dungeon', GRAB, '["gegenstände.heiltrank"]', '["heiltrank"]', 'gegenstand: "heiltrank" heißt wie im Skript "gegenstände.heiltrank"'],
  ['dungeon', GRAB, '"x": 10, "y": 14', '"x": 9, "y": 12', 'auf 9,12 steht schon ein Gegner'], ['dungeon', GRAB, '"x": 11, "y": 3', '"x": 24, "y": 3', 'x: 0 bis 23'], ['dungeon', GRAB, '"nummer": 24', '"nummer": 23', 'Kampf 23 gibt es schon in probe.json'],
  ['dungeon', GRAB, '        {"x": 11, "y": 3, "blick": "nord"},\n', '', 'helden: genau 7 Plätze, hier sind es 6'],
  ['dungeon', GRAB, '"art": "treppe_hinauf"', '"art": "säule"', 'auf Feld 0,7,15 steht in der Karte keine Treppe (v oder ^)'], ['dungeon', GRAB, '"art": "treppe_hinauf"', '"art": "leiter"', 'felder: art ist eins dieser Wörter: gang, tür, säule, truhe, geheimwand, treppe_hinab, treppe_hinauf, ausgang, ausgang_hinab, nicht "leiter"'],
  ['kaempfe', '{"kämpfe": [{"nummer": 5, "kampfplatz": 6, "gegner": [{"art": "monster.oger", "x": 5, "y": 5, "blick": "süd"}], "helden": [' + [1, 2, 3, 4, 5, 6, 7].map(x => `{"x": ${x}, "y": 1, "blick": "nord"}`) + ']}]}', '', '', ''],
];
export async function datentest(M, grab, vorlage) {
  const rufe = (art, json) => { const a = M.stringToNewUTF8(art), b = M.stringToNewUTF8(json), r = M.UTF8ToString(M._daten(a, b)); return r; };
  let schlecht = 0;
  for (const [art, davor, suche, ersatz, soll, viele] of FAELLE) {
    if (!davor.includes(suche)) { schlecht++; console.log('Test veraltet, nicht gefunden: ' + suche); continue; }
    let json = davor.replace(suche, () => ersatz);
    if (viele) json = '{"name": "x", "ebenen": [[' + Array(16).fill('"DDDDDDDDDDDDDDDD"') + ']]}';
    const ist = rufe(art, json); if (soll ? !ist.includes(soll) : ist) { schlecht++; console.log(`${suche} -> ${ersatz}\n  soll: ${soll}\n  ist:  ${ist}`); }
  }
  // Beispiele aus der Anleitung
  const t = fs.readFileSync(new URL('../../docs/dsa-script/daten.md', import.meta.url), 'utf8'); let beispiele = 0;
  for (const [, json] of t.matchAll(/```json\r?\n(\{[^]*?)```/g)) { if (!/"(ebenen|plan|kämpfe)"/.test(json)) continue;   // ressourcen.json prüft --pruefung
    beispiele++; const art = /"ebenen"/.test(json) ? 'dungeon' : /"plan"/.test(json) ? 'stadt' : 'kaempfe', ist = rufe(art, json); if (ist) { schlecht++; console.log('daten.md: ' + ist); } }
  // Vergleich mit Dateien im Format des Spiels: --daten --bytes ORDNER
  const i = process.argv.indexOf('--bytes');
  if (i > 0) {
    const z = M.stringToNewUTF8('x'.repeat(65536)), holen = (n, f = M._daten_lies) => { const l = typeof n === 'number' ? f(n, z) : f(M.stringToNewUTF8(n), z); return Buffer.from(M.HEAPU8.slice(z, z + (typeof n === 'number' ? 216 : l))); };
    const gleich = (n, a, b) => { const g = Buffer.compare(a, b) === 0; if (!g) schlecht++; console.log(`${n}: ${a.length} Bytes ${g ? 'gleich' : 'VERSCHIEDEN'}`); }, alt = n => fs.readFileSync(`${process.argv[i + 1]}/${n}`);
    rufe('stadt', STADT); gleich('flomersheim.DAT', holen('probe.DAT'), alt('flomersheim.DAT')); gleich('flomersheim.LTX', Buffer.from(holen('probe.LTX').toString('latin1').replace('PROBE', 'FLOMERSHEIM'), 'latin1'), alt('flomersheim.LTX'));
    rufe('dungeon', GRAB); for (const e of ['DNG', 'DDT', 'DTX']) gleich('grab.' + e, holen('probe.' + e), alt('grab.' + e));
    const l = alt('KAEMPFE.LST'); for (let k = 0; k * 218 < l.length; k++) gleich('Kampf ' + l.readUInt16LE(k * 218), holen(k, M._daten_kampf_lies), l.subarray(k * 218 + 2, k * 218 + 218));
  }
  // Wandbilder des Wüstengrabs: aus bilder/wand/wand_00.png ... muss dasselbe Bild werden wie aus der alten MARBLESL.NVF (Farben dürfen anders nummeriert sein)
  if (grab) { const G = (await grab()).M, name = G.stringToNewUTF8('bilder/wand/MARBLESL.NVF'), n = G._daten_eigen_lies(name, 0, 0), z = G.stringToNewUTF8('x'.repeat(n)); G._daten_eigen_lies(name, z, n);
    const zeigen = d => { const k = d.readUInt16LE(1); let o = 3 + 8 * k; const bilder = []; for (let i = 0; i < k; i++) { const l = d.readUInt32LE(7 + 8 * i); bilder.push([d.readUInt16LE(3 + 8 * i), d.readUInt16LE(5 + 8 * i), d.subarray(o, o + l)]); o += l; }
      const pal = d.subarray(o + 2); return bilder.map(([b, h, p]) => b + 'x' + h + ':' + [...p].map(v => v === 128 ? '-' : [...pal.subarray(3 * (v - 128), 3 * (v - 128) + 3)].join('.')).join(',')).join('|'); };
    const ist = zeigen(Buffer.from(G.HEAPU8.subarray(z, z + n))), soll = (await import('node:crypto')).createHash('sha256').update(ist).digest('hex');
    if (soll !== 'aada55113a6e4b2b968d5336ebef9ff45e500a3a46bae294071ae5614f7ca190') { schlecht++; console.log(`Wandbilder: ${n} Bytes, zeigen nicht dasselbe wie die alte MARBLESL.NVF`); } else console.log(`Wandbilder aus PNG: ${n} Bytes, zeigen dasselbe wie die alte MARBLESL.NVF`); }
  // beute im Block monster: die Spinnenmutter der Vorlage bringt ihr Amulett (188) in Kampf 2
  if (vorlage) { const V = (await vorlage()).M, z = V.stringToNewUTF8('x'.repeat(256)); let gefunden = null;
    for (let i = 0; gefunden === null; i++) { const n = V._daten_kampf_lies(i, z); if (n < 0) break; if (n === 2) gefunden = [...new Int16Array(V.HEAPU8.slice(z + 150, z + 210).buffer)].filter(Boolean); }
    if (!gefunden?.includes(188)) { schlecht++; console.log('Beute der Spinnenmutter fehlt in Kampf 2: ' + gefunden); } else console.log('Beute eines Monsters im Kampf: ' + gefunden.join(', ')); }
  console.log(`Beispiele aus der Doku: ${beispiele}`);
  console.log(`Daten: ${FAELLE.length} Fälle ${schlecht ? 'NICHT BESTANDEN (' + schlecht + ')' : 'BESTANDEN'}`); process.exitCode = schlecht ? 1 : 0;
}
