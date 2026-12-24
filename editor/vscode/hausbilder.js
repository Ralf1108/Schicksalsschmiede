// Die 20 Bilder eines Hauses aus zwei eigenen Bildern rechnen.
//   vorne.png  die Seite mit der Tür (statt PNG auch JPG: vorne.jpg, seite.jpg)
//   seite.png  jede andere Seite (fehlt sie, gilt vorne.png auch hier)
// Das Spiel zeigt ein Haus nur von diesen zwei Seiten, je in zehn Bildern: 0 nah, 1 bis 3 weiter weg, 4 bis 9 schräg
// (das Haus steht links oder rechts der Straße). 10 bis 19 ebenso für die andere Seite.
// Die schrägen Bilder folgen den Umrissen der Häuser des Spiels (aus SCHICK.DAT), die Bildpunkte kommen nur aus den eigenen Bildern.
// Das Haus füllt das ganze Bild, Dach als Streifen oben (wie bei den Häusern des Spiels): schräg zeigt das Spiel es als
// volles Viereck. Durchsichtig darf höchstens der untere Rand sein, Löcher füllen die schrägen Bilder mit der Farbe darunter.
// Farben: jede Farbe wird die nächste der 31 Hausfarben (129 bis 159), durchsichtig wird 128. In einem PNG mit
// Farbtabelle ohne eigene Durchsichtigkeit (etwa ausgepackt aus dem Spiel) ist Farbe 128 durchsichtig.
//
//   node editor/vscode/hausbilder.js <Ordner> [--form 1-4] [--spiel <Spielordner>]
//   node editor/vscode/hausbilder.js <abenteuer>/bilder/gebaeude --vorlagen   Häuser des Spiels als Vorlage auspacken (vorlage_steinhaus …)
// Der Ordner ist etwa abenteuer/muehle/bilder/gebaeude/muehle. Ergebnis: HOUSE1_00.png bis HOUSE1_19.png darin.
'use strict';
const fs = require('fs'), path = require('path'), zlib = require('zlib');

const LEER = 128, ERSTE = 129, LETZTE = 159, TDIVERSE = 185, HOUSE = 185;   // HOUSE1.NVF ist Datei 186 von SCHICK.DAT
const EINGABE = ['vorne.png', 'seite.png'];

/* ---------- Spieldaten: Umrisse und Farben ---------- */
function schickDat(ordner) {
  for (const o of [ordner, process.env.DSA_GAME_DIR, ...require('./kern').SPIELORTE].filter(Boolean)) { try { return fs.readFileSync(path.join(o, 'SCHICK.DAT')); } catch { /* weiter */ } }
  return null;
}
const datei = (dat, nr) => dat.subarray(dat.readUInt32LE(nr * 4), dat.readUInt32LE(nr * 4 + 4));
function nvf(d) {   // wie bilder() in abenteuer/stadtbilder.py: Anzahl, je Bild Breite, Höhe, Länge, dann RLE mit 0x7f
  const n = d.readUInt16LE(1), bilder = []; let o = 3 + 8 * n;
  for (let i = 0; i < n; i++) {
    const b = d.readUInt16LE(3 + 8 * i), h = d.readUInt16LE(5 + 8 * i), l = d.readUInt32LE(7 + 8 * i), q = d.subarray(o, o + l), p = Buffer.alloc(b * h);
    for (let j = 0, k = 0; k < b * h && j < q.length;) { if (q[j] === 0x7f) { p.fill(q[j + 2], k, Math.min(b * h, k + q[j + 1])); k += q[j + 1]; j += 3; } else p[k++] = q[j++]; }
    bilder.push({ b, h, p }); o += l;
  }
  return { bilder, rest: d.subarray(o) };
}
function vorlagen(dat, form) {
  const { bilder } = nvf(datei(dat, HOUSE + form)), { rest } = nvf(datei(dat, TDIVERSE)), pal = Buffer.alloc(768);
  for (let i = 0; i < 192; i++) { const v = rest[2 + i]; pal[0x80 * 3 + i] = v * 4 + (v >> 4); }
  return { bilder, pal };
}

