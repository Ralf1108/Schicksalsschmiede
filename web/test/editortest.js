// Test des Editors neben dem Spiel: ZIP wählen, Spiel mit Editor starten, ändern, speichern, neu laden, Fehler an der Zeile, ZIP herunterladen.
//   node web/test/editortest.js [handy]        Seite: SEITE=http://127.0.0.1:8085/, Bilder: web/test/bilder/editor_*
// Braucht die Originaldateien wie rauchtest.js und Python für die Test-ZIP (gepackt mit deflate, Ordner vorlage/ darin).
'use strict';
const fs = require('fs'), path = require('path'), { execFileSync } = require('child_process');
const pw = require('playwright-core'), BROWSER = process.env.BROWSER || 'chromium';   // BROWSER=firefox oder webkit (Technik von Safari): einmalig npx playwright-core install <name>
const SPIEL = process.env.DSA_SPIEL || 'C:/Program Files/GOG Galaxy/Games/Realms of Arkania';
const SEITE = process.env.SEITE || 'http://127.0.0.1:8085/';
const HANDY = process.argv.includes('handy'), BILDER = path.join(__dirname, 'bilder'), ROOT = path.join(__dirname, '..', '..');
const DATEIEN = /^(SCHICK\.DAT|SCHICKM\.EXE|DSAGEN\.DAT|GEN\.EXE|INTRO_E\.OVL|INTRODAT\..*|.*\.(NVF|CHR|GAM|NAM|CFG))$/i;
const ENTER = 0x1C0D;
const py = code => execFileSync(process.env.PYTHON || 'python', ['-c', code], { encoding: 'buffer', maxBuffer: 1 << 26 });

let gut = true, SEITE_OFFEN = null, FEHLER_SEITE = [];
const pruefe = (ok, text) => { console.log((ok ? 'ok    ' : 'FEHLER ') + text); if (!ok) gut = false; };

