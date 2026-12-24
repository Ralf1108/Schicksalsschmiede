// Wie oft nennt ein Abenteuer Talente, Zauber und Eigenschaften? Teil von pruefen.mjs, Aufruf: pruefen.mjs --nutzung <Ordner>
// Die Zeilen "Nutzung: talente.x datei zeile befehl" schreibt die Prüfung (skript_nutzung() in Nativ/abenteuer/skript.c).
// Gezählt werden Stellen im Skript, nicht wie oft sie beim Spielen laufen. Ein Talent, das nur als Zahl oder in einer Variablen steht, fehlt.
const NODE = typeof process !== 'undefined' && !!process.versions?.node;   // auch im Browser-Editor geladen, dort nur nutzungDaten und nutzungText
const fs = NODE ? (await import('node:fs')).default : null, path = NODE ? (await import('node:path')).default : null;


// Was das Grundspiel selbst damit macht, außerhalb der Abenteuer. Geprüft im Quelltext (Quelle/, ohne die Dateien der Schicksalsklinge).
const KAMPF = 'Kampf';
const TALENTE = {
  waffenlos: KAMPF, hiebwaffen: KAMPF, stichwaffen: KAMPF, schwerter: KAMPF, aexte: KAMPF, speere: KAMPF, zweihaender: KAMPF, schusswaffen: KAMPF, wurfwaffen: KAMPF,
  heilen_gift: 'Talent anwenden: Gift heilen', heilen_wunden: 'Talent anwenden: Wunden heilen', heilen_krankheiten: 'Talent anwenden: Krankheiten heilen',
  akrobatik: 'Talent anwenden in der Stadt', musizieren: 'Talent anwenden in der Stadt', falschspiel: 'Talent anwenden in der Taverne',
  taschendiebstahl: 'Talent anwenden beim Händler, misslungen ist das Geld weg', alchimie: 'Tränke nach Rezept brauen',
  feilschen: 'Preise beim Händler', zechen: 'Trinken in der Taverne', pflanzenkunde: 'Kräuter suchen im Lager',
  wildnisleben: 'Jagen und Vorräte im Lager', faehrtensuchen: 'Jagen im Lager', schloesser: 'Türen im Dungeon, Truhen',
  sinnesschaerfe: 'Taschendiebe auf der Straße bemerken', verstecken: 'Einbruch in Bürgerhäuser', orientierung: 'Karte in dunklen Dungeons',
  sprachen: 'Orkdokument lesen',
};
// Zauber: Spalte "wo" der Zaubertabelle des Originals (Quelle/datseg.c, g_spell_descriptions): -1 außerhalb des Kampfs, 0 beides, 1 nur im Kampf.
// Ob ein Zauber außerhalb des Kampfs auch etwas bewirkt, sagt die Tabelle nicht. Fest geprüft sind nur die Einträge in ZAUBER_EXTRA.
const WO = { abvenenum_pest_und_galle: -1, adler_wolf_und_hammerhai: -1, adleraug_und_luchsenohr: 0, aeolitus_windgebraus: -1, analues_arcanstruktur: -1, arcano_psychostabilis: 1, armatrutz: 1, axxeleratus_blitzgeschwind: 1, balsam_salabunde: 0, band_und_fessel: 1, bannbaladin: 1, beherrschung_brechen: 0, blitz_dich_find: 1, boeser_blick: 1, brenne_toter_stoff: -1, ch_steigern: 0, chamaelioni_mimikry: 1, claudibus_clavistibor: -1, destructibo_arcanitas: 0, dunkelheit: 1, duplicatus_doppelpein: 1, ecliptifactus: 1, eigenschaften_seid_gelesen: 1, eisenrost_und_gruener_span: 1, elementare_beschwoeren: -1, exposami_creatur: 1, feuerbann: 0, ff_steigern: 0, flim_flam_funkel: -1, foramen_foraminor: -1, fulminictus_donnerkeil: 1, furor_blut_und_sulphurdampf: -1, gardianum_paradei: 1, ge_steigern: 0, geister_austreiben: -1, geister_beschwoeren: -1, grosse_gier: 1, grosse_verwirrung: 1, harmlose_gestalt: -1, hartes_schmelze: -1, heptagon_und_kroetenei: -1, herr_ueber_das_tierreich: 1, hexenblick: -1, hexenknoten: 1, hexenspeichel: 0, horriphobus: 1, ignifaxius_flammenstrahl: 1, illusionen_zerstoeren: 1, in_see_und_fluss: -1, in_steigern: 0, kk_steigern: 0, kl_steigern: 0, klarum_purum_kraeutersud: 0, kraehenruf: 1, magischer_raub: -1, motoricus_motilitich: -1, mu_steigern: 0, mutabili_hybridil: 0, nekropathia_modernd_leich: -1, nihilatio_gravitas: -1, odem_arcanum: -1, paralue_paralein: 1, penetrizzel_holz_und_stein: -1, plumbumbarum_und_narretei: 1, radau: 1, respondami_veritar: -1, ruhe_koerper_ruhe_geist: -1, saft_kraft_monstermacht: 1, salander_mutanderer: 1, sanftmut: 1, scharfes_auge_und_sichre_hand: 1, sensibar_wahr_und_klar: -1, silentium_silentille: -1, skelettarius_kryptaduft: 1, solidirid_farbenspiel: -1, somnigravis_tausendschlaf: 1, spurlos_trittlos_faehrtenlos: -1, sturmgebruell_besaenftge_dich: -1, tiere_besprechen: 0, transversalis_teleport: -1, ueber_eis_und_ueber_schnee: -1, verwandlung_beenden: 0, visibili_vanitar: 0, weiches_erstarre: -1, zwingtanz: 1 };
const ZAUBER_EXTRA = { foramen_foraminor: 'Türen im Dungeon', sanftmut: 'Tollwut eines Helden', flim_flam_funkel: 'Licht im Dungeon' };
const EIGENSCHAFTEN = { charisma: 'Talent- und Zauberproben, Herberge und Händler', mut: 'Talent- und Zauberproben, Kampf' };   // aberglaube bis jähzorn: schlechte Eigenschaften, kein fester Eintrag
const ALLE_TALENTE = [...Object.keys(TALENTE), 'abrichten', 'alte_sprachen', 'bekehren', 'betoeren', 'fahrzeuge', 'fesseln', 'gassenwissen', 'gefahrensinn', 'geographie', 'geschichte', 'goetter_kulte', 'klettern', 'koerperbeherrschung', 'kriegskunst', 'lesen', 'luegen', 'magiekunde', 'menschenkenntnis', 'reiten', 'schaetzen', 'schleichen', 'schwimmen', 'selbstbeherrschung', 'tanzen', 'tierkunde'];

