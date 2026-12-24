// Test des Kerns ohne VS Code: node editor/vscode/test/kern_test.js
// Nimmt abenteuer/vorlage und abenteuer/suedweg als Beispiele, dazu die Grammatik mit den Regeln von JavaScript.
'use strict';
const path = require('path'), fs = require('fs'), K = require('../kern');
const REPO = path.resolve(__dirname, '../../..'), L = K.liste();
let schlecht = 0;
const pruef = (was, gut, zeig) => { if (!gut) { schlecht++; console.log('FEHLER: ' + was + (zeig !== undefined ? ': ' + JSON.stringify(zeig).slice(0, 300) : '')); } };
const labels = r => r.liste.map(v => v.label);

const vorlage = K.abenteuer(path.join(REPO, 'abenteuer/vorlage'));
pruef('Fassung', vorlage.fassung === 9, vorlage.fassung);
pruef('eigene Namen', ['auftrag', 'ring_gefunden', 'witwe', 'dorf', 'keller'].every(n => vorlage.eigene.some(e => e.name === n)), vorlage.eigene.map(e => e.name));
pruef('Funktion mit Angaben', vorlage.eigene.find(e => e.name === 'witwe').angaben.join() === 'satz');
pruef('Kommentar', vorlage.eigene.find(e => e.name === 'auftrag').kommentar.startsWith('0 = noch nicht'));

// Texte aus texte_de.json
pruef('Texte gelesen', vorlage.texte.get('ankunft')?.text.startsWith('Euer Weg'), [...vorlage.texte.keys()]);
let t = K.vorschlaege('  ausgabe texte.an', vorlage, L); pruef('texte.: Namen aus texte_de.json', t.teil === 'an' && labels(t).includes('ankunft') && !labels(t).includes('seil'), labels(t));
pruef('texte. als Gruppe', labels(K.vorschlaege('  aus', vorlage, L)).includes('texte.'));
let ht = K.hilfe('texte.ankunft', '  ausgabe texte.ankunft', vorlage, L); pruef('Hilfe zu texte.ankunft zeigt den Text', /Euer Weg führt/.test(ht) && /texte_de\.json, Zeile \d+/.test(ht), ht);
ht = K.hilfe('monster_oger', '  kampf monster_oger', vorlage, L); pruef('Hilfe zu einem Namen aus nenne zeigt seinen Wert', /monster\.oger/.test(ht) && /spielressourcen\.abt, Zeile \d+/.test(ht), ht);
ht = K.hilfe('nenne', 'nenne monster_oger = monster.oger', vorlage, L); pruef('Hilfe zum Stichwort nenne', /Ding des Spiels/.test(ht), ht);
{ const o = K.vorschlaege('  kampf monster.og', vorlage, L).liste.find(v => v.label === 'oger');
  pruef('Vorschlag monster.oger nennt die volle Hilfe', o && o.voll === 'monster.oger' && /\*\*monster\.oger\*\* = /.test(K.hilfe(o.voll, '', vorlage, L)), o);
  const e = K.vorschlaege('  kampf monster_o', vorlage, L).liste.find(v => v.label === 'monster_oger');
  pruef('Vorschlag eines Namens aus nenne nennt die volle Hilfe', e && e.voll === 'monster_oger' && /monster\.oger/.test(K.hilfe(e.voll, '', vorlage, L)), e); }
pruef('Hilfe zu unbekanntem Text', /steht nicht in texte_de\.json/.test(K.hilfe('texte.gibtsnicht', '', vorlage, L)));
const dt = K.definition('texte.ankunft', '  ausgabe texte.ankunft', vorlage); pruef('Gehe zu texte_de.json', dt && dt.datei.endsWith('texte_de.json') && dt.zeile > 1, dt);
const bs = K.abenteuer(path.join(REPO, 'test/abenteuer/bausteine'));
pruef('Übersetzung in der Hilfe', /\*en:\* > The fire eye/.test(K.hilfe('texte.feuerauge_glueht', '', bs, L)), K.hilfe('texte.feuerauge_glueht', '', bs, L));

// Texte der Schicksalsklinge: welche Datei gilt wo (ohne Spieldaten prüfbar), der Text selbst nur mit SCHICK.DAT
const sk = K.abenteuer(path.join(REPO, 'abenteuer/schicksalsklinge')), D = n => L.namen.dateien.find(x => x[0] === n)[1];
const stelle = (d, s) => sk.zeilen[d].findIndex(z => z.includes(s));
pruef('text2 in Phexcaer: über den Aufruf im Sondergebäude', K.textQuellen(sk, L, 'skripte/phexcaer.abt', stelle('skripte/phexcaer.abt', 'text2(14)'), 'text2').join() === String(D('phex1_ltx')));
pruef('text2 in Thorwal, Haus 35: wahl(haus < 41, …)', K.textQuellen(sk, L, 'skripte/handlung.abt', stelle('skripte/handlung.abt', 'text2(70)'), 'text2').join() === String(D('thorwal1_ltx')));
pruef('text2 im Reiseereignis 53: FEATURE3', K.textQuellen(sk, L, 'skripte/reise_053_066.abt', stelle('skripte/reise_053_066.abt', 'text2('), 'text2').join() === String(D('feature3_ltx')));
pruef('text im Dungeon 1', K.textQuellen(sk, L, 'skripte/dng01_totenschiff.abt', stelle('skripte/dng01_totenschiff.abt', 'ausgabe text('), 'text').join() === String(D('dngs_dtx') + 1));
pruef('text2 nach pause_traveling: WILD.LTX', K.textQuellen(sk, L, 'skripte/reise_begegnungen.abt', stelle('skripte/reise_begegnungen.abt', 'frage_pflicht(text2(0)'), 'text2').join() === String(D('wild_ltx')));
pruef('spieltext: TEXT.LTX', K.textQuellen(sk, L, 'skripte/dng01_totenschiff.abt', 0, 'spieltext').join() === String(D('text_ltx')));
const daten = K.spielDatenAus(), z14 = '  antwort = frage_pflicht(text2(14), text2(15))'; ht = K.hilfe('14', z14, sk, L, { datei: 'skripte/phexcaer.abt', zeile: stelle('skripte/phexcaer.abt', 'text2(14)'), spalte: z14.indexOf('14') });
if (daten) pruef('Text aus SCHICK.DAT', /PHEX1\.LTX/.test(ht) && /STADTHAUS/.test(ht), ht);
else pruef('ohne SCHICK.DAT ein Hinweis', /Spielordner/.test(ht), ht);

