// Neu laden im laufenden Spiel (F9): node test/abenteuer/pruefe.mjs --neuladen
// Spielt die alte Fassung aus umstellung/ bis zum Hebel, legt die neue Fassung in den Ordner und lädt neu. Danach muss alles
// so sein wie nach Speichern und Laden mit der neuen Fassung (umstellung.mjs). Dazu: ein Fehler im Skript lässt die alte Fassung weiterlaufen.
import { volle_platte } from './helden.mjs';
import fs from 'node:fs';
const HOCH = 0x48, LINKS = 0x4b, RECHTS = 0x4d, SYMBOL7 = 135;
export async function neuladen(lade, laufzeitfehler, ordner_alt, ordner_neu) {
  let schlecht = 0; const gleich = (was, ist, soll) => { if (String(ist) !== String(soll)) { schlecht++; console.log(`FEHLER ${was}: ${ist} statt ${soll}`); } };
  const { M } = await lade(ordner_alt), log = [], wert = n => M._spiel_wert(M.stringToNewUTF8(n));
  M.spieler = (kopf, liste) => { log.push(kopf.replace(/@/g, ' ')); if (!liste.length) return 0; return liste[0] === 'NEU BEGINNEN' ? 2 : 1; };
  const art = () => wert('dungeon_nr') ? 0 : 3, tun = k => M._spiel_tun(art(), k), wo = () => ['dungeon_nr', 'x', 'y'].map(wert);
  const geh = (...r) => { for (const b of r) { for (let i = 0; i < 4 && wert('blick') !== b; i++) tun((b - wert('blick') + 4) % 4 === 3 ? LINKS : RECHTS); tun(HOCH); tun(0); } };
  const feld = (x, y) => M.HEAPU8[M._spiel_karte() + y * 16 + x] >> 4;
  const ZIEL = '/spiel/ABENTEUER/', hinein = (o, u = '') => { for (const f of fs.readdirSync(o + u)) { const p = `${o}${u}/${f}`; if (fs.statSync(p).isDirectory()) { try { M.FS.mkdir(ZIEL + (u ? u.slice(1) + '/' : '') + f); } catch { /* da */ } hinein(o, `${u}/${f}`); } else M.FS.writeFile(ZIEL + (u ? u.slice(1) + "/" : "") + f, fs.readFileSync(p)); } };   // mit Unterordnern (orte/)
  const neu_laden = () => { log.length = 0; M._spiel_tun(8, 0); tun(0); return M.UTF8ToString(M._neuladen_meldung()); };
  const N = 0, O = 1, S = 2, W = 3;

  tun(0); gleich('Beginn auf der Marke', wo(), [0, 6, 6]); geh(N); gleich('stelle', [wert('schluessel'), wert('gold')], [70000, 6]);
  gleich('unverändert neu geladen', neu_laden(), ''); gleich('Lage und Merker bleiben', [wo(), wert('schluessel'), wert('gold')], [0, 6, 5, 70000, 6]);
  geh(S, N); gleich('einmal gilt nach dem Neuladen weiter', wert('schluessel'), 70000);
  geh(N, N); geh(O); geh(N, N, N, N, N, W, W, W); tun(SYMBOL7); if (feld(2, 1) === 1) tun(SYMBOL7); geh(W, W, S, S, S, S);
  gleich('am Hebel', wo(), [1, 1, 5]); gleich('Wand offen, Tür offen', [feld(2, 3), feld(2, 1)], [0, 2]);

  // Merker lassen sich nicht nach TEMP schreiben: nicht neu laden, sonst käme ein alter Stand zurück
  { const auf = volle_platte(M.FS, /PHEX2\.LTX/); gleich('volle Platte: Meldung', /TEMP/.test(neu_laden()), true); auf(); for (const z of [...laufzeitfehler]) if (/TEMP|PHEX2|die Merker lassen/.test(z)) laufzeitfehler.delete(z);
    gleich('volle Platte: Merker bleiben', [wo(), wert('schluessel'), wert('gold')], [1, 1, 5, 70000, 6]); }

  // Fehler im Skript: die alte Fassung läuft weiter, die Meldung nennt Datei und Zeile
  const start = fs.readFileSync(`${ordner_neu}/start.abt`, 'utf8');
  hinein(ordner_neu); M.FS.writeFile(ZIEL + 'start.abt', start + '\nbei ort_betreten 1\n    unbekannter_befehl 3\n');
  const f = neu_laden(); for (const z of [...laufzeitfehler]) if (z.includes('start.abt, Zeile')) laufzeitfehler.delete(z);   // gewollt
  gleich('Fehler gemeldet', /start\.abt, Zeile \d+/.test(f), true); gleich('Fehler im Spiel gezeigt', log.some(z => z.includes('NEU LADEN GEHT NICHT')), true);
  gleich('nach dem Fehler: Lage und Merker der alten Fassung', [wo(), wert('schluessel'), wert('gold')], [1, 1, 5, 70000, 6]);
  gleich('nach dem Fehler: alte Karte', [feld(2, 3), feld(2, 1)], [0, 2]);

  // Die neue Fassung: wie Speichern und Laden mit ihr (umstellung.mjs)
  M.FS.writeFile(ZIEL + 'start.abt', start);
  gleich('neue Fassung neu geladen', neu_laden(), '');
  gleich('umgestellte Merker', [wert('tor_offen'), wert('kupfer'), wert('besuche')], [70001, 622, 7]);
  gleich('Feld ist jetzt Wand, also zum Eingang', wo(), [2, 6, 6]); gleich('neue Karte mit altem Zustand', [feld(2, 3), feld(2, 1), feld(1, 5), feld(10, 4)], [0, 2, 15, 0]);
  geh(S); gleich('Rückweg aus dem alten Stand', [wo(), wert('ort')], [0, 6, 3, 2]); geh(S, S); gleich('einmal gilt weiter', [wo(), wert('besuche')], [0, 6, 5, 7]);
  gleich('noch einmal neu geladen, nicht noch einmal umgestellt', [neu_laden(), wert('tor_offen'), wo()], ['', 70001, 0, 6, 5]);
  for (const f of laufzeitfehler) { schlecht++; console.log(f); }
  console.log(`Neu laden: ${schlecht ? 'NICHT ' : ''}BESTANDEN`); process.exitCode = schlecht ? 1 : 0;
}