// Basistalente: braucht jede Gruppe beim Wandern über die Karte und in Dungeons, egal welches Abenteuer. Ausgewählt nach der Zählung in der Schicksalsklinge und dem Grundspiel
// wer: wer meist würfelt, gezählt in der Schicksalsklinge und im Grundspiel. "erster Held" heißt: an die Spitze der Gruppe stellen, wer es gut kann
export const BASIS = {
  wildnisleben: { wo: 'Reise', wer: 'erster Held' }, orientierung: { wo: 'Reise', wer: 'erster Held' }, pflanzenkunde: { wo: 'Reise', wer: 'erster Held' },
  faehrtensuchen: { wo: 'Reise', wer: 'erster Held' }, sinnesschaerfe: { wo: 'Reise und Dungeon', wer: 'erster Held' }, schloesser: { wo: 'Dungeon', wer: 'erster Held' },
  klettern: { wo: 'Reise und Dungeon', wer: 'jeder Held' }, schleichen: { wo: 'überall', wer: 'jeder Held' }, gefahrensinn: { wo: 'Dungeon', wer: 'jeder Held' },
  heilen_wunden: { wo: 'Lager', wer: 'gewählter Held' },
};

export const GRUNDSPIEL = {
  talente: Object.fromEntries(ALLE_TALENTE.map(t => [t, TALENTE[t] ?? ''])),
  zauber: Object.fromEntries(Object.entries(WO).map(([z, w]) => [z, [ZAUBER_EXTRA[z], w < 0 ? 'außerhalb des Kampfs' : w ? 'nur im Kampf' : 'im Kampf und außerhalb'].filter(Boolean).join(', ')])),
  eigenschaften: Object.fromEntries(['mut', 'klugheit', 'charisma', 'fingerfertigkeit', 'gewandtheit', 'intuition', 'koerperkraft', 'aberglaube', 'hoehenangst', 'raumangst', 'goldgier', 'totenangst', 'neugier', 'jaehzorn'].map(e => [e, EIGENSCHAFTEN[e] ?? (['klugheit', 'fingerfertigkeit', 'gewandtheit', 'intuition', 'koerperkraft'].includes(e) ? 'Talent- und Zauberproben' : '')])),
};