// Hilfe zu festen Namen: Beschreibung aus hilfe/*.json, Werte und Bilder aus den Spieldateien
const bilder = [], vorlage0 = K.abenteuer(path.join(__dirname, '../../../abenteuer/vorlage')); vorlage0.rohBildUrl = (n, b) => { bilder.push([n, b.w, b.rgba.some(x => x)]); return 'bild:' + n; };
ht = K.hilfe('zauber.balsam_salabunde', 'zauber.balsam_salabunde', vorlage0, L);
pruef('Zauber: Beschreibung aus hilfe/zauber.json', /Heilt so viele LE/.test(ht), ht);
if (K.spielDatenAus() && /Probe/.test(ht)) {
  pruef('Zauber: Probe aus SCHICKM.EXE', /Probe: \*\*KL \/ IN \/ CH\*\*  \nHerkunft/.test(ht), ht);
  ht = K.hilfe('talente.klettern', 'talente.klettern', vorlage0, L); pruef('Talent: Probe MU/GE/KK', /MU \/ GE \/ KK/.test(ht), ht);
  ht = K.hilfe('gegenstände.schwert', 'gegenstände.schwert', vorlage0, L); pruef('Waffe: Art, Schaden, BF, Gewicht, Bild', /Art: \*\*Schwert\*\*  \nTalent: \*\*talente\.schwerter\*\*  \nSchaden: \*\*1W6\+4\*\*  \nKK-Zuschlag ab: \*\*14\*\*  \nBruchfaktor: \*\*2\*\*/.test(ht) && /Gewicht: \*\*80 Unzen/.test(ht) && /!\[schwert\]\(bild:gegenstand_0\)/.test(ht), ht);
  ht = K.hilfe('gegenstände.lederharnisch', 'x', vorlage0, L); pruef('Rüstung: RS und BE', /Rüstungsschutz: \*\*3\*\*  \nBehinderung: \*\*3\*\*/.test(ht), ht);
  ht = K.hilfe('monster.oger', 'x', vorlage0, L); pruef('Monster: Werte, Eigenschaften, Bild, Kämpfe', /Lebensenergie: \*\*1W20\+30\*\*/.test(ht) && /Mut: \*\*1W6\+17\*\*/.test(ht) && /in 10 Kämpfen/.test(ht) && /\| Drehen \| Gehen \| Angriff \|.*\| Tod \|/.test(ht) && /!\[Drehen\]\(bild:monster_\d+_dreht\)/.test(ht) && /Getroffen vom Zauber/.test(ht) && bilder.some(b => /^monster_/.test(b[0]) && b[1] === 32 && b[2]), ht);
  ht = K.hilfe('monster.magier_stufe_3', 'x', vorlage0, L); pruef('Monster: Zauber und Heldenfigur', /\*\*Zauber\*\*/.test(ht) && /bild:monster_/.test(ht), ht);
  ht = K.hilfe('talente.schwerter', 'x', vorlage0, L); pruef('Kampftalent: Waffen mit Bild', /Waffen für dieses Talent/.test(ht) && /!\[schwert\]\(bild:gegenstand_klein_0\) schwert/.test(ht), ht);
  ht = K.hilfe('bilder.tempel', 'x', vorlage0, L); pruef('Ortsbild 208x135', /bild:ort_3/.test(ht) && bilder.some(b => b[0] === 'ort_3' && b[1] === 208 && b[2]), ht);
  ht = K.hilfe('götter.boron', 'x', vorlage0, L); pruef('Gott: Zeichen aus dem Tempel', /bild:gott_5/.test(ht) && bilder.some(b => b[0] === 'gott_5' && b[1] === 41 && b[2]), ht);
  ht = K.hilfe('gesichter.mann_mit_narbe', 'x', vorlage0, L); pruef('Gesicht: Bild 32x32', /bild:kopf_3/.test(ht) && bilder.some(b => b[0] === 'kopf_3' && b[1] === 32 && b[2]), ht);
} else pruef('ohne SCHICKM.EXE: Hinweis auf den Spielordner', true);

