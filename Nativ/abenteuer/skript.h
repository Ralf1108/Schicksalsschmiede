/*
 * skript.h - die Skriptsprache der Abenteuer. Beschreibung fuer Autoren: docs/dsa-script/sprache.md
 *
 * Namen stehen hier ueberall ohne Umlaute (ae, oe, ue, ss), der Uebersetzer wandelt die des Skripts um.
 *
 * skript.c            uebersetzt den Text beim Laden in Anweisungen und fuehrt sie aus
 * skript_befehle.c    Befehle, die mehr tun als eine Funktion des Spiels aufzurufen
 * skript_tabellen.c   erzeugt aus befehle.txt: Merker, feste Namen, Befehle
 * skript_abenteuer.c  verbindet die Schnittstelle abenteuer.h mit den Ereignissen eines Skripts
 */
#ifndef SKRIPT_H
#define SKRIPT_H

#include <stdint.h>

/* Ereignisse: "bei <name> [schluessel] [(angaben)]". Namen gleich den Punkten in abenteuer.h. */
#define SKRIPT_EREIGNISSE(E) \
	E(neues_spiel) E(umstellung) E(ort_stelle) E(gebaeude) E(ort_bilder) E(weg_stelle) E(kreuzung_ankunft) E(dungeon_stelle) E(dungeon_schritt) E(dungeon_bilder) E(kampf_einleitung) E(truhe_oeffnen) E(truhe_falle) E(truhe_beute) \
	E(zeit_tick) E(zeit_5min) E(zeit_stunde) E(zeit_tag) E(zeit_monat) \
	E(hebel_da) E(hebel) E(dungeon_betreten) E(dungeon_verlassen) E(dungeon_untergang) E(tuer) E(gruppen_vereinen) E(gegenstand_abgelegt) E(gegenstand_benutzt) \
	E(kampf_merkmale) E(kampf_ausfall) E(lagerkampf) E(kampf_runde) E(kampf_gegner_neu) E(kampf_gegnerzug) E(kampf_gegner_tot) E(kampf_vorteil) E(kampf_waffenbonus) E(gegner_harmlos) E(nsc_kampfzug) \
	E(nsc_treffen) E(nsc_abschied) \
	E(stadt_merkmale) E(feldart) E(wunder_bonus) E(schmied_zu) E(schmied_anfang) E(schmied_schritt) E(feilschen_bonus) E(schatzkarte) E(ort_betreten) E(sondergebaeude) E(auskunft) \
	E(gespraech_schritt) E(gespraech_text) E(kneipe_geruecht) E(kneipe_zechkumpan) E(kneipe_auftrag) E(kneipe_folgen) \
	E(weg_gesperrt) E(weg_vorstrecke) E(weg_umkehr) E(weg_abzweig) E(reise_tag) E(reise_treffen) E(hafen_nummer) E(hafen_betreten) E(seereise_beginn) E(seereise_treffen) \
	E(reiseereignis) E(reise_begegnung) E(reise_kampf) E(seeereignis)
enum {
#define E(n) EV_##n,
	SKRIPT_EREIGNISSE(E)
#undef E
	EV_ZAHL, EV_FUNKTION, EV_ERSETZT
};
extern const char *const skript_ereignisnamen[EV_ZAHL];
#define SKRIPT_ALLE (-32768)			/* Ereignis ohne Schluessel: gilt, wenn es kein genaueres gibt */

