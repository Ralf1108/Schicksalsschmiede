// Startseite der Browser-Fassung: Spieldateien einlesen, im Browser merken, Spiel starten.
'use strict';
const $ = id => document.getElementById(id);
const ORDNER = '/spiel';
const PFLICHT = ['SCHICK.DAT', 'SCHICKM.EXE', 'GAMES.NAM'];
const KANN = { 'DSAGEN.DAT': 'Heldengenerator', 'INTRODAT.VOL': 'Intro' };
const NUTZEN = /^(SCHICK\.DAT|SCHICKM\.EXE|DSAGEN\.DAT|GEN\.EXE|INTRO_E\.OVL|INTRODAT\.(DIR|VOL|SND)|TRACK\d\d\.OGG|.*\.(NVF|CHR|GAM|NAM|CFG|AD))$/;
let M, laeuft = false, BEENDET = false, ABENTEUER = [], AKTIV = null, MIT_EDITOR = false, VERAENDERT = false;

const melde = t => { $('meldung').textContent = t; };
const syncen = laden => new Promise((ok, f) => M.FS.syncfs(laden, e => e ? f(e) : ok()));

function zeigeListe() {
  const da = new Set(M.FS.readdir(ORDNER)), li = [];
  const zeile = (art, text) => { const e = document.createElement('li'); e.className = art; e.textContent = text; li.push(e); };
  for (const n of PFLICHT) zeile(da.has(n) ? 'ok' : 'fehlt', n + (da.has(n) ? '' : ' fehlt'));
  for (const [n, wozu] of Object.entries(KANN)) zeile(da.has(n) ? 'ok' : 'kann', `${n} (${wozu})`);
  const musik = da.has('MUSIC') ? M.FS.readdir(ORDNER + '/MUSIC').length - 2 : 0;
  zeile(musik ? 'ok' : 'kann', `Musik: ${musik} Stücke`);
  $('liste').replaceChildren(...li);
  $('los').disabled = !PFLICHT.every(n => da.has(n));
}

/* Nur ein Tab darf die Spielstände schreiben: Jeder schreibt seinen ganzen Stand, ein zweiter löschte die neuen Stände des ersten.
   Die Sperre gilt bis zum Ende des Spiels, danach erst holt ein anderer Tab den neuesten Stand (syncen(true)) */
let sperreAuf = null;
const BELEGT = 'Das Spiel läuft schon in einem anderen Tab. Zwei zugleich würden sich die Spielstände überschreiben. Beende es dort oder schließ den Tab.';
async function sperren() {
  if (sperreAuf) return true;
  if (!navigator.locks) return true;   // sehr alter Browser: wie früher ohne Schutz
  const da = await new Promise(ok => { navigator.locks.request('dsa-spielstaende', { ifAvailable: true }, l => { if (!l) { ok(false); return; } return new Promise(auf => { sperreAuf = auf; ok(true); }); }).catch(() => ok(true)); });
  if (da) try { await syncen(true); } catch (e) { entsperren(); throw e; }
  return da;
}
function entsperren() { sperreAuf?.(); sperreAuf = null; }

// Ganzer Ordner gewählt: nur die Ebene mit SCHICK.DAT und die Musik. SPIELSTAND/… und TEMP/ enthalten gleichnamige Dateien anderer Abenteuer
function ausSpielordner(dateien) {
  const L = [...dateien], weg = d => d.webkitRelativePath || '', start = L.filter(d => /(^|\/)SCHICK\.DAT$/i.test(weg(d))).sort((a, b) => weg(a).length - weg(b).length)[0];
  if (!start) return L.filter(d => weg(d).split('/').length <= 2 || /^TRACK\d\d\.OGG$/i.test(d.name));
  const vor = weg(start).slice(0, -start.name.length);
  return L.filter(d => weg(d).startsWith(vor) && (!weg(d).slice(vor.length).includes('/') || /^TRACK\d\d\.OGG$/i.test(d.name)));
}
const gleich = (a, b) => a.length === b.length && a.every((x, i) => x === b[i]);

