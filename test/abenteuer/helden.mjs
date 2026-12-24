// Helden wandern: Spielstand der Schicksalsklinge -> eigenes Abenteuer -> zurück in den Spielstand. Dazu die Zeile stufe.
//   node test/abenteuer/pruefe.mjs --helden
import fs from 'node:fs'; import path from 'node:path'; import os from 'node:os';
const GROSS = 1754, INHALT = 16 + 4 + 5952 + 286 * 4, ZEITGEBER = 20 + 0xf8, UEBERGABE = '/spiel/SPIELSTAND/UEBERGABE';
const H = { stufe: 0x27, ap: 0x28, geld: 0x2c, mut: 0x35, timer: 0x7b, gruppe: 0x87, platz: 0x8a, gepaeck: 0x196 };   // Lage in struct_hero (Quelle/hero.h)
const text = (d, i, n = 16) => Buffer.from(d.subarray(i, i + n)).toString('latin1').split('\0')[0];
function stand(d) {   // zerlegt einen Spielstand: Zustand und die Helden
  const b = Buffer.from(d); let p = INHALT; for (let i = 0; i < 286; i++) p += b.readUInt32LE(20 + 5952 + 4 * i);
  const helden = []; for (; p + GROSS <= b.length; p += GROSS) helden.push(b.subarray(p, p + GROSS));
  return { b, helden, zustand: b.subarray(20, 20 + 5952), platz: n => helden.find(h => h[H.platz] === n) };
}
// Platte voll: Schreiben in passende Dateien scheitert nach so vielen Bytes. Ergebnis: Funktion, die das wieder aufhebt
export function volle_platte(FS, muster, ab = 0) {
  const echt = FS.write; let n = 0;
  FS.write = (s, b, o, l, p, c) => { if (muster.test(s.path ?? '')) { if ((n += l) > ab) throw Object.assign(new FS.ErrnoError(51), { name: 'ErrnoError' }); } return echt.call(FS, s, b, o, l, p, c); };
  return () => { FS.write = echt; return n; };
}
const gepaeck = h => Array.from({ length: 23 }, (_, i) => h.readInt16LE(H.gepaeck + 14 * i)).filter(Boolean);