/* ---------- PNG lesen (jede Art) und schreiben (mit Farbtabelle) ---------- */
function pngLesen(d) {
  if (d.length < 8 || d.readUInt32BE(0) !== 0x89504e47) return null;
  let w = 0, h = 0, tiefe = 0, art = 0, pal = null, trns = null; const idat = [];
  for (let i = 8; i + 8 <= d.length;) {
    const l = d.readUInt32BE(i), typ = d.toString('latin1', i + 4, i + 8), x = d.subarray(i + 8, i + 8 + l); i += 12 + l;
    if (typ === 'IHDR') { w = x.readUInt32BE(0); h = x.readUInt32BE(4); tiefe = x[8]; art = x[9]; if (x[12]) return null; }
    else if (typ === 'PLTE') pal = x; else if (typ === 'tRNS') trns = x; else if (typ === 'IDAT') idat.push(x); else if (typ === 'IEND') break;
  }
  const kanaele = { 0: 1, 2: 3, 3: 1, 4: 2, 6: 4 }[art]; if (!kanaele || (tiefe !== 8 && !(art === 3 && tiefe < 8))) return null;
  const bpp = Math.max(1, kanaele * tiefe / 8), zeile = Math.ceil(w * kanaele * tiefe / 8), z = Buffer.alloc(zeile * h); let roh;
  try { roh = zlib.inflateSync(Buffer.concat(idat)); } catch { return null; }   // abgeschnitten oder beschädigt
  if (roh.length < (zeile + 1) * h) return null;
  for (let y = 0; y < h; y++) {
    const f = roh[y * (zeile + 1)], q = roh.subarray(y * (zeile + 1) + 1, (y + 1) * (zeile + 1));
    for (let x = 0; x < zeile; x++) {
      const a = x >= bpp ? z[y * zeile + x - bpp] : 0, b = y ? z[(y - 1) * zeile + x] : 0, c = x >= bpp && y ? z[(y - 1) * zeile + x - bpp] : 0;
      const p = a + b - c, pa = Math.abs(p - a), pb = Math.abs(p - b), pc = Math.abs(p - c);
      z[y * zeile + x] = (q[x] + [0, a, b, (a + b) >> 1, pa <= pb && pa <= pc ? a : pb <= pc ? b : c][f]) & 255;
    }
  }
  const rgba = Buffer.alloc(w * h * 4), index = art === 3 ? Buffer.alloc(w * h) : null;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const o = (y * w + x) * 4, s = y * zeile;
    if (art === 3) { const n = tiefe === 8 ? z[s + x] : (z[s + (x * tiefe >> 3)] >> (8 - tiefe - (x * tiefe & 7))) & ((1 << tiefe) - 1); index[y * w + x] = n; rgba[o] = pal[n * 3]; rgba[o + 1] = pal[n * 3 + 1]; rgba[o + 2] = pal[n * 3 + 2]; rgba[o + 3] = trns && n < trns.length ? trns[n] : 255; }
    else { const q = s + x * kanaele, g = art === 0 || art === 4; rgba[o] = z[q]; rgba[o + 1] = z[q + (g ? 0 : 1)]; rgba[o + 2] = z[q + (g ? 0 : 2)]; rgba[o + 3] = art === 4 ? z[q + 1] : art === 6 ? z[q + 3] : 255; }
  }
  return { w, h, rgba, index, trns };
}
const CRC = (() => { const t = new Int32Array(256); for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; t[n] = c; } return t; })();
function stueck(typ, daten) {
  const k = Buffer.alloc(12 + daten.length); k.writeUInt32BE(daten.length, 0); k.write(typ, 4, 'latin1'); daten.copy(k, 8);
  let c = -1; for (let i = 4; i < 8 + daten.length; i++) c = CRC[(c ^ k[i]) & 255] ^ (c >>> 8);
  k.writeUInt32BE((c ^ -1) >>> 0, 8 + daten.length); return k;
}
function pngSchreiben(b, h, punkte, pal, leer = LEER) {   // 8 Bit mit Farbtabelle, Farbe leer durchsichtig (Häuser: 128, das Spiel liest nur die Nummern), -1 = keine
  const kopf = Buffer.alloc(13); kopf.writeUInt32BE(b, 0); kopf.writeUInt32BE(h, 4); kopf[8] = 8; kopf[9] = 3;
  const roh = Buffer.alloc((b + 1) * h); for (let y = 0; y < h; y++) punkte.copy(roh, y * (b + 1) + 1, y * b, (y + 1) * b);
  const trns = leer < 0 ? null : Buffer.alloc(leer + 1, 255); if (trns) trns[leer] = 0;
  return Buffer.concat([Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]), stueck('IHDR', kopf), stueck('PLTE', pal), ...(trns ? [stueck('tRNS', trns)] : []), stueck('IDAT', zlib.deflateSync(roh, { level: 9 })), stueck('IEND', Buffer.alloc(0))]);
}

