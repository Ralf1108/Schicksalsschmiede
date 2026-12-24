// Alter Spielstand, neue Version des Abenteuers: node test/abenteuer/pruefe.mjs --umstellung
// Dazu Gebäude mit Namen, "einmal", Marken in der Karte und der Weg aus einem Dungeon zurück in die Stadt.
const HOCH = 0x48, LINKS = 0x4b, RECHTS = 0x4d, SYMBOL7 = 135;
export async function umstellung(lade, laufzeitfehler) {
  let schlecht = 0; const gleich = (was, ist, soll) => { if (String(ist) !== String(soll)) { schlecht++; console.log(`FEHLER ${was}: ${ist} statt ${soll}`); } };
  const starte = async v => {
    const { M } = await lade(v), log = [], wert = n => M._spiel_wert(M.stringToNewUTF8(n));
    M.spieler = (kopf, liste) => { log.push(kopf.replace(/@/g, ' ')); if (!liste.length) return 0; return liste[0] === 'NEU BEGINNEN' ? 2 : 1; };
    const art = () => wert('dungeon_nr') ? 0 : 3, tun = k => M._spiel_tun(art(), k), wo = () => ['dungeon_nr', 'x', 'y'].map(wert);
    const geh = (...r) => { for (const b of r) { for (let i = 0; i < 4 && wert('blick') !== b; i++) tun((b - wert('blick') + 4) % 4 === 3 ? LINKS : RECHTS); tun(HOCH); tun(0); } };
    const feld = (x, y) => M.HEAPU8[M._spiel_karte() + y * 16 + x] >> 4, ordner = M.FS.cwd() + '/';
    tun(0); return { M, log, wert, wo, geh, tun, feld, speichern: () => M._spiel_tun(1, 0), laden: () => { M._spiel_tun(2, 0); tun(0); },
      stand: () => new Map(M.FS.readdir(ordner).filter(f => /\.GAM$|^GAMES/i.test(f)).map(f => [f, M.FS.readFile(ordner + f)])), nimm: m => { for (const [f, d] of m) for (const n of /^TEST/.test(f) ? [f, 'LEER_1__.GAM', 'LEER_1__.gam'] : [f]) M.FS.writeFile(ordner + n, d); } };   // vor dem ersten Speichern heißt der Platz LEER 1
  };
  const N = 0, O = 1, S = 2, W = 3, A = await starte('alt');
  gleich('Beginn auf der Marke', A.wo(), [0, 6, 6]); A.geh(N); gleich('stelle', [A.wert('schluessel'), A.wert('gold')], [70000, 6]); A.geh(S, N); gleich('einmal', A.wert('schluessel'), 70000);
  A.geh(N, N); gleich('vor dem Keller', A.wo(), [0, 6, 3]); A.geh(O); gleich('Gebäude führt in den Dungeon', A.wo(), [1, 6, 6]);
  A.geh(S); gleich('Ausgang führt zurück vor das Haus', A.wo(), [0, 6, 3]); A.geh(O);
  A.geh(N, N, N, N, N, W, W, W); A.tun(SYMBOL7); if (A.feld(2, 1) === 1) A.tun(SYMBOL7); A.geh(W, W, S, S, S, S); gleich('am Hebel', A.wo(), [1, 1, 5]); gleich('Wand offen, Tür offen', [A.feld(2, 3), A.feld(2, 1)], [0, 2]);
  // ein Kampf nur mit Namen: in der neuen Version hat er eine andere Nummer, seine Aufstellung aus dem Spielstand kommt mit. Hier zählt ein Byte darin
  const kampfbyte = (X, nr) => { const p = X.M.FS.cwd() + '/TEMP/FIGHT.LST'; return X.M.FS.analyzePath(p).exists ? X.M.FS.readFile(p)[2 + 216 * nr + 215] : 'keine Datei'; };
  { const d = new Uint8Array(2 + 216 * 258); d[2 + 216 + 215] = 77; A.M.FS.writeFile(A.M.FS.cwd() + '/TEMP/FIGHT.LST', d); }
  A.speichern(); const alt = A.stand();

  const B = await starte('neu'); B.nimm(alt); B.log.length = 0; B.laden();
  gleich('umgestellte Merker', [B.wert('tor_offen'), B.wert('kupfer'), B.wert('besuche')], [70001, 622, 7]);
  gleich('Text im Merker', B.M.UTF8ToString(B.M._spiel_text(B.M.stringToNewUTF8('losung'))), 'Tor 5!'); gleich('Kampf über den Namen', [kampfbyte(B, 1), kampfbyte(B, 2)], [0, 77]);
  gleich('Feld ist jetzt Wand, also zum Eingang', B.wo(), [2, 6, 6]); gleich('neue Karte mit altem Zustand', [B.feld(2, 3), B.feld(2, 1), B.feld(1, 5), B.feld(10, 4)], [0, 2, 15, 0]);
  B.geh(S); gleich('Rückweg aus dem alten Stand', [B.wo(), B.wert('ort')], [0, 6, 3, 2]); B.geh(S, S); gleich('einmal gilt weiter', [B.wo(), B.wert('besuche')], [0, 6, 5, 7]);
  B.speichern(); const neu = B.stand(); B.laden(); gleich('nicht noch einmal umgestellt', [B.wert('tor_offen'), B.wo()], [70001, 0, 6, 5]);

  // ein Ort mit dem Plan des Spiels (plan 1): seine geänderte Datei aus dem Spielstand bleibt nach dem Laden, mit Erkundetem
  { const f = A.M.FS.cwd() + '/TEMP/PREM.DAT', d = new Uint8Array(700).fill(77); A.M.FS.writeFile(f, d); A.speichern(); A.M.FS.unlink(f); A.laden();
    gleich('Plan des Spiels bleibt erkundet', A.M.FS.analyzePath(f).exists && A.M.FS.readFile(f)[520], 77); }

  const passt_nicht = (was, X, stand, text) => { const davor = X.wo(), w = X.wert('gold'); X.nimm(stand); X.log.length = 0; X.laden(); gleich(was, X.log.some(z => z.includes(text)), true); gleich(was + ', Lage', [X.wo(), X.wert('gold')], [davor, w]); };
  passt_nicht('neuerer Stand', A, neu, 'STAMMT AUS VERSION 3');
  const fremd = new Map([...alt].map(([f, d]) => { d = Buffer.from(d); const i = d.indexOf('*spielstand 1 ABENTEUER'); if (i >= 0) d.write('X', i + 14); return [f, d]; }));
  passt_nicht('fremder Stand', A, fremd, 'ANDEREN ABENTEUER');
  // die Sprache gehört zum Spielstand: steht dort en, gilt sie nach dem Laden, und ein neuer Spielstand trägt sie weiter
  const text = m => [...m.values()].map(d => Buffer.from(d).toString('latin1')).join('');
  gleich('Sprache im Spielstand', /\*sprache de\n/.test(text(neu)), true);
  const englisch = new Map([...neu].map(([f, d]) => { d = Buffer.from(d); const i = d.indexOf('*sprache de'); if (i >= 0) d.write('en', i + 9); return [f, d]; }));
  B.nimm(englisch); B.laden(); B.speichern(); gleich('Sprache nach dem Laden', /\*sprache en\n/.test(text(B.stand())), true);
  for (const f of laufzeitfehler) { schlecht++; console.log(f); }
  console.log(`Umstellung: ${schlecht ? 'NICHT ' : ''}BESTANDEN`); process.exitCode = schlecht ? 1 : 0;
}
