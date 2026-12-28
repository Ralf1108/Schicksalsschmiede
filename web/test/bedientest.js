// Knöpfe neben dem Spiel und ZIP-Dateien: Lautstärke, Probenlog, Vollbild, Spieldateien und Spielstände als ZIP, Ziehen auf die Seite.
//   node web/test/bedientest.js [handy|quer|tablet]     SEITE=http://127.0.0.1:8085/, DSA_SPIEL=<Spielordner>     Bilder: web/test/bilder/
'use strict';
const fs = require('fs'), path = require('path'), vm = require('vm');
const pw = require('playwright-core'), BROWSER = process.env.BROWSER || 'chromium';
const SPIEL = process.env.DSA_SPIEL || 'C:/Program Files/GOG Galaxy/Games/Realms of Arkania', SEITE = process.env.SEITE || 'http://127.0.0.1:8085/', ROOT = path.join(__dirname, '../..'), BILDER = path.join(__dirname, 'bilder');
const ART = ['handy', 'quer', 'tablet'].find(a => process.argv.includes(a)) || 'pc', GROESSE = { pc: [1280, 800], handy: [390, 844], quer: [740, 360], tablet: [820, 1180] }[ART], TOUCH = ART !== 'pc', KLEIN = ART === 'handy' || ART === 'quer';
const Zip = vm.runInNewContext(fs.readFileSync(path.join(ROOT, 'web/seite/zip.js'), 'utf8') + ';Zip', { TextEncoder, TextDecoder, Uint8Array, DataView, Uint32Array, Date, Blob, Response, DecompressionStream });
const zip = (name, D) => ({ name, mimeType: 'application/zip', buffer: Buffer.from(Zip.schreiben(D)) });
let schlecht = 0; const pruefe = (ok, was) => { console.log((ok ? 'ok      ' : 'FEHLER  ') + was); if (!ok) schlecht++; };