/* ---------- Rechnen ---------- */
function loecher(bild) {   // Anteil durchsichtiger Bildpunkte in den oberen zwei Dritteln
  const { w, h, rgba } = bild, bis = Math.floor(h * 2 / 3); let n = 0;
  for (let i = 0; i < w * bis; i++) if (rgba[i * 4 + 3] < 128) n++;
  return n / (w * bis);
}
function mittel(bild, x0, x1, y0, y1) {   // Mittel über das Rechteck [x0,x1) × [y0,y1) in Bildpunkten der Quelle, mit Durchsichtigkeit
  const { w, h, rgba } = bild, nx = Math.min(8, Math.max(1, Math.ceil(x1 - x0))), ny = Math.min(8, Math.max(1, Math.ceil(y1 - y0)));
  let r = 0, g = 0, b = 0, a = 0;
  for (let j = 0; j < ny; j++) for (let i = 0; i < nx; i++) {
    const x = Math.min(w - 1, Math.max(0, Math.floor(x0 + (i + 0.5) * (x1 - x0) / nx))), y = Math.min(h - 1, Math.max(0, Math.floor(y0 + (j + 0.5) * (y1 - y0) / ny))), o = (y * w + x) * 4, al = rgba[o + 3];
    r += rgba[o] * al; g += rgba[o + 1] * al; b += rgba[o + 2] * al; a += al;
  }
  return a < 128 * nx * ny ? null : [r / a, g / a, b / a];
}
function farbwahl(pal) {
  const merk = new Map();
  return f => {
    if (!f) return LEER;
    const k = (f[0] >> 2) << 12 | (f[1] >> 2) << 6 | f[2] >> 2; if (merk.has(k)) return merk.get(k);
    let best = ERSTE, d0 = Infinity;
    for (let n = ERSTE; n <= LETZTE; n++) { const dr = f[0] - pal[n * 3], dg = f[1] - pal[n * 3 + 1], db = f[2] - pal[n * 3 + 2], d = 2 * dr * dr + 4 * dg * dg + 3 * db * db; if (d < d0) { d0 = d; best = n; } }
    merk.set(k, best); return best;
  };
}
function gerade(quelle, b, h, farbe) {   // ganzes Bild auf b × h
  const p = Buffer.alloc(b * h, LEER), sx = quelle.w / b, sy = quelle.h / h;
  for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) p[y * b + x] = farbe(mittel(quelle, x * sx, (x + 1) * sx, y * sy, (y + 1) * sy));
  return p;
}
function schraeg(quelle, vorlage, farbe) {   // wie schraeg() in abenteuer/muehle/quelle/schraeg.py: je Spalte der Vorlage oberer und unterer Rand, die Lage folgt der Tiefe (1 / Höhe)
  const { b, h, p: vp } = vorlage, p = Buffer.alloc(b * h, LEER), rand = [];
  for (let x = 0; x < b; x++) { let o = -1, u = -1; for (let y = 0; y < h; y++) if (vp[y * b + x] !== LEER) { if (o < 0) o = y; u = y; } rand.push(o < 0 ? null : [o, u]); }
  const gueltig = [...rand.keys()].filter(x => rand[x]); if (!gueltig.length) return p;
  const tief = x => 1 / (rand[x][1] - rand[x][0] + 1), t0 = Math.min(...gueltig.map(tief)), t1 = Math.max(...gueltig.map(tief));
  const nah = gueltig.reduce((m, x) => tief(x) < tief(m) ? x : m, gueltig[0]), spiegel = nah > b / 2, breite = quelle.w / gueltig.length;
  for (const x of gueltig) {
    const u = t1 === t0 ? 0 : (tief(x) - t0) / (t1 - t0); let sx = u * (quelle.w - breite); if (spiegel) sx = quelle.w - breite - sx;
    const [o, un] = rand[x], hoehe = un - o + 1, spalte = [];
    for (let y = o; y <= un; y++) spalte.push(mittel(quelle, sx, sx + breite, (y - o) * quelle.h / hoehe, (y - o + 1) * quelle.h / hoehe));
    for (let i = spalte.length - 2; i >= 0; i--) if (!spalte[i]) spalte[i] = spalte[i + 1];   // Loch: Farbe darunter
    for (let i = 1; i < spalte.length; i++) if (!spalte[i]) spalte[i] = spalte[i - 1];          // unten offen: Farbe darüber
    for (let y = o; y <= un; y++) p[y * b + x] = farbe(spalte[y - o]);
  }
  return p;
}

