// Kern der Erweiterung, ohne VS Code: Wörter, Vorschläge, Hilfe, eigene Namen, Meldungen der Prüfung.
// Getestet mit: node editor/vscode/test/kern_test.js. Läuft auch im Browser (Editor der Browser-Fassung, web/seite/editor.js): dort ohne fs
'use strict';
const fs = typeof require === 'function' ? require('fs') : null;
const path = typeof require === 'function' ? require('path') : { join: (...p) => p.join('/').replace(/\/+/g, '/'), dirname: p => p.replace(/\/[^/]*$/, '') || '/' };

const BUCHSTABE = 'A-Za-z0-9_äöüÄÖÜß', WORT = `[${BUCHSTABE}]+`;
const ascii = s => s.toLowerCase().replace(/ä/g, 'ae').replace(/ö/g, 'oe').replace(/ü/g, 'ue').replace(/ß/g, 'ss');   // so vergleicht auch das Spiel
const fassung = s => { const m = /^(\d+)\.(\d+)$/.exec(s || ''); return m ? +m[1] * 100 + +m[2] : 0; };

// Stichwörter der Sprache, Kurzbeschreibung aus docs/dsa-script/sprache.md und welt.md
const STICHWORT = {
  tempo: 'im `weg`: schneller oder langsamer in Prozent, -50 bis 100, `tempo -20`', überfälle: 'im `weg`: Prozent je Tag für einen Überfall mit 5 bis 10 Gegnern, 0 bis 85', ueberfaelle: 'wie `überfälle`', proviant: 'in der `truhe`: Proviant für die Gruppe',
  wenn: 'Nur wenn die Bedingung stimmt, läuft der eingerückte Teil darunter. Weiter geht es mit `sonst wenn` und `sonst`', sonst: 'läuft, wenn die Bedingung bei `wenn` nicht stimmt', für: 'Schleife: `für jeden held` oder `für i von 0 bis 6`', jeden: 'in `für jeden held`: alle lebenden Helden der Gruppe',
  von: '`für i von 0 bis 6`, im `weg`: `von ort nach ort`', bis: '`für i von 0 bis 6`, `wiederhole` … `bis bedingung`', solange: 'Schleife, prüft vor jedem Durchlauf', wiederhole: 'Schleife bis `bis bedingung`, prüft nach jedem Durchlauf',
  abbruch: 'verlässt die Schleife', weiter: 'nächster Durchlauf der Schleife', zurück: 'beendet Funktion oder Block, mit Ergebnis: `zurück 1`', bleibt_draußen: 'im Block `gebäude`: beendet ihn, die Gruppe bleibt vor dem Haus. Ohne diese Zeile geht sie danach hinein. Bei der Art `sonder` bleibt sie immer draußen', nichts: 'tut nichts, für leere Blöcke', und: 'beides wahr', oder: 'eines wahr', nicht: 'verneint',
  wahl: '`wahl(bedingung, dann, sonst)`: wählt einen Wert, nur der passende Teil wird berechnet', wahr: 'Ja, als Zahl 1', falsch: 'Nein, als Zahl 0', einmal: 'nach `stelle` oder `gebäude "Name"`: nur beim ersten Betreten',
  nenne: 'eigener Name für ein Ding des Spiels: `nenne mein_oger = monster.oger`. Danach steht `mein_oger` überall, wo `monster.oger` stehen kann, mit derselben Hilfe und Prüfung. Für Zahlen gibt es `zahl`',
  merker: 'merkt sich eine Zahl, auch im Spielstand. Ohne Angabe beginnt er mit 0, also „nein“. Für alles, was die Geschichte sich merken muss: `merker auftrag`, `merker preis = 5`, mehrere auf einmal: `merker tür[4] = 1, 2`', variable: 'wird **nicht** gespeichert, beginnt nach Laden wieder mit dem Anfangswert', zahl: 'gibt einer festen Zahl einen Namen: `zahl preis = 20`',
  funktion: 'eigener Befehl: `funktion name(a, b)`, Ergebnis mit `zurück`', ort: 'Ort der eigenen Welt: `ort name "Aufschrift", x, y`', kreuzung: 'Kreuzung der eigenen Welt: `kreuzung name "Aufschrift", x, y`', weg: 'Weg der eigenen Welt: `weg name`, darin `von … nach …`, `länge`',
  dungeon: 'eigener Dungeon: `dungeon name "karte"` (Karte in karte.json)', bei: 'Block für ein Ereignis, also etwas, das im Spiel passiert: `bei zeit_tag`. Nach `bei ` zeigt Strg+Leertaste alle', stelle: 'Block beim Betreten eines Felds (Ort, Dungeon) oder nach Meilen (Weg), mit `einmal` nur beim ersten Mal',
  truhe: 'Truhe im Dungeon: `truhe ebene,x,y` oder `truhe marke`', gebäude: 'im Ort: läuft, bevor sich das Haus öffnet. `bleibt_draußen` = die Gruppe geht nicht hinein', ankunft: 'an der Kreuzung: beim Ankommen', schritt: 'im Dungeon: nach jedem Schritt',
  kampftext: 'im Dungeon: vor jedem Kampf, `kampftext (kampf)`', eingang: 'im Dungeon, Pflicht: `eingang ebene,x,y, blick`', ausgang: 'im Dungeon: wer das Feld betritt, verlässt den Dungeon', wände: 'Wände im Dungeon (`holz`, `marmor`, `stein`), mit eigenen PNG: `wände marmor ressourcen.wand`. Als Block darunter: wählt während des Spiels, `zurück "marmor"`', häuser: 'im `ort`, als Block: welcher eigene Häusersatz gerade gilt, `zurück "ordner"`. Sonst gilt `"häuser"` aus dem Stadtplan',
  abblenden: 'im Dungeon: Bild beim Betreten langsam aufblenden', plan: 'im Ort: Stadtplan, `plan "datei"`', beginn: 'Anfang eines neuen Spiels: `beginn ort, x, y, blick`', lade: 'lädt eine weitere Datei: `lade "thorwal"` für skripte/thorwal.abt. Nur in start.abt',
  dsa_script: '**Pflicht**: Fassung der Sprache, `dsa_script 0.9`', abenteuer: '**Pflicht** in start.abt: `abenteuer "Titel"`', kürzel: 'kurzer Name des Abenteuers, etwa `kürzel al_anfa`. Darunter kennen andere Abenteuer seine Gegenstände. Ohne die Zeile kommt er aus dem Titel', version: 'Version des Abenteuers, ohne die Zeile 1', stufe: 'für Helden ab dieser Stufe, `stufe 3`, ohne die Zeile 1. Zu schwache Helden bekommen beim Start eine Warnung', umstellung: 'Block: bringt alte Spielstände auf diese Version, `umstellung 2`',
  nutzt: '`nutzt intern`: erlaubt die inneren Befehle, ohne Zusage', ergänzt: 'baut auf einem anderen Abenteuer auf: `ergänzt "schicksalsklinge"`', inhalt: 'Inhalt einer Truhe: `inhalt kiste = gegenstände.seil, …`',
  gegenstand: 'eigener Gegenstand: `gegenstand name "Name im Spiel"`, darin `wie gegenstände.…`', kennt: 'Gegenstand eines anderen Abenteuers', begleiter: 'eigener Begleiter: `begleiter name "Name"`', monster: 'eigenes Monster: `monster name "Name"`',
  beute: 'in der Truhe: Block, läuft beim Öffnen', schloss: 'in der Truhe: wie schwer das Schloss ist (0 = normal, darüber schwerer), oder der passende Schlüssel `schlüssel.…`', öffnen: 'in der Truhe: fertiges Teil, etwa `dietrich`', falle: 'in der Truhe: fertiges Teil, etwa `gift`', ohne_weg: 'nur für die Prüfung: in `truhe`, `stelle`, `ort` oder `kreuzung`. Dass vom Eingang oder Beginn kein Weg dorthin führt (bei einer Kreuzung: nicht weiter), ist Absicht, etwa weil das Skript den Weg erst im Spiel öffnet. Den Grund als Kommentar dahinter: `ohne_weg   # öffnet der Hebel`. Gibt es doch einen Weg, meldet die Prüfung, dass `ohne_weg` unnötig ist', wie: 'im Gegenstand, Pflicht: Vorbild `wie gegenstände.kristall`',
  benutzbar: 'im Gegenstand: Benutzen fragt das Skript (`bei gegenstand_benutzt`)', länge: 'im Weg: Meilen', über: 'im Weg: Punkte auf der Karte', gelände: 'im Weg: `straße`, `wald`, `hügel`, `gebirge`, `wildnis`', nach: 'im Weg: `von ort nach ort`',
};

// „Mehr dazu“ in der Hilfe: Seite der Anleitung je Stichwort
const ANLEITUNG = 'https://github.com/Ralf1108/Schicksalsschmiede/blob/modularisierung/docs/dsa-script/';
const SEITE = {
  'sprache.md#in-blöcken': ['Die Sprache', 'wenn sonst für jeden solange wiederhole abbruch weiter zurück nichts und oder nicht wahl'],
  'sprache.md#außerhalb-von-blöcken': ['Die Sprache', 'merker variable zahl nenne funktion beginn lade dsa_script abenteuer inhalt'],
  'sprache.md#dungeon': ['Dungeons', 'dungeon eingang ausgang kampftext schritt abblenden wände'], 'sprache.md#truhen': ['Truhen', 'truhe schloss öffnen falle beute'],
  'welt.md': ['Eigene Welt', 'ort kreuzung weg gebäude ankunft plan länge über gelände häuser'], 'ereignisse.md': ['Ereignisse', 'bei'], 'spielstaende.md': ['Versionen und Spielstände', 'version umstellung'],
  'gegenstaende-figuren.md': ['Gegenstände und Figuren', 'gegenstand begleiter monster kennt kürzel wie benutzbar'], 'sprache.md#felder-mit-namen': ['Felder mit Namen', 'stelle'],
};
const mehrDazu = k => { const s = Object.entries(SEITE).find(([, [, w]]) => w.split(' ').includes(k)); return s ? `\n\n[Mehr dazu: ${s[1][0]}](${ANLEITUNG}${encodeURI(s[0])})` : ''; };
function beispiel(art, name, L) { const b = L.beispiele?.[art]?.[ascii(name)]; return b ? '\n\n**Beispiel**\n```dsa-script\n' + b + '\n```' : ''; }   // aus hilfe/beispiele.txt

/* --- Befehlsliste (befehle.json, erzeugt von Nativ/tools/skript_tabellen.py) --- */
function liste(datei = path.join(__dirname, 'befehle.json')) {   // datei: Pfad oder schon gelesene befehle.json
  const d = typeof datei === 'object' ? datei : JSON.parse(fs.readFileSync(datei, 'utf8')), nach = L => { const m = new Map(); for (const e of L) { const k = ascii(e.name); if (!m.has(k)) m.set(k, []); m.get(k).push(e); } return m; };
  const gruppen = new Map(Object.keys(d.namen).map(g => [ascii(g), g]));
  return { ...d, befehl: nach(d.befehle), merkerNach: nach(d.merker), ereignis: nach(d.ereignisse), teil: nach(d.truhenteile), gruppen };
}
const gilt = (e, info) => (!e.intern || info.intern) && fassung(e.ab) <= info.fassung && (!e.bis || info.fassung <= fassung(e.bis));
const finde = (m, wort, info) => { const L = m.get(ascii(wort)) || []; return L.find(e => gilt(e, info)) || L[0]; };