export async function helden(lade, laufzeitfehler, HIER) {
  let schlecht = 0; const gleich = (was, ist, soll) => { if (String(ist) !== String(soll)) { schlecht++; console.log(`FEHLER ${was}: ${ist} statt ${soll}`); } };
  const starte = async (o, wahl) => {   // wahl: Teil der Frage -> Teil der Antwort, sonst die erste
    const { M } = await lade(o), log = [], klar = s => s.replace(/[\x8e\x99\x9a]/g, c => ({ '\x8e': 'Ä', '\x99': 'Ö', '\x9a': 'Ü' })[c]).replace(/@/g, ' ');
    const X = { M, log, wahl, FS: M.FS };
    M.spieler = (kopf, liste) => { kopf = klar(kopf); liste = liste.map(klar); log.push([kopf, ...liste].join('|')); if (!liste.length) return 0;
      for (const [k, a] of Object.entries(X.wahl)) if (kopf.includes(k)) { const w = Array.isArray(a) ? a.length > 1 ? a.shift() : a[0] : a, i = liste.findIndex(z => z.includes(w)); if (i < 0) { schlecht++; console.log(`FEHLER: ${w} fehlt bei ${kopf}: ${liste.join(', ')}`); return -1; } return i + 1; }
      return 1; };
    X.datei = f => { const o = M.FS.cwd(), n = M.FS.readdir(o).filter(x => x.toUpperCase() === f).sort((a, b) => M.FS.stat(`${o}/${b}`).mtime - M.FS.stat(`${o}/${a}`).mtime)[0]; return n && M.FS.readFile(`${o}/${n}`); };
    return X;
  };
  const KLINGE = `${HIER}/../../abenteuer/schicksalsklinge`, BAUSTEINE = `${HIER}/bausteine`;

  /* 1. ein echter Spielstand der Schicksalsklinge, darin verändert: Stufen, Geld, ein wirkender Zauber (MU +5), ein getrennter Held */
  const K = await starte(KLINGE, { ABSPEICHERN: 'SPIEL 1', LADEN: 'KEINEN' });
  K.M._spiel_tun(1, 0); const S = stand(K.datei('TEST____.GAM')); gleich('Helden im Spielstand', S.helden.filter(h => h[H.platz]).length, 6);
  const a = S.platz(1), c = S.platz(3), namen = [1, 2, 3, 4, 5, 6].map(i => text(S.platz(i), 0)), mut = a[H.mut];
  a[H.stufe] = 5; a.writeInt32LE(4321, H.geld); a[H.mut] += 5; a[H.timer] = 1; c[H.gruppe] = 1;
  S.b.writeInt32LE(5000, ZEITGEBER); S.b.writeUInt16LE(H.mut, ZEITGEBER + 4); S.b[ZEITGEBER + 6] = 1; S.b[ZEITGEBER + 7] = 5;
  const spielstand = Buffer.from(S.b), namensliste = K.datei('GAMES.NAM');

  /* 2. in ein eigenes Abenteuer */
  const B = await starte(BAUSTEINE, {}), T = '/spiel/', hinein = X => { X.FS.writeFile(T + 'TEST____.GAM', spielstand); X.FS.writeFile(T + 'GAMES.NAM', namensliste); };
  hinein(B);
  const frage = X => { const alt = X.M.spieler; X.M.spieler = (kopf, liste) => liste[0] === 'NEU BEGINNEN' ? (X.log.push(kopf + '|' + liste.join('|')), X.erste.length > 1 ? X.erste.shift() : X.erste[0]) : alt(kopf, liste); };   // die Frage trägt den Titel des Abenteuers
  frage(B); B.erste = [3]; B.wahl = { 'WELCHE GRUPPE': 'SPIELSTAND TEST' }; B.log.length = 0; B.M._spiel_tun(2, 0); B.wahl['SOLLEN DIE HELDEN'] = 'NEIN';
  gleich('alle sechs angekommen', B.M._gruppe_aus_uebergabe(), 6);
  gleich('START des Spiels steht nicht in der Liste', B.log.some(z => z.includes('SPIELSTAND START')), false);
  gleich('Spielstand unverändert', Buffer.compare(Buffer.from(B.FS.readFile(T + 'TEST____.GAM')), spielstand), 0);
  B.M._spiel_tun(7, B.M._spiel_wert(B.M.stringToNewUTF8('gegenstände.heimkehr')));   // beendet das Abenteuer, die Gruppe wird abgelegt
  const grp = B.FS.readdir(UEBERGABE).filter(f => f.endsWith('.GRP')); gleich('eine Gruppe abgelegt', grp.length, 1);
  const G = Buffer.from(B.FS.readFile(`${UEBERGABE}/${grp[0]}`)), ab = G.indexOf('\n', G.indexOf('\n*helden ') + 1) + 1, g = Array.from({ length: 6 }, (_, i) => G.subarray(ab + GROSS * i, ab + GROSS * (i + 1)));
  gleich('dieselben Helden, auch der getrennte', g.map(h => text(h, 0)), namen); gleich('Stufe, Geld', [g[0][H.stufe], g[0].readInt32LE(H.geld)], [5, 4321]); gleich('der Zauber wirkt nicht für immer', [g[0][H.mut], g[0][H.timer]], [mut, 0]);
  const eigene = g.flatMap(gepaeck).filter(i => i >= 254).length; gleich('eigene Gegenstände dabei', eigene > 0, true);

  /* am Ende gleich in den Original-Spielstand: nur Helden und ihre Zeitgeber ändern sich, die Datei bleibt gleich lang, die alte liegt als .BAK daneben */
  gleich('am Ende gefragt', B.log.some(z => z.startsWith('SOLLEN DIE HELDEN SO')), true); gleich('NEIN schreibt nicht', Buffer.compare(Buffer.from(B.FS.readFile(T + 'TEST____.GAM')), spielstand), 0);
  const ende = () => B.M._spiel_tun(7, B.M._spiel_wert(B.M.stringToNewUTF8('gegenstände.heimkehr')));
  B.wahl = { 'SOLLEN DIE HELDEN': 'SPIELSTAND TEST' }; B.log.length = 0; ende(); gleich('geschrieben', B.log.some(z => z.startsWith('GESCHRIEBEN. ')), true);
  const G1 = Buffer.from(B.FS.readFile(T + 'TEST____.GAM')), Z = stand(G1); gleich('Sicherung', Buffer.compare(Buffer.from(B.FS.readFile(T + 'TEST____.BAK')), spielstand), 0); gleich('gleich lang', G1.length, spielstand.length);
  { const x = Buffer.from(G1), y = Buffer.from(spielstand); for (const b of [x, y]) { b.fill(0, ZEITGEBER, ZEITGEBER + 800); const s = stand(b); b.fill(0, s.helden[0].byteOffset - s.b.byteOffset); } gleich('sonst Byte für Byte gleich', Buffer.compare(x, y), 0); }
  gleich('Helden im Original-Spielstand', [text(Z.platz(1), 0), Z.platz(1)[H.mut], Z.platz(1)[H.timer], Z.platz(3)[H.gruppe], Z.b.readInt32LE(ZEITGEBER)], [namen[0], mut, 0, 1, 0]);
  gleich('dort keine eigenen Gegenstände', Z.helden.flatMap(gepaeck).filter(i => i >= 254).length, 0); gleich('aber ihre Vorbilder', gepaeck(Z.platz(1)).length, gepaeck(g[0]).length);
  { const f = stand(spielstand); f.platz(4).writeInt32LE(50000, H.ap); const mehr = Buffer.from(f.b), da = () => Buffer.compare(Buffer.from(B.FS.readFile(T + 'TEST____.GAM')), mehr) === 0;
    B.FS.writeFile(T + 'TEST____.GAM', mehr); B.log.length = 0; B.wahl['DORT HABEN DIE HELDEN'] = 'NEIN'; ende(); gleich('mehr Erfahrung im Spielstand: fragt nach, NEIN schreibt nicht', [B.log.some(z => z.startsWith('DORT HABEN DIE HELDEN MEHR')), da()], [true, true]);
    B.wahl['DORT HABEN DIE HELDEN'] = 'JA'; ende(); gleich('JA schreibt', [da(), Buffer.compare(Buffer.from(B.FS.readFile(T + 'TEST____.BAK')), mehr)], [false, 0]); delete B.wahl['DORT HABEN DIE HELDEN'];
    gleich('keine Zwischendateien', B.FS.readdir('/spiel').concat(B.FS.readdir(UEBERGABE)).filter(f => /\.NEU$/.test(f)).join(), ''); }

  /* 3. zurück: im Abenteuer ist der zweite Held gestiegen */
  g[1][H.stufe] = 7; g[1].writeInt32LE(9999, H.ap);
  const vorher = () => { K.FS.mkdirTree(UEBERGABE); K.FS.writeFile(`${UEBERGABE}/${grp[0]}`, G); hinein(K); for (const f of ['TEST____.gam']) if (K.FS.analyzePath(T + f).exists) K.FS.writeFile(T + f, spielstand); };
  const sichern = () => { K.wahl = { ABSPEICHERN: 'TEST' }; K.M._spiel_tun(1, 0); return stand(K.datei('TEST____.GAM')); };
  vorher(); K.wahl = { LADEN: 'TEST' }; K.M._spiel_tun(2, 0); const ohne = sichern(); gleich('normal geladen', [ohne.platz(1)[H.stufe], ohne.platz(2)[H.stufe], ohne.platz(1)[H.mut]], [5, 1, mut + 5]);
  vorher(); K.log.length = 0; K.wahl = { 'WELCHEN ALTEN': ['HELDEN ZURÜCKHOLEN', 'TEST'], 'AUS WELCHEM ABENTEUER': '' }; K.M._spiel_tun(2, 0);
  gleich('Meldung', K.log.some(z => z.startsWith('ZURÜCKGEKEHRT: ')), true); const mit = sichern();
  gleich('Stufe und Erfahrung zurück', [mit.platz(1)[H.stufe], mit.platz(2)[H.stufe], mit.platz(2).readInt32LE(H.ap)], [5, 7, 9999]);
  gleich('Zauber beendet, sein Zeitgeber auch', [mit.platz(1)[H.mut], mit.platz(1)[H.timer], mit.b.readInt32LE(ZEITGEBER)], [mut, 0, 0]);
  gleich('getrennte Gruppe bleibt', mit.platz(3)[H.gruppe], 1); const alle = mit.helden.flatMap(gepaeck);
  gleich('keine eigenen Gegenstände in der Schicksalsklinge', alle.filter(i => i >= 254).length, 0);
  gleich('sie wurden zu ihrem Vorbild', gepaeck(mit.platz(1)).length, gepaeck(g[0]).length); gleich('Zahl der Plätze', mit.platz(1)[0x20], g[0][0x20]);
  { const x = Buffer.from(ohne.zustand), y = Buffer.from(mit.zustand); x.fill(0, 0xf8, 0xf8 + 800); y.fill(0, 0xf8, 0xf8 + 800); gleich('Ort, Zeit und Fortschritt wie vorher', Buffer.compare(x, y), 0); }

  /* Platte voll: der alte Spielstand, seine AP und die Namensliste bleiben */
  { const alt = sichern(), davor = Buffer.from(K.datei('TEST____.GAM')), namen = Buffer.from(K.datei('GAMES.NAM')); K.log.length = 0;
    for (const ab of [0, 7000, 12000]) { const auf = volle_platte(K.FS, /TEST____\.NEU$/, ab); K.wahl = { ABSPEICHERN: 'TEST' }; K.M._spiel_tun(1, 0); gleich('wirklich voll', auf() > ab, true); }
    gleich('volle Platte: gemeldet', K.log.filter(z => /SPEICHERFEHLER/.test(z)).length, 3); gleich('volle Platte: alter Spielstand', Buffer.compare(Buffer.from(K.datei('TEST____.GAM')), davor), 0);
    gleich('volle Platte: Namensliste', Buffer.compare(Buffer.from(K.datei('GAMES.NAM')), namen), 0); gleich('volle Platte: nichts bleibt liegen', K.FS.readdir('/spiel').filter(f => /NEU$/.test(f)).join(), '');
    const ap = s => s.platz(2).readInt32LE(H.ap), b = sichern(), c = sichern(); gleich('volle Platte: keine AP verloren', ap(alt) - ap(b), ap(b) - ap(c)); }
  /* die Gruppe lässt sich nicht ablegen: die eines früheren Durchgangs darf nicht an ihre Stelle treten */
  { const V = await starte(BAUSTEINE, {}); hinein(V); V.FS.mkdirTree(UEBERGABE); V.FS.writeFile(`${UEBERGABE}/${grp[0]}`, G); V.M._spiel_tun(3, 0); V.log.length = 0; const auf = volle_platte(V.FS, /GRP\.NEU$/);
    V.M._spiel_tun(7, V.M._spiel_wert(V.M.stringToNewUTF8('gegenstände.heimkehr'))); gleich('Ablegen versucht', auf() > 0, true);
    gleich('Ablegen scheitert: gemeldet', V.log.some(z => z.includes('NICHT FÜR ANDERE ABENTEUER')), true); gleich('Ablegen scheitert: keine alten Helden in den Spielstand', V.log.some(z => z.includes('SOLLEN DIE HELDEN')), false);
    for (const z of [...laufzeitfehler]) if (z.includes('laesst sich nicht schreiben')) laufzeitfehler.delete(z); }

  /* fremde Gruppe: nichts ändert sich. Ohne Gruppen gibt es die Wahl nicht */
  for (const h of g) h.write('FREMD', 0, 'latin1'); vorher(); K.log.length = 0; K.wahl = { 'WELCHEN ALTEN': ['HELDEN ZURÜCKHOLEN', 'TEST'], 'AUS WELCHEM ABENTEUER': '' }; K.M._spiel_tun(2, 0);
  gleich('fremde Helden', K.log.some(z => z.startsWith('KEINER DIESER HELDEN')), true); gleich('fremde Helden ändern nichts', sichern().platz(2)[H.stufe], 1);
  /* zurückholen, dann doch nicht laden: das nächste Laden ist gewöhnlich */
  vorher(); K.wahl = { 'WELCHEN ALTEN': ['HELDEN ZURÜCKHOLEN', 'KEINEN', 'TEST'], 'AUS WELCHEM ABENTEUER': '' }; K.M._spiel_tun(2, 0); K.log.length = 0; K.M._spiel_tun(2, 0); gleich('abgebrochen', [K.log.some(z => /GEKEHRT|KEINER/.test(z)), sichern().platz(1)[H.stufe]], [false, 5]);
  K.FS.unlink(`${UEBERGABE}/${grp[0]}`); K.log.length = 0; K.wahl = { 'WELCHEN ALTEN': 'KEINEN' }; K.M._spiel_tun(2, 0); gleich('ohne Gruppen keine Wahl', K.log.some(z => z.includes('ZURÜCKHOLEN')), false);

  /* 4. stufe 5: nur der erste Held ist stark genug */
  const o = fs.mkdtempSync(path.join(os.tmpdir(), 'dsa-stufe-')), z = path.join(o, 'bausteine'); fs.cpSync(BAUSTEINE, z, { recursive: true });
  fs.writeFileSync(z + '/start.abt', fs.readFileSync(z + '/start.abt', 'utf8').replace(/^abenteuer ".*"$/m, '$&\nstufe 5'));
  const D = await starte(z, {}); hinein(D); frage(D);
  D.erste = [3, 1]; D.wahl = { 'WELCHE GRUPPE': 'SPIELSTAND TEST', 'HELDEN AB STUFE 5': ['ZURÜCK', 'TROTZDEM'] }; D.log.length = 0; D.M._spiel_tun(2, 0);
  const w = D.log.filter(t => t.includes('HELDEN AB STUFE 5')); gleich('zweimal gewarnt', w.length, 2);
  gleich('nennt nur die Schwachen', [w[0]?.includes(text(a, 16).toUpperCase()), w[0]?.includes('(STUFE 1)')], [false, true]); gleich('nach ZURÜCK mit den Helden des Originals', D.M._gruppe_aus_uebergabe(), 0);
  fs.rmSync(o, { recursive: true });
  for (const f of laufzeitfehler) { schlecht++; console.log(f); }
  console.log(`Helden: ${schlecht ? 'NICHT ' : ''}BESTANDEN`); process.exitCode = schlecht ? 1 : 0;
}