/* ---------- Alles zusammen ---------- */
// ordner: der Ordner des Aussehens. Rückgabe { form, dateien, ohneSeite } oder { fehler }
/* Das Spiel packt die 20 Bilder zeilenweise (0x7f, Anzahl, Farbe, wie ressourcen.c) und liest höchstens GRENZE Bytes.
   Detailreiche Bilder (etwa von einer KI gemalt) wechseln fast in jedem Bildpunkt die Farbe und packen sich schlecht.
   Dann werden ähnliche Nachbarn in einer Zeile zu einer Farbe, schrittweise stärker, bis es passt. Die Stufen sind die
   Abstände zwischen den 31 Hausfarben, vom kleinsten an (dazwischen ändert sich nichts). Je Stufe ein Bild nach dem anderen,
   zuerst die kleinen und schrägen, und nach jedem Bild aufhören, sobald es passt. Die großen Ansichten von vorn (0 und 10,
   die man am meisten sieht) bekommen nur einen Bruchteil der Schwelle. */
const GRENZE = 64000;
const GEWICHT = n => ({ 0: 1 / 16, 1: 1 / 4 })[n % 10] ?? 1;   // Teil der Schwelle je Bild: 0 und 10 ein Sechzehntel, 1 und 11 ein Viertel
function gepackt(p, b, h) {
  let o = 0;
  for (let y = 0; y < h; y++) for (let x = 0; x < b;) { let m = 1; while (x + m < b && p[y * b + x + m] === p[y * b + x] && m < 255) m++; const c = p[y * b + x]; o += m > 3 || c === 0x7f ? 3 : m; x += m; }
  return o;
}
const groesse = bilder => 3 + 8 * bilder.length + bilder.reduce((s, x) => s + gepackt(x.p, x.b, x.h), 0) + 2 + 3 * 64;
function glaetten(x, pal, schwelle) {   // in jeder Zeile: ein Bildpunkt nah an der Farbe seines Laufs übernimmt sie
  const { b, h } = x, p = Buffer.from(x.p), d = (i, j) => { const a = i * 3, c = j * 3; return 2 * (pal[a] - pal[c]) ** 2 + 4 * (pal[a + 1] - pal[c + 1]) ** 2 + 3 * (pal[a + 2] - pal[c + 2]) ** 2; };
  for (let y = 0; y < h; y++) { let lauf = p[y * b]; for (let k = 1; k < b; k++) { const i = y * b + k; if (p[i] === LEER || lauf === LEER) { lauf = p[i]; continue; } if (p[i] !== lauf && d(p[i], lauf) < schwelle) p[i] = lauf; else lauf = p[i]; } }
  return { b, h, p };
}