int skript_lade_text(const char *quelltext, const char *dateiname);	/* 0 = Fehler, siehe skript_meldung() */
int skript_ordner_titel(const char *ordner, char *ziel, size_t platz);	/* Zeile abenteuer "Titel" lesen, ohne zu laden: 1 = da */
int skript_ordner(const char *ordner, char *ergaenzt, size_t platz);	/* Zahl der *.abt; ergaenzt = Name aus der Zeile ergaenzt "..." oder "" */
int skript_lade_ordner(const char *ordner);				/* start.abt und was es mit lade nennt: Zahl der Dateien, 0 = kein Abenteuer, -1 = Fehler (dann gilt keine) */
int skript_in_umstellung(void);
void skript_aufbau(void);
void skript_nutzung(void);		/* Zeilen "Nutzung: talente.x datei zeile befehl" fuer abenteuer/pruefen.mjs */						/* nur Pruefwerkzeug: was im Spielstand steht, Zeilen "Aufbau: ..." */
const char *skript_titel(void);						/* Zeile abenteuer "Titel", sonst NULL */
void skript_anfangswerte(void);						/* neues Spiel: eigene Merker und Variablen wie im Skript angegeben */
int skript_stufe(void);						/* Zeile stufe: ab dieser Stufe, ohne sie 1 */
int skript_version(void);						/* des Abenteuers, Zeile version */
void skript_umstellen(int von, const char *alt);		/* Bloecke umstellung von + 1 bis heute, alt = der gespeicherte Text */
int32_t skript_alter_wert(const char *name, int platz);
int skript_sichern_platz(void);					/* so viel Platz braucht skript_sichern() hoechstens */
int skript_sichern(char *ziel, int platz);				/* eigene Merker als Text, je Zeile Name und Werte. Ergebnis: Laenge */
void skript_lesen(const char *quelle);					/* unbekannte Namen zaehlen nicht, fehlende behalten ihren Anfangswert */
int32_t *skript_herkunft(void);						/* 5 Werte im Spielstand: woher die Gruppe den Dungeon betrat, siehe skript_befehle.c. NULL = kein eigenstaendiges Abenteuer */
struct skript_quelle { const char *datei; int zeile; };			/* Stelle im Skript, fuer Meldungen */
struct skript_dungeon { int dungeon; signed char eingang[4], bilder, abblenden; char *wand; struct skript_quelle q; };	/* wand: Unterordner mit eigenen Wandbildern als PNG, sonst NULL */	/* x, y, blick, ebene */
const int32_t *skript_beginn(void);					/* 13 Werte der Zeile beginn oder NULL */
void skript_ebenen(const char *ort, int n);	/* daten.c: so viele Ebenen hat die Karte dieses Dungeons */
void skript_marke(const char *ort, const char *name, int32_t feld, const char *datei, int zeile, int wirkt);	/* daten.c: Marke in einer Karte, heisst im Skript ort.name */
struct skript_weg { signed char hafen, ort, platz; uint8_t *wege; };	/* wege NULL = Liste der Spieldatei */
const struct skript_weg *skript_weg(int nr);				/* NULL = Ende */
/* eigene Welt, Nummern ab 1, NULL = gibt es nicht */
struct skript_ort { char *name, *titel, *datei; int x, y, plan, kreuzung, ohne_weg; struct skript_quelle q; };	/* ohne_weg: kein Weg dorthin oder weiter ist Absicht, die Pruefung schweigt */		/* datei = eigener Stadtplan, sonst plan = Nummer im Original */
struct skript_landweg { char *name; int von, von_platz, nach, nach_platz, laenge, tempo, begegnungen, ueberfaelle, gelaende, punkte;	/* gelaende ab 1, 0 = keins */
  int16_t *punkt; struct skript_quelle q; };	/* Platz = Nummer des Wegweisers im Ort */
struct skript_stelle { int weg, meile; };						/* Nummer ab 0, Ereignis weg_stelle mit Nummer + 1 */
struct skript_gebaeude { int ort; char *name; struct skript_quelle q; };		/* Nummer ab 0 = Schluessel des Ereignisses gebaeude */
const struct skript_gebaeude *skript_gebaeude(int nr);
const struct skript_ort *skript_ort(int nr);
/* eigene Gegenstaende: Nummern ab 254, hinter denen des Spiels. Alles Uebrige uebernehmen sie vom Gegenstand bei wie */
#define SKRIPT_GEGENSTAND_ERSTER 254
#define SKRIPT_EIGENE_GEGENSTAENDE 256	/* eigene, mit kennt genannte und mitgebrachte zusammen */
/* name: im Skript (gegenstaende.x oder gegenstaende.kuerzel.x), NULL bei einem mitgebrachten, den das Skript nicht kennt.
 * voll: ueberall gleich, kuerzel.x. fremd: 0 eigener, 1 mit kennt genannt, 2 nur mitgebracht.
 * bild: 256 Bytes in den Farben der Gegenstandsbilder (0x40 bis 0x5f, 0x40 = durchsichtig), NULL = das Bild des Vorbilds */
