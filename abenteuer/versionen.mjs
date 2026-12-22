// versionen.json: was die Spielstände jeder herausgegebenen Version eines Abenteuers enthalten. Schreibt und liest nur das Werkzeug pruefen.mjs.
// Damit merkt die Prüfung eine vergessene Erhöhung von version und Merker, deren Wert eine neue Version verliert. Beschreibung: docs/dsa-script/spielstaende.md
import fs from 'node:fs'; import path from 'node:path';
const ascii = s => s.toLowerCase().replace(/ä/g, 'ae').replace(/ö/g, 'oe').replace(/ü/g, 'ue').replace(/ß/g, 'ss');
const ARTEN = { merker: 'Merker', inhalt: 'Inhalte', einmal: 'Einmal-Stellen', ort: 'Orte', kreuzung: 'Kreuzungen', dungeon: 'Dungeons', kampf: 'Kämpfe', gegenstand: 'eigene Gegenstände' };

/* Zeilen "art name [plätze]" aus dem Spiel -> { merker: { name: plätze }, ort: [namen], ... } */
function stand(zeilen) {
  const S = { version: 1 };
  for (const z of zeilen) {
    const [art, name, n] = z.split(' ');
    if (art === 'version') S.version = +name;
    else if (art === 'merker' || art === 'inhalt' || art === 'gegenstand') (S[art] ??= {})[name] = +n;
    else if (art in ARTEN) (S[art] ??= []).push(art === 'kampf' && /^\d+$/.test(name) ? +name : name);
  }
  return S;
}
function skripte(ordner) { return ['start.abt', ...(fs.existsSync(path.join(ordner, 'skripte')) ? fs.readdirSync(path.join(ordner, 'skripte')).filter(f => f.endsWith('.abt')).sort().map(f => 'skripte/' + f) : [])].filter(f => fs.existsSync(path.join(ordner, f))).map(f => [f, fs.readFileSync(path.join(ordner, f), 'utf8').replace(/\r/g, '')]); }
/* was umstellung-Blöcke setzen und welche alten Namen alter_wert liest */
function umstellungen(ordner) {
  const gesetzt = new Set(), gelesen = new Set(), entfaellt = new Set();
  for (const [, t] of skripte(ordner)) {
    let drin = false;
    for (const z of t.split('\n')) {
      if (/^\S/.test(z)) drin = /^umstellung\s/.test(z);
      else if (drin) { const m = z.match(/^\s+([^\s=:]+)\s*(?:\[[^\]]*\])?\s*=[^=]/); if (m) gesetzt.add(ascii(m[1])); }
      for (const m of z.matchAll(/alter_wert\(\s*"([^"]+)"/g)) gelesen.add(ascii(m[1]));
      for (const m of z.matchAll(/^\s+(?:entfällt|entfaellt)\s*\(?\s*"([^"]+)"/g)) entfaellt.add(ascii(m[1]));
    }
  }
  return { gesetzt, gelesen, entfaellt };
}
function wo(ordner, muster) {   // Datei und Zeile der ersten passenden Zeile
  for (const [f, t] of skripte(ordner)) { const i = t.split('\n').findIndex(z => muster.test(ascii(z))); if (i >= 0) return `${f}, Zeile ${i + 1}: `; }
  return 'start.abt: ';
}
const gleich = (a, b) => JSON.stringify(a ?? null) === JSON.stringify(b ?? null);
const ordnen = S => Object.fromEntries(Object.keys(ARTEN).filter(k => S[k]).map(k => [k, Array.isArray(S[k]) ? [...S[k]].sort((a, b) => a < b ? -1 : a > b ? 1 : 0) : Object.fromEntries(Object.entries(S[k]).sort())]));

// Steht oben in der Datei, damit niemand sie von Hand ändert
export const VERSIONEN_HINWEIS = 'Nicht von Hand ändern. Schreibt nur, wer das Abenteuer herausgibt: bei jeder neuen Version node abenteuer/pruefen.mjs <ordner> --version-festhalten. Hält fest, was die Spielstände jeder Version enthalten. Die Prüfung vergleicht damit und meldet, wenn eine Änderung alte Spielstände verdirbt. Bei einer Kopie als neues Abenteuer die Datei löschen.';
function schreibe(datei, V) {
  const z = ['{', `  "hinweis": ${JSON.stringify(VERSIONEN_HINWEIS)},`, `  "abenteuer": ${JSON.stringify(V.abenteuer)},`, '  "versionen": {'], e = Object.entries(V.versionen);
  e.forEach(([v, S], i) => { z.push(`    "${v}": {`); const k = Object.entries(S); k.forEach(([a, w], j) => z.push(`      "${a}": ${JSON.stringify(w).replace(/,/g, ', ').replace(/:/g, ': ')}${j < k.length - 1 ? ',' : ''}`)); z.push(`    }${i < e.length - 1 ? ',' : ''}`); });
  z.push('  }', '}', ''); fs.mkdirSync(path.dirname(datei), { recursive: true }); fs.writeFileSync(datei, z.join('\n'));
}

export function versionen(ordner, zeilen, festhalten) {
  const datei = path.join(ordner, 'meta', 'versionen.json'), jetzt = stand(zeilen), version = jetzt.version, neu = ordnen(jetzt), fehler = [], hinweise = [];
  const titel = (fs.existsSync(path.join(ordner, 'start.abt')) && fs.readFileSync(path.join(ordner, 'start.abt'), 'utf8').match(/^abenteuer "(.*)"/m)?.[1]) || '';
  let V = { abenteuer: titel, versionen: {} };
  if (fs.existsSync(datei)) {
    try { V = JSON.parse(fs.readFileSync(datei, 'utf8')); } catch (e) { fehler.push(`versionen.json: ${e.message}. Die Datei schreibt nur pruefen.mjs --version-festhalten`); return { fehler, hinweise }; }
    if (V.abenteuer !== titel) { hinweise.push(`versionen.json: gehört zu „${V.abenteuer}“, nicht zu „${titel}“. Bei einem neuen Abenteuer aus einer Kopie die Datei löschen`); return { fehler, hinweise }; }
  }
  const zahlen = Object.keys(V.versionen).map(Number).sort((a, b) => a - b), letzte = zahlen.at(-1), vorher = V.versionen[letzte];
  const vz = wo(ordner, /^version\s/);
  if (letzte > version) fehler.push(`${vz}version ${version}, aber Version ${letzte} ist schon herausgegeben (versionen.json). Die Version darf nur steigen`);
  else if (letzte === version && !gleich(vorher, neu)) {
    const was = Object.keys(ARTEN).filter(k => !gleich(vorher[k], neu[k])).map(k => ARTEN[k]).join(', ');
    fehler.push(`${vz}Version ${version} ist herausgegeben, seitdem haben sich geändert: ${was}. Alte Spielstände passen nicht mehr: version ${version + 1} schreiben und, wenn nötig, umstellung ${version + 1}. Eine Kopie als neues Abenteuer? Dann versionen.json löschen`);
  } else if (vorher && letzte < version) {
    const { gesetzt, gelesen, entfaellt } = umstellungen(ordner), A = vorher.merker ?? {}, N = neu.merker ?? {}, fort = (k, n) => !entfaellt.has(k === 'kampf' ? `kampf ${n}` : String(n));
    const weg = Object.keys(A).filter(m => !(m in N) && !gelesen.has(m) && fort('merker', m)), dazu = Object.keys(N).filter(m => !(m in A) && !gesetzt.has(m));
    for (const m of weg) hinweise.push(`${vz}der Merker ${m} aus Version ${letzte} fehlt, sein Wert geht in alten Spielständen verloren.${dazu.length ? ` Umbenannt? Dann in umstellung ${version}: ${dazu[0]} = alter_wert("${m}").` : ''} Nicht mehr gebraucht? Dann in umstellung ${version}: entfällt "${m}"`);
    for (const m of dazu) hinweise.push(`${wo(ordner, new RegExp(`^merker\\s+${m}\\b`))}der Merker ${m} ist neu seit Version ${letzte}. In alten Spielständen beginnt er mit seinem Anfangswert. Hängt er vom bisherigen Verlauf ab, in umstellung ${version} setzen`);
    for (const m of Object.keys(N)) if (m in A && A[m] !== N[m]) hinweise.push(`${wo(ordner, new RegExp(`^merker\\s+${m}\\b`))}${m} hat ${N[m]} Plätze statt ${A[m]}. Alte Spielstände füllen nur die ersten`);
    for (const k of ['ort', 'kreuzung', 'dungeon']) for (const n of (vorher[k] ?? []).filter(n => !(neu[k] ?? []).includes(n) && fort(k, n))) hinweise.push(`${vz}${ARTEN[k].slice(0, -1).replace('Ort', 'der Ort').replace('Kreuzung', 'die Kreuzung').replace('Dungeon', 'der Dungeon')} ${n} aus Version ${letzte} fehlt. Wer dort steht, beginnt am Anfang des Abenteuers. Gewollt: entfällt "${n}"`);
    for (const n of (vorher.einmal ?? []).filter(n => !(neu.einmal ?? []).includes(n) && fort('einmal', n))) hinweise.push(`${vz}stelle … einmal ${n} aus Version ${letzte} fehlt. Verschoben? Dann läuft sie in alten Spielständen noch einmal. Gewollt: entfällt "${n}"`);
    for (const n of Object.keys(vorher.inhalt ?? {}).filter(n => !(n in (neu.inhalt ?? {})) && fort('inhalt', n))) hinweise.push(`${vz}der Inhalt ${n} aus Version ${letzte} fehlt. Umbenannt? Dann ist die Truhe in alten Spielständen wieder voll. Gewollt: entfällt "${n}"`);
    for (const [n, nr] of Object.entries(vorher.gegenstand ?? {})) if ((neu.gegenstand ?? {})[n] !== nr) hinweise.push(`${wo(ordner, new RegExp(`^gegenstand\\s+${n}\\b`))}der Gegenstand ${n} hatte in Version ${letzte} die Nummer ${nr}, jetzt ${(neu.gegenstand ?? {})[n] ?? 'keine'}. Helden in alten Spielständen tragen dann etwas anderes. Neue Gegenstände nur hinten anfügen und keinen entfernen`);
    for (const n of (vorher.kampf ?? []).filter(n => !(neu.kampf ?? []).includes(n) && fort('kampf', n))) hinweise.push(`${vz}Kampf ${n} aus Version ${letzte} fehlt. Die Nummer nie für einen anderen Kampf wiederverwenden: In alten Spielständen gilt sonst seine Aufstellung, also wer schon tot ist. Gewollt: entfällt "kampf ${n}"`);
  }
  let meldung = '';
  if (festhalten && !fehler.length) {
    if (vorher && letzte === version) meldung = `versionen.json: Version ${version} war schon festgehalten`;
    else { V.versionen[version] = neu; V.abenteuer = titel; schreibe(datei, V); meldung = `versionen.json: Version ${version} festgehalten`; }
  } else if (festhalten) meldung = 'versionen.json: wegen der Fehler nichts festgehalten';
  return { fehler, hinweise, meldung };
}
