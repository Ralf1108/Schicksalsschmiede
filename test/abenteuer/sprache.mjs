// Tests der Skriptsprache: node test/abenteuer/pruefe.mjs --sprache
import fs from 'node:fs';
// Rumpf: wird als "bei zeit_tag" ausgefuehrt. Erwartet wird der Wert von zurück oder die Fehlermeldung.
const R = (rumpf, soll, davor = '') => [davor + '\nbei zeit_tag\n' + rumpf.split('\n').map(z => '  ' + z).join('\n') + '\n', soll];
const UTF = s => Buffer.from(s, 'utf8').toString('latin1');   // Meldungen sind UTF-8
const FAELLE = [
  R('zurück 2 + 3 * 4 - 10 / 3 % 2', 13), R('zurück -(2 + 3) * -2', 10), R('zurück 0x10', 16), R('zurück -7 / 2', -3),
  R('zurück 1 < 2 und 2 <= 2 und 3 != 4 und nicht 5 = 6', 1), R('zurück 0 oder 7', 1), R('zurück nicht 0 und 0', 0),
  R('a = 0\nb = 0 und (a := 5)\nzurück a', 0), R('wenn (a := 4) > 3\n  zurück a * 2\nzurück 0', 8),
  R('a = 3\nwenn a = 1\n  zurück 10\nsonst wenn a = 3\n  zurück 30\nsonst\n  zurück 99', 30), R('wenn falsch\n  zurück 1\nsonst\n  zurück 2', 2),
  R('s = 0\nfür i von 1 bis 10\n  wenn i = 3\n    weiter\n  wenn i = 6\n    abbruch\n  s = s + i\nzurück s', 12),
  R('s = 0\nfür i von 5 bis 1\n  s = 1\nzurück s', 0), R('i = 0\nsolange i < 7\n  i = i + 2\nzurück i', 8), R('i = 9\nwiederhole\n  i = i + 1\n  weiter\nbis i > 3\nzurück i', 10),
  R('s = 0\nfür i von 1 bis 3\n  für j von 1 bis 3\n    wenn j = 2\n      abbruch\n    s = s + 10 * i + j\nzurück s', 63),
  R('zurück fak(5)', 120, 'funktion fak(n)\n  wenn n <= 1\n    zurück 1\n  zurück n * fak(n - 1)'), R('zurück spaeter(2, 3)', 6, 'funktion spaeter(a, b)\n  zurück a * b'),
  R('zurück endlos(1)', UTF('probe.abt, Zeile 2: zu viele verschachtelte Aufrufe'), 'funktion endlos(n)\n  zurück endlos(n)'),
  R('t[2] = t[0] + 5\nzurück t[2]', 8, 'variable t[4] = 3, 4'), R('zurück t[4]', UTF('probe.abt, Zeile 4: t hat keinen Platz 4'), 'variable t[4]\n'),
  R('zurück z + w', 12, 'zahl z = 5\nvariable w = 7'), R('x = 300\nzurück x', 300), R('wer = 2\nwer.eigenschaft[eigenschaften.gewandtheit] = 77\nzurück wer.eigenschaft[4]', 77),
  R('a = 1\nb = 0\na.tot = 1\nzurück a.tot + b.tot', 1), R('zurück zwei.stufe = zwei.stufe', 1, 'zahl zwei = 2'),
  R('wer = 1\nzurück held.le[wer]', UTF('probe.abt, Zeile 4: held.le: davor steht der Name, der den Helden hält, zum Beispiel wer.le. Aus held.le[wer] wird wer.le')),
  R('held = 1\nzurück held.le[held]', UTF('probe.abt, Zeile 4: held.le: der Held steht schon davor, die Klammer entfällt. Aus held.le[wer] wird wer.le')),
  R('wer = 1\nzurück wer.talent[wer, talente.klettern]', UTF('probe.abt, Zeile 4: wer.talent: der Held steht schon davor, in der Klammer steht nur noch ein Wert. Aus held.talent[wer, ...] wird wer.talent[...]')),
  R('wer = 1\nzurück wer.talent', UTF('probe.abt, Zeile 4: wer.talent: hier fehlt in eckigen Klammern, welcher Wert gemeint ist, zum Beispiel wer.talent[...]')),
  R('zurück sieben.le', UTF('probe.abt, Zeile 3: sieben ist 7: Helden stehen auf Platz 0 bis 6'), 'zahl sieben = 7'), R('m = 4\nzurück m', 4, 'merker m = gs_hermit_visited'),
  R('zurück format("%s hat %d von %3d%%", "Arbosh", 5, 10)', 'ARBOSH HAT 5 VON  10%'), R('zurück "a" + "b" + "c"', 'ABC'), R('zurück "ja" = "j" + "a"', 1), R('zurück "Ihr habt " + geld() * 0 + " Dukaten"', 'IHR HABT 0 DUKATEN'), R('zurück 1 + 2 + "a" + 1 + 2', '3A12'),
  R('zurück format("%s ß", "Ä") = "Ä ß" und "süß" = "SÜSS" und nicht exakt_gleich(format("%s", "Ä"), "ä") und exakt_gleich("a" + "B", "aB")', 1), R('zurück sprache_jetzt() = "de"', 1),
  R('zurück "a" != "b" und nicht "a" != "a"', 1), R('m = "Ra" + "be"\nzurück m + (m = "Rabe") + (m = "rABE") + exakt_gleich(m, "Rabe") + exakt_gleich(m, "RABE")', 'RABE1110', 'abenteuer "Probe"\nmerker m'), R('zurück m', 'ARBO', 'abenteuer "Probe"\nmerker m = "Arbo"'), R('zurück m = "x" oder m = 0', 1, 'abenteuer "Probe"\nmerker m'),
  R('t = ""\nfür i von 1 bis 40000\n  t = "Runde " + i\nzurück t', 'RUNDE 40000'), R('v[1] = "a" + "b"\nzurück v[1] = "ab"', 1, 'variable v[3]'),
  R('zurück "Größe"', 'GR\x99SSE'), R('t = "x"\nfür i von 1 bis 40000\n  t = format("Runde %d", i)\nzurück t', 'RUNDE 40000'),
  R('zurück feld(2, 3, 4)', 2 << 12 | 3 << 8 | 4), R('zurück stunden(2) / minuten(1)', 120), R('zurück nord + 10 * west', 30), R('musik musikstücke.kampf\nmusik musikstücke.stadt\nzurück 5', 5), R('zurück gegenstände.silberhelm > 0', 1),
  R('# Kommentar\n\nzurück feld(0, # in Klammern darf\n  1, 2)', 258), R('a = 1 / 0\nzurück 5', 'probe.abt, Zeile 3: durch 0 geteilt'),
  R('n = 0\nzurück würfle(1, n)', UTF('probe.abt, Zeile 4: einen Würfel mit 0 Seiten gibt es nicht')),
  R('zurück gegenstandsname(gegenstände.blauring) + gegenstandsname(gegenstände.fackel)', 'BLAURINGFACKEL', 'abenteuer "Probe"\ngegenstand blauring "Blauring"\n  wie gegenstände.kristall'),
  // Das Fenster schreibt Umbrüche in seinen Text (attrappen.c), der Merker behält seinen
  R('m = "Ein langer Text"\nausgabe m\njanein(m)\nfrage(m, m, "nein")\nzurück m = "Ein langer Text"', 1, 'abenteuer "Probe"\nmerker m'),
  R('zurück "„Ja“, %3d%% Öl"', '<JA>, %3d%% \x99L'), R(`zurück "${'a'.repeat(421)}"`, UTF('probe.abt, Zeile 3: Text passt in kein Fenster: 421 Zeichen, höchstens 420')),
  R('m = m + 1\nl[2] = 9\nzurück m * 100 + l[2] + l[0]', 609, 'abenteuer "Probe"\nmerker m = 5\nmerker l[3]'), R('zurück m', UTF('probe.abt, Zeile 7: eigene Merker (m) gibt es nur in eigenständigen Abenteuern, siehe abenteuer "Titel"'), 'merker m'),
  R('zurück 1', 1, 'abenteuer "Probe"' + Array.from({ length: 32 }, (_, i) => `\nmerker m${i}[128]`).join('')),
  ['dungeon 4\n  eingang 0,1,2, oben\n', 'probe.abt, Zeile 2: blick: feste Zahl erwartet'], ['dungeon 4\n  wände gold\n', UTF('probe.abt, Zeile 2: wände: holz, marmor oder stein')],
  // Fehler beim Laden
  R('zurück unsinn', 'probe.abt, Zeile 3: unbekannt: unsinn'), R('unsinn 5', 'probe.abt, Zeile 3: unbekannt: unsinn'), R('schaden 1', UTF('probe.abt, Zeile 3: schaden: es fehlen Angaben')),
  R('schaden 1, 2, 3', UTF('probe.abt, Zeile 3: schaden: zu viele Angaben')), R('schaden 9, 2', 'probe.abt, Zeile 3: diesen Helden gibt es nicht'), R('ausgabe 5', 'probe.abt, Zeile 3: hier wird ein Text gebraucht, keine Zahl'),
  R('zurück "offen', 'probe.abt, Zeile 3: Text endet nicht, es fehlt "'), R('wenn 1\nzurück 1', UTF('probe.abt, Zeile 4: hier fehlt ein eingerückter Block')), R('abbruch', 'probe.abt, Zeile 3: abbruch geht nur in einer Schleife'),
  R('zurück f(1)', 'probe.abt, Zeile 4: f braucht 2 Angaben, nicht 1', 'funktion f(a, b)\n  zurück 1'), R('nord = 2', 'probe.abt, Zeile 3: nord ist ein fester Name'),
  ['bei unfug\n  zurück 1\n', UTF('probe.abt, Zeile 1: dieses Ereignis gibt es nicht: unfug')], ['dungeon 1\n  schritt\n    x = 1\n   y = 1\n', UTF('probe.abt, Zeile 4: Einrückung passt zu keiner Zeile darüber')],
  ['bei zeit_tag\n  zurück 1\nbei zeit_tag\n  zurück 2\n', 2], ['bei gespräch_schritt 3 (person, zustand)\n  zurück 1\nbei zeit_tag\n  zurück 9\n', 9],
];
// Neue Regeln: Tippfehler, nur lesen, Zahlen, Schleifen, Version
FAELLE.push(
  R('schadne 1, 2', 'probe.abt, Zeile 3: unbekannt: schadne. Meinst du schaden?'), R('zurück gegenstände.sail', UTF('probe.abt, Zeile 3: unbekannt: gegenstände.sail. Meinst du gegenstände.seil?')),
  ['bei zeit_tga\n  zurück 1\n', 'probe.abt, Zeile 1: dieses Ereignis gibt es nicht: zeit_tga. Meinst du zeit_tag?'],
  R('zurück 010', 'probe.abt, Zeile 3: eine Zahl beginnt nicht mit 0'), R('zurück 70000 * 2', 140000), R('zurück 99999999999', UTF('probe.abt, Zeile 3: diese Zahl ist zu groß, höchstens 1073741823')),
  R('s = 0\nfür jeden held\n  s = s + 1\n  weiter\nzurück s', 6), R('m = 70000\nzurück m', 70000, 'abenteuer "Probe"\nmerker m'), R('solange 1\n  nichts', UTF('probe.abt, Zeile 4: diese Schleife hört nie auf')),
  R('gs_hermit_visited = "a"', UTF('probe.abt, Zeile 3: gs_hermit_visited nimmt nur Zahlen, keinen Text')), R('t = "a"\ngs_hermit_visited = t', UTF('probe.abt, Zeile 4: gs_hermit_visited nimmt nur Zahlen, keinen Text')),
  ['abenteuer "Probe"\nversion 2\numstellung 3\n  nichts\n', 'probe.abt, Zeile 3: umstellung 3: das Abenteuer hat erst version 2'], ['abenteuer "Probe"\nversion 2\numstellung 1\n  nichts\n', 'probe.abt, Zeile 3: umstellung: ab 2, denn die erste Version des Abenteuers ist 1'],
  ['version 2\n', UTF('probe.abt, Zeile 1: version gibt es nur in eigenständigen Abenteuern, siehe abenteuer "Titel"')], R('zurück alter_wert("m")', 'probe.abt, Zeile 3: alter_wert gibt es nur in umstellung'), R('entfällt "m"\nzurück 1', UTF('probe.abt, Zeile 3: entfällt gibt es nur in umstellung')),
);
// Fassung und Inneres: hier steht der Kopf mit im Text, sonst kommt KOPF ans Ende
const KOPF = '\ndsa_script 0.9\nnutzt intern\n', K = (kopf, rumpf, soll) => [`${kopf}\nbei zeit_tag\n  ${rumpf}\n`, soll, true];
FAELLE.push(
  K('dsa_script 0.9', 'zurück 7', 7), K('  # davor\n\ndsa_script 0.9   # so\r', 'zurück 7', 7), K('nutzt intern', 'zurück 7', UTF('probe.abt, Zeile 1: Im Abenteuer fehlt die Zeile, mit welcher Fassung es arbeitet. Schreib dsa_script 0.9')),
  K('dsa_script 1.2', 'zurück 7', 'probe.abt, Zeile 1: Das Abenteuer braucht dsa_script 1.2, dieses Spiel kann 0.9, 1.0, 2.0'), K('\ndsa_script eins', 'zurück 7', 'probe.abt, Zeile 2: Fassung nicht verstanden. Schreib dsa_script 0.9'), K('dsa_script 0.95x', 'zurück 7', 'probe.abt, Zeile 1: Fassung nicht verstanden. Schreib dsa_script 0.9'),
  K('dsa_script 0.9\ndsa_script 0.9', 'zurück 7', 'probe.abt, Zeile 2: dsa_script steht schon in einer anderen Zeile'), K('dsa_script 0.9\nnutzt alles', 'zurück 7', 'probe.abt, Zeile 2: nach nutzt gibt es nur intern'),
  // Mechanismus der Fassungen (nur in der Prüfung: 1.0 und 2.0): Neues in 1.0 stört Abenteuer für 0.9 nicht, Geändertes in 2.0 auch nicht
  K('dsa_script 0.9', 'zurück probe_neu()', UTF('probe.abt, Zeile 3: probe_neu gibt es erst ab dsa_script 1.0')), K('dsa_script 1.0', 'zurück probe_neu()', 1), K('dsa_script 0.9\nfunktion probe_neu()\n  zurück 5', 'zurück probe_neu()', 5),
  K('dsa_script 0.9\ndungeon 4\n  wände\n    zurück "holz"\n  wände\n    zurück "stein"', 'zurück 7', UTF('probe.abt, Zeile 5: wände steht für diesen Dungeon schon als Block da')),
  K('dsa_script 0.9', 'zurück probe_alt()', 1), K('dsa_script 1.0', 'zurück probe_alt()', 1), K('dsa_script 2.0', 'zurück probe_alt()', 2),
  // Inneres
  K('dsa_script 0.9', 'zurück gs_hermit_visited', UTF('probe.abt, Zeile 3: gs_hermit_visited gehört zum Inneren des Spiels. Wer das braucht, schreibt nutzt intern')), K('dsa_script 0.9\nnutzt intern', 'gs_hermit_visited = 3\n  zurück gs_hermit_visited', 3),
  K('dsa_script 0.9', 'hyggelik', UTF('probe.abt, Zeile 3: hyggelik gehört zum Inneren des Spiels. Wer das braucht, schreibt nutzt intern')), K('dsa_script 0.9', 'zurück zustände.dead', UTF('probe.abt, Zeile 3: zustände.dead gehört zum Inneren des Spiels. Wer das braucht, schreibt nutzt intern')),
  K('dsa_script 0.9\nbei kneipe_folgen\n  nichts', 'nichts', UTF('probe.abt, Zeile 2: kneipe_folgen gehört zum Inneren des Spiels. Wer das braucht, schreibt nutzt intern')), K('dsa_script 0.9', 'markt = 4\n  zurück markt', 4),
  // Ereignisse: Nummer und Angaben
  R('zurück 1', UTF('probe.abt, Zeile 1: bei kampf_vorteil: höchstens 2 Angaben'), 'bei kampf_vorteil (a, b, c)\n  zurück 1'), R('zurück 1', 'probe.abt, Zeile 1: bei zeit_stunde: hier gibt es keine Nummer', 'bei zeit_stunde 3\n  zurück 1'),
  // Umlaute und Bausteine
  R('größe = 3\nzurueck groesse + sued', 5), R('zurück gegenstände.schlüssel_gelb = gegenstände.schlüssel_gelb', 1), R('zurück lebt_in_gruppe(0) * 10 + lebt_in_gruppe(-1)', 10),
  R('kartenfeld_setze 3, 4, kartenarten.wand, 1\nkartenfeld_setze 3, 4, kartenarten.grube\nzurück karte[4 * 16 + 3]', 0x61), R('kartenfeld_setze 3, 4, kartenarten.wand\nzurück kartenfeld(3, 4)', 15), R('kartenfeld_setze 16, 0, kartenarten.wand', 'probe.abt, Zeile 3: dieses Kartenfeld gibt es nicht'),
  R('flucht_nach feld(1, 2, 3, ost)\nzurück fluchtfeld[0] = fluchtfeld[3] und fluchtfeld[2] = feld(1, 2, 3, ost)', 1), R('versetze_stadt orte.prem, 4, 5, west\nzurück ort * 1000 + x * 100 + y * 10 + blick', 39453),
);
// Geld, Zeit, Abgeben und Proben der Gruppe
FAELLE.push(
  R('zurück dukaten(2) + silber(3)', 230), R('zurück stunde() = uhr / stunden(1)', 1), R('a = heute()\nzeit tage(3)\nzurück heute() - a', 3),
  R('gib_geld 500 - geld()\na = bezahle(dukaten(6))\nb = geld()\nc = bezahle(dukaten(4))\nzurück a * 10000 + b * 10 + c * 5 + geld() / 100', 5006),
  R('gib gegenstände.silberhelm\na = anzahl_gruppe(gegenstände.silberhelm)\nb = nimm_gruppe(gegenstände.silberhelm, a + 1)\nc = anzahl_gruppe(gegenstände.silberhelm) = a\nd = nimm_gruppe(gegenstände.silberhelm, a)\nzurück b * 1000 + c * 100 + d * 10 + anzahl_gruppe(gegenstände.silberhelm)', 110),
  R('gib gegenstände.proviantpaket, 3\na = anzahl_gruppe(gegenstände.proviantpaket)\nb = nimm_gruppe(gegenstände.proviantpaket, 2)\nzurück b * 10 + a - anzahl_gruppe(gegenstände.proviantpaket)', 12),
  R('h = bester_held(talente.schleichen)\ngut = 1\nfür jeden i\n  wenn i.talent[talente.schleichen] > h.talent[talente.schleichen]\n    gut = 0\nzurück gut', 1),
  R('zurück gruppenprobe(talente.schleichen, 100) * 10 + gruppenprobe_eigenschaft(eigenschaften.gewandtheit, 100)', -11), R('zurück eigenschaften.gewandtheit * 100 + eigenschaften.gewandtheit * 10 + eigenschaften.körperkraft', 446), R('a = gruppenprobe(talente.schleichen, -50)\nb = gruppenprobe_eigenschaft(eigenschaften.gewandtheit, -19)\nzurück a >= 0 und b >= 0', 1),
  R('wenn kampf(1)\n  zurück 1', 'probe.abt, Zeile 3: kampf() liefert kampfausgang.gewonnen, kampfausgang.verloren oder kampfausgang.geflohen. Schreib den Vergleich aus, zum Beispiel wenn kampf(2) = kampfausgang.gewonnen'),
  R('wenn nicht kampf(1)\n  zurück 1', 'probe.abt, Zeile 3: kampf() liefert kampfausgang.gewonnen, kampfausgang.verloren oder kampfausgang.geflohen. Schreib den Vergleich aus, zum Beispiel wenn kampf(2) = kampfausgang.gewonnen'),
  R('wenn kampf(1) = 0\n  zurück 1', 'probe.abt, Zeile 3: kampf() liefert kampfausgang.gewonnen, kampfausgang.verloren oder kampfausgang.geflohen. Schreib den Vergleich aus, zum Beispiel wenn kampf(2) = kampfausgang.gewonnen'),
  R('wenn 1 und kampf(1)\n  zurück 1', 'probe.abt, Zeile 3: kampf() liefert kampfausgang.gewonnen, kampfausgang.verloren oder kampfausgang.geflohen. Schreib den Vergleich aus, zum Beispiel wenn kampf(2) = kampfausgang.gewonnen'),
  R('zurück kampfausgang.gewonnen + 10 * kampfausgang.verloren + 100 * kampfausgang.geflohen', 210),
  R('umkehren\nzurück 1', 'probe.abt, Zeile 3: umkehren geht nur unterwegs auf einem Weg'), R('heute = 5\nzurück heute', 5), R('dukaten = 5\nzurück dukaten + dukaten(1)', 105),
);
// eigene Welt
const WELT = 'abenteuer "Probe"\nort a "A-Dorf", 10, 20\n  plan "a"\nkreuzung k "Kreuz", 30, 40\n', W = (rest, soll) => [WELT + rest, UTF(soll)];
FAELLE.push(
  R('zurück a * 100 + k * 10 + w', 121, WELT + 'weg w\n  von a 2 nach k\n  länge 9\n  stelle 3\n    ausgabe "x"'),
  W('weg w\n  von a nach a\n  länge 9\n', 'probe.abt, Zeile 6: ein Weg verbindet zwei verschiedene Orte'), W('weg w\n  von a nach k 2\n  länge 9\n', 'probe.abt, Zeile 6: nach: eine Kreuzung hat keine Nummern'),
  W('weg w\n  von a nach k\n  länge 9\n  stelle 9\n    ausgabe "x"\n', 'probe.abt, Zeile 8: stelle: 1 bis 8 Meilen'), W('weg w\n  von a nach k\n', 'probe.abt, Zeile 8: der Weg w braucht von ... nach und länge'),
  W('weg w\n  von a nach nirgends\n', 'probe.abt, Zeile 6: nach: feste Zahl erwartet'), W('ort a "Noch einer", 1, 1\n  plan "b"\n', 'probe.abt, Zeile 5: a gibt es schon'),
  W('ort b "B-Dorf", 1, 1\n', 'probe.abt, Zeile 7: der Ort b braucht einen Stadtplan: plan "datei"'), W('ort b "B-Dorf", 400, 1\n  plan "b"\n', 'probe.abt, Zeile 5: b liegt nicht auf der Karte (0 bis 318, 0 bis 198)'),
  W('ort b "B-Dorf", 1, 1\n  plan "../b"\n', 'probe.abt, Zeile 6: plan: im Dateinamen gehen nur Buchstaben ohne Umlaute, Ziffern, _ und -, ohne Endung'),
  ['kreuzung k "Kreuz", 30, 40\n', UTF('probe.abt, Zeile 1: kreuzung gibt es nur in eigenständigen Abenteuern, siehe abenteuer "Titel"')],
);
/* Die Beispiele in der Hilfe der Editoren (editor/vscode/hilfe/beispiele.txt) und die Bausteine müssen sich übersetzen lassen, jedes für sich in diesem Rahmen */
const RAHMEN = `dsa_script 0.9
abenteuer "Probe"
merker auftrag
merker auftrag_tag
inhalt kiste_inhalt = gegenstände.seil
gegenstand feuerauge "Feuerauge"
  wie gegenstände.kristall
  benutzbar
begleiter pokallos "Pokallos"
  wie vorlagen.thorwaler
  gesicht gesichter.zwerg
kreuzung galgenberg "Galgenberg", 230, 180
weg salzpfad
  von dorf nach galgenberg
  länge 20
ort dorf "Dorf", 200, 150
  plan "dorf"
ORTdungeon keller "keller"
  eingang 0,1,1, nord
KELLER`;
function inRahmen(text) {   // wohin das Stück gehört, zeigt sein erstes Wort
  const rein = n => text.replace(/^(?=.)/gm, ' '.repeat(n)) + '\n', wort = /^\S+/.exec(text)[0], r = (ort, keller, ende) => RAHMEN.replace('ORT', ort).replace('KELLER', keller) + ende;
  if (wort === 'dsa_script') return text + '\n';
  if (/^(stelle|gebäude)$/.test(wort)) return r(rein(2), '', ''); if (/^(truhe|kampftext)$/.test(wort)) return r('', rein(2), '');
  if (/^(merker|zahl|variable|funktion|bei|beginn|ort|kreuzung|weg|dungeon|inhalt|gegenstand|begleiter|monster)$/.test(wort)) return r('', '', text + '\n');
  return r('', '', 'funktion beispiel(held)\n' + rein(2));
}
function hilfetest(S) {
  const EDITOR = new URL('../../editor/vscode/', import.meta.url), lies = n => JSON.parse(fs.readFileSync(new URL(n, EDITOR), 'utf8')); let schlecht = 0, zahl = 0;
  const pruefe = (was, text) => { zahl++; const ist = S.sprache(inRahmen(text)); if (/^probe\.abt, Zeile/.test(ist)) { schlecht++; console.log(`${was}: ${Buffer.from(ist, 'latin1').toString('utf8')}\n${inRahmen(text).split('\n').map((z, i) => `${i + 1}  ${z}`).join('\n')}`); } };
  for (const [art, L] of Object.entries(lies('befehle.json').beispiele)) for (const [name, text] of Object.entries(L)) pruefe(`beispiele.txt, ${art} ${name}`, text);
  pruefe('README der Erweiterung', /```\r?\n(stelle [^`]*?)\s*```/.exec(fs.readFileSync(new URL('README.md', EDITOR), 'utf8'))[1].replace('brunnen', '2,2'));
  for (const [name, b] of Object.entries(lies('snippets/dsa-script.json'))) {   // Platzhalter füllen. Marken stehen in Karten, die es hier nicht gibt: Feldnummern nehmen
    let t = b.body.join('\n').replace(/\$\{\d+\|([^,|]*)[^}]*\}/g, '$1'); for (let i = 0; i < 3; i++) t = t.replace(/\$\{\d+:([^${}]*)\}/g, '$1');
    t = t.replace(/^(\s+)\$\d$/gm, '$1nichts').replace(/\$\d/g, '').replace(/^beginn (\w+), \w+,/m, 'beginn $1, 1, 1,').replace(/^(\s*eingang) \w+,/m, '$1 0,1,1,').replace(/^(\s*ausgang) \w+/m, '$1 0,1,2');
    const keller = /^(dungeon|truhe)/.test(t); pruefe('Baustein ' + name, t.replace(/^(\s*(?:stelle|truhe)) [a-z]\w*/gm, `$1 ${keller ? '0,2,2' : '2,2'}`).replace(/ort_a/g, 'dorf').replace(/ort_b/g, 'galgenberg').replace(/= ?bedingung|\bbedingung\b/g, 'auftrag'));
  }
  console.log(`Beispiele und Bausteine der Editoren: ${zahl - schlecht} von ${zahl}`); return schlecht;
}
export function sprachtest(S) {
  let schlecht = 0;
  for (const [rumpf, soll, kopf] of FAELLE) { const text = kopf ? rumpf : rumpf + KOPF, ist = S.sprache(text); if (ist !== String(soll)) { schlecht++; console.log(`${text}\n  soll: ${soll}\n  ist:  ${ist}\n`); } }
  const DOKU = new URL('../../docs/dsa-script/', import.meta.url); let beispiele = 0;   // vollständige Beispiele müssen sich übersetzen lassen
  for (const f of fs.readdirSync(DOKU)) for (const [, text] of fs.readFileSync(new URL(f, DOKU), 'utf8').matchAll(/```\r?\n([^`]*?)```/g)) {
    if (!/^dsa_script/m.test(text) || text.trim().split('\n').length < 3) continue;
    beispiele++;
    if (text.includes('gebäude namen.haus_der_witwe')) { if (text !== fs.readFileSync(new URL('../../abenteuer/vorlage/start.abt', DOKU), 'utf8')) { schlecht++; console.log(`${f}: die Vorlage ist anders als abenteuer/vorlage/start.abt`); } continue; }   // braucht ihre Karten
    const ist = S.sprache(text); if (/^probe\.abt, Zeile/.test(ist)) { schlecht++; console.log(`${f}: ${ist}`); }
  }
  console.log(`Beispiele aus der Doku: ${beispiele}`);
  const hilfe = hilfetest(S);
  console.log(`Sprache: ${FAELLE.length - schlecht} von ${FAELLE.length} ${schlecht || hilfe ? 'NICHT BESTANDEN' : 'BESTANDEN'}`); process.exitCode = schlecht || hilfe ? 1 : 0;
}