struct skript_gegenstand { char *name, *titel, *voll; int32_t wie, gewicht, preis, artikel, benutzbar; int fremd; uint8_t *bild, *png; int32_t png_n; struct skript_quelle q; };	/* bild: 16 x 16 fuers Spiel, png: die Datei, wie sie war. Nur sie reist im Spielstand mit */	/* gewicht in Unzen, preis in Hellern, -1 = wie beim Vorbild. artikel 0 der, 1 die, 2 das */
const struct skript_gegenstand *skript_gegenstand(int nr);
const char *skript_kuerzel(void);				/* des Abenteuers, ohne Angabe der Name seines Ordners */
int skript_gegenstand_voll(const char *voll);		/* Nummer zum vollen Namen, 0 = keiner */
/* Steckbrief eines Gegenstands, etwa aus einem Spielstand oder mit einem Helden aus einem anderen Abenteuer gekommen.
 * Ergebnis: seine Nummer hier. Ein eigener bleibt, wie das Skript ihn beschreibt. Einer mit kennt bekommt Bild und Werte des Steckbriefs,
 * benutzbar bleibt vom Skript. Sonst kommt er neu dazu. 0 = kein Platz mehr */
int skript_gegenstand_steckbrief(const struct skript_gegenstand *s);
void skript_gegenstaende_zuruecksetzen(void);		/* nur noch die des Skripts, mit ihren Werten aus dem Skript */
void skript_gegenstandsbild(const char *name, uint8_t *bild, uint8_t *png, int32_t png_n);	/* aus ressourcen.json, nach dem Laden des Skripts */
#define SKRIPT_INHALT 1000	/* hoechstens so viele Gegenstaende in einem inhalt */
uint16_t *skript_inhalt_zeiger(int32_t w);
void skript_inhalte_umstellen(const int *neu);		/* Gegenstaende in allen inhalt: neu[nr - 254] ist die heutige Nummer, 0 = faellt heraus */		/* Merker eines inhalt: Gegenstaende mit 0xffff am Ende. NULL = dieser Merker ist kein inhalt */
/* eigene Begleiter: Platz 7 der Gruppe, Vorlage ist einer der sechs Begleiter des Spiels, darueber eigene Werte. -1 = wie die Vorlage */
#define SKRIPT_EIGENE_BEGLEITER 16
struct skript_begleiter { char *name, *titel; int32_t vorlage, gesicht, geschlecht, stufe, le, ae, eigenschaft[7]; struct skript_quelle q; };
const struct skript_begleiter *skript_begleiter(int nr);
/* eigene Monster: Nummern ab 79, hinter MONSTER.DAT. Werte als Wuerfelvorlage des Spiels (n << 12 | art << 8 | fest), -1 = wie das Vorbild */
#define SKRIPT_MONSTER_ERSTER 79
#define SKRIPT_EIGENE_MONSTER 40
#define SKRIPT_MONSTER_BEUTE 10
struct skript_monster { char *name, *titel; int32_t wie, le, ae, mr, at, pa, rs, tp, ap, bp, artikel, beute[SKRIPT_MONSTER_BEUTE]; int beute_n; struct skript_quelle q; };	/* artikel: 0 der, 1 die, 2 das, im Skript genus */
const struct skript_monster *skript_monster(int nr);	/* nr ab SKRIPT_MONSTER_ERSTER */
int skript_eigener_name(const char *name, int32_t *wert);	/* eigene Gegenstaende und Monster, fuer kaempfe.json */	/* nr ab 1, NULL = keiner */	/* nr ab SKRIPT_GEGENSTAND_ERSTER, NULL = keiner */
const struct skript_landweg *skript_landweg(int nr);
const struct skript_stelle *skript_stelle(int nr);
const char *skript_dungeondatei(int dungeon);
const char *skript_dungeonname(int d);					/* so heisst er im Skript */
int skript_dungeon_ausgang(int dungeon);					/* 1 = der Dungeon hat ein Feld, das hinausfuehrt (ausgang) */
void skript_kampfname(const char *name, int nummer, const char *datei, int zeile);	/* daten.c: ein Kampf mit "name", heisst im Skript kaempfe.name */
int skript_dungeon_stellen(int dungeon);					/* 1 = der Dungeon hat Stellen */
const struct skript_dungeon *skript_dungeon(int dungeon);		/* NULL = kein Eingang angegeben */
const char *skript_meldung(void);					/* letzter Fehler "Datei, Zeile n: ..." oder "" */
int skript_hat(int ereignis, int schluessel);
int skript_hat_genau(int ereignis, int schluessel);	/* ohne Rueckfall auf das Ereignis ohne Schluessel */
int skript_ereignis(int ereignis, int schluessel, int anzahl, const int32_t *werte);	/* 1 = das Skript hat geantwortet */
int skript_ereignis_da(int ereignis);					/* 1 = irgendein Schluessel */
const char *skript_ergebnis_text(void);
int skript_laufend(void);						/* das aeusserste laufende Ereignis, EV_... */
void skript_bedient(void);						/* der Spieler war dran: die Grenze fuer Endlosschleifen beginnt neu */
void skript_ende(void);							/* beendet das laufende Ereignis ohne Meldung */
int32_t skript_ergebnis(void);						/* Wert von "zurueck" im letzten Ereignis */