// ZIP-Dateien unter den gewählten auspacken, nur was das Spiel braucht
async function auspacken(dateien) {
  const R = [];
  for (const d of dateien) {
    if (!/\.zip$/i.test(d.name)) { R.push(d); continue; }
    melde(`Entpacke ${d.name} …`);
    for (const { name, daten } of await Zip.lesen(await d.arrayBuffer(), n => NUTZEN.test(n.split('/').pop().toUpperCase()))) R.push({ name: name.split('/').pop(), webkitRelativePath: name, arrayBuffer: async () => daten });
  }
  return R;
}

async function einlesen(dateien) {
  if (!await sperren()) { melde(BELEGT); return; }
  try { await einlesenGesperrt(ausSpielordner(await auspacken(dateien))); } finally { entsperren(); }
}
async function einlesenGesperrt(dateien) {
  let n = 0, behalten = 0;
  const STAND = /^(GAMES\.NAM|.*\.(GAM|CHR))$/, da = new Set(M.FS.readdir(ORDNER)), anders = new Set();   // Spielstände im Browser nicht ungefragt überschreiben
  for (const d of dateien) { const name = d.name.toUpperCase(); if (STAND.test(name) && da.has(name) && !gleich(new Uint8Array(await d.arrayBuffer()), M.FS.readFile(`${ORDNER}/${name}`))) anders.add(name); }
  const ersetzen = !anders.size || confirm(`Im Browser liegen schon andere Spielstände oder Helden mit diesen Namen: ${[...anders].slice(0, 12).join(', ')}${anders.size > 12 ? ' …' : ''}.\n\nOK: durch die gewählten Dateien ersetzen.\nAbbrechen: die im Browser behalten, nur die übrigen Dateien übernehmen.`);
  for (const d of dateien) {
    const name = d.name.toUpperCase();
    if (!NUTZEN.test(name)) continue;
    if (!ersetzen && anders.has(name)) { behalten++; continue; }
    melde(`Lese ${d.name} …`);
    const inhalt = new Uint8Array(await d.arrayBuffer());
    let ziel = `${ORDNER}/${name}`;
    const t = name.match(/^TRACK(\d\d)\.OGG$/);
    if (t) { M.FS.mkdirTree(ORDNER + '/MUSIC'); ziel = `${ORDNER}/MUSIC/Track${t[1]}.OGG`; }
    M.FS.writeFile(ziel, inhalt); n++;
  }
  await syncen(false);
  zeigeListe();
  melde(n || behalten ? `${n} Dateien übernommen.${behalten ? ` ${behalten} Spielstände und Helden im Browser behalten.` : ''}` : 'Keine passenden Dateien gefunden.');
}

function groesse() {
  const b = $('buehne').getBoundingClientRect(), f = Math.min(b.width / 4, b.height / 3);
  const w = Math.max(160, Math.floor(f * 4)), h = Math.max(120, Math.floor(f * 3)), c = $('canvas');
  c.style.setProperty('width', w + 'px', 'important'); c.style.setProperty('height', h + 'px', 'important');
}

const gewaehlt = () => ABENTEUER[$('abenteuer').selectedIndex];
const SPRACHEN = { de: 'Deutsch', en: 'English', fr: 'Français', it: 'Italiano', es: 'Español', nl: 'Nederlands', pl: 'Polski', cs: 'Čeština' };
const sprachenVon = a => [...new Set(['de', ...(a?.dateien || []).map(n => /^allgemein\/texte_([a-z]{2,7})\.json$/.exec(n)?.[1]).filter(Boolean)])];
function abenteuerZeigen() {
  const a = gewaehlt(); $('hinweis').hidden = !a?.eigen; $('introzeile').hidden = !!a?.eigen;
  const L = sprachenVon(a), vorher = localStorage.getItem('dsa-sprache-' + (a?.ordner || '')) || $('sprache').value;   // je Abenteuer gemerkt
  $('sprache').replaceChildren(...L.map(s => new Option(SPRACHEN[s] || s.toUpperCase(), s))); $('sprache').value = L.includes(vorher) ? vorher : 'de';
  $('sprachzeile').hidden = L.length < 2;
  $('gemerkt').hidden = !a?.gemerkt; if (a?.gemerkt) $('gemerkt-text').textContent = a.ungesichert ? 'Dieser Stand ist nicht gespeichert und verschwindet mit der Seite. Lade ihn als ZIP herunter.' : `Bearbeiteter Stand vom ${new Date(a.gemerkt).toLocaleString('de-DE')}, ${a.zip.length} Dateien. Er bleibt in diesem Browser, bis du ihn verwirfst.`;
}

