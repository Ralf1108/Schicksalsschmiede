// Neben dem Spiel: Lautstärke, Vollbild, Probenlog. Auf der Startseite: Spielstände als ZIP, Ziehen auf die Seite.
// Vorbild für alles hier ist die Browserfassung des Hauptprojekts (Browser/, MeowMuhMuhCow/schicksalsklinge, GPL 3).
'use strict';
const Extras = (() => {
  const pfad = () => ORDNER + '/PROBEN.CSV', merken = (k, w) => { try { localStorage.setItem(k, w); } catch { /* gesperrt */ } }, gemerkt = k => { try { return localStorage.getItem(k); } catch { return null; } };
  let uhr = 0, gelesen = -1, L = [], eigen = false;

  /* --- Probenlog: Das Spiel schreibt jede Probe nach PROBEN.CSV, sobald die Datei da ist. Je Start eine neue --- */
  const leeren = () => { M.FS.writeFile(pfad(), new Uint8Array(0)); gelesen = -1; };
  const groesseLog = () => { try { return M.FS.stat(pfad()).size; } catch { return 0; } };
  const el = (art, text, klasse) => { const e = document.createElement(art); e.textContent = text; if (klasse) e.className = klasse; return e; };
  function zeichnen(immer) {
    if ($('proben').hidden) return;
    const n = groesseLog(); if (n === gelesen && !immer) return;
    if (n !== gelesen) {
      gelesen = n; L = n ? ProbenKern.lesen(dosText(M.FS.readFile(pfad()))) : [];
      if (eigen) for (const r of L) r.titel = r.titel.replace(/^Kampf (\w+|Nr\. \d+)$/, 'Kampf');   // die Namen der Kämpfe gelten nur für die Schicksalsklinge
      const h = $('proben-held'), wahl = h.value, H = [...new Set(L.filter(r => r.held && r.typ !== 'erg' && r.eigen !== false).map(r => r.held))].sort();
      h.replaceChildren(new Option('Alle Helden', ''), ...H.map(x => new Option(x))); if (H.includes(wahl)) h.value = wahl;
    }
    const held = $('proben-held').value, art = $('proben-art').value, s = $('proben-suche').value.trim().toLowerCase();
    const T = L.filter(r => (!held || r.held === held) && (!art || r.typ === art) && (!s || `${r.titel} ${r.zusatz} ${r.held} ${r.erg}`.toLowerCase().includes(s)));
    $('proben-anzahl').textContent = T.length;
    $('proben-liste').replaceChildren(...(T.length ? T.slice(-250).reverse().map(r => {   // das Neueste oben
      const li = el('li', ''); li.title = r.zeit;
      if (r.held && r.typ !== 'kampf') li.append(el('strong', r.held), ' ');
      li.append(r.titel); if (r.zusatz) li.append(' ', el('small', `(${r.zusatz})`));
      li.append(document.createElement('br')); if (r.wuerfe) li.append(el('small', r.wuerfe + ' → '));
      li.append(el('span', r.erg, r.pz ? 'patzer' : r.ok === true ? 'gut' : r.ok === false ? 'schlecht' : '')); return li;
    }) : [el('li', L.length ? 'Keine Einträge für diese Auswahl.' : 'Noch keine Probe gewürfelt.')]));
  }
  // Heldennamen stehen in der Zeichenfolge des Spiels (Codepage 437)
  const DOS = { 0x84: 'ä', 0x94: 'ö', 0x81: 'ü', 0x8e: 'Ä', 0x99: 'Ö', 0x9a: 'Ü', 0xe1: 'ß' };
  const dosText = d => { let s = ''; for (const c of d) s += c < 128 ? String.fromCharCode(c) : DOS[c] ?? '?'; return s; };
  function probenZeigen(an) {
    $('proben').hidden = !an; zu(); clearInterval(uhr);
    if (an) { zeichnen(true); uhr = setInterval(zeichnen, 700); }
    groesse(); $('canvas').focus();
  }

  /* --- Mehr (Handy), Lautstärke, Vollbild --- */
  const zu = () => { $('extras').classList.remove('auf'); $('mehr').setAttribute('aria-expanded', 'false'); };
  $('mehr').addEventListener('click', () => { const auf = $('extras').classList.toggle('auf'); $('mehr').setAttribute('aria-expanded', String(auf)); });
  document.addEventListener('pointerdown', e => { if (!e.target.closest('#extras, #mehr')) zu(); });
  $('laut').value = gemerkt('dsa-laut') ?? 80;
  $('laut').addEventListener('input', () => { merken('dsa-laut', $('laut').value); window.M?._dsa_web_set_volume(Number($('laut').value)); });
  $('laut').addEventListener('change', () => $('canvas').focus());
  $('vollbild').hidden = !document.fullscreenEnabled;   // iPhone: gibt es dort nicht
  $('vollbild').addEventListener('click', () => { zu(); (document.fullscreenElement ? document.exitFullscreen() : document.documentElement.requestFullscreen()).catch(e => console.warn('Vollbild', e)); $('canvas').focus(); });
  document.addEventListener('fullscreenchange', () => { $('vollbild').textContent = document.fullscreenElement ? 'Vollbild aus' : 'Vollbild'; });
  $('proben-auf').addEventListener('click', () => probenZeigen($('proben').hidden));
  $('proben-zu').addEventListener('click', () => probenZeigen(false));
  $('proben-leeren').addEventListener('click', () => { leeren(); zeichnen(true); });
  $('proben-csv').addEventListener('click', () => herunterladen('PROBEN.CSV', groesseLog() ? M.FS.readFile(pfad()) : new Uint8Array(0), 'text/csv'));
  for (const id of ['proben-held', 'proben-art']) $(id).addEventListener('change', () => zeichnen(true));
  $('proben-suche').addEventListener('input', () => zeichnen(true));
  // SDL hört am Fenster mit und schluckt Tasten: Was hier getippt wird, geht das Spiel nichts an
  for (const id of ['proben', 'extras']) for (const art of ['keydown', 'keyup', 'keypress']) $(id).addEventListener(art, e => e.stopPropagation());

  function starten(a) {
    eigen = !!a?.eigen; leeren();
    if (gemerkt('dsa-laut') !== null) M._dsa_web_set_volume(Number($('laut').value));
  }
  function beenden() { clearInterval(uhr); $('proben').hidden = true; zu(); if (document.fullscreenElement) document.exitFullscreen().catch(() => {}); }

  /* --- Spielstände als ZIP: je Satz (Schicksalsklinge, SPIELSTAND/<abenteuer>) alles zusammen, GAMES.NAM nennt die Plätze --- */
  const OBEN = /^(GAMES\.NAM|[^/]+\.(GAM|CHR))$/, STAND = n => OBEN.test(n) || /^SPIELSTAND\/[^/]+\/[^/]+$/.test(n), satz = n => n.includes('/') ? n.slice(0, n.lastIndexOf('/') + 1) : '';
  const imBrowser = () => abenteuerDateien(ORDNER).filter(d => STAND(d.name));
  function sichern() {
    const D = imBrowser(); if (!D.length) { melde('In diesem Browser liegen noch keine Spielstände.'); return; }
    const t = new Date(), z = n => String(n).padStart(2, '0');
    herunterladen(`Spielstaende_${t.getFullYear()}-${z(t.getMonth() + 1)}-${z(t.getDate())}.zip`, Zip.schreiben(D), 'application/zip');
    melde(`${D.length} Dateien mit Spielständen und Helden gesichert.`);
  }
  // Namen aus der ZIP auf die Ordnung im Browser bringen. Der Ordner mit GAMES.NAM (nicht unter SPIELSTAND) oder SPIELSTAND zählt als oben
  function einordnen(name) {
    const T = name.split('/'), i = T.findIndex(x => /^SPIELSTAND$/i.test(x));
    if (i >= 0) return T.length === i + 3 ? `SPIELSTAND/${T[i + 1]}/${T[i + 2]}` : null;
    return T.length <= 2 && OBEN.test(T.at(-1).toUpperCase()) ? T.at(-1).toUpperCase() : null;
  }
  async function einspielen(datei) {
    const Z = (await Zip.lesen(await datei.arrayBuffer(), n => !!einordnen(n))).map(d => ({ name: einordnen(d.name), daten: d.daten }));
    if (!Z.length) throw new Error(`In ${datei.name} liegen keine Spielstände.`);
    if (!await sperren()) { melde(BELEGT); return; }
    try {
      const alt = imBrowser(), voll = new Set(Z.filter(d => /(^|\/)GAMES\.NAM$/.test(d.name)).map(d => satz(d.name)));   // ganze Sätze ersetzen, sonst passten Plätze und Namen nicht zusammen
      const weg = alt.filter(d => voll.has(satz(d.name))), neu = new Map(Z.map(d => [d.name, d.daten]));
      const anders = alt.filter(d => neu.has(d.name) ? !gleich(neu.get(d.name), d.daten) : voll.has(satz(d.name)));
      if (anders.length) {
        const S = [...new Set(anders.map(d => satz(d.name)))].map(s => !s ? 'Die Schicksalsklinge' : /UEBERGABE/.test(s) ? 'abgelegte Helden' : s.split('/')[1]);
        if (!confirm(`Im Browser liegen andere Spielstände von: ${S.join(', ')}. Sie werden durch die aus ${datei.name} ersetzt.\n\nZum Behalten erst abbrechen und „Spielstände sichern“ wählen.`)) { melde('Nichts geändert.'); return; }
      }
      const legen = D => { for (const { name, daten } of D) { if (satz(name)) M.FS.mkdirTree(`${ORDNER}/${satz(name).slice(0, -1)}`); M.FS.writeFile(`${ORDNER}/${name}`, daten); } };
      const nehmen = D => { for (const { name } of D) if (M.FS.analyzePath(`${ORDNER}/${name}`).exists) M.FS.unlink(`${ORDNER}/${name}`); };
      try { nehmen(weg); legen(Z); await syncen(false); }
      catch (e) { nehmen(Z); legen(alt); throw new Error(`Der Browser konnte die Spielstände nicht speichern (${e?.message || e}). Es bleibt alles, wie es war.`); }
      zeigeListe(); melde(`${Z.length} Dateien mit Spielständen und Helden übernommen.`);
    } finally { entsperren(); }
  }
  const fehler = e => melde('Fehler: ' + (e?.message || e));
  $('staende-holen').addEventListener('click', () => BEREIT.then(sichern).catch(fehler));
  $('staende-wahl').addEventListener('change', e => { const z = e.target.files[0]; if (z) BEREIT.then(() => einspielen(z)).catch(fehler); e.target.value = ''; });

  /* --- Ziehen auf die Startseite: Spielordner, Dateien oder ZIP. Was in der ZIP liegt, entscheidet --- */
  const alle = async (e, vor = '') => {
    if (e.isFile) { const f = await new Promise((ok, f) => e.file(ok, f)); return [{ name: f.name, webkitRelativePath: vor + f.name, arrayBuffer: () => f.arrayBuffer() }]; }
    const r = e.createReader(), R = [];
    for (;;) { const T = await new Promise((ok, f) => r.readEntries(ok, f)); if (!T.length) break; for (const x of T) R.push(...await alle(x, `${vor}${e.name}/`)); }
    return R;
  };
  async function annehmen(D) {
    if (D.length === 1 && /\.zip$/i.test(D[0].name)) {
      const N = await Zip.namen(await D[0].arrayBuffer());
      if (!N.some(n => /(^|\/)SCHICK\.DAT$/i.test(n))) { if (N.some(n => /(^|\/)start\.abt$/.test(n))) return zipWaehlen(D[0]); if (N.some(einordnen)) return einspielen(D[0]); }
    }
    return einlesen(D);
  }
  const hier = e => !$('start').hidden && [...(e.dataTransfer?.types || [])].includes('Files');
  addEventListener('dragover', e => { if (hier(e)) { e.preventDefault(); $('start').classList.add('ziehen'); } });
  addEventListener('dragleave', e => { if (!e.relatedTarget) $('start').classList.remove('ziehen'); });
  addEventListener('drop', e => {
    if (!hier(e)) return; e.preventDefault(); $('start').classList.remove('ziehen');
    const E = [...e.dataTransfer.items].map(i => i.webkitGetAsEntry?.()).filter(Boolean), F = [...e.dataTransfer.files];   // sofort lesen, danach ist dataTransfer leer. Einträge nur für Ordner: Safari kann einzelne Dateien darüber nicht immer lesen
    BEREIT.then(async () => annehmen(E.some(x => x.isDirectory) ? (await Promise.all(E.map(x => alle(x)))).flat() : F)).catch(fehler);
  });

  return { starten, beenden, annehmen, einspielen };
})();
