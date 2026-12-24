// Ein Bild (PNG oder JPG, jede Größe) in das Format bringen, das ein Abenteuer in ressourcen.json eintragen kann.
// Wie abenteuer/bild.py, aber ohne Python: so geht es in VS Code (Rechtsklick „Als Spielbild umrechnen“).
//   node editor/vscode/bild.js <art> <Eingabe> [<Ausgabe.png>]
//   ort         Ortsbild: 208 x 135, höchstens 31 Farben und Schwarz
//   portraet    Porträt: 32 x 32 in den 32 festen Farben des Spiels
//   karte       Landkarte: 320 x 200, höchstens 31 Farben
//   gegenstand  Gegenstand: 16 x 16 in den 31 Farben der Gegenstandsbilder, durchsichtig bleibt durchsichtig
// Die Eingabe wird mittig auf das Seitenverhältnis zugeschnitten und verkleinert. Ohne Ausgabe: neben die Eingabe,
// gleicher Name mit .png (aus einem PNG wird <name>_spiel.png).
'use strict';
const fs = require('fs'), path = require('path');
const { pngLesen, pngSchreiben } = require('./hausbilder');

/* ---------- lesen: PNG oder JPG -> { w, h, rgba } ---------- */
function bildLesen(d) {
  if (d.length > 3 && d[0] === 0xff && d[1] === 0xd8) {
    try { const j = require('./jpeg')(d, { useTArray: true }); return { w: j.width, h: j.height, rgba: Buffer.from(j.data.buffer, j.data.byteOffset, j.data.length) }; } catch { return null; }
  }
  const p = pngLesen(d); if (!p) return null;
  if (p.index && !p.trns) for (let i = 0; i < p.index.length; i++) if (p.index[i] === 128) p.rgba[i * 4 + 3] = 0;   // Farbtabelle wie aus dem Spiel: 128 durchsichtig
  return p;
}
const istBild = name => /\.(png|jpe?g)$/i.test(name);

/* ---------- Farben des Spiels, 0 bis 63 je Anteil ---------- */
// Gegenstände (g_palette_unknown4, Quelle/seg120.c), Farbe 0 durchsichtig; gewählt wie ressourcen_gegenstandsbild (Nativ/abenteuer/ressourcen.c)
const DINGFARBEN = [
  [0x00, 0x00, 0x00], [0x38, 0x30, 0x28], [0x30, 0x24, 0x1c], [0x24, 0x18, 0x10], [0x20, 0x14, 0x0c], [0x18, 0x0c, 0x08], [0x14, 0x08, 0x04], [0x0c, 0x04, 0x00],
  [0x3c, 0x38, 0x00], [0x38, 0x28, 0x00], [0x30, 0x1c, 0x00], [0x2c, 0x14, 0x00], [0x3c, 0x24, 0x00], [0x3c, 0x0c, 0x00], [0x3c, 0x00, 0x08], [0x3c, 0x00, 0x20],
  [0x00, 0x10, 0x00], [0x00, 0x14, 0x00], [0x00, 0x1c, 0x00], [0x04, 0x20, 0x00], [0x04, 0x28, 0x00], [0x1c, 0x38, 0x3c], [0x14, 0x2c, 0x34], [0x0c, 0x1c, 0x30],
  [0x04, 0x0c, 0x28], [0x00, 0x00, 0x24], [0x10, 0x10, 0x10], [0x14, 0x14, 0x14], [0x1c, 0x1c, 0x1c], [0x24, 0x24, 0x24], [0x30, 0x30, 0x30], [0x3c, 0x3c, 0x3c]];