/* --- bearbeiteter Stand im Browser (IndexedDB): nach jedem Speichern im Editor, für den Neustart mit diesem Stand --- */
const lager = art => new Promise((ok, f) => { const r = indexedDB.open('dsa-editor', 1); r.onupgradeneeded = () => r.result.createObjectStore('stand'); r.onerror = () => f(r.error); r.onsuccess = () => { const t = r.result.transaction('stand', art); t.onerror = () => f(t.error); ok(t.objectStore('stand')); }; });
const anfrage = r => new Promise((ok, f) => { r.onsuccess = () => ok(r.result); r.onerror = () => f(r.error); });
// Je bearbeitetem Abenteuer ein Eintrag „stand:…“, der älteste zuerst. „zuletzt“ ist der einzige Platz bis 24.12.2026
const standLesen = async () => { const o = await lager('readonly'), [K, W] = await Promise.all([anfrage(o.getAllKeys()), anfrage(o.getAll())]); return W.map((w, i) => ({ ...w, schluessel: K[i] })).filter(w => /^(stand:|zuletzt$)/.test(w.schluessel)).sort((a, b) => a.zeit - b.zeit); };
const standVerwerfen = async a => anfrage((await lager('readwrite')).delete(a.schluessel));
// Titel und Grundlage stehen in start.abt und können sich beim Bearbeiten geändert haben
const ausStart = text => ({ titel: /^abenteuer "(.+)"/m.exec(text)?.[1], ergaenzt: /^erg(?:ä|ae)nzt "(.+)"/m.exec(text)?.[1] || null });
const standJetzt = a => {
  const dateien = abenteuerDateien('/abenteuer/' + a.ordner), start = dateien.find(d => d.name === 'start.abt'), s = ausStart(new TextDecoder().decode(start?.daten));
  return { ordner: a.ordner, titel: s.titel || a.grundtitel || a.titel, ergaenzt: s.ergaenzt, eigen: !!s.titel, zeit: Date.now(), dateien };
};
async function standMerken(a) {
  a.schluessel ||= `stand:${a.ordner}:${Date.now()}-${Math.random().toString(36).slice(2, 8)}`;   // wer von vorn beginnt, bekommt einen eigenen Stand und überschreibt keinen alten
  const o = await lager('readwrite'), t = o.transaction;   // erst nach dem Abschluss liegt es wirklich da, ein voller Speicher meldet sich oft erst dann
  await new Promise((ok, f) => { t.oncomplete = ok; t.onabort = t.onerror = () => f(t.error || new Error('abgebrochen')); try { o.put(standJetzt(a), a.schluessel); } catch (e) { f(e); } });
}
function standAufnehmen(s) {
  ABENTEUER = ABENTEUER.filter(x => !(x.gemerkt && x.schluessel === s.schluessel));   // das Original vom Server bleibt
  ABENTEUER.push({ ordner: s.ordner, grundtitel: s.titel, titel: `${s.titel} (bearbeitet, ${new Date(s.zeit).toLocaleString('de-DE', { dateStyle: 'short', timeStyle: 'short' })})`, eigen: s.eigen, ergaenzt: s.ergaenzt, dateien: s.dateien.map(d => d.name), zip: s.dateien, gemerkt: s.zeit, schluessel: s.schluessel, ungesichert: s.ungesichert });
  $('abenteuer').replaceChildren(...ABENTEUER.map(x => new Option(x.titel)));
  $('abenteuer').selectedIndex = ABENTEUER.length - 1; $('mit-editor').checked = true; abenteuerZeigen();
}

