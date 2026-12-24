// Das Prüfwerkzeug abenteuer/pruefen.mjs: zu jeder Regel ein Abenteuer, das sie verletzt. Jedes ist eine Kopie mit einer Änderung.
import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path'; import { spawnSync } from 'node:child_process';
const WURZEL = path.join(import.meta.dirname, '../..'), KOPF = 'dsa_script 0.9\nabenteuer "Probe"\nbei neues_spiel\n  nichts\n', GUT = 'In Ordnung, 0 Hinweise', H = 'Hinweis: ', F = 'Fehler: ';
const nur = (start, weitere = {}) => ({ neu: { 'start.abt': start, ...weitere } }), zeile = (z, kopf = '') => nur(KOPF + kopf + 'bei zeit_tag\n  ' + z + '\n');   // z steht in Zeile 6, mit Kopfzeile in 7
const S = (datei, ...tausch) => ({ von: 'suedweg', datei, tausch }), G = (datei, ...tausch) => ({ von: 'sonnenkoenig', datei, tausch });
const V = (datei, ...tausch) => ({ von: 'vorlage', datei, tausch }), K11 = KOPF;
// Wo eine Datei im Abenteuer liegt, wie in Nativ/abenteuer/daten.c (daten_ordner): Namen ohne Ordner bekommen ihn hier
const ORDNER = { namen: 'allgemein', ressourcen: 'allgemein', kaempfe: 'allgemein', gebaeudearten: 'allgemein', loesung: 'andere', tests: 'andere', versionen: 'meta', nutzung: 'meta' };
const IM = n => n.includes('/') ? n : n.endsWith('.abt') ? (n === 'start.abt' ? n : 'skripte/' + n) : !n.endsWith('.json') ? n : `${/^texte_/.test(n) ? 'allgemein' : ORDNER[n.slice(0, -5)] ?? 'orte'}/${n}`;
const OHNE_ORDNER = t => t?.replace(/(^|[\s(„"])(orte|allgemein|andere|meta)\//gm, '$1');   // Meldungen vergleichen wie früher, wenn die Erwartung keinen Ordner nennt
const LANGE_TEXTE = JSON.stringify(Object.fromEntries(Array.from({ length: 25 }, (_, i) => [`ein_sehr_langer_name_fuer_einen_kurzen_text_nr_${i}`, 'Text'])), null, 1);
const start = 'start.abt', stadt = 'flomersheim.json', grab = 'grab.json';
const MU = (datei, ...tausch) => ({ von: 'muehle', datei, tausch });
// grab.json mit vermauertem Gang: zur Truhe 0,8,1 führt vom Eingang kein Weg
const GRAB_ZU = { 'grab.json': fs.readFileSync(path.join(WURZEL, 'abenteuer/sonnenkoenig/orte/grab.json'), 'utf8').replace('"###.####.###.o.#"', '"###.########.o.#"') };
const OHNE_WEG = [
  ['Truhe ohne Weg', { von: 'sonnenkoenig', neu: GRAB_ZU }, H + 'start.abt, Zeile 158: truhe: zum Feld 0,8,1 führt vom Eingang kein Weg'],
  ['Truhe ohne_weg', { von: 'sonnenkoenig', neu: GRAB_ZU, datei: start, tausch: ['  truhe 0,8,1\n', '  truhe 0,8,1\n    ohne_weg   # Absicht\n'] }, GUT],
  ['Truhe ohne_weg unnötig', G(start, '  truhe 0,8,1\n', '  truhe 0,8,1\n    ohne_weg\n'), H + 'start.abt, Zeile 158: truhe: ohne_weg ist hier unnötig, zum Feld 0,8,1 führt vom Eingang ein Weg'],
  ['stelle ohne_weg unnötig', G(start, '  stelle eingang einmal\n', '  stelle eingang einmal\n    ohne_weg\n'), 'stelle: ohne_weg ist hier unnötig'],
  ['ohne_weg in bei', zeile('ohne_weg'), F + 'start.abt, Zeile 6: ohne_weg gibt es nur in stelle, truhe, ort und kreuzung'],
  ['Ort ohne_weg', S(start, 'kreuzung galgenberg', 'ort insel "Insel", 10, 10\n  plan "flomersheim"\n  ohne_weg\n\nkreuzung galgenberg'), '1 Fehler, 3 Hinweise'],   // wie „Ort abgeschnitten“, nur ohne dessen Hinweis
  ['Sackgasse ohne_weg', S(start, 'von galgenberg nach thorwal 1', 'von flomersheim 2 nach thorwal 1', 'kreuzung galgenberg namen.galgenberg, 238, 185\n', 'kreuzung galgenberg namen.galgenberg, 238, 185\n  ohne_weg\n'), GUT],
  ['Kreuzung ohne_weg unnötig', S(start, 'kreuzung galgenberg namen.galgenberg, 238, 185\n', 'kreuzung galgenberg namen.galgenberg, 238, 185\n  ohne_weg\n'), H + 'start.abt, Zeile 23: ohne_weg ist hier unnötig, nach galgenberg führt ein Weg und weiter'],
];
// kleines PNG, farben = Zahl verschiedener Farben (Graustufen und Rot)
import zlib from 'node:zlib';
const png = (b, h, farben = 2) => {
  const crc = d => { let c = ~0; for (const x of d) { c ^= x; for (let k = 0; k < 8; k++) c = c >>> 1 ^ (c & 1 ? 0xedb88320 : 0); } return ~c >>> 0; };
  const stueck = (art, d) => { const l = Buffer.alloc(4); l.writeUInt32BE(d.length); const t = Buffer.concat([Buffer.from(art), d]), c = Buffer.alloc(4); c.writeUInt32BE(crc(t)); return Buffer.concat([l, t, c]); };
  const kopf = Buffer.alloc(13); kopf.writeUInt32BE(b, 0); kopf.writeUInt32BE(h, 4); kopf[8] = 8; kopf[9] = 2;
  const roh = Buffer.alloc((b * 3 + 1) * h); for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) { const i = y * (b * 3 + 1) + 1 + x * 3, f = (y * b + x) % farben; roh[i] = f * 7 % 256; roh[i + 1] = f; roh[i + 2] = 0; }
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), stueck('IHDR', kopf), stueck('IDAT', zlib.deflateSync(roh)), stueck('IEND', Buffer.alloc(0))]);
};
// PNG mit Farbtabelle (wie Bilder einer Stadt): jeder Bildpunkt hat die Nummer nr
const pngP = (b, h, nr = 0x81) => {
  const crc = d => { let c = ~0; for (const x of d) { c ^= x; for (let k = 0; k < 8; k++) c = c >>> 1 ^ (c & 1 ? 0xedb88320 : 0); } return ~c >>> 0; };
  const stueck = (art, d) => { const l = Buffer.alloc(4); l.writeUInt32BE(d.length); const t = Buffer.concat([Buffer.from(art), d]), c = Buffer.alloc(4); c.writeUInt32BE(crc(t)); return Buffer.concat([l, t, c]); };
  const kopf = Buffer.alloc(13); kopf.writeUInt32BE(b, 0); kopf.writeUInt32BE(h, 4); kopf[8] = 8; kopf[9] = 3;
  const pal = Buffer.alloc(768); for (let i = 0; i < 256; i++) pal[3 * i] = pal[3 * i + 1] = i;
  const roh = Buffer.alloc((b + 1) * h); for (let y = 0; y < h; y++) roh.fill(nr, y * (b + 1) + 1, (y + 1) * (b + 1));   // Filter 0 je Zeile
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), stueck('IHDR', kopf), stueck('PLTE', pal), stueck('IDAT', zlib.deflateSync(roh)), stueck('IEND', Buffer.alloc(0))]);
};
const FINGER = { 'stadt/FINGER_00.png': pngP(166, 121), 'stadt/FINGER_01.png': pngP(96, 98), 'stadt/FINGER_02.png': pngP(52, 83), 'stadt/FINGER_03.png': pngP(35, 76) };
const eigen = (z, json, bilder) => nur(KOPF + 'bei zeit_tag\n  ' + z + '\n', { 'ressourcen.json': json, ...bilder });
const R = '{"halle": "halle.png", "wirt": "wirt.png"}';
const R11 = { 'ressourcen.json': '{"halle": "bilder/halle.png", "wirt": "bilder/wirt.png", "land": "bilder/karte.png"}', 'bilder/halle.png': png(208, 135), 'bilder/wirt.png': png(32, 32), 'bilder/karte.png': png(320, 200) };
const FAELLE = [
  // Einstieg und Fassung
  ['ohne start.abt', { neu: { 'x.abt': KOPF } }, F + 'start.abt fehlt. Dort beginnt jedes Abenteuer'],
  ['nur start.abt', nur(KOPF), GUT],
  ['zweite Datei', nur(KOPF + 'lade "zwei"\nbei zeit_tag\n  probe()\n', { 'zwei.abt': 'funktion probe()\n  zurück 1\n' }), GUT],
  ['gleiche Fassung', nur(KOPF + 'lade "zwei"\n', { 'zwei.abt': 'dsa_script 0.9\n' }), GUT],
  ['andere Fassung', nur(KOPF + 'lade "zwei"\n', { 'zwei.abt': '# zwei\ndsa_script 1.0\n' }), F + 'skripte/zwei.abt, Zeile 2: Hier steht dsa_script 1.0, in start.abt aber 0.9. Alle Dateien eines Abenteuers brauchen dieselbe Fassung'],
  ['Fassung nur in der zweiten', nur('abenteuer "Probe"\nlade "zwei"\n', { 'zwei.abt': 'dsa_script 0.9\n' }), F + 'start.abt, Zeile 1: Im Abenteuer fehlt die Zeile, mit welcher Fassung es arbeitet. Schreib dsa_script 0.9'],
  ['unbekannte Fassung', nur('dsa_script 9.0\nabenteuer "Probe"\n'), F + 'start.abt, Zeile 1: Das Abenteuer braucht dsa_script 9.0, dieses Spiel kann'],
  ['Datei fehlt', nur(KOPF + 'lade "fehlt"\n'), F + 'start.abt, Zeile 5: skripte/fehlt.abt gibt es nicht'],
  ['doppelt', nur(KOPF + 'lade "zwei"\nlade "zwei"\n', { 'zwei.abt': '' }), F + 'start.abt, Zeile 6: skripte/zwei.abt ist schon geladen'],
  ['lade in der zweiten', nur(KOPF + 'lade "zwei"\n', { 'zwei.abt': 'lade "drei"\n' }), F + 'skripte/zwei.abt, Zeile 1: lade steht nur in start.abt'],
  ['Schreibfehler in der zweiten', nur(KOPF + 'lade "zwei"\n', { 'zwei.abt': 'bei zeit_tag\n  unsinn 5\n' }), F + 'skripte/zwei.abt, Zeile 2: unbekannt: unsinn'],
  ['nicht geladen', nur(KOPF, { 'drei.abt': 'funktion drei\nende\n' }), H + 'skripte/drei.abt: wird nicht geladen, in start.abt fehlt lade "drei"'],
  ['Skript oben statt in skripte/', { neu: { 'start.abt': KOPF, 'zwei.abt': 'funktion zwei\n  zurück 1\n' }, wie_geschrieben: true }, H + 'zwei.abt: oben liest das Spiel nur start.abt, weitere Skripte gehören nach skripte/'],
  ['lade, Datei liegt oben', { neu: { 'start.abt': KOPF + 'lade "zwei"\n', 'zwei.abt': '' }, wie_geschrieben: true }, F + 'start.abt, Zeile 5: skripte/zwei.abt fehlt, zwei.abt liegt oben und gehört nach skripte/'],
  ['nicht geladen, nur Kommentare', nur(KOPF, { 'notizen.abt': '# nur Notizen\n\n# monster.oger\n' }), GUT],
  ['kein Beginn', nur('dsa_script 0.9\nabenteuer "Probe"\n'), H + 'start.abt: wo das Abenteuer beginnt, steht nirgends'],
  ['Datei ohne Zeile', nur(KOPF, { 'wald.json': '{}' }), H + 'wald.json: keine Zeile im Skript nennt diese Datei'],
  // Texte: texte_de.json, andere Sprachen übersetzen
  ['Text aus texte_de.json', nur(K11 + 'bei zeit_tag\n  ausgabe texte.gruss\n', { 'texte_de.json': '{"gruss": "Hallo"}', 'texte_en.json': '{"gruss": "Hello"}' }), GUT],
  ['Übersetzung unvollständig', nur(K11 + 'bei zeit_tag\n  ausgabe texte.gruss\n  ausgabe texte.tschuess\n', { 'texte_de.json': '{"gruss": "Hallo", "tschuess": "Tschüss"}', 'texte_en.json': '{"gruss": "Hello"}' }), H + 'texte_en.json, Zeile 1: 1 Text noch nicht übersetzt, er bleibt deutsch: tschuess'],
  ['Übersetzung mit vielen Lücken', nur(K11 + 'bei zeit_tag\n' + Array.from({ length: 25 }, (_, i) => `  ausgabe texte.t${String(i).padStart(2, '0')}\n`).join(''), { 'texte_de.json': JSON.stringify(Object.fromEntries(Array.from({ length: 25 }, (_, i) => ['t' + String(i).padStart(2, '0'), 'Text']))), 'texte_en.json': '{"t00": "Text"}' }),
    H + 'texte_en.json, Zeile 1: 24 Texte noch nicht übersetzt, sie bleiben deutsch: ' + Array.from({ length: 20 }, (_, i) => 't' + String(i + 1).padStart(2, '0')).join(', ') + ' und 4 weitere'],
  ['Text fehlt', nur(K11 + 'bei zeit_tag\n  ausgabe texte.grus\n', { 'texte_de.json': '{"gruss": "Hallo"}' }), F + 'start.abt, Zeile 6: texte.grus steht nicht in texte_de.json'],
  ['Text nur übersetzt', nur(K11 + 'bei zeit_tag\n  ausgabe texte.gruss\n', { 'texte_de.json': '{"gruss": "Hallo"}', 'texte_en.json': '{"gruss": "Hello", "bye": "Bye"}' }), F + 'texte_en.json, Zeile 1: bye gibt es in texte_de.json nicht'],
  ['Übersetzung ohne texte_de.json', nur(KOPF, { 'texte_en.json': '{"gruss": "Hello"}' }), F + 'texte_de.json fehlt. Andere Sprachen übersetzen nur, was dort steht'],
  ['Text mit fremdem Zeichen', nur(K11, { 'texte_de.json': '{"gruss": "Hallo ☺"}' }), F + 'texte_de.json, Zeile 1: dieses Zeichen kennt das Spiel nicht'],
  ['Text unbenutzt', nur(K11, { 'texte_de.json': '{\n "gruss": "Hallo"\n}' }), H + 'texte_de.json, Zeile 2: texte.gruss wird nirgends benutzt'],
  ['Text doppelt', nur(K11 + 'bei zeit_tag\n  ausgabe texte.gruss\n', { 'texte_de.json': '{"gruss": "Hallo", "gruss": "Moin"}' }), F + 'texte_de.json, Zeile 1:'],
  // Namen: namen.json, im Skript und in den JSON-Dateien
  ['Name fehlt im Skript', V(start, 'namen.birkenau', 'namen.birkenhain'), F + 'start.abt, Zeile 47: namen.birkenhain steht nicht in namen.json'],
  ['Name fehlt im Stadtplan', V('dorf.json', 'namen.krämerladen', 'namen.kraemer'), F + 'dorf.json, Zeile 24: namen.krämer steht nicht in namen.json'],
  ['Text fehlt im Stadtplan', V('dorf.json', 'texte.gerücht_2', 'texte.gerücht_3'), F + 'dorf.json, Zeile 30: texte.gerücht_3 steht nicht in texte_de.json'],
  ['Name unbenutzt', V('namen.json', '"krämerladen": "Krämerladen",', '"krämerladen": "Krämerladen",\n "alt": "Alt",'), H + 'namen.json, Zeile 8: namen.alt wird nirgends benutzt'],
  // mit texte_de.json oder namen.json: Texte direkt im Skript und in den JSON-Dateien sind ein Hinweis
  ['Text direkt im Skript', V(start, 'ausgabe texte.ankunft', 'ausgabe "Hallo"\n  ausgabe texte.ankunft'), H + 'start.abt, Zeile 41: Text direkt im Skript. Er gehört nach texte_de.json'],
  ['Name direkt im Skript', V(start, 'namen.birkenau', '"Birkenau"'), H + 'start.abt, Zeile 47: Name direkt im Skript. Er gehört nach namen.json'],
  ['Text direkt im Stadtplan', V('dorf.json', '"texte.gerücht_2"', '"Spinnen!"'), H + 'dorf.json, Zeile 30: Text direkt in der Datei'],
  ['sprache "en" ist kein Text', V(start, 'ausgabe texte.ankunft', 'sprache "en"\n  ausgabe texte.ankunft'), GUT],
  ['ohne texte_de.json kein Hinweis', nur(K11 + 'bei zeit_tag\n  ausgabe "Hallo"\n'), GUT],
  // eigene Bilder und Porträts: ressourcen.json
  ['eigenes Bild', eigen('bild ressourcen.halle\n  gesicht ressourcen.wirt\n  bild_ende', R, { 'halle.png': png(208, 135), 'wirt.png': png(32, 32, 40) }), GUT],
  ['eigenes Bild zu groß', eigen('bild ressourcen.halle\n  gesicht ressourcen.wirt', R, { 'halle.png': png(100, 100), 'wirt.png': png(32, 32) }), F + 'halle.png: ist 100 x 100 groß, ein Ortsbild muss 208 x 135 sein'],
  ['eigenes Bild zu bunt', eigen('bild ressourcen.halle\n  gesicht ressourcen.wirt', R, { 'halle.png': png(208, 135, 33), 'wirt.png': png(32, 32) }), F + 'halle.png: hat mehr als 31 Farben außer Schwarz. Umwandeln mit: python abenteuer/bild.py ort <Datei>'],
  ['eigenes Bild mit Schwarz und 31 Farben', eigen('bild ressourcen.halle\n  gesicht ressourcen.wirt\n  bild_ende', R, { 'halle.png': png(208, 135, 32), 'wirt.png': png(32, 32) }), GUT],
  ['eigenes Porträt zu groß', eigen('bild ressourcen.halle\n  gesicht ressourcen.wirt', R, { 'halle.png': png(208, 135), 'wirt.png': png(64, 64) }), F + 'wirt.png: ist 64 x 64 groß, ein Porträt muss 32 x 32 sein'],
  ['eigenes Bild kein PNG', eigen('bild ressourcen.halle', '{"halle": "halle.png"}', { 'halle.png': 'kein Bild' }), F + 'halle.png: ist kein lesbares PNG'],
  ['eigenes Bild fehlt', eigen('bild ressourcen.halle', '{"halle": "halle.png"}', {}), F + 'ressourcen.json, Zeile 1: halle.png gibt es nicht'],
  // eigene Gegenstände
  ['eigener Gegenstand', nur(KOPF + 'gegenstand feuerauge "Feuerauge"\n  wie gegenstände.kristall\n  gewicht 3\n  preis 9000\n  genus sächlich\n  benutzbar\nbei zeit_tag\n  gib gegenstände.feuerauge\n'), GUT],
  ['eigener Gegenstand ohne wie', nur(KOPF + 'gegenstand feuerauge "Feuerauge"\n  gewicht 3\n'), F + 'start.abt, Zeile 5: gegenstände.feuerauge: es fehlt die Zeile wie, zum Beispiel wie gegenstände.seil. Von ihm kommen Bild und Art'],
  ['eigener Gegenstand heißt wie einer des Spiels', nur(KOPF + 'gegenstand seil "Seil"\n  wie gegenstände.seil\n'), F + 'start.abt, Zeile 5: gegenstände.seil gibt es schon im Spiel, bitte einen anderen Namen'],
  ['eigener Gegenstand Zeile unbekannt', nur(KOPF + 'gegenstand feuerauge "Feuerauge"\n  wie gegenstände.kristall\n  farbe 3\n'), F + 'start.abt, Zeile 7: in einem Gegenstand gibt es nur wie, gewicht, preis, genus, benutzbar und icon, nicht farbe'],
  ['eigener Gegenstand wie eigener', nur(KOPF + 'gegenstand feuerauge "Feuerauge"\n  wie gegenstände.kristall\n  gewicht 3\n  preis 9000\n  genus sächlich\n  benutzbar\ngegenstand zweites "Zweites"\n  wie gegenstände.feuerauge\n'), F + 'start.abt, Zeile 12: wie: hier gehört ein Gegenstand des Spiels hin, zum Beispiel gegenstände.seil'],
  ['eigener Gegenstand in Truhe', nur(KOPF + 'gegenstand feuerauge "Feuerauge"\n  wie gegenstände.kristall\n  gewicht 3\n  preis 9000\n  genus sächlich\n  benutzbar\ninhalt kiste = gegenstände.feuerauge\nbei zeit_tag\n  beute kiste\n'), GUT],
  // Grenzen des heutigen Spiels: Hinweis und Ersatz statt Fehler
  // Aussehen der Häuser und eigene Gebäudearten (allgemein/gebaeudearten.json)
  ['haus heißt jetzt aussehen', S(stadt, '"aussehen": "aussehen.ziegeldach"}', '"haus": 4}'), F + 'flomersheim.json, Zeile 26: haus heißt jetzt aussehen: "aussehen": "aussehen.ziegeldach"'],
  ['Aussehen unbekannt', S(stadt, 'aussehen.ziegeldach', 'aussehen.burg'), F + 'flomersheim.json, Zeile 26: aussehen: "aussehen.burg" gibt es nicht'],
  ['Aussehen am Tempel', S(stadt, '"gott": "peraine",', '"gott": "peraine", "aussehen": "aussehen.fachwerk",'), F + 'flomersheim.json, Zeile 27: G: nur Häuser haben ein Aussehen'],
  ['Gebäudeart unbekannt', S(stadt, '"art": "schmied"', '"art": "gebäudearten.schmiede"'), F + 'orte/flomersheim.json, Zeile 26: art: gebäudearten.schmiede gibt es nicht, eigene Arten stehen in allgemein/gebaeudearten.json'],
  ['Gebäudeart', { ...S(stadt, '"art": "schmied", "name": "namen.grimmo_sohn_des_garox", "aussehen": "aussehen.ziegeldach"', '"art": "gebäudearten.blockschmiede", "name": "namen.grimmo_sohn_des_garox"'), neu: { 'gebaeudearten.json': '{\n  "blockschmiede": {"wie": "schmied", "aussehen": "aussehen.blockhaus"}\n}\n' } }, GUT],
  ['Gebäudeart unbenutzt', { von: 'suedweg', neu: { 'gebaeudearten.json': '{\n  "blockschmiede": {"wie": "schmied", "aussehen": "aussehen.blockhaus"}\n}\n' } }, H + 'gebaeudearten.json, Zeile 2: gebäudearten.blockschmiede steht in keinem Stadtplan'],
  ['Gebäudeart wie unbekannt', { von: 'suedweg', neu: { 'gebaeudearten.json': '{\n  "turm": {"wie": "burg"}\n}\n' } }, F + 'gebaeudearten.json, Zeile 2:'],
  ['bilder/ ohne Eintrag in ressourcen.json', { von: 'suedweg', neu: { 'bilder/gebaeude/rot/liesmich.txt': '' } }, H + 'bilder/gebaeude/rot: kein Gebäude und keine Gebäudeart hat dieses Aussehen, es bleibt ungenutzt'],
  ['Gebäudeart ohne Bilder', { von: 'suedweg', neu: { 'gebaeudearten.json': '{\n  "rot": {"wie": "schmied", "aussehen": "rot"}\n}\n' } }, F + 'gebaeudearten.json, Zeile 2: aussehen rot: in bilder/gebaeude/rot fehlen die Bilder'],
  ['Wohnhaus mit eigenem Buchstaben', S(stadt, 'aG.Ec,', 'aG.Er,', '"M": {"art": "markt"}', '"M": {"art": "markt"},\n    "r": {"art": "wohnhaus", "aussehen": "aussehen.ziegeldach"}'), GUT],
  ['Wohnhaus mit großem Buchstaben', S(stadt, '"M": {"art": "markt"}', '"M": {"art": "markt"},\n    "R": {"art": "wohnhaus"}'), F + 'flomersheim.json, Zeile 30: R: ein Wohnhaus hat einen kleinen Buchstaben von e bis z'],
  ['Wohnhaus a bis d', S(stadt, '"M": {"art": "markt"}', '"M": {"art": "markt"},\n    "c": {"art": "wohnhaus"}'), F + 'flomersheim.json, Zeile 30: gebäude: ein Großbuchstabe von A bis Z für ein Gebäude, ein kleiner von e bis z'],
  // über Abenteuer hinweg: kürzel, kennt, eigene Gegenstandsbilder
  ['kürzel und kennt', nur(K11 + 'kürzel probe\nkennt al_anfa.feuerauge "Feuerauge"\n  wie gegenstände.kristall\n  benutzbar\nbei gegenstand_benutzt gegenstände.al_anfa.feuerauge\n  nichts\n'), GUT],
  ['kennt ohne Kürzel', nur(K11 + 'kennt feuerauge "Feuerauge"\n  wie gegenstände.kristall\n'), F + 'start.abt, Zeile 5: kennt: hier gehört der volle Name hin, Kürzel des Abenteuers und Name, zum Beispiel kennt al_anfa.feuerauge'],
  ['kennt das eigene Kürzel', nur(K11 + 'kürzel probe\nkennt probe.feuerauge "Feuerauge"\n  wie gegenstände.kristall\n'), F + 'start.abt, Zeile 6: kennt probe.feuerauge: das ist das Kürzel dieses Abenteuers, eigene Gegenstände entstehen mit gegenstand'],
  ['kennt ohne wie', nur(K11 + 'kennt al_anfa.feuerauge "Feuerauge"\n  benutzbar\n'), F + 'start.abt, Zeile 5: gegenstände.al_anfa.feuerauge: es fehlt die Zeile wie, zum Beispiel wie gegenstände.seil. Von ihm kommen Bild und Art'],
  ['kürzel falsch', nur(K11 + 'kürzel Al-Anfa\n'), F + 'start.abt, Zeile 5: kürzel: nur Kleinbuchstaben ohne Umlaute, Ziffern und _'],
  ['kürzel in der zweiten Datei', nur(K11 + 'lade "zwei"\n', { 'zwei.abt': 'kürzel probe\n' }), F + 'skripte/zwei.abt, Zeile 1: kürzel steht nur in start.abt und gilt für alle Dateien'],
  ['voller Name eines eigenen Gegenstands', nur(K11 + 'kürzel probe\ngegenstand stein "Stein"\n  wie gegenstände.kristall\nbei zeit_tag\n  gib gegenstände.probe.stein\n  gib gegenstände.stein\n'), GUT],
  ['Gegenstandsbild', nur(K11 + 'gegenstand stein "Stein"\n  wie gegenstände.kristall\n  icon ressourcen.stein\nbei zeit_tag\n  gib gegenstände.stein\n', { 'ressourcen.json': '{"stein": "stein.png"}', 'stein.png': png(16, 16, 40) }), GUT],
  ['Gegenstandsbild zu groß', nur(K11 + 'gegenstand stein "Stein"\n  wie gegenstände.kristall\n  icon ressourcen.stein\nbei zeit_tag\n  gib gegenstände.stein\n', { 'ressourcen.json': '{"stein": "stein.png"}', 'stein.png': png(24, 24) }), F + 'stein.png: ist 24 x 24 groß, ein Gegenstandsbild muss 16 x 16 sein'],
  ['eigener Gegenstand Tippfehler', nur(KOPF + 'gegenstand feuerauge "Feuerauge"\n  wie gegenstände.kristall\n  gewicht 3\n  preis 9000\n  genus sächlich\n  benutzbar\nbei zeit_tag\n  gib gegenstände.feueraug\n'), F + 'start.abt, Zeile 12: unbekannt: gegenstände.feueraug. Meinst du gegenstände.feuerauge?'],
  // eigene Begleiter
  ['eigener Begleiter', nur(KOPF + 'begleiter pokallos \"Pokallos\"\n  wie vorlagen.thorwaler\n  gesicht gesichter.zwerg\n  le 25\nbei zeit_tag\n  wenn begleiter_kommt(begleiter.pokallos)\n    begleiter_geht "Lebt wohl"\n'), GUT],
  ['eigener Begleiter ohne Vorlage', nur(KOPF + 'begleiter pokallos "Pokallos"\n  gesicht gesichter.zwerg\n'), F + 'start.abt, Zeile 5: begleiter.pokallos: es fehlt die Zeile wie, zum Beispiel wie vorlagen.kriegerin. Von ihr kommen Werte, Talente und Ausrüstung'],
  ['eigener Begleiter falsche Vorlage', nur(KOPF + 'begleiter pokallos "Pokallos"\n  wie vorlagen.zwerg\n'), F + 'start.abt, Zeile 6: wie: eine der Vorlagen vorlagen.jägerin, vorlagen.streunerin, vorlagen.magier, vorlagen.kriegerin, vorlagen.thorwaler, vorlagen.streuner'],
  ['eigener Begleiter Zeile unbekannt', nur(KOPF + 'begleiter pokallos "Pokallos"\n  wie vorlagen.thorwaler\n  bart 3\n'), F + 'start.abt, Zeile 7: in einem Begleiter gibt es nur wie, gesicht, geschlecht, stufe, le, ae und mu, kl, ch, ff, ge, in, kk, nicht bart'],
  ['eigener Begleiter Name zu lang', nur(KOPF + 'begleiter pokallos "Pokallos der Zweite"\n'), F + 'start.abt, Zeile 5: begleiter: höchstens 15 Zeichen im Namen'],
  ['eigener Begleiter in der Schicksalsklinge', nur('dsa_script 0.9\nbegleiter pokallos \"Pokallos\"\n  wie vorlagen.thorwaler\n  gesicht gesichter.zwerg\n  le 25\n'), F + 'start.abt, Zeile 2: begleiter gibt es nur in eigenständigen Abenteuern'],
  ['eigene Landkarte', nur(KOPF + 'karte ressourcen.karte\n', { 'ressourcen.json': '{"karte": "karte.png"}', ... { 'karte.png': png(320, 200, 31) } }), GUT],
  ['eigene Landkarte zu klein', nur(KOPF + 'karte ressourcen.karte\n', { 'ressourcen.json': '{"karte": "karte.png"}', ... { 'karte.png': png(208, 135) } }), F + 'karte.png: ist 208 x 135 groß, die Landkarte muss 320 x 200 sein'],
  ['eigene Landkarte zu bunt', nur(KOPF + 'karte ressourcen.karte\n', { 'ressourcen.json': '{"karte": "karte.png"}', ... { 'karte.png': png(320, 200, 32) } }), F + 'karte.png: hat mehr als 31 Farben. Umwandeln mit: python abenteuer/bild.py karte <Datei>'],
  ['eigene Landkarte kein Text', eigen('nichts', '{"karte": {"a": "karte.png"}}', {}), F + 'ressourcen.json, Zeile 1: karte'],
  ['eigenes Bild nicht eingetragen', nur(KOPF, { 'halle.png': png(208, 135) }), H + 'halle.png: ressourcen.json nennt dieses Bild nicht, es bleibt ungenutzt'],
  ['eigenes Bild Tippfehler', eigen('bild ressourcen.hale', '{"halle": "halle.png"}', { 'halle.png': png(208, 135) }), F + 'start.abt, Zeile 6: unbekannt: ressourcen.hale. Meinst du ressourcen.halle?'],
  // feste Angaben
  ['Held', zeile('schaden 7, 1'), F + 'start.abt, Zeile 6: diesen Helden gibt es nicht'], ['Zahl statt Text', zeile('ausgabe 5'), F + 'start.abt, Zeile 6: hier wird ein Text gebraucht, keine Zahl'],
  ['Text statt Zahl', zeile('schaden 0, "viel"'), F + 'start.abt, Zeile 6: schaden: hier wird eine Zahl gebraucht, kein Text'], ['durch 0', zeile('geld_neu = 5 / 0'), F + 'start.abt, Zeile 6: durch 0 geteilt'],
  ['kein Platz', zeile('liste[3] = 1', 'variable liste[3]\n'), F + 'start.abt, Zeile 7: liste hat keinen Platz 3'], ['Platz unter 0', zeile('ausgabe format("%d", liste[-1])', 'variable liste[3]\n'), F + 'start.abt, Zeile 7: liste hat keinen Platz -1'],
  ['letzter Platz', zeile('ausgabe format("%d", liste[2])', 'variable liste[3]\n'), GUT],
  ['Platzhalter zu viel', zeile('ausgabe format("%s hat %d", name(0))'), F + 'start.abt, Zeile 6: format: die Vorlage hat 2 Platzhalter, dahinter stehen 1 Werte'], ['Platzhalter falsche Art', zeile('ausgabe format("%s", 5)'), F + 'start.abt, Zeile 6: hier wird ein Text gebraucht, keine Zahl'],
  ['Prozentzeichen', zeile('ausgabe format("%d%% von %s", 5, name(0))'), GUT], ['Platzhalter unbekannt', zeile('ausgabe format("%x", 5)'), F + 'start.abt, Zeile 6: format: %x gibt es nicht'],
  ['nie erreicht', zeile('zurück 1\n  ausgabe "nie"'), H + 'start.abt, Zeile 7: diese Zeile wird nie erreicht'], ['zurück im Zweig', zeile('wenn x = 1\n    zurück 1\n  ausgabe "doch"'), GUT],
  ['Funktion ungenutzt', nur(KOPF + 'funktion probe()\n  nichts\n'), H + 'start.abt, Zeile 5: die Funktion probe wird nie aufgerufen'], ['Merker ungenutzt', nur(KOPF + 'merker tür_offen\n'), H + 'start.abt, Zeile 5: tür_offen wird nie benutzt'],
  // Tippfehler und stille Fehler
  ['lokaler Tippfehler', nur(KOPF + 'merker tür\nbei zeit_tag\n  wenn nicht tür\n    tüür = 1\n'), H + 'start.abt, Zeile 8: tüür bekommt einen Wert, den niemand liest. Meinst du tür?'],
  ['Merker nie gesetzt', zeile('wenn offen\n    nichts', 'merker offen\n'), H + 'start.abt, Zeile 5: der Merker offen bekommt nie einen Wert'], ['Merker nie gelesen', zeile('offen = 1', 'merker offen\n'), H + 'start.abt, Zeile 5: offen bekommt einen Wert, den niemand liest'],
  ['nur lesen', zeile('x = 3'), F + 'start.abt, Zeile 6: x lässt sich nur lesen. Ändern: versetze'], ['Heldenwert nur lesen', zeile('wer = 0\n  wer.le = 3'), F + 'start.abt, Zeile 7: wer.le lässt sich nur lesen. Ändern: schaden oder heilung'], ['Heldenwert alte Form', zeile('wer = 0\n  wenn held.stufe[wer] > 1\n    ausgabe "x"'), F + 'start.abt, Zeile 7: held.stufe: davor steht der Name, der den Helden hält, zum Beispiel wer.stufe. Aus held.stufe[wer] wird wer.stufe'], ['Heldenwert setzen', zeile('wer = 0\n  wer.hunger = 0\n  wer.eigenschaft[eigenschaften.mut] = wer.eigenschaft[eigenschaften.mut] + 1'), GUT], ['nenne wie der Name des Spiels', zeile('gib meine_fackel', 'nenne meine_fackel = gegenstände.fackel\n'), GUT],
  ['nenne mit falscher Art', zeile('gib mein_talent', 'nenne mein_talent = talente.klettern\n'), F + 'start.abt, Zeile 7: gib: hier gehört ein Name mit gegenstände. hin, nicht talente.klettern'],
  ['nenne mit Zahl', zeile('nichts', 'nenne mein_wert = 5\n'), F + 'start.abt, Zeile 5: nenne mein_wert: hier gehört ein Name des Spiels hin, zum Beispiel monster.oger. Für Zahlen gibt es zahl'],
  ['zahl mit Namen des Spiels', zeile('nichts', 'zahl mein_wert = monster.oger\n'), F + 'start.abt, Zeile 5: zahl mein_wert: monster.oger ist ein Name des Spiels, dafür gibt es nenne mein_wert = monster.oger'],
  ['falscher Vorsatz', zeile('gib talente.klettern'), F + 'start.abt, Zeile 6: gib: hier gehört ein Name mit gegenstände. hin, nicht talente.klettern'],
  ['Porträt fehlt', zeile('gesicht 71'), F + 'start.abt, Zeile 6: gesicht: 71 gibt es bei gesichter nicht, nur 0 bis 70'], ['Platzhalter ohne format', zeile('ausgabe "Es sind %d."'), H + 'start.abt, Zeile 6: ausgabe: %s und %d füllt nur format(...) aus'],
  ['zwei Fehler', zeile('unsinn 5\n  schadne 1, 2'), F + 'start.abt, Zeile 7: unbekannt: schadne. Meinst du schaden?'],
  // Felder mit Namen und Gebäude
  ['Marke fehlt', G(start, '  stelle krug\n', '  stelle kruk\n'), F + 'start.abt, Zeile 126: die Karte von grab hat kein Feld kruk in felder'], ['Marke nicht im Plan', G(grab, '"k": "krug"', '"k": "krug", "z": "zelt"'), F + 'grab.json, Zeile 48: felder: z steht nicht im Plan'],
  ['Gebäude fehlt', S(start, '  stelle 8,4 ', '  gebäude "Rehkeuhle"\n    nichts\n  stelle 8,4 '), F + 'start.abt, Zeile 18: gebäude: im Stadtplan von flomersheim heißt keins REHKEUHLE'], ['Gebäude', S(start, '  stelle 8,4 ', '  gebäude namen.rehkeule\n    nichts\n  stelle 8,4 '), GUT],
  // Aufrufe
  ['Dungeon fehlt', zeile('dungeon_betreten 16'), F + 'start.abt, Zeile 6: dungeon_betreten: diesen Dungeon gibt es nicht'], ['Kartenfeld', zeile('kartenfeld_setze 16, 3, kartenarten.gang'), F + 'start.abt, Zeile 6: kartenfeld_setze: dieses Feld gibt es nicht'],
  ['Kampf zu hoch', zeile('kampf 300'), F + 'start.abt, Zeile 6: kampf: es gibt nur die Nummern 1 bis 257'], ['Kampf des Originals', zeile('kampf 30'), H + 'start.abt, Zeile 6: kampf: den Kampf 30 beschreibt keine JSON-Datei'],
  ['Blick', zeile('versetze 3, 3, 4'), F + 'start.abt, Zeile 6: versetze: 4 gibt es bei blick nicht, nur 0 bis 3'],
  // Stadt und Wege
  ['Südweg', S(start), GUT], ['Wegweiser fehlt', S(start, 'nach flomersheim 1', 'nach flomersheim 3'), F + 'start.abt, Zeile 27: der Weg südweg nennt den Wegweiser 3 von flomersheim, im Stadtplan gibt es ihn nicht'],
  ['Wegweiser von Thorwal fehlt', S(start, 'von thorwal 2 nach', 'von thorwal 9 nach'), F + 'start.abt, Zeile 27: der Weg südweg nennt den Wegweiser 9 von thorwal'], ['Wegweiser ohne Weg', S(start, 'nach flomersheim 1', 'nach flomersheim 3'), H + 'flomersheim.json: Wegweiser 1: hier beginnt und endet kein Weg'],
  // Gelände und Lager am Weg
  ['Gelände', S(start, '  von galgenberg nach thorwal 1\n  länge 20\n', '  von galgenberg nach thorwal 1\n  länge 20\n  gelände gebirge\n  überfälle 3\n  stelle 10\n    wenn janein(texte.durchsuchen)\n      rastplatz rastplätze.jagd\n'), GUT],
  ['Gelände unbekannt', S(start, '  von galgenberg nach thorwal 1\n  länge 20\n', '  von galgenberg nach thorwal 1\n  länge 20\n  gelände wüste\n'), F + 'start.abt, Zeile 45: gelände: straße, wald, hügel, gebirge oder wildnis'],
  ['Gelände zweimal', S(start, '  von galgenberg nach thorwal 1\n  länge 20\n', '  von galgenberg nach thorwal 1\n  länge 20\n  gelände wald\n  gelände wald\n'), F + 'start.abt, Zeile 46: gelände steht für diesen Weg schon da'],
  ['Überfälle zu viele', S(start, '  von galgenberg nach thorwal 1\n  länge 20\n', '  von galgenberg nach thorwal 1\n  länge 20\n  überfälle 90\n'), F + 'start.abt, Zeile 45: überfälle: 0 bis 85 Prozent am Tag'],
  ['Rastplatz als Zahl', S(start, '  von galgenberg nach thorwal 1\n  länge 20\n', '  von galgenberg nach thorwal 1\n  länge 20\n  stelle 10\n    rastplatz 1\n'), F + 'start.abt, Zeile 46: rastplatz: hier geht keine Zahl, nur ein Name wie rastplätze.name. Alle Namen stehen in namen.md'],
  ['stelle im Haus', S(start, 'stelle 8,4', 'stelle 4,3'), F + 'start.abt, Zeile 18: stelle: auf Feld 4,3 von flomersheim ist keine Straße'], ['Beginn im Haus', S(start, 'beginn thorwal, 24, 11, süd', 'beginn flomersheim, 4, 3, süd'), F + 'start.abt, Zeile 8: beginn: auf Feld 4,3 von flomersheim ist keine Straße'],
  ['Beginn auf der Straße', S(start, 'beginn thorwal, 24, 11, süd', 'beginn flomersheim, 8, 4, süd'), GUT], ['Ort abgeschnitten', S(start, 'kreuzung galgenberg', 'ort insel "Insel", 10, 10\n  plan "flomersheim"\n\nkreuzung galgenberg'), H + 'start.abt, Zeile 23: nach insel führt vom Beginn kein Weg'],
  ['Sackgasse mit Dungeon', { von: '../test/abenteuer/bausteine', datei: start, tausch: ['kreuzung wald namen.waldrand, 238, 185\n', 'kreuzung wald namen.waldrand, 238, 185\n  ankunft\n    dungeon_betreten keller\n\ndungeon keller "keller"\n  eingang 0,8,9, nord\n  ausgang 0,8,10\n'], neu: { 'keller.json': fs.readFileSync(WURZEL + '/abenteuer/vorlage/orte/keller.json', 'utf8').replace('namen.der_keller_der_witwe', 'namen.turm').replace('"monster.spinnenmutter"', '"monster.höhlenspinne_stufe_2"') } }, 'In Ordnung, 19 Hinweise'],
  // versionen.json (Vorlage: Version 1 festgehalten, Merker auftrag und ring_gefunden)
  ['Stufe zu hoch', V(start, 'version 1\n', 'version 1\n', 'stufe 1 ', 'stufe 21 '), F + 'start.abt, Zeile 7: stufe: 1 bis 20'], ['Stufe zweimal', V(start, 'version 1\n', 'version 1\nstufe 3\n'), F + 'start.abt, Zeile 8: stufe steht schon im Abenteuer'],
  ['Version unverändert', V(start, 'merker ring_gefunden\n', 'merker ring_gefunden\n'), GUT],
  ['neuer Merker ohne neue Version', V(start, 'merker ring_gefunden\n', 'merker ring_gefunden\nmerker belohnt\nbei zeit_tag\n  belohnt = 1\n  wenn belohnt\n    nichts\n'), F + 'start.abt, Zeile 6: Version 1 ist herausgegeben, seitdem haben sich geändert: Merker. Alte Spielstände passen nicht mehr: version 2 schreiben'],
  ['nur Text geändert', V('texte_de.json', 'Hier ist nichts mehr zu holen.', 'Leer.'), GUT],
  ['umbenannt ohne Umstellung', V(start, 'version 1\n', 'version 2\n', 'ring_gefunden', 'ring_da'), H + 'start.abt, Zeile 6: der Merker ring_gefunden aus Version 1 fehlt, sein Wert geht in alten Spielständen verloren. Umbenannt? Dann in umstellung 2: ring_da = alter_wert("ring_gefunden")'],
  ['umbenannt mit Umstellung', V(start, 'version 1\n', 'version 2\numstellung 2\n  ring_da = alter_wert("RING_GEFUNDEN_ALT")\n', 'ring_gefunden', 'ring_da', 'RING_GEFUNDEN_ALT', 'ring_gefunden'), 'In Ordnung, 0 Hinweise'],
  // Zählung der Talente und Zauber (pruefen.mjs --nutzung)
  ['Talent als Zahl', zeile('wenn talentprobe(0, 10, 0) > 0\n    nichts'), F + 'start.abt, Zeile 6: talentprobe: hier geht keine Zahl, nur ein Name wie talente.'],
  ['Zauber als Zahl', zeile('wenn zauberprobe(0, 5, 0) > 0\n    nichts'), F + 'start.abt, Zeile 6: zauberprobe: hier geht keine Zahl, nur ein Name wie zauber.'],
  ['Porträt als Zahl', zeile('gesicht 41'), F + 'start.abt, Zeile 6: gesicht: hier geht keine Zahl, nur ein Name wie gesichter.'],
  ['Bild als Zahl', zeile('bild 3\n  bild_ende'), F + 'start.abt, Zeile 6: bild: hier geht keine Zahl, nur ein Name wie bilder.'],
  ['alter Name in der Einzahl', zeile('wenn talentprobe(0, talent.klettern, 0) > 0\n    nichts'), F + 'start.abt, Zeile 6: talent.klettern heißt jetzt talente.klettern: Gruppen fester Namen stehen in der Mehrzahl'],
  ['alter innerer Name in der Einzahl', zeile('gib gegenstand.seil'), F + 'start.abt, Zeile 6: gegenstand.seil heißt jetzt gegenstände.seil: Gruppen fester Namen stehen in der Mehrzahl'],
  ['Klang mit Namen', zeile('klang klänge.tür'), GUT],
  ['Musik mit Namen', zeile('musik musikstücke.kampf'), GUT],
  ['Musik als Zahl', zeile('musik 213'), F + 'start.abt, Zeile 6: musik: hier geht keine Zahl, nur ein Name wie musikstücke.name. Alle Namen stehen in namen.md'],
  ['Talent aus Variable', zeile('t = talente.klettern\n  wenn talentprobe(0, t, 0) > 0\n    nichts'), GUT],
  ['Talent mit Namen', zeile('wenn talentprobe(0, talente.klettern, 0) > 0\n    nichts'), GUT],
  ['nutzung.json veraltet', V(start, 'talente.fährtensuchen', 'talente.klettern'), H + 'nutzung.json ist veraltet, neu schreiben: node abenteuer/pruefen.mjs --nutzung'],
  ['nenne zählt nicht für nutzung.json, nie benutzt ist ein Hinweis', V(start, 'version 1\n', 'version 1\nnenne mein_talent = talente.klettern\n'), H + 'start.abt, Zeile 7: nenne mein_talent wird nie benutzt'],
  ['Zuweisung zählt nicht für nutzung.json', V(start, 'version 1\n', 'version 1\nbei zeit_tag\n  gewählt = wahl(1, talente.klettern, talente.schwimmen)\n  wenn gewählt > 0\n    nichts\n'), 'In Ordnung, 0 Hinweise'],
  ['eigener Name aus nenne zählt, wo er wirkt', V(start, 'version 1\n', 'version 1\nnenne mein_talent = talente.klettern\nbei zeit_tag\n  wenn talentprobe(0, mein_talent, 0) > 0\n    nichts\n'), H + 'nutzung.json ist veraltet, neu schreiben: node abenteuer/pruefen.mjs --nutzung'],
  ['Merker entfällt', V(start, 'version 1\n', 'version 2\numstellung 2\n  entfällt "ring_gefunden"\n', 'ring_gefunden', 'ring_da', 'entfällt "ring_da"', 'entfällt "ring_gefunden"'), 'In Ordnung, 1 Hinweise'], // nur noch: ring_da ist neu
  ['neuer Merker in neuer Version', V(start, 'version 1\n', 'version 2\nmerker belohnt\nbei zeit_tag\n  belohnt = 1\n  wenn belohnt\n    nichts\n'), H + 'start.abt, Zeile 7: der Merker belohnt ist neu seit Version 1. In alten Spielständen beginnt er mit seinem Anfangswert'],
  ['fremde versionen.json', V(start, 'abenteuer "Der Keller der Witwe"', 'abenteuer "Der neue Keller"'), H + 'versionen.json: gehört zu „Der Keller der Witwe“, nicht zu „Der neue Keller“'],
  ['Lösung und Tests sind keine fremden Dateien', nur(KOPF, { 'loesung.json': '{}', 'tests.json': '{}' }), GUT],
  ['Sackgasse', S(start, 'von galgenberg nach thorwal 1', 'von flomersheim 2 nach thorwal 1'), H + 'start.abt, Zeile 23: an der Kreuzung galgenberg gibt es nur einen Weg'],
  ['Straße unterbrochen', S(stadt, '"~~~~,,,,.,,,,,,,"', '"~~~~,,,,,,,,,,,,"'), H + 'flomersheim.json: Feld 8,12: vom ersten Wegweiser führt keine Straße zu diesem Gebäude'],
  ['sonder ohne Skript', S(stadt, '"art": "schmied", ', '"art": "sonder", "nummer": 5, '), H + 'flomersheim.json: im Gebäude GRIMMO, SOHN DES GAROX (sonder) geschieht nichts, im Ort flomersheim fehlt gebäude'], ['Kreuzung', S(start, 'bei neues_spiel\n', 'bei neues_spiel\n  auf_karte flomersheim\n'), F + 'start.abt, Zeile 48: auf_karte: das ist keine eigene Kreuzung'],
  ['versetze_stadt ins Haus', S(start, 'bei neues_spiel\n', 'bei neues_spiel\n  versetze_stadt flomersheim, 4, 3, nord\n'), F + 'start.abt, Zeile 48: versetze_stadt: auf Feld 4,3 von flomersheim ist keine Straße'],
  // Dungeon
  ['Sonnenkönig', G(start), GUT], ['Eingang in der Wand', G(start, 'eingang eingang, nord', 'eingang 0,0,0, nord'), 'eingang: auf Feld 0,0,0 kann niemand stehen'], ['Ebene fehlt', G(start, 'eingang eingang, nord', 'eingang 2,7,14, nord'), 'eingang: Ebene 2 gibt es nicht, der Dungeon hat 2'],
  ['ohne Eingang', G(start, '  eingang eingang, nord\n', ''), F + 'grab.json: der Dungeon braucht im Skript einen eingang'], ['Truhe daneben', G(start, 'truhe 0,10,11', 'truhe 0,9,11'), 'truhe: auf Feld 0,9,11 steht in der Karte keine Truhe (C)'],
  // eigene Wandbilder: bilder marmor "wand" liest wand/wand_00.png ...
  ['Wandbilder fehlen', { ...G('ressourcen.json', '"bilder/wand"', '"bilder/leer"'), neu: { 'bilder/leer/liesmich.txt': '' } }, F + 'bilder/leer/wand_00.png fehlt. Ein Satz Wandbilder hat 58 Bilder, wand_00.png bis wand_57.png'],
  ['Wandbild falsche Größe', { ...G(start), neu: { 'bilder/wand/wand_03.png': png(10, 10) } }, F + 'bilder/wand/wand_03.png ist 10 x 10 groß, an dieser Stelle muss es 19 x 117 sein'],
  ['Wandbilder anderer Satz', G(start, 'wände marmor ressourcen.wand', 'wände holz ressourcen.wand'), F + 'bilder/wand/wand_03.png ist 19 x 117 groß, an dieser Stelle muss es 19 x 111 sein'],
  ['Wandbilder zu bunt', { ...G(start), neu: { 'bilder/wand/wand_00.png': png(208, 79, 70) } }, F + 'bilder/wand/wand_'],
  ['Wandbilder mit fremder Datei', { ...G(start), neu: { 'bilder/wand/wand_58.png': png(4, 4) } }, H + 'bilder/wand/wand_58.png: gehört zu keinem Wandbild und bleibt ungenutzt. Ein Satz hat wand_00.png bis wand_57.png'],
  ['Wandbilder Name falsch', G(start, 'ressourcen.wand', 'ressourcen.wnad'), F + 'start.abt, Zeile 102: ressourcen.wnad steht nicht in ressourcen.json. Gemeint ist vielleicht ressourcen.wand'],
  ['Wandbilder aus einer Datei', { ...G('ressourcen.json', '"bilder/wand"', '"bilder/wand/wand_00.png"') }, F + 'start.abt, Zeile 102: wände: bilder/wand/wand_00.png ist eine Datei, hier gehört ein Ordner mit wand_00.png ... hin'],
  // Bilder einer Stadt: "häuser": "stadt" im Stadtplan liest stadt/FINGER_00.png ... (PNG mit Farbtabelle)
  ['Stadtbilder', { ...S(stadt, '{\n', '{\n  "häuser": "stadt",\n'), neu: FINGER }, GUT],
  ['Stadtbild fehlt', { ...S(stadt, '{\n', '{\n  "häuser": "stadt",\n'), neu: { ...FINGER, 'stadt/FINGER_02.png': undefined } }, F + 'stadt/FINGER_02.png fehlt. FINGER hat 4 Bilder, FINGER_00.png bis FINGER_03.png'],
  ['Stadtbild falsche Größe', { ...S(stadt, '{\n', '{\n  "häuser": "stadt",\n'), neu: { ...FINGER, 'stadt/FINGER_01.png': pngP(90, 98) } }, F + 'stadt/FINGER_01.png ist 90 x 98 groß, im Spiel 96 x 98'],
  ['Stadtbild ohne Farbtabelle', { ...S(stadt, '{\n', '{\n  "häuser": "stadt",\n'), neu: { ...FINGER, 'stadt/FINGER_03.png': png(35, 76) } }, F + 'stadt/FINGER_03.png braucht eine Farbtabelle'],
  ['Stadtbild fremde Datei', { ...S(stadt, '{\n', '{\n  "häuser": "stadt",\n'), neu: { ...FINGER, 'stadt/FINGER_04.png': pngP(4, 4) } }, H + 'stadt/FINGER_04.png: gehört zu keinem Bild einer Stadt'],
  ['Stadtbilder Ordner fehlt', S(stadt, '{\n', '{\n  "häuser": "stadt",\n'), F + 'flomersheim.json: häuser: den Ordner stadt gibt es nicht'],
  ['NVF im Abenteuer', nur(KOPF, { 'MARBLESL.NVF': 'x' }), H + 'MARBLESL.NVF: Dateien des Spiels liest es nicht aus dem Abenteuer, nur PNG'],
  // ressourcen.json: Namen für Dateien, benutzt mit ressourcen.name
  ['Ressource unbenutzt', MU(start, '  icon ressourcen.pistole\n', ''), H + 'ressourcen.json, Zeile 2: ressourcen.pistole wird nirgends benutzt'],
  ['Ressource fehlt', MU('ressourcen.json', 'pistole_klein.png', 'pistole.png'), F + 'ressourcen.json, Zeile 2: bilder/pistole.png gibt es nicht'],
  ['Ressource mit Rückstrich', MU('ressourcen.json', '"bilder/pistole_klein.png"', '"bilder\\\\pistole_klein.png"'), GUT],
  ['Bild im Ordner ungenannt', { ...MU(start), neu: { 'bilder/alt.png': png(16, 16) } }, H + 'bilder/alt.png: ressourcen.json nennt das nicht, es bleibt ungenutzt'],
  ['icon mit Ordner', MU('ressourcen.json', '"bilder/pistole_klein.png"', '"bilder"'), F + 'start.abt, Zeile 24: icon: bilder ist ein Ordner, hier gehört eine PNG-Datei hin'],
  ['icon zu groß', { ...MU(start), neu: { 'bilder/pistole_klein.png': png(20, 20) } }, F + 'bilder/pistole_klein.png: '],
  ['icon ohne ressourcen', MU(start, 'icon ressourcen.pistole', 'icon "pistole.png"'), F + 'start.abt, Zeile 24: icon: hier gehört ein Name aus ressourcen.json hin, zum Beispiel ressourcen.bild'],
  ['Bild, Porträt und Karte aus ressourcen', nur(K11 + 'karte ressourcen.land\nbei zeit_tag\n  bild ressourcen.halle\n  gesicht ressourcen.wirt\n  bild_ende\n', R11), GUT],
  ['Bild aus ressourcen zu klein', { ...nur(K11 + 'karte ressourcen.land\nbei zeit_tag\n  bild ressourcen.halle\n  gesicht ressourcen.wirt\n  bild_ende\n', R11), neu: { ...R11, 'start.abt': K11 + 'karte ressourcen.land\nbei zeit_tag\n  bild ressourcen.halle\n  gesicht ressourcen.wirt\n  bild_ende\n', 'bilder/halle.png': png(100, 100) } }, F + 'bilder/halle.png: ist 100 x 100 groß, ein Ortsbild muss 208 x 135 sein'],
  ['ressourcen am falschen Platz', nur(K11 + 'karte ressourcen.land\nbei zeit_tag\n  bild ressourcen.halle\n  gesicht ressourcen.wirt\n  gib ressourcen.halle\n', R11), F + 'start.abt, Zeile 9: ressourcen.halle: ein Name aus ressourcen.json steht bei bild, gesicht, icon, karte und wände im Dungeon'],
  ['Truhe ohne Skript', G(start, 'truhe 0,10,11', 'truhe 0,9,11'), H + 'grab.json: Ebene 0, Feld 10,11: zu dieser Truhe steht nichts im Skript'], ['stelle auf der Säule', G(start, '  wände marmor ressourcen.wand\n', '  wände marmor ressourcen.wand\n  stelle 0,13,1\n    nichts\n'), 'stelle: das Feld 0,13,1 kann niemand betreten'],
  ['Weg versperrt', G(grab, '"#######.########",\n      "#####g#.##C#####"', '"################",\n      "#####g#.##C#####"'), H + 'grab.json, Zeile'],
  ['Treppe auf die Säule', G(grab, '"ziel": [1, 2, 1]', '"ziel": [1, 6, 3]'), F + 'grab.json: Treppe auf Feld 0,1,1: am Ziel 1,6,3 kann niemand stehen'],
  // Bildersatz einer Stadt: "häuser" im Stadtplan
  ['Stadtbilder ohne Ordner', S(stadt, '"plan"', '"häuser": "satz", "plan"'), F + 'flomersheim.json: häuser: den Ordner satz gibt es nicht'],
  ['Stadtbilder falscher Name', S(stadt, '"plan"', '"häuser": "Satz 1", "plan"'), F + 'flomersheim.json, Zeile 2: häuser: der Name eines Unterordners, nur Kleinbuchstaben, Ziffern und _'],
  ['Stadtbilder aus dem Skript', { ...S(start, '  plan "flomersheim"\n', '  plan "flomersheim"\n  häuser\n    wenn x = 3\n      zurück "satz"\n'), neu: { 'satz/FINGER_00.png': pngP(10, 10) } }, F + 'satz/FINGER_00.png ist 10 x 10 groß, im Spiel 166 x 121'],
  ['Stadtbilder zweimal', S(start, '  plan "flomersheim"\n', '  plan "flomersheim"\n  häuser\n    zurück ""\n  häuser\n    zurück ""\n'), F + 'start.abt, Zeile 20: häuser steht für diesen Ort schon da'],
  ['Stadtbilder fremde Datei', { ...S(stadt, '"plan"', '"häuser": "satz", "plan"'), neu: { 'satz/HAUS.NVF': '' } }, H + 'satz/HAUS.NVF: gehört zu keinem Bild einer Stadt'],
  // Kämpfe
  ['Gegner im Hindernis', G(grab, '"x": 9, "y": 12', '"x": 3, "y": 16'), 'Kampf 23: Gegner 1 steht auf 3,16 in einem Hindernis'], ['zwei Felder', G(grab, '"x": 9, "y": 12, "blick": "süd"', '"x": 4, "y": 16, "blick": "ost"'), 'Kampf 23: Gegner 1 ist zwei Felder lang, sein hinteres Feld 3,16 ist nicht frei'],
  ['Vorlage, Kampf ohne Plätze', V('start.abt'), GUT], ['Kampfplatz ohne Vorbild', V('keller.json', '"ap": 10,', '"ap": 10, "kampfplatz": "kampfplätze.land_frei",'), F + 'keller.json, Zeile 39: Kampf spinnen: helden fehlt, und für den Kampfplatz 3 kennt das Spiel keine passende Aufstellung'],
  ['Tür einschlagen über 127', V('keller.json', '"einschlagen": 15', '"einschlagen": 200'), H + 'keller.json, Zeile 36: Tür: einschlagen 200, das Spiel rechnet höchstens mit 127 und nimmt 127. So viel Körperkraft haben zwei Helden nie, einschlagen geht also nicht'],
  ['Tür schloss über 127', V('keller.json', '"schloss": 2', '"schloss": 128'), H + 'keller.json, Zeile 36: Tür: schloss 128, das Spiel rechnet höchstens mit 127 und nimmt 127. Die Probe gelingt dann fast nie'],
  ['zwanzig Wölfe', V('keller.json', '["monster.höhlenspinne_stufe_1", "monster.höhlenspinne_stufe_1"]', JSON.stringify(Array(20).fill('monster.grimwolf_stufe_1'))), GUT],
  // eigene Monster
  ['eigenes Monster im Kampf', { ...V('start.abt', 'dungeon keller "keller"', 'monster riesenspinne namen.witwe_alruna\n  wie monster.höhlenspinne_stufe_1\n  le 4W6+10\n  at 12\n  tp 2W6\n  genus weiblich\n\ndungeon keller "keller"'), neu: { 'keller.json': fs.readFileSync(WURZEL + '/abenteuer/vorlage/orte/keller.json', 'utf8').replace('["monster.höhlenspinne_stufe_1", "monster.höhlenspinne_stufe_1"]', '["monster.riesenspinne", "monster.höhlenspinne_stufe_1"]') } }, GUT],
  ['eigenes Monster ohne Vorbild', V('start.abt', 'dungeon keller "keller"', 'monster riesenspinne "Riesenspinne"\n  le 20\n\ndungeon keller "keller"'), F + 'start.abt, Zeile 86: monster.riesenspinne: es fehlt die Zeile wie, zum Beispiel wie monster.oger. Von ihm kommen Bild, Angriffe und Zauber'],
  ['eigenes Monster falsche Würfel', V('start.abt', 'dungeon keller "keller"', 'monster riesenspinne "Riesenspinne"\n  wie monster.oger\n  le 3W8\n\ndungeon keller "keller"'), F + 'start.abt, Zeile 88: le: das Spiel kennt nur W3, W4, W6 und W20'],
  ['eigenes Monster wie Gegenstand', V('start.abt', 'dungeon keller "keller"', 'monster riesenspinne "Riesenspinne"\n  wie gegenstände.seil\n\ndungeon keller "keller"'), F + 'start.abt, Zeile 87: wie: hier gehört ein Monster des Spiels hin, zum Beispiel monster.oger'],
  ['eigenes Monster Name des Spiels', V('start.abt', 'dungeon keller "keller"', 'monster oger "Oger"\n  wie monster.oger\n\ndungeon keller "keller"'), F + 'start.abt, Zeile 86: monster.oger gibt es schon im Spiel, bitte einen anderen Namen'],
  ['eigenes Monster Zeile unbekannt', V('start.abt', 'dungeon keller "keller"', 'monster riesenspinne "Riesenspinne"\n  wie monster.oger\n  gift 3\n\ndungeon keller "keller"'), F + 'start.abt, Zeile 88: in einem Monster gibt es nur wie, le, ae, mr, at, pa, rs, tp, ap, bp, genus und beute, nicht gift'],
  // Feste Ordner: orte/ Karten, allgemein/ Texte und Namen, andere/ Lösung und Tests, meta/ was die Werkzeuge schreiben
  ['Karte im Hauptordner', { von: 'vorlage', weg: ['orte/keller.json'], wie_geschrieben: true, neu: { 'keller.json': fs.readFileSync(WURZEL + '/abenteuer/vorlage/orte/keller.json', 'utf8') } }, F + 'orte/keller.json fehlt, die Karte von keller. Sie liegt im Ordner des Abenteuers, Karten gehören nach orte/'],
  ['Karte fehlt', { von: 'vorlage', weg: ['orte/keller.json'] }, F + 'orte/keller.json fehlt, die Karte von keller\n'],
  ['JSON im Hauptordner', { von: 'vorlage', wie_geschrieben: true, neu: { 'namen_alt.json': '{}' } }, H + 'namen_alt.json: hier liest das Spiel keine JSON-Dateien, sie gehört nach orte/'],
  ['namen.json in orte', { von: 'vorlage', wie_geschrieben: true, neu: { 'orte/namen.json': '{}' } }, H + 'orte/namen.json: gehört nach allgemein/'],
  ['tests.json in allgemein', { von: 'vorlage', wie_geschrieben: true, neu: { 'allgemein/tests.json': '{}' } }, H + 'allgemein/tests.json: gehört nach andere/'],
  ['Karte in allgemein', { von: 'vorlage', wie_geschrieben: true, neu: { 'allgemein/turm.json': '{}' } }, H + 'allgemein/turm.json: hier liest das Spiel nur texte_*.json'],
  ['Bild in orte', { von: 'vorlage', wie_geschrieben: true, neu: { 'orte/bild.png': '' } }, H + 'orte/bild.png: hier liest das Spiel nur JSON-Dateien'],
  ['Karte ungenutzt in orte', { von: 'vorlage', wie_geschrieben: true, neu: { 'orte/turm.json': '{}' } }, H + 'orte/turm.json: keine Zeile im Skript nennt diese Datei'],
  // genus, beute, feld als Wort
  ['genus falsch', nur(KOPF + 'gegenstand feuerauge "Feuerauge"\n  wie gegenstände.kristall\n  genus das\n'), F + 'start.abt, Zeile 7: genus: männlich, weiblich oder sächlich'],
  ['Beute kein Gegenstand', V('start.abt', '  beute gegenstände.amulett_einfach', '  beute monster.oger'), 'beute: hier gehört ein Gegenstand hin'],
  ['Beute mehrere', V('start.abt', '  beute gegenstände.amulett_einfach', '  beute gegenstände.amulett_einfach, gegenstände.heiltrank'), GUT],
  ['Feld mit unbekanntem Namen', V('keller.json', '"feld": "spinnen"', '"feld": "spinne"'), 'das Feld "spinne" steht nicht in felder'],
  ['Feld in der Wand', V('keller.json', '"5,2": "spinnen"', '"0,0": "spinnen"'), 'felder: 0,0 liegt in einer Wand'],
  ['Eine Ebene: auch Ebene,x,y', V('keller.json', '"5,2": "spinnen"', '"0,5,2": "spinnen"'), GUT],
  ['Eine Ebene: [x, y] bei feld', V('keller.json', '"feld": [9, 5]', '"feld": [0, 9, 5]'), GUT],
  ['Lage mit Ebene, die es nicht gibt', V('keller.json', '"feld": [9, 5]', '"feld": [1, 9, 5]'), 'das Feld 1,9,5 gibt es nicht'],
  ['Skript: x,y bei einer Ebene', V(start, '  stelle spuren einmal', '  stelle 8,7 einmal'), 'das Feld spuren bewirkt nichts'],
  ['Skript: eingang x,y, blick', V(start, '  eingang eingang, nord', '  eingang 8,9, nord'), 'das Feld eingang bewirkt nichts'],
  ['Skript: eingang ohne Blick', V(start, '  eingang eingang, nord', '  eingang 8,9'), 'eingang: hier fehlt die Blickrichtung, zum Beispiel eingang 8,9, nord'],
  ['Truhe: geld mit dukaten()', V(start, 'geld dukaten(1)', 'geld dukaten(3)'), GUT],
  ['Truhe: geld mit dukaten(name)', V(start, 'geld dukaten(1)', 'geld dukaten(auftrag)'), 'in der Klammer steht eine feste Zahl oder ein Würfel, zum Beispiel dukaten(2)'],
  ['Feld mit Namen bei kartenfeld_setze', V(start, 'kartenfeld_setze geheimwand,', 'kartenfeld_setze keller.geheimwand,'), GUT],
  ['Feld mit Namen: unbekannt', V(start, 'kartenfeld_setze geheimwand,', 'kartenfeld_setze geheimwandx,'), 'unbekannt: geheimwandx'],
  ['Feld mit Namen bei springe und versetze_stadt', V(start, '      ausgabe texte.tafel_richtig', '      ausgabe texte.tafel_richtig\n      wenn kartenfeld(schatz) = kartenarten.truhe\n        springe tafel, nord\n      sonst\n        dungeon_verlassen\n        versetze_stadt dorf, dorf.brunnen, nord'), GUT],
  ['Kampf: fluchtblick ohne flucht', V('keller.json', '"feld": "spinnen",', '"feld": "spinnen", "fluchtblick": "süd",'), 'fluchtblick ohne flucht: entweder beide oder keins'],
  ['Kampf: flucht weiter weg ohne Blick', V('keller.json', '"flucht": "vor_der_mutter",', '"flucht": [8, 8],'), 'fluchtblick fehlt: flucht ist kein Nachbarfeld des Kampfs'],
  ['Kampf: flucht weiter weg mit Blick', V('keller.json', '"flucht": "vor_der_mutter",', '"flucht": [8, 8], "fluchtblick": "nord",'), 'das Feld vor_der_mutter bewirkt nichts'],
  ['zurück 1 im Gebäude', V('start.abt', '        bleibt_draußen', '        zurück 1'), 'im Gebäude steht zurück ohne Wert: die Gruppe geht hinein. Soll sie vor dem Haus bleiben, heißt die Zeile bleibt_draußen'],
  ['bleibt_draußen außerhalb', V('start.abt', 'bei neues_spiel\n', 'bei neues_spiel\n  bleibt_draußen\n'), 'bleibt_draußen gibt es nur in einem Block gebäude'],
  ['Ausgang mit Treppe zugleich', V('keller.json', '"türen": [', '"treppen": [{"feld": "treppe", "bild": "nord", "ziel": [8, 9], "zielblick": "nord"}],\n  "türen": ['), 'ist in felder ein Ausgang und führt aus dem Dungeon'],
  ['Treppe ohne Eintrag', V('keller.json', '"art": "ausgang"}', '"art": "treppe_hinauf"}'), 'eine Treppe braucht einen Eintrag in treppen (zu einer anderen Ebene) oder in felder die art ausgang (hinaus)'],
  ['Ausgang und Zeile ausgang', V('start.abt', '  wände stein\n', '  wände stein\n  ausgang treppe\n'), GUT],
  ['bilder im Dungeon alt', V('start.abt', '  wände stein\n', '  bilder stein\n'), 'bilder heißt im Dungeon jetzt wände: wände stein'],
  ['Kampfplatz unbekannt', V('keller.json', '"kampfplätze.dungeon_gewölbe"', '"kampfplätze.keller"'), 'kampfplatz "kampfplätze.keller" gibt es nicht. Möglich: eine Nummer von 1 bis 251 oder ein Name mit kampfplätze. davor'],
  ['Kampfplatz als Nummer', V('keller.json', '"kampfplätze.dungeon_gewölbe"', '127'), GUT], ['Kampfplatz 0', V('keller.json', '"kampfplätze.dungeon_gewölbe"', '0'), 'kampfplatz: 1 bis 251 oder ein Name wie kampfplätze.dungeon_raum'],
  ['Gegner ohne Gruppe', V('keller.json', '"gegner": ["monster.spinnenmutter"]', '"gegner": ["spinnenmutter"]'), 'monster: "spinnenmutter" heißt wie im Skript "monster.spinnenmutter"'],
  ['Feld ohne Wirkung', V('keller.json', '"11,4": "mutter",', '"11,4": "mutter", "1,1": "frei",'), H + 'keller.json, Zeile 33: das Feld frei bewirkt nichts: kein stelle oder truhe im Skript und kein "feld" in der Karte nennt es'],
  ['zahl nie benutzt', V(start, 'version 1\n', 'version 1\nzahl preis = 20\n'), H + 'start.abt, Zeile 7: zahl preis wird nie benutzt'],
  ['Monster ohne Kampf', V('keller.json', '"gegner": ["monster.spinnenmutter"]', '"gegner": ["monster.höhlenspinne_stufe_1"]'), 'kämpft nirgends: kein Kampf nennt es'],
  ['marken heißt jetzt felder', V('keller.json', '"felder": {', '"marken": {'), 'marken heißt jetzt felder, die Art steht dort in art statt in feld'],
  ['Feld mit Lage in der Stadt', V('dorf.json', '"felder": {', '"felder": {\n    "3,4": "markt",'), 'das Feld markt bewirkt nichts'],
  ['art als Zeichen', V('keller.json', '"art": "truhe"', '"art": "C"'), 'felder: art ist eins dieser Wörter: gang, tür, säule, truhe, geheimwand, treppe_hinab, treppe_hinauf, ausgang, ausgang_hinab, nicht "C"'],
  ['Kampf ungenutzt', { ...G(start), neu: { 'kaempfe.json': fs.readFileSync(path.join(WURZEL, 'docs/dsa-script/daten.md'), 'utf8').match(/```json\n(\{\s*"kämpfe"[\s\S]*?)```/)[1] } }, H + 'kaempfe.json, Zeile 3: Kampf skelette hat kein feld, und das Skript beginnt ihn nie'],
  // Schreibweisen, die nahe liegen und trotzdem falsch sind (seit 22.12.2026)
  ['Vergleich ==', zeile('wenn stufe(0) == 1\n    nichts'), '== gibt es nicht. Verglichen wird mit einem einzelnen ='],
  ['&&', zeile('wenn 1 && 1\n    nichts'), '& gibt es nicht. Schreib und'],
  ['||', zeile('wenn 1 || 1\n    nichts'), '| gibt es nicht. Schreib oder'],
  ['!', zeile('wenn !1\n    nichts'), '! gibt es nicht. Schreib nicht'],
  ['<>', zeile('wenn 1 <> 2\n    nichts'), 'Ungleich ist !='],
  ['Doppelpunkt', zeile('wenn 1:\n    nichts'), 'hier gehört kein Doppelpunkt hin'],
  ['dann', zeile('wenn 1 dann\n    nichts'), 'dann braucht es nicht'],
  ['and', zeile('wenn 1 and 1\n    nichts'), 'and gibt es nicht. Schreib und'],
  ['+=', zeile('x = 1\n  x += 1'), '+= gibt es nicht. Schreib zum Beispiel x = x + 1'],
  ['//', zeile('nichts // so'), 'Ein Kommentar beginnt mit #'],
  ['Semikolon', zeile('nichts;'), 'ein ; braucht es nicht'],
  ['Anführungszeichen', zeile('ausgabe „Hallo“'), 'Texte stehen in geraden doppelten Anführungszeichen'],
  ['Kommazahl', zeile('x = 1.5'), 'nur ganze'],
  ['if', zeile('if 1\n    nichts'), 'if gibt es nicht. Schreib wenn'],
  ['else', zeile('wenn 1\n    nichts\n  else\n    nichts'), 'else gibt es nicht. Schreib sonst'],
  ['ja', zeile('wenn ja\n    nichts'), 'ja gibt es nicht. Schreib wahr'],
  ['gleich()', zeile('wenn gleich(eingabe_text(), "A")\n    nichts'), 'Texte vergleicht man mit ='], ['Eingabe mit =', zeile('wenn eingabe_text() = "Rabe"\n    nichts'), 'In Ordnung, 0 Hinweise'],
  ['Eingabe exakt', zeile('wenn exakt_gleich(eingabe_text(), "Rabe")\n    nichts'), 'Schreib = statt exakt_gleich'], ['Eingabe exakt groß', zeile('wenn exakt_gleich(eingabe_text(), "RABE")\n    nichts'), 'In Ordnung, 0 Hinweise'],
  ['verbinde()', zeile('ausgabe verbinde("a", "b")'), 'Texte verbindet man mit +'],
  ['nimm', zeile('nimm 0, gegenstände.seil, 1'), 'nimm gibt es nicht. Einem Helden nimmt nimm_held'],
  ['nimm_gruppe mit Platz', zeile('nimm_gruppe plätze.kopf'), 'hier gehört ein Name mit gegenstände. hin'], ['nimm_held mit platz_von', zeile('nimm_held 0, platz_von(0, gegenstände.seil)'), 'platz_von() braucht es hier nicht'],
  ['nimm_held', zeile('nimm_held 0, gegenstände.seil'), 'In Ordnung'],
  ['Name ohne Gruppe', zeile('gib seil'), 'unbekannt: seil. Meinst du gegenstände.seil?'],
  ['Probe allein', zeile('wenn talentprobe(0, talente.klettern, 0) und nicht eigenschaftsprobe(0, eigenschaften.mut, 0)\n    nichts'), 'In Ordnung, 0 Hinweise'],
  ['Probe >= 0', zeile('wenn zauberprobe(0, zauber.odem_arcanum, 0) >= 0\n    nichts'), 'trifft immer oder nie zu'],
  ['nimm_held, Platz in Variable', zeile('p = plätze.rucksack_1\n  nimm_held 0, p + 1'), 'nimm_held: hier steht die Nummer eines Platzes'],
  ['nimm_held, Plätze gezählt', zeile('für i von 0 bis 22\n    nimm_held 0, i'), 'nimm_held: hier steht die Nummer eines Platzes'], ['gib, Plätze gezählt', zeile('für i von plätze.kopf bis plätze.füße\n    gib i'), 'gib: hier steht die Nummer eines Platzes'],
  ['nimm_held, platz_von in Variable', zeile('p = platz_von(0, gegenstände.seil)\n  nimm_held 0, p'), 'nimm_held: hier steht die Nummer eines Platzes'],
  ['nimm_held, Gegenstand vom Platz', zeile('held = 0\n  für i von plätze.rucksack_1 bis plätze.rucksack_16\n    nimm_held held, held.gepäck[i]\n  p = plätze.kopf\n  wenn held.gepäck[p] = gegenstände.seil\n    p = gegenstände.seil\n    nimm_held held, p\n  ohne(gegenstände.seil)\n\nfunktion ohne(was)\n  nimm_held 0, was'), 'In Ordnung, 0 Hinweise'],
  ['nimm_held, Platz an eine Funktion', zeile('ohne(gegenstände.seil)\n  ohne(plätze.kopf)\n\nfunktion ohne(was)\n  nimm_held 0, was'), H + 'start.abt, Zeile 7: ohne bekommt hier die Nummer eines Platzes'],
  ['nimm_held, Platz im Merker', zeile('wo = plätze.kopf\n  nimm_held 0, wo', 'merker wo\n'), H + 'start.abt, Zeile 8: wo bekommt auch die Nummer eines Platzes'],
  ['nimm_held mit Platz', zeile('nimm_held 0, plätze.kopf\n  wenn nimm_held(0, plätze.rucksack_1, 1) und nimm_held(0, gegenstände.seil)\n    nichts'), 'In Ordnung, 0 Hinweise'], ['nimm_held mit Zahl', zeile('nimm_held 0, 5, 1'), 'hier geht keine Zahl, nur ein Name wie gegenstände.'],
  ['Probe = 1', zeile('wenn talentprobe(0, talente.klettern, 0) = 1\n    nichts'), 'In Ordnung, 0 Hinweise'],
  ['Probe > 0', zeile('wenn talentprobe(0, talente.klettern, 0) > 0\n    nichts'), 'In Ordnung, 0 Hinweise'],
  ['Nahkampftalent', zeile('wenn talentprobe(0, talente.schwerter, 0) > 0\n    nichts'), 'die Probe misslingt immer'],
  ['Suche allein', zeile('wenn besitzer(gegenstände.seil)\n    nichts'), 'Schreib besitzer(...) >= 0'],
  ['Suche > 0', zeile('wenn besitzer(gegenstände.seil) > 0\n    nichts'), '0 ist der erste'],
  ['platz_von allein', zeile('wenn platz_von(0, gegenstände.seil)\n    nichts'), 'Schreib platz_von(...) >= 0'],
  ['frage allein', zeile('wenn frage("A", "B", "C")\n    nichts'), 'oder nimm janein()'],
  ['frage = 3', zeile('wenn frage("A", "B", "C") = 3\n    nichts'), 'hat hier nur 2 Antworten'],
  ['dialog ohne Gesicht', zeile('dialog "Wirt", "A", "B"'), 'zuerst steht mit_gesicht oder ohne_gesicht'],
  ['zeit nackt', zeile('zeit 5'), 'eine Minute hat 90'],
  ['zeit_bis nackt', zeile('zeit_bis 8'), 'schreib zeit_bis stunden(8)'],
  ['Text und Zahl vergleichen', zeile('wenn eingabe_text() = 5\n    nichts'), 'das ist nie gleich'],
  ['Text minus', zeile('y1 = "a" - 1'), 'mit Texten kann man nicht rechnen'],
  ['Text als Bedingung', zeile('wenn eingabe_text()\n    nichts'), 'ein Text allein ist keine Bedingung'],
  ['Text zu lang am Rand', zeile('ausgabe "Hallo " + name(0)'), 'In Ordnung'],
  ['Zahl als Text', zeile('ausgabe geld()'), 'hier wird ein Text gebraucht, keine Zahl'],
  ['Text statt Gegenstand', zeile('gib "seil"'), 'hier gehört ein Name wie gegenstände.name hin, kein Text'],
  ['Bild als Datei', zeile('bild "bilder/x.png"'), 'Eigene Bilder bekommen ihn in ressourcen.json'],
  ['Befehl ohne Wert', zeile('y1 = ausgabe("A")'), 'liefert keinen Wert'],
  ['Fassung 1.0', nur(KOPF.replace('0.9', '1.0')), 'dieses Spiel kann 0.9'],
  ['funktion ohne Klammern', nur(KOPF + 'funktion f\n  nichts\n'), 'funktion f braucht Klammern'],
  ['Befehl außerhalb', nur(KOPF + 'ausgabe "A"\n'), 'steht nicht in einem Block'],
  ['kein Folgefehler', nur(KOPF + 'bei zeit_tag\n  wenn 1\n    gibb 3\n  wenn 1\n    stufx 3\n'), 'Meinst du gib?\n  Fehler: start.abt, Zeile 9: unbekannt: stufx'],
  ['Kampf ohne Nummer und Name', V('keller.json', '"name": "spinnen",', ''), 'ein Kampf braucht einen "name"'],
  ['Kampf: Name falsch', V('keller.json', '"name": "spinnen",', '"name": "Die Spinnen",'), 'der Name eines Kampfs besteht aus kleinen Buchstaben'],
  ['Kampf: Name doppelt', V('keller.json', '"name": "spinnen",', '"name": "spinnenmutter",'), 'den Kampf spinnenmutter gibt es schon in'],
  ['Kampf: Name unbekannt', V(start, 'kämpfe.spinnenmutter', 'kämpfe.spinnenmuter'), 'Meinst du kämpfe.spinnenmutter?'],
  ['Kampf: Name und Nummer', V('keller.json', '"name": "spinnenmutter",', '"name": "spinnenmutter", "nummer": 1,'), 'seitdem haben sich geändert: Kämpfe'],
  ['Kampf ohne ap', V('keller.json', '      "ap": 10,\n', ''), GUT],
  ['Truhe: Geld gewürfelt', V(start, 'geld dukaten(1)', 'geld dukaten(1W6) + silber(5) + 2W6 - 1'), GUT],
  ['Truhe: zu viele Würfe', V(start, 'geld dukaten(1)', 'geld 1W6 + 1W6 + 1W6 + 1W6 + 1W6 + 1W6 + 1W6'), 'höchstens 6 verschiedene Würfe'],
  ['Dungeon mit hoher Nummer', nur(KOPF + 'dungeon 16 "x"\n  eingang 1,1, nord\n  ausgang 1,2\n'), 'dungeon: 1 bis 15'],
  ['Dungeon mit Riesennummer', nur(KOPF + 'dungeon 100000000 "x"\n  eingang 1,1, nord\n'), 'dungeon: 1 bis 15'],
  ['Feld neben der Karte', V('keller.json', '"felder": {', '"felder": {"4294967295,2": "daneben", '), F + 'keller.json'],
  ['Würfel mit 0 Seiten', zeile('wert = 1W0'), 'einen Würfel mit 0 Seiten gibt es nicht'],
  ['viele lange Texte ohne Übersetzung', nur(KOPF, { 'texte_de.json': LANGE_TEXTE, ...Object.fromEntries(['en', 'fr', 'es', 'it', 'nl', 'da', 'sv', 'no'].map(s => [`texte_${s}.json`, '{\n}\n'])) }), '25 Texte noch nicht übersetzt'],
  ['Dungeon ohne Ausgang', V('keller.json', '{"name": "treppe", "art": "ausgang"}', '"treppe"'), 'aus diesem Dungeon führt nichts hinaus'],
];
export function pruefung() {
  FAELLE.push(...OHNE_WEG);
  const ordner = fs.mkdtempSync(path.join(os.tmpdir(), 'dsa-pruefung-')), ziele = FAELLE.map((_, i) => path.join(ordner, 'fall' + i)); let schlecht = 0;
  const melde = (name, ...t) => { schlecht++; console.log(`FEHLER ${name}:\n  ${t.join('\n  ')}`); };
  FAELLE.forEach(([name, f], i) => {
    if (f.von) fs.cpSync(path.join(WURZEL, 'abenteuer', f.von), ziele[i], { recursive: true }); else fs.mkdirSync(ziele[i]);
    for (const n of f.weg ?? []) fs.rmSync(path.join(ziele[i], n));
    for (const [n, t] of Object.entries(f.neu ?? {})) { if (t === undefined) continue; const d = path.join(ziele[i], f.wie_geschrieben ? n : IM(n)); fs.mkdirSync(path.dirname(d), { recursive: true }); fs.writeFileSync(d, t); }
    if (f.tausch?.length) { const d = path.join(ziele[i], IM(f.datei)), t = fs.readFileSync(d, 'utf8').replaceAll('\r\n', '\n'), [a, b, ...weitere] = f.tausch; if (!t.includes(a)) melde(name, 'Vorlage nicht gefunden: ' + a); let neu = t.replace(a, b); for (let k = 0; k < weitere.length; k += 2) neu = neu.replaceAll(weitere[k], weitere[k + 1]); fs.writeFileSync(d, neu); }   // weitere Paare: überall
  });
  const r = spawnSync(process.execPath, [path.join(WURZEL, 'abenteuer/pruefen.mjs'), ...ziele], { encoding: 'utf8', maxBuffer: 1 << 26 }), teile = r.stdout.split(/^fall\d+$/m).slice(1);
  if (teile.length !== FAELLE.length) melde('Werkzeug', r.stderr.slice(0, 2000) || `${teile.length} Ergebnisse`);
  FAELLE.forEach(([name, , soll], i) => { if (!(/(^|[\s(„"])(orte|allgemein|andere|meta)\//m.test(soll) ? teile[i] : OHNE_ORDNER(teile[i]))?.includes(soll)) melde(name, 'soll: ' + soll, 'ist:  ' + teile[i]?.trim().slice(0, 600)); });
  for (const i of [0, 1]) if (spawnSync(process.execPath, [path.join(WURZEL, 'abenteuer/pruefen.mjs'), ziele[i]]).status !== 1 - i) melde('Rückgabewert', FAELLE[i][0]);
  fs.rmSync(ordner, { recursive: true, force: true });
  console.log(`Prüfung: ${FAELLE.length} Fälle ${schlecht ? 'NICHT ' : ''}BESTANDEN`); process.exitCode = schlecht ? 1 : 0;
}
