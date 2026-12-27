// Rauchtest der Browser-Fassung: liest die Originaldateien ein, startet das Spiel, laedt START und macht Bilder.
//   npm install --prefix web/test playwright-core      (einmalig, Chromium aus ms-playwright oder CHROME=<Pfad>)
//   node web/test/rauchtest.js [handy] [quer] [abenteuer=sonnenkoenig]                  Bilder: web/test/bilder/
//   node web/test/rauchtest.js [handy] kaputt      Skriptfehler: die Startseite muss ihn nennen
//   node web/test/rauchtest.js original sonder     vom Original über SONDEROPTIONEN in ein Abenteuer
//   node web/test/rauchtest.js [handy] original    das Original in C statt des Skripts: startet ohne --abenteuer
'use strict';
const fs = require('fs'), path = require('path');
const { chromium, firefox } = require('playwright-core');
const FIREFOX = process.env.BROWSER === 'firefox';   // BROWSER=firefox: Firefox von Playwright (npx playwright-core install firefox)
const SPIEL = process.env.DSA_SPIEL || 'C:/Program Files/GOG Galaxy/Games/Realms of Arkania';
const SEITE = process.env.SEITE || 'http://127.0.0.1:8085/';
const QUER = process.argv.includes('quer'), HANDY = QUER || process.argv.includes('handy'), EIGEN = (process.argv.find(a => a.startsWith('abenteuer=')) || '').slice(10), BILDER = path.join(__dirname, 'bilder');
const DATEIEN = /^(SCHICK\.DAT|SCHICKM\.EXE|DSAGEN\.DAT|GEN\.EXE|INTRO_E\.OVL|INTRODAT\..*|.*\.(NVF|CHR|GAM|NAM|CFG))$/i;
const ENTER = 0x1C0D;

(async () => {
  fs.mkdirSync(BILDER, { recursive: true });
  const b = await (FIREFOX ? firefox.launch({ headless: true }) : chromium.launch({ headless: true, executablePath: process.env.CHROME }));
  const p = await (await b.newContext(HANDY ? { viewport: QUER ? { width: 844, height: 390 } : { width: 390, height: 844 }, hasTouch: true, isMobile: true, deviceScaleFactor: 2 } : { viewport: { width: 1100, height: 850 } })).newPage();
  const fehler = [];
  p.on('pageerror', e => fehler.push(e.stack || e.message));
  const KAPUTT = process.argv.includes('kaputt'); if (KAPUTT) await p.route('**/dng05*', r => r.fulfill({ body: 'bei unsinn\n  nichts\n' }));
  await p.goto(SEITE);
  await p.waitForFunction(() => window.M);
  await p.setInputFiles('#dateien', fs.readdirSync(SPIEL).filter(f => DATEIEN.test(f)).map(f => path.join(SPIEL, f)));
  await p.waitForFunction(() => /übernommen/.test(document.getElementById('meldung').textContent), null, { timeout: 60000 });
  let nr = 0;
  const bild = name => p.screenshot({ path: path.join(BILDER, `${QUER ? 'quer' : HANDY ? 'handy' : 'pc'}${process.argv.includes('original') ? '_c' : ''}${process.argv.includes('sonder') ? '_sonder' : ''}_${nr++}_${name}.png`) });
  if (EIGEN) await p.evaluate(n => { const s = document.getElementById('abenteuer'); s.selectedIndex = ABENTEUER.findIndex(a => a.ordner === n); s.dispatchEvent(new Event('change')); }, EIGEN);
  const SPRACHE = (process.argv.find(a => a.startsWith('sprache=')) || '').slice(8);   // sprache=en: Auswahl auf der Startseite, braucht texte_en.json im Abenteuer
  if (SPRACHE) await p.selectOption('#sprache', SPRACHE);
  if (process.argv.includes('original')) await p.evaluate(() => { const f = M.callMain; M.callMain = a => { const i = a.indexOf('--abenteuer'); if (i >= 0) a.splice(i, 2); return f(a); }; });
  await bild('startseite');
  await p.click('#los'); await p.waitForTimeout(6000); await bild('schwierigkeit');
  if (KAPUTT) { const m = await p.textContent('#meldung'), gut = /dng05.*Zeile 1/.test(m) && await p.isVisible('#start'); await b.close(); console.log(gut ? 'in Ordnung: ' + m : 'FEHLER: keine Meldung'); process.exit(gut ? 0 : 1); }
  const TASTEN = process.argv.includes('sonder') ? [['startmenue'], ['sonder_gewaehlt', 0x4800], ['sonder'], ['auswahl'], ['abenteuer', ENTER, 6000], ['neu', ENTER, 6000], ['weiter'], ['weiter']] : EIGEN === 'suedweg' ? [['neu'], ['einleitung'], ['stadt'], ['landkarte', 0x4800], ['wegweiser', 0x4900], ['reise'], ['karren', 0, 4000], ['seil'], ['weiter'], ['ankunft', 0, 9000], ['drehen', 0x4D00], ['umgedreht', 0x4D00], ['strasse', 0x4800], ['links', 0x4B00], ['schritt', 0x4800], ['kraemer', 0x4D00], ['links2', 0x4B00], ['brunnen', 0x4800], ['markt'], ['markt2', 0x4D00]] : EIGEN ? [['neu'], ['einleitung'], ['einleitung2'], ['dungeon'], ['schritt', 0x4800], ['schritt2', 0x4800], ['drehen', 0x4B00], ['vorwaerts', 0x4800]] : [['programm'], ['laden'], ['spielstand'], ['tempel']];
  for (const [name, taste, warten] of TASTEN) {
    if (taste !== 0) await p.evaluate(t => M._dsa_web_taste(t), taste || ENTER);   // 0 = nur zusehen
    await p.waitForTimeout(warten || 2000); await bild(name);
  }
  const laeuft = await p.evaluate(() => !document.getElementById('spiel').hidden);
  await b.close();
  if (fehler.length || !laeuft) { console.error('FEHLER\n' + fehler.join('\n')); process.exit(1); }
  console.log('in Ordnung, Bilder in ' + BILDER);
})().catch(e => { console.error(e); process.exit(1); });