// Skripte und Dateien des Abenteuers in den Speicher legen, nicht zu den Spieldateien
async function abenteuerLaden(a) {
  const ziel = '/abenteuer/' + a.ordner;
  if (a.ergaenzt) { const b = ABENTEUER.find(x => x.ordner === a.ergaenzt); if (!b) throw new Error(`Abenteuer ${a.ergaenzt} fehlt`); await abenteuerLaden(b); }
  M.FS.mkdirTree(ziel);
  if (a.zip) {   // vom Spieler gewählte ZIP-Datei, schon gelesen
    for (const { name, daten } of a.zip) { if (name.includes('/')) M.FS.mkdirTree(`${ziel}/${name.slice(0, name.lastIndexOf('/'))}`); M.FS.writeFile(`${ziel}/${name}`, daten); }
    return ['--abenteuer', ziel];
  }
  await Promise.all(a.dateien.map(async n => {
    const r = await fetch(`abenteuer/${a.ordner}/${n}`);
    if (!r.ok) throw new Error(`${n} fehlt auf dem Server (${r.status})`);
    if (n.includes('/')) M.FS.mkdirTree(`${ziel}/${n.slice(0, n.lastIndexOf('/'))}`);   // Bildersatz einer Stadt
    M.FS.writeFile(`${ziel}/${n}`, new Uint8Array(await r.arrayBuffer()));
  }));
  return ['--abenteuer', ziel];
}

async function starten() {
  if (laeuft) return;
  laeuft = true;
  try { if (!await sperren()) { laeuft = false; melde(BELEGT); return; } }
  catch (e) { laeuft = false; melde(`Der Browser gibt die gespeicherten Dateien gerade nicht her (${e?.message || e}). Versuch es noch einmal oder lade die Seite neu.`); return; }
  const a = gewaehlt(); let wahl = []; AKTIV = a;
  try { if (a) { melde('Lade Abenteuer …'); wahl = await abenteuerLaden(a); melde(''); } } catch (e) { laeuft = false; entsperren(); melde('Fehler: ' + e.message); return; }
  navigator.storage?.persist?.().catch(() => {});   // Spielstände nicht löschen, wenn der Platz knapp wird
  $('start').hidden = true; $('spiel').hidden = false;
  if (a && $('mit-editor').checked) editorStarten(a);
  groesse(); addEventListener('resize', groesse);
  $('canvas').focus();
  // Spielstaende regelmaessig in den Browserspeicher schreiben
  let schreibt = false;
  const sichern = async () => {
    if (schreibt || BEENDET) return;
    schreibt = true;
    try { await syncen(false); $('warnung').hidden = true; } catch (e) { console.warn('Sichern', e); $('warnung').hidden = false; } finally { schreibt = false; }
  };
  M.sichern = sichern;
  setInterval(sichern, 5000);
  document.addEventListener('visibilitychange', sichern);
  if (!$('sprachzeile').hidden) { M.ccall('dsa_web_sprache', null, ['string'], [$('sprache').value]); localStorage.setItem('dsa-sprache-' + (a?.ordner || ''), $('sprache').value); }
  Extras.starten(a);
  try { M.callMain(['--gamedir', ORDNER, ...wahl, '--music=cd', $('intro').checked && !a?.eigen ? '--intro' : '--kein-intro']); groesse(); }
  catch (e) { if (e?.name !== 'ExitStatus') throw e; }
}