// zeilen: "talente.klettern dateien.abt 12 talentprobe". Ergebnis: Daten für nutzung.json, Übersicht als Text, Hinweis, wenn nutzung.json veraltet ist
export function nutzungDaten(zeilen) {
  const daten = { hinweis: 'Welche Talente, Zauber und Eigenschaften im Spiel wirken: in Proben und anderen Befehlen, in Werten der Helden (wer.talent[talente.klettern]) und in Bedingungen. Nicht gezählt wird, was einen Namen nur ablegt: nenne (gezählt wird, wo der eigene Name wirkt) und Zuweisungen wie x = talente.klettern. Nicht von Hand ändern. Wird beim Speichern im Editor (VS Code und Browser) und von node abenteuer/pruefen.mjs --nutzung immer neu geschrieben.', talente: {}, zauber: {}, eigenschaften: {} };
  for (const z of zeilen) {
    const m = z.match(/^(talente|zauber|eigenschaften)\.(\S+) (.+) (\d+) (\S+)$/); if (!m) continue;
    const e = daten[m[1]][m[2]] ??= { anzahl: 0, befehle: {}, stellen: [] };
    e.anzahl++; if (m[5] !== '-') e.befehle[m[5]] = (e.befehle[m[5]] ?? 0) + 1; e.stellen.push(`${m[3]}:${m[4]}`);
  }
  for (const art of ['talente', 'zauber', 'eigenschaften']) {
    daten[art] = Object.fromEntries(Object.entries(daten[art]).sort((a, b) => b[1].anzahl - a[1].anzahl || a[0].localeCompare(b[0])));
  }
  return daten;
}
export const nutzungText = daten => JSON.stringify(daten, null, 1) + '\n';

// Mit fs: schreibt nutzung.json (nur wenn sie sich ändert) oder meldet, dass sie veraltet ist
export function nutzung(ordner, zeilen, schreiben) {
  const daten = nutzungDaten(zeilen);
  const datei = path.join(ordner, 'meta', 'nutzung.json'), hinweise = []; let meldung = '';
  if (schreiben) { const neu = nutzungText(daten); let alt = ''; try { alt = fs.readFileSync(datei, 'utf8'); } catch { } let geht = true; if (alt !== neu) try { fs.mkdirSync(path.dirname(datei), { recursive: true }); fs.writeFileSync(datei, neu); } catch (e) { geht = false; hinweise.push(`nutzung.json lässt sich nicht schreiben (${e.code || e.message})`); } meldung = !geht ? '' : alt === neu ? 'nutzung.json unverändert' : 'nutzung.json geschrieben'; }
  else if (fs.existsSync(datei)) {
    let alt = {}; try { alt = JSON.parse(fs.readFileSync(datei, 'utf8')); } catch { }
    const kurz = d => JSON.stringify(['talente', 'zauber', 'eigenschaften'].map(a => Object.entries(d[a] ?? {}).map(([n, e]) => [n, e.anzahl])));
    if (kurz(alt) !== kurz(daten)) hinweise.push('nutzung.json ist veraltet, neu schreiben: node abenteuer/pruefen.mjs --nutzung ' + path.basename(path.resolve(ordner)));
  }
  return { daten, hinweise, meldung, text: schreiben ? uebersicht(daten) : '' };
}

const NAMEN = { talente: 'Talente', zauber: 'Zauber', eigenschaften: 'Eigenschaften' };
function uebersicht(daten) {
  const t = ['Gezählt sind Stellen im Skript.'];
  for (const art of ['talente', 'zauber', 'eigenschaften']) {
    const alle = Object.keys(GRUNDSPIEL[art]), da = Object.entries(daten[art]);
    t.push('', `${NAMEN[art]}: ${da.length} von ${alle.length} im Abenteuer`);
    for (const [n, e] of da) t.push(`  ${n.padEnd(30)} ${String(e.anzahl).padStart(3)}  ${[art === 'talente' && BASIS[n] && `Basis: ${BASIS[n].wo}, ${BASIS[n].wer}`, GRUNDSPIEL[art][n] && 'Grundspiel: ' + GRUNDSPIEL[art][n]].filter(Boolean).join('. ')}`.trimEnd());
    const nur = alle.filter(n => !daten[art][n] && GRUNDSPIEL[art][n] && GRUNDSPIEL[art][n] !== 'nur im Kampf');
    const nie = alle.filter(n => !daten[art][n] && !nur.includes(n));
    const gruppen = {}; for (const n of nur) (gruppen[GRUNDSPIEL[art][n]] ??= []).push(n);
    if (nur.length) t.push('  nicht im Abenteuer, aber im Grundspiel:', ...Object.entries(gruppen).map(([w, l]) => `    ${w}: ${l.join(', ')}`));
    if (nie.length) t.push(`  sonst nirgends${art === 'zauber' ? ' außer im Kampf' : ''}: ${nie.join(', ')}`);
  }
  return t.join('\n');
}