(async () => {
  fs.mkdirSync(BILDER, { recursive: true });
  const b = await pw[BROWSER].launch({ headless: true, executablePath: BROWSER === 'chromium' ? process.env.CHROME : undefined });
  try {
    const ctx = await b.newContext({ acceptDownloads: true, viewport: { width: GROESSE[0], height: GROESSE[1] }, ...(TOUCH ? { hasTouch: true, isMobile: true, deviceScaleFactor: 2 } : {}) }), fehler = [];
    const p = await ctx.newPage(); p.on('pageerror', e => fehler.push(e.message)); let antwort = true, gefragt = ''; p.on('dialog', d => { gefragt = d.message(); antwort ? d.accept() : d.dismiss(); });
    const bild = n => p.screenshot({ path: path.join(BILDER, `bedien_${ART}_${n}.png`) });
    const melde = muster => p.waitForFunction(m => new RegExp(m).test(document.getElementById('meldung').textContent), muster, { timeout: 30000 }).then(() => true, () => false), meldung = () => p.textContent('#meldung');
    await p.goto(SEITE); await p.waitForFunction(() => window.M, null, { timeout: 60000 });

    // 1. Spieldateien als ZIP, darin ein Ordner mit fremden Spielständen
    const D = fs.readdirSync(SPIEL).filter(f => /^(SCHICK\.DAT|SCHICKM\.EXE|DSAGEN\.DAT|.*\.(NVF|CHR|GAM|NAM|CFG))$/i.test(f)).map(f => ({ name: 'Realms/' + f, daten: fs.readFileSync(path.join(SPIEL, f)) }));
    D.push({ name: 'Realms/SPIELSTAND/muehle/GAMES.NAM', daten: Buffer.from('falsch') }, { name: 'Realms/liesmich.txt', daten: Buffer.from('x') });
    await p.setInputFiles('#dateien', zip('spiel.zip', D)); pruefe(await melde('übernommen'), 'Spieldateien aus der ZIP: ' + await meldung());
    pruefe(await p.isEnabled('#los') && await p.evaluate(() => M.FS.readFile('/spiel/GAMES.NAM').length > 6 && !M.FS.analyzePath('/spiel/LIESMICH.TXT').exists), 'alles da, ohne fremde Stände und Beiwerk');

    // 2. Ein Abenteuer auf die Seite ziehen, das beim Beginn würfelt
    const A = []; const lies = (o, vor) => { for (const e of fs.readdirSync(o, { withFileTypes: true })) if (e.isDirectory()) { if (!['andere', 'meta'].includes(e.name)) lies(path.join(o, e.name), vor + e.name + '/'); } else A.push({ name: vor + e.name, daten: fs.readFileSync(path.join(o, e.name)) }); };
    lies(path.join(ROOT, 'abenteuer/vorlage'), 'probe/');
    const s = A.find(d => d.name === 'probe/start.abt'), WURF = 'bei neues_spiel\n  held = erster_held()\n' + ['talentprobe(held, talente.schleichen, 2)', 'eigenschaftsprobe(held, eigenschaften.klugheit, 0)', 'talentprobe(held, talente.klettern, 0)'].map(x => `  wenn ${x}\n    ap held, 1\n`).join('');
    const quelle = s.daten.toString().replace(/\r/g, ''); s.daten = Buffer.from(quelle.replace('bei neues_spiel\n', WURF)); pruefe(s.daten.length > quelle.length + 100, 'Abenteuer mit drei Proben');
    const ziehen = z => p.evaluate(([name, b64]) => { const t = new DataTransfer(); t.items.add(new File([Uint8Array.from(atob(b64), c => c.charCodeAt(0))], name)); for (const a of ['dragover', 'drop']) document.getElementById('start').dispatchEvent(new DragEvent(a, { bubbles: true, cancelable: true, dataTransfer: t })); }, [z.name, z.buffer.toString('base64')]);
    await ziehen(zip('probe.zip', A)); pruefe(await melde('Ordner probe'), 'Abenteuer gezogen: ' + await meldung());
    await bild('start'); pruefe(await p.evaluate(() => document.documentElement.scrollWidth <= innerWidth), 'Startseite passt in die Breite');

    // 3. Lautstärke, Probenlog, Vollbild
    await p.evaluate(() => { window.LAUT = []; const f = M._dsa_web_set_volume; M._dsa_web_set_volume = v => { LAUT.push(v); f(v); }; });
    await p.click('#los'); await p.waitForFunction(() => !document.getElementById('spiel').hidden); await p.waitForTimeout(5000);
    for (let i = 0; i < 6 && !await p.evaluate(() => M.FS.stat('/spiel/PROBEN.CSV').size); i++) { await p.evaluate(() => M._dsa_web_taste(0x1C0D)); await p.waitForTimeout(1500); }
    pruefe(await p.evaluate(() => M.FS.stat('/spiel/PROBEN.CSV').size) > 0, 'das Spiel schreibt PROBEN.CSV');
    const mehr = async () => { if (KLEIN) await p.click('#mehr'); };
    pruefe(await p.isVisible('#mehr') === KLEIN && await p.isVisible('#laut') !== KLEIN, KLEIN ? 'Extras hinter „Mehr“' : 'Extras stehen in der Leiste');
    await bild('spiel'); await mehr(); await bild('mehr');
    const drin = await p.$$eval('#leiste button, #lautzeile', L => L.filter(e => e.offsetParent).filter(e => { const r = e.getBoundingClientRect(); return r.left < 0 || r.top < 0 || r.right > innerWidth + 1 || r.bottom > innerHeight + 1; }).map(e => e.textContent.trim()));
    pruefe(!drin.length, 'alle Knöpfe im Bild ' + drin.join(', '));
    await p.fill('#laut', '35'); pruefe((await p.evaluate(() => LAUT)).at(-1) === 35 && await p.evaluate(() => localStorage.getItem('dsa-laut')) === '35', 'Lautstärke kommt im Spiel an und bleibt gemerkt');
    const breit = () => p.$eval('#canvas', c => c.getBoundingClientRect().width), vorher = await breit();
    await p.click('#proben-auf'); await p.waitForSelector('#proben-liste strong'); await p.waitForTimeout(400); await bild('proben');
    const text = await p.innerText('#proben-liste'); pruefe(/Schleichen/.test(text) && /Klettern/.test(text) && /KL-Probe/.test(text) && /gelungen|misslungen|Patzer/.test(text), 'Probenlog: ' + text.replace(/\s+/g, ' ').slice(0, 200));
    pruefe(KLEIN || (await breit() > 200 && await p.evaluate(() => { const a = document.getElementById('canvas').getBoundingClientRect(), b = document.getElementById('proben').getBoundingClientRect(); return a.right <= b.left + 1 || a.bottom <= b.top + 1; })), 'verdeckt das Spielbild nicht');
    await p.click('#proben-suche'); await p.keyboard.type('klettern'); await p.waitForTimeout(200);
    pruefe(await p.inputValue('#proben-suche') === 'klettern' && await p.$$eval('#proben-liste li', L => L.length) === 1, 'Suche nimmt Tasten an und filtert'); await p.fill('#proben-suche', '');
    await p.selectOption('#proben-art', 'eig'); pruefe(await p.$$eval('#proben-liste li', L => L.length) === 1, 'Auswahl der Art filtert'); await p.selectOption('#proben-art', '');
    const [csv] = await Promise.all([p.waitForEvent('download'), p.click('#proben-csv')]); pruefe(/^\d+;\d+;/.test(fs.readFileSync(await csv.path(), 'latin1')), 'CSV heruntergeladen');
    await p.click('#proben-leeren'); pruefe(/Noch keine Probe/.test(await p.innerText('#proben-liste')), 'Leeren');
    await p.click('#proben-zu'); await p.waitForTimeout(300); pruefe(Math.abs(await breit() - vorher) < 2, 'geschlossen: Spielbild so groß wie vorher');
    if (await p.evaluate(() => document.fullscreenEnabled)) { await mehr(); await p.click('#vollbild'); pruefe(await p.waitForFunction(() => document.fullscreenElement, null, { timeout: 5000 }).then(() => true, () => false), 'Vollbild an'); await mehr(); await p.click('#vollbild'); await p.waitForFunction(() => !document.fullscreenElement, null, { timeout: 5000 }); }
    if (ART === 'pc') { await p.keyboard.press('Enter'); await p.waitForTimeout(500); pruefe(await p.evaluate(() => document.activeElement.id) === 'canvas', 'danach geht die Tastatur wieder ans Spiel'); }
    await p.evaluate(() => { const t = setInterval(() => { if (BEENDET) return clearInterval(t); M.FS.writeFile('/spiel/PROBEN.TMP', 'x'); syncen(false).catch(() => {}); }, 1); });   // Ende mitten im Sichern
    await p.click('#leiste [data-ende]'); pruefe(await melde('beendet'), 'Spiel beendet: ' + await meldung());

    // 4. Spielstände sichern, einspielen, Sätze ganz ersetzen
    await p.evaluate(async () => { M.FS.mkdirTree('/spiel/SPIELSTAND/muehle'); M.FS.writeFile('/spiel/SPIELSTAND/muehle/GAMES.NAM', 'eins'); M.FS.writeFile('/spiel/SPIELSTAND/muehle/A.GAM', 'eins'); await syncen(false); });
    const [dl] = await Promise.all([p.waitForEvent('download'), p.click('#staende-holen')]), gesichert = fs.readFileSync(await dl.path()), N = await Zip.namen(new Uint8Array(gesichert).buffer);
    pruefe(/^Spielstaende_\d{4}-\d\d-\d\d\.zip$/.test(dl.suggestedFilename()) && N.includes('GAMES.NAM') && N.includes('SPIELSTAND/muehle/A.GAM') && !N.some(n => /SCHICK|PROBEN|NVF/.test(n)), `gesichert: ${dl.suggestedFilename()}, ${N.length} Dateien`);
    const stand = { name: 'staende.zip', mimeType: 'application/zip', buffer: gesichert }, liste = () => p.evaluate(() => M.FS.readdir('/spiel/SPIELSTAND/muehle').filter(n => n[0] !== '.').sort().map(n => n + '=' + M.FS.readFile('/spiel/SPIELSTAND/muehle/' + n, { encoding: 'utf8' })).join());
    await p.evaluate(async () => { M.FS.writeFile('/spiel/SPIELSTAND/muehle/GAMES.NAM', 'zwei'); M.FS.writeFile('/spiel/SPIELSTAND/muehle/B.GAM', 'zwei'); await syncen(false); });
    antwort = false; gefragt = ''; await p.setInputFiles('#staende-wahl', stand); await melde('Nichts geändert'); pruefe(/muehle/.test(gefragt) && !/Schicksalsklinge\./.test(gefragt) && /B\.GAM=zwei/.test(await liste()), 'fragt und lässt auf Wunsch alles: ' + gefragt.split('\n')[0]);
    antwort = true; await p.evaluate(() => { const echt = M.FS.syncfs; let n = 0; M.FS.syncfs = (l, f) => { if (l) return echt.call(M.FS, l, f); M.FS.syncfs = echt; f(new Error('voll')); }; }); await p.setInputFiles('#staende-wahl', stand); await melde('Es bleibt alles'); pruefe(/B\.GAM=zwei/.test(await liste()) && /GAMES\.NAM=zwei/.test(await liste()), 'Speicher voll: alter Stand bleibt');
    await p.setInputFiles('#staende-wahl', stand); await melde('übernommen'); await p.reload(); await p.waitForFunction(() => window.M); pruefe(await liste() === 'A.GAM=eins,GAMES.NAM=eins', 'ersetzt den ganzen Satz, auch nach dem Neuladen: ' + await liste());
    await p.setInputFiles('#staende-wahl', zip('falsch.zip', [{ name: 'a.txt', daten: Buffer.from('x') }])); pruefe(await melde('keine Spielstände'), 'falsche ZIP: ' + await meldung());
    await ziehen(stand); pruefe(await melde('Spielständen und Helden übernommen'), 'Spielstände gezogen');
    pruefe(!fehler.length, 'keine Fehler in der Seite ' + fehler.join(' | '));
  } finally { await b.close(); }
  console.log(schlecht ? `NICHT BESTANDEN: ${schlecht}` : 'BESTANDEN'); process.exit(schlecht ? 1 : 0);
})().catch(e => { console.error(e, '\nNICHT BESTANDEN'); process.exit(1); });