/* --- eigenes Abenteuer als ZIP: lesen, in die Liste aufnehmen; mit dem Editor wieder herunterladen --- */
async function zipWaehlen(datei) {
  let L = (await Zip.lesen(await datei.arrayBuffer())).filter(d => !/(^|\/)(__MACOSX|\.)/.test(d.name));
  const start = L.filter(d => /(^|\/)start\.abt$/.test(d.name)).sort((x, y) => x.name.length - y.name.length)[0];
  if (!start) throw new Error('In der ZIP-Datei liegt keine start.abt.');
  const vor = start.name.slice(0, -'start.abt'.length);   // Ordner in der ZIP-Datei, in dem start.abt liegt
  L = L.filter(d => d.name.startsWith(vor) && d.name.length > vor.length).map(d => ({ name: d.name.slice(vor.length), daten: d.daten }));
  L = L.filter(d => d.name.split('/').length <= 4 && !/^quelle\//.test(d.name));   // wie beim Bauen: drei Ebenen Unterordner (bilder/gebaeude/muehle/), quelle/ nur zum Bauen
  const text = new TextDecoder().decode(start.daten);
  const ordner = ((vor.split('/').filter(Boolean).pop() || datei.name.replace(/\.zip$/i, '')).toLowerCase().replace(/ä/g, 'ae').replace(/ö/g, 'oe').replace(/ü/g, 'ue').replace(/ß/g, 'ss').replace(/[^a-z0-9_-]+/g, '_')) || 'eigenes';
  const { titel, ergaenzt } = ausStart(text);
  const a = { ordner, grundtitel: titel || ordner, titel: `${titel || ordner} (aus ${datei.name})`, eigen: !!titel, ergaenzt, dateien: L.map(d => d.name), zip: L };
  ABENTEUER = ABENTEUER.filter(x => !(x.zip && !x.gemerkt && x.ordner === ordner)); ABENTEUER.push(a);
  $('abenteuer').replaceChildren(...ABENTEUER.map(x => new Option(x.titel)));
  $('abenteuer').selectedIndex = ABENTEUER.length - 1; abenteuerZeigen();
  melde(`${datei.name}: ${L.length} Dateien, Ordner ${ordner}.`);
}

function abenteuerDateien(p, vor = '') {
  const R = [];
  for (const n of M.FS.readdir(p)) {
    if (n === '.' || n === '..') continue;
    const q = `${p}/${n}`;
    if (M.FS.isDir(M.FS.stat(q).mode)) R.push(...abenteuerDateien(q, vor + n + '/')); else R.push({ name: vor + n, daten: M.FS.readFile(q) });
  }
  return R;
}
function herunterladen(name, daten, art) {
  const url = URL.createObjectURL(new Blob([daten], { type: art })), l = document.createElement('a');
  l.href = url; l.download = name; document.body.append(l); l.click(); l.remove();
  setTimeout(() => URL.revokeObjectURL(url), 10000);
}
function zipHerunterladen(a) {
  const daten = Zip.schreiben(abenteuerDateien('/abenteuer/' + a.ordner).map(d => ({ name: `${a.ordner}/${d.name}`, daten: d.daten })));
  herunterladen(a.ordner + '.zip', daten, 'application/zip');
}

// Spiel beendet oder abgestürzt: Editor zu, Ungespeichertes merken, Startseite mit ZIP und Neustart
async function spielZu() {
  BEENDET = true; $('spiel').hidden = true; $('start').hidden = false;
  if (MIT_EDITOR && AKTIV) {
    try { if (Editor.allesSchreiben().length) VERAENDERT = true; if (VERAENDERT) { await standMerken(AKTIV); NICHT_GEMERKT = false; standAufnehmen((await standLesen()).find(s => s.schluessel === AKTIV.schluessel)); } }
    catch (e) { console.warn('Stand nicht gemerkt', e); NICHT_GEMERKT = true; standAufnehmen({ ...standJetzt(AKTIV), schluessel: AKTIV.schluessel, ungesichert: true }); }
    document.body.classList.remove('mit-editor', 'editor-zu'); $('editor').hidden = true;
  }
  Extras.beenden(); scrollTo(0, 0);
}
const SCHMAL = '(max-width: 760px), (max-height: 500px)';   // Handy hoch oder quer: Editor über dem Spiel, wie in index.html
let NICHT_GEMERKT = false;
const geaendertText = () => !MIT_EDITOR || !VERAENDERT ? '' : NICHT_GEMERKT ? '\nDeine Änderungen ließen sich nicht im Browser speichern, vielleicht ist sein Speicher voll. Lade sie jetzt als ZIP herunter, sonst sind sie weg, sobald du die Seite schließt.' : ' Deine Änderungen sind gemerkt und oben als „bearbeitet“ ausgewählt.';

// Nach dem Ende läuft das Spiel in dieser Seite nicht wieder an: Wahl merken, Seite neu laden, dort gleich starten
async function neustartVorbereiten() {
  const a = gewaehlt();
  const n = { titel: a?.titel, gemerkt: a?.gemerkt && !a.ungesichert ? a.schluessel : null, zip: a?.zip && (!a.gemerkt || a.ungesichert) ? a : null, editor: $('mit-editor').checked, intro: $('intro').checked, sprache: $('sprache').value };
  await anfrage((await lager('readwrite')).put(n, 'neustart'));
  location.reload();
}
async function neustartHolen() {
  const n = await anfrage((await lager('readwrite')).get('neustart')).catch(() => null);
  if (!n) return false;
  await anfrage((await lager('readwrite')).delete('neustart'));
  if (n.zip) { ABENTEUER = ABENTEUER.filter(x => !(x.zip && !x.gemerkt && x.ordner === n.zip.ordner)); ABENTEUER.push(n.zip); $('abenteuer').replaceChildren(...ABENTEUER.map(x => new Option(x.titel))); }
  const i = ABENTEUER.findIndex(x => n.gemerkt ? x.schluessel === n.gemerkt : x.titel === n.titel);
  if (i >= 0) $('abenteuer').selectedIndex = i;
  $('mit-editor').checked = n.editor; $('intro').checked = n.intro; abenteuerZeigen(); if (n.sprache && [...$('sprache').options].some(o => o.value === n.sprache)) $('sprache').value = n.sprache;
  return !$('los').disabled;
}

// ZIP des gewählten Abenteuers: bearbeiteter oder gewählter Stand aus dem Speicher, sonst vom Server
async function zipAusListe(a) {
  let L = a.zip;
  if (!L) L = await Promise.all(a.dateien.map(async n => { const r = await fetch(`abenteuer/${a.ordner}/${n}`); if (!r.ok) throw new Error(`${n} fehlt auf dem Server (${r.status})`); return { name: n, daten: new Uint8Array(await r.arrayBuffer()) }; }));
  const daten = Zip.schreiben(L.map(d => ({ name: `${a.ordner}/${d.name}`, daten: d.daten })));
  herunterladen(a.ordner + '.zip', daten, 'application/zip');
}

function editorStarten(a) {
  MIT_EDITOR = true;
  M._dsa_web_tasten_am_bild();   // Tasten nur am Spielbild, sonst liest das Spiel mit, was im Editor getippt wird
  $('canvas').addEventListener('pointerdown', () => $('canvas').focus());
  document.body.classList.add('mit-editor', 'editor-zu'); $('editor').hidden = false;
  if (!matchMedia(SCHMAL).matches) document.body.classList.remove('editor-zu');
  const umschalten = zu => { document.body.classList.toggle('editor-zu', zu); requestAnimationFrame(groesse); if (zu) $('canvas').focus(); else window.monaco?.editor.getEditors()[0]?.focus(); };
  document.querySelector('#leiste [data-editor]').hidden = false;
  document.querySelector('#leiste [data-editor]').addEventListener('click', () => umschalten(false));
  $('ed-zum-spiel').addEventListener('click', () => umschalten(true));
  Editor.starten({ M, ordner: '/abenteuer/' + a.ordner, spieldaten: ORDNER + '/SCHICK.DAT', titel: a.titel, herunterladen: () => zipHerunterladen(a), veraendert: () => { VERAENDERT = true; standMerken(a).then(() => $('ed-warnung').hidden = true, e => { console.warn('Stand nicht gemerkt', e); $('ed-warnung').hidden = false; }); } })
    .catch(e => { $('ed-status').textContent = 'Editor geht nicht: ' + e.message; $('ed-status').className = 'schlecht'; });
}

(async () => {
  try {
    const FEHLER = []; let ABSTURZ = '';
    addEventListener('error', e => { if (e.error instanceof WebAssembly.RuntimeError) ABSTURZ = e.error.message; });   // Emscripten meldet das sonst als gewöhnliches Ende
    M = await Schick({ canvas: $('canvas'), preRun: [m => { m.ENV.DSA_FENSTER = '3'; }], print: t => { console.log(t); Editor.ausgabe(t); }, printErr: t => { FEHLER.push(t); console.warn(t); Editor.ausgabe(t); },
      onExit: async c => { let gesichert = true; try { await syncen(false); } catch (e) { console.warn('Sichern', e); gesichert = false; } await spielZu(); entsperren(); melde((ABSTURZ ? `Das Spiel ist abgestürzt: ${ABSTURZ}` : c ? `Das Spiel wurde mit Fehler beendet (${c}).\n${FEHLER.slice(-3).join('\n')}` : 'Das Spiel wurde beendet.') + (gesichert ? '' : '\nDie Spielstände ließen sich nicht im Browser sichern. Ist sein Speicher voll?') + geaendertText()); },
      onAbort: async g => { await spielZu(); entsperren(); melde('Das Spiel ist abgestürzt: ' + g + geaendertText()); } });
    M.IDBFS.quit = () => {};   // schließt sonst beim Spielende den Browserspeicher, auch mitten im Sichern
    M.FS.mkdir(ORDNER); M.FS.mount(M.IDBFS, {}, ORDNER);
    await syncen(true);
    ABENTEUER = await (await fetch('abenteuer/liste.json')).json();
    $('abenteuer').replaceChildren(...ABENTEUER.map(a => new Option(a.titel)));
    for (const s of await standLesen().catch(() => [])) standAufnehmen(s);   // der neueste kommt zuletzt und ist gewählt
    abenteuerZeigen(); zeigeListe(); melde('');
    window.M = M; bereit();   // erst jetzt: vorher würde die Liste eine schon gewählte ZIP wieder verdrängen (langsamer Server)
    if (await neustartHolen()) starten();
  } catch (e) { melde('Fehler: ' + e); }
})();

let bereit; const BEREIT = new Promise(r => bereit = r);
for (const id of ['ordner', 'dateien']) $(id).addEventListener('change', e => { const f = [...e.target.files]; e.target.value = ''; BEREIT.then(() => einlesen(f)).catch(x => melde('Fehler: ' + x)); });
$('los').addEventListener('click', () => BEENDET ? neustartVorbereiten().catch(f => melde('Fehler: ' + f)) : starten());
$('zip-holen').addEventListener('click', () => { const a = gewaehlt(); if (a) zipAusListe(a).catch(f => melde('Fehler: ' + f.message)); });
$('zipwahl').addEventListener('change', e => { const z = e.target.files[0]; if (z) BEREIT.then(() => zipWaehlen(z)).catch(f => melde('Fehler: ' + f.message)); e.target.value = ''; });
$('abenteuer').addEventListener('change', abenteuerZeigen);
$('gemerkt-weg').addEventListener('click', async () => {
  if (!confirm('Den bearbeiteten Stand verwerfen? Vorher als ZIP herunterladen, wenn du ihn behalten willst.')) return;
  const a = gewaehlt(); if (!a.ungesichert) await standVerwerfen(a); ABENTEUER = ABENTEUER.filter(x => x !== a);
  $('abenteuer').replaceChildren(...ABENTEUER.map(x => new Option(x.titel))); abenteuerZeigen(); melde('Verworfen.');
});
$('weg').addEventListener('click', async () => {
  if (!confirm('Alle Spieldateien und Spielstände in diesem Browser löschen?')) return;
  const leeren = p => { for (const n of M.FS.readdir(p)) { if (n === '.' || n === '..') continue; const q = p + '/' + n; if (M.FS.isDir(M.FS.stat(q).mode)) { leeren(q); M.FS.rmdir(q); } else M.FS.unlink(q); } };
  if (!await sperren()) { melde(BELEGT); return; }
  try { leeren(ORDNER); await syncen(false); zeigeListe(); melde('Gelöscht.'); } finally { entsperren(); }
});
$('canvas').addEventListener('contextmenu', e => e.preventDefault());
$('leiste').addEventListener('pointerdown', e => {
  const b = e.target.closest('button'); if (!b) return;
  if (b.id) return;   // Mehr, Probenlog, Vollbild: extras.js
  e.preventDefault();
  if ('editor' in b.dataset || 'ende' in b.dataset) return;
  if ('rechts' in b.dataset) M._dsa_web_rechtsklick(); else M._dsa_web_taste(Number(b.dataset.taste));
  $('canvas').focus();
});
document.querySelector('#leiste [data-ende]').addEventListener('click', () => { if (confirm('Das Spiel beenden? Was du nicht gespeichert hast, geht verloren.')) M._dsa_web_beenden(); });