(async () => {
  fs.mkdirSync(BILDER, { recursive: true });
  const zip = py(`import io,zipfile,sys,pathlib
b=io.BytesIO(); z=zipfile.ZipFile(b,'w',zipfile.ZIP_DEFLATED)
w=pathlib.Path(r'${path.join(ROOT, 'abenteuer', 'vorlage').replace(/\\/g, '/')}')
for p in sorted(w.rglob('*')):
  r=p.relative_to(w).as_posix()
  if p.is_file() and r.split('/')[0] not in ('andere','meta'): z.write(p,'vorlage/'+r)
z.close(); sys.stdout.buffer.write(b.getvalue())`);
  const b = await pw[BROWSER].launch({ headless: true, executablePath: BROWSER === 'chromium' ? process.env.CHROME : undefined });
  const ctx = await b.newContext({ acceptDownloads: true, ...(HANDY ? { viewport: { width: 390, height: 844 }, hasTouch: true, isMobile: true, deviceScaleFactor: 2 } : { viewport: { width: 1400, height: 850 } }) });
  const p = await ctx.newPage(); SEITE_OFFEN = p;
  const fehler = FEHLER_SEITE, ausgabe = [];
  p.on('pageerror', e => fehler.push(e.stack || e.message));
  p.on('console', m => ausgabe.push(m.text()));
  let eingabe; p.on('dialog', d => d.accept(eingabe));
  let nr = 0;
  const bild = name => p.screenshot({ path: path.join(BILDER, `editor_${HANDY ? 'handy' : 'pc'}_${nr++}_${name}.png`) });
  const status = () => p.textContent('#ed-status');

  await p.goto(SEITE);
  await p.waitForFunction(() => window.M, null, { timeout: 120000 });
  await p.setInputFiles('#dateien', fs.readdirSync(SPIEL).filter(f => DATEIEN.test(f)).map(f => path.join(SPIEL, f)));
  await p.waitForFunction(() => /übernommen/.test(document.getElementById('meldung').textContent), null, { timeout: 60000 });

  // 1. ZIP wählen
  await p.setInputFiles('#zipwahl', { name: 'mein_abenteuer.zip', mimeType: 'application/zip', buffer: zip });
  await p.waitForFunction(() => /Dateien, Ordner/.test(document.getElementById('meldung').textContent));
  pruefe(/Der Keller der Witwe \(aus mein_abenteuer\.zip\)/.test(await p.evaluate(() => document.getElementById('abenteuer').selectedOptions[0].text)), 'ZIP gelesen, in der Liste gewählt: ' + await p.textContent('#meldung'));
  const sprachen = await p.evaluate(() => !document.getElementById('sprachzeile').hidden && [...document.getElementById('sprache').options].map(o => o.value).join(','));
  pruefe(sprachen === 'de,en', 'Auswahl der Sprache aus texte_de.json und texte_en.json: ' + sprachen);
  await p.selectOption('#sprache', 'en');
  await p.check('#mit-editor');
  await bild('startseite');

  // 2. Spiel mit Editor starten
  await p.click('#los');
  await p.waitForFunction(() => window.monaco && document.querySelector('#ed-monaco .monaco-editor'), null, { timeout: 30000 });
  pruefe(await p.evaluate(() => monaco.editor.getModels()[0]?.uri.path === '/start.abt'), 'Monaco zeigt start.abt');
  const baum = await p.$$eval('#ed-dateien button', L => L.map(b => b.classList.contains('ordner') ? b.textContent : b.title).filter(n => n !== 'meta/nutzung.json' && n !== '▾ meta/'));
  pruefe(baum.join(',') === 'start.abt,▾ skripte/,skripte/spielressourcen.abt,▾ orte/,orte/dorf.json,orte/keller.json,▾ allgemein/,allgemein/namen.json,allgemein/texte_de.json,allgemein/texte_en.json', 'Dateibaum: ' + baum.join(', '));
  await p.evaluate(() => [...document.querySelectorAll('#ed-dateien button.ordner')].find(b => b.textContent.includes('orte/')).click()); await p.waitForTimeout(200);   // auf dem Handy liegt der Editor hier noch verdeckt
  const zugeklappt = await p.$$eval('#ed-dateien button', L => L.map(b => b.title));
  pruefe(!zugeklappt.includes('orte/dorf.json') && zugeklappt.includes('allgemein/namen.json'), 'Ordner orte/ zugeklappt: ' + zugeklappt.join(', '));
  await p.evaluate(() => [...document.querySelectorAll('#ed-dateien button.ordner')].find(b => b.textContent.includes('orte/')).click()); await p.waitForTimeout(200);   // auf dem Handy liegt der Editor hier noch verdeckt
  await p.waitForTimeout(5000);
  for (let i = 0; i < 3; i++) { await p.evaluate(t => M._dsa_web_taste(t), ENTER); await p.waitForTimeout(2000); }   // Einleitung weg: die Gruppe steht im Dorf
  if (HANDY) {
    pruefe(!(await p.isVisible('#editor')) && await p.isVisible('#leiste [data-editor]'), 'Handy: erst das Spiel, Knopf Editor in der Leiste');
    await bild('spiel');
    await p.click('#leiste [data-editor]'); await p.waitForTimeout(500);
    pruefe(!(await p.isVisible('#ed-dateien')), 'Handy: Dateiliste anfangs eingeklappt'); await p.click('#ed-baum'); pruefe(await p.isVisible('#ed-dateien'), 'Handy: ☰ zeigt die Dateiliste');
    pruefe(await p.isVisible('#editor'), 'Handy: Editor nach dem Knopf sichtbar');
  } else {
    pruefe(await p.isVisible('#editor') && await p.isVisible('#canvas') && !(await p.isVisible('#leiste [data-editor]')), 'PC: Spiel und Editor nebeneinander');
    const breit = () => p.$eval('#canvas', c => c.getBoundingClientRect().width);
    const mit = await breit(); await p.click('#ed-zum-spiel'); await p.waitForTimeout(500);
    pruefe(!(await p.isVisible('#editor')) && await p.isVisible('#leiste [data-editor]') && await breit() > mit, `PC: Ausblenden, Spiel wird breiter (${Math.round(mit)} → ${Math.round(await breit())})`);
    await bild('ausgeblendet');
    await p.click('#leiste [data-editor]'); await p.waitForTimeout(500);
    pruefe(await p.isVisible('#editor') && !(await p.isVisible('#leiste [data-editor]')), 'PC: Knopf Editor holt ihn zurück');
  }
  await bild('editor');

  // Text aus texte_de.json beim Darüberfahren
  const hover = await p.evaluate(async () => {
    const e = monaco.editor.getEditors()[0], m = e.getModel(), z = m.getValue().split('\n').findIndex(s => s.includes('texte.ankunft')) + 1;
    e.focus(); e.setPosition({ lineNumber: z, column: m.getLineContent(z).indexOf('ankunft') + 2 }); e.trigger('test', 'editor.action.showHover', { focus: false });
    for (let i = 0; i < 40 && !/\S/.test(document.querySelector('.monaco-hover:not(.hidden) .monaco-hover-content')?.textContent || ''); i++) await new Promise(r => setTimeout(r, 100));
    const t = document.querySelector('.monaco-hover:not(.hidden) .monaco-hover-content')?.textContent || ('KEIN HOVER ' + [...new Set([...document.querySelectorAll('[class*=hover]')].map(x => x.className))].join(' | ')); e.trigger('test', 'editor.action.hideHover', {}); return t;
  });
  pruefe(/Euer Weg führt/.test(hover) && /texte_de\.json/.test(hover), 'Hilfe zu texte.ankunft zeigt den Text: ' + hover.slice(0, 80));
  // Hilfe zu einem festen Namen: Beschreibung, Werte aus SCHICKM.EXE und ITEMS.DAT, Bild aus SCHICK.DAT
  const fest = await p.evaluate(async () => {
    const e = monaco.editor.getEditors()[0], m = e.getModel(), z = m.getLineCount() + 1;
    e.executeEdits('test', [{ range: new monaco.Range(z - 1, m.getLineMaxColumn(z - 1), z - 1, m.getLineMaxColumn(z - 1)), text: '\n# gegenstände.schwert' }]);
    e.focus(); e.setPosition({ lineNumber: z, column: 18 }); e.trigger('test', 'editor.action.showHover', { focus: false });
    let h; for (let i = 0; i < 40; i++) { h = document.querySelector('.monaco-hover:not(.hidden) .monaco-hover-content'); if (/Gewicht/.test(h?.textContent || '')) break; await new Promise(r => setTimeout(r, 100)); }
    const img = h?.querySelector('img'); for (let i = 0; i < 20 && img && !img.naturalWidth; i++) await new Promise(r => setTimeout(r, 100));
    const r = { text: h?.textContent || 'KEIN HOVER', breite: img?.naturalWidth || 0 };
    e.trigger('test', 'editor.action.hideHover', {}); e.trigger('test', 'undo', {}); return r;
  });
  pruefe(/Schaden: 1W6\+4/.test(fest.text) && /Gewicht: 80 Unzen/.test(fest.text) && fest.breite === 48, `Hilfe zu gegenstände.schwert mit Werten und Bild (${fest.breite} px): ` + fest.text.slice(0, 80));
  // Monster: Werte, Kämpfe und eine Figur, die sich dreht (animiertes GIF)
  const mon = await p.evaluate(async () => {
    const e = monaco.editor.getEditors()[0], m = e.getModel(), z = m.getLineCount() + 1;
    e.executeEdits('test', [{ range: new monaco.Range(z - 1, m.getLineMaxColumn(z - 1), z - 1, m.getLineMaxColumn(z - 1)), text: '\n# monster.oger' }]);
    e.focus(); e.setPosition({ lineNumber: z, column: 12 }); e.trigger('test', 'editor.action.showHover', { focus: false });
    let h; for (let i = 0; i < 40; i++) { h = document.querySelector('.monaco-hover:not(.hidden) .monaco-hover-content'); if (/Kämpfen/.test(h?.textContent || '')) break; await new Promise(r => setTimeout(r, 100)); }
    const img = h?.querySelector('img'); for (let i = 0; i < 20 && img && !img.naturalWidth; i++) await new Promise(r => setTimeout(r, 100));
    const r = { text: h?.textContent || 'KEIN HOVER', breite: img?.naturalWidth || 0, gif: /^data:image\/gif/.test(img?.src || '') };
    e.trigger('test', 'editor.action.hideHover', {}); e.trigger('test', 'undo', {}); return r;
  });
  pruefe(/Lebensenergie: 1W20\+30/.test(mon.text) && /Kämpfen/.test(mon.text) && mon.gif && mon.breite === 48, `Hilfe zu monster.oger mit drehender Figur (${mon.breite} px, GIF ${mon.gif}): ` + mon.text.slice(0, 80));
  // namen.json: Zähler über jedem Eintrag, Klick zeigt die Verweise
  await p.click('#ed-dateien button:text-is("namen.json")'); await p.waitForTimeout(1500);
  const zaehler = await p.$$eval('.codelens-decoration', L => L.map(x => x.textContent));
  pruefe(zaehler.some(z => /2 Verweise/.test(z)), 'namen.json: Zähler der Verweise: ' + zaehler.slice(0, 4).join(' | '));
  await bild('verweise_zaehler');
  await p.click('#ed-dateien button:text-is("start.abt")'); await p.waitForTimeout(500);

  { // Prüfung, Gehe zu, Zurück und Vor, Suche, Vorlagen
  // Prüfung ohne Spiel: lief beim Start, die Vorlage ist in Ordnung
  await p.waitForFunction(() => /✓|⚠|✕/.test(document.getElementById('ed-pruefen').textContent), null, { timeout: 60000 }).catch(() => {});
  pruefe(/Prüfen ✓/.test(await p.textContent('#ed-pruefen')), 'Prüfung beim Start: ' + await p.textContent('#ed-pruefen'));
  // Gehe zu (wie Strg+Klick) auf texte.ankunft springt in texte_de.json, Zurück kommt wieder, Vor geht wieder hin
  const wo = () => p.evaluate(() => { const e = monaco.editor.getEditors()[0]; return e.getModel().uri.path.slice(1) + ':' + e.getPosition().lineNumber; });
  await p.evaluate(() => { const e = monaco.editor.getEditors()[0], m = e.getModel(), z = m.getValue().split('\n').findIndex(s => s.includes('texte.ankunft')) + 1; e.setPosition({ lineNumber: z, column: m.getLineContent(z).indexOf('ankunft') + 2 }); e.focus(); });
  const vorher = await wo();
  await p.evaluate(() => monaco.editor.getEditors()[0].trigger('test', 'editor.action.revealDefinition', {})); await p.waitForTimeout(1000);
  const dort = await wo();
  pruefe(/^allgemein\/texte_de\.json:\d+$/.test(dort) && dort !== 'allgemein/texte_de.json:1', `Gehe zu texte.ankunft: ${vorher} → ${dort}`);
  await p.click('#ed-zurueck'); await p.waitForTimeout(500);
  pruefe(await wo() === vorher, 'Zurück: ' + await wo());
  await p.click('#ed-vor'); await p.waitForTimeout(500);
  pruefe(await wo() === dort, 'Vor: ' + await wo());
  await p.click('#ed-zurueck'); await p.waitForTimeout(300);
  // Suche über alle Dateien, Klick auf einen Treffer öffnet die Datei an der Stelle
  await p.fill('#ed-suche', 'witwe'); await p.press('#ed-suche', 'Enter'); await p.waitForTimeout(500);
  const treffer = await p.$$eval('#ed-treffer button', L => L.map(b => b.textContent));
  pruefe(treffer.some(x => x.startsWith('allgemein/namen.json:')) && treffer.some(x => x.startsWith('start.abt:')) && /Treffer in \d+ Dateien/.test(await p.textContent('#ed-liste-titel')), `Suche „witwe“: ${await p.textContent('#ed-liste-titel')}`);
  await bild('suche');
  await p.click('#ed-treffer button:has-text("allgemein/namen.json:")'); await p.waitForTimeout(500);
  pruefe(/^allgemein\/namen\.json:\d+$/.test(await wo()) && await p.evaluate(() => monaco.editor.getEditors()[0].getModel().getValueInRange(monaco.editor.getEditors()[0].getSelection()).toLowerCase() === 'witwe'), 'Treffer öffnet die Stelle: ' + await wo());
  await p.click('#ed-liste-zu');
  await p.click('#ed-zurueck'); await p.waitForTimeout(300);
  pruefe(await wo() === vorher, 'Zurück nach dem Treffer: ' + await wo());
  // nutzung.json: die ZIP hat keine, die Prüfung legt sie an
  pruefe(await p.waitForFunction(() => [...document.querySelectorAll('#ed-dateien button')].some(b => b.textContent === 'nutzung.json'), null, { timeout: 60000 }).then(() => true, () => false), 'nutzung.json von der Prüfung angelegt');
  await p.evaluate(() => { window.__vorher = monaco.editor.getEditors()[0].getModel().getValue(); });
  const zurueckSetzen = () => p.evaluate(() => { const m = monaco.editor.getEditors()[0].getModel(); if (m.getValue() !== window.__vorher) m.setValue(window.__vorher); });
  // Fehler im Skript: die Prüfung meldet ihn ohne Speichern, als Marke und in der Liste
  await p.evaluate(() => { const m = monaco.editor.getEditors()[0].getModel(), z = m.getLineCount() + 1; m.applyEdits([{ range: new monaco.Range(z, 1, z, 1), text: '\nbei zeit_tag\n  ausgabe texte.gibt_es_nicht' }]); });
  await p.click('#ed-pruefen');
  await p.waitForFunction(() => /✕/.test(document.getElementById('ed-pruefen').textContent), null, { timeout: 60000 }).catch(() => {});
  const pMarken = await p.evaluate(() => monaco.editor.getModelMarkers({ owner: 'pruefung' }).map(m => `${m.resource.path.slice(1)}:${m.startLineNumber} ${m.message}`));
  pruefe(pMarken.some(m => /^start\.abt:\d+ .*gibt_es_nicht/.test(m)) && /Fehler/.test(await p.textContent('#ed-liste-titel')), 'Prüfen findet den Fehler: ' + pMarken.join(' | ').slice(0, 120));
  await bild('pruefung');
  await zurueckSetzen();
  await p.click('#ed-pruefen');
  await p.waitForFunction(() => /✓/.test(document.getElementById('ed-pruefen').textContent), null, { timeout: 60000 }).catch(() => {});
  pruefe(/✓/.test(await p.textContent('#ed-pruefen')) && !(await p.evaluate(() => monaco.editor.getModelMarkers({ owner: 'pruefung' }).length)), 'nach dem Zurücknehmen wieder in Ordnung: ' + await p.textContent('#ed-pruefen'));
  await p.click('#ed-liste-zu').catch(() => {});
  // Vorlage (Snippet) am Zeilenanfang
  await p.evaluate(() => { const e = monaco.editor.getEditors()[0], m = e.getModel(), z = m.getLineCount() + 1; m.applyEdits([{ range: new monaco.Range(z, 1, z, 1), text: '\n' }]); e.setPosition({ lineNumber: m.getLineCount(), column: 1 }); e.focus(); });
  await p.keyboard.type('stelle'); await p.keyboard.press('Control+Space');
  await p.waitForSelector('.suggest-widget.visible', { timeout: 5000 }).catch(() => {});
  const vl = await p.$$eval('.suggest-widget.visible .monaco-list-row', L => L.map(r => r.getAttribute('aria-label') || r.textContent));
  pruefe(vl.some(v => /^stelle, (Ausschnitt|Snippet)/i.test(v)), 'Vorlage „stelle“ unter den Vorschlägen: ' + vl.slice(0, 4).join(' | '));
  await p.keyboard.press('Escape');
  await zurueckSetzen();
  }

  // 3. Tippen im Editor erreicht das Spiel nicht, Vorschläge kommen aus kern.js
  await p.evaluate(() => { const e = monaco.editor.getEditors()[0], m = e.getModel(), z = m.getLineCount() + 1; m.applyEdits([{ range: new monaco.Range(z, 1, z, 1), text: '\nbei zeit_tag\n  ' }]); e.setPosition({ lineNumber: m.getLineCount(), column: 3 }); e.focus(); });
  await p.keyboard.type('ausga');
  pruefe(await p.evaluate(() => /ausga$/.test(monaco.editor.getEditors()[0].getModel().getValue().trimEnd())), 'Tippen im Editor kommt an');
  await p.keyboard.press('Control+Space');
  await p.waitForSelector('.suggest-widget.visible', { timeout: 5000 }).catch(() => {});
  const vorschlaege = await p.$$eval('.suggest-widget.visible .monaco-list-row', L => L.map(r => r.getAttribute('aria-label') || r.textContent));
  pruefe(vorschlaege.some(v => /^ausgabe/.test(v)), 'Vorschläge nach "ausga": ' + vorschlaege.slice(0, 3).join(' | '));
  const neben = await p.waitForFunction(() => { const d = document.querySelector('.suggest-details-container .suggest-details'); return d && d.offsetWidth > 0 && d.textContent.trim().length > 10 ? d.textContent.trim().slice(0, 60) : null; }, null, { timeout: 5000 }).then(h => h.jsonValue()).catch(() => null);
  pruefe(neben, 'Hilfe neben den Vorschlägen gleich offen: ' + neben);
  await bild('vorschlaege');
  await p.keyboard.press('Escape');
  pruefe(/●/.test(await p.textContent('#ed-dateien')), 'geänderte Datei ist markiert');

  // 4. Fehler einbauen, speichern: Meldung und Marke an der Zeile, das Spiel läuft weiter
  await p.evaluate(() => { const m = monaco.editor.getEditors()[0].getModel(), z = m.getLineCount(); m.applyEdits([{ range: new monaco.Range(z, 1, z, m.getLineMaxColumn(z)), text: '  unsinn_befehl 1' }]); });
  const fehlerzeile = await p.evaluate(() => monaco.editor.getEditors()[0].getModel().getLineCount());
  await p.keyboard.press(BROWSER === 'webkit' ? 'Meta+s' : 'Control+s');   // WebKit meldet sich als Mac, Monaco nimmt dort Cmd
  await p.waitForFunction(() => /Fehler|Neu geladen/.test(document.getElementById('ed-status').textContent), null, { timeout: 20000 }).catch(() => {});
  const marken = await p.evaluate(() => monaco.editor.getModelMarkers({ owner: 'spiel' }).map(m => `${m.resource.path}:${m.startLineNumber}: ${m.message}`));
  pruefe(/Fehler/.test(await status()) && marken.some(m => m.startsWith(`/start.abt:${fehlerzeile}:`)), `Fehler gemeldet, Marke an Zeile ${fehlerzeile}: ${await status()} | ${marken.join('; ')}`);
  if (HANDY) { await bild('fehler'); await p.click('#ed-zum-spiel'); await p.waitForTimeout(800); }
  await bild('fehler_im_spiel');
  await p.evaluate(t => M._dsa_web_taste(t), ENTER); await p.waitForTimeout(1500);
  if (HANDY) { await p.click('#leiste [data-editor]'); await p.waitForTimeout(500); }

  // 5. richtig machen, speichern: neu geladen
  await p.evaluate(() => { const m = monaco.editor.getEditors()[0].getModel(), z = m.getLineCount(); m.applyEdits([{ range: new monaco.Range(z, 1, z, m.getLineMaxColumn(z)), text: '  ausgabe "Ein neuer Tag im Dorf."' }]); });
  await p.click('#ed-speichern');
  await p.waitForFunction(() => /Neu geladen|Fehler/.test(document.getElementById('ed-status').textContent), null, { timeout: 60000 }).catch(() => {});
  pruefe(/^Neu geladen/.test(await status()), 'nach der Korrektur: ' + await status());
  if (!/^Neu geladen/.test(await status())) console.log(ausgabe.filter(t => /neu|zeile|fehler/i.test(t)).join('\n'));
  pruefe(await p.evaluate(() => monaco.editor.getModelMarkers({ owner: 'spiel' }).length === 0), 'Marke wieder weg');
  pruefe(!/●/.test(await p.textContent('#ed-dateien')), 'keine Datei mehr markiert');
  pruefe(ausgabe.some(t => /^Neu geladen: \/abenteuer\/vorlage/.test(t)), 'Spiel meldet: Neu geladen');
  // Hinweis im Spiel: "NEU GELADEN." in der Ortszeile, nach drei Sekunden wieder der Ortsname
  const ortszeile = async () => { const r = await p.$eval('#canvas', c => { const b = c.getBoundingClientRect(); return { x: b.x, y: b.y + b.height * 140 / 200, width: b.width * 0.55, height: b.height * 12 / 200 }; }); return p.screenshot({ clip: r }); };
  if (HANDY) { await p.click('#ed-zum-spiel'); }
  await p.waitForTimeout(700); const mit = await ortszeile(); await bild('hinweis_im_spiel');
  await p.waitForTimeout(4500); const ohne = await ortszeile(); await bild('hinweis_weg');
  const vorher = await ortszeile(); await p.waitForTimeout(1200);
  pruefe(!mit.equals(ohne) && ohne.equals(await ortszeile()), 'Hinweis in der Ortszeile, danach wieder der Ortsname (Bilder hinweis_*)');
  if (HANDY) { await p.click('#leiste [data-editor]'); await p.waitForTimeout(500); }
  await bild('neu_geladen');

  // Hochladen: Knopf und Ziehen in den Editor. Bild erscheint in der Liste und als Vorschau, das Spiel lädt neu
  const BILD = path.join(ROOT, 'abenteuer', 'muehle', 'bilder', 'pistole_klein.png');
  await p.setInputFiles('#ed-hoch', BILD);
  await p.waitForFunction(() => /hochgeladen/.test(document.getElementById('ed-status').textContent), null, { timeout: 60000 }).catch(() => {});   // sonst gilt noch das „Neu geladen“ von vorhin
  await p.waitForFunction(() => /Neu geladen|Fehler/.test(document.getElementById('ed-status').textContent), null, { timeout: 180000 }).catch(() => {});   // unter Last (test/alles.mjs) dauert das Neuladen
  pruefe(/pistole_klein\.png/.test(await p.textContent('#ed-dateien')) && await p.isVisible('#ed-bild') && /^Neu geladen/.test(await status()), 'Bild per Knopf hochgeladen, Vorschau, neu geladen: ' + await status());
  await bild('bild_hochgeladen');
  await p.evaluate(async () => {
    const dt = new DataTransfer(); dt.items.add(new File(['dsa_script 0.9\n\nbei zeit_tag\n  ausgabe "Aus einer gezogenen Datei."\n'], 'gezogen.abt'));
    const z = document.getElementById('ed-monaco');
    for (const art of ['dragenter', 'dragover']) z.dispatchEvent(new DragEvent(art, { dataTransfer: dt, bubbles: true, cancelable: true }));
    window.ZIEHEN_SICHTBAR = document.getElementById('editor').classList.contains('ziehen');
    z.dispatchEvent(new DragEvent('drop', { dataTransfer: dt, bubbles: true, cancelable: true }));
  });
  await p.waitForFunction(() => /gezogen\.abt/.test(document.getElementById('ed-dateien').textContent), null, { timeout: 30000 }).catch(() => {});
  pruefe(await p.evaluate(() => ZIEHEN_SICHTBAR && monaco.editor.getEditors()[0].getModel()?.uri.path === '/skripte/gezogen.abt' && /gezogenen Datei/.test(monaco.editor.getEditors()[0].getValue())), 'Datei in den Editor gezogen, offen, in skripte/');
  await p.waitForFunction(() => /Neu geladen|Fehler/.test(document.getElementById('ed-status').textContent), null, { timeout: 60000 }).catch(() => {});

  // 6. Bild in der Dateiliste: keins in der Vorlage, darum JSON öffnen
  await p.click('#ed-dateien >> text=dorf.json');
  pruefe(await p.evaluate(() => monaco.editor.getEditors()[0].getModel().getLanguageId() === 'json'), 'dorf.json offen, als JSON');

  // 6b. Neue Datei: JSON kommt in den richtigen Ordner. Löschen
  const antworten = async (text, tun) => { eingabe = text; await tun(); await p.waitForTimeout(800); eingabe = undefined; }, inListe = n => p.$$eval('#ed-dateien button', (L, n) => L.some(b => b.title === n), n);
  await antworten('wegdamit.json', () => p.click('#ed-neu')); pruefe(await inListe('orte/wegdamit.json'), 'Neue Datei: wegdamit.json liegt in orte/');
  await antworten(undefined, () => p.click('#ed-loeschen')); pruefe(!(await inListe('orte/wegdamit.json')) && await inListe('start.abt'), 'Löschen: Datei ist weg, start.abt offen');
  await p.waitForFunction(() => /^Neu geladen/.test(document.getElementById('ed-status').textContent), null, { timeout: 30000 }).catch(() => {});

  // 7. ZIP herunterladen und prüfen
  const [dl] = await Promise.all([p.waitForEvent('download'), p.click('#ed-zip')]);
  const ziel = path.join(BILDER, `editor_${HANDY ? 'handy' : 'pc'}_vorlage.zip`); await dl.saveAs(ziel);
  const inhalt = py(`import zipfile; z=zipfile.ZipFile(r'${ziel.replace(/\\/g, '/')}'); assert z.testzip() is None; print(sorted(z.namelist())); print(z.read('vorlage/start.abt').decode('utf-8').splitlines()[-1])`).toString();
  pruefe(dl.suggestedFilename() === 'vorlage.zip' && /vorlage\/start\.abt/.test(inhalt) && /vorlage\/bilder\/pistole_klein\.png/.test(inhalt) && /vorlage\/skripte\/gezogen\.abt/.test(inhalt) && /vorlage\/orte\/keller\.json/.test(inhalt) && /vorlage\/allgemein\/namen\.json/.test(inhalt) && /Ein neuer Tag im Dorf/.test(inhalt), `ZIP heruntergeladen (${dl.suggestedFilename()}): ${inhalt.trim().replace(/\r?\n/g, ' | ')}`);

  // 8. Spiel läuft noch
  if (HANDY) { await p.click('#ed-zum-spiel'); await p.waitForTimeout(500); pruefe(await p.isVisible('#canvas') && !(await p.isVisible('#editor')), 'Handy: zurück zum Spiel'); }
  const vor = await p.evaluate(() => M._dsa_web_letztes_bild_ms()); await p.waitForTimeout(1500);
  pruefe(await p.evaluate(v => M._dsa_web_letztes_bild_ms() !== v, vor) && !(await p.isVisible('#start')), 'Spiel läuft weiter');
  await bild('ende');

  // 9. Spiel beenden: Editor zu, Ungespeichertes gemerkt und gewählt, ZIP neben der Auswahl, Spiel starten mit diesem Stand
  await p.evaluate(() => { const e = monaco.editor.getEditors()[0], m = monaco.editor.getModel(monaco.Uri.from({ scheme: 'abenteuer', path: '/start.abt' })); e.setModel(m); m.applyEdits([{ range: new monaco.Range(1, 1, 1, 1), text: '# ungespeichert beim Beenden\n' }]); });
  if (HANDY) { await p.click('#leiste [data-editor]'); await p.waitForTimeout(300); }
  await p.click('#ed-hauptmenue'); await p.waitForSelector('#ed-frage[open]', { timeout: 5000 }).catch(() => {});
  pruefe(/start\.abt/.test(await p.textContent('#ed-frage-text').catch(() => '')), 'Hauptmenü: fragt nach Ungespeichertem');
  await bild('hauptmenue_frage');
  await p.click('#ed-frage button[value=abbrechen]'); await p.waitForTimeout(800);
  pruefe(!(await p.isVisible('#ed-frage')) && !(await p.isVisible('#start')) && await p.evaluate(() => monaco.editor.getModels().some(m => /ungespeichert beim Beenden/.test(m.getValue()))), 'Hauptmenü, Abbrechen: Spiel und Editor bleiben');
  await p.click('#ed-hauptmenue'); await p.waitForSelector('#ed-frage[open]', { timeout: 5000 }).catch(() => {});
  await p.click('#ed-frage button[value=speichern]');
  await p.waitForFunction(() => !document.getElementById('start').hidden && /bearbeitet/.test(document.getElementById('abenteuer').selectedOptions[0]?.text), null, { timeout: 15000 }).catch(() => {});
  const nachEnde = await p.evaluate(() => document.getElementById('abenteuer').selectedOptions[0]?.text);
  pruefe(await p.isVisible('#start') && !(await p.isVisible('#editor')) && /Der Keller der Witwe \(bearbeitet/.test(nachEnde) && /gemerkt/.test(await p.textContent('#meldung')) && await p.isEnabled('#los'), 'Beendet: Startseite, Editor zu, bearbeiteter Stand gewählt, Starten frei: ' + nachEnde);
  await bild('beendet');
  const [dl2] = await Promise.all([p.waitForEvent('download'), p.click('#zip-holen')]);
  const ziel2 = path.join(BILDER, `editor_${HANDY ? 'handy' : 'pc'}_beendet.zip`); await dl2.saveAs(ziel2);
  pruefe(/ungespeichert beim Beenden/.test(py(`import zipfile; print(zipfile.ZipFile(r'${ziel2.replace(/\\/g, '/')}').read('vorlage/start.abt').decode('utf-8')[:40])`).toString()), 'ZIP des gemerkten Stands, mit der ungespeicherten Änderung');
  const ohneTipp = await p.evaluate(() => [...document.querySelectorAll(':is(#start, #leiste, #ed-kopf) :is(button, label.knopf, a.knopf)')].filter(k => !k.title).map(k => k.textContent.trim()));
  pruefe(!ohneTipp.length, 'Tooltips an allen Knöpfen' + (ohneTipp.length ? ', fehlen: ' + ohneTipp.join(', ') : ''));
  await p.click('#los');   // lädt die Seite neu und startet dort gleich
  await p.waitForFunction(() => window.monaco && document.querySelector('#ed-monaco .monaco-editor') && /ungespeichert beim Beenden/.test(monaco.editor.getModels().find(m => m.uri.path === '/start.abt')?.getValue() || '') && /pistole_klein\.png/.test(document.getElementById('ed-dateien').textContent), null, { timeout: 120000 }).catch(() => {});   // nach dem Neuladen der Seite: erst Monaco, dann die Dateien
  const neu = await p.evaluate(() => monaco.editor.getModels().find(m => m.uri.path === '/start.abt')?.getValue() || '');
  pruefe(/ungespeichert beim Beenden/.test(neu) && /Ein neuer Tag im Dorf/.test(neu) && /pistole_klein\.png/.test(await p.textContent('#ed-dateien')), 'Spiel starten nach dem Ende: gleich gestartet mit diesem Stand, Änderungen und hochgeladene Dateien da');
  await p.waitForFunction(() => document.getElementById('start').hidden && !document.getElementById('spiel').hidden, null, { timeout: 90000 }).catch(() => {});   // nach dem Neuladen braucht der Start eine Weile, je nach Rechner
  await p.waitForTimeout(1500); await bild('neustart_spiel');
  pruefe(await p.isVisible('#canvas') && !(await p.isVisible('#start')), 'Spiel läuft nach dem Neustart');
  await p.evaluate(async () => { await new Promise((ok, f) => { const r = indexedDB.deleteDatabase('dsa-editor'); r.onsuccess = ok; r.onerror = f; r.onblocked = ok; }); });   // aufräumen
  await b.close();
  pruefe(!fehler.length, 'keine Fehler der Seite' + (fehler.length ? ': ' + fehler.join('\n') : ''));
  console.log(gut ? 'Editor: BESTANDEN' : 'Editor: NICHT BESTANDEN');
  process.exit(gut ? 0 : 1);
})().catch(async e => { console.error(e.message); if (SEITE_OFFEN) console.error('Meldung: ' + await SEITE_OFFEN.textContent('#meldung').catch(() => '?') + '\nEditor: ' + await SEITE_OFFEN.textContent('#ed-status').catch(() => '?') + '\n' + FEHLER_SEITE.join('\n')); process.exit(1); });
