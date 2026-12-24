// Editor neben dem Spiel: Dateien des Abenteuers im Speicher des Spiels bearbeiten, speichern, neu laden lassen.
// Monaco (monaco/vs, MIT) für das Bearbeiten, DSAKern (kern.js der Erweiterung für VS Code) für Vorschläge und Hilfe.
'use strict';
const Editor = (() => {
  const $ = id => document.getElementById(id);
  const TEXT = /\.(abt|json|txt|md)$/i, BILD = /\.png$/i;
  let M, ordner, optionen, ed, L, info, monaco, offen = null, warten = false, SNIPPETS = [];
  const modelle = new Map();   // Name relativ zum Ordner -> {model, gespeichert}

  const status = (t, art = '') => { const s = $('ed-status'); s.textContent = t; s.className = art; };
  const pfad = n => `${ordner}/${n}`;
  const uri = n => monaco.Uri.from({ scheme: 'abenteuer', path: '/' + n });
  const nameVon = u => u.path.slice(1);

  function dateien(unter = '') {   // alle Dateien, drei Ebenen Unterordner wie beim Spiel (bilder/gebaeude/muehle/)
    const R = [];
    for (const n of M.FS.readdir(pfad(unter)).filter(n => n !== '.' && n !== '..').sort((a, b) => (b === 'start.abt') - (a === 'start.abt') || a.localeCompare(b))) {
      const rel = unter ? `${unter}/${n}` : n;
      if (M.FS.isDir(M.FS.stat(pfad(rel)).mode)) { if (rel.split('/').length <= 3 && rel !== 'quelle') R.push(...dateien(rel)); } else R.push(rel);
    }
    return R;
  }

  function sprache(n) { return n.endsWith('.abt') ? 'dsa' : n.endsWith('.json') ? 'json' : 'plaintext'; }
  function modell(n) {
    let e = modelle.get(n);
    if (!e) {
      const t = new TextDecoder().decode(M.FS.readFile(pfad(n)));
      e = { model: monaco.editor.createModel(t, sprache(n), uri(n)), gespeichert: 0 };
      e.gespeichert = e.model.getAlternativeVersionId();
      e.model.onDidChangeContent(() => { liste(); if (/\.(abt|json)$/.test(n)) infoNeu(); });
      modelle.set(n, e);
    }
    return e;
  }
  const geaendert = n => { const e = modelle.get(n); return e && e.model.getAlternativeVersionId() !== e.gespeichert; };

  // Dateiliste als Baum: oben start.abt, dann skripte/, orte/, allgemein/ und die übrigen Ordner zum Auf- und Zuklappen
  const zu = new Set();   // zugeklappte Ordner, Pfad relativ zum Abenteuer
  function liste() {
    const ul = $('ed-dateien'); ul.replaceChildren();
    const baum = { ordner: new Map(), dateien: [] };
    for (const n of dateien()) { let k = baum; const t = n.split('/'); for (const u of t.slice(0, -1)) { if (!k.ordner.has(u)) k.ordner.set(u, { ordner: new Map(), dateien: [] }); k = k.ordner.get(u); } k.dateien.push(n); }
    if (offen) for (let u = offen; u.includes('/'); ) { u = u.slice(0, u.lastIndexOf('/')); zu.delete(u); }   // die offene Datei bleibt sichtbar
    const zeile = (text, tiefe, titel, klick, art) => {
      const li = document.createElement('li'), b = document.createElement('button');
      b.textContent = text; b.title = titel; b.className = art; b.style.paddingLeft = `${0.5 + tiefe * 0.9}rem`; b.onclick = klick; li.append(b); ul.append(li); return b;
    };
    const RANG = { skripte: -1, orte: 0, allgemein: 1, andere: 2, meta: 4 };
    const zeigeBaum = (k, tiefe, vor) => {
      for (const n of k.dateien) zeile(n.slice(vor.length) + (geaendert(n) ? ' ●' : ''), tiefe, n, () => zeigen(n), (n === offen ? 'offen ' : '') + (TEXT.test(n) || BILD.test(n) ? '' : 'fremd'));
      for (const [u, kind] of [...k.ordner].sort(([a], [b]) => (RANG[a] ?? 3) - (RANG[b] ?? 3) || a.localeCompare(b))) {
        const p = vor + u, auf = !zu.has(p);
        const b = zeile(`${auf ? '▾' : '▸'} ${u}/`, tiefe, `${p}/: ${auf ? 'zuklappen' : 'aufklappen'}`, () => { if (auf) zu.add(p); else zu.delete(p); liste(); }, 'ordner');
        b.setAttribute('aria-expanded', String(auf));
        if (auf) zeigeBaum(kind, tiefe + 1, p + '/');
      }
    };
    zeigeBaum(baum, 0, '');
  }

  function zeigen(n) {
    if (!springen && n !== offen) merke(wo);
    if (offen && modelle.has(offen) && ed.getModel() === modelle.get(offen).model) modelle.get(offen).ansicht = ed.saveViewState();
    offen = n;
    if (BILD.test(n)) {
      const url = URL.createObjectURL(new Blob([M.FS.readFile(pfad(n))], { type: 'image/png' }));
      const img = $('ed-bild'); img.style.width = '';
      img.onload = () => {   // kleine Bilder in ganzen Schritten vergrößern, Pixel bleiben scharf
        URL.revokeObjectURL(url);
        const r = $('ed-bildrahmen').getBoundingClientRect(), k = Math.max(1, Math.min(8, Math.floor(Math.min(r.width / img.naturalWidth, r.height / img.naturalHeight))));
        img.style.width = img.naturalWidth * k + 'px'; img.title = `${n}: ${img.naturalWidth} × ${img.naturalHeight}` + (k > 1 ? `, ${k}-fach gezeigt` : '');
      };
      img.src = url;
      $('ed-bildrahmen').hidden = false; $('ed-monaco').hidden = true;   // vor onload, sonst hat der Rahmen keine Größe
    } else if (TEXT.test(n)) {
      $('ed-bildrahmen').hidden = true; $('ed-monaco').hidden = false;
      const e = modell(n); if (ed.getModel() !== e.model) { ed.setModel(e.model); if (e.ansicht) ed.restoreViewState(e.ansicht); } ed.layout(); ed.focus();
    } else status(`${n} lässt sich hier nicht bearbeiten.`);
    liste(); wo = stelle();
  }

  /* --- Vor und zurück: wie in VS Code zählen Dateiwechsel und Sprünge ab 10 Zeilen --- */
  let wo = null, springen = false; const ZURUECK = [], VOR = [];
  const stelle = () => offen && { datei: offen, zeile: TEXT.test(offen) && ed.getModel() ? ed.getPosition().lineNumber : 1, spalte: TEXT.test(offen) && ed.getModel() ? ed.getPosition().column : 1 };
  const knoepfe = () => { $('ed-zurueck').disabled = !ZURUECK.length; $('ed-vor').disabled = !VOR.length; };
  function merke(s) {
    if (!s) return; const l = ZURUECK[ZURUECK.length - 1];
    if (!(l && l.datei === s.datei && l.zeile === s.zeile)) { ZURUECK.push(s); if (ZURUECK.length > 100) ZURUECK.shift(); }
    VOR.length = 0; knoepfe();
  }
  function hin(s, auswahl) {   // springen ohne selbst etwas zu merken
    springen = true;
    try {
      if (!dateien().includes(s.datei)) return;
      zeigen(s.datei);
      if (TEXT.test(s.datei)) { if (auswahl) ed.setSelection(auswahl); else ed.setPosition({ lineNumber: s.zeile, column: s.spalte || 1 }); ed.revealRangeInCenterIfOutsideViewport(ed.getSelection()); ed.focus(); }
    } finally { springen = false; wo = stelle(); }
  }
  function oeffnen(n, auswahl) { merke(wo); hin({ datei: n, zeile: auswahl?.startLineNumber || 1 }, auswahl); }   // Gehe zu, Treffer, Meldungen
  function zurueck() { const s = ZURUECK.pop(); if (!s) return; if (wo) VOR.push(wo); hin(s); knoepfe(); }
  function vor() { const s = VOR.pop(); if (!s) return; if (wo) ZURUECK.push(wo); hin(s); knoepfe(); }

  /* --- Liste unter dem Editor: Suchtreffer und Meldungen der Prüfung --- */
  function listeZeigen(titel, eintraege) {   // eintraege: [{datei, zeile, auswahl, teile: [[text, klasse]]}]
    $('ed-liste-titel').textContent = titel; const ul = $('ed-treffer'); ul.replaceChildren();
    for (const e of eintraege) {
      const li = document.createElement('li'), b = document.createElement('button');
      for (const [s, k] of e.teile) { const x = document.createElement(k === 'treffer' ? 'mark' : 'span'); x.textContent = s; if (k && k !== 'treffer') x.className = k; b.append(x); }
      b.title = e.datei + (e.zeile ? ', Zeile ' + e.zeile : ''); b.onclick = () => { oeffnen(e.datei, e.auswahl || { startLineNumber: e.zeile, endLineNumber: e.zeile, startColumn: 1, endColumn: 1 }); };
      li.append(b); ul.append(li);
    }
    $('ed-liste').hidden = false; ed?.layout();
  }
  const text = n => modelle.has(n) ? modelle.get(n).model.getValue() : new TextDecoder().decode(M.FS.readFile(pfad(n)));
  function suchen(was) {
    was = was.trim(); if (!was) { $('ed-liste').hidden = true; return; }
    const R = [], klein = was.toLowerCase(); let n = 0;
    for (const d of dateien().filter(d => TEXT.test(d))) {
      text(d).split(/\r?\n/).forEach((z, i) => {
        let p = z.toLowerCase().indexOf(klein); if (p < 0) return; n++;
        if (R.length >= 500) return;
        const vorn = Math.max(0, p - 40), s = z.slice(vorn).trimStart(), v = p - vorn - (z.slice(vorn).length - s.length);
        R.push({ datei: d, zeile: i + 1, auswahl: { startLineNumber: i + 1, endLineNumber: i + 1, startColumn: p + 1, endColumn: p + 1 + was.length },
          teile: [[`${d}:${i + 1}  `, 'wo'], [(vorn ? '…' : '') + s.slice(0, v), ''], [s.slice(v, v + was.length), 'treffer'], [s.slice(v + was.length, v + was.length + 120), '']] });
      });
    }
    listeZeigen(n ? `„${was}“: ${n} ${n === 1 ? 'Treffer' : 'Treffer'} in ${new Set(R.map(r => r.datei)).size} ${new Set(R.map(r => r.datei)).size === 1 ? 'Datei' : 'Dateien'}${n > R.length ? `, die ersten ${R.length}` : ''}` : `„${was}“: nichts gefunden`, R);
  }

  /* --- Prüfung ohne Spiel: ein zweites Spiel im Speicher mit DSA_PRUEFEN, wie abenteuer/pruefen.mjs --- */
  let pruefNr = 0;
  async function pruefen(laut) {
    const nr = ++pruefNr; $('ed-pruefen').disabled = true; if (laut) status('Prüfe …', 'wartet');
    const zeilen = [], genutzt = [];
    try {
      const P = await Schick({ canvas: document.createElement('canvas'), preRun: [m => { m.ENV.DSA_PRUEFEN = '1'; }],
        print: s => { if (/^(Hinweis:|In Ordnung|\d+ Fehler)/.test(s)) zeilen.push(s); else if (s.startsWith('Nutzung: ')) genutzt.push(s.slice(9)); },
        printErr: s => { if (/^(Skript|Abenteuer|Kein Abenteuer)/.test(s)) zeilen.push(s.replace(/^Skript:/, 'Fehler: ').replace('  ', ' ')); } });
      P.FS.mkdirTree('/spiel/TEMP'); P.FS.mkdir('/spiel/ABENTEUER');
      for (const f of M.FS.readdir(optionen.spielordner || '/spiel')) if (/\.(DAT|LTX|NVF|CHR|GAM|CFG|EXE|NAM|ADV)$/i.test(f) && !/^unins/i.test(f)) P.FS.writeFile('/spiel/' + f.toUpperCase(), M.FS.readFile(`${optionen.spielordner || '/spiel'}/${f}`));
      const hinein = (von, nach, tiefe, nimm) => { for (const f of M.FS.readdir(von)) { if (f === '.' || f === '..') continue; const q = `${von}/${f}`; if (!M.FS.isDir(M.FS.stat(q).mode)) P.FS.writeFile(`${nach}/${f}`, nimm(q)); else if (tiefe < 3 && !(tiefe === 0 && f === 'quelle')) { P.FS.mkdir(`${nach}/${f}`); hinein(q, `${nach}/${f}`, tiefe + 1, nimm); } } };
      hinein(ordner, '/spiel/ABENTEUER', 0, q => { const n = q.slice(ordner.length + 1); return modelle.has(n) ? modelle.get(n).model.getValue() : M.FS.readFile(q); });   // auch Ungespeichertes
      const unten = /^erg(?:ä|ae)nzt "([\w-]+)"/m.exec(text('start.abt'))?.[1], von = ordner.replace(/[^/]+$/, '') + unten;
      if (unten && M.FS.analyzePath(von).exists) { P.FS.mkdirTree('/spiel/abenteuer/' + unten); hinein(von, '/spiel/abenteuer/' + unten, 0, q => M.FS.readFile(q)); }
      P.FS.chdir('/spiel'); let schlecht = true;
      try { schlecht = P.callMain([]) !== 0; } catch (e) { if (e?.name !== 'ExitStatus') zeilen.push(`Fehler: Die Prüfung ist abgebrochen (${e?.message ?? e})`); else schlecht = e.status !== 0; }
      if (schlecht && !zeilen.some(z => z.startsWith('Fehler:'))) zeilen.push('Fehler: Die Prüfung ließ sich nicht starten');
      if (!schlecht && nr === pruefNr) await nutzungNeu(genutzt);
    } catch (e) { zeilen.push('Fehler: Die Prüfung ließ sich nicht starten (' + (e?.message ?? e) + ')'); }
    if (nr !== pruefNr) return;   // abgelöst
    $('ed-pruefen').disabled = false;
    const MELD = DSAKern.meldungen(zeilen.join('\n'), ''), je = new Map();
    for (const m of MELD) { m.datei = m.datei.replace(/^\//, ''); if (!je.has(m.datei)) je.set(m.datei, []); je.get(m.datei).push(m); }
    for (const [n, e] of modelle) monaco.editor.setModelMarkers(e.model, 'pruefung', []);
    for (const [n, A] of je) {
      if (!dateien().includes(n) || !TEXT.test(n)) continue;
      const model = modell(n).model;
      monaco.editor.setModelMarkers(model, 'pruefung', A.map(m => { const z = Math.min(m.zeile, model.getLineCount()); return { severity: m.fehler ? monaco.MarkerSeverity.Error : monaco.MarkerSeverity.Warning, message: m.text, source: 'Prüfung', startLineNumber: z, endLineNumber: z, startColumn: model.getLineFirstNonWhitespaceColumn(z) || 1, endColumn: model.getLineMaxColumn(z) }; }));
    }
    const f = MELD.filter(m => m.fehler).length, h = MELD.length - f;
    const titel = f ? `Prüfung: ${f} Fehler, ${h} Hinweise` : `Prüfung: in Ordnung${h ? `, ${h} ${h === 1 ? 'Hinweis' : 'Hinweise'}` : ''}`;
    $('ed-pruefen').textContent = f ? `Prüfen: ${f} ✕` : h ? `Prüfen: ${h} ⚠` : 'Prüfen ✓';
    $('ed-pruefen').className = f ? 'schlecht' : h ? 'hinweis' : 'gut';
    if (laut || MELD.length && $('ed-liste-titel').textContent.startsWith('Prüfung')) {
      if (MELD.length) listeZeigen(titel, MELD.sort((a, b) => b.fehler - a.fehler).map(m => ({ datei: m.datei, zeile: m.genau ? m.zeile : 1, teile: [[m.fehler ? 'Fehler ' : 'Hinweis ', m.fehler ? 'fehler' : 'hinweis'], [`${m.datei}${m.genau ? ':' + m.zeile : ''}  `, 'wo'], [m.text, '']] })));
      else if ($('ed-liste-titel').textContent.startsWith('Prüfung')) $('ed-liste').hidden = true;
      if (laut) status(titel, f ? 'schlecht' : 'gut');
    }
  }

  // nutzung.json: erzeugt, nicht von Hand. Die Prüfung schreibt sie nach jedem Speichern neu oder legt sie an, wie pruefen.mjs --nutzung
  async function nutzungNeu(genutzt) {
    try {
      const { nutzungDaten, nutzungText } = await import('./editor/nutzung.js'), neu = nutzungText(nutzungDaten(genutzt));
      let alt = ''; try { alt = new TextDecoder().decode(M.FS.readFile(pfad('meta/nutzung.json'))); } catch { /* neu anlegen */ }
      if (alt === neu) return;
      try { M.FS.mkdir(pfad('meta')); } catch { /* gibt es schon */ } M.FS.writeFile(pfad('meta/nutzung.json'), neu);
      const e = modelle.get('meta/nutzung.json'); if (e && !geaendert('meta/nutzung.json')) { e.model.setValue(neu); e.gespeichert = e.model.getAlternativeVersionId(); }
      liste();   // kein veraendert(): Nur Ansehen und Prüfen ist noch keine Bearbeitung
    } catch (e) { console.warn('nutzung.json', e); }
  }

  // Wissen über das Abenteuer für Vorschläge, Hilfe und Gehe zu: aus den offenen Modellen, sonst aus den Dateien
  const rohBilder = new Map();
  function infoNeu() {
    const texte = {};
    for (const n of dateien().filter(n => /^[^/]+\.abt$|^skripte\/[^/]+\.abt$|^(orte|allgemein)\/[^/]+\.json$/.test(n))) texte[n] = modelle.has(n) ? modelle.get(n).model.getValue() : new TextDecoder().decode(M.FS.readFile(pfad(n)));
    for (const n of dateien()) if (/\/HOUSE[1-4]_00\.png$/i.test(n)) texte[n] = '';   // nur der Name: daran erkennt kern.js eigene Aussehen von Häusern
    info = DSAKern.abenteuer(ordner, texte);
    info.bildUrl = d => {   // Vorschau in der Hilfe zu ressourcen.x: das Bild als data:-Adresse
      try { const b = M.FS.readFile(pfad(d)); if (b.length > 200000) return null; let s = ''; for (let i = 0; i < b.length; i += 8192) s += String.fromCharCode(...b.subarray(i, i + 8192)); const w = b.length > 24 ? (b[16] << 24 | b[17] << 16 | b[18] << 8 | b[19]) : 0, h = b.length > 24 ? (b[20] << 24 | b[21] << 16 | b[22] << 8 | b[23]) : 0, z = w <= 32 ? 4 : w <= 100 ? 2 : 1; return 'data:image/png;base64,' + btoa(s) + (z > 1 && h ? `|width=${w * z},height=${h * z}` : ''); } catch { return null; }   // kleine Bilder vergrößert, wie in VS Code
    };
    info.rohBildUrl = (name, b) => {   // Bilder des Spiels (Gesichter, Gegenstände) aus SCHICK.DAT: vergrößert als data:-Adresse
      if (rohBilder.has(name)) return rohBilder.get(name);
      if (b.gif) { let s = ''; for (let i = 0; i < b.gif.length; i += 8192) s += String.fromCharCode(...b.gif.subarray(i, i + 8192)); const u = 'data:image/gif;base64,' + btoa(s); rohBilder.set(name, u); return u; }
      const z = b.zoom || (b.w < 32 ? 3 : 2), c = document.createElement('canvas'), k = c.getContext('2d'); c.width = b.w * z; c.height = b.h * z;
      const q = document.createElement('canvas'); q.width = b.w; q.height = b.h; q.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(b.rgba), b.w, b.h), 0, 0);
      k.imageSmoothingEnabled = false; k.drawImage(q, 0, 0, c.width, c.height);
      const u = c.toDataURL(); rohBilder.set(name, u); return u;
    };
  }

  function speichern() {
    const offeneAenderung = [...modelle.keys()].filter(geaendert);
    if (!offeneAenderung.length) { status('Nichts geändert.'); return; }
    for (const n of offeneAenderung) { const e = modelle.get(n); M.FS.writeFile(pfad(n), e.model.getValue()); e.gespeichert = e.model.getAlternativeVersionId(); }
    liste(); optionen.veraendert?.();
    neuLaden(`${offeneAenderung.join(', ')} gespeichert.`); pruefen(false);
  }
  function neuLaden(was) {
    for (const m of monaco.editor.getModels()) monaco.editor.setModelMarkers(m, 'spiel', []);
    warten = true; M._dsa_web_neuladen();
    status(`${was} Das Spiel lädt neu, sobald die Gruppe in einem Ort oder Dungeon steht …`, 'wartet');
  }

  // Dateien von der Platte: Knopf oder in den Editor ziehen. Gleiche Namen ersetzen, danach neu laden
  function zielordner(n) {   // wo das Spiel eine Datei erwartet, wie daten_ordner() in Nativ/abenteuer/daten.c
    if (/\.abt$/i.test(n)) return n === 'start.abt' ? '' : 'skripte/';
    if (/^(texte_.*|namen|ressourcen|kaempfe|gebaeudearten)\.json$/i.test(n)) return 'allgemein/';
    return /^(loesung|tests)\.json$/i.test(n) ? 'andere/' : /^(versionen|nutzung)\.json$/i.test(n) ? 'meta/' : 'orte/';
  }
  const ordnerAnlegen = n => { if (n.includes('/')) M.FS.mkdirTree(pfad(n.slice(0, n.lastIndexOf('/')))); };
  async function hochladen(liste) {
    const L = [...liste].filter(d => d.size || d.type);
    if (!L.length) return;
    const umlaut = L.filter(d => /\.(abt|json)$/i.test(d.name) && /[^\w.-]/.test(d.name));
    if (umlaut.length) { status(`Nicht übernommen: ${umlaut.map(d => d.name).join(', ')}. Bei Skripten und Karten gehen im Dateinamen nur Buchstaben ohne Umlaute, Ziffern, _ und -.`, 'schlecht'); return; }
    const falsch = L.filter(d => !/^[\wäöüÄÖÜß.-]+\.[a-z0-9]+$/i.test(d.name));
    if (falsch.length) { status(`Nicht übernommen: ${falsch.map(d => d.name).join(', ')}. Nur Buchstaben, Ziffern, _ - und ein Punkt vor der Endung, keine Ordner.`, 'schlecht'); return; }
    const hier = offen?.startsWith('bilder/') ? offen.slice(0, offen.lastIndexOf('/') + 1) : 'bilder/';   // Bilder: in den Bilderordner der offenen Datei, sonst nach bilder/
    const ziel = d => /\.(abt|json)$/i.test(d.name) ? zielordner(d.name) : /\.(png|jpe?g)$/i.test(d.name) ? hier : '';
    const da = dateien(), ersetzt = L.filter(d => da.includes(ziel(d) + d.name)).map(d => ziel(d) + d.name);
    if (ersetzt.length && !confirm(`Ersetzen: ${ersetzt.join(', ')}?`)) return;
    for (const d of L) {
      const daten = new Uint8Array(await d.arrayBuffer()), n = ziel(d) + d.name;
      ordnerAnlegen(n); M.FS.writeFile(pfad(n), daten);
      const e = modelle.get(n);
      if (e) { e.model.setValue(new TextDecoder().decode(daten)); e.gespeichert = e.model.getAlternativeVersionId(); }
    }
    optionen.veraendert?.(); infoNeu(); pruefen(false);
    zeigen(ziel(L[L.length - 1]) + L[L.length - 1].name);
    neuLaden(`${L.map(d => ziel(d) + d.name).join(', ')} hochgeladen.`);
  }

  // Ausgabe des Spiels: Ergebnis des Neuladens
  function ausgabe(t) {
    if (!warten) return;
    if (/^Neu geladen:/.test(t)) { warten = false; status('Neu geladen.', 'gut'); }
    const f = /^Neu laden: (?:Fehler, die alte Fassung laeuft weiter: )?(.*)$/.exec(t);
    if (f && !/^beobachte/.test(f[1])) {
      warten = false;
      const m = /^([^\s:,][^:,]*\.(?:abt|json|png))(?:, Zeile (\d+))?: (.*)$/.exec(f[1]);
      status('Fehler, die alte Fassung läuft weiter: ' + f[1], 'schlecht');
      if (m && dateien().includes(m[1]) && TEXT.test(m[1])) {
        const model = modell(m[1]).model, z = Math.min(+(m[2] || 1), model.getLineCount());
        monaco.editor.setModelMarkers(model, 'spiel', [{ severity: monaco.MarkerSeverity.Error, message: m[3], startLineNumber: z, endLineNumber: z, startColumn: model.getLineFirstNonWhitespaceColumn(z) || 1, endColumn: model.getLineMaxColumn(z) }]);
        if (offen !== m[1]) zeigen(m[1]);
        ed.revealLineInCenter(z); ed.setPosition({ lineNumber: z, column: 1 });
      }
    }
  }

  async function zipHolen() {
    const ungesichert = [...modelle.keys()].filter(geaendert);
    if (ungesichert.length && !confirm(`Nicht gespeichert: ${ungesichert.join(', ')}. Trotzdem herunterladen (ohne diese Änderungen)?`)) return;
    optionen.herunterladen();
  }

  function neueDatei() {
    const n = (prompt('Name der neuen Datei, zum Beispiel teil2.abt oder keller.json:') || '').trim();
    if (!n) return;
    if (!/^[\w-]+\.(abt|json)$/i.test(n)) { alert('Im Dateinamen gehen nur Buchstaben ohne Umlaute, Ziffern, _ und -, dahinter .abt oder .json.'); return; }
    const voll = zielordner(n) + n;
    if (dateien().includes(voll)) { zeigen(voll); return; }
    ordnerAnlegen(voll); M.FS.writeFile(pfad(voll), n.endsWith('.json') ? '{\n}\n' : 'dsa_script 0.9\n\n'); zeigen(voll);
    status(`${voll} angelegt.` + (voll.startsWith('skripte/') ? ` start.abt lädt sie mit lade "${n.replace(/\.abt$/, '')}".` : ''));
  }

  function dateiLoeschen() {
    const n = offen; if (!n) return;
    if (n === 'start.abt') { status('start.abt lässt sich nicht löschen, damit beginnt das Abenteuer.', 'schlecht'); return; }
    if (!confirm(`${n} löschen? Das lässt sich nicht zurückholen.`)) return;
    M.FS.unlink(pfad(n)); offen = null; wo = null; zeigen('start.abt');
    const e = modelle.get(n); if (e) { e.model.dispose(); modelle.delete(n); }
    liste(); optionen.veraendert?.(); infoNeu(); neuLaden(`${n} gelöscht.`); pruefen(false);
  }

  /* --- DSA Script in Monaco --- */
  function spracheAnmelden(befehle) {
    L = DSAKern.liste(befehle);
    const WORT = /[A-Za-z_äöüÄÖÜß][\wäöüÄÖÜß]*/;
    monaco.languages.register({ id: 'dsa', extensions: ['.abt'], aliases: ['DSA Script', 'dsa-script'] });   // dsa-script: so heißt die Sprache in den Beispielen der Hilfe
    monaco.languages.setMonarchTokensProvider('dsa', {
      kopf: ['ort', 'kreuzung', 'weg', 'dungeon', 'funktion', 'gegenstand', 'kennt', 'begleiter', 'monster', 'merker', 'variable', 'zahl', 'nenne', 'inhalt'],
      block: ['bei', 'stelle', 'truhe', 'gebäude', 'gebaeude', 'ankunft', 'schritt', 'kampftext', 'ausgang', 'eingang', 'wände', 'waende', 'häuser', 'haeuser', 'abblenden', 'plan', 'beginn', 'lade', 'dsa_script', 'abenteuer', 'kürzel', 'kuerzel', 'version', 'umstellung', 'nutzt', 'ergänzt', 'ergaenzt', 'beute', 'schloss', 'öffnen', 'oeffnen', 'falle', 'wie', 'gewicht', 'preis', 'genus', 'benutzbar', 'icon', 'gesicht', 'geschlecht', 'stufe', 'le', 'ae', 'mu', 'kl', 'ch', 'ff', 'ge', 'in', 'kk', 'mr', 'at', 'pa', 'rs', 'bp', 'tp', 'ap', 'nach', 'länge', 'laenge', 'über', 'ueber', 'gelände', 'gelaende', 'tempo', 'begegnungen', 'überfälle', 'ueberfaelle', 'proviant', 'ohne_weg'],
      steuer: ['wenn', 'sonst', 'für', 'fuer', 'jeden', 'solange', 'wiederhole', 'abbruch', 'weiter', 'zurück', 'zurueck', 'bleibt_draußen', 'bleibt_draussen', 'nichts', 'einmal', 'von', 'bis'],
      logik: ['und', 'oder', 'nicht'],
      konst: ['wahr', 'falsch', 'nord', 'ost', 'süd', 'sued', 'west', 'mit_gesicht', 'ohne_gesicht'],
      befehle: [...new Set(befehle.befehle.map(b => b.name))],
      tokenizer: {
        root: [
          [/#.*$/, 'comment'],
          [/"/, 'string', '@text'],
          [/\d+[wW]\d+|\d+/, 'number'],
          [new RegExp(WORT.source + '(?=\\.)'), 'gruppe'],
          [WORT, { cases: { '@kopf': 'type', '@block': 'keyword', '@steuer': 'keyword.control', '@logik': 'keyword.operator', '@konst': 'konstante', '@befehle': 'befehl', '@default': 'identifier' } }],
          [/[=<>!+\-*/%:]+/, 'operator'],
        ],
        text: [[/\\./, 'string.escape'], [/%[sd]/, 'platzhalter'], [/[^"\\%]+/, 'string'], [/%/, 'string'], [/"/, 'string', '@pop']],
      },
    });
    const BLOCK = '^\\s*(?:(?:wenn|sonst|für|fuer|solange|wiederhole|funktion|ort|kreuzung|weg|dungeon|stelle|truhe|gebäude|gebaeude|ankunft|schritt|kampftext|bei|umstellung|gegenstand|kennt|begleiter|monster|beute)(?![A-Za-z0-9_äöüÄÖÜß]).*|bilder\\s*(?:#.*)?)$';
    monaco.languages.setLanguageConfiguration('dsa', {
      comments: { lineComment: '#' }, brackets: [['(', ')'], ['[', ']']],
      autoClosingPairs: [{ open: '(', close: ')' }, { open: '[', close: ']' }, { open: '"', close: '"', notIn: ['string', 'comment'] }, { open: '„', close: '“' }],
      wordPattern: /[A-Za-z0-9_äöüÄÖÜß]+(?:\.[A-Za-z0-9_äöüÄÖÜß]+)*/,
      folding: { offSide: true },
      indentationRules: { increaseIndentPattern: new RegExp(BLOCK), decreaseIndentPattern: /^\s*(?:sonst|bis)(?![A-Za-z0-9_äöüß])/ },
      onEnterRules: [{ beforeText: new RegExp(BLOCK), action: { indentAction: monaco.languages.IndentAction.Indent } }],
    });
    const K = monaco.languages.CompletionItemKind, ART = { befehl: K.Function, merker: K.Variable, stichwort: K.Keyword, gruppe: K.Module, name: K.EnumMember, eigen: K.Reference, ereignis: K.Event, teil: K.Constant };
    monaco.languages.registerCompletionItemProvider('dsa', {
      triggerCharacters: ['.', ' '],
      provideCompletionItems(model, pos, kontext) {
        const vor = model.getValueInRange({ startLineNumber: pos.lineNumber, startColumn: 1, endLineNumber: pos.lineNumber, endColumn: pos.column });
        const r = DSAKern.vorschlaege(vor, info, L, kontext.triggerCharacter === ' ', DSAKern.blockVon(model.getLinesContent(), pos.lineNumber - 1), { datei: nameVon(model.uri), zeile: pos.lineNumber - 1 });
        const teil = (r.teil !== undefined ? r.teil : (/[A-Za-z0-9_äöüÄÖÜß]*$/.exec(vor) || [''])[0]);
        const range = { startLineNumber: pos.lineNumber, endLineNumber: pos.lineNumber, startColumn: pos.column - teil.length, endColumn: pos.column };
        const wo = { datei: nameVon(model.uri), zeile: pos.lineNumber - 1 };
        return { suggestions: r.liste.map(v => ({ label: v.label, kind: ART[v.art] ?? K.Text, detail: v.detail, documentation: v.doku ? { value: v.doku } : undefined, range,
          insertText: v.snippet || v.label, insertTextRules: v.snippet ? monaco.languages.CompletionItemInsertTextRule.InsertAsSnippet : undefined,
          command: v.nochmal ? { id: 'editor.action.triggerSuggest' } : undefined, voll: v.voll, wo })) };
      },
      // Der markierte Vorschlag zeigt dieselbe Hilfe wie die Maus über dem Namen, erst hier geholt, nicht für alle vorab.
      resolveCompletionItem(v) {
        const h = v.voll && DSAKern.hilfe(v.voll, '', info, L, v.wo);
        return h ? { ...v, documentation: { value: h } } : v;
      },
    });
    monaco.languages.registerHoverProvider('dsa', {
      provideHover(model, pos) {
        const w = model.getWordAtPosition(pos); if (!w) return null;
        const h = DSAKern.hilfe(w.word, model.getLineContent(pos.lineNumber), info, L, { datei: nameVon(model.uri), zeile: pos.lineNumber - 1, spalte: w.startColumn - 1 });
        return h ? { contents: [{ value: h }], range: { startLineNumber: pos.lineNumber, endLineNumber: pos.lineNumber, startColumn: w.startColumn, endColumn: w.endColumn } } : null;
      },
    });
    monaco.languages.registerSignatureHelpProvider('dsa', {
      signatureHelpTriggerCharacters: ['(', ',', ' '],
      provideSignatureHelp(model, pos) {
        const vor = model.getValueInRange({ startLineNumber: pos.lineNumber, startColumn: 1, endLineNumber: pos.lineNumber, endColumn: pos.column });
        const a = DSAKern.aufruf(vor, L, info); if (!a) return null;
        const s = DSAKern.signatur(a.befehl);
        return { value: { signatures: [{ label: s.text, documentation: { value: a.befehl.text || '' }, parameters: s.teile.map(t => ({ label: t })) }], activeSignature: 0, activeParameter: Math.min(a.aktiv, Math.max(0, s.teile.length - 1)) }, dispose() {} };
      },
    });
    monaco.languages.registerDefinitionProvider('dsa', {
      provideDefinition(model, pos) {
        const w = model.getWordAtPosition(pos), d = DSAKern.definition(w ? w.word : '', model.getLineContent(pos.lineNumber), info, { datei: nameVon(model.uri), zeile: pos.lineNumber - 1 });
        if (!d) return null;
        const n = d.datei.slice(ordner.length + 1); if (!dateien().includes(n)) return null;
        modell(n); return { uri: uri(n), range: { startLineNumber: d.zeile, endLineNumber: d.zeile, startColumn: 1, endColumn: 1 } };
      },
    });
    // texte. und namen.: alle Verweise (Umschalt+F12), auch aus den JSON-Dateien; dort auch Hilfe, Gehe zu und Vorschläge
    const wortBei = (model, pos) => {
      if (model.getLanguageId() === 'dsa') { const w = model.getWordAtPosition(pos); return w && { wort: w.word, start: w.startColumn, ende: w.endColumn, wo: { datei: nameVon(model.uri), zeile: pos.lineNumber - 1 } }; }
      const k = nameVon(model.uri).match(/orte\/[^/]+\.json$/), pm = k && DSAKern.planMarke(model.getLinesContent(), pos.lineNumber - 1, pos.column - 1);   // Zeichen im Plan: wie seine Marke
      if (pm) return { wort: pm.name, start: pm.start + 1, ende: pm.ende + 1, wo: { json: k[0], zeile: pm.ziel.zeile } };
      const m = DSAKern.jsonMarke(nameVon(model.uri), model.getLinesContent(), pos.lineNumber - 1, pos.column - 1, info);   // Marke einer Karte
      if (m) return { wort: m.wort, start: m.start + 1, ende: m.ende + 1, wo: { json: m.karte, zeile: pos.lineNumber - 1 } };
      const w = DSAKern.jsonWort(nameVon(model.uri), model.getLineContent(pos.lineNumber), pos.column - 1); return w && { wort: w.wort, start: w.start + 1, ende: w.ende + 1 };
    };
    const stellen = (wort, wo) => DSAKern.verweise(wort, info, wo).filter(v => dateien().includes(v.datei)).map(v => { modell(v.datei); return { uri: uri(v.datei), range: { startLineNumber: v.zeile, endLineNumber: v.zeile, startColumn: v.spalte + 1, endColumn: v.spalte + 1 + v.laenge } }; });
    for (const sprache of ['dsa', 'json']) monaco.languages.registerReferenceProvider(sprache, { provideReferences(model, pos) { const w = wortBei(model, pos); return w ? stellen(w.wort, w.wo) : []; } });
    monaco.languages.registerHoverProvider('json', { provideHover(model, pos) {
      const k = DSAKern.kartenHilfe(model.getLinesContent(), pos.lineNumber - 1, pos.column - 1);   // Zeichen in Plan und Ebenen, "feld" einer Marke
      if (k) return { contents: [{ value: k }], range: { startLineNumber: pos.lineNumber, endLineNumber: pos.lineNumber, startColumn: pos.column, endColumn: pos.column + 1 } };
      const w = wortBei(model, pos), h = w && DSAKern.hilfe(w.wort, '', info, L, w.wo); if (!h) return null;
      return { contents: [{ value: h }], range: { startLineNumber: pos.lineNumber, endLineNumber: pos.lineNumber, startColumn: w.start, endColumn: w.ende } };
    } });
    monaco.languages.registerDefinitionProvider('json', { provideDefinition(model, pos) {
      const s = DSAKern.stelleBei(model.getLineContent(pos.lineNumber), pos.column - 1, info);   // "datei.abt:55" in nutzung.json
      if (s) { const n = s.datei.slice(ordner.length + 1).replace(/\\/g, '/'); if (dateien().includes(n)) { modell(n); return { uri: uri(n), range: { startLineNumber: s.zeile, endLineNumber: s.zeile, startColumn: 1, endColumn: 1 } }; } }
      const pm = DSAKern.planMarke(model.getLinesContent(), pos.lineNumber - 1, pos.column - 1);   // Zeichen im Plan: zu seiner Marke, markiert
      if (pm) return { uri: model.uri, range: { startLineNumber: pm.ziel.zeile + 1, endLineNumber: pm.ziel.zeile + 1, startColumn: pm.ziel.spalte + 1, endColumn: pm.ziel.spalte + 2 } };
      const p = DSAKern.markeImPlan(model.getLinesContent(), pos.lineNumber - 1, pos.column - 1);   // Buchstabe einer Marke: ins Feld im Plan, markiert
      if (p) return { uri: model.uri, range: { startLineNumber: p.ziel.zeile + 1, endLineNumber: p.ziel.zeile + 1, startColumn: p.ziel.spalte + 1, endColumn: p.ziel.spalte + 2 } };
      const w = wortBei(model, pos), d = w && DSAKern.definition(w.wort, '', info, w.wo); if (!d) return null;
      const n = d.datei.slice(ordner.length + 1); if (!dateien().includes(n)) return null;
      modell(n); return { uri: uri(n), range: { startLineNumber: d.zeile, endLineNumber: d.zeile, startColumn: 1, endColumn: 1 } };
    } });
    monaco.languages.registerCompletionItemProvider('json', { triggerCharacters: ['.', '"'], provideCompletionItems(model, pos) {
      const r = DSAKern.jsonVorschlaege(model.getLinesContent(), pos.lineNumber - 1, pos.column - 1, info, L); if (!r) return { suggestions: [] };
      const range = { startLineNumber: pos.lineNumber, endLineNumber: pos.lineNumber, startColumn: pos.column - r.teil.length, endColumn: pos.column };
      return { suggestions: r.liste.map(v => ({ label: v.label, kind: v.art === 'name' ? K.EnumMember : K.Text, detail: v.detail, documentation: v.doku ? { value: v.doku } : undefined, insertText: v.label, range })) };
    } });
    monaco.editor.registerCommand('dsa.verweise', (_, zeile, spalte) => { ed.setPosition({ lineNumber: zeile, column: spalte }); ed.trigger('zaehler', 'editor.action.referenceSearch.trigger', {}); });
    monaco.languages.registerCodeLensProvider('json', {   // über jedem Eintrag in texte_de.json und namen.json: wie viele Stellen ihn nennen
      provideCodeLenses(model) {
        const n = nameVon(model.uri).split('/').pop(), art = n === 'namen.json' ? 'namen' : n === 'ressourcen.json' ? 'ressourcen' : /^texte_\w+\.json$/.test(n) ? 'texte' : null; if (!art) return { lenses: [], dispose() {} };
        const lenses = model.getLinesContent().flatMap((s, i) => {
          const m = /^\s*"([^"\\]+)"\s*:/.exec(s); if (!m || m[1] === 'notiz') return [];
          const z = DSAKern.verweise(art + '.' + m[1], info).filter(v => v.datei !== n).length, sp = s.indexOf('"') + 2;
          return [{ range: { startLineNumber: i + 1, endLineNumber: i + 1, startColumn: 1, endColumn: 1 }, command: { id: z ? 'dsa.verweise' : '', title: z ? `${z} ${z === 1 ? 'Verweis' : 'Verweise'}` : 'nirgends benutzt', arguments: [i + 1, sp] } }];
        });
        return { lenses, dispose() {} };
      },
    });
    // Umbenennen (F2) von texte.x, namen.x und ressourcen.x in allen Dateien
    for (const sprache of ['dsa', 'json']) monaco.languages.registerRenameProvider(sprache, {
      resolveRenameLocation(model, pos) {
        const w = wortBei(model, pos);
        if (!w || !/^(texte|namen|ressourcen|kämpfe|kaempfe)\./i.test(w.wort)) return { rejectReason: 'Umbenennen geht bei texte., namen., ressourcen. und kämpfe.', range: { startLineNumber: pos.lineNumber, endLineNumber: pos.lineNumber, startColumn: pos.column, endColumn: pos.column }, text: '' };
        const name = w.wort.slice(w.wort.indexOf('.') + 1);
        return { range: { startLineNumber: pos.lineNumber, endLineNumber: pos.lineNumber, startColumn: w.ende - name.length, endColumn: w.ende }, text: name };
      },
      provideRenameEdits(model, pos, neu) {
        const w = wortBei(model, pos), r = w && DSAKern.umbenennen(w.wort, neu, info);
        if (!r) return { edits: [] };
        if (r.fehler) return { edits: [], rejectReason: r.fehler };
        return { edits: r.aenderungen.filter(a => dateien().includes(a.datei)).map(a => { const m = modell(a.datei).model; return { resource: m.uri, versionId: undefined, textEdit: { range: { startLineNumber: a.zeile, endLineNumber: a.zeile, startColumn: a.spalte + 1, endColumn: a.spalte + 1 + a.laenge }, text: a.text } }; }) };
      },
    });
    monaco.editor.registerEditorOpener({ openCodeEditor(_, u, auswahl) { oeffnen(nameVon(u), auswahl && (auswahl.startLineNumber ? auswahl : { startLineNumber: auswahl.lineNumber, endLineNumber: auswahl.lineNumber, startColumn: auswahl.column, endColumn: auswahl.column })); return true; } });
    // Vorlagen (Snippets der Erweiterung für VS Code) am Anfang einer Zeile
    monaco.languages.registerCompletionItemProvider('dsa', { provideCompletionItems(model, pos) {
      const vor = model.getValueInRange({ startLineNumber: pos.lineNumber, startColumn: 1, endLineNumber: pos.lineNumber, endColumn: pos.column }), m = /^(\s*)([A-Za-zäöüß_]*)$/.exec(vor);
      if (!m) return { suggestions: [] };
      const range = { startLineNumber: pos.lineNumber, endLineNumber: pos.lineNumber, startColumn: pos.column - m[2].length, endColumn: pos.column };
      return { suggestions: SNIPPETS.map(([name, s]) => ({ label: s.prefix, kind: K.Snippet, detail: 'Vorlage: ' + name, documentation: { value: (s.description ? s.description + '\n\n' : '') + '```\n' + s.body.join('\n').replace(/\$\{\d+:([^}]*)\}/g, '$1').replace(/\$\d+/g, '') + '\n```' }, sortText: '~' + s.prefix,
        insertText: s.body.map((z, i) => i ? m[1] + z : z).join('\n'), insertTextRules: monaco.languages.CompletionItemInsertTextRule.InsertAsSnippet, range })) };
    } });
    monaco.editor.defineTheme('dsa', { base: 'vs-dark', inherit: true, rules: [
      { token: 'befehl', foreground: 'DCDCAA' }, { token: 'gruppe', foreground: '4EC9B0' }, { token: 'konstante', foreground: '569CD6' }, { token: 'platzhalter', foreground: '9CDCFE' },
      { token: 'type', foreground: '569CD6' }, { token: 'keyword.control', foreground: 'C586C0' }, { token: 'keyword.operator', foreground: 'C586C0' } ], colors: {} });
  }

  function monacoLaden() {
    return new Promise((ok, f) => {
      if (window.monaco) return ok(window.monaco);
      const skript = (src, weiter) => { const s = document.createElement('script'); s.src = src; s.onload = weiter; s.onerror = () => f(new Error('Monaco fehlt (web/editor: npm install, dann neu bauen)')); document.head.append(s); };
      // Deutsch: die Sprachdatei setzt nur globalThis._VSCODE_NLS_MESSAGES, als normales Skript vor dem Lader (über require.config bleibt der Lader hängen)
      skript('monaco/vs/nls/lang/de.js', () => skript('monaco/vs/loader.js', () => { require.config({ paths: { vs: 'monaco/vs' } }); require(['vs/editor/editor.main'], () => ok(window.monaco), f); }));
    });
  }

  // Spiel beendet: Ungespeichertes in den Speicher schreiben, ohne neu zu laden; gibt die Namen zurück
  function allesSchreiben() {
    const L = [...modelle.keys()].filter(geaendert);
    for (const n of L) { const e = modelle.get(n); M.FS.writeFile(pfad(n), e.model.getValue()); e.gespeichert = e.model.getAlternativeVersionId(); }
    return L;
  }

  // Zurück zur Startseite: bei Ungespeichertem fragen. Das Ende des Spiels (start.js, spielZu) merkt gespeicherte Änderungen
  async function zumHauptmenue() {
    const L = [...modelle.keys()].filter(geaendert);
    if (L.length) {
      $('ed-frage-text').textContent = `Nicht gespeichert: ${L.join(', ')}. Vor dem Wechsel zum Hauptmenü speichern?`;
      const d = $('ed-frage'); d.returnValue = ''; d.showModal();
      await new Promise(ok => d.addEventListener('close', ok, { once: true }));
      if (d.returnValue !== 'speichern' && d.returnValue !== 'verwerfen') { ed?.focus(); return; }   // Abbrechen oder Esc
      if (d.returnValue === 'verwerfen') for (const n of L) { const e = modelle.get(n); try { e.model.setValue(new TextDecoder().decode(M.FS.readFile(pfad(n)))); } catch { /* nie gespeichert */ } e.gespeichert = e.model.getAlternativeVersionId(); }
    }
    status('Beende das Spiel …');
    M._dsa_web_beenden();   // wie Fenster schließen: exit(0), dann onExit in start.js
  }

  // opt: {M, ordner, titel, herunterladen(), veraendert()}
  async function starten(opt) {
    optionen = opt; M = opt.M; ordner = opt.ordner;
    $('ed-titel').textContent = opt.titel;
    status('Lade den Editor …');
    monaco = await monacoLaden();
    if (!L) { spracheAnmelden(await (await fetch('editor/befehle.json')).json()); try { SNIPPETS = Object.entries(await (await fetch('editor/snippets.json')).json()); } catch { /* ohne Vorlagen */ } }
    infoNeu();
    try { if (opt.spieldaten) { let exe = null; try { exe = M.FS.readFile(opt.spieldaten.replace(/SCHICK\.DAT$/, 'SCHICKM.EXE')); } catch { /* ohne Tabellen */ } DSAKern.spielDaten(M.FS.readFile(opt.spieldaten), exe); } } catch { /* ohne SCHICK.DAT keine Texte der Schicksalsklinge */ }
    ed = monaco.editor.create($('ed-monaco'), { theme: 'dsa', automaticLayout: true, fontSize: 14, minimap: { enabled: false }, tabSize: 2, insertSpaces: true, detectIndentation: false, wordWrap: 'on', scrollBeyondLastLine: false, editContext: false, unicodeHighlight: { ambiguousCharacters: false } });
    // Die Hilfe neben der Vorschlagsliste von Anfang an zeigen. Monaco merkt sich das nur im Speicher der Seite
    // (Schlüssel expandSuggestionDocs), ohne öffentliche Einstellung, darum über das Widget. Strg+Leertaste klappt sie weiter zu.
    try { ed.getContribution('editor.contrib.suggestController').widget.value._setDetailsVisible(true); } catch (e) { console.warn('Hilfe neben den Vorschlägen:', e); }
    ed.addCommand(monaco.KeyMod.CtrlCmd | monaco.KeyCode.KeyS, speichern);
    ed.addCommand(monaco.KeyMod.Alt | monaco.KeyCode.LeftArrow, zurueck);
    ed.addCommand(monaco.KeyMod.Alt | monaco.KeyCode.RightArrow, vor);
    ed.addCommand(monaco.KeyMod.CtrlCmd | monaco.KeyMod.Shift | monaco.KeyCode.KeyF, () => { const s = ed.getModel()?.getValueInRange(ed.getSelection()); if (s && !s.includes('\n')) $('ed-suche').value = s; $('ed-suche').focus(); $('ed-suche').select(); });
    ed.onDidChangeCursorPosition(e => {   // große Sprünge in derselben Datei (Gehe zu, Klick weit weg) merken
      if (springen) return;
      const s = stelle(); if (!s) return;
      if (wo && wo.datei === s.datei && Math.abs(s.zeile - wo.zeile) >= 10 && (e.reason === 0 || e.reason === 3) && e.source !== 'keyboard') merke(wo);
      wo = s;
    });
    for (const n of dateien()) { const t = n.split('/'); if (t[0] === 'bilder' && t.length > 2) zu.add(t.slice(0, 2).join('/')); }   // Hausbilder und Wände: 20 Dateien je Haus, erst auf Klick
    zeigen(dateien().includes('start.abt') ? 'start.abt' : dateien().find(n => TEXT.test(n)));
    status(`Ändern, dann Speichern${matchMedia('(pointer: coarse)').matches ? '' : ' (Strg+S)'}. Das Spiel lädt das Abenteuer neu.`);
    pruefen(false);
  }

  // Gespeichertes merkt sich start.js im Browser (Neustart mit diesem Stand), nur Ungespeichertes ginge verloren
  addEventListener('beforeunload', e => { if ([...modelle.keys()].some(geaendert)) { e.preventDefault(); e.returnValue = ''; } });
  $('ed-speichern').onclick = () => speichern();
  $('ed-zip').onclick = () => zipHolen();
  $('ed-hauptmenue').onclick = () => zumHauptmenue();
  $('ed-neu').onclick = () => neueDatei();
  $('ed-loeschen').onclick = () => dateiLoeschen();
  const baumZeigen = an => { document.body.classList.toggle('ohne-baum', !an); $('ed-baum').setAttribute('aria-expanded', String(an)); ed?.layout(); };
  $('ed-baum').onclick = () => baumZeigen(document.body.classList.contains('ohne-baum'));
  if (matchMedia('(max-width: 600px)').matches) baumZeigen(false);   // Handy hoch: erst der Text, die Liste kommt mit ☰
  $('ed-zurueck').onclick = () => zurueck();
  $('ed-vor').onclick = () => vor();
  $('ed-pruefen').onclick = () => pruefen(true);
  $('ed-liste-zu').onclick = () => { $('ed-liste').hidden = true; ed?.layout(); };
  $('ed-suche').addEventListener('keydown', e => { if (e.key === 'Enter') { e.preventDefault(); suchen(e.target.value); } else if (e.key === 'Escape') { $('ed-liste').hidden = true; ed?.focus(); } });
  $('ed-suche').addEventListener('search', e => { if (!e.target.value) $('ed-liste').hidden = true; });
  $('editor').addEventListener('mouseup', e => { if (e.button === 3) { e.preventDefault(); zurueck(); } else if (e.button === 4) { e.preventDefault(); vor(); } });   // Maustasten zurück und vor
  $('ed-hoch').addEventListener('change', e => { hochladen(e.target.files); e.target.value = ''; });
  let ziehen = 0;   // dragenter/dragleave kommen auch von Kindern: zählen
  const ziel = $('editor');
  ziel.addEventListener('dragenter', e => { if (!e.dataTransfer.types.includes('Files')) return; e.preventDefault(); if (!ziehen++) ziel.classList.add('ziehen'); });
  ziel.addEventListener('dragover', e => { if (e.dataTransfer.types.includes('Files')) { e.preventDefault(); e.dataTransfer.dropEffect = 'copy'; } }, true);
  ziel.addEventListener('dragleave', () => { if (!--ziehen) ziel.classList.remove('ziehen'); });
  ziel.addEventListener('drop', e => { if (!e.dataTransfer.files.length) return; e.preventDefault(); e.stopPropagation(); ziehen = 0; ziel.classList.remove('ziehen'); hochladen(e.dataTransfer.files); }, true);
  return { starten, ausgabe, allesSchreiben, geaendert: () => [...modelle.keys()].some(geaendert) };
})();
