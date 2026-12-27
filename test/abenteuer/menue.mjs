// Startmenü: aus dem Original in C über SONDEROPTIONEN in ein Abenteuer aus Skripten. Muss dasselbe ergeben wie --abenteuer beim Start.
//   node test/abenteuer/pruefe.mjs --menue
import fs from 'node:fs'; import path from 'node:path';
const klar = s => s.replace(/[\x8e\x99\x9a\r]/g, c => ({ '\x8e': 'Ä', '\x99': 'Ö', '\x9a': 'Ü', '\r': ' ' })[c]).replace(/@/g, ' ');

export async function menue(lade, ZIEL, HIER) {
  let schlecht = 0; const gleich = (was, ist, soll) => { if (String(ist) !== String(soll)) { schlecht++; console.log(`FEHLER ${was}: ${ist} statt ${soll}`); } };
  const ABENTEUER = path.resolve(HIER, '../../abenteuer');
  const hinlegen = (FS, von, nach) => { FS.mkdirTree(nach); for (const f of fs.readdirSync(von)) { const p = `${von}/${f}`; if (fs.statSync(p).isDirectory()) hinlegen(FS, p, `${nach}/${f}`); else FS.writeFile(`${nach}/${f}`, fs.readFileSync(p)); } };
  // wege: Antworten der Reihe nach für das Startmenü, danach immer die erste
  const starte = async (wege, { fehler = false, mehr } = {}) => {
    const log = [], rest = [...wege];
    let S; try { S = await lade(ZIEL, false, undefined, { fehler, vorher: M => {
      for (const a of ['sonnenkoenig', 'vorlage', 'schicksalsklinge']) hinlegen(M.FS, `${ABENTEUER}/${a}`, `/spiel/abenteuer/${a}`);
      mehr?.(M.FS);
      M.startwahl = (kopf, liste) => { log.push([klar(kopf), ...liste.map(klar)].join('|')); if (!liste.length || !rest.length || /SCHWIERIGKEIT/.test(kopf)) return 1;
        const w = rest.shift(), i = liste.map(klar).findIndex(z => z.includes(w)); if (i < 0) { schlecht++; console.log(`FEHLER: ${w} fehlt in ${log.at(-1)}`); return 1; } return i + 1; };
    } });
    } catch (e) { console.log('FEHLER bei', wege.join(' > '), e?.message ?? e, log.slice(-3).join('\n')); throw e; }
    gleich('alle Antworten gebraucht', rest.join(), ''); S.M.startwahl = null; return { M: S.M, log };
  };
  const SKRIPT = ['SONDEROPTIONEN', 'SKRIPT-MODUS'];
  const zustand = M => {   // speichern und den Zustand herauslesen
    const fragen = []; M.spieler = (kopf, liste) => { fragen.push([klar(kopf), ...liste.map(klar)].join('|')); const i = liste.findIndex(z => /^(SPIEL|LEER) 1/.test(z)); return i < 0 ? 1 : i + 1; }; M._spiel_tun(1, 0);
    const o = M.FS.cwd(), f = M.FS.readdir(o).find(x => x.toUpperCase() === 'TEST____.GAM'); if (!f) { schlecht++; console.log('FEHLER kein Spielstand', o, M.FS.readdir(o).join(), fragen.join('\n')); return Buffer.alloc(6000); } return Buffer.from(M.FS.readFile(`${o}/${f}`)); };

  const [direkt, D, B, K, Z, V] = await Promise.all([
    lade(ZIEL, true, `${ABENTEUER}/sonnenkoenig`),

    starte([...SKRIPT, 'SONNENKÖNIG']),
    starte([...SKRIPT, 'KAPUTT', 'ZURÜCK', 'ZURÜCK', 'HAUPTPROGRAMM'], { fehler: true, mehr: FS => { hinlegen(FS, `${ABENTEUER}/vorlage`, '/spiel/abenteuer/kaputt'); FS.writeFile('/spiel/abenteuer/kaputt/start.abt', 'dsa_script 0.9\nabenteuer "Kaputt"\nunsinn hier\n'); } }),
    starte([...SKRIPT, 'SCHICKSALSKLINGE']),
    starte([...SKRIPT, 'OHNE', 'SONNENKÖNIG'], { fehler: true, mehr: FS => { FS.mkdirTree('/spiel/abenteuer/ohne'); FS.writeFile('/spiel/abenteuer/ohne/start.abt', 'abenteuer "Ohne Grundlage"\nergänzt "fehlt"\n'); } }),
    starte([...SKRIPT, 'WEITERE', 'WEITERE', 'WITWE'], { mehr: FS => { for (let i = 10; i < 32; i++) { FS.mkdirTree(`/spiel/abenteuer/x${i}`); FS.writeFile(`/spiel/abenteuer/x${i}/start.abt`, `abenteuer "Nummer ${i} mit einem sehr langen Namen, zu lang"\n`); } } }),
  ]);

  gleich('Startmenü', D.log.some(z => /\|HAUPTPROGRAMM\|GENERIERUNG\|SONDEROPTIONEN$/.test(z)), true);
  gleich('Auswahl', D.log.find(z => z.startsWith('WELCHES')), 'WELCHES ABENTEUER?|DAS GRAB DES SONNENKÖNIGS|DER KELLER DER WITWE|DIE SCHICKSALSKLINGE ALS SKRIPT|ZURÜCK');
  gleich('eigener Ordner für Spielstände', D.M.FS.cwd(), '/spiel/SPIELSTAND/sonnenkoenig');
  const namen = (FS, p) => Buffer.from(FS.readFile(p)).toString('latin1').match(/[^]{9}/g).map(n => n.split('\0')[0]).join();
  const HAUPT = namen(D.M.FS, '/spiel/GAMES.NAM'), eigenerStand = zustand(D.M), direkterStand = zustand(direkt.M);
  gleich('Speichern im Abenteuer lässt die Schicksalsklinge in Ruhe', [namen(D.M.FS, '/spiel/GAMES.NAM'), D.M.FS.analyzePath('/spiel/TEST____.GAM').exists], [HAUPT, false]);
  gleich('mit --abenteuer ebenso', [namen(direkt.M.FS, '/spiel/GAMES.NAM'), direkt.M.FS.cwd()], [HAUPT, '/spiel/SPIELSTAND/ABENTEUER']);
  gleich('eigene Namensliste', namen(D.M.FS, D.M.FS.cwd() + '/GAMES.NAM'), 'TEST,LEER 2,LEER 3,LEER 4,LEER 5');
  { const a = direkterStand.subarray(20, 20 + 5952), b = eigenerStand.subarray(20, 20 + 5952), anders = []; for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) anders.push(i); gleich('derselbe Zustand wie mit --abenteuer, andere Bytes', anders.slice(0, 20).join(), ''); }

  gleich('Fehler gemeldet', B.log.some(z => z.startsWith('DAS ABENTEUER LÄSST SICH NICHT LADEN.') && /START\.ABT, ZEILE 3/.test(z)), true);
  gleich('danach wieder die Auswahl', B.log.filter(z => z.startsWith('WELCHES')).length, 2);
  gleich('danach das Original', [B.M.FS.cwd(), B.M._skript_laeuft()], ['/spiel', 0]);
  gleich('Schicksalsklinge als Skript', [K.M.FS.cwd(), K.M._skript_laeuft()], ['/spiel', 1]);
  gleich('Grundlage fehlt', Z.log.some(z => /BAUT AUF FEHLT AUF/.test(z)), true); gleich('nach dem Fehler ein anderes', [Z.M.FS.cwd(), Z.M._skript_laeuft()], ['/spiel/SPIELSTAND/sonnenkoenig', 1]);
  { const s = V.log.filter(z => z.startsWith('WELCHES')).map(z => z.split('|').length - 1); gleich('Seiten', s, [16, 13, 16]); }
  gleich('über mehrere Seiten gewählt', V.M.FS.cwd(), '/spiel/SPIELSTAND/vorlage');

  // Spielstände, die bis 27.12.2026 im Ordner der Schicksalsklinge landeten, ziehen um. Klinge: ein Stand des Originals, dessen Name aus der Liste verdrängt war
  const K1 = zustand(B.M), liste = L => Buffer.concat(L.map(n => Buffer.from(n.padEnd(9, '\0'), 'latin1'))), H = '/spiel/', E = '/spiel/SPIELSTAND/sonnenkoenig/';
  const alt = FS => { FS.writeFile(H + 'TEST____.GAM', eigenerStand); FS.writeFile(H + 'MEINER__.GAM', K1); FS.writeFile(H + 'GAMES.NAM', liste(['TEST', 'LEER 2', 'LEER 3', 'LEER 4', 'LEER 5'])); };
  const [U, W] = await Promise.all([starte([...SKRIPT, 'SONNENKÖNIG'], { mehr: alt }), starte([...SKRIPT, 'SONNENKÖNIG'], { mehr: FS => { alt(FS); FS.mkdirTree(E); FS.writeFile(E + 'ANDERER_.GAM', eigenerStand); FS.writeFile(E + 'GAMES.NAM', liste(['ANDERER', 'LEER 2', 'LEER 3', 'LEER 4', 'LEER 5'])); } })]), da = (X, p) => X.M.FS.analyzePath(p).exists;
  gleich('Stand umgezogen', [da(U, H + 'TEST____.GAM'), da(U, E + 'TEST____.GAM') && Buffer.compare(Buffer.from(U.M.FS.readFile(E + 'TEST____.GAM')), eigenerStand), namen(U.M.FS, E + 'GAMES.NAM')], [false, 0, 'TEST,LEER 2,LEER 3,LEER 4,LEER 5']);
  gleich('Schicksalsklinge findet ihre wieder', namen(U.M.FS, H + 'GAMES.NAM').split(',').sort(), ['MEINER', 'SPIEL 2', 'SPIEL 3', 'SPIEL 4', 'START']);
  gleich('ihre Dateien bleiben', Buffer.compare(Buffer.from(U.M.FS.readFile(H + 'MEINER__.GAM')), K1), 0);
  gleich('schon eigene Stände: nichts zieht um', [da(W, H + 'TEST____.GAM'), namen(W.M.FS, E + 'GAMES.NAM')], [true, 'ANDERER,LEER 2,LEER 3,LEER 4,LEER 5']);
  console.log(`Startmenü: ${schlecht ? 'NICHT ' : ''}BESTANDEN`); process.exitCode = schlecht ? 1 : 0;
}