function bauen(ordner, { form, spiel, grenze = GRENZE } = {}) {   // grenze: nur für Tests
  const da = f => { try { const L = fs.readdirSync(ordner), s = f.replace(/\.png$/, ''); return L.find(n => n.toLowerCase() === f) || L.find(n => new RegExp(`^${s}\\.(jpe?g|png)$`, 'i').test(n)); } catch { return undefined; } };   // vorne.png, sonst vorne.jpg
  if (!da(EINGABE[0])) return { fehler: `${path.join(ordner, EINGABE[0])} fehlt: ein Bild der Seite mit der Tür, am besten 340 × 230 Bildpunkte, das Haus füllt das ganze Bild.` };
  if (!form) { const vorhanden = [1, 2, 3, 4].filter(n => da(`house${n}_00.png`)); form = vorhanden.length === 1 ? vorhanden[0] : 1; }
  if (![1, 2, 3, 4].includes(+form)) return { fehler: `Form ${form} gibt es nicht, nur 1 bis 4.` };
  const dat = schickDat(spiel); if (!dat) return { fehler: 'SCHICK.DAT nicht gefunden: Spielordner wählen. Die schrägen Bilder folgen den Umrissen der Häuser des Spiels.' };
  const { bilder, pal } = vorlagen(dat, +form), farbe = farbwahl(pal), quellen = [], hinweise = [];
  for (const f of EINGABE) {
    const n = da(f); if (!n) { quellen.push(quellen[0]); continue; }
    const q = require('./bild').bildLesen(fs.readFileSync(path.join(ordner, n))); if (!q) return { fehler: `${n} ist kein lesbares PNG oder JPG (PNG ohne Zeilensprung speichern).` }; if (loecher(q) > 0.02) hinweise.push(`${n} ist oben stellenweise durchsichtig. Das Haus sollte das ganze Bild füllen, das Dach als Streifen oben: schräg zeigt das Spiel es als volles Viereck, Lücken füllt es dort mit der Farbe darunter.`);
    quellen.push(q);
  }
  let fertig = bilder.slice(0, 20).map((v, n) => { const q = quellen[n < 10 ? 0 : 1]; return { b: v.b, h: v.h, p: n % 10 < 4 ? gerade(q, v.b, v.h, farbe) : schraeg(q, v, farbe) }; });
  const vorher = groesse(fertig);
  if (vorher > grenze) {
    const stufen = new Set(), abst = (i, j) => 2 * (pal[i * 3] - pal[j * 3]) ** 2 + 4 * (pal[i * 3 + 1] - pal[j * 3 + 1]) ** 2 + 3 * (pal[i * 3 + 2] - pal[j * 3 + 2]) ** 2;
    for (let i = ERSTE; i <= LETZTE; i++) for (let j = i + 1; j <= LETZTE; j++) stufen.add(abst(i, j));
    const folge = fertig.map((x, n) => n).sort((a, b) => GEWICHT(b) - GEWICHT(a) || fertig[a].b * fertig[a].h - fertig[b].b * fertig[b].h);   // kleine, schräge zuerst
    let groe = vorher;
    aussen: for (const st of [...stufen].sort((a, b) => a - b)) for (const n of folge) {
      const neu = glaetten(fertig[n], pal, st * GEWICHT(n) + 1), alt = gepackt(fertig[n].p, fertig[n].b, fertig[n].h), jetzt = gepackt(neu.p, neu.b, neu.h);
      if (jetzt >= alt) continue;
      fertig[n] = neu; groe -= alt - jetzt; if (groe <= grenze) break aussen;
    }
  }
  const nachher = groesse(fertig);
  if (nachher > grenze) return { fehler: `Die Bilder ergeben gepackt ${nachher} Bytes, das Spiel liest höchstens ${grenze}. Größere einfarbige Flächen in vorne und seite helfen.` };
  if (nachher < vorher) hinweise.push(`Die Bilder waren zu fein für das Spiel (gepackt ${vorher} Bytes, erlaubt ${grenze}). Ähnliche Farben nebeneinander sind darum zusammengefasst, jetzt ${nachher} Bytes. Wer das selbst steuern will: größere einfarbige Flächen malen.`);
  const dateien = fertig.map((x, n) => { const name = `HOUSE${form}_${String(n).padStart(2, '0')}.png`; fs.writeFileSync(path.join(ordner, name), pngSchreiben(x.b, x.h, x.p, pal)); return name; });
  return { form: +form, dateien, ohneSeite: !da(EINGABE[1]), hinweise, bytes: nachher };
}