// Porträts (g_palette_general, Quelle/seg120.c)
const ALLGEMEIN = [
  [0x00, 0x00, 0x00], [0x00, 0x00, 0x3f], [0x00, 0x00, 0x24], [0x3c, 0x30, 0x28], [0x3c, 0x2c, 0x24], [0x3c, 0x28, 0x1c], [0x38, 0x24, 0x18], [0x34, 0x20, 0x14],
  [0x30, 0x1c, 0x14], [0x28, 0x18, 0x10], [0x24, 0x14, 0x0c], [0x1c, 0x10, 0x0c], [0x18, 0x0c, 0x08], [0x14, 0x0c, 0x08], [0x38, 0x38, 0x38], [0x30, 0x30, 0x30],
  [0x2c, 0x2c, 0x2c], [0x28, 0x28, 0x28], [0x20, 0x20, 0x20], [0x1c, 0x1c, 0x1c], [0x14, 0x14, 0x14], [0x10, 0x10, 0x10], [0x00, 0x3f, 0x00], [0x00, 0x24, 0x00],
  [0x3c, 0x38, 0x00], [0x34, 0x2c, 0x00], [0x28, 0x20, 0x00], [0x3c, 0x18, 0x10], [0x30, 0x10, 0x08], [0x24, 0x0c, 0x04], [0x10, 0x08, 0x04], [0x3c, 0x3c, 0x3c]];
const acht = c => c.map(v => v * 4 + (v >> 4));   // 6 Bit -> 8 Bit wie das Spiel
const sechs = v => (v >> 2) * 4 + (v >> 6);       // 8 Bit auf die Stufen des Spiels runden

const ARTEN = {
  ort: { b: 208, h: 135, n: 31, schwarz: true, was: 'Ortsbild' },
  karte: { b: 320, h: 200, n: 31, was: 'Landkarte' },
  portraet: { b: 32, h: 32, feste: ALLGEMEIN.map(acht), was: 'Porträt' },
  gegenstand: { b: 16, h: 16, feste: DINGFARBEN.map(acht), durchsichtig: true, gewicht: [3, 4, 2], strecken: true, was: 'Gegenstand' },
};

/* ---------- zuschneiden und verkleinern: Mittel über die Fläche, Durchsichtigkeit gewichtet ---------- */
function verkleinern(q, b, h, strecken) {
  let x0 = 0, y0 = 0, w = q.w, hh = q.h;
  if (!strecken) { const soll = b / h; if (w / hh > soll) { w = Math.round(hh * soll); x0 = (q.w - w) / 2; } else { hh = Math.round(w / soll); y0 = (q.h - hh) / 2; } }
  const aus = new Float64Array(b * h * 4);
  for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) {
    const ax = x0 + x * w / b, ex = x0 + (x + 1) * w / b, ay = y0 + y * hh / h, ey = y0 + (y + 1) * hh / h;
    let r = 0, g = 0, bl = 0, a = 0, f = 0;
    for (let sy = Math.floor(ay); sy < Math.ceil(ey); sy++) for (let sx = Math.floor(ax); sx < Math.ceil(ex); sx++) {
      const fx = Math.min(sx + 1, ex) - Math.max(sx, ax), fy = Math.min(sy + 1, ey) - Math.max(sy, ay), k = fx * fy; if (k <= 0) continue;
      const i = (Math.min(sy, q.h - 1) * q.w + Math.min(sx, q.w - 1)) * 4, al = q.rgba[i + 3] / 255;
      r += q.rgba[i] * al * k; g += q.rgba[i + 1] * al * k; bl += q.rgba[i + 2] * al * k; a += al * k; f += k;
    }
    const o = (y * b + x) * 4; aus[o] = a ? r / a : 0; aus[o + 1] = a ? g / a : 0; aus[o + 2] = a ? bl / a : 0; aus[o + 3] = f ? 255 * a / f : 0;
  }
  return aus;
}

/* ---------- eigene Farben: Median-Schnitt ---------- */
function medianSchnitt(px, n) {
  let kisten = [px.slice()];
  while (kisten.length < n) {
    let beste = -1, achse = 0, weite = -1;
    kisten.forEach((k, i) => { if (k.length < 2) return; for (let a = 0; a < 3; a++) { let lo = 255, hi = 0; for (const p of k) { lo = Math.min(lo, p[a]); hi = Math.max(hi, p[a]); } if (hi - lo > weite) { weite = hi - lo; beste = i; achse = a; } } });
    if (beste < 0 || weite <= 0) break;
    const k = kisten[beste].sort((p, q) => p[achse] - q[achse]), m = k.length >> 1;
    kisten.splice(beste, 1, k.slice(0, m), k.slice(m));
  }
  const farben = kisten.map(k => [0, 1, 2].map(a => sechs(Math.round(k.reduce((s, p) => s + p[a], 0) / k.length))));
  return farben.filter((c, i) => farben.findIndex(d => d[0] === c[0] && d[1] === c[1] && d[2] === c[2]) === i);
}

