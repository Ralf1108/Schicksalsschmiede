// Abenteuer als ZIP, ohne VS Code und ohne fremde Pakete (Befehl „Abenteuer als ZIP packen“ in extension.js, Test in test/kern_test.js).
// Im ZIP liegt der Ordner des Abenteuers, so liest ihn die Browser-Fassung (web/seite/start.js, zipWaehlen) und so packt ihn ein Mitspieler aus.
'use strict';
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const TAB = new Uint32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; });
const crc32 = d => { let c = 0xffffffff; for (const x of d) c = TAB[(c ^ x) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };

function dateien(ordner, unter = '') {   // ohne Verstecktes (.vscode, .git), ohne ZIPs und ohne quelle/ (nur zum Bauen, der Browser lässt es auch weg)
  return fs.readdirSync(path.join(ordner, unter), { withFileTypes: true }).sort((a, b) => a.name < b.name ? -1 : 1).flatMap(e => {
    const n = unter + e.name;
    if (e.name.startsWith('.') || /\.zip$/i.test(e.name) || n === 'quelle' || /^bilder\/gebaeude\/vorlage_/i.test(n)) return [];   // vorlage_*: Häuser des Spiels, nie weitergeben
    return e.isDirectory() ? dateien(ordner, n + '/') : e.isFile() ? [n] : [];
  });
}
function zip(liste, t = new Date()) {   // [{name, daten}] -> Buffer, gepackt mit deflate, Namen in UTF-8
  const zeit = t.getHours() << 11 | t.getMinutes() << 5 | t.getSeconds() >> 1, tag = t.getFullYear() - 1980 << 9 | t.getMonth() + 1 << 5 | t.getDate();
  const teile = [], verz = []; let p = 0;
  for (const { name, daten } of liste) {
    const n = Buffer.from(name, 'utf8'), g = zlib.deflateRawSync(daten), kern = Buffer.alloc(26);   // gemeinsame Felder beider Köpfe
    [20, 0x800, 8, zeit, tag].forEach((w, i) => kern.writeUInt16LE(w, i * 2)); [crc32(daten), g.length, daten.length].forEach((w, i) => kern.writeUInt32LE(w, 10 + i * 4)); kern.writeUInt16LE(n.length, 22);
    const k = Buffer.concat([Buffer.from('PK\x03\x04', 'latin1'), kern, n]), ende = Buffer.alloc(14); ende.writeUInt32LE(p, 10);   // ende: Kommentar, Platte, Rechte leer, dann die Lage
    verz.push(Buffer.concat([Buffer.from('PK\x01\x02\x14\x00', 'latin1'), kern, ende, n]));
    teile.push(k, g); p += k.length + g.length;
  }
  const v = Buffer.concat(verz), e = Buffer.alloc(22); e.write('PK\x05\x06', 'latin1'); e.writeUInt16LE(liste.length, 8); e.writeUInt16LE(liste.length, 10); e.writeUInt32LE(v.length, 12); e.writeUInt32LE(p, 16);
  return Buffer.concat([...teile, v, e]);
}
function packe(ordner) {   // schreibt <ordner>.zip daneben, ein altes wird ersetzt. -> {datei, anzahl}
  const name = path.basename(ordner), L = dateien(ordner), datei = path.join(path.dirname(ordner), name + '.zip');
  if (!L.includes('start.abt')) throw new Error(`In ${ordner} fehlt start.abt`);
  fs.writeFileSync(datei, zip(L.map(n => ({ name: `${name}/${n}`, daten: fs.readFileSync(path.join(ordner, n)) }))));
  return { datei, anzahl: L.length };
}
module.exports = { packe, zip, dateien };