// Vorschläge
let r = K.vorschlaege('  gib gegenstände.se', vorlage, L);
pruef('Gruppe: Teil nach dem Punkt', r.teil === 'se', r.teil); pruef('Gruppe: seil', labels(r).includes('seil')); pruef('Gruppe: nur ihre Namen', !labels(r).includes('ausgabe'));
r = K.vorschlaege('  gib gegenstaende.', vorlage, L); pruef('Gruppe ohne Umlaut', labels(r).includes('seil'));
{ // jedes rote Stichwort der Grammatik hat eine Hilfe unter der Maus
  const g = JSON.parse(fs.readFileSync(path.join(__dirname, '../syntaxes/dsa-script.tmLanguage.json'), 'utf8')), W = new Set();
  const lauf = o => { if (Array.isArray(o)) o.forEach(lauf); else if (o && typeof o === 'object') { if (o.match && /keyword/.test(JSON.stringify(o.name || '') + JSON.stringify(o.captures || '')) && !/^\^\\s\*\(\?!/.test(o.match)) for (const m of o.match.matchAll(/\((?:\?:)?([A-Za-zäöüß_|]+)\)/g)) m[1].split('|').forEach(w => w && W.add(w)); for (const k in o) lauf(o[k]); } };
  lauf(g); const ohne = [...W].filter(w => !K.hilfe(w, '  ' + w + ' x', vorlage, L));
  pruef('Hilfe zu jedem Stichwort der Farben', W.size > 80 && !ohne.length, ohne);
  const Z = vorlage.zeilen['start.abt'], i = Z.findIndex(z => /^\s+le 3W6/.test(z));
  pruef('Hilfe zu le im Block monster', /gewürfelt/.test(K.hilfe('le', Z[i], vorlage, L, { datei: 'start.abt', zeile: i, spalte: 2 })) && !/begleiter/.test(K.hilfe('le', Z[i], vorlage, L, { datei: 'start.abt', zeile: i, spalte: 2 }))); }
{ const st = K.stellenImText('Protokoll: start.abt:72  frage „Was tut ihr?“ → 1\nSkript: orte/keller.json, Zeile 5: x');
  pruef('Protokoll: Stellen im Ausgabefenster', st.length === 2 && st[0].datei === 'start.abt' && st[0].zeile === 72 && st[1].datei === 'orte/keller.json' && st[1].zeile === 5, st);
  pruef('Ausgabe des Spiels: UTF-8 und DOS', K.ausgabeText(Buffer.from('größer')) === 'größer' && K.ausgabeText(Buffer.from([0x84, 0x94, 0x81])) === 'äöü'); }
{ const Z = ['monster riesin "Riesenspinne"', '  wie monster.höhlenspinne', '  ']; const b = K.blockVon(Z, 2), v = labels(K.vorschlaege('  ', vorlage, L, false, b));
  pruef('Im Block monster nur seine Zeilen', b === 'monster' && v.includes('tp') && v.includes('wie') && v.includes('genus') && v.includes('beute') && !v.includes('artikel') && !v.includes('ausgabe') && !v.includes('gewicht'), v);
  pruef('Außerhalb eines Blocks alle Befehle', K.blockVon(['bei neues_spiel', '  '], 1) === null); }
{ const Z = fs.readFileSync(path.join(REPO, 'abenteuer/vorlage', 'orte/keller.json'), 'utf8').split(/\r?\n/), n = Z.findIndex(z => z.includes('"#k....')), f = Z.findIndex(z => /"k": \{/.test(z));
  pruef('Karte: Truhe unter einem Feld mit Namen', /\[0, 1, 1\].*Feld \*\*kiste\*\*.*Truhe/.test(K.kartenHilfe(Z, n, Z[n].indexOf('k')) || ''), K.kartenHilfe(Z, n, Z[n].indexOf('k')));
  pruef('Karte: Wand', /`#`: Wand/.test(K.kartenHilfe(Z, n, Z[n].indexOf('#')) || ''));
  { const Zv = [...Z]; Zv[f] = '    "k": {"name": "kiste", "art": "'; const v = K.jsonVorschlaege(Zv, f, Zv[f].length, vorlage, L);
    pruef('Vorschläge für art unter felder', v && v.liste.some(x => x.label === 'truhe' && /Truhe/.test(x.doku)) && v.liste.some(x => x.label === 'treppe_hinauf') && !v.liste.some(x => x.label === 'C' || x.label === '#'), v && v.liste.map(x => x.label)); }
  pruef('Karte: art "truhe" unter felder', /Truhe[^]*Ohne Namen[^]*`C`/.test(K.kartenHilfe(Z, f, Z[f].indexOf('"truhe"') + 1) || ''), K.kartenHilfe(Z, f, Z[f].indexOf('"truhe"') + 1)); }
{ const Z = fs.readFileSync(path.join(REPO, 'abenteuer/vorlage', 'orte/dorf.json'), 'utf8').split(/\r?\n/), n = Z.findIndex(z => /H\.\.1/.test(z));
  pruef('Stadtplan: Gebäude', /herberge/.test(K.kartenHilfe(Z, n, Z[n].indexOf('H')) || ''), K.kartenHilfe(Z, n, Z[n].indexOf('H'))); }
r = K.vorschlaege('bei ', vorlage, L); pruef('Ereignisse nach bei', labels(r).includes('zeit_tag') && labels(r).includes('neues_spiel') && !labels(r).includes('ausgabe'), labels(r).slice(0, 5));
pruef('innere Ereignisse nur mit nutzt intern', !labels(r).includes('zeit_tick'));
r = K.vorschlaege('    öffnen ', vorlage, L); pruef('Teile einer Truhe', labels(r).includes('dietrich'));
r = K.vorschlaege('  aus', vorlage, L);
const aus = r.liste.find(v => v.label === 'ausgabe');
pruef('Befehl am Zeilenanfang ohne Klammern', aus && aus.snippet === 'ausgabe ${1:text}', aus);
pruef('innere Befehle fehlen', !labels(r).includes('text'));
pruef('eigene Funktion', r.liste.find(v => v.label === 'witwe')?.snippet === 'witwe ${1:satz}');
pruef('eigener Merker', r.liste.some(v => v.label === 'auftrag' && v.art === 'eigen'));
pruef('Stichwort', labels(r).includes('wenn')); pruef('Gruppe als Vorschlag', labels(r).includes('gegenstände.'));
r = K.vorschlaege('  wenn janein(', vorlage, L); pruef('Befehl im Ausdruck mit Klammern', r.liste.find(v => v.label === 'janein')?.snippet === 'janein(${1:frage})');
pruef('leere Zeile: alles', labels(K.vorschlaege('    ', vorlage, L)).includes('ausgabe'));
pruef('nach Leerzeichen nichts', K.vorschlaege('  ausgabe ', vorlage, L, true).liste.length === 0);
pruef('nach bei und Leerzeichen: Ereignisse', K.vorschlaege('bei ', vorlage, L, true).liste.length > 10);
const neu = { ...vorlage, intern: true };
pruef('springe in 0.9', labels(K.vorschlaege('  sp', neu, L)).includes('springe'));
pruef('innere mit nutzt intern', labels(K.vorschlaege('  t', neu, L)).includes('text'));

// Angaben
const sig = K.signatur(L.befehle.find(b => b.name === 'dialog'));
pruef('Signatur', sig.text === 'dialog(porträt, name, text [, antworten ...])', sig.text);
pruef('Lage der Angaben', sig.teile.map(([a, b]) => sig.text.slice(a, b)).join('|') === 'porträt|name|text|antworten ...', sig.teile);
let a = K.aufruf('  x = dialog(mit_gesicht, "a, b", ', L, vorlage); pruef('Aufruf: Komma im Text zählt nicht', a && a.befehl.name === 'dialog' && a.aktiv === 2, a && a.aktiv);
a = K.aufruf('  ausgabe format("%s", ', L, vorlage); pruef('innerer Aufruf', a && a.befehl.name === 'format' && a.aktiv === 1);
a = K.aufruf('  schaden held, ', L, vorlage); pruef('ohne Klammern', a && a.befehl.name === 'schaden' && a.aktiv === 1);
a = K.aufruf('  witwe ', L, vorlage); pruef('eigene Funktion', a && a.befehl.name === 'witwe');
pruef('Zuweisung ist kein Aufruf', !K.aufruf('  auftrag = ', L, vorlage));

// Hilfe
let h = K.hilfe('ausgabe', '  ausgabe "x"', vorlage, L); pruef('Hilfe Befehl', h && h.includes('ausgabe(text)') && h.includes('wartet auf eine Taste') && /\*\*Beispiel\*\*\n```dsa-script\nausgabe "/.test(h), h);
h = K.hilfe('truhe', '  truhe kiste', vorlage, L); pruef('Hilfe Stichwort: Beispiel und Link zur Anleitung', h && h.includes('öffnen dietrich') && h.includes('docs/dsa-script/sprache.md#truhen'), h);
h = K.hilfe('gift', '  falle gift', vorlage, L); pruef('Hilfe fertiges Truhenteil', h && h.includes('2W6 Schaden'), h);
for (const a of ['befehl', 'stichwort', 'ereignis']) for (const n of Object.keys(L.beispiele[a])) pruef(`Beispiel zu ${a} ${n} hat ein Ziel`, a === 'befehl' ? L.befehl.has(n) : a === 'ereignis' ? L.ereignis.has(n) : Object.keys(K.STICHWORT).some(k => K.ascii(k) === n));
{   // „Mehr dazu“: jede Seite und jede Überschrift gibt es, jedes Wort ist ein Stichwort
  const anker = t => [...t.matchAll(/^#+ (.+)$/gm)].map(m => m[1].toLowerCase().replace(/[^\wäöüß -]/g, '').replace(/ /g, '-'));
  for (const [s, [, w]] of Object.entries(K.SEITE)) {
    const [datei, a] = s.split('#'), f = path.join(REPO, 'docs/dsa-script', datei); pruef('Seite ' + s, fs.existsSync(f) && (!a || anker(fs.readFileSync(f, 'utf8')).includes(a)));
    for (const k of w.split(' ')) pruef('Seite zu ' + k, k in K.STICHWORT);
  }
}
h = K.hilfe('gegenstände.seil', '  gib gegenstände.seil', vorlage, L); pruef('Hilfe Name', h && /= \d+/.test(h), h);
h = K.hilfe('zeit_tag', 'bei zeit_tag', vorlage, L); pruef('Hilfe Ereignis', h && h.includes('Mitternacht'), h);
h = K.hilfe('auftrag', '  wenn auftrag', vorlage, L); pruef('Hilfe eigener Merker', h && h.includes('merker auftrag') && h.includes('start.abt, Zeile'), h);
h = K.hilfe('x', '  wenn x = 3', vorlage, L); pruef('Hilfe Merker des Spiels', h && h.includes('nur lesen'), h);
h = K.hilfe('wenn', '  wenn a', vorlage, L); pruef('Hilfe Stichwort', h && h.includes('Bedingung'));

// Definition
let d = K.definition('witwe', '  witwe "a"', vorlage); pruef('Definition Funktion', d && d.datei.endsWith('start.abt') && d.zeile > 1, d);
d = K.definition('', 'lade "thorwal"', vorlage); pruef('Definition lade', d && d.datei.endsWith(path.join('skripte', 'thorwal.abt')));
const sued = K.abenteuer(path.join(REPO, 'abenteuer/suedweg'));
pruef('Orte und Wege über Dateien', sued.eigene.some(e => e.art === 'ort') && sued.eigene.some(e => e.art === 'weg'), sued.eigene.map(e => e.art + ' ' + e.name));

// Meldungen der Prüfung
const M = K.meldungen(['vorlage', '  Fehler: start.abt, Zeile 68: unbekannt: unbekannt', '  Hinweis: start.abt, Zeile 11: ungenutzt wird nie benutzt',
  '  Fehler: keller.json, Zeile 1: "quatsch" gibt es hier nicht. Möglich: name', '  Fehler: Das Spiel ließ sich nicht starten', '  1 Fehler, 2 Hinweise'].join('\n'), 'C:/x');
pruef('Meldungen', M.length === 4, M);
pruef('Meldung mit Zeile', M[0].fehler && M[0].zeile === 68 && M[0].datei.endsWith('start.abt') && M[0].text === 'unbekannt: unbekannt', M[0]);
pruef('Hinweis', !M[1].fehler && M[1].zeile === 11);
pruef('JSON', M[2].datei.endsWith('keller.json') && M[2].text.startsWith('"quatsch"'), M[2]);
pruef('ohne Datei', M[3].datei.endsWith('start.abt') && M[3].zeile === 1 && !M[3].genau, M[3]);
pruef('Ordner zur Datei', K.ordnerVon(path.join(REPO, 'abenteuer/vorlage/start.abt')) === path.join(REPO, 'abenteuer/vorlage'));
pruef('Repo zum Ordner', K.repoVon(path.join(REPO, 'abenteuer/vorlage')) === REPO);

// Neues Abenteuer aus der Vorlage, in einem Ordner auf Zeit
{
  const N = require('../anlegen'), tmp = path.join(fs.mkdtempSync(path.join(require('os').tmpdir(), 'dsa-neu-')), 'Abenteuer'), VOR = path.join(REPO, 'abenteuer/vorlage'), vorher = fs.readFileSync(path.join(VOR, 'start.abt'), 'utf8');   // der Ordner Abenteuer fehlt noch
  const Z = { wurzel: tmp, direkt: false }, o = N.anlegen(VOR, Z, ' Anjas Höhle '), s = fs.readFileSync(path.join(o, 'start.abt'), 'utf8');
  pruef('Neues Abenteuer: Ordner und Titel', path.basename(o) === 'anjas_hoehle' && /^abenteuer "Anjas Höhle"$/m.test(s) && !/^abenteuer "Der Keller/m.test(s), o);
  pruef('Neues Abenteuer: beginnt mit version 1', /^version 1$/m.test(s), s.match(/^version.*/m));
  pruef('Neues Abenteuer: ohne versionen.json und nutzung.json', fs.existsSync(path.join(o, 'allgemein/texte_de.json')) && !fs.existsSync(path.join(o, 'meta/versionen.json')) && !fs.existsSync(path.join(o, 'meta/nutzung.json')), fs.readdirSync(o));
  pruef('Neues Abenteuer: Vorlage unverändert', fs.readFileSync(path.join(VOR, 'start.abt'), 'utf8') === vorher);
  const b = N.beispiel(path.join(REPO, 'abenteuer/muehle'), Z); fs.writeFileSync(path.join(b, 'start.abt'), 'meins'); N.beispiel(path.join(REPO, 'abenteuer/muehle'), Z);
  pruef('Beispiel: kopiert, eine geänderte Kopie bleibt', fs.existsSync(path.join(b, 'allgemein/texte_de.json')) && fs.readFileSync(path.join(b, 'start.abt'), 'utf8') === 'meins', b);
  pruef('Neues Abenteuer: Titel geprüft', /gibt es schon/.test(N.pruefeTitel('Anjas Höhle', Z)) && /Gib einen Titel/.test(N.pruefeTitel('?!', Z)) && /Anführungszeichen/.test(N.pruefeTitel('a"b', Z)) && N.pruefeTitel('Der Schatz', Z) === null && N.pruefeTitel('Anjas Höhle') === null);
  // direkt in einen leeren Ordner (nur .vscode darin), und was die Erweiterung vorschlägt
  const leer = path.join(path.dirname(tmp), 'leer'); fs.mkdirSync(path.join(leer, '.vscode'), { recursive: true });
  const d = N.anlegen(VOR, { wurzel: leer, direkt: true }, 'Direkt');
  pruef('Neues Abenteuer: direkt in den leeren Ordner', d === leer && fs.existsSync(path.join(leer, 'start.abt')) && !N.leer(leer) && /nicht mehr leer/.test(N.pruefeTitel('Noch eins', { wurzel: leer, direkt: true })));
  const leer2 = path.join(path.dirname(tmp), 'leer2'); fs.mkdirSync(leer2);
  const V = N.vorschlaege([leer2, o, REPO, path.join(REPO, 'docs')], '', K.repoVon);
  pruef('Vorschläge: leer direkt, neben dem Abenteuer, im Repo abenteuer, sonst darin', V.length === 4 && V[0].wurzel === leer2 && V[0].direkt && V[1].wurzel === tmp && !V[1].direkt && V[2].wurzel === path.join(REPO, 'abenteuer') && V[3].wurzel === path.join(REPO, 'docs') && !V[3].direkt, V);
  pruef('Vorschläge: nichts offen, nichts eingestellt, also kein Benutzerordner', N.vorschlaege([], '', K.repoVon).length === 0 && N.vorschlaege([], tmp, K.repoVon)[0].wurzel === tmp);
  // als ZIP: von Python gelesen, also von fremder Hand geprüft
  fs.mkdirSync(path.join(o, '.vscode')); fs.writeFileSync(path.join(o, '.vscode/settings.json'), '{}'); fs.mkdirSync(path.join(o, 'quelle')); fs.writeFileSync(path.join(o, 'quelle/roh.txt'), 'x');
  fs.mkdirSync(path.join(o, 'bilder/wand'), { recursive: true }); fs.writeFileSync(path.join(o, 'bilder/wand/Höhle.png'), Buffer.from([1, 2, 3])); fs.writeFileSync(path.join(o, 'leer.txt'), '');
  const P0 = require('../packe'); P0.packe(o); const z = P0.packe(o), aus = path.join(path.dirname(tmp), 'aus'), py = require('child_process').spawnSync('python', ['-c', 'import sys,zipfile; z=zipfile.ZipFile(sys.argv[1]); assert z.testzip() is None; z.extractall(sys.argv[2])', z.datei, aus], { encoding: 'utf8' });
  pruef('ZIP: liegt neben dem Ordner und ist heil', z.datei === o + '.zip' && py.status === 0, py.stderr);
  const alle = fs.readdirSync(aus, { recursive: true, withFileTypes: true }).filter(e => e.isFile()).map(e => path.relative(aus, path.join(e.parentPath || e.path, e.name)).replace(/\\/g, '/'));
  pruef('ZIP: Inhalt gleich, ohne .vscode und quelle', alle.length === z.anzahl && alle.includes('anjas_hoehle/bilder/wand/Höhle.png') && !alle.some(n => /vscode|quelle/.test(n)) && alle.every(n => fs.readFileSync(path.join(aus, n)).equals(fs.readFileSync(path.join(tmp, n)))), alle);
  fs.rmSync(path.dirname(tmp), { recursive: true, force: true });
}
// package.json: jeder Befehl ist angemeldet, jede Seite der Einführung gibt es, ihre Knöpfe zeigen auf Befehle
{
  const P = JSON.parse(fs.readFileSync(path.join(__dirname, '../package.json'), 'utf8')), E0 = fs.readFileSync(path.join(__dirname, '../extension.js'), 'utf8'), B = P.contributes.commands.map(c => c.command);
  for (const b of B) pruef('Befehl angemeldet: ' + b, E0.includes(`registerCommand('${b}'`));
  for (const s of P.contributes.walkthroughs[0].steps) {
    pruef('Einführung: Seite ' + s.media.markdown, fs.existsSync(path.join(__dirname, '..', s.media.markdown)));
    for (const [, b] of s.description.matchAll(/\(command:([\w.]+)\)/g)) pruef('Einführung: Befehl ' + b, B.includes(b));
    for (const e of s.completionEvents) if (e.startsWith('onContext:')) pruef('Einführung: Merkmal ' + e, E0.includes(`kontext('${e.slice('onContext:dsaScript.'.length)}'`));
  }
}

// Grammatik: jede Regel muss sich übersetzen lassen, Stichproben
const G = JSON.parse(fs.readFileSync(path.join(__dirname, '../syntaxes/dsa-script.tmLanguage.json'), 'utf8')), R = {};
for (const [k, v] of Object.entries(G.repository)) { try { R[k] = new RegExp(v.match || v.begin, 'u'); } catch (e) { pruef('Regel ' + k, false, e.message); } }
const trifft = (regel, zeile, teil) => { const m = R[regel].exec(zeile); return m && (teil === undefined || m.slice(1).includes(teil) || m[0].trim() === teil); };
pruef('Grammatik: Kopf', trifft('kopf', 'funktion witwe(satz)', 'witwe'));
pruef('Grammatik: Block mit Ereignis', trifft('block', 'bei zeit_tag', 'zeit_tag'));
pruef('Grammatik: Anweisung', trifft('anweisung', '  ausgabe "x"', 'ausgabe') && trifft('anweisung', '  bild_ende', 'bild_ende'));
pruef('Grammatik: keine Anweisung', !trifft('anweisung', '  wenn x') && !trifft('anweisung', '  held = 3') && !trifft('anweisung', '  zurück 1'));
pruef('Grammatik: Gruppe', trifft('gruppe', 'gib gegenstände.seil', 'seil'));
pruef('Grammatik: Würfel', trifft('zahl', 'x = 2W6', '2W6'));
pruef('Grammatik: Stichwort mit Umlaut', trifft('steuerung', '  für jeden held', 'für'));

// Einrücken nach Blockzeilen
const E = new RegExp(JSON.parse(fs.readFileSync(path.join(__dirname, '../language-configuration.json'), 'utf8')).indentationRules.increaseIndentPattern, 'u');
pruef('Einrücken nach wenn', E.test('  wenn auftrag')); pruef('Einrücken nach gebäude', E.test('  gebäude "Haus"')); pruef('Einrücken nach bilder allein', E.test('  bilder'));
pruef('kein Einrücken nach bilder stein', !E.test('  bilder stein')); pruef('kein Einrücken nach ausgabe', !E.test('  ausgabe "wenn"'));

// namen.json und Verweise: aus der Tabelle zurück zu allen Stellen
pruef('Einrücken nach gebäude namen.x', E.test('  gebäude namen.haus_der_witwe'));
const vw = K.verweise('namen.haus_der_witwe', vorlage).map(v => v.datei + ':' + v.zeile).sort();
pruef('Verweise auf namen.haus_der_witwe: Skript, Stadtplan, Eintrag', vw.length === 3 && vw.some(v => v.startsWith('start.abt:')) && vw.some(v => v.startsWith('orte/dorf.json:')) && vw.some(v => v.startsWith('allgemein/namen.json:')), vw);
const vt = K.verweise('texte.brunnen_gerücht', vorlage); pruef('Verweise auf texte.brunnen_gerücht', vt.some(v => v.datei === 'start.abt') && vt.some(v => v.datei === 'allgemein/texte_de.json'), vt);
pruef('Verweis mit Umlaut im Namen', K.verweise('texte.brunnen_gerücht', vorlage).length === vt.length);
pruef('Übersetzung zählt als Verweis', K.verweise('texte.feuerauge_glueht', bs).some(v => v.datei === 'allgemein/texte_en.json'));
// ressourcen.json: Namen für Dateien, im Skript ressourcen.name
const mu = K.abenteuer(path.join(REPO, 'abenteuer/muehle'));
pruef('ressourcen.json gelesen', mu.ressourcen.get('pistole')?.text === 'bilder/pistole_klein.png', [...mu.ressourcen]);
pruef('Vorschlag ressourcen.', labels(K.vorschlaege('  icon ressourcen.pi', mu, L)).includes('pistole'));
const hr = K.hilfe('ressourcen.pistole', '', { ...mu, bildUrl: d => 'datei:' + d }, L); pruef('Hilfe zu ressourcen. mit Bild', hr.includes('bilder/pistole_klein.png') && hr.includes('![bilder/pistole_klein.png](datei:bilder/pistole_klein.png)'), hr);
{ const s = K.stelleBei('    "reise_110_123.abt:55",', 10, { ordner: 'X' }); pruef('Stelle in nutzung.json', s && s.datei.endsWith('reise_110_123.abt') && s.zeile === 55 && s.spalte === 5, s); pruef('keine Stelle neben dem Text', !K.stelleBei('    "reise_110_123.abt:55",', 1, { ordner: 'X' })); }
pruef('Gehe zu ressourcen.json', K.definition('ressourcen.pistole', '', mu)?.datei.replace(/\\/g, '/').endsWith('allgemein/ressourcen.json'));
pruef('Verweise auf ressourcen.pistole', K.verweise('ressourcen.pistole', mu).map(v => v.datei).sort().join() === 'allgemein/ressourcen.json,start.abt');
// Umbenennen: Eintrag, Verweise in Skript und JSON, Übersetzungen
const um = K.umbenennen('namen.haus_der_witwe', 'witwenhaus', vorlage).aenderungen || [];
pruef('Umbenennen namen.: Skript, Stadtplan, Eintrag', um.length === 3 && um.every(a => a.text === 'witwenhaus') && um.some(a => a.datei === 'orte/dorf.json') && um.some(a => a.datei === 'allgemein/namen.json'), um);
const zs = vorlage.zeilen['start.abt'], a0 = um.find(a => a.datei === 'start.abt'); pruef('Umbenennen trifft nur den Namen', zs[a0.zeile - 1].substr(a0.spalte, a0.laenge) === 'haus_der_witwe', zs[a0.zeile - 1]);
const aj = um.find(a => a.datei === 'orte/dorf.json'); pruef('Umbenennen in JSON trifft nur den Namen', vorlage.json['orte/dorf.json'][aj.zeile - 1].substr(aj.spalte, aj.laenge) === 'haus_der_witwe');
pruef('Umbenennen mit Übersetzung', (K.umbenennen('texte.feuerauge_glueht', 'glut', bs).aenderungen || []).some(a => a.datei === 'allgemein/texte_en.json'));
{ // ungespeicherte Zeilen im Editor: Umbenennen trifft die Zeile, die dort steht
  const o = path.join(__dirname, '../../../abenteuer/vorlage'), t = fs.readFileSync(path.join(o, 'start.abt'), 'utf8'), a = K.umbenennen('texte.ankunft', 'willkommen', K.abenteuer(o)).aenderungen.find(x => x.datei === 'start.abt'), b = K.umbenennen('texte.ankunft', 'willkommen', K.abenteuer(o, null, new Map([['start.abt', '\n\n' + t]]))).aenderungen.find(x => x.datei === 'start.abt');
  pruef('Umbenennen: ungespeicherter Text zählt', b.zeile === a.zeile + 2, [a, b]);
}
pruef('Umbenennen: Name schon da', /gibt es schon/.test(K.umbenennen('texte.ankunft', 'brunnen_gerücht', vorlage).fehler));
pruef('Umbenennen: falsche Zeichen', /Kleinbuchstaben/.test(K.umbenennen('texte.ankunft', 'An Kunft', vorlage).fehler));
pruef('Umbenennen: Vorsatz darf mit', (K.umbenennen('texte.ankunft', 'texte.ankommen', vorlage).aenderungen || [])[0]?.text === 'ankommen');
pruef('Umbenennen: kein texte.', /geht bei texte/.test(K.umbenennen('gegenstände.seil', 'x', vorlage).fehler));
pruef('Vorschlag namen.', labels(K.vorschlaege('  ort dorf namen.', vorlage, L)).includes('birkenau'));
pruef('Hilfe zu namen.birkenau', /Birkenau/.test(K.hilfe('namen.birkenau', '', vorlage, L) || ''));
pruef('Gehe zu namen.birkenau', (K.definition('namen.birkenau', '', vorlage) || {}).datei?.endsWith('namen.json'));
const dz = vorlage.json['orte/dorf.json'], dk = dz.findIndex(s => s.includes('"K"'));
pruef('JSON: Wort unter dem Cursor', (K.jsonWort('dorf.json', dz[dk], dz[dk].indexOf('namen.') + 2) || {}).wort === 'namen.krämerladen');
pruef('JSON: Eintrag in namen.json', (K.jsonWort('namen.json', ' "birkenau": "Birkenau",', 4) || {}).wort === 'namen.birkenau');
pruef('JSON: kein Wort im Text', !K.jsonWort('dorf.json', '  "felder": {"p": "platz"}', 20));
pruef('JSON: Gebäudearten, ohne die schon im Plan', labels(K.jsonVorschlaege(dz, dk, dz[dk].indexOf('krämer'), vorlage, L)).includes('schmied') && !labels(K.jsonVorschlaege(dz, dk, dz[dk].indexOf('krämer'), vorlage, L)).includes('herberge'));
const gz = K.abenteuer(path.join(REPO, 'abenteuer/sonnenkoenig')), gj = gz.json['orte/grab.json'], gn = gj.findIndex(s => s.includes('"monster.steppenhund"'));
pruef('JSON: Monster bei art im Kampf', labels(K.jsonVorschlaege(gj, gn, gj[gn].indexOf('monster.steppenhund'), gz, L)).includes('monster.oger'));
{ const kz = vorlage.json['orte/keller.json'], zn = kz.findIndex(s => /"gegner": \["monster\.spinnenmutter"/.test(s)); pruef('JSON: Monster in der Liste gegner, auch eigene', ['monster.oger', 'monster.spinnenmutter'].every(n => labels(K.jsonVorschlaege(kz.map((s, i) => i === zn ? s.replace(/\[.*$/, '["') : s), zn, kz[zn].indexOf('[') + 2, vorlage, L)).includes(n)), labels(K.jsonVorschlaege(kz.map((s, i) => i === zn ? s.replace(/\[.*$/, '["') : s), zn, kz[zn].indexOf('[') + 2, vorlage, L)).slice(0, 5)); }
pruef('JSON: Blickrichtungen, ohne die schon im Dokument', labels(K.jsonVorschlaege(['{"blick": "nord"}', '{"blick": "'], 1, 11, gz, L)).join() === 'ost,süd,west', labels(K.jsonVorschlaege(['{"blick": "nord"}', '{"blick": "'], 1, 11, gz, L)));
const gb = gj.findIndex(s => s.includes('"beute"'));
pruef('JSON: Gegenstände in beute', labels(K.jsonVorschlaege(gj, gb, gj[gb].lastIndexOf('"') , gz, L)).includes('gegenstände.goldschmuck'));
{ const kz = vorlage.json['orte/keller.json'], zn = kz.findIndex(x => x.includes('"art": "ausgang"')); pruef('JSON: Hilfe zur art ausgang', /führt aus dem Dungeon/.test(K.kartenHilfe(kz, zn, kz[zn].indexOf('"ausgang"') + 2) || '')); }
pruef('Hilfe: kampfausgang und kampfplätze', /alle Gegner sind besiegt/.test(K.hilfe('kampfausgang.gewonnen', '  wenn kampf(2) = kampfausgang.gewonnen', vorlage, L) || '') && /Kampfplatz 101/.test(K.hilfe('kampfplätze.dungeon_gewölbe', '  x = kampfplätze.dungeon_gewölbe', vorlage, L) || ''), K.hilfe('kampfausgang.gewonnen', '  wenn kampf(2) = kampfausgang.gewonnen', vorlage, L));
pruef('JSON: Kampfplätze mit Namen und Hilfe', (r => r && r.liste.some(x => x.label === 'kampfplätze.dungeon_gewölbe' && /Kampfplatz 101/.test(x.doku || '')))(K.jsonVorschlaege(['  "kampfplatz": "'], 0, 17, vorlage, L)));
pruef('JSON: texte. im Wert', labels(K.jsonVorschlaege(['  "haustür": ["texte.'], 0, 21, vorlage, L)).includes('haustür_da'));
{   // die Listen gleich wie in daten.c
  const c = fs.readFileSync(path.join(REPO, 'Nativ/abenteuer/daten.c'), 'latin1'), liste = n => JSON.parse('[' + new RegExp(`const ${n}\\[\\] = \\{ (.*?), NULL \\}`).exec(c)[1] + ']');
  for (const n of Object.keys(K.JSONWERTE)) pruef('JSONWERTE.' + n + ' wie in daten.c', K.JSONWERTE[n].map(K.ascii).join() === liste(n).join(), [K.JSONWERTE[n].map(K.ascii), liste(n)]);
}

// Felder mit Namen auch nach eingang, kartenfeld_setze und kartenfeld(
{ const S = vorlage.zeilen['start.abt'], kz = S.findIndex(z => /kartenfeld_setze geheimwand/.test(z)), ez = S.findIndex(z => /^\s+eingang eingang, nord/.test(z)), Z = vorlage.json['orte/keller.json'];
  const d = K.definition('geheimwand', S[kz], vorlage, { datei: 'start.abt', zeile: kz }); pruef('Feld: F12 von kartenfeld_setze geheimwand in die Karte', d && d.datei.endsWith(path.join('orte', 'keller.json')) && /"geheimwand"/.test(Z[d.zeile - 1]), d);
  const e = K.definition('eingang', S[ez], vorlage, { datei: 'start.abt', zeile: ez }); pruef('Feld: F12 von eingang eingang in die Karte', e && e.datei.endsWith(path.join('orte', 'keller.json')) && /"eingang"/.test(Z[e.zeile - 1]), e);
  let r = K.vorschlaege(S[kz].replace(/geheimwand.*$/, ''), vorlage, L, false, null, { datei: 'start.abt', zeile: kz }); pruef('Feld: Vorschläge nach kartenfeld_setze', r && r.liste.some(x => x.label === 'geheimwand') && r.liste.some(x => x.label === 'schatz'), r && r.liste.map(x => x.label));
  r = K.vorschlaege('      wenn kartenfeld(', vorlage, L, false, null, { datei: 'start.abt', zeile: kz }); pruef('Feld: Vorschläge nach kartenfeld(', r && r.liste.some(x => x.label === 'tafel'), r && r.liste.map(x => x.label));
  r = K.vorschlaege('  eingang ', vorlage, L, false, null, { datei: 'start.abt', zeile: ez }); pruef('Feld: Vorschläge nach eingang', r && r.liste.some(x => x.label === 'eingang'), r && r.liste.map(x => x.label)); }
// Marken einer Karte: "stelle fackel" im Skript und "f": "fackel" in orte/keller.json zeigen aufeinander
{ const S = vorlage.zeilen['start.abt'], st = S.findIndex(z => /^\s+stelle fackel/.test(z)), wo = { datei: 'start.abt', zeile: st }, Z = vorlage.json['orte/keller.json'];
  const mz = Z.findIndex(z => /"f"\s*:\s*"fackel"/.test(z)) + 1;
  const d = K.definition('fackel', S[st], vorlage, wo); pruef('Marke: F12 von stelle fackel in die Karte', d && d.datei.endsWith(path.join('orte', 'keller.json')) && d.zeile === mz, d);
  const v = K.verweise('fackel', vorlage, wo).map(x => x.datei + ':' + x.zeile); pruef('Marke: Verweise auf fackel', v.includes('orte/keller.json:' + mz) && v.includes('start.abt:' + (st + 1)) && v.length === 3, v);
  const j = K.jsonMarke('orte/keller.json', Z, mz - 1, Z[mz - 1].indexOf('fackel') + 2, vorlage); pruef('Marke: Name in der Karte erkannt', j && j.wort === 'fackel' && j.karte === 'orte/keller.json', j);
  const dj = j && K.definition(j.wort, '', vorlage, { json: j.karte, zeile: mz - 1 }); pruef('Marke: F12 aus der Karte zum Block', dj && dj.datei.endsWith('start.abt') && dj.zeile === st + 1, dj);
  const tz = Z.findIndex(z => /"feld": "spinnen"/.test(z)), tj = K.jsonMarke('orte/keller.json', Z, tz, Z[tz].indexOf('"spinnen"') + 2, vorlage);
  const dt = tj && K.definition(tj.wort, '', vorlage, { json: tj.karte, zeile: tz }); pruef('Marke: "feld": "spinnen" ohne Block springt zum Feld', dt && dt.datei.endsWith('keller.json') && dt.zeile === Z.findIndex(z => /"5,2"\s*:/.test(z)) + 1, dt);
  pruef('Marke: kein Treffer bei "art": "truhe"', !K.jsonMarke('orte/keller.json', Z, Z.findIndex(z => /"kiste"/.test(z)), Z[Z.findIndex(z => /"kiste"/.test(z))].indexOf('"truhe"') + 2, vorlage));
  const h = K.hilfe('fackel', S[st], vorlage, L, wo); pruef('Marke: Hilfe im Skript', /Feld `fackel`[^]*Buchstabe `f`, Ebene 0, x 8, y 8/.test(h || ''), h);
  const hj = K.hilfe('fackel', '', vorlage, L, { json: 'orte/keller.json', zeile: mz - 1 }); pruef('Marke: Hilfe in der Karte nennt den Block', /start\.abt:\d+ `stelle fackel`/.test(hj || '') && !/#/.test(hj), hj);
  const vs = K.vorschlaege('  stelle ', vorlage, L, true, null, wo); pruef('Marke: Vorschläge nach stelle', ['fackel', 'eingang', 'treppe', 'kiste'].every(n => labels(vs).includes(n)) && !labels(vs).includes('brunnen'), labels(vs));
  const bz = S.findIndex(z => /^\s+stelle brunnen/.test(z)); pruef('Marke: Vorschläge im Dorf', labels(K.vorschlaege('  truhe ', vorlage, L, true, null, { datei: 'start.abt', zeile: bz })).sort().join() === 'brunnen,platz');
  const fz = Z.findIndex(z => /"f"\s*:/.test(z)), fp = K.markeImPlan(Z, fz, Z[fz].indexOf('"f"') + 1); pruef('Marke: Buchstabe springt ins Feld im Plan', fp && Z[fp.ziel.zeile][fp.ziel.spalte] === 'f' && fp.ziel.zeile === Z.findIndex(z => /"########f#######"/.test(z)), fp);
  const pzn = Z.findIndex(z => /"########f#######"/.test(z)), pm = K.planMarke(Z, pzn, Z[pzn].indexOf('f')); pruef('Plan: Zeichen einer Marke springt zu ihrem Buchstaben', pm && pm.name === 'fackel' && pm.ziel.zeile === fz && Z[pm.ziel.zeile][pm.ziel.spalte] === 'f', pm);
  pruef('Plan: Wand ist keine Marke', !K.planMarke(Z, pzn, Z[pzn].indexOf('#')));
  pruef('Plan: Verweise der Marke nennen ihr Feld im Plan', K.verweise('fackel', vorlage, { json: 'orte/keller.json', zeile: fz }).some(v => v.zeile === pzn + 1 && Z[pzn][v.spalte] === 'f'));
  pruef('Plan: Hilfe verlinkt alle Zeichen', /daten\.md#zeichen-in-den-ebenen/.test(K.kartenHilfe(Z, pzn, Z[pzn].indexOf('f'))));
  pruef('Marke: Name springt nicht in den Plan', !K.markeImPlan(Z, fz, Z[fz].indexOf('fackel') + 2));
  { const lz = Z.findIndex(z => /"5,2": "spinnen"/.test(z)), kz = Z.findIndex(z => /"feld": "spinnen"/.test(z)), kj = K.jsonMarke('orte/keller.json', Z, kz, Z[kz].indexOf('spinnen') + 2, vorlage);
    const kd = kj && K.definition(kj.wort, '', vorlage, { json: kj.karte, zeile: kz });
    pruef('Feld mit Lage: "feld": "spinnen" im Kampf springt zu "5,2"', kd && kd.zeile === lz + 1, { kd, lz });
    pruef('Feld mit Lage: "flucht" ist ein Verweis', K.verweise('spinnen', vorlage, { json: 'orte/keller.json', zeile: lz }).length >= 2 && K.verweise('vor_der_mutter', vorlage, { json: 'orte/keller.json', zeile: lz + 1 }).some(v => v.zeile === Z.findIndex(z => /"flucht": "vor_der_mutter"/.test(z)) + 1));
    pruef('Feld mit Lage: Hilfe nennt Ebene und Feld', /Feld `spinnen`[^]*Ebene 0, x 5, y 2/.test(K.hilfe('spinnen', '', vorlage, L, { json: 'orte/keller.json', zeile: lz }) || ''), K.hilfe('spinnen', '', vorlage, L, { json: 'orte/keller.json', zeile: lz }));
    pruef('Feld mit Lage: kein Sprung in den Plan', !K.markeImPlan(Z, lz, Z[lz].indexOf('"5,2"') + 2));
    pruef('Feld mit Lage: Vorschlag nach stelle', labels(K.vorschlaege('  stelle ', vorlage, L, true, null, wo)).includes('spinnen')); }
  pruef('Marke: stelle mit Koordinaten bleibt ohne Marke', !K.definition('0', '  stelle 0,5,11', vorlage, { datei: 'start.abt', zeile: st })); }

t = K.vorschlaege('      wenn held.a', vorlage, L); pruef('wer.: Werte eines Helden', t.teil === 'a' && labels(t).includes('ae') && labels(t).includes('talent') && !labels(t).includes('held.ae'), labels(t).slice(0, 8));
ht = K.hilfe('held.ae', '      wenn held.ae < 3', vorlage, L); pruef('Hilfe zu wer.ae', /Wert eines Helden: `held\.ae`/.test(ht) && /Astralpunkte/.test(ht), ht);
ht = K.hilfe('wer.talent', '  wenn wer.talent[talente.klettern] > 3', vorlage, L); pruef('Hilfe zu wer.talent nennt die Klammer', /`wer\.talent\[\.\.\.\]`/.test(ht), ht);

// Kämpfe mit Namen: aus der Karte der Vorlage
t = K.vorschlaege('    wenn kampf = kämpfe.', vorlage, L); pruef('Vorschläge kämpfe.', labels(t).join() === 'spinnen,spinnenmutter', labels(t));
ht = K.hilfe('kämpfe.spinnenmutter', '', vorlage, L); pruef('Hilfe zum Kampf', /1x spinnenmutter/.test(ht) && /keller\.json, Zeile/.test(ht), ht);
{ const d = K.definition('kämpfe.spinnenmutter', '', vorlage, {}), kz = fs.readFileSync(path.join(REPO, 'abenteuer/vorlage/orte/keller.json'), 'utf8').split(/\r?\n/); pruef('F12 zum Kampf', d && /keller\.json$/.test(d.datei) && kz[d.zeile - 1].includes('"name": "spinnenmutter"'), d);
  const u = K.umbenennen('kämpfe.spinnenmutter', 'mutter', vorlage).aenderungen; pruef('Kampf umbenennen: Skript und Karte', u && u.length === 2 && u.every(x => x.laenge === 13 && x.text === 'mutter'), u); }

// Gebäudearten (allgemein/gebaeudearten.json) und Aussehen: die Mühle
{
  const mu = K.abenteuer(path.join(REPO, 'abenteuer/muehle')), dz = fs.readFileSync(path.join(REPO, 'abenteuer/muehle/orte/dorf.json'), 'utf8').split(/\r?\n/), nr = dz.findIndex(z => /"M":/.test(z));
  pruef('Ordner der eigenen Aussehen', mu.aussehen.includes('muehle'), mu.aussehen);
  const w = K.jsonWort('dorf.json', dz[nr], dz[nr].indexOf('gebäudearten.mühle') + 3);
  pruef('Wort gebäudearten.x im Plan', w && w.wort === 'gebäudearten.mühle', w);
  const h = K.hilfe('gebäudearten.mühle', '', mu, L, {}); pruef('Hilfe zur Gebäudeart', /wie `sonder`/.test(h) && /bilder\/gebaeude\/muehle/.test(h), h);
  const d = K.definition('gebäudearten.mühle', '', mu, {}); pruef('F12 zur Gebäudeart', d && /gebaeudearten\.json$/.test(d.datei) && d.zeile === 2, d);
  const z = dz[nr].slice(0, dz[nr].indexOf('"art": "') + 8), r = K.jsonVorschlaege([...dz.slice(0, nr), z], nr, z.length, mu, L);
  pruef('Vorschläge für art im Plan', labels(r).includes('gebäudearten.mühle') && labels(r).includes('wohnhaus') && labels(r).includes('schmied'), labels(r));
  const g = ['{', '  "x": {"wie": "sonder", "aussehen": "'], ra = K.jsonVorschlaege(g, 1, g[1].length, mu, L);
  pruef('Vorschläge für aussehen', labels(ra).includes('aussehen.blockhaus') && labels(ra).includes('muehle'), labels(ra));
  const gw = ['{', '  "x": {"wie": "'], rw = K.jsonVorschlaege(gw, 1, gw[1].length, mu, L);
  pruef('Vorschläge für wie', labels(rw).includes('wohnhaus') && !labels(rw).includes('tempel'), labels(rw));
  pruef('Hilfe zu aussehen.x', /Blockhaus/.test(K.hilfe('aussehen.blockhaus', '', mu, L, {}) || ''));
}

// Hausbilder: aus vorne.png und seite.png die 20 Bilder eines Hauses (braucht SCHICK.DAT, sonst übersprungen)
{
  const H = require('../hausbilder'), os = require('os'), muehle = path.join(REPO, 'abenteuer/muehle/bilder/gebaeude/muehle');
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'hausbilder-'));
  pruef('Hausbilder: ohne vorne.png eine Meldung', /vorne\.png fehlt/.test(H.bauen(tmp).fehler || ''));
  for (const [n, f] of [[0, 'vorne.png'], [10, 'seite.png']]) fs.copyFileSync(path.join(muehle, `HOUSE1_${String(n).padStart(2, '0')}.png`), path.join(tmp, f));
  const r = H.bauen(tmp);
  if (/SCHICK\.DAT/.test(r.fehler || '')) console.log('Hausbilder: übersprungen, SCHICK.DAT fehlt');
  else {
    pruef('Hausbilder: 20 Bilder', r.dateien && r.dateien.length === 20 && r.form === 1, r);
    let gleich = 0, alle = 0, farben = true;
    for (let n = 0; n < 20 && r.dateien; n++) {
      const name = `HOUSE1_${String(n).padStart(2, '0')}.png`, a = H.pngLesen(fs.readFileSync(path.join(tmp, name))), b = H.pngLesen(fs.readFileSync(path.join(muehle, name)));
      pruef('Hausbilder: Größe ' + name, a.w === b.w && a.h === b.h, [a.w, a.h, b.w, b.h]);
      for (let i = 0; i < a.index.length; i++) { const v = a.index[i]; if (v !== 128 && (v < 129 || v > 159)) farben = false; alle++; if ((v === 128) === (b.index[i] === 128)) gleich++; }
    }
    pruef('Hausbilder: nur Hausfarben', farben);
    pruef('Hausbilder: Umriss wie das Vorbild', gleich / alle > 0.97, gleich / alle);
    // Häuser des Spiels als Vorlage: vier Ordner mit 20 Bildern, vorne.png und seite.png; neu gerechnet fast gleich dem Original
    const g = path.join(tmp, 'abt'), v = H.vorlagenAuspacken(path.join(g, 'bilder', 'gebaeude'));
    pruef('Vorlagen: vier Ordner', v.ordner && v.ordner.join() === 'vorlage_steinhaus,vorlage_blockhaus,vorlage_fachwerk,vorlage_ziegeldach', v);
    const fw = path.join(g, 'bilder', 'gebaeude', 'vorlage_fachwerk'), orig = n => H.pngLesen(fs.readFileSync(path.join(fw, `HOUSE3_${String(n).padStart(2, '0')}.png`)));
    fs.writeFileSync(path.join(fw, 'vorne.txt'), 'x'); const nochmal = H.vorlagenAuspacken(path.join(g, 'bilder', 'gebaeude')); pruef('Vorlagen: vorhandene bleiben unangetastet', !nochmal.ordner.length && nochmal.da.length === 4 && fs.existsSync(path.join(fw, 'vorne.txt')), nochmal); fs.unlinkSync(path.join(fw, 'vorne.txt'));
    pruef('Vorlagen: 22 Dateien je Ordner', fs.readdirSync(fw).length === 22, fs.readdirSync(fw));
    const vo = H.pngLesen(fs.readFileSync(path.join(fw, 'vorne.png'))), o0 = orig(0);
    pruef('Vorlagen: vorne.png doppelt so groß wie Bild 0', vo.w === o0.w * 2 && vo.h === o0.h * 2, [vo.w, vo.h, o0.w, o0.h]);
    const kopie = path.join(g, 'bilder', 'gebaeude', 'mein_fachwerk'); fs.cpSync(fw, kopie, { recursive: true });
    const alt = Array.from({ length: 20 }, (_, n) => orig(n)), r2 = H.bauen(kopie);
    pruef('Vorlagen: neu gerechnet als Haus 3', r2.form === 3 && r2.dateien.length === 20, r2);
    let g2 = 0, a2 = 0; for (let n = 0; n < 20; n++) { const x = H.pngLesen(fs.readFileSync(path.join(kopie, r2.dateien[n]))); for (let i = 0; i < x.index.length; i++) { a2++; if ((x.index[i] === 128) === (alt[n].index[i] === 128)) g2++; } }
    pruef('Vorlagen: neu gerechnet, Umriss wie das Spiel', g2 / a2 > 0.97, g2 / a2);
    fs.writeFileSync(path.join(g, 'start.abt'), '');
    // JPG: Hausbilder aus vorne.jpg (progressiv), gepackt unter der Grenze des Spiels
    const jp = path.join(tmp, 'jpg'); fs.mkdirSync(jp); fs.copyFileSync(path.join(__dirname, 'bilder/haus.jpg'), path.join(jp, 'vorne.jpg'));
    const rj = H.bauen(jp); pruef('JPG: Hausbilder aus vorne.jpg', rj.dateien && rj.dateien.length === 20 && rj.bytes <= 64000, rj);
    // zu fein: glätten, zuerst die kleinen und schrägen Bilder, die großen von vorn (0, 1, 10, 11) bleiben, wenn es reicht
    const ki = path.join(REPO, 'abenteuer/muehle/bilder/gebaeude/blockhaus_chatgpt'), roh = path.join(tmp, 'roh'), glatt = path.join(tmp, 'glatt');
    for (const o of [roh, glatt]) { fs.mkdirSync(o); for (const f of ['vorne.jpg', 'seite.jpg']) fs.copyFileSync(path.join(ki, f), path.join(o, f)); }
    const rr = H.bauen(roh, { grenze: 1e9 }), rg = H.bauen(glatt);
    pruef('Zu fein: ohne Glätten über der Grenze, geglättet darunter', rr.bytes > 64000 && rg.bytes <= 64000 && rg.bytes > 63000 && rg.hinweise.some(h => /zu fein/.test(h)), [rr.bytes, rg.bytes]);
    const gleichBild = n => { const f = `HOUSE1_${String(n).padStart(2, '0')}.png`; return fs.readFileSync(path.join(roh, f)).equals(fs.readFileSync(path.join(glatt, f))); };
    pruef('Zu fein: große Bilder von vorn unverändert, schräge geglättet', [0, 1, 10, 11].every(gleichBild) && ![5, 15].every(gleichBild));
    // Als Spielbild umrechnen
    const B = require('../bild'), gross = path.join(__dirname, 'bilder/haus_gross.jpg'), ziel = n => path.join(tmp, n);
    const farbenVon = f => { const x = H.pngLesen(fs.readFileSync(f)); const s = new Set(); for (let i = 0; i < x.w * x.h; i++) if (x.rgba[i * 4 + 3]) s.add(x.rgba.readUInt32BE(i * 4)); return { x, s }; };
    let u = B.umrechnen('ort', gross, ziel('ort.png')), f = farbenVon(ziel('ort.png'));
    pruef('Umrechnen: Ortsbild 208 × 135, höchstens 31 Farben und Schwarz', !u.fehler && f.x.w === 208 && f.x.h === 135 && f.s.size <= 32, [u, f.x.w, f.x.h, f.s.size]);
    u = B.umrechnen('karte', gross, ziel('karte.png')); f = farbenVon(ziel('karte.png'));
    pruef('Umrechnen: Landkarte 320 × 200, höchstens 31 Farben', !u.fehler && f.x.w === 320 && f.x.h === 200 && f.s.size <= 31, [u, f.s.size]);
    u = B.umrechnen('portraet', gross, ziel('kopf.png')); f = farbenVon(ziel('kopf.png'));
    const allg = new Set(B.ARTEN.portraet.feste.map(c => ((c[0] << 24) | (c[1] << 16) | (c[2] << 8) | 255) >>> 0));
    pruef('Umrechnen: Porträt 32 × 32 in den Farben des Spiels', !u.fehler && f.x.w === 32 && [...f.s].every(c => allg.has(c)), [u, f.s.size]);
    const ding = path.join(tmp, 'ding.png'); fs.writeFileSync(ding, H.pngSchreiben(16, 16, Buffer.alloc(256, 1).fill(0, 0, 128), Buffer.from([0, 0, 0, 200, 40, 40]), 0));
    u = B.umrechnen('gegenstand', ding, ziel('ding_aus.png')); f = farbenVon(ziel('ding_aus.png'));
    pruef('Umrechnen: Gegenstand 16 × 16, Durchsichtiges bleibt durchsichtig', !u.fehler && f.x.w === 16 && f.x.rgba[3] === 0 && f.x.rgba[255 * 4 + 3] === 255, [u, f.x.rgba[3], f.x.rgba[255 * 4 + 3]]);
    pruef('Umrechnen: neben die Eingabe, ein PNG wird nicht überschrieben', B.umrechnen('ort', ding).ausgabe === path.join(tmp, 'ding_spiel.png'));
    const kaputt = path.join(tmp, 'kaputt.png'); fs.writeFileSync(kaputt, fs.readFileSync(ding).subarray(0, 60)); pruef('Umrechnen: abgeschnittenes PNG, eine Meldung', /kein lesbares/.test(B.umrechnen('ort', kaputt).fehler || ''));
    pruef('Umrechnen: kein Bild, eine Meldung', /kein lesbares/.test(B.umrechnen('ort', path.join(__dirname, 'kern_test.js')).fehler || ''));
    pruef('Vorlagen: nicht im ZIP', !require('../packe').dateien(g).some(n => /vorlage_/.test(n)), require('../packe').dateien(g).length);
  }
  fs.rmSync(tmp, { recursive: true, force: true });
}

console.log(`Kern: ${schlecht ? 'NICHT ' : ''}BESTANDEN`); process.exitCode = schlecht ? 1 : 0;