/* ---------- umrechnen ---------- */
function zielVon(eingabe) { const ohne = eingabe.replace(/\.(png|jpe?g)$/i, ''); return /\.png$/i.test(eingabe) ? ohne + '_spiel.png' : ohne + '.png'; }
function umrechnen(art, eingabe, ausgabe) {
  const A = ARTEN[art]; if (!A) return { fehler: `Art ${art} gibt es nicht: ${Object.keys(ARTEN).join(', ')}.` };
  let d; try { d = fs.readFileSync(eingabe); } catch { return { fehler: `${eingabe} lässt sich nicht öffnen.` }; }
  const q = bildLesen(d); if (!q) return { fehler: `${path.basename(eingabe)} ist kein lesbares PNG oder JPG.` };
  const { b, h } = A, v = verkleinern(q, b, h, A.strecken && q.w <= 64);
  let pal, frei = 0;   // pal: Farben in 8 Bit; frei: erste Nummer, die das Bild benutzen darf
  if (A.feste) { pal = A.feste; frei = A.durchsichtig ? 1 : 0; }
  else {
    const px = []; for (let i = 0; i < b * h; i++) px.push([v[i * 4], v[i * 4 + 1], v[i * 4 + 2]]);
    const eigene = medianSchnitt(px, A.n); pal = A.schwarz ? [[0, 0, 0], ...eigene] : eigene; frei = A.schwarz ? 1 : 0;
  }
  const w = A.gewicht || [2, 4, 3], naechste = (r, g, bl) => { let best = frei, bd = Infinity; for (let j = frei; j < pal.length; j++) { const c = pal[j], e = w[0] * (r - c[0]) ** 2 + w[1] * (g - c[1]) ** 2 + w[2] * (bl - c[2]) ** 2; if (e < bd) { bd = e; best = j; } } return best; };
  const p = Buffer.alloc(b * h), fehler = Float64Array.from(v), zittern = !A.feste;   // eigene Farben: Fehler verteilen (Floyd-Steinberg) wie bild.py
  for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) {
    const i = y * b + x, o = i * 4;
    if (A.durchsichtig && v[o + 3] < 128) { p[i] = 0; continue; }
    const r = Math.max(0, Math.min(255, fehler[o])), g = Math.max(0, Math.min(255, fehler[o + 1])), bl = Math.max(0, Math.min(255, fehler[o + 2])), j = naechste(r, g, bl); p[i] = j;
    if (!zittern) continue;
    const e = [r - pal[j][0], g - pal[j][1], bl - pal[j][2]];
    for (const [dx, dy, k] of [[1, 0, 7 / 16], [-1, 1, 3 / 16], [0, 1, 5 / 16], [1, 1, 1 / 16]]) {
      const nx = x + dx, ny = y + dy; if (nx < 0 || nx >= b || ny >= h) continue;
      const n = (ny * b + nx) * 4; for (let a = 0; a < 3; a++) fehler[n + a] += e[a] * k;
    }
  }
  const tab = Buffer.alloc(pal.length * 3); pal.forEach((c, j) => { tab[j * 3] = c[0]; tab[j * 3 + 1] = c[1]; tab[j * 3 + 2] = c[2]; });
  ausgabe ||= zielVon(eingabe);
  fs.writeFileSync(ausgabe, pngSchreiben(b, h, p, tab, A.durchsichtig ? 0 : -1));
  return { ausgabe, b, h, farben: new Set(p).size, was: A.was };
}

module.exports = { bildLesen, istBild, umrechnen, zielVon, ARTEN };

if (require.main === module) {
  const a = process.argv.slice(2);
  if (a.length < 2 || !ARTEN[a[0]]) { console.log(fs.readFileSync(__filename, 'utf8').split('\n').filter(z => z.startsWith('//')).map(z => z.slice(3)).join('\n')); process.exit(1); }
  const r = umrechnen(a[0], a[1], a[2]); if (r.fehler) { console.error(r.fehler); process.exit(1); }
  console.log(`${r.ausgabe}: ${r.was}, ${r.b} x ${r.h}, ${r.farben} Farben`);
}