/* --- das Abenteuer im Ordner: Fassung, nutzt intern, eigene Namen --- */
const KOPF = new RegExp(`^(merker|variable|zahl|nenne|funktion|ort|kreuzung|weg|dungeon|gegenstand|begleiter|monster|inhalt)\\s+(${WORT})(\\s*\\([^)]*\\))?([^#]*)(#.*)?$`);
function abenteuer(ordner, texte, offen) {   // texte: {name: Inhalt} statt der Dateien im Ordner; offen: Map Name -> Text, ungespeichert im Editor
  const lies = n => texte ? texte[n] : offen?.get(n) ?? fs.readFileSync(path.join(ordner, n), 'utf8');
  const info = { ordner, fassung: 9, intern: false, eigene: [], dateien: [], zeilen: {}, json: {}, texte: new Map(), namen: new Map(), ressourcen: new Map(), sprachen: {} };
  let namen = [], alle = [];
  try {
    alle = texte ? Object.keys(texte) : fs.readdirSync(ordner);
    if (!texte) for (const u of ['skripte', 'orte', 'allgemein']) try { alle.push(...fs.readdirSync(path.join(ordner, u)).map(n => `${u}/${n}`)); } catch { /* fehlt */ }   // weitere Skripte in skripte/, Karten in orte/, feste JSON-Dateien in allgemein/
    namen = alle.filter(n => n.endsWith('.abt') && (!n.includes('/') || /^skripte\/[^/]+$/.test(n))).sort((a, b) => (b === 'start.abt') - (a === 'start.abt') || a.localeCompare(b)); } catch { return info; }
  // eigene Aussehen von Häusern: Ordner in bilder/gebaeude/ mit HOUSEn_00.png
  info.aussehen = texte ? [...new Set(Object.keys(texte).map(n => /^bilder\/gebaeude\/([^/]+)\/HOUSE[1-4]_00\.png$/i.exec(n)?.[1]).filter(Boolean))]
    : (() => { try { return fs.readdirSync(path.join(ordner, 'bilder', 'gebaeude')).filter(d => { try { return fs.readdirSync(path.join(ordner, 'bilder', 'gebaeude', d)).some(f => /^HOUSE[1-4]_00\.png$/i.test(f)); } catch { return false; } }); } catch { return []; } })();
  for (const n of alle) {   // JSON-Dateien in orte/ und allgemein/: Zeilen für die Verweise, dazu texte_de.json, Übersetzungen und namen.json
    if (!/^(orte|allgemein)\/[^/]+\.json$/.test(n)) continue;   // nicht andere/ (Lösung, Tests) und meta/ (versionen, nutzung)
    let roh; try { roh = lies(n); } catch { continue; }
    if (typeof roh !== 'string') continue;
    const z = roh.split(/\r?\n/); info.json[n] = z;
    const s = /^allgemein\/texte_(\w+)\.json$/.exec(n); if (!s && n !== 'allgemein/namen.json' && n !== 'allgemein/ressourcen.json') continue;
    try {
      const J = JSON.parse(roh);
      for (const [k, v] of Object.entries(J)) if (k !== 'notiz' && typeof v === 'string') {
        const e = { name: k, text: v, zeile: z.findIndex(l => l.includes(JSON.stringify(k))) + 1 };
        if (n === 'allgemein/ressourcen.json') info.ressourcen.set(ascii(k), { ...e, text: v.replace(/\\/g, '/') });
        else if (!s) info.namen.set(ascii(k), e); else if (s[1] === 'de') info.texte.set(ascii(k), e); else (info.sprachen[s[1]] ??= new Map()).set(ascii(k), v);
      }
    } catch { /* kaputtes JSON meldet die Prüfung */ }
  }
  for (const n of namen) {
    const t = lies(n), z = t.split(/\r?\n/); info.dateien.push(n); info.zeilen[n] = z;
    if (n === 'start.abt') { const v = /^dsa_script\s+(\d+\.\d+)/m.exec(t); if (v) info.fassung = fassung(v[1]); info.intern = /^nutzt\s+intern\b/m.test(t); }
    z.forEach((s, i) => {
      const m = KOPF.exec(s); if (!m) return;
      info.eigene.push({ art: m[1], name: m[2], angaben: m[3] ? m[3].trim().slice(1, -1).split(',').map(x => x.trim()).filter(Boolean) : null, zeile_text: s.replace(/\s*#.*$/, '').trim(), kommentar: (m[5] || '').slice(1).trim(), datei: n, zeile: i + 1 });
    });
  }
  return info;
}
const GRUPPE_EIGEN = { gegenstand: 'gegenstaende', begleiter: 'begleiter', monster: 'monster' };
const eigen = (info, wort) => info.eigene.find(e => ascii(e.name) === ascii(wort));

/* --- Vorschläge: vor = Text der Zeile bis zum Cursor, leer = ausgelöst durch ein Leerzeichen --- */
/* Blöcke, in denen nur bestimmte Zeilen gelten (Nativ/abenteuer/skript.c: gegenstand_block, begleiter_block, monster_block) */
const BLOCKZEILEN = {
  gegenstand: [['wie', 'Pflicht: Bild, Art und Werte von diesem Gegenstand des Spiels', 'wie gegenstände.'], ['gewicht', 'Gewicht in Unzen'], ['preis', 'Preis in Hellern'], ['genus', 'grammatisches Geschlecht des Namens: männlich, weiblich oder sächlich, für „der, die, das“ in den Sätzen des Spiels', 'genus '], ['benutzbar', 'Benutzen fragt das Skript: bei gegenstand_benutzt', 'benutzbar'], ['icon', 'eigenes Bild 16 × 16 aus ressourcen.json', 'icon ressourcen.']],
  begleiter: [['wie', 'Pflicht: Werte, Talente, Zauber und Ausrüstung von dieser Vorlage', 'wie vorlagen.'], ['gesicht', 'Pflicht: Porträt', 'gesicht gesichter.'], ['geschlecht', 'männlich oder weiblich'], ['stufe', '1 bis 20'], ['le', 'Lebensenergie 1 bis 200'], ['ae', 'Astralenergie 0 bis 200'],
    ...['mu Mut', 'kl Klugheit', 'ch Charisma', 'ff Fingerfertigkeit', 'ge Gewandtheit', 'in Intuition', 'kk Körperkraft'].map(x => [x.slice(0, 2), x.slice(3) + ', 1 bis 30'])],
  monster: [['wie', 'Pflicht: Figur, Angriffe, Zauber und alles Übrige von diesem Monster des Spiels', 'wie monster.'], ['le', 'Lebensenergie, auch gewürfelt: 3W20+40'], ['ae', 'Astralenergie, auch gewürfelt'], ['mr', 'Magieresistenz, auch gewürfelt: 2W6'], ['at', 'Attacke'], ['pa', 'Parade'], ['rs', 'Rüstungsschutz'], ['bp', 'Bewegungspunkte im Kampf'], ['tp', 'Trefferpunkte eines Schlags, gewürfelt: 1W6+2'], ['ap', 'Abenteuerpunkte beim ersten Sieg über diese Art'], ['genus', 'grammatisches Geschlecht des Namens: männlich, weiblich oder sächlich, für „die Spinnenmutter greift an“', 'genus '], ['beute', 'Gegenstände, die nach jedem gewonnenen Kampf mit diesem Monster bereitliegen, mehrere mit Komma', 'beute gegenstände.']],
};
BLOCKZEILEN.kennt = BLOCKZEILEN.gegenstand;
// In welchem dieser Blöcke steht Zeile nr? -> 'monster', 'begleiter', 'gegenstand', 'kennt' oder null
function blockVon(zeilen, nr) {
  if (!/^\s+\S|^\s+$/.test(zeilen[nr] || '')) return null;
  for (let i = nr - 1; i >= 0; i--) {
    const z = zeilen[i]; if (/^\s*(#.*)?$/.test(z)) continue;
    const m = /^(monster|begleiter|gegenstand|kennt)\s/.exec(z); if (m) return m[1];
    if (/^\S/.test(z)) return null;
  }
  return null;
}
function vorschlaege(vor, info, L, leer = false, block = null, wo = null) {   // wo = {datei, zeile ab 0}: für die Marken nach stelle und truhe
  const st = new RegExp(`^\\s+(?:(stelle|truhe|eingang|ausgang)\\s+|.*(?<![${BUCHSTABE}.])(springe|flucht_nach|kartenfeld_setze)\\s+|.*(?<![${BUCHSTABE}.])(kartenfeld)\\()(${WORT})?$`).exec(vor), Z = wo && info.zeilen[wo.datei];
  if (st && Z) {   // Marken der Karte des Orts oder Dungeons
    const k = oben(Z, wo.zeile), o = k >= 0 && orteMitKarte(info).find(x => x.e.datei === wo.datei && x.e.zeile === k + 1);
    if (o) {
      const L2 = [], da = new Set(/^(stelle|truhe)$/.test(st[1] || '') && markenIn(info, o.karte).size ? Z.map(s => (/^\s+(stelle|truhe)\s+([^\s#,]+)/.exec(s) || [])[2]).filter(Boolean).map(ascii) : []);
      for (const m of markenIn(info, o.karte).values()) { L2.push({ label: m.name, art: 'name', detail: (m.buchstabe ? `Feld ${m.buchstabe}` : 'Feld') + (m.pos ? `, ${m.pos.join(', ')}` : '') + (da.has(ascii(m.name)) ? ', hat schon einen Block' : ''), doku: markeHilfe(info, { ort: o.e.name, karte: o.karte, marke: m }) }); }
      if (L2.length) return { teil: st[4] || '', liste: L2 };
    }
  }
  const R = [], gp = new RegExp(`(${WORT})\\.(${WORT})?$`).exec(vor);
  if (gp && TABELLE[ascii(gp[1])]) {   // texte.|, namen.| und ressourcen.| : aus texte_de.json, namen.json und ressourcen.json
    for (const e of tabelle(info, gp[1]).values()) R.push({ label: e.name, art: 'text', detail: e.text.slice(0, 60), doku: e.text });
    return { teil: gp[2] || '', liste: R };
  }
  if (gp && ascii(gp[1]) === 'kaempfe' && !info.intern) {   // kämpfe.| : Kämpfe mit "name" aus den Karten und kaempfe.json
    for (const k of kampfNamen(info).values()) R.push({ label: k.name, art: 'name', detail: k.gegner, doku: kampfHilfe(k) });
    return { teil: gp[2] || '', liste: R };
  }
  if (gp) {   // gegenstände.| : die Namen der Gruppe
    const g = L.gruppen.get(ascii(gp[1]));
    if (!g) {   // wer.| : die Werte eines Helden, wer ist der Name, der ihn hält
      for (const m of L.merker) if (/^held\./.test(m.name) && m.anzahl[0] === 7 && gilt(m, info)) R.push({ label: m.name.slice(5), art: 'merker', detail: `Wert eines Helden${m.anzahl[1] > 1 ? ', mit [...]' : ''}${m.lesen ? ', nur lesen' : ''}`, doku: m.text });
      return { teil: gp[2] || '', liste: R };
    }
    for (const [n, w, intern] of L.namen[g]) if (!intern || info.intern) R.push({ label: n, art: 'name', detail: `${g}.${n} = ${w}`, doku: inhaltHilfe(g, n, w, L, {}) || undefined, voll: `${g}.${n}` });   // ohne Bilder; die volle Hilfe mit Werten und Bildern holen die Editoren erst für den markierten Vorschlag (voll)
    for (const e of info.eigene) if (GRUPPE_EIGEN[e.art] === ascii(g)) R.push({ label: e.name, art: 'eigen', detail: e.zeile_text, doku: e.kommentar, voll: e.name });
    return { teil: gp[2] || '', liste: R };
  }
  if (new RegExp(`^\\s*bei\\s+(${WORT})?$`).test(vor)) {
    for (const e of L.ereignisse) if (gilt(e, info)) R.push({ label: e.name, art: 'ereignis', detail: e.nummer ? `mit ${e.nummer_text || e.nummer}` : '', doku: e.wann + beispiel('ereignis', e.name, L) });
    return { liste: R };
  }
  if (new RegExp(`^\\s*(öffnen|oeffnen|falle)\\s+(${WORT})?$`).test(vor)) {
    for (const e of L.truhenteile) if (gilt(e, info)) R.push({ label: e.name, art: 'teil', doku: e.text });
    return { liste: R };
  }
  if (leer) return { liste: [] };   // nach einem Leerzeichen nur bei den Fällen oben
  if (block && BLOCKZEILEN[block] && new RegExp(`^\\s*(${WORT})?$`).test(vor)) {   // im Block: nur seine Zeilen
    for (const [n, d, snippet] of BLOCKZEILEN[block]) R.push({ label: n, art: 'stichwort', detail: `in ${block}`, doku: d, snippet: snippet || n + ' ' });
    return { liste: R };
  }
  const anfang = new RegExp(`^\\s*(${WORT})?$`).test(vor), gesehen = new Set();
  for (const e of L.befehle) {
    if (!gilt(e, info) || gesehen.has(ascii(e.name))) continue; gesehen.add(ascii(e.name));
    const a = e.angaben.slice(0, e.pflicht).map((x, i) => `\${${i + 1}:${x.replace(/[$}\\]/g, '')}}`);
    R.push({ label: e.name, art: 'befehl', detail: signatur(e).text + (e.ergebnis ? ' → ' + e.ergebnis : ''), doku: e.text + beispiel('befehl', e.name, L),
      snippet: anfang ? e.name + (a.length ? ' ' + a.join(', ') : '') : `${e.name}(${a.join(', ')})` });
  }
  for (const e of L.merker) if (gilt(e, info) && !gesehen.has(ascii(e.name))) { gesehen.add(ascii(e.name)); R.push({ label: e.name, art: 'merker', detail: e.lesen ? 'Merker des Spiels, nur lesen' : 'Merker des Spiels', doku: e.text }); }
  for (const [k, d] of Object.entries(STICHWORT)) if (!gesehen.has(ascii(k))) { gesehen.add(ascii(k)); R.push({ label: k, art: 'stichwort', doku: d + beispiel('stichwort', k, L) }); }
  for (const g of Object.keys(L.namen)) if (L.namen[g].some(x => !x[2] || info.intern)) R.push({ label: g + '.', art: 'gruppe', detail: `feste Namen, ${L.namen[g].length}`, nochmal: true });
  if (info.texte.size) R.push({ label: 'texte.', art: 'gruppe', detail: `Texte aus texte_de.json, ${info.texte.size}`, nochmal: true });
  if (info.namen.size) R.push({ label: 'namen.', art: 'gruppe', detail: `Namen aus namen.json, ${info.namen.size}`, nochmal: true });
  if (!info.intern && kampfNamen(info).size) R.push({ label: 'kämpfe.', art: 'gruppe', detail: `Kämpfe des Abenteuers, ${kampfNamen(info).size}`, nochmal: true });
  if (info.ressourcen.size) R.push({ label: 'ressourcen.', art: 'gruppe', detail: `Bilder aus ressourcen.json, ${info.ressourcen.size}`, nochmal: true });
  for (const e of info.eigene) if (!GRUPPE_EIGEN[e.art] && !gesehen.has(ascii(e.name))) {
    gesehen.add(ascii(e.name));
    const a = (e.angaben || []).map((x, i) => `\${${i + 1}:${x}}`);
    R.push({ label: e.name, art: 'eigen', eigen: e.art, detail: e.zeile_text, doku: e.kommentar + (e.kommentar ? '\n\n' : '') + `${e.datei}, Zeile ${e.zeile}`, voll: e.name,
      snippet: e.art === 'funktion' ? (anfang ? e.name + (a.length ? ' ' + a.join(', ') : '') : `${e.name}(${a.join(', ')})`) : undefined });
  }
  return { liste: R };
}

/* --- Signatur eines Befehls: Text und Lage der Angaben darin --- */
function signatur(e) {
  let t = e.name + '(';
  const teile = [];
  e.angaben.forEach((a, i) => {
    if (i === e.pflicht) t += i ? ' [, ' : '[';
    else if (i) t += ', ';
    teile.push([t.length, t.length + a.length]); t += a;
  });
  if (e.pflicht < e.angaben.length) t += ']';
  return { text: t + ')', teile };
}

/* --- welcher Befehl, welche Angabe: f(a, b|  oder  ausgabe a, b| --- */
function aufruf(vor, L, info) {
  let tief = 0, i, im_text = false, komma = 0;
  for (i = vor.length - 1; i >= 0; i--) {
    const c = vor[i];
    if (c === '"') { im_text = !im_text; continue; }
    if (im_text) continue;
    if (c === ')') tief++;
    else if (c === '(') { if (!tief) break; tief--; }
    else if (c === ',' && !tief) komma++;
  }
  let name;
  if (i >= 0) name = new RegExp(`(${WORT})\\s*$`).exec(vor.slice(0, i))?.[1];
  else name = new RegExp(`^\\s*(${WORT})\\s+(?![=:])`).exec(vor)?.[1];   // Befehl ohne Klammern am Zeilenanfang
  if (!name) return null;
  const e = finde(L.befehl, name, info);
  if (e) return { befehl: e, aktiv: komma };
  const f = eigen(info, name);
  return f && f.art === 'funktion' ? { befehl: { name: f.name, angaben: f.angaben || [], pflicht: (f.angaben || []).length, text: f.kommentar, ergebnis: '' }, aktiv: komma } : null;
}

/* --- Hilfe zum Wort unter der Maus, als Markdown --- */
function hilfe(wort, zeile, info, L, wo) {   // wo = {datei, zeile (ab 0), spalte (ab 0)}: Stelle des Worts, für text(n) der Schicksalsklinge; {json} in einer Karte
  const mk = markeVon(wort, info, wo); if (mk) return markeHilfe(info, mk, wo);
  const p = wort.split('.');
  if (p.length > 1 && TABELLE[ascii(p[0])]) {
    const e = tabelle(info, p[0]).get(ascii(p.slice(1).join('.'))), datei = TABELLE[ascii(p[0])], n = verweise(wort, info).filter(v => v.datei !== 'allgemein/' + datei).length;
    if (!e) return `**${wort}**\n\nsteht nicht in ${datei}`;
    if (ascii(p[0]) === 'ressourcen') {   // Datei oder Ordner, mit Vorschau, wenn der Editor sie zeigen kann (info.bildUrl)
      const url = /\.png$/i.test(e.text) && info.bildUrl?.(e.text);
      return `**${wort}**\n\n\`${e.text}\`` + (url ? `\n\n![${e.text}](${url})` : '') + `\n\n${datei}, Zeile ${e.zeile}. ${n === 1 ? 'Eine Stelle nennt sie' : n ? n + ' Stellen nennen sie' : 'Nirgends benutzt'}, alle zeigt Umschalt+F12, umbenennen F2.`;
    }
    return `**${wort}**\n\n${zitat(e.text)}` + (ascii(p[0]) === 'texte' ? Object.entries(info.sprachen).map(([s, m]) => m.has(ascii(e.name)) ? `\n\n*${s}:* ${zitat(m.get(ascii(e.name)))}` : '').join('') : '') +
      `\n\n${datei}, Zeile ${e.zeile}. ${n === 1 ? 'Eine Stelle nennt ihn' : n ? n + ' Stellen nennen ihn' : 'Nirgends benutzt'}, alle zeigt Umschalt+F12, umbenennen F2.`;
  }
  if (p.length === 2 && /^geb(ä|ae)udearten$/.test(p[0])) {
    const g = gebaeudearten(info).get(ascii(p[1])); if (!g) return `**${wort}**\n\nsteht nicht in allgemein/gebaeudearten.json`;
    return `**Gebäudeart ${g.name}**\n\nwie \`${g.wie || '?'}\`, ${aussehenText(g.aussehen, info)}\n\nallgemein/gebaeudearten.json, Zeile ${g.zeile}. Im Stadtplan: \`"art": "gebäudearten.${g.name}"\``;
  }
  if (p.length === 2 && ascii(p[0]) === 'kaempfe' && !info.intern) { const k = kampfNamen(info).get(ascii(p[1])); return k ? kampfHilfe(k) : `**${wort}**\n\nsteht in keiner Karte und nicht in allgemein/kaempfe.json`; }
  if (p.length === 2 && p[0] === 'aussehen' && AUSSEHEN[ascii(p[1])]) return `**${wort}**\n\n${AUSSEHEN[ascii(p[1])]}. Die vier Häuser des Spiels sind gleich groß, sie unterscheiden sich nur im Bild.\n\n[Gebäudearten und Aussehen](${ANLEITUNG}daten.md#gebäudearten-und-aussehen)`;
  const o = wo && originalHilfe(wort, zeile, info, L, wo); if (o) return o;
  if (p.length > 1) {
    const g = L.gruppen.get(ascii(p[0]));
    const hw = !g && finde(L.merkerNach, 'held.' + p[p.length - 1], info);   // wer.le: Wert des Helden, den wer hält
    if (hw && hw.anzahl[0] === 7) { const t = p.slice(0, -1).join('.'); return `**Wert eines Helden: \`${t}.${hw.name.slice(5)}${hw.anzahl[1] > 1 ? '[...]' : ''}\`**${hw.lesen ? ', nur lesen' : ''}\n\n${hw.text}\n\n\`${t}\` hält den Helden, zum Beispiel aus \`für jeden ${t}\` oder \`${t} = wähle_held(...)\`.${hinweise(hw, info)}`; }
    if (g) {
      const n = L.namen[g].find(x => ascii(x[0]) === ascii(p.slice(1).join('.')));
      if (n) { const x = inhaltHilfe(g, n[0], n[1], L, info); return `**${g}.${n[0]}** = ${n[1]}${n[2] ? '\n\ninnerer Name, braucht `nutzt intern`' : ''}` + (x ? '\n\n' + x : ''); }
      const e = eigen(info, p[p.length - 1]); if (e && GRUPPE_EIGEN[e.art] === ascii(g)) return eigenHilfe(e, info);
      return null;
    }
    const e = eigen(info, p[0]); if (e) return eigenHilfe(e, info);   // grab.harun: Marke eines eigenen Dungeons
    return null;
  }
  if (new RegExp(`^\\s*bei\\s+${wort}\\b`).test(zeile)) { const e = finde(L.ereignis, wort, info); if (e) return ereignisHilfe(e) + beispiel('ereignis', e.name, L); }
  const b = finde(L.befehl, wort, info); if (b) return befehlHilfe(b, info, L);
  const m = finde(L.merkerNach, wort, info); if (m) return `**Merker \`${/^held\./.test(m.name) && m.anzahl[0] === 7 ? 'wer.' + m.name.slice(5) + (m.anzahl[1] > 1 ? '[j]' : '') : m.name + (m.anzahl[1] > 1 ? '[i, j]' : m.anzahl[0] > 1 ? '[i]' : '')}\`**${m.lesen ? ', nur lesen' : ''}\n\n${m.text}${hinweise(m, info)}`;
  const t = finde(L.teil, wort, info); if (t && /^\s*(öffnen|oeffnen|falle)\b/.test(zeile)) return `**${t.name}** (fertiges Teil einer Truhe)\n\n${t.text}`;
  const e = eigen(info, wort);
  if (e && e.art === 'nenne') { const v = /=\s*([^\s#]+)/.exec(e.zeile_text || ''), h = v && hilfe(v[1], '', info, L); return `**${e.name}** = \`${v ? v[1] : '?'}\`, eigener Name aus ${e.datei}, Zeile ${e.zeile}` + (h ? '\n\n' + h : ''); }
  if (e) return eigenHilfe(e, info);
  const bz = blockzeileHilfe(wort, zeile, info, wo); if (bz) return bz;
  const k = Object.keys(STICHWORT).find(k => ascii(k) === ascii(wort)); if (k) return `**${k}**\n\n${STICHWORT[k]}` + beispiel('stichwort', k, L) + mehrDazu(k);
  return null;
}
// Zeile in einem Block monster, begleiter, gegenstand oder kennt: le, at, genus …; ohne bekannten Block alle Bedeutungen
function blockzeileHilfe(wort, zeile, info, wo) {
  if (!new RegExp(`^\\s+${wort}(\\s|$)`).test(zeile || '')) return null;
  const Z = wo && info?.zeilen?.[wo.datei], block = Z ? blockVon(Z, wo.zeile) : null;
  const t = (block ? [block] : ['monster', 'begleiter', 'gegenstand']).map(b => [b, (BLOCKZEILEN[b] || []).find(z => z[0] === wort)]).filter(x => x[1]);
  if (!t.length) return null;
  return `**${wort}**\n\n` + t.map(([b, z]) => (t.length > 1 ? `im Block \`${b}\`: ` : '') + z[1]).join('\n\n');
}
const hinweise = (e, info) => (e.ab && e.ab !== '0.9' ? `\n\nab dsa_script ${e.ab}` : '') + (e.bis ? `\n\nnur bis dsa_script ${e.bis}` : '') + (e.intern ? '\n\ninnerer Befehl: braucht `nutzt intern`, ohne Zusage' : '') + (fassung(e.ab) > info.fassung ? `\n\n**Gibt es in dsa_script ${info.fassung / 100 | 0}.${info.fassung % 100} noch nicht.**` : '');
function befehlHilfe(e, info, L) { return '```\n' + signatur(e).text + (e.ergebnis ? ' → ' + e.ergebnis : '') + '\n```\n' + e.text + beispiel('befehl', e.name, L) + (e.gruppe ? `\n\n*${e.gruppe}*` : '') + hinweise(e, info); }
function ereignisHilfe(e) {
  return `**bei ${e.name}**${e.nummer ? ` *${e.nummer_text || e.nummer}*` : ''}\n\n${e.wann || ''}` + (e.angaben.length ? `\n\nAngaben: ${e.angaben_text && e.angaben_text !== '–' ? e.angaben_text : e.angaben.join(', ')}` : '') + (e.ergebnis && e.ergebnis !== 'nichts' ? `\n\nErgebnis: ${e.ergebnis}` : '') + (e.intern ? '\n\ninneres Ereignis: braucht `nutzt intern`' : '');
}
function eigenHilfe(e, info) {   // Kopfzeile, bei Gegenstand, Begleiter und Monster die Werte des Blocks untereinander
  let w = '';
  if (/^(gegenstand|begleiter|monster|kennt)$/.test(e.art) && info?.zeilen?.[e.datei]) {
    const Z = info.zeilen[e.datei], L = [];
    for (let i = e.zeile; i < Z.length; i++) {
      const s = Z[i].replace(/\s*#.*$/, ''); if (!s.trim()) continue; if (!/^\s/.test(s)) break;
      const m = /^ {2}(\S+)(?:\s+(.+))?$/.exec(s); if (!m || /^(bei|wenn|sonst)$/.test(m[1])) continue;
      L.push([m[1][0].toUpperCase() + m[1].slice(1).replace(/_/g, ' '), m[2] ?? 'ja']);
    }
    if (L.length) w = werte(L) + '\n\n';
  }
  return '```\n' + e.zeile_text + '\n```\n' + (e.kommentar ? e.kommentar + '\n\n' : '') + w + `${e.datei}, Zeile ${e.zeile}`;
}

/* --- Texte der Schicksalsklinge: text(n), text2(n), spieltext(n) zeigen in Textdateien von SCHICK.DAT. Die Texte gehören zum Originalspiel,
 * sie werden nur gelesen, nie gespeichert. Welche Datei an einer Stelle geladen ist, entscheidet das Spiel im Lauf: textQuellen() rät es aus dem Skript --- */
const CP437 = 'ÇüéâäàåçêëèïîìÄÅÉæÆôöòûùÿÖÜ¢£¥₧ƒáíóúñÑªº¿⌐¬½¼¡«»░▒▓│┤╡╢╖╕╣║╗╝╜╛┐└┴┬├─┼╞╟╚╔╩╦╠═╬╧╨╤╥╙╘╒╓╫╪┘┌█▄▌▐▀αßΓπΣσµτΦΘΩδ∞φε∩≡±≥≤⌠⌡÷≈°∙·√ⁿ²■ ';
let SPIEL = null;   // { b: Inhalt von SCHICK.DAT, exe: SCHICKM.EXE oder null, texte: Map Nummer -> [Text], cache }
function spielDaten(b, exe) { SPIEL = b && b.length > 8 ? { b, exe: exe && exe.length === 556208 ? exe : null, texte: new Map(), cache: {} } : null; return !!SPIEL; }
// Wo GOG das Spiel ablegt, dieselben Ordner wie in Nativ/platform/dsa_platform_sdl2.cpp (gog_defaults)
const SPIELORTE = ['C:/Program Files (x86)/GOG Galaxy/Games', 'C:/Program Files/GOG Galaxy/Games', 'C:/GOG Games', 'D:/GOG Games'].map(o => o + '/Realms of Arkania');
function spielDatenAus(ordner) {   // nur mit fs: SCHICK.DAT und SCHICKM.EXE aus dem Spielordner
  if (!fs) return false;
  for (const o of [ordner, process.env.DSA_GAME_DIR, ...SPIELORTE].filter(Boolean)) {
    let b; try { b = fs.readFileSync(path.join(o, 'SCHICK.DAT')); } catch { continue; }
    let e = null; try { e = fs.readFileSync(path.join(o, 'SCHICKM.EXE')); } catch { /* ohne Tabellen */ }
    return spielDaten(b, e);
  }
  return false;
}
const spielOrdnerDatei = nr => { const b = SPIEL.b, u32 = i => b[i] | b[i + 1] << 8 | b[i + 2] << 16 | (b[i + 3] << 24 >>> 0); const a = u32(nr * 4), e = u32(nr * 4 + 4); return a < e && e <= b.length ? b.subarray(a, e) : null; };
function originalTexte(nr) {
  if (!SPIEL) return null;
  if (!SPIEL.texte.has(nr)) {
    const b = SPIEL.b, u32 = i => b[i] | b[i + 1] << 8 | b[i + 2] << 16 | (b[i + 3] << 24 >>> 0);
    if (nr * 4 + 8 > b.length) return null;
    const a = u32(nr * 4), e = u32(nr * 4 + 4); if (!(a < e && e <= b.length)) return null;
    let s = ''; for (let i = a; i < e; i++) s += b[i] < 128 ? String.fromCharCode(b[i]) : CP437[b[i] - 128];
    SPIEL.texte.set(nr, s.replace(/</g, '„').replace(/>/g, '“').split('\0'));   // < und > sind im Spiel die deutschen Anführungszeichen
  }
  return SPIEL.texte.get(nr);
}

// kleiner Rechner für die Ausdrücke in lade_text2 wahl(haus < 41, dateien.thorwal1_ltx, …): Ergebnis sind alle möglichen Werte, null = unbekannt
function rechne(text, bind, L) {
  const T = text.match(new RegExp(`\\d+|${WORT}(?:\\.${WORT})*|<=|>=|!=|[=<>()+,-]`, 'g')) || []; let i = 0;
  const art = (a, b, f) => { if (!a || !b) return null; const R = new Set(); for (const x of a) for (const y of b) { R.add(f(x, y)); if (R.size > 40) return null; } return [...R]; };
  const vgl = (a, b, f) => art(a, b, (x, y) => +f(x, y)) || [0, 1];
  function grund() {
    const t = T[i++]; if (t === undefined) return null;
    if (t === '(') { const v = oder(); i++; return v; }
    if (/^\d+$/.test(t)) return [+t];
    if (t === '-') { const v = grund(); return v && v.map(x => -x); }
    if (t === 'nicht') { const v = grund(); return v && [...new Set(v.map(x => +!x))]; }
    if (ascii(t) === 'wahl' && T[i] === '(') {
      i++; const c = oder(); i++; const a = oder(); i++; const b = oder(); i++;
      if (c && c.every(Boolean)) return a; if (c && !c.some(Boolean)) return b;
      return a && b ? [...new Set([...a, ...b])] : null;
    }
    if (T[i] === '(') { let tief = 0; do { if (T[i] === '(') tief++; else if (T[i] === ')') tief--; i++; } while (tief && i < T.length); return null; }   // anderer Aufruf: unbekannt
    if (bind[ascii(t)]) return bind[ascii(t)];
    const p = t.split('.'); if (p.length === 2) { const g = L.gruppen.get(ascii(p[0])); const n = g && L.namen[g].find(x => ascii(x[0]) === ascii(p[1])); if (n) return [n[1]]; }
    return null;
  }
  function summe() { let v = grund(); while (T[i] === '+' || T[i] === '-') { const o = T[i++], w = grund(); v = art(v, w, o === '+' ? (x, y) => x + y : (x, y) => x - y); } return v; }
  function vergleich() {
    const v = summe(), o = T[i]; const F = { '=': (x, y) => x === y, '!=': (x, y) => x !== y, '<': (x, y) => x < y, '>': (x, y) => x > y, '<=': (x, y) => x <= y, '>=': (x, y) => x >= y }[o];
    if (!F) return v; i++; return vgl(v, summe(), F);
  }
  function und() { let v = vergleich(); while (T[i] === 'und') { i++; const w = vergleich(); v = art(v, w, (x, y) => +(!!x && !!y)) || [0, 1]; } return v; }
  function oder() { let v = und(); while (T[i] === 'oder') { i++; const w = und(); v = art(v, w, (x, y) => +(!!x || !!y)) || [0, 1]; } return v; }
  try { return oder(); } catch { return null; }
}

const einzug = s => s.length - s.trimStart().length, leer = s => !s.trim() || s.trimStart().startsWith('#');
function oben(z, i) { for (let j = i; j >= 0; j--) if (!leer(z[j]) && !einzug(z[j])) return j; return -1; }   // Kopf des Blocks
function bindungen(z, i, L, bind) {   // aus den umgebenden "wenn x = 5" und "wenn x = 5 oder x = 7"
  const B = { ...bind }; let tief = einzug(z[i]);
  for (let j = i - 1; j >= 0 && tief > 0; j--) {
    if (leer(z[j]) || einzug(z[j]) >= tief) continue;
    tief = einzug(z[j]);
    const w = /^\s*(?:sonst\s+)?wenn\s+(.*?)\s*(#.*)?$/.exec(z[j]); if (!w) continue;
    const teile = w[1].split(/\s+oder\s+/), namen = new Set(), werte = [];
    for (const t of teile) { const m = new RegExp(`^(${WORT})\\s*=\\s*(.+)$`).exec(t.trim()); if (!m) { namen.clear(); break; } namen.add(ascii(m[1])); const v = rechne(m[2], B, L); if (!v) { namen.clear(); break; } werte.push(...v); }
    if (namen.size === 1) { const n = [...namen][0]; if (!B[n]) B[n] = werte; }
  }
  return B;
}
function ladendeFunktionen(info, re) {   // Funktionen, die selbst eine Textdatei laden, etwa pause_traveling: Name -> Ausdruck
  const F = new Map();
  for (const zz of Object.values(info.zeilen)) { let f = null; for (const s of zz) { const k = new RegExp(`^funktion\\s+(${WORT})\\s*(?:\\(([^)]*)\\))?`).exec(s); if (k) f = { name: k[1], angaben: (k[2] || '').split(',').map(x => ascii(x.trim())).filter(Boolean) }; else if (!leer(s) && !einzug(s)) f = null; else if (f) { const m = re.exec(s); if (m) F.set(ascii(f.name), { ausdruck: m[1], angaben: f.angaben }); } } }
  return F;
}
function geladen(z, i, art, info) {   // letztes lade_text / lade_text2 auf dem Weg zu Zeile i im selben Block, auch in einer gerufenen Funktion
  const re = new RegExp(`^\\s*${art === 'text2' ? 'lade_text2' : 'lade_text'}\\s+(.+?)\\s*(#.*)?$`); let tief = einzug(z[i]);
  const F = (info.lader ??= {})[art] ??= ladendeFunktionen(info, re);
  for (let j = i - 1; j >= 0; j--) {
    if (leer(z[j])) continue;
    const e = einzug(z[j]); if (!e) return null;
    if (e > tief) continue; tief = e;
    const m = re.exec(z[j]); if (m) return { ausdruck: m[1], zeile: j };
    const f = new RegExp(`^\\s*(${WORT})\\b(?!\\s*=)\\s*(.*?)\\s*(#.*)?$`).exec(z[j]); if (f && F.has(ascii(f[1]))) { const g = F.get(ascii(f[1])); return { ausdruck: g.ausdruck, angaben: g.angaben, werte: f[2] ? f[2].replace(/^\(|\)$/g, '').split(',') : [], zeile: j }; }
  }
  return null;
}
// Nummern der Textdateien, die an Zeile i von datei für text/text2/spieltext geladen sein können
function textQuellen(info, L, datei, i, art, bind = {}, tiefe = 0, gesehen = new Set()) {
  const D = n => L.namen.dateien?.find(x => x[0] === n)?.[1];
  if (art === 'spieltext') return [D('text_ltx')];
  const z = info.zeilen[datei]; if (!z || tiefe > 5) return [];
  const B = bindungen(z, i, L, bind), g = geladen(z, i, art, info);
  const k = oben(z, i), kopf = k >= 0 ? z[k] : '', ereignis = /^bei\s+reiseereignis\s+(\d+)\b/.exec(kopf);
  if (g && g.angaben) g.angaben.forEach((a, n) => { let v = g.werte[n] !== undefined ? rechne(g.werte[n], B, L) : null; if (v && v.length === 1 && v[0] === -1 && ereignis) v = [+ereignis[1]]; B[a] = v; });   // -1 = das laufende Reiseereignis
  if (g) { const v = rechne(g.ausdruck, B, L); return v || (g.ausdruck.match(/dateien\.\w+/g) || []).map(n => D(n.slice(8))).filter(x => x !== undefined); }
  let m;
  if ((m = /^dungeon\s+(\d+)\b/.exec(kopf)) && art === 'text') return [D('dngs_dtx') + +m[1]];
  if ((m = /^bei\s+reiseereignis\s+(\d+)\b/.exec(kopf))) {
    if (art === 'text') return [D('feature_ltx')];
    for (const [n, zz] of Object.entries(info.zeilen)) { const f = zz.findIndex(s => /^funktion\s+TRV_load_textfile\b/.test(s)); if (f >= 0) { const e = zz.findIndex((s, j) => j > f && /^\s*lade_text2\b/.test(s)); if (e > 0) return textQuellen(info, L, n, e + 1, art, { nummer: [+m[1]] }, tiefe + 1, gesehen); } }
  }
  const R = new Set();
  if ((m = new RegExp(`^funktion\\s+(${WORT})`).exec(kopf)) && !gesehen.has(m[1])) {   // wer ruft die Funktion?
    gesehen.add(m[1]); const ruf = new RegExp(`^\\s*(?:${m[1]}\\b(?!\\s*=)|.*\\b${m[1]}\\s*\\()`);
    for (const [n, zz] of Object.entries(info.zeilen)) zz.forEach((s, j) => { if (j !== k && ruf.test(s.replace(/#.*$/, '')) && oben(zz, j) !== j) for (const x of textQuellen(info, L, n, j, art, {}, tiefe + 1, gesehen)) R.add(x); });
  }
  if (!R.size && art === 'text') {   // im Ort: die Textdatei der Stadt
    const ort = B.ort || ((m = /(?:^|\/)(\w+)\.abt$/.exec(datei)) && rechne('orte.' + m[1], {}, L));
    if (ort) for (const o of ort) R.add(D('city_ltx') + o);
  }
  return [...R];
}
function dateiName(nr, L) {
  const D = L.namen.dateien || [], f = D.find(x => x[1] === nr && !/^(dngs|city)_/.test(x[0]));
  if (f) return f[0].toUpperCase().replace(/_([A-Z]+)$/, '.$1');
  const city = D.find(x => x[0] === 'city_ltx')?.[1], dtx = D.find(x => x[0] === 'dngs_dtx')?.[1];
  if (nr > city && nr < city + 60) { const o = L.namen.orte?.find(x => x[1] === nr - city); return (o ? o[0].toUpperCase() : `ORT ${nr - city}`) + '.LTX'; }
  if (nr > dtx && nr < dtx + 20) return `Dungeon ${nr - dtx} (DTX)`;
  return `Datei ${nr}`;
}
const zitat = t => t.split(/@|\n|\r/).map(z => '> ' + z).join('  \n');
function originalHilfe(wort, zeile, info, L, wo) {
  let art, n; const vor = zeile.slice(0, wo.spalte), nach = zeile.slice(wo.spalte + wort.length);
  if (/^\d+$/.test(wort)) { const m = /\b(text2|text|spieltext)\(\s*$/.exec(vor); if (m) { art = m[1]; n = +wort; } }
  else if (/^(text2|text|spieltext)$/.test(wort)) { const m = /^\(\s*(\d+)\s*\)/.exec(nach); if (m) { art = wort; n = +m[1]; } }
  if (!art) return null;
  const Q = textQuellen(info, L, wo.datei, wo.zeile, art), kopf = `**${art}(${n})**`;
  if (!SPIEL) return `${kopf}: Text aus den Dateien des Originalspiels. Zum Anzeigen den Spielordner mit SCHICK.DAT angeben.`;
  if (!Q.length) return `${kopf}: welche Textdatei hier geladen ist, lässt sich aus dem Skript nicht ablesen.`;
  return kopf + Q.slice(0, 4).map(q => { const T = originalTexte(q); return `\n\n*${dateiName(q, L)}:*\n\n` + (T && T[n] !== undefined ? zitat(T[n]) : '(gibt es dort nicht)'); }).join('') + (Q.length > 1 ? '\n\nWelche gilt, hängt vom Ablauf ab.' : '');
}

/* --- Hilfe zu festen Namen des Spiels (talente.x, zauber.x, gegenstände.x, monster.x, gesichter.x …).
 * Die Zahlen und Bilder gehören zum Originalspiel: sie kommen zur Laufzeit aus SCHICKM.EXE (Tabellen, Paletten) und SCHICK.DAT
 * (ITEMS.DAT, MONSTER.DAT, Bilder), nie ins Repo. Die Beschreibungen sind selbst geschrieben, nach dem Quelltext: hilfe/*.json,
 * von skript_tabellen.py als "inhalt" in befehle.json übernommen --- */
const EXE_DS = 0x173C0;   // Anfang des Datensegments in SCHICKM.EXE, wie Nativ/tools/prepare_sources.py
const ATTR = ['MU', 'KL', 'CH', 'FF', 'GE', 'IN', 'KK', 'AG', 'HA', 'RA', 'GG', 'TA', 'NG', 'JZ'];
const WAFFENART = ['waffenlos', 'Hiebwaffe', 'Stichwaffe', 'Schwert', 'Axt', 'Speer', 'Zweihänder', 'Schusswaffe', 'Wurfwaffe'];
const RUESTPLATZ = { 0: 'Kopf', 1: 'Arme', 2: 'Körper', 5: 'Beine', 6: 'Füße', 9: 'linke Hand (Schild)' };
const HERKUNFT = ['Druide', 'Magier', 'Hexe', 'Auelf', 'Firnelf', 'Waldelf'];
const ZIEL = ['kein Ziel', 'ein Gegner', 'ein Held', 'Held oder Gegner', 'ein leeres Feld'];
const ENTFERNUNG = ['extrem nah (1–5 Schritt)', 'sehr nah (5–10)', 'nah (10–15)', 'mittel (15–25)', 'weit (25–40)', 'sehr weit (40–60)', 'extrem weit (61–100)'];
function pp20(p) {   // PowerPacker wie decomp_pp20() in seg009.c
  const plen = p.length, unplen = p[plen - 4] << 16 | p[plen - 3] << 8 | p[plen - 2], skip = p[plen - 1], off = p.subarray(4, 8);
  const src = p.subarray(8, plen - 4), d = new Uint8Array(unplen);
  let bs = src.length, out = unplen, bits = 0, buf = 0, n = 0;
  const rd = k => { while (bits < k) { if (bs <= 0) throw new Error('PP20'); buf |= src[--bs] << bits; bits += 8; } let v = 0; bits -= k; while (k--) { v = v << 1 | (buf & 1); buf >>>= 1; } return v; };
  rd(skip);
  while (n < unplen) {
    if (!rd(1)) { let t = 1, x; do { x = rd(2); t += x; } while (x === 3); while (t--) { d[--out] = rd(8); n++; } if (n === unplen) break; }
    let x = rd(2), ob = off[x], t = x + 2, o;
    if (x === 3) { if (!rd(1)) ob = 7; o = rd(ob); do { x = rd(3); t += x; } while (x === 7); } else o = rd(ob);
    while (t--) { d[out - 1] = d[out + o]; out--; n++; }
  }
  return d;
}
function spielTabellen() {   // aus SCHICKM.EXE, gelesen wie schick_load_tables_from_exe()
  if (!SPIEL?.exe) return null;
  if (SPIEL.cache.tab) return SPIEL.cache.tab;
  const e = SPIEL.exe, s8 = i => e[i] << 24 >> 24, ds = o => EXE_DS + o, T = {};
  T.talente = Array.from({ length: 52 }, (_, i) => [0, 1, 2, 3].map(k => s8(ds(0xffe) + i * 4 + k)));
  T.zauber = Array.from({ length: 87 }, (_, i) => Array.from({ length: 10 }, (_, k) => s8(ds(0x99d) + i * 10 + k)));
  T.waffen = Array.from({ length: 65 }, (_, i) => Array.from({ length: 7 }, (_, k) => s8(ds(0x6b0) + i * 7 + k)));
  T.fern = Array.from({ length: 9 }, (_, i) => Array.from({ length: 8 }, (_, k) => s8(ds(0x668) + i * 8 + k)));
  T.ruestung = Array.from({ length: 25 }, (_, i) => [s8(ds(0x877) + i * 2), s8(ds(0x877) + i * 2 + 1)]);
  T.benutzbar = Array.from({ length: 14 }, (_, i) => [s8(ds(0x8a9) + i * 3 + 1), s8(ds(0x8a9) + i * 3 + 2)]);
  const pal = o => Array.from({ length: 32 }, (_, i) => [0, 1, 2].map(k => e[o + i * 3 + k] * 255 / 63 | 0));
  T.pal_kopf = pal(0x022671); T.pal_gegenstand = pal(0x022611); T.pal_kampf = pal(0x019b43);   // g_palette_general (Farben 32–63), g_palette_unknown4 (64–95)
  return SPIEL.cache.tab = T;
}
function gegenstandDaten(nr) {   // ITEMS.DAT (Datei 220), 12 Bytes je Gegenstand
  const d = SPIEL && spielOrdnerDatei(220); if (!d || nr * 12 + 12 > d.length) return null;
  const o = nr * 12, s16 = i => (d[i] | d[i + 1] << 8) << 16 >> 16, f = d[o + 2];
  return { bild: s16(o), ruestung: f & 1, waffe: f & 2, benutzbar: f & 4, nahrung: f & 8, stapel: f & 16, kraut: f & 32, persoenlich: f & 64,
    art: d[o + 3] << 24 >> 24, werte: d[o + 4] << 24 >> 24, gewicht: s16(o + 5), preis: d[o + 7] * s16(o + 8), haendler: d[o + 10], magisch: d[o + 11] };
}
function monsterDaten(nr) {   // MONSTER.DAT (Datei 218), 44 Bytes je Monster
  const d = SPIEL && spielOrdnerDatei(218); if (!d) return null;
  for (let o = 0; o + 44 <= d.length; o += 44) if (d[o] === nr) {
    const u16 = i => d[i] | d[i + 1] << 8, s8 = i => d[i] << 24 >> 24;
    return { figur: d[o + 1], eigenschaften: [0, 1, 2, 3, 4, 5, 6].map(k => u16(o + 3 + 2 * k)), zauberbuch: s8(o + 33), rs: s8(o + 2), le: u16(o + 17), ae: u16(o + 19), mr: u16(o + 21), ap: s8(o + 23), attacken: s8(o + 24), at: s8(o + 25), pa: s8(o + 26),
      schaden1: u16(o + 27), schaden2: u16(o + 29), bp: s8(o + 31), magie: s8(o + 32), stufe: s8(o + 34), groesse: s8(o + 35), tier: s8(o + 36),
      schuesse: s8(o + 37), schuss: u16(o + 38), wuerfe: s8(o + 40), wurf: u16(o + 41), flucht: s8(o + 43) };
  }
  return null;
}
const MZAUBER = ['', 'Verwandlung beenden', 'Bannbaladin', 'Böser Blick', 'Horriphobus', 'Axxeleratus', 'Balsam', 'Blitz', 'Eisenrost', 'Fulminictus', 'Ignifaxius', 'Plumbumbarum', 'Saft, Kraft, Monstermacht', 'Armatrutz', 'Paralü'];
const GROESSE = ['winzig', 'sehr klein', 'klein', 'mittel', 'groß', 'sehr groß'];
function monsterZauber(buch) {   // g_mon_spellbooks (ds:0x0f8b, 11 x 5), Kosten aus g_mon_spell_descriptions (ds:0x0f13, 8 Byte je Zauber)
  const e = SPIEL?.exe; if (!e || buch < 0 || buch > 10) return [];
  const R = []; for (let i = 0; i < 5; i++) { const z = e[EXE_DS + 0xf8b + buch * 5 + i] << 24 >> 24; if (z < 1 || z > 14) break; const k = e[EXE_DS + 0xf13 + z * 8] << 24 >> 24; R.push(`${MZAUBER[z]} (${k < 0 ? 'Kosten veränderlich' : k + ' AE'})`); }
  return R;
}
function kaempfe() {   // FIGHT.LST (Datei 205): 2 Byte Anzahl, je Kampf 216 Byte (struct fight)
  if (SPIEL.cache.kaempfe !== undefined) return SPIEL.cache.kaempfe;
  const d = spielOrdnerDatei(205); if (!d) return SPIEL.cache.kaempfe = null;
  const n = d[0] | d[1] << 8, s16 = i => (d[i] | d[i + 1] << 8) << 16 >> 16, R = [];
  for (let k = 0, o = 2; k < n && o + 216 <= d.length; k++, o += 216) {
    const gegner = []; for (let i = 0; i < 20; i++) if (d[o + 22 + 5 * i]) gegner.push(d[o + 22 + 5 * i]);
    const beute = []; for (let i = 0; i < 30; i++) { const x = s16(o + 150 + 2 * i); if (x > 0) beute.push(x); }
    R.push({ name: String.fromCharCode(...d.subarray(o, o + 19)).replace(/\0.*$/s, ''), gegner, beute, geld: s16(o + 210) * 100 + s16(o + 212) * 10 + s16(o + 214) });
  }
  return SPIEL.cache.kaempfe = R;
}
function wuerfel(v) {   // gepackte Formel wie dice_template(): n W m + x
  const n = v >> 12 & 15, m = [4, 6, 20, 3][v >> 8 & 15] || 4, x = v << 24 >> 24;
  return (n ? `${n}W${m}` : '') + (x ? (x > 0 && n ? '+' : '') + x : n ? '' : '0');
}
function nvfBild(g, nr) {   // NVF Typ 2 oder 4: Typ, Anzahl, Breite, Höhe, je Bild 4 Byte Länge, dann PP20 (process_nvf_extraction)
  const n = g[1] | g[2] << 8; if (nr < 0 || nr >= n) throw 0;
  const u32 = i => g[i] | g[i + 1] << 8 | g[i + 2] << 16;
  let o = 7 + 4 * n; for (let i = 0; i < nr; i++) o += u32(7 + 4 * i);
  return { w: g[3] | g[4] << 8, h: g[5] | g[6] << 8, px: pp20(g.subarray(o, o + u32(7 + 4 * nr))) };
}
function ortsBild(nr) {   // {w, h, px, pal}: Kopf [0] Hauptbild, [4] Palettenkopf (6 Bytes, davor Farbanzahl und Packflag), [8] Breite, [10] Höhe
  const tab = spielOrdnerDatei(23), d = spielOrdnerDatei(22); if (!tab || !d || nr < 1 || nr * 4 + 4 > tab.length) return null;
  const u32 = (b, i) => (b[i] | b[i + 1] << 8 | b[i + 2] << 16 | b[i + 3] << 24) >>> 0, a = d.subarray(u32(tab, nr * 4 - 4), u32(tab, nr * 4));
  const haupt = u32(a, 0), pk = u32(a, 4), w = a[8] | a[9] << 8, h = a[10], gepackt = a[pk + 5], farben = a[pk + 4], po = pk + 6;
  const px = gepackt ? pp20(a.subarray(haupt, haupt + u32(a, haupt))) : a.subarray(haupt, haupt + w * h);
  return { w, h, px, pal: Array.from({ length: farben }, (_, i) => [0, 1, 2].map(k => a[po + i * 3 + k] * 255 / 63 | 0)) };
}
function waffenVon(talent, L) {   // [[name, daten]] aller Waffen der Art talent
  const gg = L.namen[Object.keys(L.namen).find(x => ascii(x) === 'gegenstaende')] || [], R = [];
  for (const [n, nr, intern] of gg) { if (intern) continue; const d = gegenstandDaten(nr); if (d && d.waffe && d.art === talent) R.push([n, d]); }
  return R;
}
function spielBild(art, nr) {   // {w, h, rgba} oder null; Monster: nr = {fig, bild}
  const T = spielTabellen(); if (!T) return null;
  const key = art + JSON.stringify(nr); if (SPIEL.cache[key] !== undefined) return SPIEL.cache[key];
  let w, h, px, pal, basis;
  try {
    if (art === 'kopf') { const d = spielOrdnerDatei(179); if (!d || nr * 1024 + 1024 > d.length) return null; w = h = 32; px = d.subarray(nr * 1024, nr * 1024 + 1024); pal = T.pal_kopf; basis = 32; }
    else if (art === 'ort') {   // Ortsbild aus ANIS (22), Lage in ANIS.TAB (23), wie load_ani(): Hauptbild, 32 Farben ab 0
      const a = ortsBild(nr); if (!a) return SPIEL.cache[key] = null; ({ w, h, px, pal } = a); basis = 0;
    } else if (art === 'gott') {   // Zeichen im Tempel: TEMPICON (180), Bild = Gott - 1, Ifirn nimmt Firun (load_temple_logo), Farben des Tempelbilds (ANIS 3)
      const a = ortsBild(3); if (!a) return SPIEL.cache[key] = null;
      ({ w, h, px } = nvfBild(spielOrdnerDatei(180), (nr === 14 ? 7 : nr) - 1)); pal = a.pal; basis = 0;
    } else if (art === 'monster') {   // nr = actor_sprite_id, Figur aus MONSTER (16), Lage in MONSTER.TAB (17), wie load_fight_figs()
      const [f, datei] = nr.fig >= 88 ? [nr.fig - 88, 16] : nr.fig >= 44 ? [nr.fig - 44, 234] : [nr.fig, 24];   // MONSTER, WFIGS, MFIGS; *.TAB folgt
      const tab = spielOrdnerDatei(datei + 1), d = spielOrdnerDatei(datei); if (!tab || !d || f < 1 || f * 4 > tab.length) return null;
      const u32 = (b, i) => (b[i] | b[i + 1] << 8 | b[i + 2] << 16 | b[i + 3] << 24) >>> 0, von = u32(tab, f * 4 - 4), bis = f * 4 + 4 <= tab.length ? u32(tab, f * 4) : d.length;
      ({ w, h, px } = nvfBild(d.subarray(von, bis), nr.bild)); pal = T.pal_kampf; basis = 0;
    } else {
      ({ w, h, px } = nvfBild(spielOrdnerDatei(13), nr)); pal = T.pal_gegenstand; basis = 64;
    }
  } catch { return SPIEL.cache[key] = null; }
  const rgba = new Uint8Array(w * h * 4);
  for (let i = 0; i < w * h; i++) { const c = pal[px[i] - basis]; if (!c || (!/^(kopf|ort|gott)$/.test(art) && px[i] === basis)) continue; rgba.set([...c, 255], i * 4); }
  return SPIEL.cache[key] = { w, h, rgba };
}
const ABLAUF = [['Gehen', 8], ['Angriff', 21, 45], ['Parade', 25, 49], ['Fernkampf', 33], ['Zaubern', 29], ['Getroffen vom Zauber', 16], ['Tod', 20, 20, true]];   // Eintrag in g_gfx_ani_index, bei Druide und Magier der zweite
function kampfBilder(sprite, eintrag, richtung, tod) {   // ein Ablauf aus ANI.DAT wie FANI_prepare_*: Bilder samt Versatz, auf eine gemeinsame Fläche gelegt
  const T = spielTabellen(); if (!T) return null;
  const e = SPIEL.exe, u16 = i => e[i] | e[i + 1] << 8, s8 = v => v << 24 >> 24, tab = u16(EXE_DS + 0x2555 + sprite * 4); if (!tab) return null;
  const ab = u16(EXE_DS + tab + 2 * (eintrag + (tod ? 0 : richtung))) << 16 >> 16, a = spielOrdnerDatei(216); if (ab < 0 || !a) return null;
  const n = a[0] | a[1] << 8; if (ab >= n) return null;
  let o = n + 2; for (let i = 0; i < ab; i++) o += a[2 + i];
  const c = a.subarray(o, o + a[2 + ab]), figur = sp => e[0x018680 + sprite * 5 + sp];
  let spalte = c[0]; const B = [], bild = (sp, nv, dx, dy) => { const f = figur(sp); if (f === 255) return; const b = spielBild('monster', { fig: f, bild: nv }); if (b) B.push({ ...b, dx, dy }); };
  for (let i = 1; i + 2 < c.length; i += 3) {   // je Schritt drei Bytes: Bild, dx, dy; negativ = Befehl: -1 Ende, -4 andere Figurdatei, -6 Figurdatei und Bild, -9 Klang, -5 Waffe, -7 Höhe
    const nv = s8(c[i]);
    if (nv === -1) break;
    if (nv === -4) spalte = c[i + 1]; else if (nv === -6) bild(c[i + 1], c[i + 2], 0, 0); else if (nv >= 0) bild(spalte, nv, s8(c[i + 1]), s8(c[i + 2]));
  }
  if (!B.length) return null;
  const st = spielBild('monster', { fig: figur(0), bild: richtung }), still = st && { ...st, dx: 0, dy: 0 };
  if (still) B.unshift(still, still);
  if (tod) B.push(...Array(6).fill(B[B.length - 1])); else if (still) B.push(still, still);
  const x0 = Math.min(0, ...B.map(b => b.dx)), y0 = Math.min(0, ...B.map(b => b.dy)), w = Math.max(...B.map(b => b.dx + b.w)) - x0, h = Math.max(...B.map(b => b.dy + b.h)) - y0;
  return B.map(b => { const rgba = new Uint8Array(w * h * 4); for (let y = 0; y < b.h; y++) rgba.set(b.rgba.subarray(y * b.w * 4, (y + 1) * b.w * 4), ((y + b.dy - y0) * w + b.dx - x0) * 4); return { w, h, rgba }; });
}
function gifAnimation(bilder, zoom, pause) {   // animiertes GIF aus gleich großen {w, h, rgba}, vergrößert, pause in 1/100 s. Durchsichtig = Farbe 0
  const w = Math.round(bilder[0].w * zoom), h = Math.round(bilder[0].h * zoom), farben = [[0, 0, 0]], nr = new Map(), B = [];
  const idx = bilder.map(b => { const x = new Uint8Array(w * h); for (let y = 0; y < h; y++) for (let s = 0; s < w; s++) { const q = ((y * b.h / h | 0) * b.w + (s * b.w / w | 0)) * 4; if (!b.rgba[q + 3]) continue;
    const k = b.rgba[q] << 16 | b.rgba[q + 1] << 8 | b.rgba[q + 2]; let f = nr.get(k); if (f === undefined && farben.length < 256) { f = farben.length; nr.set(k, f); farben.push([b.rgba[q], b.rgba[q + 1], b.rgba[q + 2]]); } x[y * w + s] = f || 0; } return x; });
  const u16 = v => B.push(v & 255, v >> 8);
  B.push(...[71, 73, 70, 56, 57, 97]); u16(w); u16(h); B.push(0xf7, 0, 0);
  for (let i = 0; i < 256; i++) B.push(...(farben[i] || [0, 0, 0]));
  B.push(0x21, 0xff, 11, ...[...'NETSCAPE2.0'].map(c => c.charCodeAt(0)), 3, 1, 0, 0, 0);   // endlos wiederholen
  for (const x of idx) {
    B.push(0x21, 0xf9, 4, 0x09, pause & 255, pause >> 8, 0, 0);   // durchsichtig 0, vor dem nächsten Bild löschen
    B.push(0x2c); u16(0); u16(0); u16(w); u16(h); B.push(0, 8);
    const daten = [], code = new Map(); let bits = 9, naechster = 258, puffer = 0, n = 0;   // LZW, 8 Bit, 256 Löschen, 257 Ende
    const raus = c => { puffer |= c << n; n += bits; while (n >= 8) { daten.push(puffer & 255); puffer >>>= 8; n -= 8; } };
    raus(256); let s = x[0];
    for (let i = 1; i < x.length; i++) {
      const k = s * 256 + x[i], c = code.get(k);
      if (c !== undefined) { s = c; continue; }
      raus(s); if (naechster < 4096) { code.set(k, naechster++); if (naechster > 1 << bits && bits < 12) bits++; } else { raus(256); code.clear(); naechster = 258; bits = 9; }
      s = x[i];
    }
    raus(s); raus(257); if (n) daten.push(puffer & 255);
    for (let i = 0; i < daten.length; i += 255) { const t = daten.slice(i, i + 255); B.push(t.length, ...t); }
    B.push(0);
  }
  B.push(0x3b); return Uint8Array.from(B);
}
const unzen = u => u >= 40 ? `${u} Unzen (${(u / 40).toFixed(u % 40 ? 1 : 0).replace('.', ',')} Stein)` : `${u} Unzen`;
const geld = h => [[100, 'D'], [10, 'S'], [1, 'H']].reduce((r, [w, z]) => { const n = Math.floor(h / w); h -= n * w; return n ? r.concat(n + ' ' + z) : r; }, []).join(' ') || '0';
const probe = a => a.map(x => ATTR[x] || '?').join(' / ');
const ATTR_LANG = ['Mut', 'Klugheit', 'Charisma', 'Fingerfertigkeit', 'Gewandtheit', 'Intuition', 'Körperkraft'];
const werte = L => L.filter(Boolean).map(([k, v]) => `${k}: **${v}**`).join('  \n');   // ein Wert je Zeile: Name, Doppelpunkt, Wert
function inhaltHilfe(gruppe, name, nr, L, info) {   // Markdown oder null
  const g = ascii(gruppe), H = L.inhalt?.[g === 'gegenstaende' ? 'gegenstaende' : g] || {}, k = ascii(name);
  let h = H[k] || H[name]; if (h?.wie) h = H[ascii(h.wie)] || H[h.wie] || h;
  const T = spielTabellen(), R = [], bild = (art, n) => { const b = spielBild(art, n), u = b && info.rohBildUrl?.(`${art}_${typeof n === 'object' ? n.fig + '_' + n.bild : n}`, b); return u ? `![${name}](${u})` : ''; };
  const text = () => { if (h?.text) R.push(h.text); for (const f of ['wirkung', 'im_spiel']) if (h?.[f]) R.push(h[f]); if (h?.nutzen) R.push(`*Im Abenteuer:* ${h.nutzen}`); if (h?.unsicher) R.push(`*Unsicher:* ${h.unsicher}`); };
  const vz = v => (v >= 0 ? '+' : '') + v;
  if (g === 'talente') {
    const t = T?.talente[nr];
    if (t) R.push(werte([['Probe', t[0] || t[1] || t[2] ? probe(t.slice(0, 3)) : 'keine, Kampftalent'], ['Steigerungen je Stufe', `höchstens ${t[3]}`]]));
    text();
    if (nr >= 1 && nr <= 8 && T) {   // Kampftalent: alle Waffen dieser Art (ITEMS.DAT, Waffe mit Art = Talent)
      const W = waffenVon(nr, L).map(([n, d]) => { const b = spielBild('gegenstand', d.bild), u = b && info.rohBildUrl?.(`gegenstand_klein_${d.bild}`, { ...b, zoom: 2 }); return (u ? `![${n}](${u}) ` : '') + n; });
      if (W.length) R.push(`**Waffen für dieses Talent** (${W.length})\n\n` + W.reduce((z, w, i) => (z[i >> 2] ??= []).push(w) && z, []).map((z, i) => (i ? '' : '| | | | |\n|-|-|-|-|\n') + '| ' + z.concat(Array(4 - z.length).fill('')).join(' | ') + ' |').join('\n'));
    }
  } else if (g === 'zauber') {
    const z = T?.zauber[nr];
    if (z && nr) R.push(werte([['Probe', probe(z.slice(1, 4))], ['Herkunft', HERKUNFT[z[0]] || '?'], ['Kosten', z[4] < 0 ? 'veränderlich' : z[4] + ' AsP'],
      ['Wann', z[5] < 0 ? 'nicht im Kampf' : z[5] > 0 ? 'nur im Kampf' : 'im Kampf und außerhalb'],
      z[5] >= 0 && ['Ziel im Kampf', (ZIEL[z[7]] || '?') + (z[7] ? z[8] > 0 ? ', auf Entfernung' : ', nur Nachbarfeld' : '')]]));
    text();
  } else if (g === 'gegenstaende') {
    const d = gegenstandDaten(nr), b = d && bild('gegenstand', d.bild);
    if (b) R.push(b);
    text();
    if (d && T) {
      const z = [], art = [];
      if (d.waffe) {
        const w = T.waffen[d.werte];
        art.push(WAFFENART[d.art] || 'Waffe');
        const tn = (L.namen[Object.keys(L.namen).find(x => ascii(x) === 'talente')] || []).find(x => x[1] === d.art); if (tn) z.push(['Talent', `talente.${tn[0]}`]);
        if (w) {
          z.push(['Schaden', `${w[0]}W6${w[1] ? vz(w[1]) : ''}`]);
          if (w[2] !== 99) z.push(['KK-Zuschlag ab', w[2]]);
          z.push(['Bruchfaktor', w[3]]);
          if (w[5] || w[6]) z.push(['Attacke', vz(w[5])], ['Parade', vz(w[6])]);
          const f = w[4] >= 0 && T.fern[w[4]];
          if (f) { const mods = f.slice(0, 7), weit = mods.reduce((m, v, i) => v !== -99 ? i : m, -1);
            z.push(['Reichweite', 'bis ' + (ENTFERNUNG[weit] || '?')], ['Schaden je Entfernung', mods.filter(v => v !== -99).map(vz).join(' / ')], ['Grundzuschlag der Probe', f[7]]); }
        }
      }
      if (d.ruestung) { const r = T.ruestung[d.werte]; art.push('Rüstung am ' + (RUESTPLATZ[d.art] || 'Körper')); if (r) z.push(['Rüstungsschutz', r[0]], ['Behinderung', r[1]]); }
      if (d.nahrung) { art.push(d.art ? 'Essen' : 'Getränk'); z.push(['Sättigt', d.werte + ' %']); }
      if (d.kraut) art.push(d.art ? 'Trank' : 'Kraut oder Gift');
      if (d.benutzbar && !d.kraut) { const u = T.benutzbar[d.werte]; art.push('benutzbar'); if (u && d.magisch && u[0] > 1) z.push(['Ladungen', u[0]]); }
      if (d.magisch) art.push('magisch');
      if (d.stapel) art.push('stapelbar');
      if (d.persoenlich) art.push('lässt sich nicht ablegen');
      R.push(werte([art.length && ['Art', art.join(', ')], ...z, ['Gewicht', unzen(d.gewicht)], ['Preis', geld(d.preis)]]));
    }
  } else if (g === 'monster') {
    const m = monsterDaten(nr), fig = m && T && SPIEL.exe[0x018680 + m.figur * 5];   // g_gfxtab_figures_main[sprite][0], Bild 0 bis 3 = Blickrichtung
    if (fig) {   // dreht sich: die vier Blickrichtungen nacheinander
      const B = [0, 1, 2, 3].map(i => spielBild('monster', { fig, bild: i })).filter(Boolean), roh = B[0] && { ...B[0], gif: B.every(x => x.w === B[0].w && x.h === B[0].h) ? gifAnimation(B, 1.5, 45) : null };
      const u = roh && info.rohBildUrl?.(`monster_${fig}${roh.gif ? '_dreht' : '_0'}`, roh), A = u ? [['Drehen', u]] : [];
      const magier = [8, 9, 19, 20].includes(m.figur);   // Druide und Magier kämpfen mit eigenen Abläufen (FANI_prepare_fight_enemy_ani)
      for (const [titel, eintrag, eintragMagier, tod] of ABLAUF) {   // alle Abläufe des Kampfes nebeneinander
        const K = kampfBilder(m.figur, magier && eintragMagier ? eintragMagier : eintrag, 1, tod), ka = K && { ...K[0], gif: gifAnimation(K, 1.5, 15) };
        const ua = ka && info.rohBildUrl?.(`monster_${m.figur}_${eintrag}`, ka); if (ua) A.push([titel, ua]);
      }
      if (A.length) R.push(`| ${A.map(a => a[0]).join(' | ')} |\n|${A.map(() => ':-:').join('|')}|\n| ${A.map(a => `![${a[0]}](${a[1]})`).join(' | ')} |`);   // Tabelle: Namen über den Bildern, alles in einer Zeile
    }
    text();
    if (m) {
      R.push(werte([['Lebensenergie', wuerfel(m.le)], m.ae && ['Astralenergie', wuerfel(m.ae)], ['Rüstungsschutz', m.rs], ['Attacke', m.at], ['Parade', m.pa],
        m.attacken > 1 && ['Attacken je Runde', m.attacken], ['Schaden', wuerfel(m.schaden1) + (m.schaden2 && m.attacken > 1 ? ' und ' + wuerfel(m.schaden2) : '')],
        m.schuesse && ['Schüsse', `${m.schuesse}, Schaden ${wuerfel(m.schuss)}`], m.wuerfe && ['Würfe', `${m.wuerfe}, Schaden ${wuerfel(m.wurf)}`],
        ['Magieresistenz', wuerfel(m.mr)], ['Bewegung', m.bp], ['Stufe', m.stufe], ['Abenteuerpunkte', m.ap], ['Größe', GROESSE[m.groesse] || m.groesse], m.tier && ['Art', 'Tier'], m.flucht && ['Flieht bei LE', m.flucht]]));
      R.push('**Eigenschaften**  \n' + werte(m.eigenschaften.map((v, k) => [ATTR_LANG[k], wuerfel(v)])));
      const mz = monsterZauber(m.zauberbuch); if (mz.length) R.push('**Zauber**  \n' + mz.join('  \n'));
    }
    const K = m && kaempfe(), mit = K ? K.filter(k => k.gegner.includes(nr)) : [];
    if (mit.length) {
      const gg = Object.keys(L.namen).find(x => ascii(x) === 'gegenstaende'), gn = new Map((L.namen[gg] || []).map(x => [x[1], x[0]]));
      R.push(`**In der Schicksalsklinge** in ${mit.length} ${mit.length === 1 ? 'Kampf' : 'Kämpfen'}, Beute dieser Kämpfe (für alle Gegner zusammen):\n` + mit.slice(0, 6).map(k =>
        `- ${k.name}: ${k.gegner.filter(x => x === nr).length} von ${k.gegner.length} Gegnern` + (k.geld ? `, ${geld(k.geld)}` : '') + (k.beute.length ? `, ${[...new Set(k.beute)].map(x => { const z = k.beute.filter(y => y === x).length; return (z > 1 ? z + '× ' : '') + (gn.get(x) || '#' + x); }).join(', ')}` : '')).join('\n') +
        (mit.length > 6 ? `\n- und ${mit.length - 6} weitere` : ''));
    }
  } else if (g === 'kaempfe') {   // FIGHT.LST: Gegner, Beute, Geld
    const k = kaempfe()?.[nr];
    if (k) {
      const nameIn = gruppe => { const g2 = Object.keys(L.namen).find(x => ascii(x) === gruppe); return new Map((L.namen[g2] || []).map(x => [x[1], g2 + '.' + x[0]])); };
      const mn = nameIn('monster'), gn = nameIn('gegenstaende'), zaehle = A => [...new Set(A)].map(x => { const z = A.filter(y => y === x).length; return [x, z]; });
      R.push(werte([['Im Spiel', k.name], ['Gegner', k.gegner.length], k.geld && ['Geld', geld(k.geld)]]));
      if (k.gegner.length) R.push('**Gegner**  \n' + zaehle(k.gegner).map(([x, z]) => `${z}× \`${mn.get(x) || 'monster #' + x}\``).join('  \n'));
      if (k.beute.length) R.push('**Beute**  \n' + zaehle(k.beute).map(([x, z]) => `${z}× \`${gn.get(x) || 'gegenstand #' + x}\``).join('  \n'));
    }
    text();
  } else if (g === 'gesichter') {
    const b = bild('kopf', nr); if (b) R.push(b);
    text();
  } else if (g === 'bilder') {
    const b = spielBild('ort', nr), u = b && info.rohBildUrl?.(`ort_${nr}`, { ...b, zoom: 1 }); if (u) R.push(`![${name}](${u})`);
    text();
  } else if (g === 'goetter') {
    const b = bild('gott', nr); if (b) R.push(b + (nr === 14 ? '  \n*Ifirn hat kein eigenes Zeichen, der Tempel zeigt das des Firun.*' : ''));
    text();
  } else { if (!h) return null; text(); }
  if (!R.length) return null;
  if (!T && /^(talente|zauber|gegenstaende|monster|gesichter)$/.test(g)) R.push('*Werte und Bilder zeigt die Hilfe, wenn der Spielordner mit SCHICK.DAT und SCHICKM.EXE bekannt ist.*');
  return R.join('\n\n');
}

/* --- Definition: eigener Name oder lade "datei" --- */
function definition(wort, zeile, info, wo) {   // wo: {datei, zeile ab 0} im Skript oder {json: 'orte/x.json'}, für Marken
  const mk = markeVon(wort, info, wo);
  if (mk) { if (!wo.json) return { datei: path.join(info.ordner, mk.karte), zeile: mk.marke.zeile }; const b = markeVerweise(info, mk).find(v => v.block) || (wo.zeile !== mk.marke.zeile - 1 && { datei: mk.karte, zeile: mk.marke.zeile }); return b ? { datei: path.join(info.ordner, b.datei), zeile: b.zeile } : null; }   // ohne Block: von "feld" zur Marke
  const l = /^\s*lade\s+"([^"]+)"/.exec(zeile); if (l) return { datei: path.join(info.ordner, 'skripte', l[1] + '.abt'), zeile: 1 };
  const ga = /^geb(ä|ae)udearten\.(.+)$/.exec(wort); if (ga) { const g = gebaeudearten(info).get(ascii(ga[2])); return g ? { datei: path.join(info.ordner, 'allgemein', 'gebaeudearten.json'), zeile: g.zeile } : null; }
  const ka = /^k(ä|ae)mpfe\.(.+)$/.exec(wort); if (ka) { const k = kampfNamen(info).get(ascii(ka[2])); return k ? { datei: path.join(info.ordner, k.datei), zeile: k.zeile } : null; }
  const t = /^(texte|namen|ressourcen)\.(.+)$/i.exec(wort); if (t) { const e = tabelle(info, t[1]).get(ascii(t[2])); return e ? { datei: path.join(info.ordner, 'allgemein', TABELLE[ascii(t[1])]), zeile: e.zeile } : null; }
  const e = eigen(info, wort.split('.').pop()); return e ? { datei: path.join(info.ordner, e.datei), zeile: e.zeile } : null;
}

/* --- texte. und namen.: wo steht der Eintrag, wer nennt ihn --- */
const TABELLE = { texte: 'texte_de.json', namen: 'namen.json', ressourcen: 'ressourcen.json' };
function tabelle(info, art) { return ascii(art) === 'namen' ? info.namen : ascii(art) === 'ressourcen' ? info.ressourcen : info.texte; }
const EINTRAG_IN = (art, d) => art === 'namen' ? d === 'allgemein/namen.json' : art === 'ressourcen' ? d === 'allgemein/ressourcen.json' : /^allgemein\/texte_\w+\.json$/.test(d);   // d: Pfad im Abenteuer
// Alle Stellen zu texte.x oder namen.x: Skripte, JSON-Dateien, der Eintrag selbst und seine Übersetzungen. {datei, zeile ab 1, spalte ab 0, laenge}
function verweise(wort, info, wo) {
  const mk = markeVon(wort, info, wo); if (mk) return markeVerweise(info, mk);
  const ka = /^k(?:ä|ae)mpfe\.(.+)$/.exec(wort); if (ka) {   // im Skript kämpfe.x, dazu der Eintrag in der Karte
    const k = kampfNamen(info).get(ascii(ka[1])), R = [];
    if (k) for (const [d, Z] of Object.entries(info.zeilen)) Z.forEach((s, i) => { for (const x of s.replace(/"[^"]*"|#.*$/g, y => ' '.repeat(y.length)).matchAll(new RegExp(`(?<![${BUCHSTABE}.])(kämpfe|kaempfe)\\.(${WORT})`, 'g'))) if (ascii(x[2]) === ascii(k.name)) R.push({ datei: d, zeile: i + 1, spalte: x.index, laenge: x[0].length, vorsatz: x[1].length + 1 }); });
    if (k) R.push({ datei: k.datei, zeile: k.zeile, spalte: k.spalte, laenge: k.name.length, vorsatz: 0, eintrag: true });
    return R;
  }
  const m = /^(texte|namen|ressourcen)\.(.+)$/i.exec(wort); if (!m) return [];
  const art = ascii(m[1]), name = ascii(m[2]), R = [], im = new RegExp(`\\b(texte|namen|ressourcen)\\.(${WORT})`, 'gi');
  for (const [d, Z] of Object.entries(info.zeilen)) Z.forEach((s, i) => { const ohne = s.replace(/"[^"]*"|#.*$/g, x => ' '.repeat(x.length)); for (const x of ohne.matchAll(im)) if (ascii(x[1]) === art && ascii(x[2]) === name) R.push({ datei: d, zeile: i + 1, spalte: x.index, laenge: x[0].length, vorsatz: x[1].length + 1 }); });
  for (const [d, Z] of Object.entries(info.json)) {
    const eintrag = EINTRAG_IN(art, d);
    Z.forEach((s, i) => {
      if (eintrag) { for (const x of s.matchAll(/"([^"\\]+)"\s*:/g)) if (ascii(x[1]) === name) R.push({ datei: d, zeile: i + 1, spalte: x.index + 1, laenge: x[1].length, vorsatz: 0, eintrag: true }); }
      else if (art !== 'ressourcen') for (const x of s.matchAll(/"(texte|namen)\.([^"\\]+)"/g)) if (x[1] === art && ascii(x[2]) === name) R.push({ datei: d, zeile: i + 1, spalte: x.index + 1, laenge: x[0].length - 2, vorsatz: x[1].length + 1 });
    });
  }
  return R;
}
// Umbenennen (F2): texte.x, namen.x, ressourcen.x überall, dazu der Eintrag selbst und bei texte. jede Übersetzung.
// -> {fehler} oder {aenderungen: [{datei, zeile ab 1, spalte ab 0, laenge, text}]}
function umbenennen(wort, neu, info) {
  const ka = /^k(?:ä|ae)mpfe\.(.+)$/.exec(wort);
  if (ka) {
    neu = String(neu).trim().replace(/^k(ä|ae)mpfe\./i, ''); const K = kampfNamen(info);
    if (!/^[a-z0-9_äöüß]{1,40}$/.test(neu)) return { fehler: 'Nur Kleinbuchstaben, Ziffern und _' };
    if (!K.has(ascii(ka[1]))) return { fehler: `${wort} steht in keiner Karte und nicht in allgemein/kaempfe.json` };
    if (ascii(neu) !== ascii(ka[1]) && K.has(ascii(neu))) return { fehler: `kämpfe.${neu} gibt es schon` };
    return { aenderungen: verweise(wort, info).map(v => ({ datei: v.datei, zeile: v.zeile, spalte: v.spalte + v.vorsatz, laenge: v.laenge - v.vorsatz, text: neu })) };
  }
  const m = /^(texte|namen|ressourcen)\.(.+)$/i.exec(wort); if (!m) return { fehler: 'Umbenennen geht bei texte., namen., ressourcen. und kämpfe.' };
  const art = ascii(m[1]); neu = String(neu).trim().replace(new RegExp(`^${m[1]}\\.`, 'i'), '');
  if (!/^[a-z0-9_äöüß]+$/.test(neu)) return { fehler: 'Nur Kleinbuchstaben, Ziffern und _' };
  if (!tabelle(info, art).has(ascii(m[2]))) return { fehler: `${wort} steht nicht in ${TABELLE[art]}` };
  if (ascii(neu) !== ascii(m[2]) && tabelle(info, art).has(ascii(neu))) return { fehler: `${art}.${neu} gibt es schon` };
  return { aenderungen: verweise(wort, info).map(v => ({ datei: v.datei, zeile: v.zeile, spalte: v.spalte + v.vorsatz, laenge: v.laenge - v.vorsatz, text: neu })) };
}
/* --- Felder mit Namen in orte/*.json ("felder", links ein Buchstabe aus dem Plan oder die Lage "0,5,2"), im Skript "stelle fackel" und "truhe kiste" im Block des Orts oder Dungeons, auch "keller.fackel" --- */
function karteVon(info, e) {   // Ort oder Dungeon -> 'orte/x.json' oder null
  if (e.art === 'dungeon') { const m = /"([^"]+)"/.exec(e.zeile_text); return m ? `orte/${m[1]}.json` : null; }
  if (e.art !== 'ort') return null;
  const Z = info.zeilen[e.datei] || [];
  for (let i = e.zeile; i < Z.length && (leer(Z[i]) || einzug(Z[i])); i++) { const m = /^\s+plan\s+"([^"]+)"/.exec(Z[i]); if (m) return `orte/${m[1]}.json`; }
  return null;
}
const LAGE = /^\d+\s*,\s*\d+(\s*,\s*\d+)?$/;   // "0,5,2" im Dungeon, "5,2" in der Stadt und im Dungeon mit einer Ebene
function markenIn(info, karte) {   // -> Map ascii(name) -> {name, buchstabe (null bei einer Lage), zeile ab 1, spalte ab 0, laenge, feld (die art), pos}
  const R = new Map(), Z = info.json[karte]; if (!Z) return R;
  let J; try { J = JSON.parse(Z.join('\n')); } catch { return R; }
  const M = J && J.felder; if (!M || typeof M !== 'object') return R;
  const ab = Z.findIndex(z => /"felder"\s*:/.test(z));
  const lagen = J.ebenen ? J.ebenen.map((e, n) => [n, e]) : J.plan ? [[null, J.plan]] : [];
  for (const [b, v] of Object.entries(M)) {
    const name = typeof v === 'string' ? v : v && v.name; if (!name) continue;
    let zeile = 0, spalte = 0;
    for (let i = Math.max(ab, 0); i < Z.length && !zeile; i++) { const x = new RegExp(`"${b.replace(/[^\w]/g, '\\$&')}"\\s*:\\s*(\\{[^}]*"name"\\s*:\\s*)?"${name}"`).exec(Z[i]); if (x) { zeile = i + 1; spalte = x.index + x[0].length - name.length - 1; } }
    let pos = null; const lage = LAGE.test(b);
    if (lage) { pos = b.split(',').map(Number); if (J.ebenen && pos.length === 2) pos = [0, ...pos]; }
    else for (const [n, L] of lagen) for (let y = 0; y < L.length && !pos; y++) { const x = String(L[y]).indexOf(b); if (x >= 0) pos = n === null ? [x, y] : [n, x, y]; }
    R.set(ascii(name), { name, buchstabe: lage ? null : b, zeile, spalte, laenge: name.length, feld: typeof v === 'object' ? v.art : null, pos });
  }
  return R;
}
function orteMitKarte(info) { return info.eigene.filter(e => e.art === 'ort' || e.art === 'dungeon').map(e => ({ e, karte: karteVon(info, e) })).filter(x => x.karte && info.json[x.karte]); }
// Wo im Block eines Orts oder Dungeons ein Feld ohne den Namen der Karte davor steht: stelle x, truhe x, eingang x, ausgang x, springe x, flucht_nach x, kartenfeld_setze x, kartenfeld(x)
const feldStellen = wort => new RegExp(`(?:^\\s+(?:stelle|truhe|eingang|ausgang)\\s+|(?<![${BUCHSTABE}.])(?:springe|flucht_nach|kartenfeld_setze)\\s+|(?<![${BUCHSTABE}.])kartenfeld\\()(${wort})(?![${BUCHSTABE}.0-9])`, 'g');
// Welche Marke meint das Wort? wo = {datei, zeile ab 0} im Skript, oder {json: 'orte/x.json'}. -> {ort, karte, marke} oder null
function markeVon(wort, info, wo) {
  if (!wo) return null;
  const O = orteMitKarte(info), finde = (o, n) => { const m = markenIn(info, o.karte).get(ascii(n)); return m ? { ort: o.e.name, karte: o.karte, marke: m } : null; };
  const p = String(wort).split('.');
  if (p.length === 2) { const o = O.find(x => ascii(x.e.name) === ascii(p[0])); if (o) return finde(o, p[1]); }
  if (wo.json) { const o = O.find(x => x.karte === wo.json) || { e: { name: wo.json.replace(/^orte\/|\.json$/g, '') }, karte: wo.json }; return p.length === 1 ? finde(o, wort) : null; }
  const Z = info.zeilen[wo.datei]; if (!Z || p.length !== 1 || !feldStellen(wort).test((Z[wo.zeile] || '').replace(/"[^"]*"|#.*$/g, x => ' '.repeat(x.length)))) return null;
  const k = oben(Z, wo.zeile), o = k >= 0 && O.find(x => x.e.datei === wo.datei && x.e.zeile === k + 1);
  return o ? finde(o, wort) : null;
}
function markeVerweise(info, m) {   // die Marke selbst, "feld": "name" in ihrer Karte, "stelle name" und "truhe name" im Block, "ort.name" überall
  const R = [{ datei: m.karte, zeile: m.marke.zeile, spalte: m.marke.spalte, laenge: m.marke.laenge, vorsatz: 0, eintrag: true }], n = ascii(m.marke.name);
  const p = m.marke.pos, Zk = info.json[m.karte] || [], pz = p && m.marke.buchstabe && planZeilen(Zk)[p.length === 3 ? p[0] * 16 + p[2] : p[1]];   // der Buchstabe im Plan
  if (pz !== undefined && pz !== null && pz !== false && p) R.push({ datei: m.karte, zeile: pz + 1, spalte: Zk[pz].indexOf('"') + 1 + p[p.length - 2], laenge: 1, vorsatz: 0 });
  (info.json[m.karte] || []).forEach((s, i) => { for (const x of s.matchAll(/"(?:feld|flucht|ziel)"\s*:\s*"([^"]+)"/g)) if (ascii(x[1]) === n) R.push({ datei: m.karte, zeile: i + 1, spalte: x.index + x[0].length - x[1].length - 1, laenge: x[1].length, vorsatz: 0 }); });
  const o = info.eigene.find(e => (e.art === 'ort' || e.art === 'dungeon') && ascii(e.name) === ascii(m.ort)), q = new RegExp(`(^|[^${BUCHSTABE}.])(${m.ort})\\.(${WORT})`, 'g');
  for (const [d, Z] of Object.entries(info.zeilen)) {
    let im = false;
    Z.forEach((s, i) => {
      if (!leer(s) && !einzug(s)) im = !!o && o.datei === d && o.zeile === i + 1;
      const ohne = s.replace(/"[^"]*"|#.*$/g, x => ' '.repeat(x.length));
      if (im) for (const b of ohne.matchAll(feldStellen(WORT))) if (ascii(b[1]) === n) R.push({ datei: d, zeile: i + 1, spalte: b.index + b[0].length - b[1].length, laenge: b[1].length, vorsatz: 0, block: /^\s+(stelle|truhe)\s/.test(b[0]) });
      for (const x of ohne.matchAll(q)) if (ascii(x[3]) === n) R.push({ datei: d, zeile: i + 1, spalte: x.index + x[1].length, laenge: x[0].length - x[1].length, vorsatz: x[2].length + 1 });
    });
  }
  return R;
}
function markeHilfe(info, m, wo) {
  const p = m.marke.pos, wo_ = p ? (p.length === 3 ? `Ebene ${p[0]}, x ${p[1]}, y ${p[2]}` : `x ${p[0]}, y ${p[1]}`) : 'nicht im Plan';
  const B = markeVerweise(info, m).filter(v => v.block);
  return `**Feld \`${m.marke.name}\`** in ${m.karte}\n\n${m.marke.buchstabe ? `Buchstabe \`${m.marke.buchstabe}\`, ` : ''}${wo_}` + (m.marke.feld ? `, wird ${m.marke.feld}` : '') +
    (wo && wo.json ? '\n\n' + (B.length ? B.map(v => `${v.datei}:${v.zeile} \`${info.zeilen[v.datei][v.zeile - 1].replace(/\s*#.*$/, '').trim()}\``).join('\n\n') + '\n\nF12 springt hin.' : `Kein Block im Skript. Im Block von \`${m.ort}\`: \`stelle ${m.marke.name}\` oder \`truhe ${m.marke.name}\`.`)
      : '\n\nF12 springt in die Karte.') + ' Alle Stellen zeigt Umschalt+F12.';
}
// Zeilen des Plans in der Datei, der Reihe nach (Ebene 0 zuerst): nur ein Text je Zeile, nach "plan" oder "ebenen", vor "felder"
function planZeilen(zeilen) {
  const a = zeilen.findIndex(z => /"(plan|ebenen)"\s*:/.test(z)); if (a < 0) return [];
  const R = []; for (let i = a + 1; i < zeilen.length && !/"felder"\s*:/.test(zeilen[i]); i++) if (/^\s*"[^"\\]*"\s*,?\s*$/.test(zeilen[i])) R.push(i);
  return R;
}
// Zeichen im Plan mit Namen (zeilen der Karte, nr und spalte ab 0) -> {name, start, ende, ziel: {zeile, spalte} ab 0}: sein Buchstabe unter "felder", oder null
function planMarke(zeilen, nr, spalte) {
  if (!planZeilen(zeilen).includes(nr)) return null;
  const q = zeilen[nr].indexOf('"'), c = zeilen[nr][spalte]; if (spalte <= q || !c || c === '"' || !/[a-z0-9]/.test(c)) return null;
  const ab = zeilen.findIndex(z => /"felder"\s*:/.test(z)); if (ab < 0) return null;
  for (let i = ab; i < zeilen.length; i++) {
    const x = new RegExp(`"${c}"\\s*:\\s*(?:"([^"\\\\]*)"|\\{[^}]*?"name"\\s*:\\s*"([^"\\\\]*)")`).exec(zeilen[i]);
    if (x) return { name: x[1] ?? x[2], start: spalte, ende: spalte + 1, ziel: { zeile: i, spalte: x.index + 1 } };
    if (i > ab && /^\s*\}/.test(zeilen[i])) break;
  }
  return null;
}
// Buchstabe unter "felder" (zeilen der Karte, nr und spalte ab 0) -> {start, ende, ziel: {zeile, spalte} ab 0}: wo er im Plan steht, oder null
function markeImPlan(zeilen, nr, spalte) {
  const ab = zeilen.findIndex(z => /"felder"\s*:/.test(z)); if (ab < 0 || nr < ab) return null;
  let tief = 0; for (let i = ab; i < nr; i++) for (const c of zeilen[i].replace(/"(?:[^"\\]|\\.)*"/g, '')) tief += c === '{' ? 1 : c === '}' ? -1 : 0;
  if (tief <= 0 && nr > ab) return null;   // "felder" ist schon zu
  for (const x of zeilen[nr].matchAll(/"([^"\\]+)"\s*:/g)) {
    if (spalte <= x.index || spalte > x.index + x[1].length + 1 || x[1] === 'felder') continue;
    if (x[1] === 'name' || x[1] === 'art' || x[1].length !== 1) return null;   // eine Lage wie "0,5,2" steht nicht im Plan
    for (let i = 0; i < zeilen.length; i++) {   // Zeilen des Plans: nur ein Text je Zeile, vor "felder" in "plan" oder "ebenen"
      if (i === ab) break; const r = /^\s*"([^"]*)"\s*,?\s*$/.exec(zeilen[i]); if (!r) continue;
      const k = r[1].indexOf(x[1]); if (k >= 0) return { start: x.index + 1, ende: x.index + 1 + x[1].length, ziel: { zeile: i, spalte: zeilen[i].indexOf('"') + 1 + k } };
    }
    return null;
  }
  return null;
}
// Name unter "felder" oder "feld": "name" (auch flucht, ziel) in orte/*.json -> {wort, start, ende} oder null
function jsonMarke(datei, zeilen, nr, spalte, info) {
  const k = String(datei).replace(/\\/g, '/').match(/orte\/[^/]+\.json$/); if (!k) return null;
  for (const x of zeilen[nr].matchAll(/"([^"\\]*)"/g)) {
    if (spalte <= x.index || spalte > x.index + x[1].length + 1) continue;
    const m = markeVon(x[1], info, { json: k[0] }); if (!m || (m.marke.zeile !== nr + 1 && !/"(feld|flucht|ziel)"\s*:\s*$/.test(zeilen[nr].slice(0, x.index)))) return null;
    return { wort: x[1], start: x.index + 1, ende: x.index + 1 + x[1].length, karte: k[0] };
  }
  return null;
}

// Was steht in einer JSON-Datei an der Stelle? Ein Verweis "texte.x" oder in texte_de.json und namen.json der Name eines Eintrags. -> {wort, start, ende} oder null
/* --- Gebäudearten (allgemein/gebaeudearten.json) und die Häuser des Spiels (aussehen.x) --- */
const AUSSEHEN = { steinhaus: 'Steinhaus mit Strohdach, Treppe vor der Tür (Haus 1 des Spiels, `a` im Plan)', blockhaus: 'Blockhaus aus Stämmen mit rot-weißen Fensterläden (Haus 2, `b`)', fachwerk: 'Fachwerkhaus (Haus 3, `c`)', ziegeldach: 'Steinhaus mit rotem Ziegeldach und Efeu (Haus 4, `d`)' };
/* --- Kämpfe mit "name" in orte/*.json und allgemein/kaempfe.json, im Skript kämpfe.x --- */
function kampfNamen(info) {   // -> Map name -> {name, datei, zeile ab 1, spalte ab 0, gegner, feld}
  const R = new Map();
  for (const [datei, Z] of Object.entries(info.json || {})) {
    if (!/^orte\/|^allgemein\/kaempfe\.json$/.test(datei)) continue;
    const ab = Z.findIndex(z => /"k(ä|ae)mpfe"\s*:/.test(z)); if (ab < 0) continue;
    let J; try { J = JSON.parse(Z.join('\n')); } catch { continue; }
    for (const k of [].concat(J['kämpfe'] || J.kaempfe || [])) {
      if (!k || typeof k.name !== 'string' || R.has(ascii(k.name))) continue;
      let zeile = 0, spalte = 0; for (let i = ab; i < Z.length && !zeile; i++) { const x = new RegExp(`"name"\\s*:\\s*"${k.name.replace(/[^\wäöüß]/g, '\\$&')}"`).exec(Z[i]); if (x) { zeile = i + 1; spalte = x.index + x[0].length - k.name.length - 1; } }
      const zahl = new Map(); for (const g of k.gegner || []) { const n = String(g && g.art || g).replace(/^monster\./, ''); zahl.set(n, (zahl.get(n) || 0) + 1); }
      R.set(ascii(k.name), { name: k.name, datei, zeile, spalte, feld: k.feld, gegner: [...zahl].map(([n, z]) => `${z}x ${n}`).join(', ') });
    }
  }
  return R;
}
function kampfHilfe(k) { return `**Kampf ${k.name}**\n\nGegner: ${k.gegner || '?'}${k.feld ? '\n\nbeginnt von selbst auf dem Feld ' + JSON.stringify(k.feld) : ''}\n\n${k.datei}, Zeile ${k.zeile}. Im Skript: \`wenn kampf(kämpfe.${k.name}) = kampfausgang.gewonnen\``; }
function gebaeudearten(info) {   // -> Map name -> {name, zeile ab 1, wie, aussehen}
  const R = new Map(), Z = info.json?.['allgemein/gebaeudearten.json'] || [];
  Z.forEach((s, i) => { const m = /^\s*"([^"\\]+)"\s*:\s*\{(.*)$/.exec(s); if (!m || m[1] === 'notiz') return; const w = k => (new RegExp(`"${k}"\\s*:\\s*"([^"\\\\]*)"`).exec(m[2]) || [])[1]; R.set(ascii(m[1]), { name: m[1], zeile: i + 1, wie: w('wie'), aussehen: w('aussehen') }); });
  return R;
}
function aussehenText(a, info) {
  if (!a) return 'Steinhaus, wie ohne Angabe';
  const m = /^aussehen\.(.+)$/.exec(a); if (m) return AUSSEHEN[ascii(m[1])] ? `\`${a}\`: ${AUSSEHEN[ascii(m[1])]}` : `\`${a}\` gibt es nicht, möglich: ${Object.keys(AUSSEHEN).map(k => 'aussehen.' + k).join(', ')}`;
  return (info.aussehen || []).includes(a) ? `eigene Bilder in \`bilder/gebaeude/${a}/\`` : `\`bilder/gebaeude/${a}/\` fehlt oder hat keine Bilder`;
}
function jsonWort(datei, zeile, spalte) {
  const n = String(datei).split(/[\\/]/).pop(), eintrag = n === 'namen.json' ? 'namen' : n === 'ressourcen.json' ? 'ressourcen' : /^texte_\w+\.json$/.test(n) ? 'texte' : null;
  for (const x of zeile.matchAll(/"([^"\\]*)"(\s*:)?/g)) {
    if (spalte <= x.index || spalte > x.index + x[1].length + 1) continue;
    if (eintrag && x[2] && x[1] !== 'notiz') return { wort: eintrag + '.' + x[1], start: x.index + 1, ende: x.index + 1 + x[1].length };
    if (/^(texte|namen)\.[^.]+$/.test(x[1]) || /^(geb(ä|ae)udearten|aussehen)\.[^.]+$/.test(x[1])) return { wort: x[1], start: x.index + 1, ende: x.index + 1 + x[1].length };
    if (n === 'gebaeudearten.json' && x[2] && x[1] !== 'notiz' && !/^(wie|aussehen)$/.test(x[1])) return { wort: 'gebäudearten.' + x[1], start: x.index + 1, ende: x.index + 1 + x[1].length };
  }
  return null;
}

/* --- Karten: was bedeutet das Zeichen unter dem Mauszeiger? Im Plan einer Stadt, in den Ebenen eines Dungeons und bei "art" unter "felder".
   Die Zeichen stehen so in docs/dsa-script/daten.md und Nativ/abenteuer/daten.c --- */
const KARTENZEICHEN = {
  dungeon: { '#': 'Wand', '.': 'Gang', D: 'Tür. Verschlossen ist sie nur, wenn sie unter `türen` steht', v: 'Treppe hinab, oder ein Tor wie der Ausgang (`treppen`, `tore`)', '^': 'Treppe hinauf, oder ein Tor wie der Ausgang (`treppen`, `tore`)', B: 'Säule, versperrt den Weg', C: 'Truhe, ihr Inhalt steht im Skript bei `truhe`', G: 'sieht aus wie eine Wand, das Skript kann sie öffnen: `kartenfeld_setze x, y, kartenarten.gang`' },
  stadt: { '.': 'Straße, nur hier kann man gehen', ',': 'Wiese', '~': 'Wasser', a: 'Wohnhaus, Form 1', b: 'Wohnhaus, Form 2', c: 'Wohnhaus, Form 3', d: 'Wohnhaus, Form 4' },
};
// "art" unter "felder": ein Wort statt des Zeichens (Nativ/abenteuer/daten.c: feldwoerter)
const FELDWOERTER = { gang: '.', tür: 'D', säule: 'B', truhe: 'C', geheimwand: 'G', treppe_hinab: 'v', treppe_hinauf: '^', ausgang: '^', ausgang_hinab: 'v' };
const AUSGANG = 'Ausgang: sieht aus wie eine Treppe und führt aus dem Dungeon, dorthin, wo die Gruppe ihn betrat. Braucht keinen Eintrag unter `tore` und keine Zeile im Skript';   // art ausgang, ausgang_hinab
function kartenHilfe(zeilen, nr, spalte) {   // zeilen der Datei, nr und spalte ab 0 -> Markdown oder null
  const text = zeilen.join('\n'), dungeon = /"ebenen"\s*:/.test(text), stadt = !dungeon && /"plan"\s*:/.test(text); if (!dungeon && !stadt) return null;
  const Z = KARTENZEICHEN[dungeon ? 'dungeon' : 'stadt'], z = zeilen[nr];
  const marken = {}, mi = text.search(/"felder"\s*:\s*\{/); let mb = null;
  if (mi >= 0) { let t = 0, k = text.indexOf('{', mi); const a = k; for (; k < text.length; k++) { if (text[k] === '{') t++; else if (text[k] === '}' && !--t) break; } mb = [null, text.slice(a + 1, k)]; }
  if (mb) for (const m of mb[1].matchAll(/"([^"\\])"\s*:\s*(?:"([^"\\]*)"|\{([^}]*)\})/g)) marken[m[1]] = { name: m[2] ?? (/"name"\s*:\s*"([^"\\]*)"/.exec(m[3] || '') || [])[1], feld: (/"art"\s*:\s*"([^"\\]*)"/.exec(m[3] || '') || [])[1] };
  const gebaeude = c => { const g = new RegExp(`"${c}"\\s*:\\s*\\{([^}]*)\\}`).exec(text.slice(text.search(/"geb(ä|ae)ude"\s*:/))); if (!g) return null; const w = k => (new RegExp(`"${k}"\\s*:\\s*"?([^",}]*)`).exec(g[1]) || [])[1]; return [w('art'), w('name')].filter(Boolean).join(', '); };
  const bedeutung = c => {
    if (Z[c]) return Z[c];
    if (stadt && /[A-Z]/.test(c)) { const g = gebaeude(c); return g ? `Gebäude: ${g}` : 'Gebäude, steht aber nicht unter `gebäude`'; }
    if (stadt && /[e-z]/.test(c) && !marken[c] && gebaeude(c)) return `Wohnhaus: ${gebaeude(c)}`;
    if (marken[c]) { const f = marken[c].feld, w = f && FELDWOERTER[f.replace('tuer', 'tür').replace('saeule', 'säule')]; return `Feld **${marken[c].name}**, im Skript \`stelle ${marken[c].name}\`. Darunter liegt ${f ? `\`${f}\`: ${w ? Z[w] : 'unbekannt, möglich: ' + Object.keys(FELDWOERTER).join(', ')}` : dungeon ? 'ein Gang' : 'eine Straße'}`; }
    return 'unbekanntes Zeichen, es fehlt unter `felder`';
  };
  // "art": "truhe" unter "felder"
  const fm = /"art"\s*:\s*"([^"\\]*)"/.exec(z), fw = fm && FELDWOERTER[fm[1].replace('tuer', 'tür').replace('saeule', 'säule')];
  if (fw && spalte >= fm.index && spalte <= fm.index + fm[0].length && /"felder"/.test(zeilen.slice(0, nr + 1).join('\n').slice(-4000))) return `\`${fm[1]}\`: ${/^ausgang/.test(fm[1]) ? AUSGANG : Z[fw]}.\n\nDas Feld wird im Spiel dazu, im Plan steht weiter sein Buchstabe. Ohne Namen schreibt man im Plan \`${fw}\``;
  // eine Zeile der Karte: nur Text in Anführungszeichen, darüber "plan" oder "ebenen"
  const r = /^(\s*)"([^"\\]*)"\s*,?\s*$/.exec(z); if (!r) return null;
  const x = spalte - r[1].length - 1; if (x < 0 || x >= r[2].length) return null;
  let y = 0, ebene = -1, i = nr - 1;
  for (; i >= 0 && /^\s*"[^"\\]*"\s*,?\s*$/.test(zeilen[i]); i--) y++;
  if (dungeon) { if (!/^\s*\[\s*$/.test(zeilen[i] || '')) return null; for (let k = i; k >= 0 && !/"ebenen"\s*:/.test(zeilen[k]); k--) if (/^\s*\[\s*$/.test(zeilen[k])) ebene++; }
  else if (!/"plan"\s*:/.test(zeilen[i] || '')) return null;
  const c = r[2][x];
  return `**Feld ${dungeon ? `[${ebene}, ${x}, ${y}]` : `${x}, ${y}`}** (${dungeon ? `Ebene ${ebene}, ` : ''}x ${x}, y ${y}, gezählt ab 0 von links oben) \`${c}\`: ${bedeutung(c)}\n\n[Alle Zeichen der Karten](${ANLEITUNG}daten.md#${dungeon ? 'zeichen-in-den-ebenen' : 'zeichen-im-stadtplan'})`;
}

/* --- Vorschläge in den JSON-Dateien: feste Werte zu bekannten Schlüsseln, dazu "texte. und "namen. ---
   Die Listen stehen so in Nativ/abenteuer/daten.c (richtung, gebaeudeart, goetter), kern_test.js vergleicht */
const JSONWERTE = {
  richtung: ['nord', 'ost', 'süd', 'west'],
  gebaeudeart: ['kneipe', 'heiler', 'krämer', 'waffenhändler', 'kräuterhändler', 'herberge', 'schmied', 'tempel', 'sonder', 'markt', 'wegweiser'],
  goetter: ['praios', 'rondra', 'efferd', 'travia', 'boron', 'hesinde', 'firun', 'phex', 'peraine', 'ingerimm', 'rahja', 'swafnir', 'ifirn'],
};
function jsonVorschlaege(zeilen, nr, spalte, info, L) {   // zeilen der Datei, nr ab 0 -> {teil, liste} oder null
  const vor = zeilen[nr].slice(0, spalte), m = /"([^"]*)$/.exec(vor); if (!m || (vor.slice(0, m.index).match(/"/g) || []).length % 2) return null;
  if (/^(texte|namen)\./.test(m[1])) return vorschlaege(m[1], info, L);
  const davor = vor.slice(0, m.index), k = /"([^"]+)"\s*:\s*$/.exec(davor), liste = /"([^"]+)"\s*:\s*\[[^\]]*$/.exec(davor);
  const schluessel = k ? ascii(k[1]) : liste ? ascii(liste[1]) : null; if (!schluessel) return null;
  // Werte, die schon beim selben Schlüssel im Dokument stehen, schlägt der JSON-Editor selbst vor (VS Code und Monaco): sonst stünden sie doppelt da
  const da = new Set(); for (const z of zeilen) for (const x of z.matchAll(/"([^"\\]+)"\s*:\s*"([^"\\]*)"/g)) if (ascii(x[1]) === schluessel) da.add(x[2]);
  const werte = (W, art) => ({ teil: m[1], liste: W.filter(w => !da.has(w)).map(w => ({ label: w, art: 'name', detail: art })) });
  const gruppe = g => L.namen[g].filter(x => !x[2] && x[0] !== 'kein').map(x => x[0]);
  if (/^(blick|zielblick|fluchtblick|tuer|bild)$/.test(schluessel)) return werte(JSONWERTE.richtung, 'Richtung');
  if (schluessel === 'art' && k && zeilen.some(z => /"ebenen"\s*:/.test(z)) && zeilen.slice(0, nr + 1).reverse().find(z => /"(felder|tore|treppen|tueren|türen|kaempfe|kämpfe)"\s*:/.test(z))?.includes('felder'))   // "art" unter "felder" im Dungeon: was dort liegt
    return { teil: m[1], liste: Object.entries(FELDWOERTER).map(([w, c]) => ({ label: w, art: 'name', detail: (/^ausgang/.test(w) ? AUSGANG : KARTENZEICHEN.dungeon[c]).split(/[.,:]/)[0], doku: `${/^ausgang/.test(w) ? AUSGANG : KARTENZEICHEN.dungeon[c]}.\n\nDas Feld wird im Spiel dazu, im Plan steht weiter sein Buchstabe. Ohne Namen schreibt man im Plan \`${c}\`` })) };
  if (schluessel === 'gott') return werte(JSONWERTE.goetter, 'Gott');
  // Gegner und Beute heißen wie im Skript, mit der Gruppe davor
  const monster = () => werte([...gruppe('monster'), ...info.eigene.filter(e => e.art === 'monster').map(e => e.name)].map(n => 'monster.' + n), 'Monster');
  if (schluessel === 'beute' || schluessel === 'gegenstand') return werte([...gruppe('gegenstände'), ...info.eigene.filter(e => e.art === 'gegenstand').map(e => e.name)].map(n => 'gegenstände.' + n), 'Gegenstand');
  if (schluessel === 'gegner' && liste && !k) return monster();
  if (schluessel === 'kampfplatz') return { teil: m[1], liste: (L.namen['kampfplätze'] || []).map(x => ({ label: 'kampfplätze.' + x[0], art: 'name', detail: `Kampfplatz ${x[1]}`, doku: inhaltHilfe('kampfplätze', x[0], x[1], L, {}) || undefined })) };
  const eigeneArten = () => [...gebaeudearten(info).values()].map(g => ({ label: 'gebäudearten.' + g.name, art: 'name', detail: `wie ${g.wie || '?'}`, doku: `wie \`${g.wie || '?'}\`, ${aussehenText(g.aussehen, info)}` }));
  if (schluessel === 'wie') return { teil: m[1], liste: [...JSONWERTE.gebaeudeart.filter(a => !/^(tempel|markt|wegweiser)$/.test(a)), 'wohnhaus'].map(w => ({ label: w, art: 'name', detail: w === 'wohnhaus' ? 'Haus ohne Funktion' : 'Gebäudeart' })) };
  if (schluessel === 'aussehen') return { teil: m[1], liste: [...Object.entries(AUSSEHEN).map(([k, t]) => ({ label: 'aussehen.' + k, art: 'name', detail: t.split(' (')[0], doku: t })), ...(info.aussehen || []).map(a => ({ label: a, art: 'name', detail: 'eigene Bilder', doku: `eigene Bilder in \`bilder/gebaeude/${a}/\`` }))] };
  if (schluessel === 'art') {   // im Stadtplan unter "gebäude", im Kampf unter "gegner"
    for (let i = nr; i >= 0; i--) {
      if (/"geb(ä|ae)ude"\s*:/.test(zeilen[i])) { const w = werte([...JSONWERTE.gebaeudeart, 'wohnhaus'], 'Gebäudeart'); w.liste.push(...eigeneArten()); return w; }
      if (/"gegner"\s*:/.test(zeilen[i])) return monster();
    }
  }
  return null;
}

/* --- Meldungen von abenteuer/pruefen.mjs: "Fehler: start.abt, Zeile 68: text" --- */
function meldungen(ausgabe, ordner) {
  const R = [];
  for (const z of ausgabe.split(/\r?\n/)) {
    const m = /^\s*(Fehler|Hinweis): (.*)$/.exec(z); if (!m) continue;
    const d = /^([^\s:,][^:,]*\.(?:abt|json|png|txt))(?:, Zeile (\d+))?: (.*)$/.exec(m[2]);
    R.push({ fehler: m[1] === 'Fehler', datei: path.join(ordner, d ? d[1] : 'start.abt'), zeile: d && d[2] ? +d[2] : 1, genau: !!(d && d[2]), text: d ? d[3] : m[2] });
  }
  return R;
}

/* --- Ordner des Abenteuers zu einer Datei: wo start.abt liegt, bis zwei Ebenen darüber --- */
/* --- Ausgabe des Spiels: eine Zeile in UTF-8, sonst in den Zeichen des Spiels (DOS, Codepage 850) --- */
function ausgabeText(buf) {
  const u = Buffer.from(buf).toString('utf8'); if (!u.includes('\uFFFD')) return u;
  const DOS = { 0x84: 'ä', 0x94: 'ö', 0x81: 'ü', 0x8e: 'Ä', 0x99: 'Ö', 0x9a: 'Ü', 0xe1: 'ß', 0x82: 'é' };
  return [...Buffer.from(buf)].map(c => DOS[c] ?? String.fromCharCode(c)).join('');
}
/* Stellen im Skript in einem Text: "start.abt:72" (Protokoll) und "start.abt, Zeile 72" (Meldungen) -> [{datei, zeile, von, bis}] */
function stellenImText(t) {
  return [...t.matchAll(/([\w\/.-]+\.(?:abt|json))(?::(\d+)|, Zeile (\d+))/g)].map(m => ({ datei: m[1], zeile: +(m[2] || m[3]), von: m.index, bis: m.index + m[0].length }));
}
function ordnerVon(datei) {
  let o = path.dirname(datei);
  for (let i = 0; i < 4; i++, o = path.dirname(o)) if (fs.existsSync(path.join(o, 'start.abt'))) return o;   // bis bilder/gebaeude/<name>/
  return null;
}
/* --- Schicksalsschmiede: über dem Abenteuer suchen --- */
function repoVon(ordner) {
  for (let o = ordner; o && path.dirname(o) !== o; o = path.dirname(o)) if (fs.existsSync(path.join(o, 'abenteuer', 'pruefen.mjs'))) return o;
  return null;
}

/* "reise_110_123.abt:55" in nutzung.json und ähnlichen Listen: die Stelle unter der Spalte, für Strg+Klick */
function stelleBei(zeile, spalte, info) {
  for (const m of String(zeile).matchAll(/([\w./\\äöüÄÖÜß-]+\.(?:abt|json)):(\d+)/g)) {
    if (spalte < m.index || spalte > m.index + m[0].length) continue;
    return { datei: path.join(info.ordner, m[1]), zeile: +m[2], spalte: m.index, laenge: m[0].length };
  }
  return null;
}

const KERN = { ausgabeText, stellenImText, stelleBei, ascii, fassung, liste, abenteuer, vorschlaege, signatur, aufruf, hilfe, definition, verweise, umbenennen, TABELLE, jsonWort, jsonMarke, markeImPlan, planMarke, jsonVorschlaege, JSONWERTE, kartenHilfe, blockVon, BLOCKZEILEN, KARTENZEICHEN, meldungen, ordnerVon, repoVon, spielDaten, spielDatenAus, SPIELORTE, spielBild, inhaltHilfe, textQuellen, originalTexte, STICHWORT, SEITE, WORT };
if (typeof module !== 'undefined') module.exports = KERN; else globalThis.DSAKern = KERN;