/* ---------- fuer daten.c ---------- */
void skript_ohne_umlaute(char *s);					/* Namen: ae, oe, ue, ss */
int skript_fester_name(const char *name, int32_t *wert);		/* zum Beispiel "monster.oger", 1 = gefunden */
int skript_schrift(const char *utf8, char *ziel, int platz);		/* Text im Zeichensatz des Spiels: Laenge, -1 = unbekanntes Zeichen, -2 = zu lang */

/* ---------- fuer pruefung.c: das zuletzt geladene Abenteuer ---------- */
struct skript_aufruf { const char *befehl; int fest, n, dungeon; int32_t wert[4]; struct skript_quelle q; };	/* fest = Bit je Angabe, die im Skript als feste Zahl steht. dungeon = in dessen Block, 0 = anderswo */
const struct skript_aufruf *skript_aufruf(int nr);			/* alle Aufrufe von Befehlen, NULL = Ende */
int skript_eintrag(int nr, int *ereignis, int *schluessel, struct skript_quelle *q);	/* alle Ereignisse, 0 = Ende */
struct skript_quelle skript_beginn_quelle(void);
void skript_ungenutztes(void);						/* Hinweise auf Funktionen und Namen, die niemand benutzt */

/* ---------- zwischen den Dateien der Skriptsprache ---------- */
struct skript_merker {
	const char *name; void *p; int anzahl; signed char groesse, vorzeichen; int zweite;	/* zweite = Laenge der zweiten Zaehlung oder 1 */
	int32_t (*lies)(int i, int j); void (*setze)(int i, int j, int32_t w);			/* statt p */
	signed char intern; short ab, bis;							/* intern = nur mit "nutzt intern"; ab, bis = Fassungen, 9 = 0.9, 100 = 1.0, bis 0 = weiterhin */
	signed char lesen;								/* 1 = setzen nur mit "nutzt intern" */
};
extern const struct skript_merker skript_merker_liste[];		/* Ende: name == NULL */
const struct skript_merker *skript_merker(int nr);
int32_t skript_merker_wert(int32_t wert, int i);			/* Angabe der Art m: Wert i Plaetze weiter */
void skript_merker_setze(int32_t wert, int i, int32_t neu);
uint8_t *skript_merker_zeiger(int32_t wert);				/* Angabe der Art m */

struct skript_befehl { const char *name, *muster; int32_t (*f)(int anzahl, const int32_t *w); signed char intern; short ab, bis; const char *arten; char ergebnis; };	/* Muster und Arten: siehe befehle.txt */
extern const struct skript_befehl skript_befehle[];			/* Ende: name == NULL */

struct skript_angabeart { char art; const char *vorsatz; int von, bis; };	/* Nummern mit Namen: gegenstand, talent ... */
extern const struct skript_angabeart skript_angabearten[];		/* Ende: art == 0 */