/* Häuser des Spiels als Vorlage: je Form ein Ordner vorlage_<name> mit den 20 Bildern und vorne.png/seite.png in doppelter
   Größe zum Übermalen. Aus dem SCHICK.DAT des Nutzers, nie weitergeben: Git, ZIP und Prüfung lassen vorlage_* aus. */
const FORMEN = ['steinhaus', 'blockhaus', 'fachwerk', 'ziegeldach'], VORLAGE = 'vorlage_';
function doppelt(v) { const b = v.b * 2, h = v.h * 2, p = Buffer.alloc(b * h); for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) p[y * b + x] = v.p[(y >> 1) * v.b + (x >> 1)]; return { b, h, p }; }
function vorlagenAuspacken(gebaeude, { spiel } = {}) {
  const dat = schickDat(spiel); if (!dat) return { fehler: 'SCHICK.DAT nicht gefunden: Spielordner wählen. Die Vorlagen kommen aus deinem eigenen Spiel.' };
  const ordner = [], da = [];
  FORMEN.forEach((name, i) => {
    const { bilder, pal } = vorlagen(dat, i + 1), o = path.join(gebaeude, VORLAGE + name);
    if (fs.existsSync(o)) { da.push(VORLAGE + name); return; }   // vielleicht schon übermalt
    fs.mkdirSync(o, { recursive: true });
    bilder.slice(0, 20).forEach((v, n) => fs.writeFileSync(path.join(o, `HOUSE${i + 1}_${String(n).padStart(2, '0')}.png`), pngSchreiben(v.b, v.h, v.p, pal)));
    [[EINGABE[0], 0], [EINGABE[1], 10]].forEach(([f, n]) => { const d = doppelt(bilder[n]); fs.writeFileSync(path.join(o, f), pngSchreiben(d.b, d.h, d.p, pal)); });
    ordner.push(VORLAGE + name);
  });
  return { ordner, da };
}

module.exports = { bauen, pngLesen, pngSchreiben, EINGABE, vorlagenAuspacken, VORLAGE };

if (require.main === module) {
  const a = process.argv.slice(2), wert = n => { const i = a.indexOf('--' + n); return i < 0 ? undefined : a.splice(i, 2)[1]; };
  const form = wert('form'), spiel = wert('spiel'), ausp = a.indexOf('--vorlagen'); if (ausp >= 0) a.splice(ausp, 1);
  if (ausp >= 0 && a.length === 1) {
    const r = vorlagenAuspacken(a[0], { spiel }); if (r.fehler) { console.error(r.fehler); process.exit(1); }
    console.log(`${a[0]}: ${r.ordner.join(', ') || 'nichts'} ausgepackt${r.da.length ? `, schon da: ${r.da.join(', ')}` : ''}. Nur für dich, nicht weitergeben: Git und ZIP lassen vorlage_* aus.`); process.exit(0);
  }
  if (a.length !== 1) { console.log(fs.readFileSync(__filename, 'utf8').split('\n').filter(z => z.startsWith('//')).map(z => z.slice(3)).join('\n')); process.exit(1); }
  const r = bauen(a[0], { form: form && +form, spiel });
  if (r.fehler) { console.error(r.fehler); process.exit(1); }
  for (const h of r.hinweise) console.log('Hinweis: ' + h);
  console.log(`${a[0]}: ${r.dateien.length} Bilder für Haus ${r.form}${r.ohneSeite ? ', seite.png fehlt, die andere Seite ist wie vorne' : ''}`);
}
