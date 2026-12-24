// Gehen im Browser Spielstände oder bearbeitete Abenteuer verloren? Ordnerwahl, zweiter Tab, mehrere bearbeitete Stände.
//   node web/test/staendetest.js        SEITE=http://127.0.0.1:8085/, DSA_SPIEL=<Spielordner>
'use strict';
const fs = require('fs'), path = require('path'), os = require('os');
const { chromium } = require('playwright-core');
const SPIEL = process.env.DSA_SPIEL || 'C:/Program Files/GOG Galaxy/Games/Realms of Arkania', SEITE = process.env.SEITE || 'http://127.0.0.1:8085/';
let schlecht = 0; const pruefe = (ok, was) => { console.log((ok ? 'ok      ' : 'FEHLER  ') + was); if (!ok) schlecht++; };

(async () => {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'dsa-staende-')), ordner = path.join(tmp, 'Spiel');   // Kopie des Spiels mit Spielständen eines Abenteuers darin
  for (const u of ['SPIELSTAND/muehle', 'TEMP']) fs.mkdirSync(path.join(ordner, u), { recursive: true });
  for (const f of fs.readdirSync(SPIEL)) if (/^(SCHICK\.DAT|SCHICKM\.EXE|.*\.(NVF|CHR|GAM|NAM|CFG))$/i.test(f)) fs.copyFileSync(path.join(SPIEL, f), path.join(ordner, f));
  fs.writeFileSync(path.join(ordner, 'SPIELSTAND/muehle/GAMES.NAM'), 'falsch'); fs.writeFileSync(path.join(ordner, 'TEMP/ARBOSH.CHR'), 'falsch');
  const b = await chromium.launch({ headless: true, executablePath: process.env.CHROME });
  try {
    const ctx = await b.newContext(), fehler = [];
    const seite = async () => { const p = await ctx.newPage(); p.on('pageerror', e => fehler.push(e.message)); await p.goto(SEITE); await p.waitForFunction(() => window.M, null, { timeout: 60000 }); return p; };
    const melde = (p, muster) => p.waitForFunction(m => new RegExp(m).test(document.getElementById('meldung').textContent), muster, { timeout: 30000 }).then(() => true, () => false);
    const A = await seite(), B = await seite(); let antwort = false, gefragt = '';
    A.on('dialog', d => { gefragt = d.message(); antwort ? d.accept() : d.dismiss(); });

    // 1. Ordner wählen: nur die oberste Ebene zählt
    await A.setInputFiles('#ordner', ordner); pruefe(await melde(A, 'übernommen'), 'Ordner gewählt: ' + await A.textContent('#meldung'));
    const laenge = n => A.evaluate(n => M.FS.readFile('/spiel/' + n).length, n);
    pruefe(await laenge('GAMES.NAM') === fs.statSync(path.join(ordner, 'GAMES.NAM')).size, 'GAMES.NAM aus dem Hauptordner, nicht aus SPIELSTAND/');
    pruefe(!gefragt, 'beim ersten Mal keine Rückfrage');

    // 2. Noch einmal wählen: eigene Stände im Browser bleiben, wenn man will
    await A.evaluate(async () => { M.FS.writeFile('/spiel/GAMES.NAM', 'mein'); await syncen(false); });
    await A.evaluate(() => melde('')); await A.setInputFiles('#ordner', ordner); await melde(A, 'behalten');
    pruefe(/GAMES\.NAM/.test(gefragt) && await laenge('GAMES.NAM') === 4, 'zweites Mal: fragt und behält: ' + await A.textContent('#meldung'));
    antwort = true; await A.evaluate(() => melde('')); await A.setInputFiles('#ordner', ordner); await melde(A, 'übernommen');
    pruefe(await laenge('GAMES.NAM') !== 4, 'auf Wunsch ersetzt');

    // 3. Zweiter Tab: startet nicht neben dem ersten, sieht danach dessen neue Stände
    await A.click('#los'); await A.waitForFunction(() => !document.getElementById('spiel').hidden);
    await A.evaluate(async () => { M.FS.writeFile('/spiel/NEU1.GAM', 'neu'); await syncen(false); });
    await B.evaluate(() => { zeigeListe(); document.getElementById('los').disabled = false; }); await B.click('#los');
    pruefe(await melde(B, 'anderen Tab') && await B.isVisible('#start'), 'zweiter Tab startet nicht: ' + await B.textContent('#meldung'));
    await A.waitForTimeout(3000); await A.click('[data-ende]'); pruefe(await melde(A, 'beendet'), 'erster Tab beendet');
    await B.click('#los'); await B.waitForFunction(() => !document.getElementById('spiel').hidden, null, { timeout: 30000 }); await B.waitForTimeout(6000);
    const C = await seite(); pruefe(await C.evaluate(() => M.FS.analyzePath('/spiel/NEU1.GAM').exists), 'neuer Spielstand des ersten Tabs ist noch da');

    // 4. Zwei bearbeitete Abenteuer nebeneinander
    await C.evaluate(async () => { for (const o of ['eins', 'zwei']) { M.FS.mkdirTree('/abenteuer/' + o); M.FS.writeFile(`/abenteuer/${o}/start.abt`, o); await standMerken({ ordner: o, titel: 'Werk ' + o, eigen: true }); } });
    const D = await seite(), titel = await D.$$eval('#abenteuer option', L => L.map(o => o.textContent).filter(t => /bearbeitet/.test(t)));
    pruefe(titel.length === 2 && /eins/.test(titel[0]) && /zwei/.test(titel[1]), 'beide Stände stehen zur Wahl: ' + titel.join(' | '));
    D.on('dialog', d => d.accept()); await D.click('#gemerkt-weg'); await melde(D, 'Verworfen');
    pruefe((await D.evaluate(async () => (await standLesen()).map(s => s.ordner))).join() === 'eins', 'Verwerfen löscht nur den gewählten');
    pruefe(!fehler.length, 'keine Fehler in der Seite ' + fehler.join(' | '));
  } finally { await b.close(); fs.rmSync(tmp, { recursive: true, force: true }); }
  console.log(schlecht ? `NICHT BESTANDEN: ${schlecht}` : 'BESTANDEN'); process.exit(schlecht ? 1 : 0);
})().catch(e => { console.error(e, '\nNICHT BESTANDEN'); process.exit(1); });
