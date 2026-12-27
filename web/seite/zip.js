// ZIP lesen und schreiben, ohne fremde Bibliothek. Lesen versteht "gespeichert" und "deflate" (DecompressionStream des Browsers),
// geschrieben wird ungepackt: Abenteuer sind klein, und so braucht es keinen Packer.
'use strict';
const Zip = (() => {
  const TAB = new Uint32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; });
  const crc32 = d => { let c = 0xffffffff; for (let i = 0; i < d.length; i++) c = TAB[(c ^ d[i]) & 0xff] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
  // Namen ohne UTF-8-Kennung: meist doch UTF-8, sonst wie Windows sie schreibt (Explorer, tar.exe), in Codepage 850
  const DOS = { 0x84: 'ä', 0x94: 'ö', 0x81: 'ü', 0x8e: 'Ä', 0x99: 'Ö', 0x9a: 'Ü', 0xe1: 'ß', 0x82: 'é' };
  const dosName = d => Array.from(d, c => c < 128 ? String.fromCharCode(c) : DOS[c] ?? '_').join('');
  const entpacken = async d => new Uint8Array(await new Response(new Blob([d]).stream().pipeThrough(new DecompressionStream('deflate-raw'))).arrayBuffer());

  // [{name, daten}] aus einer ZIP-Datei. Ordner fallen weg, Namen mit / als Trenner. nur(name): was gebraucht wird, der Rest bleibt gepackt
  async function lesen(buf, nur = () => true) {
    const d = new Uint8Array(buf), v = new DataView(d.buffer, d.byteOffset, d.byteLength);
    let e = d.length - 22;
    while (e >= 0 && v.getUint32(e, true) !== 0x06054b50) e--;
    if (e < 0) throw new Error('keine ZIP-Datei');
    const anzahl = v.getUint16(e + 10, true), R = []; let p = v.getUint32(e + 16, true);
    const streng = new TextDecoder('utf-8', { fatal: true });
    for (let i = 0; i < anzahl; i++) {
      if (v.getUint32(p, true) !== 0x02014b50) throw new Error('ZIP-Verzeichnis beschädigt');
      const kennung = v.getUint16(p + 8, true), summe = v.getUint32(p + 16, true), art = v.getUint16(p + 10, true), gepackt = v.getUint32(p + 20, true);
      const nl = v.getUint16(p + 28, true), xl = v.getUint16(p + 30, true), kl = v.getUint16(p + 32, true), lokal = v.getUint32(p + 42, true);
      const roh_name = d.subarray(p + 46, p + 46 + nl); let name;
      try { name = streng.decode(roh_name); } catch { name = dosName(roh_name); }
      name = name.replace(/\\/g, '/');
      p += 46 + nl + xl + kl;
      if (name.endsWith('/') || !nur(name)) continue;
      const anfang = lokal + 30 + v.getUint16(lokal + 26, true) + v.getUint16(lokal + 28, true), roh = d.subarray(anfang, anfang + gepackt);
      if (kennung & 1) throw new Error(`${name} ist mit einem Passwort geschützt, bitte ohne Passwort packen`);
      if (art !== 0 && art !== 8) throw new Error(`${name}: Packverfahren ${art} geht nicht, bitte als normales ZIP speichern`);
      let daten; try { daten = art ? await entpacken(roh) : roh.slice(); } catch { /* unten */ }
      if (!daten || crc32(daten) !== summe) throw new Error(`Die ZIP-Datei ist beschädigt: ${name}. Lade sie noch einmal herunter oder pack sie neu`);
      R.push({ name, daten });
    }
    return R;
  }

  // [{name, daten}] als ZIP (Uint8Array), Namen in UTF-8
  function schreiben(dateien) {
    const enc = new TextEncoder(), teile = [], verz = []; let p = 0;
    const jetzt = new Date(), zeit = (jetzt.getHours() << 11) | (jetzt.getMinutes() << 5) | (jetzt.getSeconds() >> 1);
    const tag = ((jetzt.getFullYear() - 1980) << 9) | ((jetzt.getMonth() + 1) << 5) | jetzt.getDate();
    for (const { name, daten } of dateien) {
      const n = enc.encode(name), c = crc32(daten), k = new Uint8Array(30 + n.length), v = new DataView(k.buffer);
      v.setUint32(0, 0x04034b50, true); v.setUint16(4, 20, true); v.setUint16(6, 0x800, true); v.setUint16(10, zeit, true); v.setUint16(12, tag, true);
      v.setUint32(14, c, true); v.setUint32(18, daten.length, true); v.setUint32(22, daten.length, true); v.setUint16(26, n.length, true); k.set(n, 30);
      const z = new Uint8Array(46 + n.length), w = new DataView(z.buffer);
      w.setUint32(0, 0x02014b50, true); w.setUint16(4, 20, true); w.setUint16(6, 20, true); w.setUint16(8, 0x800, true); w.setUint16(12, zeit, true); w.setUint16(14, tag, true);
      w.setUint32(16, c, true); w.setUint32(20, daten.length, true); w.setUint32(24, daten.length, true); w.setUint16(28, n.length, true); w.setUint32(42, p, true); z.set(n, 46);
      teile.push(k, daten); verz.push(z); p += k.length + daten.length;
    }
    const groesse = verz.reduce((s, z) => s + z.length, 0), e = new Uint8Array(22), v = new DataView(e.buffer);
    v.setUint32(0, 0x06054b50, true); v.setUint16(8, dateien.length, true); v.setUint16(10, dateien.length, true); v.setUint32(12, groesse, true); v.setUint32(16, p, true);
    return zusammen([...teile, ...verz, e]);
  }
  const zusammen = L => { const r = new Uint8Array(L.reduce((s, x) => s + x.length, 0)); let o = 0; for (const x of L) { r.set(x, o); o += x.length; } return r; };

  const namen = async buf => { const L = []; await lesen(buf, n => { L.push(n); return false; }); return L; };

  return { lesen, namen, schreiben, crc32 };
})();