struct skript_name { const char *name; int32_t wert; signed char intern; };
extern const char *const skript_umlautnamen[][2];			/* ohne Umlaute, mit Umlauten. Ende: NULL */
void skript_mit_umlauten(char *z, size_t platz);			/* Meldung: feste Namen und Gruppen so, wie man sie schreibt (gegenstände.knüppel) */
extern const struct skript_name skript_namen[];				/* sortiert */
extern const int skript_namen_anzahl;

struct skript_ereignisart { signed char nummer, angaben, intern; short ab, bis; signed char ergebnis, sonst; };	/* nummer = es gibt Bloecke je Nummer; ergebnis = das Spiel erwartet eins, sonst = ohne zurueck */
extern const struct skript_ereignisart skript_ereignisarten[EV_ZAHL];

struct skript_truhenteil { const char *name; void (*f)(void); };
extern const struct skript_truhenteil skript_truhenteile[];		/* Ende: name == NULL */
#define SKRIPT_WUERFE 6
struct skript_truhe {
	int dungeon, feld, schloss, ap, geld, proviant, inhalt;		/* inhalt = Merker oder -1 */
	int wurf_n; struct { int n, seiten, mal; } wurf[SKRIPT_WUERFE];	/* gewuerfelter Teil von geld: n Wuerfel mal mal Heller */
	void (*oeffnen)(void), (*falle)(void);
	char oeffnen_skript, falle_skript, beute_skript, ohne_weg;	/* ohne_weg: der Weg entsteht erst im Spiel, die Pruefung schweigt */
	struct skript_quelle q;
};
const struct skript_truhe *skript_truhe(int nr);			/* NULL = Ende */
int skript_eintrag_ohne_weg(int nr);					/* stelle mit ohne_weg, nr wie bei skript_eintrag */

#define SKRIPT_TEXT 0x40000000						/* ab hier sind Werte Texte */
#define SKRIPT_EIGENE_BILDER 100					/* je Gruppe in ressourcen.json */
const char *skript_textname(const char *name, const char *utf8, int zeile);	/* aus texte_<sprache>.json: Fehler oder NULL */
void skript_sprache(const char *sprache);	/* de, en ...: Texte dieser Sprache, was fehlt, bleibt deutsch */
const char *skript_sprache_jetzt(void);
int skript_texte_da(void);	/* das Abenteuer hat texte_de.json oder namen.json: Texte direkt in den Dateien sind ein Hinweis */
const char *skript_textverweis(const char *wert, const char **fehler);	/* "texte.x" oder "namen.x" aus einer JSON-Datei: der Text in UTF-8, NULL = kein Verweis, *fehler = unbekannt */
const char *skript_ressource_datei(const char *name, const char *datei, const char *ordner, int zeile, int ist_ordner);	/* ressourcen.json, Fehler oder NULL */
const char *skript_ressource_nr(int i, int *ordner);	/* die i-te Datei aus ressourcen.json, NULL = keine mehr */
const char *skript_ressource_pfad(char art, int32_t nummer, const char **name);	/* art 'a' Bild, 'h' Portraet: Datei des eigenen oder NULL */
int32_t skript_text_neu(const char *s);					/* gilt bis zum Ende des Ereignisses */
int32_t skript_text_paar(const char *anzeige, const char *roh);	/* anzeige in Grossbuchstaben, roh wie geschrieben */
const char *skript_text_roh(int32_t w);	/* wie geschrieben: so vergleicht = */
char *skript_text(int32_t wert);
/* Protokoll fuer das Log der Erweiterung: mit DSA_PROTOKOLL je Ereignis, Entscheidung, Probe, Kampf, Gegenstand und gesetztem Merker eine Zeile
   "Protokoll: datei.abt:zeile  was" nach stderr, Texte in UTF-8 */
int skript_protokoll_an(void);
void skript_protokoll(const char *datei, int zeile, const char *format, ...);
void skript_protokoll_text(char *ziel, size_t platz, const char *spieltext);	/* Text des Spiels nach UTF-8, gekuerzt */
const char *skript_protokoll_monster(int id);
void skript_protokoll_befehl(int befehl, int n, const int32_t *w, int32_t ergebnis, const char *datei, int zeile);
void skript_abbruch(const char *grund);					/* beendet das laufende Ereignis mit Meldung */

#endif
