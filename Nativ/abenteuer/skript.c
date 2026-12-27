/*
 * skript.c - Uebersetzer und Ausfuehrung der Skriptsprache (docs/dsa-script/sprache.md)
 */
#include <ctype.h>
#include <dirent.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "skript.h"
#include "pruefung.h"
#include "daten.h"
#include "zustand.h"
void ressourcen_karte(const char *pfad);	/* ressourcen.c, fuer karte ressourcen.name */

/* ==================== Gemeinsames ==================== */
enum { OP_ZAHL, OP_LOKAL, OP_SETZE_LOKAL, OP_MERKER, OP_SETZE_MERKER, OP_WEG, OP_NICHT, OP_MINUS,
	OP_PLUS, OP_ABZUG, OP_MAL, OP_DURCH, OP_REST, OP_GLEICH, OP_UNGLEICH, OP_KLEINER, OP_GROESSER, OP_KLEINERGLEICH, OP_GROESSERGLEICH,
	OP_SPRUNG, OP_SPRUNG_FALSCH, OP_UND, OP_ODER, OP_WAHR, OP_DOPPELT, OP_PLATZ, OP_BEFEHL, OP_FUNKTION, OP_ZURUECK, OP_ZEILE, OP_SETZE_LIES };

#define MAX_LOKAL 64
#define STAPEL 8192
#define TIEFE 32

static int32_t *code; static int code_n, code_max;
/* naechster = Nummer + 1 des naechsten Blocks zum selben Ereignis, folge = steht hinter einem anderen, einmal = Nummer + 1 der eigenen Variablen, die sich das merkt */
static struct eintrag { int art, schluessel, start, parameter, lokale, datei, zeile, naechster, folge, einmal, streng, ohne_weg; } *eintraege; static int eintrag_n, eintrag_max;
static struct { char *name; int eintrag, parameter, benutzt; } *funktionen; static int funktion_n;
static struct { char *name; int merker, benutzt, gelesen, gesetzt, platz; struct skript_quelle q; } *aliase; static int alias_n, alias_treffer;
static struct konstante { char *name; int32_t wert; const char *quelle; char art, benutzt, wirkt; struct skript_quelle q; } *konstanten; static int konstante_n;	/* quelle: bei nenne der Name des Spiels, sonst NULL */
/* art: z zahl, n nenne, f Feld aus felder in einer Karte, g Gegenstand, M Monster, b Begleiter, 0 sonst. Wird ein Name nie benutzt, meldet skript_ungenutztes() einen Hinweis.
   wirkt: das Feld hat eine art (Tür, Truhe …) oder die Karte nennt es, dann braucht es kein stelle */
static void konstante_neu(char *n, int32_t w, const char *quelle, char art, struct skript_quelle q);
static struct { char name[80], pfad[4400]; int32_t wert; char art; } *ressourcen; static int ressource_n;	/* eigene Bilder und Portraets aus ressourcen.json, art 'a' Ortsbild, 'h' Portraet */
/* ressourcen.json: {"name": "bilder/datei.png"}, ein Name je Datei oder Ordner. Das Skript nennt ihn ressourcen.name bei bild, gesicht, icon, karte und bilder */
static struct rdatei { char name[80], datei[200], pfad[4400]; int zeile, ordner, benutzt; } *rdateien; static int rdatei_n;
static char angabe_art;	/* Art der Angabe, die parameter() gerade liest: daran haengt, was ressourcen.name wird */
static char **texte; static int text_n;				/* feste Texte */
static char *dateien[256]; static int datei_n;
static struct skript_truhe *truhen; static int truhe_n;
static struct skript_merker *eigene; static int eigen_n;		/* im Skript angelegte Variablen, Nummern hinter den Merkern des Spiels */
static struct zusatz { void *anfang; int bytes, sichern; } *eigen_zusatz;	/* zu jeder eigenen Variablen: Anfangswerte, steht im Spielstand */
static struct skript_dungeon *dungeons; static int dungeon_n;
static char *titel;
static int merker_n;
static char meldung[300];

const char *skript_meldung(void) { return meldung; }
const char *skript_titel(void) { return titel; }
static int32_t beginn[13]; static int beginn_da;
static struct skript_weg *wege; static int weg_n;
const int32_t *skript_beginn(void) { return beginn_da ? beginn : NULL; }
static struct skript_ort orte[53]; static int ort_n;
static struct skript_gegenstand gegenstaende[SKRIPT_EIGENE_GEGENSTAENDE], gegenstaende_skript[SKRIPT_EIGENE_GEGENSTAENDE]; static int gegenstand_n, gegenstand_skript_n;	/* _skript: wie im Skript beschrieben, dahinter kommen mitgebrachte */
static char kuerzel[32], kuerzel_gesetzt;
const char *skript_kuerzel(void) { return kuerzel; }
static struct skript_begleiter begleiter[SKRIPT_EIGENE_BEGLEITER]; static int begleiter_n;
static struct skript_monster monster[SKRIPT_EIGENE_MONSTER]; static int monster_n;
static struct skript_landweg landwege[60]; static int landweg_n;
static struct skript_stelle stellen[256]; static int stelle_n;
static struct skript_gebaeude gebaeude[256]; static int gebaeude_n;
const struct skript_gebaeude *skript_gebaeude(int nr) { return nr < gebaeude_n ? &gebaeude[nr] : NULL; }
static struct { char *datei, *name; int stellen, ausgang; } eigene_dungeons[16]; static int eigener_dungeon_n;	/* ab 1 */
const struct skript_ort *skript_ort(int nr) { return nr >= 1 && nr <= ort_n ? &orte[nr] : NULL; }
const struct skript_monster *skript_monster(int nr) { nr -= SKRIPT_MONSTER_ERSTER; return nr >= 0 && nr < monster_n ? &monster[nr] : NULL; }
int skript_eigener_name(const char *name, int32_t *wert)
{
	int i; for (i = 0; i < gegenstand_n; i++) if (gegenstaende[i].name && !strcmp(gegenstaende[i].name, name)) { *wert = SKRIPT_GEGENSTAND_ERSTER + i; break; }
	if (i == gegenstand_n) { for (i = 0; i < monster_n; i++) if (!strcmp(monster[i].name, name)) { *wert = SKRIPT_MONSTER_ERSTER + i; break; } if (i == monster_n) return 0; }
	for (i = 0; i < konstante_n; i++) if (konstanten[i].wert == *wert && (konstanten[i].art == 'g' || konstanten[i].art == 'M')) konstanten[i].benutzt = 1;	/* aus einer Karte, etwa "gegner" */
	return 1;
}
const struct skript_begleiter *skript_begleiter(int nr) { return nr >= 1 && nr <= begleiter_n ? &begleiter[nr - 1] : NULL; }
const struct skript_gegenstand *skript_gegenstand(int nr) { nr -= SKRIPT_GEGENSTAND_ERSTER; return nr >= 0 && nr < gegenstand_n ? &gegenstaende[nr] : NULL; }
int skript_gegenstand_voll(const char *voll) { int i; for (i = 0; i < gegenstand_n; i++) if (gegenstaende[i].voll && !strcmp(gegenstaende[i].voll, voll)) return SKRIPT_GEGENSTAND_ERSTER + i; return 0; }
void skript_gegenstaende_zuruecksetzen(void) { gegenstand_n = gegenstand_skript_n; memcpy(gegenstaende, gegenstaende_skript, sizeof(gegenstaende[0]) * (size_t)gegenstand_n); }
int skript_gegenstand_steckbrief(const struct skript_gegenstand *s)
{
	int nr = skript_gegenstand_voll(s->voll); struct skript_gegenstand *g;
	if (nr) {
		g = &gegenstaende[nr - SKRIPT_GEGENSTAND_ERSTER];
		if (g->fremd == 1) { g->titel = s->titel; g->wie = s->wie; g->gewicht = s->gewicht; g->preis = s->preis; g->artikel = s->artikel; if (s->bild) { g->bild = s->bild; g->png = s->png; g->png_n = s->png_n; } }
		return nr;
	}
	if (gegenstand_n == SKRIPT_EIGENE_GEGENSTAENDE) return 0;
	g = &gegenstaende[gegenstand_n]; *g = *s; g->name = NULL; g->fremd = 2; g->benutzbar = 0;
	return SKRIPT_GEGENSTAND_ERSTER + gegenstand_n++;
}
void skript_gegenstandsbild(const char *name, uint8_t *bild, uint8_t *png, int32_t png_n)
{
	int i; for (i = 0; i < gegenstand_skript_n; i++) if (!gegenstaende_skript[i].fremd && !strcmp(gegenstaende_skript[i].name + 13, name)) { gegenstaende_skript[i].bild = gegenstaende[i].bild = bild; gegenstaende_skript[i].png = gegenstaende[i].png = png; gegenstaende_skript[i].png_n = gegenstaende[i].png_n = png_n; }
}
const struct skript_landweg *skript_landweg(int nr) { return nr >= 1 && nr <= landweg_n ? &landwege[nr] : NULL; }
const struct skript_stelle *skript_stelle(int nr) { return nr < stelle_n ? &stellen[nr] : NULL; }
const char *skript_dungeondatei(int d) { return d >= 1 && d <= eigener_dungeon_n ? eigene_dungeons[d].datei : NULL; }
const char *skript_dungeonname(int d) { return d >= 1 && d <= eigener_dungeon_n ? eigene_dungeons[d].name : NULL; }
int skript_dungeon_ausgang(int d) { return d >= 1 && d < 16 && eigene_dungeons[d].ausgang; }
int skript_dungeon_stellen(int d) { return d >= 1 && d < 16 && eigene_dungeons[d].stellen; }
const struct skript_weg *skript_weg(int nr) { return nr < weg_n ? &wege[nr] : NULL; }
static const char *karte_hier = "";	/* Name des Dungeons oder Orts, in dessen Block der Uebersetzer gerade steht */
static struct skript_aufruf *rufe; static int ruf_n; static struct skript_quelle beginn_q;
static int funktion_alt, alias_alt, eintrag_alt, truhe_alt, weg_alt;	/* was davor liegt, gehoert zum ergaenzten Abenteuer und darf ersetzt werden */
const struct skript_dungeon *skript_dungeon(int d) { int i; for (i = dungeon_n - 1; i >= 0; i--) if (dungeons[i].dungeon == d) return &dungeons[i]; return NULL; }

static void *groesser(void *p, int n, size_t g) { p = realloc(p, (size_t)(n + 1) * g); if (!p) abort(); return p; }
const struct skript_merker *skript_merker(int m) { return m < merker_n ? &skript_merker_liste[m] : &eigene[m - merker_n]; }

/* Suche nach Namen und Ereignissen: feste Streutabelle, Wert -1 = leer */
#define STREU 8192
static struct { const char *name; int wert; } streu[STREU]; static int streu_fertig;
static unsigned int name_streu(const char *s) { unsigned int h = 5381; while (*s) h = h * 33 + (unsigned char)*s++; return h; }
static void streu_neu(const char *name, int wert) { unsigned int h = name_streu(name); while (streu[h % STREU].name) h++; streu[h % STREU].name = name; streu[h % STREU].wert = wert; }
/* Fassung der Schnittstelle, mit der das Abenteuer arbeiten will: 9 = 0.9, 100 = 1.0. Bis 1.0 aendert sich 0.9 ohne Ruecksicht auf Altes.
   Neue Fassung: hier eintragen, siehe docs/dsa-script/versionen.md. 100 und 200 nur fuer die Tests des Mechanismus (test/abenteuer/sprache.mjs) */
#ifdef SKRIPT_PRUEFUNG
static const int fassungen_test[] = { 9, 100, 200, 0 }, fassungen_echt[] = { 9, 0 };
#define fassungen (getenv("DSA_TESTFASSUNGEN") ? fassungen_test : fassungen_echt)
#else
static const int fassungen[] = { 9, 0 };
#endif
static int fassung = 9, intern_frei = 1;
static int sichtbar(int intern, int ab, int bis) { return (!intern || intern_frei) && ab <= fassung && (!bis || fassung <= bis); }
static int streu_sichtbar(int wert)
{
	if (wert & 1) { const struct skript_befehl *b = &skript_befehle[wert >> 1]; return sichtbar(b->intern, b->ab, b->bis); }
	{ const struct skript_merker *m = &skript_merker_liste[wert >> 1]; return sichtbar(m->intern, m->ab, m->bis); }
}
static int streu_suche(const char *name, int art, int alle)	/* art: 0 = Merker, 1 = Befehl; alle = auch, was dieses Abenteuer nicht sehen darf */
{
	unsigned int h = name_streu(name); int i;
	if (!streu_fertig) {
		for (merker_n = 0; skript_merker_liste[merker_n].name; merker_n++) streu_neu(skript_merker_liste[merker_n].name, merker_n * 2);
		for (i = 0; skript_befehle[i].name; i++) streu_neu(skript_befehle[i].name, i * 2 + 1);
		streu_fertig = 1;
	}
	for (; streu[h % STREU].name; h++) if ((streu[h % STREU].wert & 1) == art && !strcmp(streu[h % STREU].name, name) && (alle || streu_sichtbar(streu[h % STREU].wert))) return streu[h % STREU].wert >> 1;
	return -1;
}

static char *kopie(const char *s, int n) { char *p = malloc((size_t)n + 1); memcpy(p, s, (size_t)n); p[n] = 0; return p; }

/* ==================== Texte zur Laufzeit ==================== */
static int gross(int c) { return c == 0x84 ? 0x8e : c == 0x94 ? 0x99 : c == 0x81 ? 0x9a : c < 0x80 ? toupper(c) : c; }
/* Jeder Text liegt doppelt da, gleich hintereinander: erst in Grossbuchstaben, so zeigt ihn das Spiel, dann wie geschrieben, so vergleicht ihn das Skript.
   In die Schrift des Spiels: Grossbuchstaben, ss, Platzhalter wie %s bleiben */
static int grosser_text(const char *v, char *s, int platz)
{
	int n = 0;
	while (*v && n + 14 < platz) {
		const unsigned char c = (unsigned char)*v++;
		if (c == '%') { s[n++] = '%'; while (*v && strchr("-0123456789.l", *v) && n + 4 < platz) s[n++] = *v++; if (*v) s[n++] = *v++; }
		else if (c == 0xe1) { s[n++] = 'S'; s[n++] = 'S'; }
		else s[n++] = (char)gross(c);
	}
	s[n] = 0; return n;
}
static char *paar(const char *anzeige, const char *roh)
{
	const size_t a = strlen(anzeige) + 1, b = strlen(roh) + 1; char *const p = malloc(a + b); if (!p) abort();
	memcpy(p, anzeige, a); memcpy(p + a, roh, b); return p;
}
const char *skript_text_roh(int32_t w) { const char *const t = skript_text(w); return t + strlen(t) + 1; }
static char arena[131072]; static int arena_n;		/* Texte eines Ereignisses */
#define ARENA (SKRIPT_TEXT + 0x10000000)
/* Texte, die ein Merker oder eine Variable behaelt. Jeder steht einmal hier und bleibt bis zum Ende des Programms */
#define DAUER (SKRIPT_TEXT + 0x20000000)
static char **dauertexte; static int dauer_n;
static int32_t dauertext(const char *t)
{
	static char g[8300]; int i; for (i = 0; i < dauer_n; i++) if (!strcmp(skript_text_roh(DAUER + i), t)) return DAUER + i;
	grosser_text(t, g, sizeof(g));
	dauertexte = groesser(dauertexte, dauer_n, sizeof(*dauertexte)); dauertexte[dauer_n] = paar(g, t); return DAUER + dauer_n++;
}
static int ist_text(int32_t w) { return w >= DAUER ? w < DAUER + dauer_n : w >= ARENA ? w < ARENA + arena_n : w >= SKRIPT_TEXT && w < SKRIPT_TEXT + text_n; }
/* a + b, wenn eins davon ein Text ist: eine Zahl wird zu Ziffern */
static int32_t aneinander(int32_t a, int32_t b)
{
	static char z[2][4096]; int r;
	for (r = 0; r < 2; r++) {
		char *const s = z[r]; const int l = (int)sizeof(z[0]); int n = ist_text(a) ? snprintf(s, (size_t)l, "%s", r ? skript_text_roh(a) : skript_text(a)) : snprintf(s, (size_t)l, "%d", (int)a);
		if (n < l) n += ist_text(b) ? snprintf(s + n, (size_t)(l - n), "%s", r ? skript_text_roh(b) : skript_text(b)) : snprintf(s + n, (size_t)(l - n), "%d", (int)b);
		if (n >= l) { skript_abbruch("der Text ist zu lang, höchstens 4095 Zeichen"); return SKRIPT_TEXT; }
	}
	return skript_text_paar(z[0], z[1]);
}
static int gleiche(int32_t a, int32_t b) { return a == b || (a >= SKRIPT_TEXT && b >= SKRIPT_TEXT && ist_text(a) && ist_text(b) && !strcmp(skript_text(a), skript_text(b))); }	/* wie =: ohne gross und klein */

/* ==================== Uebersetzer ==================== */
enum { T_ENDE, T_ZEILE, T_EIN, T_AUS, T_NAME, T_ZAHL, T_TEXT, T_WUERFEL, T_ZEICHEN };

static const char *q;			/* Lesestelle */
static int lesezeile, zeile, tiefe_n, tiefen[64], wartend, zeilenanfang, klammern;
static int tok, tok_zahl, tok_zahl2; static char tok_text[2000];
static jmp_buf fehlersprung;
/* Woher kommt ein Wert? Die Nummer eines Platzes am Helden sieht im Spiel aus wie die eines Gegenstands. platz: 1 = plaetze.x oder platz_von(), 2 = gezaehlt (fuer i von 0 bis 22).
   Sonst Angabe einer Funktion oder Merker (+1), dort zeigt sich erst am Ende, was hineinkommt: platz_merken(), plaetze_pruefen() */
struct herkunft { int platz, angabe, alias; }; static struct herkunft herkunft;
static struct platzstelle { int art, funktion, angabe, alias; struct skript_quelle q; } *platzstellen; static int platzstelle_n;	/* art 0 = Funktion bekommt einen Platz, 1 = Wert dient als Gegenstand */
static struct { char name[64]; int gelesen, zeile; struct herkunft her; } lokale[MAX_LOKAL]; static int lokal_n, lokal_max;
static int stufe, stufe_da;	/* fuer Helden ab dieser Stufe, ohne Zeile stufe 1 */
static int version, version_da;	/* des Abenteuers, ohne Zeile version 1 */
static int fehler_datei, fehler_zeile, datei_erste;	/* Stelle des letzten Fehlers, Datei ab 0 */
static int schleife_ende, schleife_anfang;	/* Ketten noch offener Spruenge, -1 = keine Schleife */

static void fehler(const char *muster, ...)
{
	va_list a; int n = snprintf(meldung, sizeof(meldung), "%s, Zeile %d: ", dateien[datei_n - 1], zeile);
	fehler_datei = datei_n - 1 - datei_erste; fehler_zeile = zeile;
	va_start(a, muster); vsnprintf(meldung + n, sizeof(meldung) - (size_t)n, muster, a); va_end(a); skript_mit_umlauten(meldung + n, sizeof(meldung) - (size_t)n);
	longjmp(fehlersprung, 1);
}

static struct skript_quelle hier(void) { struct skript_quelle s; s.datei = dateien[datei_n - 1]; s.zeile = zeile; return s; }
static void dort(struct skript_quelle s) { int i; for (i = datei_erste; i < 256 && dateien[i]; i++) if (!strcmp(dateien[i], s.datei)) { datei_n = i + 1; break; } zeile = s.zeile; }	/* fuer eine Meldung zu einer frueheren Stelle */

static int namenszeichen(int c) { return isalnum(c) || c == '_' || c == '.' || c >= 0x80; }

/* UTF-8 nach CP437, dem Zeichensatz des Spiels */
static int suche437(const char **p)	/* -1 = unbekannt */
{
	static const struct { const char *u; unsigned char c; } t[] = { {"ä",0x84},{"ö",0x94},{"ü",0x81},{"Ä",0x8e},{"Ö",0x99},{"Ü",0x9a},{"ß",0xe1},{"é",0x82},{"á",0xa0},{"„",'<'},{"“",'>'},{"–",'-'},{"’",'\''} };
	unsigned int i;
	if ((unsigned char)**p < 0x80) return *(*p)++;
	for (i = 0; i < sizeof(t) / sizeof(t[0]); i++) if (!strncmp(*p, t[i].u, strlen(t[i].u))) { *p += strlen(t[i].u); return t[i].c; }
	return -1;
}
static int zeichen437(const char **p) { const char *const v = *p; const int c = suche437(p); if (c < 0) fehler("Dieses Zeichen kennt das Spiel nicht: %.4s", v); return c; }

/* In Namen sind ä und ae, ö und oe, ü und ue, ß und ss gleich. Beides ist zwei Bytes lang. */
/* Wie der Autor einen Namen schreibt (rätsel_gelöst), damit Meldungen ihn so zeigen. Je Wort zwischen Punkten */
static struct { char *ohne, *mit; } *schreibweisen; static int schreibweise_n;
static void ohne_umlaute_roh(char *s)
{
	static const char *const t[] = { "äae", "öoe", "üue", "ßss" }; int i;
	for (; *s; s++) for (i = 0; i < 4; i++) if (!strncmp(s, t[i], 2)) { memcpy(s, t[i] + 2, 2); s++; break; }
}
static void ohne_umlaute(char *s)
{
	const char *p = s, *e; int i;
	for (; *p; p = *e ? e + 1 : e) {
		char mit[80], ohne[80]; int um = 0; size_t l;
		for (e = p; *e && *e != '.'; e++) if ((unsigned char)*e >= 0x80) um = 1;
		l = (size_t)(e - p); if (!um || l >= sizeof(mit)) continue;
		memcpy(mit, p, l); mit[l] = 0; memcpy(ohne, mit, l + 1); ohne_umlaute_roh(ohne);
		for (i = 0; i < schreibweise_n && strcmp(schreibweisen[i].ohne, ohne); i++) { }
		if (i < schreibweise_n) continue;
		schreibweisen = realloc(schreibweisen, (size_t)(schreibweise_n + 1) * sizeof(*schreibweisen)); if (!schreibweisen) abort();
		schreibweisen[schreibweise_n].ohne = strcpy(malloc(strlen(ohne) + 1), ohne); schreibweisen[schreibweise_n++].mit = strcpy(malloc(l + 1), mit);
	}
	ohne_umlaute_roh(s);
}

void skript_ohne_umlaute(char *s) { ohne_umlaute(s); }
/* Das Spiel vergleicht Namen ohne Umlaute, Meldungen zeigen sie so, wie man sie schreibt: gegenstaende.knueppel wird gegenstände.knüppel,
 * raetsel_geloest wird rätsel_gelöst, wenn es im Abenteuer so steht. Bei einem unbekannten Namen wenigstens die Gruppe: gegenstände.sail */
static const char *mit_umlaut(const char *s, size_t l, int eigene)
{
	int i; for (i = 0; skript_umlautnamen[i][0]; i++) if (strlen(skript_umlautnamen[i][0]) == l && !strncmp(skript_umlautnamen[i][0], s, l)) return skript_umlautnamen[i][1];
	if (eigene) {	/* Woerter der Karten und Bloecke, die im Code ohne Umlaute stehen */
		static const char *const w[][2] = { { "kraemer", "krämer" }, { "waffenhaendler", "waffenhändler" }, { "kraeuterhaendler", "kräuterhändler" }, { "saeule", "säule" }, { "sued", "süd" }, { "tuer", "tür" }, { "tueren", "türen" },
			{ "kaempfe", "kämpfe" }, { "gebaeude", "gebäude" }, { "geruechte", "gerüchte" }, { "haustuer", "haustür" }, { "maennlich", "männlich" }, { "saechlich", "sächlich" }, { "zurueck", "zurück" }, { "bleibt_draussen", "bleibt_draußen" }, { "waende", "wände" }, { "haeuser", "häuser" }, { "kuerzel", "kürzel" }, { "uebernimm", "übernimm" },
			{ "tuer_zu", "tür_zu" }, { "tuer_offen", "tür_offen" }, { NULL, NULL } };
		for (i = 0; w[i][0]; i++) if (strlen(w[i][0]) == l && !strncmp(w[i][0], s, l)) return w[i][1];
	}
	if (eigene) for (i = 0; i < schreibweise_n; i++) if (strlen(schreibweisen[i].ohne) == l && !strncmp(schreibweisen[i].ohne, s, l)) return schreibweisen[i].mit;
	return NULL;
}
void skript_mit_umlauten(char *z, size_t platz)
{
	char neu[1400]; size_t n = 0; const char *s = z;
	while (*s && n + 200 < sizeof(neu)) {
		size_t l = 0, g; const char *u;
		while ((s[l] >= 'a' && s[l] <= 'z') || (s[l] >= '0' && s[l] <= '9') || s[l] == '_' || (s[l] == '.' && l)) l++;
		if (!l || l > 150 || (unsigned char)s[l] >= 0x80 || (s > z && ((unsigned char)s[-1] >= 0x80 || (s[-1] >= 'A' && s[-1] <= 'Z') || s[-1] == '/')) || (l > 4 && !strncmp(s + l - 4, ".abt", 4)) || (l > 5 && !strncmp(s + l - 5, ".json", 5)) || (l > 4 && !strncmp(s + l - 4, ".png", 4))) {	/* kein Name: Teil eines Worts oder eine Datei */
			if (!l) l = 1; if (l > 150) l = 150; memcpy(neu + n, s, l); n += l; s += l; continue;
		}
		while (l && s[l - 1] == '.') l--;	/* Punkt am Satzende */
		if ((u = mit_umlaut(s, l, 0))) { n += (size_t)snprintf(neu + n, 200, "%s", u); s += l; continue; }
		while (l) {	/* Wort für Wort: Gruppe, eigener Name */
			for (g = 0; g < l && s[g] != '.'; g++) { }
			if ((u = mit_umlaut(s, g, 1))) n += (size_t)snprintf(neu + n, 200, "%s", u); else { memcpy(neu + n, s, g); n += g; }
			s += g; l -= g; if (l) { neu[n++] = '.'; s++; l--; }
		}
		if (*s != '.') continue;
	}
	neu[n] = 0; if (!*s) snprintf(z, platz, "%s", neu);
}
int skript_fester_name(const char *name, int32_t *wert)
{
	int i; for (i = 0; i < skript_namen_anzahl; i++) if (!strcmp(skript_namen[i].name, name)) { *wert = skript_namen[i].wert; return 1; }
	return 0;
}
int skript_schrift(const char *utf8, char *ziel, int platz)
{
	int n = 0;
	while (*utf8) {
		const int c = suche437(&utf8);
		if (c < 0) return -1;
		if (n + 3 > platz) return -2;
		if (c == 0xe1) { ziel[n++] = 'S'; ziel[n++] = 'S'; } else ziel[n++] = (char)gross(c);
	}
	ziel[n] = 0; return n;
}

/* Schreibweisen aus anderen Sprachen und aus der Textverarbeitung: gleich sagen, wie es hier heisst */
static void falsches_zeichen(void)
{
	static const struct { const char *z, *statt; } t[] = {
		{ "==", "== gibt es nicht. Verglichen wird mit einem einzelnen =" }, { "=>", "=> gibt es nicht. Größer oder gleich ist >=" }, { "=<", "=< gibt es nicht. Kleiner oder gleich ist <=" }, { "<>", "<> gibt es nicht. Ungleich ist !=" },
		{ "&", "& gibt es nicht. Schreib und" }, { "|", "| gibt es nicht. Schreib oder" }, { "//", "// gibt es nicht. Ein Kommentar beginnt mit #" }, { "/*", "/* gibt es nicht. Ein Kommentar beginnt mit #" },
		{ "++", "++ gibt es nicht. Schreib zum Beispiel x = x + 1" }, { "+=", "+= gibt es nicht. Schreib zum Beispiel x = x + 1" }, { "-=", "-= gibt es nicht. Schreib zum Beispiel x = x - 1" }, { "*=", "*= gibt es nicht. Schreib zum Beispiel x = x * 2" }, { "/=", "/= gibt es nicht. Schreib zum Beispiel x = x / 2" },
		{ ";", "ein ; braucht es nicht, jede Anweisung hat ihre eigene Zeile" }, { "{", "{ gibt es nicht. Was zu einem Block gehört, steht eingerückt darunter" }, { "}", "} gibt es nicht. Ein Block endet, wo die Einrückung endet" },
		{ "'", "Texte stehen in geraden doppelten Anführungszeichen: \"Text\"" }, { "\xe2\x80\x93", "das ist ein Gedankenstrich. Das Minuszeichen ist -" }, { "\xe2\x80", "Texte stehen in geraden doppelten Anführungszeichen: \"Text\"" }, { "\xc2\xab", "Texte stehen in geraden doppelten Anführungszeichen: \"Text\"" }, { "\xc2\xbb", "Texte stehen in geraden doppelten Anführungszeichen: \"Text\"" } }; size_t i;
	if (*q == '!' && q[1] != '=') fehler("! gibt es nicht. Schreib nicht, oder != für ungleich");
	if (*q == ':' && q[1] != '=') fehler("hier gehört kein Doppelpunkt hin. Was zu einem Block gehört, steht nur eingerückt darunter");
	for (i = 0; i < sizeof(t) / sizeof(t[0]); i++) if (!strncmp(q, t[i].z, strlen(t[i].z))) fehler("%s", t[i].statt);
}
/* zeile = Zeile des gelesenen Zeichens, lesezeile = Lesestelle */
static void lies(void)
{
	int n = 0;

	zeile = lesezeile;
	if (wartend > 0) { wartend--; tok = T_EIN; return; }
	if (wartend < 0) { wartend++; tok = T_AUS; return; }
	if (zeilenanfang) {
		int e;
		for (;;) {	/* leere Zeilen und Kommentare ueberspringen */
			for (e = 0; *q == ' ' || *q == '\t'; q++) e += *q == '\t' ? 8 - e % 8 : 1;
			if (*q == '#') while (*q && *q != '\n') q++;
			if (*q == '\r') q++;
			if (*q != '\n') break;
			q++; lesezeile++;
		}
		if (!*q) e = 0;
		zeile = lesezeile;
		zeilenanfang = 0;
		if (e > tiefen[tiefe_n]) { if (tiefe_n >= 63) fehler("zu tief eingerückt"); tiefen[++tiefe_n] = e; tok = T_EIN; return; }
		while (e < tiefen[tiefe_n]) { tiefe_n--; wartend--; }
		if (e != tiefen[tiefe_n]) fehler("Einrückung passt zu keiner Zeile darüber");
		if (wartend) { lies(); return; }
	}
	for (;;) {
		while (*q == ' ' || *q == '\t' || *q == '\r') q++;
		if (*q == '#') while (*q && *q != '\n') q++;
		if (*q == '\n' && klammern) { q++; lesezeile++; continue; }	/* in Klammern darf umgebrochen werden */
		break;
	}
	zeile = lesezeile;
	if (!*q) { tok = T_ENDE; return; }
	if (*q == '\n') { q++; lesezeile++; zeilenanfang = 1; tok = T_ZEILE; return; }
	if (isdigit((unsigned char)*q)) {
		char *e; long long z;
		if (*q == '0' && isdigit((unsigned char)q[1])) fehler("eine Zahl beginnt nicht mit 0");
		z = strtoll(q, &e, 0); if (z >= SKRIPT_TEXT) fehler("diese Zahl ist zu groß, höchstens %d", SKRIPT_TEXT - 1);
		tok_zahl = (int)z; q = e; tok = T_ZAHL;
		if ((*q == 'W' || *q == 'w') && isdigit((unsigned char)q[1])) { tok_zahl2 = (int)strtol(q + 1, &e, 10); q = e; tok = T_WUERFEL; }
		if (*q == '.' && isdigit((unsigned char)q[1])) fehler("Zahlen mit Komma oder Punkt gibt es nicht, nur ganze");
		if (namenszeichen((unsigned char)*q)) fehler("Zahl nicht verstanden");
		return;
	}
	falsches_zeichen();
	if (namenszeichen((unsigned char)*q)) {
		while (namenszeichen((unsigned char)*q)) { if (n >= 60) fehler("Name ist zu lang"); tok_text[n++] = *q++; }
		tok_text[n] = 0; ohne_umlaute(tok_text); tok = T_NAME; return;
	}
	if (*q == '"') {
		for (q++; *q != '"';) {
			if (!*q || *q == '\n') fehler("Text endet nicht, es fehlt \"");
			if (n >= (int)sizeof(tok_text) - 2) fehler("Text ist zu lang");
			if (*q == '\\' && q[1]) { q++; tok_text[n++] = *q == 'n' ? '@' : *q; q++; }	/* @ ist der Zeilenwechsel des Spiels */
			else tok_text[n++] = (char)zeichen437(&q);
		}
		q++; tok_text[n] = 0; tok = T_TEXT; return;
	}
	tok = T_ZEICHEN; tok_text[0] = *q++; tok_text[1] = tok_text[2] = 0;
	if (strchr("<>!:", tok_text[0]) && *q == '=') tok_text[1] = *q++;
	if (tok_text[0] == '(' || tok_text[0] == '[') klammern++;
	if (tok_text[0] == ')' || tok_text[0] == ']') klammern--;
}

static int ist(const char *s) { return (tok == T_NAME || tok == T_ZEICHEN) && !strcmp(tok_text, s); }
static int nimm(const char *s) { if (!ist(s)) return 0; lies(); return 1; }
static void brauche(const char *s) { if (!nimm(s)) fehler("hier fehlt \"%s\"", s); }
static void zeilenende(void)
{
	if (tok == T_ENDE) return;
	if (tok == T_NAME && (!strcmp(tok_text, "dann") || !strcmp(tok_text, "then"))) fehler("%s braucht es nicht. Was dann geschieht, steht eingerückt darunter", tok_text);
	if (tok == T_NAME && (!strcmp(tok_text, "and") || !strcmp(tok_text, "or"))) fehler("%s gibt es nicht. Schreib %s", tok_text, tok_text[0] == 'a' ? "und" : "oder");
	if (tok != T_ZEILE) fehler("hier sollte die Zeile enden, gefunden: %s", tok == T_EIN ? "Einrückung" : tok_text); lies();
}

static int schreib(int32_t w) { if (code_n == code_max) code = groesser(code, (code_max = code_max * 2 + 1024), sizeof(*code)); code[code_n] = w; return code_n++; }
static int sprung(int op, int ziel) { schreib(op); return schreib(ziel); }

static int suche_alias(const char *n) { int i; for (i = 0; i < alias_n; i++) if (!strcmp(aliase[i].name, n)) { aliase[i].benutzt = 1; return aliase[alias_treffer = i].merker; } alias_treffer = -1; return streu_suche(n, 0, 0); }
static void alias_zugriff(int lesen, int setzen) { if (alias_treffer >= 0) { aliase[alias_treffer].gelesen |= lesen; aliase[alias_treffer].gesetzt |= setzen; } }	/* gleich nach suche_alias() */
static void alias_neu(char *n, int merker) { aliase = groesser(aliase, alias_n, sizeof(*aliase)); aliase[alias_n].name = n; aliase[alias_n].merker = merker; aliase[alias_n].benutzt = aliase[alias_n].gelesen = aliase[alias_n].gesetzt = aliase[alias_n].platz = 0; aliase[alias_n++].q = hier(); }
static int suche_lokal(const char *n) { int i; for (i = lokal_n - 1; i >= 0; i--) if (!strcmp(lokale[i].name, n)) return i; return -1; }
static int suche_befehl(const char *n) { return streu_suche(n, 1, 0); }
static int suche_funktion(const char *n) { int i; for (i = 0; i < funktion_n; i++) if (!strcmp(funktionen[i].name, n)) return i; return -1; }
static void nicht_sichtbar(const char *n, int intern, int ab, int bis);
static const char *name_gelesen;	/* der zuletzt gefundene feste Name des Spiels, NULL = ein eigener */
/* Wo nennt das Abenteuer Talente, Zauber und Eigenschaften? Fuer abenteuer/pruefen.mjs --nutzung */
static struct nutzung { const char *name, *befehl; int direkt; struct skript_quelle q; } *nutzungen; static int nutzung_n;
static int im_vergleich;	/* rechts von = oder !=: diesen Text zeigt das Spiel nicht */
static const char *im_befehl;	/* Befehl, dessen Angaben gerade gelesen werden */
static int im_platz;	/* > 0: in [ ] eines Merkers, etwa held.talent[held, talente.klettern] */
static int zahl_gelesen;	/* der letzte Wert war eine Zahl im Text */
static void nutzung(const char *n, int32_t w)
{
	(void)w;
	if (strncmp(n, "talente.", 8) && strncmp(n, "zauber.", 7) && strncmp(n, "eigenschaften.", 14)) return;
	nutzungen = groesser(nutzungen, nutzung_n, sizeof(*nutzungen)); nutzungen[nutzung_n].name = n; nutzungen[nutzung_n].befehl = im_befehl; nutzungen[nutzung_n].direkt = !im_platz; nutzungen[nutzung_n++].q = hier();
}
/* Gezählt wird nur, was im Spiel wirkt. Eine Zuweisung legt einen Namen nur ab (x = talente.klettern, auch über wahl):
   die Nennungen seit ab, die nicht in einem Befehl oder in [ ] stehen, fallen weg. Zählt dann, wo x wirkt, steht dort kein Name. */
static void nur_abgelegt(int ab, const char *befehl)
{
	int i, n = ab;
	for (i = ab; i < nutzung_n; i++) if (!(nutzungen[i].direkt && nutzungen[i].befehl == befehl)) nutzungen[n++] = nutzungen[i];
	nutzung_n = n;
}
static int ressource_wert(const char *n, int32_t *w);
static struct rdatei *rdatei_suche(const char *n);
static int suche_name(const char *n, int32_t *w)
{
	int u = 0, o = skript_namen_anzahl - 1, i; name_gelesen = NULL;
	for (i = 0; i < konstante_n; i++) if (!strcmp(konstanten[i].name, n)) { *w = konstanten[i].wert; konstanten[i].benutzt = 1; if ((name_gelesen = konstanten[i].quelle)) nutzung(name_gelesen, *w); return 1; }	/* nenne: wie der Name des Spiels */
	for (i = 0; i < ressource_n; i++) if (!strcmp(ressourcen[i].name, n)) { *w = ressourcen[i].wert; name_gelesen = ressourcen[i].name; return 1; }
	if (!strncmp(n, "ressourcen.", 11)) return ressource_wert(n, w);
	while (u <= o) { const int m = (u + o) / 2, v = strcmp(n, skript_namen[m].name); if (!v) { if (skript_namen[m].intern && !intern_frei) nicht_sichtbar(n, 1, 100, 0); *w = skript_namen[m].wert; name_gelesen = skript_namen[m].name; nutzung(name_gelesen, *w); return 1; } if (v < 0) o = m - 1; else u = m + 1; }
	return 0;
}
/* Warum gibt es den Namen nicht? Innere und spaetere Namen nennen den Grund */
static void nicht_sichtbar(const char *n, int intern, int ab, int bis)
{
	if (intern && !intern_frei) fehler("%s gehört zum Inneren des Spiels. Wer das braucht, schreibt nutzt intern", n);
	if (ab > fassung) fehler("%s gibt es erst ab dsa_script %d.%d", n, ab / 100, ab % 100);
	fehler("%s gibt es nur bis dsa_script %d.%d", n, bis / 100, bis % 100);
}
/* Tippfehler: der aehnlichste bekannte Name, NULL = keiner aehnlich genug */
static int abstand(const char *a, const char *b, int grenze)	/* Zahl der Aenderungen von a nach b, vertauschte Nachbarn zaehlen einmal */
{
	int z[3][66], i, j; const int la = (int)strlen(a), lb = (int)strlen(b);
	if (abs(la - lb) > grenze || la > 64 || lb > 64) return 99;
	for (j = 0; j <= lb; j++) z[0][j] = j;
	for (i = 1; i <= la; i++) {
		int *const n = z[i % 3], *const v = z[(i + 2) % 3], *const vv = z[(i + 1) % 3]; n[0] = i;
		for (j = 1; j <= lb; j++) {
			int k = v[j - 1] + (a[i - 1] != b[j - 1]); if (v[j] + 1 < k) k = v[j] + 1; if (n[j - 1] + 1 < k) k = n[j - 1] + 1;
			if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1] && vv[j - 2] + 1 < k) k = vv[j - 2] + 1;
			n[j] = k;
		}
	}
	return z[la % 3][lb];
}
static const char *aehnlich(const char *n, int nur_merker)
{
	static const char *const worte[] = { "wenn", "sonst", "solange", "fuer", "wiederhole", "bis", "abbruch", "weiter", "zurueck", "bleibt_draussen", "nichts", "wahl", "wahr", "falsch", NULL };
	const int l = (int)strlen(n), grenze = l < 4 ? 0 : l < 6 ? 1 : 2; const char *b = NULL; int gut = grenze + 1, i, k;
#define NAHE(x) do { const char *const s = (x); if (strcmp(s, n) && (k = abstand(n, s, grenze)) < gut) { gut = k; b = s; } } while (0)
	for (i = 0; i < alias_n; i++) NAHE(aliase[i].name);
	for (i = 0; i < lokal_n; i++) if (lokale[i].name[0] != ' ') NAHE(lokale[i].name);
	if (nur_merker) return b;
	for (i = 0; i < funktion_n; i++) NAHE(funktionen[i].name);
	for (i = 0; worte[i]; i++) NAHE(worte[i]);
	for (i = 0; i < konstante_n; i++) NAHE(konstanten[i].name);
	for (i = 0; i < ressource_n; i++) NAHE(ressourcen[i].name);
	{ static char r[100]; for (i = 0; i < rdatei_n; i++) { snprintf(r, sizeof(r), "ressourcen.%s", rdateien[i].name); NAHE(r); } }
	for (i = 0; skript_befehle[i].name; i++) if (sichtbar(skript_befehle[i].intern, skript_befehle[i].ab, skript_befehle[i].bis)) NAHE(skript_befehle[i].name);
	for (i = 0; i < merker_n; i++) if (sichtbar(skript_merker_liste[i].intern, skript_merker_liste[i].ab, skript_merker_liste[i].bis)) NAHE(skript_merker_liste[i].name);
	for (i = 0; i < skript_namen_anzahl; i++) if (!skript_namen[i].intern || intern_frei) NAHE(skript_namen[i].name);
#undef NAHE
	return b;
}
/* Der Name ohne seine Gruppe: seil ist gegenstaende.seil */
static const char *mit_gruppe(const char *n)
{
	static char r[100]; int i;
	if (strchr(n, '.')) return NULL;
	for (i = 0; i < konstante_n; i++) { const char *const p = strrchr(konstanten[i].name, '.'); if (p && !strcmp(p + 1, n)) return konstanten[i].name; }
	if (rdatei_suche(n)) { snprintf(r, sizeof(r), "ressourcen.%s", n); return r; }
	for (i = 0; i < skript_namen_anzahl; i++) if (!skript_namen[i].intern) { const char *const p = strchr(skript_namen[i].name, '.'); if (p && !strcmp(p + 1, n)) return skript_namen[i].name; }
	return NULL;
}
static const char *vorschlag(const char *n)
{
	static const char *const blick[][2] = { { "norden", "nord" }, { "osten", "ost" }, { "sueden", "sued" }, { "westen", "west" }, { NULL } }; int i; const char *a;
	for (i = 0; blick[i][0]; i++) if (!strcmp(n, blick[i][0])) return blick[i][1];
	return (a = mit_gruppe(n)) ? a : aehnlich(n, 0);
}
static void unbekannt(const char *n)
{
	/* Woerter anderer Sprachen und fruehere Namen */
	static const char *const statt[][2] = { { "if", "Schreib wenn" }, { "else", "Schreib sonst" }, { "elif", "Schreib sonst wenn" }, { "elseif", "Schreib sonst wenn" }, { "sonstwenn", "Schreib sonst wenn, mit Leerzeichen" }, { "while", "Schreib solange" }, { "for", "Schreib für, zum Beispiel für i von 1 bis 3" },
		{ "return", "Schreib zurück" }, { "break", "Schreib abbruch" }, { "continue", "Schreib weiter" }, { "not", "Schreib nicht" }, { "and", "Schreib und" }, { "or", "Schreib oder" }, { "true", "Schreib wahr" }, { "ja", "Schreib wahr" }, { "false", "Schreib falsch" }, { "nein", "Schreib falsch" }, { "print", "Schreib ausgabe" },
		{ "endif", "Ein Block endet, wo die Einrückung endet" }, { "end", "Ein Block endet, wo die Einrückung endet" }, { "ende", "Ein Block endet, wo die Einrückung endet" }, { "let", "Eigene Werte entstehen ohne Wort davor: x = 5" }, { "var", "Eigene Werte entstehen ohne Wort davor: x = 5" },
		{ "gleich", "Texte vergleicht man mit =, zum Beispiel wenn eingabe_text() = \"Rabe\". Soll auch groß und klein stimmen: exakt_gleich(a, b)" }, { "verbinde", "Texte verbindet man mit +, zum Beispiel \"Hallo \" + name(held)" },
		{ "nimm", "Einem Helden nimmt nimm_held(held, gegenstände.seil) oder nimm_held(held, plätze.kopf), der ganzen Gruppe nimm_gruppe(gegenstände.seil)" }, { NULL } };
	int i; const char *a;
	for (i = 0; statt[i][0]; i++) if (!strcmp(n, statt[i][0])) fehler("%s gibt es nicht. %s", n, statt[i][1]);
	if ((i = streu_suche(n, 0, 1)) >= 0) nicht_sichtbar(n, skript_merker_liste[i].intern, skript_merker_liste[i].ab, skript_merker_liste[i].bis);
	if ((i = streu_suche(n, 1, 1)) >= 0) nicht_sichtbar(n, skript_befehle[i].intern, skript_befehle[i].ab, skript_befehle[i].bis);
	{	/* bis 15.12.2026 hiessen die Gruppen fester Namen in der Einzahl: talent.klettern ist jetzt talente.klettern */
		static const char *const alt[][2] = { { "gegenstand", "gegenstaende" }, { "talent", "talente" }, { "eigenschaft", "eigenschaften" }, { "krankheit", "krankheiten" },
			{ "gott", "goetter" }, { "typ", "typen" }, { "platz", "plaetze" }, { "klang", "klaenge" }, { "fall", "faelle" }, { "kartenart", "kartenarten" },
			{ "jahreszeit", "jahreszeiten" }, { "tuer", "tueren" }, { "gesicht", "gesichter" }, { "bild", "bilder" }, { "kampf", "kaempfe" }, { "ort", "orte" },
			{ "dungeon", "dungeons" }, { "person", "personen" }, { "datei", "dateien" }, { "ortsart", "ortsarten" }, { "figur", "figuren" }, { "beugung", "beugungen" },
			{ "geheimtuer", "geheimtueren" }, { "stadtfeld", "stadtfelder" }, { "landweg", "landwege" }, { "abzweig", "abzweige" }, { "richtung", "richtungen" },
			{ "zustand", "zustaende" }, { "gebiet", "gebiete" }, { "waffenbild", "waffenbilder" }, { "kampfaktion", "kampfaktionen" }, { "see", "seen" }, { "merkmal", "merkmale" } };
		const char *const punkt = strchr(n, '.'); char neu[96]; int32_t w;
		for (i = 0; punkt && i < (int)(sizeof(alt) / sizeof(alt[0])); i++)
			if ((size_t)(punkt - n) == strlen(alt[i][0]) && !strncmp(n, alt[i][0], punkt - n) && strlen(alt[i][1]) + strlen(punkt) < sizeof(neu)) {
				sprintf(neu, "%s%s", alt[i][1], punkt);
				if (suche_name(neu, &w)) fehler("%s heißt jetzt %s: Gruppen fester Namen stehen in der Mehrzahl", n, neu);
			}
	}
	if ((a = vorschlag(n))) fehler("unbekannt: %s. Meinst du %s?", n, a);
	fehler("unbekannt: %s", n);
}
static int neu_lokal(const char *n)
{
	if (lokal_n >= MAX_LOKAL) fehler("zu viele eigene Werte in einem Block, höchstens %d", MAX_LOKAL);
	strcpy(lokale[lokal_n].name, n); lokale[lokal_n].gelesen = 0; memset(&lokale[lokal_n].her, 0, sizeof(lokale[lokal_n].her)); lokale[lokal_n].zeile = zeile; if (lokal_n + 1 > lokal_max) lokal_max = lokal_n + 1; return lokal_n++;
}
/* ---------- Texte aus texte_<sprache>.json: im Skript texte.name. Deutsch ist die Grundlage, andere Sprachen ersetzen, was sie haben.
   Ebenso namen.json: namen.name, ohne Uebersetzung. roh = UTF-8 fuer die JSON-Dateien des Abenteuers ---------- */
static struct { char name[64]; int32_t text; char *grund, *roh, *roh_grund; int art, ordner, zeile, benutzt, uebersetzt; } *textnamen; static int textname_n;
static int text_art;	/* 0 = texte, 1 = namen */
static int texte_da;	/* das Abenteuer, das gerade geladen wird, hat texte_de.json oder namen.json: Texte direkt im Skript sind dann ein Hinweis */
static int block_art = -1;	/* Ereignis des Blocks, der gerade uebersetzt wird */
static int block_eintrag = -1;	/* und sein Eintrag, fuer ohne_weg */
static const char *const textdatei[] = { "texte_de.json", "namen.json" }, *const textvorsatz[] = { "texte.", "namen." };
static char *textordner[16]; static int textordner_n; static char sprache[8] = "de";
static int text_modus, text_ordner;	/* 0 = anlegen (de), 1 = ersetzen, 2 = nur pruefen */
static char text_roh[8192];	/* derselbe Text, wie geschrieben */
static const char *text_wandeln(const char *u, char *s, int platz)	/* UTF-8 in die Schrift des Spiels, wie fester_text. NULL = gut */
{
	static char f[120]; int n = 0, r = 0;
	while (*u) {
		const char *const v = u; int c;
		if (*u == '\r') { c = '@'; u++; }	/* \n im JSON: Zeilenwechsel im Textfenster */
		else if ((c = suche437(&u)) < 0) { snprintf(f, sizeof(f), "dieses Zeichen kennt das Spiel nicht: %.4s", v); return f; }
		if (n + 8 > platz) return "Text ist zu lang";
		if (r + 8 > (int)sizeof(text_roh)) return "Text ist zu lang";
		if (c == '%') { s[n++] = text_roh[r++] = '%'; while (*u && strchr("-0123456789.l", *u)) s[n++] = text_roh[r++] = *u++; if (*u) s[n++] = text_roh[r++] = *u++; continue; }
		text_roh[r++] = (char)c;
		if (0) { }
		else if (c == 0xe1) { s[n++] = 'S'; s[n++] = 'S'; }
		else s[n++] = (char)gross(c);
	}
	s[n] = text_roh[r] = 0; if (n > 420) { snprintf(f, sizeof(f), "Text passt in kein Fenster: %d Zeichen, höchstens 420", n); return f; }
	return NULL;
}
static int textname_suche(const char *name, int ordner, int art)	/* -1 = keiner. ordner -1 = jeder, der zuletzt geladene zuerst */
{
	int i; for (i = textname_n - 1; i >= 0; i--) if ((ordner < 0 || textnamen[i].ordner == ordner) && textnamen[i].art == art && !strcmp(textnamen[i].name, name)) return i;
	return -1;
}
const char *skript_textname(const char *name, const char *utf8, int zeile)
{
	static char f[160]; char s[1100]; const char *e = text_wandeln(utf8, s, sizeof(s)); int i;
	if (e) return e;
	if (strlen(name) > 50) return "Name ist zu lang, höchstens 50 Zeichen";
	{ char a[64]; snprintf(a, sizeof(a), "%s", name); ohne_umlaute(a); i = textname_suche(a, text_ordner, text_art); }
	if (text_modus == 0) {
		if (i >= 0) { snprintf(f, sizeof(f), "%s steht schon in Zeile %d", name, textnamen[i].zeile); return f; }
		textnamen = groesser(textnamen, textname_n, sizeof(*textnamen)); texte = groesser(texte, text_n, sizeof(*texte));
		texte[text_n] = paar(s, text_roh); i = textname_n++;
		snprintf(textnamen[i].name, sizeof(textnamen[0].name), "%s", name); ohne_umlaute(textnamen[i].name); textnamen[i].text = SKRIPT_TEXT + text_n++; textnamen[i].grund = texte[textnamen[i].text - SKRIPT_TEXT];
		textnamen[i].roh = textnamen[i].roh_grund = kopie(utf8, (int)strlen(utf8)); textnamen[i].art = text_art;
		textnamen[i].ordner = text_ordner; textnamen[i].zeile = zeile; textnamen[i].benutzt = 0; return NULL;
	}
	if (i < 0) { snprintf(f, sizeof(f), "%s gibt es in texte_de.json nicht. Dort stehen alle Texte, die anderen Sprachen übersetzen sie", name); return f; }
	if (text_modus == 1) { texte[textnamen[i].text - SKRIPT_TEXT] = paar(s, text_roh); textnamen[i].roh = kopie(utf8, (int)strlen(utf8)); }
	textnamen[i].uebersetzt = 1; return NULL;
}
static int ist_textdatei(const char *n, char *spr)	/* texte_xx.json, ausser texte_de.json */
{
	const size_t l = strlen(n); if (l < 12 || l > 18 || strncmp(n, "texte_", 6) || strcmp(n + l - 5, ".json")) return 0;
	snprintf(spr, 8, "%.*s", (int)(l - 11), n + 6); return strcmp(spr, "de") != 0;
}
/* Was einer Sprache noch fehlt, als Hinweis nach dem Laden: die ersten 20 Namen, dann nur noch die Zahl */
static char fehlt_meldung[8][700], fehlt_datei[8][40]; static int fehlt_n;
static void fehlt_sammeln(const char *spr)
{
	int i, n = 0, l; char *m;
	if (fehlt_n == 8) return;
	m = fehlt_meldung[fehlt_n]; l = 0;
	for (i = 0; i < textname_n; i++) if (textnamen[i].ordner == text_ordner && textnamen[i].art == 0 && !textnamen[i].uebersetzt) {
		if (n++ < 20) l += snprintf(m + l, sizeof(fehlt_meldung[0]) - l, "%s%s", n > 1 ? ", " : "", textnamen[i].name);
		if (l >= (int)sizeof(fehlt_meldung[0])) l = (int)sizeof(fehlt_meldung[0]) - 1;	/* lange Namen: abgeschnitten */
	}
	if (!n) return;
	if (n > 20) snprintf(m + l, sizeof(fehlt_meldung[0]) - l, " und %d weitere", n - 20);
	{ char k[700]; snprintf(k, sizeof(k), "%d %s noch nicht übersetzt, %s deutsch: %s", n, n == 1 ? "Text" : "Texte", n == 1 ? "er bleibt" : "sie bleiben", m); snprintf(m, sizeof(fehlt_meldung[0]), "%s", k); }
	snprintf(fehlt_datei[fehlt_n++], sizeof(fehlt_datei[0]), "allgemein/texte_%s.json", spr);
}
static const char *texte_laden(const char *ordner)	/* NULL = gut */
{
	const char *f; int da; DIR *d; struct dirent *e; char spr[8];
	static int env; if (!env++ && getenv("DSA_SPRACHE") && *getenv("DSA_SPRACHE")) snprintf(sprache, sizeof(sprache), "%s", getenv("DSA_SPRACHE"));
	if (textordner_n == 16) return "zu viele Abenteuer mit Texten";
	text_ordner = textordner_n; textordner[textordner_n++] = kopie(ordner, (int)strlen(ordner));
	text_modus = 0; text_art = 1; f = daten_texte(ordner, "namen", &da); text_art = 0; if (f) return f;
	texte_da = da; if ((f = daten_texte(ordner, "texte_de", &da))) return f;
	texte_da |= da;
	text_modus = 2;
	{ char o[4400]; snprintf(o, sizeof(o), "%s/allgemein", ordner); d = opendir(o); }
	if (d) {
		while ((e = readdir(d))) if (ist_textdatei(e->d_name, spr)) {
			if (!da) { closedir(d); return "texte_de.json fehlt. Andere Sprachen übersetzen nur, was dort steht"; }
			{ char n[16]; int i; snprintf(n, sizeof(n), "texte_%s", spr); for (i = 0; i < textname_n; i++) textnamen[i].uebersetzt = 0;
			  if ((f = daten_texte(ordner, n, &da))) { closedir(d); return f; } fehlt_sammeln(spr); }
		}
		closedir(d);
	}
	{ char n[16]; snprintf(n, sizeof(n), "texte_%s", sprache); text_modus = 1; if (strcmp(sprache, "de") && (f = daten_texte(ordner, n, &da))) return f; }
	return NULL;
}
/* Sprache wechseln: erst alle Texte deutsch, dann was die Sprache hat. Fehlt eine Datei, bleibt es bei Deutsch */
void skript_sprache(const char *spr)
{
	int i, da; snprintf(sprache, sizeof(sprache), "%s", spr);
	char n[16]; snprintf(n, sizeof(n), "texte_%s", sprache);
	for (i = 0; i < textname_n; i++) { texte[textnamen[i].text - SKRIPT_TEXT] = textnamen[i].grund; textnamen[i].roh = textnamen[i].roh_grund; }
	if (strcmp(sprache, "de")) for (i = 0; i < textordner_n; i++) { const char *f; text_ordner = i; text_modus = 1; if ((f = daten_texte(textordner[i], n, &da))) fprintf(stderr, "Skript: %s\n", f); }
	daten_sprache_neu();	/* Haustuer und Geruechte der Staedte */
}
/* "texte.x" oder "namen.x" als Wert in einer JSON-Datei: der Text in UTF-8, NULL = kein solcher Verweis. *fehler, wenn es den Namen nicht gibt */
const char *skript_textverweis(const char *wert, const char **fehler)
{
	static char f[160]; char a[64]; int art, i;
	*fehler = NULL;
	for (art = 0; art < 2 && strncmp(wert, textvorsatz[art], 6); art++) { }
	if (art == 2 || strlen(wert) >= sizeof(a) + 6 || strspn(wert + 6, "abcdefghijklmnopqrstuvwxyz0123456789_\xc3\xa4\xb6\xbc\x9f") != strlen(wert + 6) || !wert[6]) return NULL;
	snprintf(a, sizeof(a), "%s", wert + 6); ohne_umlaute(a);
	if ((i = textname_suche(a, -1, art)) < 0) { snprintf(f, sizeof(f), "%s steht nicht in %s", wert, textdatei[art]); *fehler = f; return NULL; }
	textnamen[i].benutzt = 1; return textnamen[i].roh;
}
const char *skript_sprache_jetzt(void) { return sprache; }

/* Die Schrift des Spiels hat nur Grossbuchstaben. %s, %d usw. bleiben stehen. */
static int fester_text(const char *v)
{
	static char s[2 * sizeof(tok_text) + 16]; const int n = grosser_text(v, s, sizeof(s));
	if (n > 420) fehler("Text passt in kein Fenster: %d Zeichen, höchstens 420", n);
	texte = groesser(texte, text_n, sizeof(*texte)); texte[text_n] = paar(s, v); return SKRIPT_TEXT + text_n++;
}
/* Ein Text direkt im Skript, obwohl das Abenteuer texte_de.json oder namen.json hat? Nicht bei Namen von Dateien und Sprachen, nicht bei leeren */
static void text_im_skript(int name)
{
	const char *p;
	if (!texte_da || im_vergleich || (im_befehl && !strcmp(im_befehl, "exakt_gleich")) || block_art == EV_ort_bilder || block_art == EV_dungeon_bilder) return;
	if (im_befehl && (!strcmp(im_befehl, "sprache") || !strcmp(im_befehl, "entfaellt") || !strcmp(im_befehl, "alter_wert"))) return;	/* zeigt das Spiel nicht */
	for (p = tok_text; *p && !isalpha((unsigned char)*p) && (unsigned char)*p < 0x80; p++) { }
	if (!*p) return;
	if (name) pruefung_hinweis(hier(), "Name direkt im Skript. Er gehört nach namen.json, hier steht dann namen.name");
	else pruefung_hinweis(hier(), "Text direkt im Skript. Er gehört nach texte_de.json, hier steht dann texte.name");
}
int skript_texte_da(void) { return texte_da; }
/* Der Name, den das Spiel zeigt: "Text" oder namen.x aus namen.json. Ergebnis in der Schrift des Spiels, das Wort ist noch nicht gelesen */
/* Ergebnis: Kopie mit vier Nullen dahinter. GUI_name_inflect() sucht nach dem Namen noch Endungen ("FACKEL..N") und liest ohne Punkte ueber die erste Null hinaus */
static const char *zeigname(const char *wofuer, int hoechstens, const char *warum)
{
	const char *s; char *k; int i;
	if (tok == T_NAME && !strncmp(tok_text, "namen.", 6)) {
		if ((i = textname_suche(tok_text + 6, -1, 1)) < 0) fehler("%s steht nicht in namen.json", tok_text);
		textnamen[i].benutzt = 1; s = texte[textnamen[i].text - SKRIPT_TEXT];
	} else {
		if (tok != T_TEXT) fehler("%s: hier fehlt der Name, den das Spiel zeigt, in Anführungszeichen oder aus namen.json", wofuer);
		text_im_skript(1);
		i = fester_text(tok_text); s = texte[i - SKRIPT_TEXT];	/* erst rufen: fester_text vergroessert texte */
	}
	if (hoechstens && (int)strlen(s) > hoechstens) fehler("%s: höchstens %d Zeichen im Namen%s", wofuer, hoechstens, warum);
	if (!(k = calloc(1, strlen(s) + 4))) abort();
	return memcpy(k, s, strlen(s));
}

static void ausdruck(void);
/* Was fuer ein Wert kam zuletzt heraus? 't' Text, 'z' Zahl, '-' gar keiner, 0 = steht erst beim Spielen fest */
static char typ;
static void kein_text(char t) { if (t == 't') fehler("mit Texten kann man nicht rechnen, nur verbinden (+) und vergleichen (= und !=)"); }
/* Befehle, deren Ergebnis kein ja oder nein ist, obwohl es so aussieht: kampf() liefert bei gewonnen 0,
   eine Suche -1 fuer keinen und 0 fuer den ersten Helden, eine Frage -1 fuer abgebrochen. Als Bedingung allein waere das eine Falle */
static struct { int ende; const char *befehl; char art; int antworten; } nackt;	/* ende = code_n gleich nach dem Aufruf. art: k kampf, p Probe, h Held, l Platz, f Frage, i immer eine Antwort */
#define KAMPF_HINWEIS "kampf() liefert kampfausgang.gewonnen, kampfausgang.verloren oder kampfausgang.geflohen. Schreib den Vergleich aus, zum Beispiel wenn kampf(2) = kampfausgang.gewonnen"
static void nackt_merken(const struct skript_befehl *b, int n)
{
	static const struct { const char *name; char art; } t[] = { { "kampf", 'k' }, { "talentprobe", 'p' }, { "eigenschaftsprobe", 'p' }, { "zauberprobe", 'p' }, { "platz_von", 'l' },
		{ "frage", 'f' }, { "dialog", 'f' }, { "eingabe", 'e' }, { "eingabe_text", 'g' }, { "name", 'g' }, { "frage_pflicht", 'i' }, { "dialog_pflicht", 'i' }, { NULL } }; int i;
	nackt.ende = 0;
	for (i = 0; t[i].name; i++) if (!strcmp(t[i].name, b->name)) nackt.art = t[i].art, nackt.ende = code_n;
	if (b->ergebnis == 'h' || b->ergebnis == 'i') nackt.art = 'h', nackt.ende = code_n;
	nackt.befehl = b->name; nackt.antworten = strchr("fi", nackt.art) ? n - (b->name[0] == 'd' ? 3 : 1) : 0;
}
static void kein_nackter_wert(void)
{
	const char *const b = nackt.befehl;
	if (typ == 't') fehler("ein Text allein ist keine Bedingung. Vergleiche ihn, zum Beispiel wenn eingabe_text() = \"Rabe\"");
	if (!nackt.ende || nackt.ende != code_n) return;
	switch (nackt.art) {
		case 'k': fehler(KAMPF_HINWEIS);
		case 'h': fehler("%s() liefert einen Helden, 0 ist der erste und -1 heißt keiner. Schreib %s(...) >= 0", b, b);
		case 'l': fehler("%s() liefert einen Platz im Gepäck, 0 ist der erste und -1 heißt nicht dabei. Schreib %s(...) >= 0", b, b);
		case 'f': fehler("%s() liefert die Nummer der Antwort, -1 heißt abgebrochen. Schreib %s(...) = 1, oder nimm janein()", b, b);
		case 'e': fehler("%s() liefert die eingetippte Zahl, -1 heißt abgebrochen. Schreib %s(...) >= 0", b, b);
		case 'i': fehler("%s() liefert die Nummer der Antwort, ab 1. Schreib %s(...) = 1, oder nimm janein()", b, b);
	}
}
static int konstante(int ab, int32_t *w)	/* steht seit ab nur eine feste Zahl oder ein fester Text da? */
{
	if (code_n - ab == 2 && code[ab] == OP_ZAHL) { *w = code[ab + 1]; return 1; }
	if (code_n - ab == 3 && code[ab] == OP_ZAHL && code[ab + 2] == OP_MINUS) { *w = -code[ab + 1]; return 1; }
	return 0;
}
/* Werte eines Helden haengen an dem Namen, der den Helden haelt: wer.le, wer.talent[talente.klettern]. Dahinter steht der Merker
   held.le mit dem Helden als erstem Platz. wer ist eine Variable, ein Merker oder ein Name aus zahl. Hiess bis 0.9 held.le[wer] */
static char traeger[80];	/* der Name vor dem Punkt, gesetzt von suche_wert() fuer das folgende platz() */
static int heldenwert(int m) { const struct skript_merker *const k = skript_merker(m); return !strncmp(k->name, "held.", 5) && k->anzahl / k->zweite == 7; }
static int ist_traeger(const char *t)
{
	int32_t w; const int treffer = alias_treffer; int da = suche_lokal(t) >= 0;
	if (!da) { int i; for (i = 0; i < alias_n && !da; i++) if (!strcmp(aliase[i].name, t)) da = skript_merker(aliase[i].merker)->anzahl == 1; }
	if (!da) { const int m = streu_suche(t, 0, 0); da = m >= 0 && skript_merker(m)->anzahl == 1; }
	if (!da) { int i; for (i = 0; i < konstante_n && !da; i++) da = !strcmp(konstanten[i].name, t) && konstanten[i].art != 'f'; (void)w; }
	alias_treffer = treffer; return da;
}
static int suche_wert(char *name)	/* wie suche_alias(); aus wer.le wird held.le, und wer steht in traeger */
{
	char *const p = strrchr(name, '.'); int m;
	traeger[0] = 0;
	if (p && p > name && p - name < (int)sizeof(traeger) && strlen(p) < 60 && (!strncmp(name, "held.", 5) || streu_suche(name, 0, 1) < 0)) {	/* gegner.mr bleibt gegner.mr, auch wenn eine Variable gegner heisst */
		char t[80], n[80]; memcpy(t, name, (size_t)(p - name)); t[p - name] = 0; snprintf(n, sizeof(n), "held%s", p);
		if (ist_traeger(t) && (m = streu_suche(n, 0, 0)) >= 0 && heldenwert(m)) { m = suche_alias(n); if (m >= 0) { strcpy(traeger, t); strcpy(name, n); return m; } }
	}
	return suche_alias(name);
}
static void platz(int m)	/* [i] oder [i, j], ohne Klammern Platz 0 */
{
	if (heldenwert(m)) {
		const struct skript_merker *const k = skript_merker(m); char t[80]; int i; int32_t w; const int treffer = alias_treffer;
		strcpy(t, traeger); traeger[0] = 0;
		if (!t[0]) fehler("%s: davor steht der Name, der den Helden hält, zum Beispiel wer.%s%s. Aus %s[wer%s] wird wer.%s%s", k->name, k->name + 5, k->zweite > 1 ? "[...]" : "", k->name, k->zweite > 1 ? ", ..." : "", k->name + 5, k->zweite > 1 ? "[...]" : "");
		if ((i = suche_lokal(t)) >= 0) { lokale[i].gelesen = 1; schreib(OP_LOKAL); schreib(i); }
		else if ((i = suche_alias(t)) >= 0) { alias_zugriff(1, 0); schreib(OP_ZAHL); schreib(0); schreib(OP_MERKER); schreib(i); }
		else if (suche_name(t, &w)) { if (w < 0 || w > 6) fehler("%s ist %d: Helden stehen auf Platz 0 bis 6", t, (int)w); schreib(OP_ZAHL); schreib(w); }
		else fehler("%s gibt es nicht", t);
		alias_treffer = treffer;
		if (k->zweite > 1) {
			const int ab = code_n;
			if (!nimm("[")) fehler("%s.%s: hier fehlt in eckigen Klammern, welcher Wert gemeint ist, zum Beispiel %s.%s[...]", t, k->name + 5, t, k->name + 5);
			schreib(OP_ZAHL); schreib(k->zweite); schreib(OP_MAL); im_platz++; (void)ab;
			{ const int ab2 = code_n; ausdruck(); if (konstante(ab2, &w) && (w < 0 || w >= k->zweite)) fehler("%s.%s hat keinen Platz %d", t, k->name + 5, (int)w); }
			if (ist(",")) fehler("%s.%s: der Held steht schon davor, in der Klammer steht nur noch ein Wert. Aus held.%s[wer, ...] wird wer.%s[...]", t, k->name + 5, k->name + 5, k->name + 5);
			schreib(OP_PLUS); im_platz--; brauche("]");
		} else if (ist("[")) fehler("%s.%s: der Held steht schon davor, die Klammer entfällt. Aus held.%s[wer] wird wer.%s", t, k->name + 5, k->name + 5, k->name + 5);
		return;
	}
	if (!nimm("[")) { schreib(OP_ZAHL); schreib(0); return; }
	{
		const struct skript_merker *const k = skript_merker(m); const int ab = code_n; int32_t w;
		im_platz++; ausdruck(); if (konstante(ab, &w) && (w < 0 || w >= k->anzahl / k->zweite)) fehler("%s hat keinen Platz %d", k->name, (int)w);
	}
	if (skript_merker(m)->zweite > 1) { brauche(","); schreib(OP_ZAHL); schreib(skript_merker(m)->zweite); schreib(OP_MAL); ausdruck(); schreib(OP_PLUS); }
	im_platz--; brauche("]");
}
static void einzahl(const char *wofuer, int32_t *w)	/* feste Zahl ausserhalb von Anweisungen */
{
	const int minus = nimm("-");
	if (tok == T_ZAHL) *w = tok_zahl;
	else if (tok != T_NAME) fehler("%s: feste Zahl erwartet", wofuer);
	else if (!suche_name(tok_text, w)) { const char *const a = vorschlag(tok_text); if (a) fehler("%s: feste Zahl erwartet, nicht %s. Meinst du %s?", wofuer, tok_text, a); fehler("%s: feste Zahl erwartet", wofuer); }
	if (minus) *w = -*w;
	lies();
}

/* Geldbetrag: Summe aus Zahlen, dukaten(...) und silber(...), in Hellern. Mit t auch Wuerfel, 2W6 oder dukaten(1W6), sie faellt das Spiel beim Oeffnen */
static int32_t geld_lesen(const char *wofuer, struct skript_truhe *t)
{
	int32_t summe = 0; int minus = nimm("-");
	for (;;) {
		int mal = 1, klammer = 0; int32_t w;
		if (tok == T_NAME && !strcmp(tok_text, "dukaten")) mal = 100; else if (tok == T_NAME && !strcmp(tok_text, "silber")) mal = 10;
		if (mal > 1) { lies(); brauche("("); klammer = 1; }
		if (minus) mal = -mal;
		if (tok == T_WUERFEL) {
			if (!t) fehler("%s: hier geht kein Würfel, nur ein fester Betrag", wofuer);
			if (tok_zahl < 1 || tok_zahl > 100 || tok_zahl2 < 2 || tok_zahl2 > 1000) fehler("%s: 1 bis 100 Würfel mit 2 bis 1000 Seiten", wofuer);
			if (t->wurf_n == SKRIPT_WUERFE) fehler("%s: höchstens %d verschiedene Würfe", wofuer, SKRIPT_WUERFE);
			t->wurf[t->wurf_n].n = tok_zahl; t->wurf[t->wurf_n].seiten = tok_zahl2; t->wurf[t->wurf_n++].mal = mal; lies();
		} else { if (klammer && tok != T_ZAHL) fehler("%s: in der Klammer steht eine feste Zahl%s, zum Beispiel dukaten(2)", wofuer, t ? " oder ein Würfel" : ""); einzahl(wofuer, &w); if (w < -10000000 || w > 10000000) fehler("%s: der Betrag ist zu groß", wofuer); summe += w * mal; }
		if (klammer) brauche(")");
		if (ist("+") || ist("-")) { minus = ist("-"); lies(); continue; }
		return summe;
	}
}

/* Passt die Nummer zur Art der Angabe? 0 = nein, Meldung in z. name = der feste Name, aus dem sie kommt, oder NULL */
static int art_passt(const char *befehl, char art, int32_t w, const char *name, char *z, size_t platz)
{
	const struct skript_angabeart *a; const size_t l = name ? strcspn(name, ".") : 0;
	for (a = skript_angabearten; a->art && a->art != art; a++) { }
	if (!a->art) return 1;
	if ((art == 'a' || art == 'h') && w > a->bis && skript_ressource_pfad(art, w, NULL)) return 1;	/* eigenes Bild aus ressourcen.json, hinter denen des Spiels */
	if (art == 'g' && skript_gegenstand(w)) return 1;	/* eigener Gegenstand */
	if (l && name[l] && (strlen(a->vorsatz) != l || strncmp(a->vorsatz, name, l))) { snprintf(z, platz, "%s: hier gehört ein Name mit %s. hin, nicht %s", befehl, a->vorsatz, name); return 0; }
	if (w >= a->von && w <= a->bis) return 1;
	snprintf(z, platz, "%s: %d gibt es bei %s nicht, nur %d bis %d", befehl, (int)w, a->vorsatz, a->von, a->bis); return 0;
}
/* Passt eine feste Angabe zur Art im Muster? Was erst beim Spielen feststeht, prueft lauf() */
static void angabe_pruefen(const char *name, char art, int32_t w)
{
	if (art == 'h' && (w < 0 || w > 6) || art == 'H' && (w < -1 || w > 6)) fehler("diesen Helden gibt es nicht");
	if (art == 't' && w < SKRIPT_TEXT || art == 'T' && w && w < SKRIPT_TEXT) fehler("hier wird ein Text gebraucht, keine Zahl");
	if (art == 'z' && w >= SKRIPT_TEXT) fehler("%s: hier wird eine Zahl gebraucht, kein Text", name);
}
static void vorlage_pruefen(const struct skript_aufruf *a, int n)	/* format: so viele Werte wie Platzhalter, und von der richtigen Art */
{
	const char *v = texte[a->wert[0] - SKRIPT_TEXT]; int k = 0;
	for (; *v; v++) if (*v == '%') {
		v++; while (*v && strchr("-0123456789.l", *v)) v++;
		if (*v == '%') continue;
		if (!*v || !strchr("sdiuc", *v)) fehler("format: %%%c gibt es nicht, nur %%s, %%d und %%%%", *v ? *v : ' ');
		if (++k < 4 && a->fest >> k & 1) angabe_pruefen("format", *v == 's' ? 't' : 'z', a->wert[k]);
	}
	if (k != n - 1) fehler("format: die Vorlage hat %d Platzhalter, dahinter stehen %d Werte", k, n - 1);
}
/* Parameter eines Befehls oder einer Funktion, klammer = in Klammern */
static void variable_neu(char *name, int groesse, int anzahl, int sichern, int mit_namen);
static void nur_eigenstaendig(const char *was);
static int dungeon_hier;	/* der Dungeon, in dessen Block der Uebersetzer steht, 0 = anderswo */
static void platz_merken(int art, int funktion, int angabe, int alias)
{
	struct platzstelle p; p.art = art; p.funktion = funktion; p.angabe = angabe; p.alias = alias; p.q = hier();
	platzstellen = groesser(platzstellen, platzstelle_n, sizeof(*platzstellen)); platzstellen[platzstelle_n++] = p;
}
#define PLATZ_RAT "Schreib den Platz mit seinem Namen hin, nimm_held(held, plätze.kopf), oder nimm, was dort liegt: nimm_held(held, held.gepäck[i])"
static void platz_statt_gegenstand(const char *name)	/* gleich nach einer Angabe, die ein Gegenstand sein muss */
{
	if (herkunft.platz) fehler("%s: hier steht die Nummer eines Platzes, das Spiel hielte sie für einen Gegenstand. %s", name, !strcmp(name, "nimm_held") ? PLATZ_RAT : "Was auf einem Platz liegt, sagt held.gepäck[i]");
	if (herkunft.alias) platz_merken(1, -1, 0, herkunft.alias - 1);
	else if (herkunft.angabe) platz_merken(1, eintraege[block_eintrag].schluessel, herkunft.angabe - 1, -1);
}
static int vom_platz;	/* nimm_held mit plaetze.x statt eines Gegenstands */
static struct skript_aufruf gelesen;	/* feste Angaben des letzten parameter() */
static int parameter(const char *muster, const char *arten, int klammer, const char *name)
{
	int n = 0, freiwillig = 0, exakt = 0; struct skript_aufruf a; memset(&a, 0, sizeof(a)); a.q = hier(); a.dungeon = dungeon_hier;
	const int vergleich_alt = im_vergleich; int platz_statt = 0; im_vergleich = 0;
	if (!(klammer ? ist(")") : tok == T_ZEILE || tok == T_ENDE)) do {
		if (muster && *muster == '?') { freiwillig = 1; muster++; }
		if (muster && !*muster) fehler("%s: zu viele Angaben", name);
		if (muster && ((!strncmp(name, "frage", 5) && n > 20) || ((!strcmp(name, "dialog") || !strcmp(name, "dialog_pflicht")) && n > 22))) fehler("%s: höchstens 20 Antworten", name);
		if (muster && *muster == 'm') {
			const int m = tok == T_NAME ? suche_wert(tok_text) : -1;
			if (m < 0) fehler("%s: hier muss ein Merker stehen", name);
			alias_zugriff(1, 1); lies(); platz(m); schreib(OP_PLATZ); schreib(m);
		} else {
			const int ab = code_n; int32_t w; const char vorher = angabe_art; name_gelesen = NULL; zahl_gelesen = 0;
			angabe_art = muster && n < (int)strlen(arten) ? arten[n] : 0; ausdruck(); angabe_art = vorher;
			if (!strcmp(name, "exakt_gleich")) {	/* eine Seite nur Grossbuchstaben, die andere fest mit kleinen: nie gleich */
				if (nackt.ende && nackt.ende == code_n && nackt.art == 'g') exakt |= 1; else if (konstante(ab, &w) && w >= SKRIPT_TEXT && strcmp(skript_text(w), skript_text_roh(w))) exakt |= 2;
				if (exakt == 3) fehler("exakt_gleich: was der Spieler eintippt und Namen von Helden stehen immer in Großbuchstaben, das ist hier nie gleich. Schreib = statt exakt_gleich");
			}
			const char mu = !muster || (n && !strcmp(name, "format")) ? 0 : *muster == '*' ? muster[-1] : *muster;
			if (muster && !intern_frei && n < (int)strlen(arten) && arten[n] == 'g' && !konstante(ab, &w) && !(nackt.ende && nackt.ende == code_n && nackt.art == 'l')) platz_statt_gegenstand(name);
			if (konstante(ab, &w)) {
				char z[200];
				if (w >= SKRIPT_TEXT && mu && strchr("zhH", mu)) {
					if (!n && !strncmp(name, "dialog", 6)) fehler("%s: zuerst steht mit_gesicht oder ohne_gesicht. Welches Porträt, sagt davor die Zeile gesicht", name);
					const char ar = n < (int)strlen(arten) ? arten[n] : 0; const struct skript_angabeart *v; for (v = skript_angabearten; v->art && v->art != ar; v++) { }
					if (ar == 'a' || ar == 'h') fehler("%s: hier gehört ein Name hin, kein Text. Eigene Bilder bekommen ihn in ressourcen.json, hier steht dann ressourcen.name, die des Spiels heißen %s.name", name, v->vorsatz);
					if (v->art) fehler("%s: hier gehört ein Name wie %s.name hin, kein Text", name, v->vorsatz);
				}
				if (muster && !strcmp(name, "nimm_held") && n == 1 && name_gelesen && !strncmp(name_gelesen, "plaetze.", 8)) {	/* statt eines Gegenstands ein Platz: das macht nimm_vom_platz */
					platz_statt = 1; a.wert[n] = w; a.fest |= 1 << n; n++; if (*muster != '*') muster++; continue;
				}
				if (muster && !intern_frei && n < (int)strlen(arten) && !art_passt(name, arten[n], w, name_gelesen, z, sizeof(z))) fehler("%s", z);
				if (muster && w >= SKRIPT_TEXT && (n || strcmp(name, "format")) && (strstr(texte[w - SKRIPT_TEXT], "%s") || strstr(texte[w - SKRIPT_TEXT], "%d"))) pruefung_hinweis(hier(), "%s: %%s und %%d füllt nur format(...) aus, hier erscheinen sie so im Text", name);
				if (muster && n < (int)strlen(arten) && zahl_gelesen && !name_gelesen && arten[n] != 'b') {	/* Nummern mit Namen nur als Name, sonst fehlen sie in pruefen.mjs --nutzung und sind unlesbar */
					const struct skript_angabeart *v; for (v = skript_angabearten; v->art && v->art != arten[n]; v++) { }
					if (v->art) fehler("%s: hier geht keine Zahl, nur ein Name wie %s.name. Alle Namen stehen in namen.md", name, v->vorsatz);
				}
				if (n < 4) { a.fest |= 1 << n; a.wert[n] = w; }
				if (mu) angabe_pruefen(name, mu, w);
			} else if (!strcmp(name, "nimm_held") && n == 1 && nackt.ende == code_n && nackt.ende && nackt.art == 'l') fehler("nimm_held: platz_von() braucht es hier nicht, schreib den Gegenstand selbst: nimm_held(held, gegenstände.seil)");
			else if ((mu == 't' || mu == 'T') && typ == 'z') fehler("%s: hier wird ein Text gebraucht, keine Zahl. Mit einem Text davor wird aus der Zahl einer: \"\" + ...", name);
			else if (mu && strchr("zhH", mu) && typ == 't') fehler("%s: hier wird eine Zahl gebraucht, kein Text", name);
		}
		if (!muster && herkunft.platz && !intern_frei) platz_merken(0, suche_funktion(name), n, -1);
		n++;
		if (muster && *muster != '*') muster++;
	} while (nimm(","));
	if (muster && *muster && *muster != '?' && *muster != '*' && !freiwillig) fehler("%s: es fehlen Angaben", name);
	im_vergleich = vergleich_alt; gelesen = a; vom_platz = platz_statt; return n;
}
/* Angaben, die fuer sich gueltig sind, aber sicher nicht so gemeint */
static void angaben_pruefen(const struct skript_aufruf *a)
{
	const char *const b = a->befehl; int32_t mit = 1, ohne = 0; const int ab = nutzung_n;
	if (intern_frei) return;
	if ((!strcmp(b, "zeit") || !strcmp(b, "zeit_bis")) && a->fest & 1 && a->wert[0])
		fehler(b[4] ? "zeit_bis: die nackte Zahl %d zählt in Schritten des Spiels, eine Minute hat 90. Für %d Uhr schreib zeit_bis stunden(%d)" : "zeit: die nackte Zahl %d zählt in Schritten des Spiels, eine Minute hat 90. Schreib zeit minuten(%d) oder zeit stunden(%d)", (int)a->wert[0], (int)a->wert[0], (int)a->wert[0]);
	if ((!strcmp(b, "dialog") || !strcmp(b, "dialog_pflicht")) && a->fest & 1) {
		suche_name("mit_gesicht", &mit); suche_name("ohne_gesicht", &ohne); nutzung_n = ab;
		if (a->wert[0] != mit && a->wert[0] != ohne) fehler("%s: zuerst steht mit_gesicht oder ohne_gesicht. Welches Porträt, sagt davor die Zeile gesicht", b);
	}
	{	/* test_talent() wuerfelt nur ab Schusswaffen, darunter gilt jede Probe als misslungen */
		const int t = !strncmp(b, "talentprobe", 11) ? 1 : !strcmp(b, "gruppenprobe") ? 0 : -1;
		if (t >= 0 && a->fest >> t & 1 && a->wert[t] < 7) pruefung_hinweis(a->q, "%s: auf ein Talent mit Nahkampfwaffen würfelt das Spiel nicht, die Probe misslingt immer", b);
	}
}
static void aufruf(const char *name, int klammer)
{
	int b = suche_befehl(name); const int f = b < 0 ? suche_funktion(name) : -1, ab = code_n; int n;
	if (b < 0 && f < 0) unbekannt(name);
	{ const char *const vor = im_befehl; im_befehl = b >= 0 ? skript_befehle[b].name : funktionen[f].name; n = parameter(b >= 0 ? skript_befehle[b].muster : NULL, b >= 0 ? skript_befehle[b].arten : "", klammer, name); im_befehl = vor; }
	if (f >= 0 && n != funktionen[f].parameter) fehler("%s braucht %d Angaben, nicht %d", name, funktionen[f].parameter, n);
	if (f >= 0) funktionen[f].benutzt = 1;
	else {
		if (vom_platz) { for (b = 0; strcmp(skript_befehle[b].name, "nimm_vom_platz"); b++) { } vom_platz = 0; }
		gelesen.befehl = skript_befehle[b].name; gelesen.n = n; if (!strcmp(name, "format") && gelesen.fest & 1) vorlage_pruefen(&gelesen, n);
		angaben_pruefen(&gelesen);
		rufe = groesser(rufe, ruf_n, sizeof(*rufe)); rufe[ruf_n++] = gelesen;
		if (!strcmp(name, "feld") && n >= 3 && n <= 4 && (gelesen.fest & ((1 << n) - 1)) == (1 << n) - 1) {	/* feste Felder gleich ausrechnen, dann kennt die Pruefung sie, etwa bei springe */
			const int32_t *v = gelesen.wert; code_n = ab; schreib(OP_ZAHL); schreib((v[0] << 12) + (v[1] << 8) + v[2] + (n > 3 ? v[3] << 4 : 0)); typ = 'z'; return;
		}
	}
	schreib(b >= 0 ? OP_BEFEHL : OP_FUNKTION); schreib(b >= 0 ? b : funktionen[f].eintrag); schreib(n);
	if (b >= 0) nackt_merken(&skript_befehle[b], n);
	typ = f >= 0 ? 0 : strchr("t-", skript_befehle[b].ergebnis) ? skript_befehle[b].ergebnis : 'z';
}

/* Vor dem Setzen eines Merkers: darf das Abenteuer ihn aendern? Gleich nach suche_alias() */
static void setzen_pruefen(int m, const char *n)
{
	static const struct { const char *name, *statt; } rat[] = { { "x", "versetze" }, { "y", "versetze" }, { "blick", "versetze" }, { "ebene", "ebene_tiefer oder ebene_höher" }, { "ort", "versetze_stadt" }, { "dungeon_nr", "dungeon_betreten oder dungeon_verlassen" },
		{ "uhr", "zeit oder zeit_bis" }, { "held.le", "schaden oder heilung" }, { "held.tot", "schaden" }, { NULL } }; int i;
	alias_zugriff(0, 1); if (intern_frei || !skript_merker(m)->lesen) return;
	for (i = 0; rat[i].name; i++) if (!strcmp(rat[i].name, skript_merker(m)->name)) fehler("%s lässt sich nur lesen. Ändern: %s", n, rat[i].statt);
	fehler("%s lässt sich nur lesen. Für eigene Werte nimm einen anderen Namen", n);
}

static void text_erlaubt(int m, const char *n)	/* gleich nach dem Ausdruck, der in den Merker soll */
{
	if (typ == 't' && (m < merker_n || eigen_zusatz[m - merker_n].sichern == 2)) fehler("%s nimmt nur Zahlen, keinen Text", n);
	if (typ == '-') typ = 0;
}
static void platz_im_merker(int treffer) { if (treffer >= 0 && herkunft.platz) aliase[treffer].platz = 1; }	/* gleich nach dem Ausdruck, der in den Merker soll */
static void grundwert(void)
{
	char name[64]; int32_t w; int i;
	typ = 'z'; memset(&herkunft, 0, sizeof(herkunft));
	if (tok == T_ZAHL) { schreib(OP_ZAHL); schreib(tok_zahl); lies(); zahl_gelesen = 1; return; }
	if (tok == T_TEXT) { text_im_skript(0); schreib(OP_ZAHL); schreib(fester_text(tok_text)); lies(); typ = 't'; return; }
	if (tok == T_WUERFEL) {
		if (!tok_zahl2) fehler("einen Würfel mit 0 Seiten gibt es nicht");
		i = suche_befehl("wuerfle"); schreib(OP_ZAHL); schreib(tok_zahl); schreib(OP_ZAHL); schreib(tok_zahl2); schreib(OP_BEFEHL); schreib(i); schreib(2); lies(); return;
	}
	if (nimm("(")) { ausdruck(); brauche(")"); return; }
	if (tok != T_NAME) fehler("hier fehlt ein Wert%s%s", tok == T_ZEICHEN ? ", gefunden: " : "", tok == T_ZEICHEN ? tok_text : "");
	strcpy(name, tok_text); lies();
	if (!strcmp(name, "wahr") || !strcmp(name, "falsch")) { schreib(OP_ZAHL); schreib(name[0] == 'w'); return; }
	if (ist("(") && !strcmp(name, "wahl")) {	/* wahl(bedingung, dann, sonst): nur der passende Teil laeuft */
		int s, ende; char t; lies(); ausdruck(); kein_nackter_wert(); brauche(","); s = sprung(OP_SPRUNG_FALSCH, 0); ausdruck(); t = typ; brauche(","); ende = sprung(OP_SPRUNG, 0);
		code[s] = code_n; ausdruck(); brauche(")"); code[ende] = code_n; nackt.ende = 0; memset(&herkunft, 0, sizeof(herkunft)); if (t != typ) typ = 0; return;
	}
	if (nimm("(")) {
		aufruf(name, 1); memset(&herkunft, 0, sizeof(herkunft)); herkunft.platz = nackt.ende == code_n && nackt.art == 'l'; brauche(")"); if (typ != '-') return;
		if (!intern_frei) fehler("%s liefert keinen Wert, der Befehl steht allein in seiner Zeile", name);
		typ = 0; return;
	}
	if (nimm(":=")) {	/* Zuweisung mitten im Ausdruck */
		const int m = suche_lokal(name) < 0 ? suche_alias(name) : -1;
		const int ab = nutzung_n;
		if (m >= 0) { const int treffer = alias_treffer; setzen_pruefen(m, name); alias_zugriff(1, 1); schreib(OP_ZAHL); schreib(0); ausdruck(); platz_im_merker(treffer); text_erlaubt(m, name); nur_abgelegt(ab, im_befehl); schreib(OP_SETZE_LIES); schreib(m); return; }
		ausdruck(); nur_abgelegt(ab, im_befehl); if ((i = suche_lokal(name)) < 0) i = neu_lokal(name);
		lokale[i].gelesen = 1; lokale[i].her = herkunft;
		schreib(OP_DOPPELT); schreib(OP_SETZE_LOKAL); schreib(i); return;
	}
	if ((i = suche_lokal(name)) >= 0) { lokale[i].gelesen = 1; herkunft = lokale[i].her; schreib(OP_LOKAL); schreib(i); typ = 0; return; }
	if ((i = suche_wert(name)) >= 0) {
		const int treffer = alias_treffer; alias_zugriff(1, 0);
		platz(i); typ = 0; memset(&herkunft, 0, sizeof(herkunft)); herkunft.alias = treffer + 1; if (nimm(":=")) { const int ab = nutzung_n; alias_treffer = treffer; setzen_pruefen(i, name); ausdruck(); platz_im_merker(treffer); text_erlaubt(i, name); nur_abgelegt(ab, im_befehl); schreib(OP_SETZE_LIES); } else schreib(OP_MERKER); schreib(i); return;
	}
	if (!strncmp(name, "texte.", 6) || !strncmp(name, "namen.", 6)) {	/* Text aus texte_de.json, Name aus namen.json */
		const int art = name[0] == 'n';
		if ((i = textname_suche(name + 6, -1, art)) < 0) fehler("%s steht nicht in %s", name, textdatei[art]);
		textnamen[i].benutzt = 1; schreib(OP_ZAHL); schreib(textnamen[i].text); typ = 't'; return;
	}
	if (suche_name(name, &w)) { herkunft.platz = name_gelesen && !strncmp(name_gelesen, "plaetze.", 8); schreib(OP_ZAHL); schreib(w); return; }
	if (*karte_hier) {	/* im Block eines Dungeons oder Orts: ein Feld seiner Karte auch ohne den Namen davor, springe schatz statt springe keller.schatz */
		char n[140]; snprintf(n, sizeof(n), "%s.%s", karte_hier, name); if (suche_name(n, &w)) { schreib(OP_ZAHL); schreib(w); return; }
	}
	if (suche_befehl(name) >= 0 || suche_funktion(name) >= 0) fehler("%s braucht Klammern: %s(...)", name, name);
	unbekannt(name);
}
static void vorzeichen(void) { if (nimm("-")) { vorzeichen(); kein_text(typ); schreib(OP_MINUS); } else grundwert(); }
static void punkt(void) { vorzeichen(); while (ist("*") || ist("/") || ist("%")) { const int c = tok_text[0]; int ab; int32_t w; kein_text(typ); lies(); ab = code_n; vorzeichen(); kein_text(typ); typ = 'z'; memset(&herkunft, 0, sizeof(herkunft)); if (c != '*' && konstante(ab, &w) && !w) fehler("durch 0 geteilt"); schreib(c == '*' ? OP_MAL : c == '/' ? OP_DURCH : OP_REST); } }
static void strich(void)
{
	punkt();
	while (ist("+") || ist("-")) {
		const int c = tok_text[0], platz_links = herkunft.platz; const char links = typ; lies(); punkt();
		{ const int p = platz_links == 1 || herkunft.platz == 1; memset(&herkunft, 0, sizeof(herkunft)); herkunft.platz = p; }	/* plaetze.rucksack_1 + i bleibt ein Platz */
		if (c == '-') { kein_text(links); kein_text(typ); typ = 'z'; } else typ = links == 't' || typ == 't' ? 't' : links == 'z' && typ == 'z' ? 'z' : 0;
		schreib(c == '+' ? OP_PLUS : OP_ABZUG);
	}
}
static void vergleich(void)
{
	static const char *const z[] = { "=", "!=", "<", ">", "<=", ">=" }; int i;
	strich();
	for (i = 0; i < 6; i++) if (ist(z[i])) {
		const char was = nackt.ende && nackt.ende == code_n ? nackt.art : 0, links = typ, *const befehl = nackt.befehl; const int antworten = nackt.antworten, ab = code_n, vor = im_vergleich; int zahl, fest; int32_t w = 0;
		if (i > 1) kein_text(typ);
		im_vergleich = 1; lies(); zahl = tok == T_ZAHL; strich(); im_vergleich = vor; fest = konstante(ab, &w); if (i > 1) kein_text(typ);
		if (was == 'k' && zahl && code_n == ab + 2) fehler(KAMPF_HINWEIS);
		if ((links == 't' && typ == 'z' && !(fest && !w)) || (links == 'z' && typ == 't')) fehler("hier wird ein Text mit einer Zahl verglichen, das ist nie gleich");
		if (fest && was == 'p' && (w < 0 || (!w && (i == 2 || i == 5)))) fehler("%s() liefert 1 oder 0, dieser Vergleich trifft immer oder nie zu. Schreib wenn %s(...) oder wenn nicht %s(...)", befehl, befehl, befehl);
		if (fest && was == 'h' && i == 3 && !w) fehler("%s() liefert einen Helden, und 0 ist der erste. Schreib %s(...) >= 0", befehl, befehl);
		if (fest && (was == 'f' || was == 'i') && i == 0 && antworten > 0 && w > antworten) fehler("%s() hat hier nur %d Antworten, %d kommt nie heraus", befehl, antworten, (int)w);
		schreib(OP_GLEICH + i); typ = 'z'; memset(&herkunft, 0, sizeof(herkunft)); return;
	}
}
static void verneinung(void) { if (nimm("nicht")) { verneinung(); kein_nackter_wert(); schreib(OP_NICHT); typ = 'z'; } else vergleich(); }
static void und_kette(void) { verneinung(); while (ist("und")) { int s; kein_nackter_wert(); lies(); s = sprung(OP_UND, 0); verneinung(); kein_nackter_wert(); schreib(OP_WAHR); code[s] = code_n; typ = 'z'; } }
static void ausdruck(void) { und_kette(); while (ist("oder")) { int s; kein_nackter_wert(); lies(); s = sprung(OP_ODER, 0); und_kette(); kein_nackter_wert(); schreib(OP_WAHR); code[s] = code_n; typ = 'z'; } }

static void block(void);
static int block_sonst;	/* Ergebnis eines Blocks ohne zurueck */
static void loese(int kette, int ziel) { while (kette > 0) { const int n = code[kette]; code[kette] = ziel; kette = n; } }

static void anweisung(void)
{
	char name[64]; int i;
	if (tok != T_NAME) fehler("hier sollte eine Anweisung stehen");
	if (nimm("ohne_weg")) {	/* nur fuer die Pruefung: zu dieser Stelle fuehrt erst im Spiel ein Weg */
		if (block_art != EV_dungeon_stelle || block_eintrag < 0) fehler("ohne_weg gibt es nur in stelle, truhe, ort und kreuzung");
		eintraege[block_eintrag].ohne_weg = 1; zeilenende(); return;
	}
	schreib(OP_ZEILE); schreib(zeile);
	if (nimm("wenn")) {
		int ende = 0, s;
		ausdruck(); kein_nackter_wert(); s = sprung(OP_SPRUNG_FALSCH, 0); block();
		while (nimm("sonst")) {
			ende = sprung(OP_SPRUNG, ende); code[s] = code_n; s = 0;
			if (nimm("wenn")) { schreib(OP_ZEILE); schreib(zeile); ausdruck(); kein_nackter_wert(); s = sprung(OP_SPRUNG_FALSCH, 0); block(); } else { block(); break; }
		}
		if (s) code[s] = code_n;
		loese(ende, code_n); return;
	}
	if (ist("solange") || ist("fuer")) {
		const int fuer = ist("fuer"), ende_alt = schleife_ende, anfang_alt = schleife_anfang; int anfang, s, v = 0, grenze = 0, jeden = 0, zahl;
		lies();
		if (fuer && nimm("jeden")) {	/* jeder lebende Held der aktiven Gruppe */
			if (tok != T_NAME) fehler("für jeden: hier fehlt ein Name, zum Beispiel für jeden held");
			jeden = 1; v = neu_lokal(tok_text); lies(); schreib(OP_ZAHL); schreib(0); schreib(OP_SETZE_LOKAL); schreib(v);
			anfang = code_n; schreib(OP_LOKAL); schreib(v); schreib(OP_ZAHL); schreib(6); schreib(OP_KLEINERGLEICH);
		} else if (fuer) {
			if (tok != T_NAME) fehler("für: hier fehlt ein Name");
			strcpy(name, tok_text); lies(); brauche("von"); zahl = tok == T_ZAHL; ausdruck(); v = neu_lokal(name); lokale[v].her = herkunft; if (zahl && !herkunft.platz) lokale[v].her.platz = 2; schreib(OP_SETZE_LOKAL); schreib(v);
			brauche("bis"); ausdruck(); grenze = neu_lokal(" "); schreib(OP_SETZE_LOKAL); schreib(grenze);
			anfang = code_n; schreib(OP_LOKAL); schreib(v); schreib(OP_LOKAL); schreib(grenze); schreib(OP_KLEINERGLEICH);
		} else { anfang = code_n; ausdruck(); kein_nackter_wert(); }
		if (fuer) lokale[v].gelesen = 1;
		s = sprung(OP_SPRUNG_FALSCH, 0); schleife_ende = schleife_anfang = 0;
		if (jeden) { schreib(OP_LOKAL); schreib(v); schreib(OP_BEFEHL); schreib(suche_befehl("lebt_in_gruppe")); schreib(1); schleife_anfang = sprung(OP_SPRUNG_FALSCH, 0); }
		block(); loese(schleife_anfang, code_n);
		if (fuer) { schreib(OP_LOKAL); schreib(v); schreib(OP_ZAHL); schreib(1); schreib(OP_PLUS); schreib(OP_SETZE_LOKAL); schreib(v); }
		sprung(OP_SPRUNG, anfang); code[s] = code_n; loese(schleife_ende, code_n);
		schleife_ende = ende_alt; schleife_anfang = anfang_alt; if (fuer) strcpy(lokale[v].name, " "); return;
	}
	if (nimm("wiederhole")) {
		const int ende_alt = schleife_ende, anfang_alt = schleife_anfang, anfang = code_n;
		schleife_ende = schleife_anfang = 0; block(); loese(schleife_anfang, code_n);
		if (!ist("bis")) fehler("nach wiederhole und dem Block fehlt bis");
		schreib(OP_ZEILE); schreib(zeile); lies(); ausdruck(); kein_nackter_wert(); sprung(OP_SPRUNG_FALSCH, anfang); loese(schleife_ende, code_n);
		schleife_ende = ende_alt; schleife_anfang = anfang_alt; zeilenende(); return;
	}
	if (nimm("abbruch")) { if (schleife_ende < 0) fehler("abbruch geht nur in einer Schleife"); schleife_ende = sprung(OP_SPRUNG, schleife_ende); zeilenende(); return; }
	if (nimm("weiter")) { if (schleife_ende < 0) fehler("weiter geht nur in einer Schleife"); schleife_anfang = sprung(OP_SPRUNG, schleife_anfang); zeilenende(); return; }
	if (nimm("bleibt_draussen")) {	/* im Gebaeude: die Gruppe geht nicht hinein */
		if (block_art != EV_gebaeude) fehler("bleibt_draußen gibt es nur in einem Block gebäude");
		schreib(OP_ZAHL); schreib(1); schreib(OP_ZURUECK); zeilenende(); return;
	}
	if (nimm("zurueck")) {
		if (tok == T_ZEILE || tok == T_ENDE) { schreib(OP_ZAHL); schreib(block_sonst); }
		else if (block_art == EV_gebaeude) fehler("im Gebäude steht zurück ohne Wert: die Gruppe geht hinein. Soll sie vor dem Haus bleiben, heißt die Zeile bleibt_draußen");
		else ausdruck();
		schreib(OP_ZURUECK); zeilenende(); return;
	}
	if (nimm("nichts")) { zeilenende(); return; }
	if (ist("sonst")) fehler("sonst ohne wenn");
	strcpy(name, tok_text); lies();
	if (ist("=") || ist("[")) {
		char roh[sizeof(name)]; strcpy(roh, name);
		if (suche_lokal(name) < 0 && (i = suche_wert(name)) >= 0) {
			const int treffer = alias_treffer; int ab; setzen_pruefen(i, roh); platz(i); brauche("="); ab = nutzung_n; ausdruck(); platz_im_merker(treffer); text_erlaubt(i, roh); nur_abgelegt(ab, im_befehl); schreib(OP_SETZE_MERKER); schreib(i);
		} else {
			int32_t w; brauche("=");
			int ab;
			if (suche_name(name, &w)) fehler("%s ist ein fester Name", name);
			ab = nutzung_n; ausdruck(); nur_abgelegt(ab, im_befehl); if ((i = suche_lokal(name)) < 0) i = neu_lokal(name);
			lokale[i].her = herkunft; schreib(OP_SETZE_LOKAL); schreib(i);
		}
		zeilenende(); return;
	}
	if (ist("(")) { lies(); aufruf(name, 1); brauche(")"); } else aufruf(name, 0);
	schreib(OP_WEG); zeilenende();
}
static void block(void)
{
	int vorbei = 0;
	zeilenende(); if (tok != T_EIN) fehler("hier fehlt ein eingerückter Block"); lies();
	while (tok != T_AUS && tok != T_ENDE) {
		if (vorbei == 1) { pruefung_hinweis(hier(), "diese Zeile wird nie erreicht"); vorbei = 2; }
		if (!vorbei && (ist("zurueck") || ist("abbruch") || ist("weiter") || ist("bleibt_draussen"))) vorbei = 1;
		anweisung();
	}
	if (tok == T_AUS) lies();
}

/* ein Eintrag = Ereignis oder Funktion */
static int *ereignis_streu, ereignis_max;	/* Nummer + 1 des Eintrags */
static int ereignis_zahl[EV_ZAHL];
static unsigned int ereignis_h(int art, int schluessel) { return (unsigned int)art * 40503u + (unsigned int)schluessel * 2654435761u; }
static void ereignis_merken(int e) { unsigned int h = ereignis_h(eintraege[e].art, eintraege[e].schluessel); h ^= h >> 15; while (ereignis_streu[h % (unsigned)ereignis_max]) h++; ereignis_streu[h % (unsigned)ereignis_max] = e + 1; }
static void ereignisse_ordnen(void)
{
	int i; free(ereignis_streu); ereignis_max = eintrag_n * 2 + 64; ereignis_streu = calloc((size_t)ereignis_max, sizeof(int)); memset(ereignis_zahl, 0, sizeof(ereignis_zahl));
	for (i = 0; i < eintrag_n; i++) if (eintraege[i].art < EV_ZAHL && !eintraege[i].folge) { ereignis_merken(i); ereignis_zahl[eintraege[i].art]++; }
}
static int eintrag_neu(int art, int schluessel, int mehrfach)	/* mehrfach = weitere Bloecke sind erlaubt, sie laufen der Reihe nach */
{
	int i, davor = -1;
	if (art != EV_FUNKTION) for (i = 0; i < eintrag_n; i++) if (eintraege[i].art == art && eintraege[i].schluessel == schluessel) {
		if (i < eintrag_alt) { eintraege[i].art = EV_ERSETZT; continue; }
		if (!mehrfach) fehler("das gibt es schon in %s, Zeile %d", dateien[eintraege[i].datei], eintraege[i].zeile);
		davor = i;
	}
	if (davor >= 0) eintraege[davor].naechster = eintrag_n + 1;
	eintraege = groesser(eintraege, eintrag_n, sizeof(*eintraege)); memset(&eintraege[eintrag_n], 0, sizeof(*eintraege));
	eintraege[eintrag_n].art = art; eintraege[eintrag_n].schluessel = schluessel; eintraege[eintrag_n].datei = datei_n - 1; eintraege[eintrag_n].zeile = zeile; eintraege[eintrag_n].folge = davor >= 0; return eintrag_n++;
}
static void eintrag_block(int e)
{
	int i;
	eintraege[e].start = code_n; eintraege[e].datei = datei_n - 1; lokal_max = lokal_n; schleife_ende = schleife_anfang = -1; block_art = eintraege[e].art; block_eintrag = e;
	if (eintraege[e].art == EV_FUNKTION) for (i = 0; i < eintraege[e].parameter; i++) lokale[i].her.angabe = i + 1;
	eintraege[e].streng = !intern_frei; block_sonst = eintraege[e].art < EV_ZAHL ? skript_ereignisarten[eintraege[e].art].sonst : 0;
	block(); schreib(OP_ZAHL); schreib(block_sonst); schreib(OP_ZURUECK);
	for (i = eintraege[e].parameter; i < lokal_n; i++) if (!lokale[i].gelesen && lokale[i].name[0] != ' ') {
		struct skript_quelle s = hier(); const char *const a = aehnlich(lokale[i].name, 1); s.zeile = lokale[i].zeile;
		if (a) pruefung_hinweis(s, "%s bekommt einen Wert, den niemand liest. Meinst du %s?", lokale[i].name, a); else pruefung_hinweis(s, "%s bekommt einen Wert, den niemand liest", lokale[i].name);
	}
	eintraege[e].lokale = lokal_max; lokal_n = 0;
}
static int namensliste(void)	/* (a, b, c) */
{
	if (!nimm("(")) return 0;
	if (!ist(")")) do { if (tok != T_NAME) fehler("hier fehlt ein Name"); neu_lokal(tok_text); lies(); } while (nimm(","));
	brauche(")"); return lokal_n;
}
/* Felder mit Namen ("felder" in der Karte, bis 0.9 "marken"). Sie stehen in der JSON-Datei der Karte und heissen im Skript grab.harun, im Block des Dungeons oder Orts nur harun */
static const char *quellordner;		/* NULL = der Text kommt nicht aus einem Ordner */
static void marken_lesen(const char *ort, const char *json)	/* ein Fehler in der Karte beendet das Laden gleich, sonst fehlen nur lauter Marken */
{
	const char *const f = quellordner ? daten_marken(quellordner, json, ort) : NULL; if (!f) return;
	snprintf(meldung, sizeof(meldung), "%s", f); fehler_datei = -1; longjmp(fehlersprung, 1);
}
static void kampfnamen_lesen(const char *json)	/* Kaempfe mit "name" in kaempfe.json oder der Karte eines Dungeons */
{
	const char *const f = quellordner ? daten_kampfnamen(quellordner, json) : NULL; if (!f) return;
	snprintf(meldung, sizeof(meldung), "%s", f); fehler_datei = -1; longjmp(fehlersprung, 1);
}
void skript_kampfname(const char *name, int nummer, const char *datei, int zeile)
{
	char n[100]; struct skript_quelle q; snprintf(n, sizeof(n), "kaempfe.%s", name);
	q.datei = kopie(datei, (int)strlen(datei)); q.zeile = zeile; konstante_neu(kopie(n, (int)strlen(n)), nummer, NULL, 0, q);
}
static int marke(const char *ort, int32_t *w)	/* 1 = hier stand eine */
{
	char n[140]; int32_t v; const size_t l = strlen(ort); if (tok != T_NAME || !l) return 0;
	snprintf(n, sizeof(n), "%s.%s", ort, tok_text); if (suche_name(n, w)) { lies(); return 1; }
	if (!strncmp(tok_text, ort, l) && tok_text[l] == '.' && suche_name(tok_text, w)) { lies(); return 1; }
	if (!suche_name(tok_text, &v)) fehler("die Karte von %s hat kein Feld %s in felder", ort, tok_text);
	return 0;
}
static const char *eigenname(int32_t nr, int dungeon)	/* Name eines eigenen Orts oder Dungeons, sonst "" */
{
	if (!dungeon) return nr >= 1 && nr <= ort_n ? orte[nr].name : "";
	return nr >= 1 && nr <= eigener_dungeon_n ? eigene_dungeons[nr].name : "";
}
static void einmal2(int e, const char *ort, const char *was)	/* Zeile "stelle ... einmal": ein versteckter Merker sagt, dass sie schon dran war */
{
	char n[200]; if (!nimm("einmal")) return;
	nur_eigenstaendig("einmal"); snprintf(n, sizeof(n), "*%s.%s", ort, was); variable_neu(kopie(n, (int)strlen(n)), 1, 1, 1, 0); eintraege[e].einmal = eigen_n;
}
static void einmal(int e, const char *ort, int32_t feld) { char t[12]; snprintf(t, sizeof(t), "%x", (unsigned)feld); einmal2(e, ort, t); }
static void einmal_haus(int e, const char *ort, const char *name)	/* gebaeude "Alter Turm" einmal: *dorf.haus_alter_turm. Im Spielstand trennt ein Leerzeichen, darum keins im Namen */
{
	char t[120] = "haus_"; size_t n = 5;
	for (; *name && n + 3 < sizeof(t); name++) { const unsigned char c = (unsigned char)*name; if (c < 0x80 && isalnum(c)) t[n++] = (char)tolower(c); else if (c == ' ') t[n++] = '_'; else n += (size_t)sprintf(t + n, "%02x", c); }
	t[n] = 0; einmal2(e, ort, t);
}
/* Zahl der Ebenen je Dungeon, aus der Karte (daten_marken), damit x,y statt ebene,x,y nur bei einer Ebene gilt */
static struct { char ort[64]; int n; } ebenen_von[16]; static int ebenen_von_n;
void skript_ebenen(const char *ort, int n)
{
	int i; for (i = 0; i < ebenen_von_n && strcmp(ebenen_von[i].ort, ort); i++) { }
	if (i == ebenen_von_n) { if (i >= 16) return; ebenen_von_n++; snprintf(ebenen_von[i].ort, sizeof(ebenen_von[i].ort), "%s", ort); }
	ebenen_von[i].n = n;
}
static void eine_ebene(const char *ort)
{
	int i; for (i = 0; i < ebenen_von_n; i++) if (!strcmp(ebenen_von[i].ort, ort) && ebenen_von[i].n > 1)
		fehler("%s hat %d Ebenen: hier steht ebene,x,y, zum Beispiel 0,5,2", ort, ebenen_von[i].n);
}
/* Feld im Dungeon: Name aus felder, ebene,x,y oder bei nur einer Ebene x,y. blick: dahinter folgt ", blick" (eingang),
 * dann entscheidet das zweite Komma: a,b,c,blick oder a,b,blick */
static int32_t feld_lesen2(const char *ort, int32_t *blick)
{
	int32_t e, x, y; if (marke(ort, &e)) { if (blick) { brauche(","); einzahl("blick", blick); } return e; }
	einzahl("Feld", &e); brauche(","); einzahl("Feld", &x);
	if (!nimm(",")) { if (blick) fehler("eingang: hier fehlt die Blickrichtung, zum Beispiel eingang 8,9, nord"); eine_ebene(ort); y = x; x = e; e = 0; }
	else {
		einzahl("Feld", &y);
		if (blick) { if (nimm(",")) einzahl("blick", blick); else { eine_ebene(ort); *blick = y; y = x; x = e; e = 0; } }
	}
	if (e < 0 || e > 15 || x < 0 || x > 15 || y < 0 || y > 15) fehler("Feld gibt es nicht");
	return e << 12 | x << 8 | y;
}
static int32_t feld_lesen(const char *ort) { return feld_lesen2(ort, NULL); }
static void blockanfang(void) { zeilenende(); if (tok != T_EIN) fehler("hier fehlt ein eingerückter Block"); lies(); }
static void blockende(void) { if (tok == T_AUS) lies(); }
static void (*truhenteil(void))(void)
{
	int i; if (tok != T_NAME) fehler("hier fehlt der Name eines Truhenteils");
	for (i = 0; skript_truhenteile[i].name; i++) if (!strcmp(skript_truhenteile[i].name, tok_text)) { lies(); zeilenende(); return skript_truhenteile[i].f; }
	fehler("diesen Truhenteil gibt es nicht: %s", tok_text); return NULL;
}
static int32_t zahl_von_bis(const char *was, int32_t von, int32_t bis) { int32_t w; einzahl(was, &w); if (w < von || w > bis) fehler("%s: %d bis %d", was, (int)von, (int)bis); zeilenende(); return w; }
static void truhe_block(int d)
{
	struct skript_truhe t; int32_t w; const int f = feld_lesen(eigenname(d, 1)); const int k = d << 16 | f;
	memset(&t, 0, sizeof(t)); t.dungeon = d; t.feld = f; t.inhalt = -1; t.q = hier();
	blockanfang();
	while (tok != T_AUS && tok != T_ENDE) {
		if (nimm("oeffnen")) { if (tok == T_ZEILE) { t.oeffnen_skript = 1; eintrag_block(eintrag_neu(EV_truhe_oeffnen, k, 0)); } else t.oeffnen = truhenteil(); }
		else if (nimm("falle")) { if (tok == T_ZEILE) { t.falle_skript = 1; eintrag_block(eintrag_neu(EV_truhe_falle, k, 0)); } else t.falle = truhenteil(); }
		else if (nimm("beute")) { t.beute_skript = 1; eintrag_block(eintrag_neu(EV_truhe_beute, k, 0)); }
		else if (nimm("inhalt")) { if (tok != T_NAME || (t.inhalt = suche_alias(tok_text)) < 0) fehler("inhalt: hier muss der Name einer Zeile inhalt stehen"); alias_zugriff(1, 1); lies(); zeilenende(); }
		else if (nimm("schloss")) t.schloss = zahl_von_bis("schloss", -100, 255);
		else if (nimm("ap")) t.ap = zahl_von_bis("ap", 0, 30000);
		else if (nimm("geld")) { t.wurf_n = 0; t.geld = geld_lesen("geld", &t); if (!t.wurf_n && t.geld < 0 || t.geld > 1000000) fehler("geld: 0 bis 1000000 Heller"); zeilenende(); }
		else if (nimm("proviant")) t.proviant = zahl_von_bis("proviant", 0, 1000);
		else if (nimm("ohne_weg")) { t.ohne_weg = 1; zeilenende(); }
		else fehler("in einer Truhe gibt es nur öffnen, falle, beute, inhalt, schloss, ap, geld, proviant und ohne_weg");
	}
	blockende(); for (w = 0; w < truhe_alt; w++) if (truhen[w].dungeon == d && truhen[w].feld == f) { truhen[w] = t; return; }
	truhen = groesser(truhen, truhe_n, sizeof(*truhen)); truhen[truhe_n++] = t;
}
/* ---------- ressourcen.name ---------- */
static struct rdatei *rdatei_suche(const char *n) { int i; for (i = 0; i < rdatei_n; i++) if (!strcmp(rdateien[i].name, n)) return &rdateien[i]; return NULL; }
static struct rdatei *rdatei_nimm(const char *n)	/* n mit ressourcen. davor, Fehler wenn es den Namen nicht gibt */
{
	struct rdatei *const r = rdatei_suche(n + 11);
	if (!r) { const char *const b = aehnlich(n, 0); fehler("%s steht nicht in ressourcen.json%s%s", n, b ? ". Gemeint ist vielleicht " : "", b ? b : ""); }
	r->benutzt = 1; return r;
}
/* Name der Ressource nach Befehlen wie icon, karte und bilder: ordner 1 = sie muss ein Ordner sein, 0 = eine PNG-Datei */
static const struct rdatei *ressource_lesen(const char *wofuer, int ordner)
{
	struct rdatei *r;
	if (tok != T_NAME || strncmp(tok_text, "ressourcen.", 11)) fehler("%s: hier gehört ein Name aus ressourcen.json hin, zum Beispiel ressourcen.%s", wofuer, ordner ? "wand" : "bild");
	r = rdatei_nimm(tok_text);
	if (r->ordner != ordner) fehler("%s: %s ist %s, hier gehört %s hin", wofuer, r->datei, r->ordner ? "ein Ordner" : "eine Datei", ordner ? "ein Ordner mit wand_00.png ..." : "eine PNG-Datei");
	lies(); return r;
}
/* Art eines PNG nach seiner Groesse: 'a' Ortsbild 208 x 135, 'h' Portraet 32 x 32, sonst 0 */
static char png_art(const char *pfad)
{
	unsigned char k[24]; FILE *f = fopen(pfad, "rb"); size_t n = f ? fread(k, 1, sizeof(k), f) : 0; uint32_t b, h;
	if (f) fclose(f);
	if (n < 24 || memcmp(k + 1, "PNG", 3)) return 0;
	b = (uint32_t)k[16] << 24 | (uint32_t)k[17] << 16 | (uint32_t)k[18] << 8 | k[19]; h = (uint32_t)k[20] << 24 | (uint32_t)k[21] << 16 | (uint32_t)k[22] << 8 | k[23];
	return b == 208 && h == 135 ? 'a' : b == 32 && h == 32 ? 'h' : 0;
}
/* ressourcen.name als Angabe von bild oder gesicht: bekommt beim ersten Mal eine Nummer hinter denen des Spiels.
   Anderswo, etwa als Angabe einer eigenen Funktion, entscheidet die Groesse des Bildes, ob es ein Ortsbild oder ein Portraet ist */
static int ressource_wert(const char *n, int32_t *w)
{
	const struct skript_angabeart *a; const struct rdatei *r; char intern[90], art = angabe_art; int i, zahl = 0;
	if (!rdatei_suche(n + 11)) return 0;
	r = rdatei_nimm(n);
	if (r->ordner) fehler("%s ist ein Ordner, hier gehört eine PNG-Datei hin", n);
	if (!art) art = png_art(r->pfad);
	if (art != 'a' && art != 'h') fehler("%s: ein Name aus ressourcen.json steht bei bild, gesicht, icon, karte und wände im Dungeon. Anderswo nur ein Ortsbild (208 x 135) oder Porträt (32 x 32)", n);
	snprintf(intern, sizeof(intern), "%s#%c", n, art);	/* mit #: kein Name, den das Skript schreiben kann */
	for (i = 0; i < ressource_n; i++) { if (!strcmp(ressourcen[i].name, intern)) { *w = ressourcen[i].wert; name_gelesen = ressourcen[i].name; return 1; } if (ressourcen[i].art == art) zahl++; }
	for (a = skript_angabearten; a->art && a->art != art; a++) { }
	if (zahl == SKRIPT_EIGENE_BILDER) fehler("höchstens %d eigene %s", SKRIPT_EIGENE_BILDER, art == 'a' ? "Bilder" : "Porträts");
	ressourcen = groesser(ressourcen, ressource_n, sizeof(*ressourcen));
	snprintf(ressourcen[ressource_n].name, sizeof(ressourcen[0].name), "%s", intern); snprintf(ressourcen[ressource_n].pfad, sizeof(ressourcen[0].pfad), "%s", r->pfad);
	ressourcen[ressource_n].art = art; *w = ressourcen[ressource_n].wert = a->bis + 1 + zahl; name_gelesen = ressourcen[ressource_n++].name; return 1;
}
static void dungeon_block(void)
{
	int32_t d, w; struct skript_dungeon k = { 0 }; int eingang = 0; einzahl("dungeon", &d); if (d < 0 || d > 15) fehler("dungeon: 1 bis 15");	/* 0 nur in der Schicksalsklinge: Truhen unterwegs */
	if (tok == T_TEXT) lies(); else if (eigener_dungeon_n || (titel && !intern_frei)) fehler("dungeon: hier fehlt die Datei, zum Beispiel dungeon grab \"grab\"");
	blockanfang(); k.dungeon = dungeon_hier = d; k.bilder = 2; karte_hier = eigenname(d, 1);
	while (tok != T_AUS && tok != T_ENDE) {
		if (nimm("schritt")) eintrag_block(eintrag_neu(EV_dungeon_schritt, d, 0));
		else if (nimm("kampftext")) { const int e = eintrag_neu(EV_kampf_einleitung, d, 0); eintraege[e].parameter = namensliste(); eintrag_block(e); }
		else if (nimm("truhe")) truhe_block(d);
		else if (nimm("stelle")) {
			int f, e; if (d < 1) fehler("dungeon: 1 bis 15");
			f = feld_lesen(eigenname(d, 1)); e = eintrag_neu(EV_dungeon_stelle, d << 16 | f, 0); eigene_dungeons[d].stellen = 1; einmal(e, eigenname(d, 1), f); eintrag_block(e);
		} else if (nimm("ausgang")) {	/* wie eine stelle, in der nur dungeon_verlassen steht */
			int f, e; nur_eigenstaendig("ausgang"); if (d < 1) fehler("dungeon: 1 bis 15"); f = feld_lesen(eigenname(d, 1)); e = eintrag_neu(EV_dungeon_stelle, d << 16 | f, 0); eigene_dungeons[d].stellen = eigene_dungeons[d].ausgang = 1;
			eintraege[e].start = code_n; schreib(OP_ZEILE); schreib(zeile); schreib(OP_BEFEHL); schreib(suche_befehl("dungeon_verlassen")); schreib(0); schreib(OP_ZURUECK); zeilenende();
		}
		else if (nimm("eingang")) {
			const int f = feld_lesen2(eigenname(d, 1), &w); if (w < 0 || w > 3) fehler("eingang: Blick ist nord, ost, süd oder west");
			eingang = 1; k.q = hier(); k.eingang[0] = f >> 8 & 15; k.eingang[1] = f & 15; k.eingang[2] = w; k.eingang[3] = f >> 12; zeilenende();
		} else if (ist("bilder")) fehler("bilder heißt im Dungeon jetzt wände: wände stein");
		else if (nimm("waende")) {
			static const char *const art[] = { "holz", "marmor", "stein" }; int i;
			if (tok == T_ZEILE) {	/* Block: welcher Satz gerade gilt, zurueck "holz", "marmor" oder "stein"; ohne zurueck die Zeile bilder oder stein */
				if (skript_hat_genau(EV_dungeon_bilder, d)) fehler("wände steht für diesen Dungeon schon als Block da");
				eintrag_block(eintrag_neu(EV_dungeon_bilder, d, 0)); continue;
			}
			for (i = 0; i < 3 && !ist(art[i]); i++) { }
			if (i == 3) fehler("wände: holz, marmor oder stein"); k.bilder = i; lies();
			if (tok == T_NAME) {	/* eigene Wandbilder: ressourcen.name nennt einen Ordner mit wand_00.png ..., gezeichnet wie dieser Satz */
				const struct rdatei *const r = ressource_lesen("wände", 1);
				if (strlen(r->datei) > 40) fehler("wände: der Ordner %s hat einen zu langen Namen, höchstens 40 Zeichen", r->datei);
				k.wand = kopie(r->datei, (int)strlen(r->datei));
			}
			zeilenende();
		} else if (nimm("abblenden")) { k.abblenden = 1; zeilenende(); }
		else fehler("in einem Dungeon gibt es nur eingang, ausgang, wände, abblenden, schritt, stelle, truhe und kampftext, nicht %s", tok_text);
	}
	{	/* Felder der Karte mit art ausgang: wie die Zeile ausgang, wenn das Skript auf dem Feld nichts eigenes hat */
		const char *const n = eigenname(d, 1); const size_t l = strlen(n); int i, j;
		for (i = 0; l && i < konstante_n; i++) if (konstanten[i].art == 'f' && konstanten[i].wirkt == 2 && !strncmp(konstanten[i].name, n, l) && konstanten[i].name[l] == '.') {
			const int schluessel = d << 16 | (int)konstanten[i].wert; int e;
			for (j = 0; j < eintrag_n && !(eintraege[j].art == EV_dungeon_stelle && eintraege[j].schluessel == schluessel); j++) { }
			if (j < eintrag_n) continue;
			e = eintrag_neu(EV_dungeon_stelle, schluessel, 0); eigene_dungeons[d].stellen = eigene_dungeons[d].ausgang = 1;
			eintraege[e].start = code_n; schreib(OP_ZEILE); schreib(zeile); schreib(OP_BEFEHL); schreib(suche_befehl("dungeon_verlassen")); schreib(0); schreib(OP_ZURUECK);
		}
	}
	blockende(); if (eingang) { dungeons = groesser(dungeons, dungeon_n, sizeof(*dungeons)); dungeons[dungeon_n++] = k; }
}
static void variable_neu(char *name, int groesse, int anzahl, int sichern, int mit_namen)	/* sichern: 0 nein, 1 Merker, 2 Inhalt einer Truhe. mit_namen 0 = das Skript sieht sie nicht */
{
	struct skript_merker m; memset(&m, 0, sizeof(m)); m.name = name; m.p = calloc((size_t)anzahl, (size_t)groesse); m.anzahl = anzahl; m.groesse = (signed char)groesse; m.vorzeichen = groesse > 1; m.zweite = 1;
	eigen_zusatz = groesser(eigen_zusatz, eigen_n, sizeof(*eigen_zusatz)); eigen_zusatz[eigen_n].anfang = NULL; eigen_zusatz[eigen_n].bytes = groesse * anzahl; eigen_zusatz[eigen_n].sichern = sichern;
	eigene = groesser(eigene, eigen_n, sizeof(*eigene)); eigene[eigen_n++] = m;
	if (mit_namen) alias_neu(name, merker_n + eigen_n - 1);
}
static char *neuer_name(const char *wofuer)
{
	if (tok != T_NAME) fehler("%s: hier fehlt ein Name", wofuer);
	if (suche_alias(tok_text) >= 0) fehler("%s gibt es schon", tok_text);
	{ char *n = kopie(tok_text, (int)strlen(tok_text)); lies(); return n; }
}

/* Zeilen dsa_script und nutzt stehen irgendwo im Ordner und gelten fuer ihn ganz: vorher suchen */
static int wort(const char **p, const char *w) { const size_t l = strlen(w); if (strncmp(*p, w, l) || namenszeichen((unsigned char)(*p)[l])) return 0; for (*p += l; **p == ' ' || **p == '\t'; (*p)++) { } return 1; }
static int zeilenrest_leer(const char *p) { while (*p == ' ' || *p == '\t' || *p == '\r') p++; return !*p || *p == '\n' || *p == '#'; }
static void zeile_weg(void) { while (*q && *q != '\n') q++; lies(); zeilenende(); }	/* schon gelesen */
static void kopfzeilen(int n, char **namen, char **inhalte)
{
	static const char wie[] = "Schreib dsa_script 0.9"; int i, f = 0, hier;
	fassung = 0; intern_frei = 0;
	for (i = 0; i < n; i++) {
		static const char *const nur[] = { "nutzt", "abenteuer", "version", "stufe", "ergänzt", "ergaenzt", "lade", "kürzel", "kuerzel" }; int j;
		const char *p = inhalte[i]; dateien[datei_n] = namen[i]; datei_n++;	/* nur fuer die Meldung */
		if (!strncmp(p, "\xef\xbb\xbf", 3)) p += 3;
		for (zeile = 1, hier = 0; ; zeile++) {
			if (i) for (j = 0; j < 8; j++) { const char *v = p; if (wort(&v, nur[j])) fehler("%s steht nur in start.abt und gilt für alle Dateien", nur[j]); }
			if (wort(&p, "dsa_script")) {
				int h, m, l = 0, k;
				if (sscanf(p, "%d.%d%n", &h, &m, &l) < 2 || !l || h < 0 || h > 99 || m < 0 || m > 99 || !zeilenrest_leer(p + l)) fehler("Fassung nicht verstanden. %s", wie);
				if (hier++) fehler("dsa_script steht schon in einer anderen Zeile");
				if (i && f && fassung != h * 100 + m) fehler("Hier steht dsa_script %d.%d, in start.abt aber %d.%d. Alle Dateien eines Abenteuers brauchen dieselbe Fassung", h, m, fassung / 100, fassung % 100);
				fassung = h * 100 + m; for (k = 0; fassungen[k] && fassungen[k] != fassung; k++) { }
				if (!fassungen[k]) { char z[60] = ""; for (k = 0; fassungen[k]; k++) sprintf(z + strlen(z), "%s%d.%d", k ? ", " : "", fassungen[k] / 100, fassungen[k] % 100); fehler("Das Abenteuer braucht dsa_script %d.%d, dieses Spiel kann %s", h, m, z); }
				f = 1;
			} else if (wort(&p, "nutzt")) { if (!wort(&p, "intern") || !zeilenrest_leer(p)) fehler("nach nutzt gibt es nur intern"); intern_frei = 1; }
			while (*p && *p != '\n') p++;
			if (!*p++) break;
		}
		datei_n--; if (!f) break;	/* start.abt muss sie nennen */
	}
	if (!f) { zeile = 1; dateien[datei_n] = namen[0]; datei_n++; fehler("Im Abenteuer fehlt die Zeile, mit welcher Fassung es arbeitet. %s", wie); }
}

static void datei_beginnen(const char *quelltext) { if (!strncmp(quelltext, "\xef\xbb\xbf", 3)) quelltext += 3; q = quelltext; lesezeile = 1; tiefe_n = tiefen[0] = wartend = klammern = lokal_n = 0; zeilenanfang = 1; lies(); }

/* ---------- eigene Welt ---------- */
static void konstante_neu(char *n, int32_t w, const char *quelle, char art, struct skript_quelle q)
{
	struct konstante *k; konstanten = groesser(konstanten, konstante_n, sizeof(*konstanten)); k = &konstanten[konstante_n++];
	k->name = n; k->wert = w; k->quelle = quelle; k->art = art; k->benutzt = k->wirkt = 0; k->q = q;
}
/* Dateien mit mehr als zahl und nenne. Eine Datei nur mit Namen ist zum Nachschlagen da (spielressourcen.abt), dort meldet die Prüfung Unbenutztes nicht */
static const char *mehr_dateien[128]; static int mehr_n;
static void mehr_als_namen(const char *d) { int i; for (i = 0; i < mehr_n && strcmp(mehr_dateien[i], d); i++) { } if (i == mehr_n && mehr_n < 128) mehr_dateien[mehr_n++] = d; }
static int nur_namen(const char *d) { int i; for (i = 0; i < mehr_n; i++) if (!strcmp(mehr_dateien[i], d)) return 0; return 1; }
static void eigener_name(char *n, int32_t w, char art, struct skript_quelle q)
{
	int32_t alt; if (suche_name(n, &alt)) fehler("%s gibt es schon", n);
	konstante_neu(n, w, NULL, art, q);
}
static char *dateiname(const char *wofuer)
{
	const char *p = tok_text; char *n; if (tok != T_TEXT) fehler("%s: hier fehlt der Name der Datei in Anführungszeichen", wofuer);
	for (; *p; p++) if (!isalnum((unsigned char)*p) && *p != '_' && *p != '-') fehler("%s: im Dateinamen gehen nur Buchstaben ohne Umlaute, Ziffern, _ und -, ohne Endung", wofuer);
	if (p == tok_text || p - tok_text > 40) fehler("%s: der Dateiname ist leer oder zu lang", wofuer);
	n = kopie(tok_text, (int)strlen(tok_text)); lies(); return n;
}
/* vor allem anderen: die Namen, damit sie ueberall gelten, egal in welcher Datei sie stehen */
static int32_t genus3(void)	/* genus bei Gegenstand und Monster, das grammatische Geschlecht des Namens: welcher Artikel in den Saetzen des Spiels, der, die oder das */
{
	if (nimm("maennlich")) return 0; if (nimm("weiblich")) return 1; if (nimm("saechlich")) return 2;
	fehler("genus: männlich, weiblich oder sächlich, für der, die oder das in den Sätzen des Spiels"); return -1;
}
/* gegenstand name "Anzeige" mit Block: wie, gewicht, preis, genus, benutzbar.
 * kennt kuerzel.name "Anzeige" ebenso: ein Gegenstand aus einem anderen Abenteuer. Bringt ihn ein Held mit, gelten Bild und Werte von dort,
 * sonst die hier beschriebenen. benutzbar gilt immer von hier */
static void gegenstand_block(int kennt)
{
	struct skript_gegenstand g; char n[120]; int32_t w; const char *const wofuer = kennt ? "kennt" : "gegenstand"; int punkte = 0;
	memset(&g, 0, sizeof(g)); g.q = hier(); g.wie = -1; g.gewicht = g.preis = g.artikel = -1; g.fremd = kennt;
	if (gegenstand_n == SKRIPT_EIGENE_GEGENSTAENDE) fehler("höchstens %d eigene und mit kennt genannte Gegenstände", SKRIPT_EIGENE_GEGENSTAENDE);
	if (tok != T_NAME) fehler(kennt ? "kennt: hier fehlt der volle Name, zum Beispiel kennt al_anfa.feuerauge" : "gegenstand: hier fehlt ein Name");
	snprintf(n, sizeof(n), "gegenstaende.%s", tok_text); ohne_umlaute(n);
	{ const char *p; for (p = n + 13; *p; p++) if (*p == '.' && kennt && p > n + 13 && p[1]) punkte++; else if (!islower((unsigned char)*p) && !isdigit((unsigned char)*p) && *p != '_') fehler("%s: im Namen nur Kleinbuchstaben, Ziffern und _%s", wofuer, kennt ? ", dazu ein Punkt zwischen Kürzel und Name" : ""); }
	if (kennt && punkte != 1) fehler("kennt: hier gehört der volle Name hin, Kürzel des Abenteuers und Name, zum Beispiel kennt al_anfa.feuerauge");
	if (kennt) g.voll = kopie(n + 13, (int)strlen(n + 13));
	if (suche_name(n, &w)) fehler("%s gibt es schon%s", n, w < SKRIPT_GEGENSTAND_ERSTER ? " im Spiel, bitte einen anderen Namen" : "");
	g.name = kopie(n, (int)strlen(n)); lies();
	g.titel = zeigname(wofuer, 25, ", sonst passt er nicht in die Listen des Spiels"); lies(); zeilenende();
	if (tok == T_EIN) {
		lies();
		while (tok != T_AUS && tok != T_ENDE) {
			if (nimm("wie")) { char z[200]; name_gelesen = NULL; einzahl("wie", &w); if (!art_passt("wie", 'g', w, name_gelesen, z, sizeof(z)) || w >= SKRIPT_GEGENSTAND_ERSTER) fehler("wie: hier gehört ein Gegenstand des Spiels hin, zum Beispiel gegenstände.seil"); if (w < 1) fehler("wie: hier fehlt ein Gegenstand"); g.wie = w; }
			else if (nimm("gewicht")) { einzahl("gewicht", &w); if (w < 0 || w > 32767) fehler("gewicht: 0 bis 32767 Unzen"); g.gewicht = w; }
			else if (nimm("preis")) { w = geld_lesen("preis", NULL); if (w < 0 || w > 3276700) fehler("preis: in Hellern, 0 bis 3276700"); g.preis = w; }
			else if (nimm("genus")) g.artikel = genus3();
			else if (nimm("benutzbar")) g.benutzbar = 1;
			else if (nimm("icon")) {	/* Bild des Gegenstands, 16 x 16: icon ressourcen.name */
				const struct rdatei *const r = ressource_lesen("icon", 0); if (kennt) fehler("icon: bei kennt gilt das Bild aus dem anderen Abenteuer");
				daten_icon(g.name + 13, r->datei, r->pfad, zeile);
			}
			else fehler("in %s gibt es nur wie, gewicht, preis, genus, benutzbar und icon, nicht %s", kennt ? "kennt" : "einem Gegenstand", tok_text);
			zeilenende();
		}
		blockende();
	}
	if (g.wie < 0) { zeile = g.q.zeile; fehler("%s: es fehlt die Zeile wie, zum Beispiel wie gegenstände.seil. Von ihm kommen Bild und Art", g.name); }
	gegenstaende[gegenstand_n] = g; if (!kennt) eigener_name(g.name, SKRIPT_GEGENSTAND_ERSTER + gegenstand_n, 'g', g.q); gegenstand_n++;	/* kennt: in volle_namen(), dort ist das Kuerzel bekannt */
}
/* begleiter name "Anzeige" mit Block: wie vorlagen.*, gesicht, geschlecht, stufe, le, ae, mu bis kk */
static void begleiter_block(void)
{
	static const char *const vorlagen[6] = { "vorlagen.jaegerin", "vorlagen.streunerin", "vorlagen.magier", "vorlagen.kriegerin", "vorlagen.thorwaler", "vorlagen.streuner" };	/* ARCHIVE_FILE_NPCS + 0 bis 5 */
	static const char *const eig[7] = { "mu", "kl", "ch", "ff", "ge", "in", "kk" };
	struct skript_begleiter b; char n[120]; int32_t w; int i;
	memset(&b, 0, sizeof(b)); b.q = hier(); b.vorlage = b.gesicht = b.geschlecht = b.stufe = b.le = b.ae = -1; for (i = 0; i < 7; i++) b.eigenschaft[i] = -1;
	if (begleiter_n == SKRIPT_EIGENE_BEGLEITER) fehler("höchstens %d eigene Begleiter", SKRIPT_EIGENE_BEGLEITER);
	if (tok != T_NAME) fehler("begleiter: hier fehlt ein Name");
	snprintf(n, sizeof(n), "begleiter.%s", tok_text); ohne_umlaute(n);
	{ const char *p; for (p = n + 10; *p; p++) if (!islower((unsigned char)*p) && !isdigit((unsigned char)*p) && *p != '_') fehler("begleiter: im Namen nur Kleinbuchstaben, Ziffern und _"); }
	if (suche_name(n, &w)) fehler("%s gibt es schon", n);
	b.name = kopie(n, (int)strlen(n)); lies();
	b.titel = zeigname("begleiter", 15, ""); lies(); zeilenende();
	if (tok == T_EIN) {
		lies();
		while (tok != T_AUS && tok != T_ENDE) {
			if (nimm("wie")) {
				char v[80]; snprintf(v, sizeof(v), "%s", tok_text); ohne_umlaute(v);
				for (i = 0; i < 6 && (tok != T_NAME || strcmp(v, vorlagen[i])); i++) { }
				if (i == 6) fehler("wie: eine der Vorlagen vorlagen.jägerin, vorlagen.streunerin, vorlagen.magier, vorlagen.kriegerin, vorlagen.thorwaler, vorlagen.streuner");
				b.vorlage = i; lies();
			}
			else if (nimm("gesicht")) { char z[200]; name_gelesen = NULL; angabe_art = 'h'; einzahl("gesicht", &w); angabe_art = 0; if (!art_passt("gesicht", 'h', w, name_gelesen, z, sizeof(z))) fehler("%s", z); b.gesicht = w; }
			else if (nimm("geschlecht")) { if (nimm("maennlich")) b.geschlecht = 0; else if (nimm("weiblich")) b.geschlecht = 1; else fehler("geschlecht: männlich oder weiblich"); }
			else if (nimm("stufe")) { einzahl("stufe", &w); if (w < 1 || w > 20) fehler("stufe: 1 bis 20"); b.stufe = w; }
			else if (nimm("le")) { einzahl("le", &w); if (w < 1 || w > 200) fehler("le: 1 bis 200"); b.le = w; }
			else if (nimm("ae")) { einzahl("ae", &w); if (w < 0 || w > 200) fehler("ae: 0 bis 200"); b.ae = w; }
			else {
				for (i = 0; i < 7 && !ist(eig[i]); i++) { }
				if (i == 7) fehler("in einem Begleiter gibt es nur wie, gesicht, geschlecht, stufe, le, ae und mu, kl, ch, ff, ge, in, kk, nicht %s", tok_text);
				lies(); einzahl(eig[i], &w); if (w < 1 || w > 30) fehler("%s: 1 bis 30", eig[i]); b.eigenschaft[i] = w;
			}
			zeilenende();
		}
		blockende();
	}
	if (b.vorlage < 0 || b.gesicht < 0) { zeile = b.q.zeile; fehler("%s: es fehlt die Zeile %s", b.name, b.vorlage < 0 ? "wie, zum Beispiel wie vorlagen.kriegerin. Von ihr kommen Werte, Talente und Ausrüstung" : "gesicht, zum Beispiel gesicht gesichter.zwerg"); }
	begleiter[begleiter_n] = b; eigener_name(b.name, begleiter_n + 1, 'b', b.q); begleiter_n++;
}
/* Wuerfel wie im Spiel: 3W6+4, 2W20, 15. Ergebnis die Vorlage n << 12 | art << 8 | fest (dice_template(), seg007.c) */
static int32_t wuerfelvorlage(const char *wofuer, int bis)
{
	int32_t n = 0, art = 0, fest = 0;
	if (tok == T_WUERFEL) {
		n = tok_zahl; if (n < 1 || n > 15) fehler("%s: 1 bis 15 Würfel", wofuer);
		art = tok_zahl2 == 6 ? 1 : tok_zahl2 == 20 ? 2 : tok_zahl2 == 3 ? 3 : tok_zahl2 == 4 ? 0 : -1;
		if (art < 0) fehler("%s: das Spiel kennt nur W3, W4, W6 und W20", wofuer);
		lies();
		if (ist("+") || ist("-")) { const int minus = ist("-"); lies(); if (tok != T_ZAHL) fehler("%s: nach + oder - eine Zahl", wofuer); fest = minus ? -tok_zahl : tok_zahl; lies(); }
	} else if (tok == T_ZAHL) { fest = tok_zahl; lies(); }
	else fehler("%s: eine Zahl oder Würfel wie 3W6+4", wofuer);
	if (fest < -128 || fest > bis) fehler("%s: der feste Teil geht bis %d", wofuer, bis);
	return n << 12 | art << 8 | (fest & 0xff);
}
/* monster name "Anzeige" mit Block: wie, le, ae, mr, at, pa, rs, tp, ap, bp, genus, beute */
static void monster_block(void)
{
	struct skript_monster m; char n[120]; int32_t w;
	memset(&m, 0, sizeof(m)); m.q = hier(); m.wie = m.le = m.ae = m.mr = m.at = m.pa = m.rs = m.tp = m.ap = m.bp = m.artikel = -1;
	if (monster_n == SKRIPT_EIGENE_MONSTER) fehler("höchstens %d eigene Monster", SKRIPT_EIGENE_MONSTER);
	if (tok != T_NAME) fehler("monster: hier fehlt ein Name");
	snprintf(n, sizeof(n), "monster.%s", tok_text); ohne_umlaute(n);
	{ const char *p; for (p = n + 8; *p; p++) if (!islower((unsigned char)*p) && !isdigit((unsigned char)*p) && *p != '_') fehler("monster: im Namen nur Kleinbuchstaben, Ziffern und _"); }
	if (suche_name(n, &w)) fehler("%s gibt es schon%s", n, w < SKRIPT_MONSTER_ERSTER ? " im Spiel, bitte einen anderen Namen" : "");
	m.name = kopie(n, (int)strlen(n)); lies();
	m.titel = zeigname("monster", 20, ""); lies(); zeilenende();
	if (tok == T_EIN) {
		lies();
		while (tok != T_AUS && tok != T_ENDE) {
			if (nimm("wie")) { name_gelesen = NULL; einzahl("wie", &w); if (!name_gelesen || strncmp(name_gelesen, "monster.", 8) || w < 1 || w >= SKRIPT_MONSTER_ERSTER) fehler("wie: hier gehört ein Monster des Spiels hin, zum Beispiel monster.oger"); m.wie = w; }
			else if (nimm("le")) m.le = wuerfelvorlage("le", 255);
			else if (nimm("ae")) m.ae = wuerfelvorlage("ae", 127);
			else if (nimm("mr")) m.mr = wuerfelvorlage("mr", 127);
			else if (nimm("tp")) m.tp = wuerfelvorlage("tp", 127);
			else if (nimm("at")) { einzahl("at", &w); if (w < 0 || w > 30) fehler("at: 0 bis 30"); m.at = w; }
			else if (nimm("pa")) { einzahl("pa", &w); if (w < 0 || w > 30) fehler("pa: 0 bis 30"); m.pa = w; }
			else if (nimm("rs")) { einzahl("rs", &w); if (w < 0 || w > 20) fehler("rs: 0 bis 20"); m.rs = w; }
			else if (nimm("ap")) { einzahl("ap", &w); if (w < 0 || w > 127) fehler("ap: 0 bis 127"); m.ap = w; }
			else if (nimm("bp")) { einzahl("bp", &w); if (w < 1 || w > 20) fehler("bp: 1 bis 20"); m.bp = w; }
			else if (nimm("genus")) m.artikel = genus3();
			else if (nimm("beute")) do {	/* liegt nach jedem gewonnenen Kampf bereit, in dem das Monster mitkaempft */
				char z[200]; name_gelesen = NULL; einzahl("beute", &w);
				if (w < 1 || !art_passt("beute", 'g', w, name_gelesen, z, sizeof(z))) fehler("beute: hier gehört ein Gegenstand hin, zum Beispiel gegenstände.amulett_einfach");
				if (m.beute_n == SKRIPT_MONSTER_BEUTE) fehler("beute: höchstens %d Gegenstände je Monster", SKRIPT_MONSTER_BEUTE);
				m.beute[m.beute_n++] = w;
			} while (nimm(","));
			else fehler("in einem Monster gibt es nur wie, le, ae, mr, at, pa, rs, tp, ap, bp, genus und beute, nicht %s", tok_text);
			zeilenende();
		}
		blockende();
	}
	if (m.wie < 0) { zeile = m.q.zeile; fehler("%s: es fehlt die Zeile wie, zum Beispiel wie monster.oger. Von ihm kommen Bild, Angriffe und Zauber", m.name); }
	monster[monster_n] = m; eigener_name(m.name, SKRIPT_MONSTER_ERSTER + monster_n, 'M', m.q); monster_n++;
}
static void weltnamen(void)
{
	int tiefe = 0, im_ort = 0, vorher = T_ZEILE;
	while (tok != T_ENDE) {
		const int kreuzung = ist("kreuzung"), anfang = vorher == T_ZEILE || vorher == T_AUS || vorher == T_EIN;	/* Blöcke beginnen am Zeilenanfang, sonst ist es ein Name wie (monster) */
		vorher = tok;
		if (tok == T_EIN) tiefe++; else if (tok == T_AUS && !--tiefe) im_ort = 0;
		if (tiefe == 1 && im_ort && nimm("plan")) { if (tok == T_TEXT) marken_lesen(orte[ort_n].name, tok_text); continue; }
		if (tiefe || tok != T_NAME) { lies(); continue; }
		if (ist("dsa_script") || ist("nutzt")) { zeile_weg(); continue; }
		if (nimm("ort") || nimm("kreuzung")) {
			struct skript_ort o; int32_t w; memset(&o, 0, sizeof(o)); o.kreuzung = kreuzung; o.q = hier();
			if (ort_n == 52) fehler("höchstens 52 Orte und Kreuzungen");
			o.name = neuer_name("ort"); o.titel = zeigname(o.name, 0, ""); lies();
			brauche(","); einzahl("x", &w); o.x = w; brauche(","); einzahl("y", &w); o.y = w;
			if (o.x < 0 || o.x > 318 || o.y < 0 || o.y > 198) fehler("%s liegt nicht auf der Karte (0 bis 318, 0 bis 198)", o.name);
			orte[++ort_n] = o; eigener_name(o.name, ort_n, 0, hier()); im_ort = !kreuzung;
		} else if (anfang && nimm("gegenstand")) {
			gegenstand_block(0); vorher = T_ZEILE;
		} else if (anfang && ist("kennt")) {
			nimm("kennt"); gegenstand_block(1); vorher = T_ZEILE;
		} else if (anfang && nimm("kuerzel")) {
			const char *p;
			if (kuerzel_gesetzt++) fehler("kürzel steht schon im Abenteuer");
			if (tok != T_NAME) fehler("kürzel: hier fehlt ein Name, zum Beispiel kürzel al_anfa");
			for (p = tok_text; *p; p++) if (!islower((unsigned char)*p) && !isdigit((unsigned char)*p) && *p != '_') fehler("kürzel: nur Kleinbuchstaben ohne Umlaute, Ziffern und _");
			if (strlen(tok_text) > 30) fehler("kürzel: höchstens 30 Zeichen");
			strcpy(kuerzel, tok_text); lies(); zeilenende(); vorher = T_ZEILE;
		} else if (anfang && nimm("begleiter")) {
			begleiter_block(); vorher = T_ZEILE;
		} else if (anfang && nimm("monster")) {
			monster_block(); vorher = T_ZEILE;
		} else if (nimm("weg")) {
			if (landweg_n == 59) fehler("höchstens 59 Wege");
			memset(&landwege[++landweg_n], 0, sizeof(landwege[0])); landwege[landweg_n].q = hier(); landwege[landweg_n].name = neuer_name("weg"); eigener_name(landwege[landweg_n].name, landweg_n, 0, hier());
		} else if (nimm("dungeon")) {
			char *n; if (tok != T_NAME) { lies(); continue; }
			n = kopie(tok_text, (int)strlen(tok_text)); lies(); if (tok != T_TEXT) continue;	/* vorhandener Name */
			if (eigener_dungeon_n == 15) fehler("höchstens 15 Dungeons");
			eigene_dungeons[++eigener_dungeon_n].datei = dateiname(n); eigene_dungeons[eigener_dungeon_n].name = n; eigener_name(n, eigener_dungeon_n, 0, hier()); im_ort = 0; marken_lesen(n, eigene_dungeons[eigener_dungeon_n].datei); kampfnamen_lesen(eigene_dungeons[eigener_dungeon_n].datei);
		} else lies();
	}
}
static void nur_eigenstaendig(const char *was) { if (!titel) fehler("%s gibt es nur in eigenständigen Abenteuern, siehe abenteuer \"Titel\"", was); }
static int stadtfeld(int32_t ort)	/* Marke oder x, y. Ergebnis x << 8 | y */
{
	int32_t x, y; if (marke(eigenname(ort, 0), &x)) return x;
	einzahl("x", &x); brauche(","); einzahl("y", &y); if (x < 0 || x > 31 || y < 0 || y > 15) fehler("dieses Feld gibt es nicht"); return x << 8 | y;
}
static void ort_block(int kreuzung)
{
	int32_t nr; struct skript_ort *o;
	einzahl("ort", &nr); o = &orte[nr]; if (!kreuzung) karte_hier = eigenname(nr, 0);
	nur_eigenstaendig(kreuzung ? "kreuzung" : "ort");
	while (tok != T_ZEILE && tok != T_ENDE) lies();
	if (tok == T_ZEILE) lies();
	if (tok == T_EIN) {
		lies();
		while (tok != T_AUS && tok != T_ENDE) {
			if (!kreuzung && nimm("plan")) {
				int32_t w; if (tok == T_TEXT) o->datei = dateiname("plan"); else { einzahl("plan", &w); if (w < 1 || w > 52) fehler("plan: diesen Ort gibt es im Original nicht"); o->plan = w; } zeilenende();
			} else if (!kreuzung && nimm("stelle")) {
				const int f = stadtfeld(nr), e = eintrag_neu(EV_ort_stelle, nr << 16 | f, 0); einmal(e, o->name, f); eintrag_block(e);
			} else if (!kreuzung && nimm("gebaeude")) {	/* genannt mit dem Namen aus dem Stadtplan */
				int i; const char *t; struct skript_gebaeude *g; t = zeigname("gebäude", 0, "");
				for (i = 0; i < gebaeude_n; i++) if (gebaeude[i].ort == nr && !strcmp(gebaeude[i].name, t)) fehler("dieses Gebäude steht schon in Zeile %d", gebaeude[i].q.zeile);
				if (gebaeude_n == 255) fehler("höchstens 255 Gebäude"); g = &gebaeude[gebaeude_n++]; g->ort = nr; g->name = t; g->q = hier(); lies(); { const int e = eintrag_neu(EV_gebaeude, gebaeude_n - 1, 0); einmal_haus(e, o->name, t); eintrag_block(e); }
			} else if (!kreuzung && ist("bilder")) fehler("bilder heißt im Ort jetzt häuser");
			else if (!kreuzung && nimm("haeuser")) {	/* welcher Bildersatz gerade gilt: zurueck "ordner", "" = die des Spiels, ohne zurueck der aus dem Stadtplan */
				if (skript_hat_genau(EV_ort_bilder, nr)) fehler("häuser steht für diesen Ort schon da"); eintrag_block(eintrag_neu(EV_ort_bilder, nr, 0));
			} else if (kreuzung && nimm("ankunft")) eintrag_block(eintrag_neu(EV_kreuzung_ankunft, nr, 0));
			else if (nimm("ohne_weg")) { o->ohne_weg = 1; zeilenende(); }
			else fehler(kreuzung ? "in einer Kreuzung gibt es nur ankunft und ohne_weg, nicht %s" : "in einem Ort gibt es nur plan, stelle, gebäude, häuser und ohne_weg, nicht %s", tok_text);
		}
		blockende();
	}
	if (!kreuzung && !o->datei && !o->plan) fehler("der Ort %s braucht einen Stadtplan: plan \"datei\"", o->name);
}
static void ortsangabe(const char *wofuer, int *ort, int *platz)
{
	int32_t w; einzahl(wofuer, &w); if (!skript_ort(w)) fehler("%s: das ist kein eigener Ort", wofuer); *ort = w; *platz = 1;
	if (tok == T_ZAHL) { einzahl(wofuer, &w); if (w < 1 || w > 99) fehler("%s: Nummer des Wegweisers", wofuer); if (orte[*ort].kreuzung) fehler("%s: eine Kreuzung hat keine Nummern", wofuer); *platz = w; }
}
/* Gelände eines Wegs: Mittelwerte der Wege des Originals mit derselben Landschaft (g_trv_route_landscape_type_table, seg117.c,
 * Werte aus g_land_routes). Tempo in Zehnteln, Überfälle in Prozent am Tag (das Spiel nimmt ein Drittel seines Werts) */
static const struct { const char *name; int tempo, begegnungen, ueberfaelle; } gelaende_arten[] = {
	{ "strasse", 0, 15, 2 }, { "wald", 0, 20, 5 }, { "huegel", -1, 25, 6 }, { "gebirge", -2, 40, 17 }, { "wildnis", -3, 45, 6 },
};
static void weg_block(void)
{
	int32_t nr, w; struct skript_landweg *l; int n = 0, gesetzt = 0; int16_t p[2 * 64];
	einzahl("weg", &nr); l = &landwege[nr];
	nur_eigenstaendig("weg"); blockanfang();
	while (tok != T_AUS && tok != T_ENDE) {
		if (nimm("von")) { ortsangabe("von", &l->von, &l->von_platz); brauche("nach"); ortsangabe("nach", &l->nach, &l->nach_platz); if (l->von == l->nach) fehler("ein Weg verbindet zwei verschiedene Orte"); zeilenende(); }
		else if (nimm("laenge")) { einzahl("länge", &w); if (w < 1 || w > 255) fehler("länge: 1 bis 255 Meilen"); l->laenge = w; zeilenende(); }
		else if (nimm("tempo")) { einzahl("tempo", &w); if (w < -50 || w > 100) fehler("tempo: -50 bis 100 Prozent"); l->tempo = w / 10; gesetzt |= 1; zeilenende(); }
		else if (nimm("begegnungen")) { einzahl("begegnungen", &w); if (w < 0 || w > 100) fehler("begegnungen: 0 bis 100 Prozent am Tag"); l->begegnungen = w; gesetzt |= 2; zeilenende(); }
		else if (nimm("ueberfaelle")) { einzahl("überfälle", &w); if (w < 0 || w > 85) fehler("überfälle: 0 bis 85 Prozent am Tag"); l->ueberfaelle = w; gesetzt |= 4; zeilenende(); }
		else if (nimm("gelaende")) {
			int i; if (l->gelaende) fehler("gelände steht für diesen Weg schon da");
			for (i = 0; i < (int)(sizeof(gelaende_arten) / sizeof(gelaende_arten[0])); i++) if (nimm(gelaende_arten[i].name)) break;
			if (i == (int)(sizeof(gelaende_arten) / sizeof(gelaende_arten[0]))) fehler("gelände: straße, wald, hügel, gebirge oder wildnis");
			l->gelaende = i + 1; zeilenende();
		}
		else if (nimm("ueber")) {
			do { if (n == 64) fehler("über: höchstens 64 Punkte"); einzahl("x", &w); if (w < 0 || w > 319) fehler("über: x liegt nicht auf der Karte"); p[2 * n] = (int16_t)w; brauche(","); einzahl("y", &w); if (w < 0 || w > 199) fehler("über: y liegt nicht auf der Karte"); p[2 * n++ + 1] = (int16_t)w; } while (nimm(","));
			zeilenende();
		} else if (nimm("stelle")) {
			int i, k = 0; einzahl("stelle", &w); if (!l->laenge) fehler("länge muss vor stelle stehen"); if (w < 1 || w >= l->laenge) fehler("stelle: 1 bis %d Meilen", l->laenge - 1);
			for (i = 0; i < stelle_n; i++) k += stellen[i].weg == nr; if (k == 15) fehler("höchstens 15 Stellen an einem Weg"); if (stelle_n == 150) fehler("höchstens 150 Stellen an allen Wegen");
			stellen[stelle_n].weg = nr; stellen[stelle_n++].meile = w; k = eintrag_neu(EV_weg_stelle, stelle_n, 0); einmal(k, l->name, w); eintrag_block(k);
		} else fehler("in einem Weg gibt es nur von ... nach, länge, über, gelände, tempo, begegnungen, überfälle und stelle, nicht %s", tok_text);
	}
	if (l->gelaende) {	/* eigene Zeilen gehen vor */
		const int g = l->gelaende - 1;
		if (!(gesetzt & 1)) l->tempo = gelaende_arten[g].tempo;
		if (!(gesetzt & 2)) l->begegnungen = gelaende_arten[g].begegnungen;
		if (!(gesetzt & 4)) l->ueberfaelle = gelaende_arten[g].ueberfaelle;
	}
	if (!l->von || !l->laenge) fehler("der Weg %s braucht von ... nach und länge", l->name);
	l->punkte = n; if (n) l->punkt = memcpy(malloc((size_t)n * 4), p, (size_t)n * 4); blockende();
}

/* erster Durchgang: Vereinbarungen und Namen der Funktionen, damit die Reihenfolge der Dateien egal ist */
static void vereinbarungen(void)
{
	char name[64];
	while (tok != T_ENDE) {
		if (!ist("zahl") && !ist("nenne")) mehr_als_namen(hier().datei);
		if (ist("dsa_script") || ist("nutzt")) zeile_weg();
		else if (nimm("merker")) {
			char *n = neuer_name("merker"); int m; int32_t w = 1; int i = 0;
			if (nimm("[")) { einzahl(n, &w); brauche("]"); if (w < 1 || w > 128) fehler("merker: zwischen 1 und 128 Plätzen"); i = -1; }
			if (!ist("=") || i < 0) {	/* eigener Merker, steht im Spielstand */
				variable_neu(n, 4, w, 1, 1); i = 0;
				if (nimm("=")) { const int ab = nutzung_n; do { if (i >= w) fehler("%s: zu viele Werte", n); einzahl(n, (int32_t *)eigene[eigen_n - 1].p + i++); } while (nimm(",")); nutzung_n = ab; }	/* Anfangswert: legt nur ab */
				zeilenende(); continue;
			}
			lies();
			if (tok == T_TEXT) { variable_neu(n, 4, 1, 1, 1); text_im_skript(0); { const int t = fester_text(tok_text); *(int32_t *)eigene[eigen_n - 1].p = dauertext(skript_text_roh(t)); } lies(); zeilenende(); continue; }
			if (tok == T_ZAHL || ist("-")) { int32_t v; einzahl(n, &v); variable_neu(n, 4, 1, 1, 1); *(int32_t *)eigene[eigen_n - 1].p = v; zeilenende(); continue; }
			if (tok != T_NAME || (m = streu_suche(tok_text, 0, 0)) < 0) unbekannt(tok_text);
			alias_neu(n, m); lies(); zeilenende();
		} else if (nimm("zahl")) {
			const struct skript_quelle q = hier(); int32_t w; char *n = neuer_name("zahl"); brauche("="); name_gelesen = NULL; einzahl(n, &w);
			if (name_gelesen) fehler("zahl %s: %s ist ein Name des Spiels, dafür gibt es nenne %s = %s", n, name_gelesen, n, name_gelesen);
			konstante_neu(n, w, NULL, 'z', q); zeilenende();
		} else if (nimm("nenne")) {	/* eigener Name für ein Ding des Spiels: nenne mein_oger = monster.oger */
			const struct skript_quelle q = hier(); int32_t w; char *n = neuer_name("nenne"); brauche("="); name_gelesen = NULL;
			if (tok != T_NAME) fehler("nenne %s: hier gehört ein Name des Spiels hin, zum Beispiel monster.oger. Für Zahlen gibt es zahl", n);
			{ const int ab = nutzung_n; einzahl(n, &w); nutzung_n = ab; }	/* nenne gibt nur einen Namen, gezählt wird, wo er wirkt */
			if (!name_gelesen) fehler("nenne %s: hier gehört ein Name des Spiels hin, zum Beispiel monster.oger. Für Zahlen gibt es zahl", n);
			konstante_neu(n, w, name_gelesen, 'n', q); zeilenende();
		} else if (nimm("variable")) {
			char *n = neuer_name("variable"); int32_t w = 1; int i = 0;
			if (nimm("[")) { einzahl(n, &w); brauche("]"); if (w < 1 || w > 4096) fehler("variable: zwischen 1 und 4096 Plätzen"); }
			variable_neu(n, 4, w, 0, 1);
			if (nimm("=")) do { if (i >= w) fehler("%s: zu viele Werte", n); einzahl(n, (int32_t *)eigene[eigen_n - 1].p + i++); } while (nimm(","));
			zeilenende();
		} else if (nimm("inhalt")) {	/* Gegenstaende einer eigenen Truhe */
			/* zwei Bytes je Gegenstand, Ende 0xffff: so passen auch eigene hinein. Die Truhen der Schicksalsklinge bleiben bei einem Byte (seg092.c) */
			char *n = neuer_name("inhalt"); static uint16_t b[SKRIPT_INHALT + 1]; int32_t w; int i = 0; brauche("=");
			do { if (i >= SKRIPT_INHALT) fehler("%s: höchstens %d Gegenstände", n, SKRIPT_INHALT); { char z[200]; name_gelesen = NULL; einzahl(n, &w); if (w < 1) fehler("%s: hier fehlt ein Gegenstand", n); if (!art_passt("inhalt", 'g', w, name_gelesen, z, sizeof(z))) fehler("%s", z); } b[i++] = (uint16_t)w; } while (nimm(","));
			b[i++] = 0xffff; variable_neu(n, 2, i, 2, 1); memcpy(eigene[eigen_n - 1].p, b, sizeof(b[0]) * (size_t)i); zeilenende();
		} else if (nimm("beginn")) {	/* Stadt, Ortsart, Nummer, x, y, x und y davor, Blick, Stunde, Wochentag, Tag, Monat, Jahr */
			/* Ort, Feld, Blick [, Stunde, Wochentag, Tag, Monat, Jahr]. Alle 13 Werte nur mit nutzt intern */
			static const struct { const char *was; int32_t von, bis, sonst; } teil[5] = { { "Stunde", 0, 23, 8 }, { "Wochentag", 0, 6, 4 }, { "Tag", 1, 30, 1 }, { "Monat", 1, 12, 1 }, { "Jahr", 0, 99, 15 } }; int32_t w[13]; int i, n = 0; beginn_q = hier();
			einzahl("beginn", &w[n++]); brauche(",");
			if (marke(eigenname(w[0], 0), &w[1])) { w[2] = w[1] & 255; w[1] >>= 8; n = 3; } else { einzahl("x", &w[n++]); brauche(","); einzahl("y", &w[n++]); }
			brauche(","); einzahl("Blick", &w[n++]); while (n < 13 && nimm(",")) einzahl("beginn", &w[n++]);
			if (n == 13 && intern_frei) memcpy(beginn, w, sizeof(beginn));
			else {
				if (n != 4 && n != 9) fehler("beginn: Ort, x, y, Blick, dahinter wer will Stunde, Wochentag, Tag, Monat, Jahr");
				if (w[3] < 0 || w[3] > 3) fehler("beginn: der Blick ist nord, ost, süd oder west");
				memset(beginn, 0, sizeof(beginn)); beginn[0] = w[0]; beginn[3] = beginn[5] = w[1]; beginn[4] = beginn[6] = w[2]; beginn[7] = w[3];
				for (i = 0; i < 5; i++) { beginn[8 + i] = n == 9 ? w[4 + i] : teil[i].sonst; if (beginn[8 + i] < teil[i].von || beginn[8 + i] > teil[i].bis) fehler("beginn: %s %d bis %d", teil[i].was, (int)teil[i].von, (int)teil[i].bis); }
			}
			beginn_da = 1; zeilenende();
		} else if (ist("wegweiser") || ist("hafen")) {	/* Ort, Nummer im Ort, Wege (ohne: die Liste der Spieldatei) */
			struct skript_weg g; uint8_t b[32]; int32_t w; int i = 0; g.hafen = ist("hafen"); g.wege = NULL; lies();
			einzahl("Ort", &w); g.ort = (signed char)w; brauche(","); einzahl("Nummer", &w); g.platz = (signed char)w;
			while (nimm(",")) { if (i >= 31) fehler("zu viele Wege"); einzahl("Weg", &w); b[i++] = (uint8_t)w; }
			if (i) { b[i++] = 0xff; g.wege = memcpy(malloc((size_t)i), b, (size_t)i); }
			zeilenende(); wege = groesser(wege, weg_n, sizeof(*wege)); wege[weg_n++] = g;
		} else if (nimm("lade")) { dateiname("lade"); zeilenende();
		} else if (nimm("ergaenzt")) { if (tok != T_TEXT) fehler("ergänzt: hier fehlt der Name des Abenteuers in Anführungszeichen"); lies(); zeilenende();
		} else if (nimm("bei")) { while (tok != T_ZEILE && tok != T_ENDE) lies();
		} else if (nimm("karte")) {	/* eigene Landkarte: karte ressourcen.name */
			const struct rdatei *r;
			r = ressource_lesen("karte", 0); ressourcen_karte(r->pfad); zeilenende();
		} else if (nimm("abenteuer")) {
			if (tok != T_TEXT) fehler("abenteuer: hier fehlt der Titel in Anführungszeichen, ohne namen.: Startseite und Werkzeuge lesen ihn aus start.abt");
			if (titel) fehler("abenteuer gibt es schon"); { const int t = fester_text(tok_text); titel = texte[t - SKRIPT_TEXT]; } lies(); zeilenende();
		} else if (nimm("stufe")) {
			int32_t v; nur_eigenstaendig("stufe"); if (stufe_da++) fehler("stufe steht schon im Abenteuer"); einzahl("stufe", &v); if (v < 1 || v > 20) fehler("stufe: 1 bis 20"); stufe = v; zeilenende(); continue;
		} else if (nimm("version")) {
			int32_t v; nur_eigenstaendig("version"); if (version_da++) fehler("version steht schon im Abenteuer"); einzahl("version", &v); if (v < 1 || v > 9999) fehler("version: 1 bis 9999"); version = v; zeilenende(); continue;
		} else if (nimm("funktion")) {
			int n; if (tok != T_NAME) fehler("funktion: hier fehlt ein Name");
			strcpy(name, tok_text); if (suche_befehl(name) >= 0 || suche_funktion(name) >= 0) fehler("%s gibt es schon", name);
			lies(); if (!ist("(")) fehler("funktion %s braucht Klammern, auch ohne Angaben: funktion %s()", name, name); n = namensliste(); lokal_n = 0;
			funktionen = groesser(funktionen, funktion_n, sizeof(*funktionen)); funktionen[funktion_n].name = kopie(name, (int)strlen(name)); funktionen[funktion_n].parameter = n; funktionen[funktion_n].benutzt = 0;
			funktionen[funktion_n].eintrag = eintrag_neu(EV_FUNKTION, funktion_n, 1); eintraege[eintrag_n - 1].parameter = n; funktion_n++;
		} else if (tok == T_EIN) { int t = 0; do { if (tok == T_EIN) t++; if (tok == T_AUS) t--; lies(); } while (t && tok != T_ENDE); } else lies();
	}
}
static void ereignisse(void)
{
	while (tok != T_ENDE) {
		if (nimm("ort")) { dungeon_hier = -1; ort_block(0); dungeon_hier = 0; karte_hier = ""; continue; }
		if (nimm("kreuzung")) { dungeon_hier = -1; ort_block(1); dungeon_hier = 0; continue; }
		if (nimm("weg")) { dungeon_hier = -1; weg_block(); dungeon_hier = 0; continue; }
		if ((ist("wegweiser") || ist("hafen")) && titel && !intern_frei) fehler("%s gehört zum Inneren des Spiels. Eigene Wege entstehen mit ort und weg", tok_text);
		if (ist("dsa_script") || ist("nutzt")) zeile_weg();
		else if (nimm("gegenstand") || nimm("kennt") || nimm("monster") || (ist("begleiter") && (nur_eigenstaendig("begleiter"), nimm("begleiter")))) { while (tok != T_ZEILE && tok != T_ENDE) lies(); zeilenende(); if (tok == T_EIN) { int t = 0; do { if (tok == T_EIN) t++; if (tok == T_AUS) t--; lies(); } while (t && tok != T_ENDE); } }
		else if (ist("beginn") || ist("wegweiser") || ist("hafen") || ist("lade") || ist("ergaenzt") || ist("abenteuer") || ist("version") || ist("stufe") || ist("kuerzel") || ist("karte") || ist("merker") || ist("zahl") || ist("nenne") || ist("variable") || ist("inhalt")) { while (tok != T_ZEILE && tok != T_ENDE) lies(); zeilenende(); }
		else if (nimm("umstellung")) {
			int32_t v; nur_eigenstaendig("umstellung"); einzahl("umstellung", &v); if (v < 2) fehler("umstellung: ab 2, denn die erste Version des Abenteuers ist 1");
			if (v > version) fehler("umstellung %d: das Abenteuer hat erst version %d", (int)v, version);
			eintrag_block(eintrag_neu(EV_umstellung, v, 0));
		}
		else if (nimm("funktion")) { const int e = funktionen[suche_funktion(tok_text)].eintrag; lies(); namensliste(); eintrag_block(e); }
		else if (nimm("dungeon")) { dungeon_block(); karte_hier = ""; dungeon_hier = 0; }
		else if (nimm("bei")) {
			int a, e; int32_t k = SKRIPT_ALLE;
			for (a = 0; a < EV_ZAHL && strcmp(tok_text, skript_ereignisnamen[a]); a++) { }
			if (tok != T_NAME || a >= EV_ZAHL || !skript_ereignisarten[a].ab) {
				static const char *const innen[] = { "gebaeude", "stelle", "ankunft", "schritt", "kampftext", "truhe", NULL }; const char *b = NULL; int i, v, gut = 3;
				for (i = 0; innen[i]; i++) if (ist(innen[i])) fehler("%s steht ohne bei im Block des Orts, Wegs oder Dungeons", tok_text);
				for (i = 0; i < EV_ZAHL; i++) if (skript_ereignisarten[i].ab && !skript_ereignisarten[i].intern && (v = abstand(tok_text, skript_ereignisnamen[i], 2)) < gut) { gut = v; b = skript_ereignisnamen[i]; }
				if (b) fehler("dieses Ereignis gibt es nicht: %s. Meinst du %s?", tok_text, b);
				fehler("dieses Ereignis gibt es nicht: %s", tok_text);
			}
			{
				const struct skript_ereignisart *const s = &skript_ereignisarten[a]; int n;
				if (!sichtbar(s->intern, s->ab, s->bis)) nicht_sichtbar(tok_text, s->intern, s->ab, s->bis);
				lies(); if (tok == T_ZAHL || tok == T_NAME || ist("-")) { if (!s->nummer) fehler("bei %s: hier gibt es keine Nummer", skript_ereignisnamen[a]); einzahl("bei", &k); }
				n = s->angaben + (s->nummer && k == SKRIPT_ALLE);
				e = eintrag_neu(a, k, 1); if ((eintraege[e].parameter = namensliste()) > n) fehler("bei %s: höchstens %d Angaben", skript_ereignisnamen[a], n); eintrag_block(e);
			}
		}
		else if (tok == T_NAME && (suche_befehl(tok_text) >= 0 || ist("wenn") || ist("sonst") || ist("solange") || ist("fuer") || ist("wiederhole") || ist("zurueck")))
			fehler("%s steht nicht in einem Block. Anweisungen stehen eingerückt unter dem, was sie auslöst, zum Beispiel unter bei neues_spiel, stelle oder funktion", tok_text);
		else if (tok == T_NAME && (ist("stelle") || ist("gebaeude") || ist("truhe") || ist("eingang") || ist("ausgang") || ist("plan") || ist("schritt") || ist("kampftext"))) fehler("%s steht eingerückt im Block eines Orts, Wegs oder Dungeons", tok_text);
		else fehler("außerhalb von Blöcken gibt es nur dsa_script, nutzt, abenteuer, version, stufe, umstellung, kürzel, karte, ergänzt, lade, beginn, ort, kreuzung, weg, merker, zahl, nenne, variable, inhalt, gegenstand, kennt, begleiter, monster, funktion, dungeon und bei");
	}
}

/* ---------- eigene Merker im Spielstand ----------
 * Text: je Zeile Name und Werte. Ueber die Namen passt ein alter Spielstand auch dann, wenn das Abenteuer inzwischen mehr oder andere Merker hat.
 * Zeilen mit * am Anfang: "*herkunft" und "*<ort>.<feld>" fuer einmal, dazu die von paket.c (Kopf, Karten, Kaempfe). */
static void anfang_merken(void) { int i; for (i = 0; i < eigen_n; i++) if (!eigen_zusatz[i].anfang) eigen_zusatz[i].anfang = memcpy(malloc((size_t)eigen_zusatz[i].bytes), eigene[i].p, (size_t)eigen_zusatz[i].bytes); }
void skript_anfangswerte(void) { int i; for (i = 0; i < eigen_n; i++) memcpy(eigene[i].p, eigen_zusatz[i].anfang, (size_t)eigen_zusatz[i].bytes); }
/* Platz, den skript_sichern() hoechstens braucht. Eine feste Grenze gibt es nicht mehr: Der Spielstand nimmt Dateien ueber 64 KB auf */
static int text_platz(int i)	/* Texte in diesem Merker: im Spielstand $ und je Zeichen zwei Ziffern */
{
	int k, n = 0; if (eigene[i].groesse == 4) for (k = 0; k < eigene[i].anzahl; k++) { const int32_t w = ((const int32_t *)eigene[i].p)[k]; if (w >= SKRIPT_TEXT && ist_text(w)) n += 2 * (int)strlen(skript_text_roh(w)) + 1; }
	return n;
}
static int32_t text_aus_stand(const char *p, char **e)	/* p steht auf $ */
{
	static char z[4200]; size_t n = 0; unsigned c;
	for (p++; isxdigit((unsigned char)*p) && isxdigit((unsigned char)p[1]) && sscanf(p, "%2x", &c) == 1; p += 2) if (n + 1 < sizeof(z)) z[n++] = (char)c;
	z[n] = 0; if (e) *e = (char *)p; return dauertext(z);
}
int skript_sichern_platz(void)
{
	int i, n = 20; for (i = 0; i < eigen_n; i++) if (eigen_zusatz[i].sichern) n += (int)strlen(eigene[i].name) + 2 + 12 * eigene[i].anzahl + text_platz(i);
	return n;
}
int skript_sichern(char *z, int platz)
{
	int i, k, n = sprintf(z, "*inhalt2\n");	/* Inhalte mit zwei Bytes je Gegenstand, seit 16.12.2026. Davor endete eine Liste mit 255 */
	for (i = 0; i < eigen_n; i++) if (eigen_zusatz[i].sichern && n + (int)strlen(eigene[i].name) + 2 + 12 * eigene[i].anzahl + text_platz(i) < platz) {
		n += sprintf(z + n, "%s", eigene[i].name);
		for (k = 0; k < eigene[i].anzahl; k++) if (eigene[i].groesse == 4 && ((const int32_t *)eigene[i].p)[k] >= SKRIPT_TEXT && ist_text(((const int32_t *)eigene[i].p)[k])) {
			const char *t = skript_text_roh(((const int32_t *)eigene[i].p)[k]); n += sprintf(z + n, " $"); for (; *t; t++) n += sprintf(z + n, "%02x", (unsigned char)*t);
		} else n += sprintf(z + n, " %d", eigene[i].groesse == 1 ? ((const uint8_t *)eigene[i].p)[k] : eigene[i].groesse == 2 ? ((const uint16_t *)eigene[i].p)[k] : (int)((const int32_t *)eigene[i].p)[k]);
		z[n++] = '\n'; z[n] = 0;
	}
	return n;
}
void skript_lesen(const char *t)
{
	const int alt = strncmp(t, "*inhalt2\n", 9) && !strstr(t, "\n*inhalt2\n");	/* Inhalte noch mit einem Byte je Gegenstand */
	skript_anfangswerte();
	while (*t) {
		const size_t l = strcspn(t, " \n"), ganz = strcspn(t, "\n"); int i, k; const char *p = t + l; char *e;
		for (i = 0; i < eigen_n; i++) if (eigen_zusatz[i].sichern && strlen(eigene[i].name) == l && !strncmp(eigene[i].name, t, l)) {
			const int n = eigene[i].anzahl - (eigen_zusatz[i].sichern == 2);	/* das Endezeichen eines Inhalts bleibt */
			for (k = 0; k < n && *p == ' '; k++, p = e) {
				const long v = p[1] == '$' ? text_aus_stand(p + 1, &e) : strtol(p, &e, 10);
				if (eigene[i].groesse == 1) ((uint8_t *)eigene[i].p)[k] = (uint8_t)v;
				else if (eigene[i].groesse == 2) ((uint16_t *)eigene[i].p)[k] = (uint16_t)(alt && eigen_zusatz[i].sichern == 2 && v == 255 ? 0xffff : v);
				else ((int32_t *)eigene[i].p)[k] = (int32_t)v;
			}
			break;
		}
		t += ganz; if (*t) t++;
	}
}
int skript_version(void) { return version; }
int skript_stufe(void) { return stufe; }
/* Fuer das Pruefwerkzeug: was ein Spielstand dieses Abenteuers enthaelt, eine Zeile je Name. Vergleicht abenteuer/pruefen.mjs mit versionen.json */
void skript_nutzung(void)
{
	int i; for (i = 0; i < nutzung_n; i++) printf("Nutzung: %s %s %d %s\n", nutzungen[i].name, nutzungen[i].q.datei, nutzungen[i].q.zeile, nutzungen[i].befehl ? nutzungen[i].befehl : "-");
}
void skript_aufbau(void)
{
	int i;
	for (i = 0; i < eigen_n; i++) {
		const char *const n = eigene[i].name;
		if (!eigen_zusatz[i].sichern || !strcmp(n, "*herkunft")) continue;
		if (n[0] == '*') printf("Aufbau: einmal %s\n", n + 1);
		else printf("Aufbau: %s %s %d\n", eigen_zusatz[i].sichern == 2 ? "inhalt" : "merker", n, eigene[i].anzahl - (eigen_zusatz[i].sichern == 2));
	}
}
static const char *alter_text;
int skript_in_umstellung(void) { return alter_text != NULL; }
int32_t skript_alter_wert(const char *name, int platz)
{
	char n[100]; const char *t = alter_text, *p; size_t l;
	if (!t) { skript_abbruch("alter_wert gibt es nur in umstellung"); return 0; }
	for (l = 0; *name && l < sizeof(n) - 2; name++) {	/* Texte stehen schon in der Schrift des Spiels, Namen im Spielstand klein und ohne Umlaute */
		const unsigned char c = (unsigned char)*name; const char *const u = c == 0x8e || c == 0x84 ? "ae" : c == 0x99 || c == 0x94 ? "oe" : c == 0x9a || c == 0x81 ? "ue" : c == 0xe1 ? "ss" : NULL;
		if (u) { n[l++] = u[0]; n[l++] = u[1]; } else n[l++] = (char)tolower(c);
	}
	n[l] = 0;
	for (; t && *t; t = strchr(t, '\n'), t = t ? t + 1 : NULL) if (!strncmp(t, n, l) && t[l] == ' ') {
		for (p = t + l; platz > 0 && *p == ' '; platz--) p += 1 + strcspn(p + 1, " \n");
		return *p == ' ' && !platz ? p[1] == '$' ? text_aus_stand(p + 1, NULL) : (int32_t)strtol(p, NULL, 10) : 0;
	}
	return 0;
}
void skript_umstellen(int von, const char *alt)
{
	alter_text = alt; for (von++; von <= version; von++) skript_ereignis(EV_umstellung, von, 0, NULL);
	alter_text = NULL;
}
static int herkunft_nr = -1;
int32_t *skript_herkunft(void) { return herkunft_nr < 0 ? NULL : (int32_t *)eigene[herkunft_nr].p; }
void skript_marke(const char *ort, const char *name, int32_t feld, const char *datei, int zeile, int wirkt)	/* Aufruf waehrend marken_lesen() */
{
	char n[140]; int32_t w; struct skript_quelle q; snprintf(n, sizeof(n), "%s.%s", ort, name); ohne_umlaute(n); if (suche_name(n, &w)) return;	/* doppelt: das meldet daten.c */
	q.datei = kopie(datei, (int)strlen(datei)); q.zeile = zeile;
	konstante_neu(kopie(n, (int)strlen(n)), feld, NULL, 'f', q); konstanten[konstante_n - 1].wirkt = (char)wirkt;
}

/* Kuerzel des Abenteuers, ohne Angabe aus dem Titel: "Die Mühle am Schwarzbach" wird die_muehle_am_schwarzbach. Jeder eigene Gegenstand heisst damit auch gegenstaende.kuerzel.name, ueberall gleich: kuerzel.name */
static void volle_namen(char *const *inhalte, int n_dateien)
{
	char n[160]; int i;
	if (!kuerzel_gesetzt) {
		/* aus dem Titel, nicht aus dem Ordner: der heisst je nach Spiel anders, im Browser und im Test ABENTEUER */
		/* der Titel steht erst nach vereinbarungen() fest, darum hier selbst gesucht: die Zeile abenteuer "..." am Zeilenanfang */
		char s[120] = ""; const char *o; int l = 0, d;
		for (d = 0; d < n_dateien && !s[0]; d++) for (o = inhalte[d]; o && *o; o = strchr(o, '\n'), o = o ? o + 1 : NULL)
			if (!strncmp(o, "abenteuer \"", 11)) { const char *const e = strchr(o + 11, '"'); if (e && e - (o + 11) < (long)sizeof(s)) { memcpy(s, o + 11, (size_t)(e - (o + 11))); s[e - (o + 11)] = 0; } break; }
		ohne_umlaute(s);
		for (o = s; *o && l < 30; o++) if (isalnum((unsigned char)*o)) kuerzel[l++] = (char)tolower((unsigned char)*o); else if (l && kuerzel[l - 1] != '_') kuerzel[l++] = '_';
		while (l && kuerzel[l - 1] == '_') l--;
		kuerzel[l] = 0; if (!l) strcpy(kuerzel, "abenteuer");
	}
	for (i = 0; i < gegenstand_n; i++) {
		struct skript_gegenstand *const g = &gegenstaende[i];
		if (g->fremd) {
			if (!strncmp(g->voll, kuerzel, strlen(kuerzel)) && g->voll[strlen(kuerzel)] == '.') { dort(g->q); fehler("kennt %s: das ist das Kürzel dieses Abenteuers, eigene Gegenstände entstehen mit gegenstand", g->voll); }
			eigener_name(g->name, SKRIPT_GEGENSTAND_ERSTER + i, 'g', g->q); continue;
		}
		snprintf(n, sizeof(n), "%s.%s", kuerzel, g->name + 13); g->voll = kopie(n, (int)strlen(n));
		snprintf(n, sizeof(n), "gegenstaende.%s", g->voll); eigener_name(kopie(n, (int)strlen(n)), SKRIPT_GEGENSTAND_ERSTER + i, 'g', g->q);
	}
}
/* Alle Texte zusammen uebersetzen; bei einem Fehler gilt keiner davon */
static int lade_alle(int n, char **namen, char **inhalte)
{
	const int fassung0 = fassung, intern0 = intern_frei, c0 = code_n, e0 = eintrag_n, f0 = funktion_n, a0 = alias_n, k0 = konstante_n, t0 = truhe_n, v0 = eigen_n, g0 = dungeon_n; char *const titel0 = titel; volatile int i; int d0, l;
	if (datei_n + n > 256) { strcpy(meldung, "zu viele Skriptdateien"); return 0; }
	streu_suche("", 0, 1); meldung[0] = 0; d0 = datei_erste = datei_n; funktion_alt = f0; alias_alt = a0; ruf_n = platzstelle_n = 0; eintrag_alt = e0; truhe_alt = t0; weg_alt = weg_n;
	if (setjmp(fehlersprung)) { fassung = fassung0; intern_frei = intern0; datei_n = d0; code_n = c0; eintrag_n = e0; funktion_n = f0; alias_n = a0; konstante_n = k0; truhe_n = t0; eigen_n = v0; dungeon_n = g0; weg_n = weg_alt; titel = titel0; ereignisse_ordnen(); return 0; }
	nackt.ende = 0; dungeon_hier = im_vergleich = 0; version = stufe = 1; version_da = stufe_da = 0; kuerzel_gesetzt = 0; kuerzel[0] = 0; ort_n = landweg_n = stelle_n = gebaeude_n = eigener_dungeon_n = gegenstand_n = begleiter_n = monster_n = 0; herkunft_nr = -1; memset(eigene_dungeons, 0, sizeof(eigene_dungeons));
	kopfzeilen(n, namen, inhalte);
	if (quellordner) { daten_kampfnamen(NULL, NULL); kampfnamen_lesen("kaempfe"); }
	for (i = 0; i < n; i++) { dateien[datei_n++] = kopie(namen[i], (int)strlen(namen[i])); datei_beginnen(inhalte[i]); weltnamen(); }
	datei_n = d0; if (quellordner) daten_kampfnummern();
	volle_namen(inhalte, n);
	for (i = 0; i < n; i++) { dateien[datei_n++] = kopie(namen[i], (int)strlen(namen[i])); datei_beginnen(inhalte[i]); vereinbarungen(); }
	for (i = 0; i < n; i++) { datei_n = d0 + i + 1; datei_beginnen(inhalte[i]); ereignisse(); }
	if (titel) {
		int k; herkunft_nr = eigen_n; variable_neu(kopie("*herkunft", 9), 4, 5, 1, 0);
	}
	else for (l = v0; l < eigen_n; l++) if (eigen_zusatz[l].sichern == 1) fehler("eigene Merker (%s) gibt es nur in eigenständigen Abenteuern, siehe abenteuer \"Titel\"", eigene[l].name);
	for (l = 0; l < gegenstand_n; l++) if (gegenstaende[l].fremd && !titel) { dort(gegenstaende[l].q); fehler("kennt gibt es nur in eigenständigen Abenteuern, siehe abenteuer \"Titel\""); }
	gegenstand_skript_n = gegenstand_n; memcpy(gegenstaende_skript, gegenstaende, sizeof(gegenstaende[0]) * (size_t)gegenstand_n);
	anfang_merken(); ereignisse_ordnen(); return 1;
}
int skript_lade_text(const char *quelltext, const char *dateiname) { char *n = (char *)dateiname, *t = (char *)quelltext; return lade_alle(1, &n, &t); }

/* ---------- Ordner: start.abt ist der Einstieg und nennt mit lade "name" alle weiteren Dateien ---------- */
static char *dateiinhalt(const char *ordner, const char *name)	/* NULL = gibt es nicht */
{
	char pfad[4400], *t; FILE *f; long l;

	snprintf(pfad, sizeof(pfad), "%s/%s", ordner, name); if (!(f = fopen(pfad, "rb"))) return NULL;
	fseek(f, 0, SEEK_END); l = ftell(f); rewind(f); t = malloc((size_t)l + 1); if (!t) abort(); l = (long)fread(t, 1, (size_t)l, f); t[l] = 0; fclose(f); return t;
}
/* Naechste Kopfzeile <wort> "Text" ab *p: 1 = gefunden */
static int kopfzeile(const char **p, const char *w, char *ziel, size_t platz, int *z)
{
	while (**p) {
		const char *v = *p; if (!strncmp(v, "\xef\xbb\xbf", 3)) v += 3;
		++*z; *p += strcspn(*p, "\n"); if (**p) ++*p;
		if (wort(&v, w) && *v == '"') { snprintf(ziel, platz, "%.*s", (int)strcspn(v + 1, "\"\r\n"), v + 1); return 1; }
	}
	return 0;
}
/* Fuer das Pruefwerkzeug: die fehlerhafte Zeile unschaedlich machen und weiter uebersetzen, damit es alle Fehler auf einmal nennt.
 * 0 = geht nicht, weil die Zeile ausserhalb eines Blocks steht (dann fehlen Namen) oder ueber mehrere Zeilen laeuft. stufe: 0 = Ersatz, der zur Zeile passt, 1 = nichts, 2 = leeren, je nachdem wie oft sie schon Fehler war */
static int zeile_ausblenden(char **text, int nr, int stufe)
{
	char *t = *text, *a, *e, *neu, *z; const char *p, *statt = "nichts"; char k[80]; int i, klammer = 0, tief, weg = 0;
	for (i = 1; i < nr && t && (t = strchr(t, '\n')); i++) t++;
	if (!t || (*t != ' ' && *t != '\t')) return 0;
	e = t + strcspn(t, "\n"); a = t + strspn(t, " \t"); tief = (int)(a - t);
	for (p = a; p < e && *p != '#'; p++) { if (*p == '"') { for (p++; p < e && *p != '"'; p++) if (*p == '\\') p++; } else klammer += *p == '(' || *p == '[' ? 1 : *p == ')' || *p == ']' ? -1 : 0; }
	if (klammer > 0) return 0;
	if (stufe > 1 || (stufe && (!strncmp(a, "wenn ", 5) || !strncmp(a, "sonst", 5) || !strncmp(a, "solange ", 8) || !strncmp(a, "bis ", 4)))) statt = "";
	else if (stufe) { }
	else if (!strncmp(a, "wenn ", 5)) statt = "wenn 1"; else if (!strncmp(a, "sonst wenn ", 11)) statt = "sonst wenn 1"; else if (!strncmp(a, "solange ", 8)) statt = "solange 0"; else if (!strncmp(a, "bis ", 4)) statt = "bis 1";
	else {
		const char *n = e;	/* ein Block darunter geht mit */
		while (*n == '\n') { const char *const v = n + 1; const int l = (int)strspn(v, " \t"); if (v[l] && v[l] != '\n' && v[l] != '\r' && v[l] != '#' && l <= tief) break; n = v + strcspn(v, "\n"); weg = (int)(n - e); }
		for (p = a; p < e && namenszeichen((unsigned char)*p); p++) { }
		i = (int)(p - a); while (*p == ' ') p++;
		if (*p == '=' && i && i < 60) { snprintf(k, sizeof(k), "%.*s = 0", i, a); statt = k; }
	}
	neu = malloc((size_t)(a - *text) + strlen(statt) + strlen(e) + 1); if (!neu) abort();
	memcpy(neu, *text, (size_t)(a - *text)); strcpy(neu + (a - *text), statt); z = neu + strlen(neu);
	for (i = 0; i < weg; i++) if (e[i] == '\n') *z++ = '\n';	/* Zeilen bleiben gezaehlt */
	strcpy(z, e + weg); free(*text); *text = neu; return 1;
}
static int ist_skript(const char *n) { const size_t l = strlen(n); return l > 4 && (!strcmp(n + l - 4, ".abt") || !strcmp(n + l - 4, ".ABT")); }
static int nur_kommentar(const char *ordner, const char *n)	/* nur Kommentare und Leerzeilen: nichts geht verloren, wenn sie nicht geladen wird */
{
	char p[600], z[1024]; FILE *f; int leer = 1;
	snprintf(p, sizeof(p), "%s/%s", ordner, n);
	if (!(f = fopen(p, "r"))) return 0;
	while (leer && fgets(z, sizeof(z), f)) { const char *s = z; while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++; if (*s && *s != '#') leer = 0; }
	fclose(f);
	return leer;
}
static int skripte_zaehlen(const char *ordner)	/* .abt oben und in skripte/ */
{
	char p[600]; DIR *d; struct dirent *e; int n = 0, k;
	for (k = 0; k < 2; k++) {
		snprintf(p, sizeof(p), k ? "%s/skripte" : "%s", ordner);
		if (!(d = opendir(p))) continue;
		while ((e = readdir(d))) n += ist_skript(e->d_name);
		closedir(d);
	}
	return n;
}
int skript_ordner(const char *ordner, char *ergaenzt, size_t platz)
{
	int n = skripte_zaehlen(ordner), z = 0; char *t; const char *p;

	ergaenzt[0] = 0; if (!n) return 0;
	if ((t = dateiinhalt(ordner, "start.abt"))) { p = t; if (!kopfzeile(&p, "ergänzt", ergaenzt, platz, &z)) { p = t; kopfzeile(&p, "ergaenzt", ergaenzt, platz, &z); } free(t); }
	return n;
}
int skript_ordner_titel(const char *ordner, char *ziel, size_t platz)	/* ohne zu laden: 1 = start.abt hat eine Zeile abenteuer "Titel" */
{
	char *t = dateiinhalt(ordner, "start.abt"); const char *p = t; int z = 0, da;
	da = t && kopfzeile(&p, "abenteuer", ziel, platz, &z);
	free(t); return da;
}
int skript_lade_ordner(const char *ordner)
{
	DIR *d; struct dirent *e; char *namen[256], *texte_[256], z[60], name[70]; const char *p; int n = 0, i, zl = 0, gut = 1, da = 0;

	if (!(da = skripte_zaehlen(ordner))) return 0;
	if (!(texte_[0] = dateiinhalt(ordner, "start.abt"))) { strcpy(meldung, "start.abt fehlt. Dort beginnt jedes Abenteuer"); fprintf(stderr, "Skript: %s\n", meldung); return -1; }
	namen[n++] = kopie("start.abt", 9);
	for (p = texte_[0]; gut && kopfzeile(&p, "lade", z, sizeof(z), &zl); ) {
		snprintf(name, sizeof(name), "skripte/%s.abt", z);	/* weitere Skripte liegen in skripte/, oben nur start.abt */
		for (i = 0; i < n; i++) if (!strcmp(namen[i], name)) { snprintf(meldung, sizeof(meldung), "start.abt, Zeile %d: %s ist schon geladen", zl, name); gut = 0; }
		if (gut && n == 256) { strcpy(meldung, "zu viele Skriptdateien"); gut = 0; }
		if (gut && !(texte_[n] = dateiinhalt(ordner, name))) {
			char *oben = dateiinhalt(ordner, name + 8);
			snprintf(meldung, sizeof(meldung), oben ? "start.abt, Zeile %d: %s fehlt, %s liegt oben und gehört nach skripte/" : "start.abt, Zeile %d: %s gibt es nicht", zl, name, name + 8); free(oben); gut = 0;
		}
		if (gut) namen[n++] = kopie(name, (int)strlen(name));
	}
	if (gut) { const char *f = daten_ressourcen(ordner); if (f) { snprintf(meldung, sizeof(meldung), "%s", f); gut = 0; } }
	fehlt_n = 0;
	if (gut) { const char *f = texte_laden(ordner); if (f) { snprintf(meldung, sizeof(meldung), "%s", f); gut = 0; } }
	if (!gut) fprintf(stderr, "Skript: %s\n", meldung);
	else {
		quellordner = ordner;
		if (!(gut = lade_alle(n, namen, texte_))) {
			int runde, d = -1, davor = -1, wieder = 0; fprintf(stderr, "Skript: %s\n", meldung);
			for (runde = 0; getenv("DSA_PRUEFEN") && runde < 40; runde++) {
				wieder = fehler_datei == d && fehler_zeile == davor ? wieder + 1 : 0; d = fehler_datei; davor = fehler_zeile;
				if (d < 0 || d >= n || !zeile_ausblenden(&texte_[d], davor, wieder)) { fprintf(stderr, "Skript: danach wurde nicht weiter geprüft\n"); break; }
				if (lade_alle(n, namen, texte_)) break;
				if (fehler_datei != d || fehler_zeile != davor) fprintf(stderr, "Skript: %s\n", meldung);
			}
		}
		quellordner = NULL;
		if (gut) daten_verweise_zaehlen(ordner);	/* auch die JSON-Dateien nennen texte. und namen. */
		if (gut) for (i = 0; i < rdatei_n; i++) if (!rdateien[i].benutzt) { struct skript_quelle s; s.datei = "allgemein/ressourcen.json"; s.zeile = rdateien[i].zeile; pruefung_hinweis(s, "ressourcen.%s wird nirgends benutzt", rdateien[i].name); }
		if (gut) for (i = 0; i < fehlt_n; i++) { struct skript_quelle s; s.datei = fehlt_datei[i]; s.zeile = 1; pruefung_hinweis(s, "%s", fehlt_meldung[i]); }
		if (gut) for (i = 0; i < textname_n; i++) if (textnamen[i].ordner == textordner_n - 1 && !textnamen[i].benutzt) { struct skript_quelle s; s.datei = textdatei[textnamen[i].art]; s.zeile = textnamen[i].zeile; pruefung_hinweis(s, "%s%s wird nirgends benutzt", textvorsatz[textnamen[i].art], textnamen[i].name); }
	}
	if (gut) { const char *f = daten_gegenstandsbilder(); if (f) { snprintf(meldung, sizeof(meldung), "%s", f); fprintf(stderr, "Skript: %s\n", meldung); gut = 0; } }
	if (gut && (d = opendir(ordner))) {	/* oben nur start.abt */
		while ((e = readdir(d))) if (ist_skript(e->d_name) && strcmp(e->d_name, "start.abt")) { struct skript_quelle s; s.datei = e->d_name; s.zeile = 0; pruefung_hinweis(s, "oben liest das Spiel nur start.abt, weitere Skripte gehören nach skripte/"); }
		closedir(d);
	}
	if (gut) {	/* vergessen? */
		char pfad[600]; snprintf(pfad, sizeof(pfad), "%s/skripte", ordner);
		if ((d = opendir(pfad))) {
			while ((e = readdir(d))) if (ist_skript(e->d_name)) {
				char voll[300]; snprintf(voll, sizeof(voll), "skripte/%s", e->d_name);
				for (i = 0; i < n && strcmp(namen[i], voll); i++) { }
				if (i == n && !nur_kommentar(ordner, voll)) { struct skript_quelle s; s.datei = voll; s.zeile = 0; pruefung_hinweis(s, "wird nicht geladen, in start.abt fehlt lade \"%.*s\"", (int)strlen(e->d_name) - 4, e->d_name); }
			}
			closedir(d);
		}
	}
	for (i = 0; i < n; i++) { free(namen[i]); free(texte_[i]); }
	return gut ? n : -1;
}

/* ---------- ressourcen.json, gelesen von daten.c: ein Name fuer eine Datei oder einen Ordner. datei wie in der JSON-Datei, mit / ---------- */
const char *skript_ressource_datei(const char *name, const char *datei, const char *ordner, int zeile, int ist_ordner)
{
	static char f[200]; char n[80]; int i;
	snprintf(n, sizeof(n), "%s", name); skript_ohne_umlaute(n);
	for (i = 0; n[i]; i++) if (!islower((unsigned char)n[i]) && !isdigit((unsigned char)n[i]) && n[i] != '_') { snprintf(f, sizeof(f), "%s: nur Kleinbuchstaben, Ziffern und _", name); return f; }
	if (!n[0] || strlen(n) > 60) { snprintf(f, sizeof(f), "%s: 1 bis 60 Zeichen", name); return f; }
	if (rdatei_suche(n)) { snprintf(f, sizeof(f), "%s steht zweimal da", n); return f; }
	rdateien = groesser(rdateien, rdatei_n, sizeof(*rdateien)); memset(&rdateien[rdatei_n], 0, sizeof(rdateien[0]));
	snprintf(rdateien[rdatei_n].name, sizeof(rdateien[0].name), "%s", n); snprintf(rdateien[rdatei_n].datei, sizeof(rdateien[0].datei), "%s", datei);
	snprintf(rdateien[rdatei_n].pfad, sizeof(rdateien[0].pfad), "%s/%s", ordner, datei); rdateien[rdatei_n].zeile = zeile; rdateien[rdatei_n++].ordner = ist_ordner; return NULL;
}
const char *skript_ressource_nr(int i, int *ordner) { if (i >= rdatei_n) return NULL; if (ordner) *ordner = rdateien[i].ordner; return rdateien[i].datei; }	/* fuer pruefung.c */
const char *skript_ressource_pfad(char art, int32_t nummer, const char **name)	/* NULL = kein eigenes */
{
	int i;
	for (i = 0; i < ressource_n; i++) if (ressourcen[i].wert == nummer && ressourcen[i].art == art) { if (name) *name = ressourcen[i].name; return ressourcen[i].pfad; }
	return NULL;
}

/* ---------- fuer pruefung.c ---------- */
const struct skript_aufruf *skript_aufruf(int nr) { return nr < ruf_n ? &rufe[nr] : NULL; }
struct skript_quelle skript_beginn_quelle(void) { return beginn_q; }
int skript_eintrag(int nr, int *art, int *schluessel, struct skript_quelle *s)
{
	if ((nr += eintrag_alt) >= eintrag_n) return 0;
	*art = eintraege[nr].art; *schluessel = eintraege[nr].schluessel; s->datei = dateien[eintraege[nr].datei]; s->zeile = eintraege[nr].zeile; return 1;
}
int skript_eintrag_ohne_weg(int nr) { return (nr += eintrag_alt) < eintrag_n && eintraege[nr].ohne_weg; }
/* Ein Platz, der ueber eine Funktion oder einen Merker dort ankommt, wo ein Gegenstand stehen muss. Nur ein Hinweis: die Funktion kann vorher unterscheiden */
static void plaetze_pruefen(void)
{
	int i, k;
	for (i = 0; i < platzstelle_n; i++) {
		const struct platzstelle *const p = &platzstellen[i]; if (p->art != 1) continue;
		if (p->alias >= 0) { if (aliase[p->alias].platz) pruefung_hinweis(p->q, "%s bekommt auch die Nummer eines Platzes, das Spiel hält sie hier für einen Gegenstand. %s", aliase[p->alias].name, PLATZ_RAT); continue; }
		for (k = 0; k < platzstelle_n; k++) if (!platzstellen[k].art && platzstellen[k].funktion == p->funktion && platzstellen[k].angabe == p->angabe) {
			pruefung_hinweis(platzstellen[k].q, "%s bekommt hier die Nummer eines Platzes und hält sie für einen Gegenstand. %s", funktionen[p->funktion].name, PLATZ_RAT); platzstellen[k].art = 2;
		}
	}
}
void skript_ungenutztes(void)
{
	int i; plaetze_pruefen();
	for (i = funktion_alt; i < funktion_n; i++) if (!funktionen[i].benutzt) { const struct eintrag *const e = &eintraege[funktionen[i].eintrag]; struct skript_quelle s; s.datei = dateien[e->datei]; s.zeile = e->zeile; pruefung_hinweis(s, "die Funktion %s wird nie aufgerufen", funktionen[i].name); }
	for (i = alias_alt; i < alias_n; i++) {
		const struct skript_quelle s = aliase[i].q; const char *const n = aliase[i].name; const int e = aliase[i].merker - merker_n;
		if (!aliase[i].benutzt) pruefung_hinweis(s, "%s wird nie benutzt", n);
		else if (e < 0 || eigen_zusatz[e].sichern == 2) continue;
		else if (!aliase[i].gelesen) pruefung_hinweis(s, "%s bekommt einen Wert, den niemand liest", n);
		else if (!aliase[i].gesetzt && eigen_zusatz[e].sichern == 1) pruefung_hinweis(s, "der Merker %s bekommt nie einen Wert, er bleibt immer wie am Anfang", n);
	}
	for (i = 0; i < konstante_n; i++) {	/* eigene Namen, die im Spiel nichts bewirken */
		const struct konstante *const k = &konstanten[i]; const char *const kurz = strchr(k->name, '.') ? strrchr(k->name, '.') + 1 : k->name; int j, da = k->benutzt;
		for (j = 0; j < konstante_n && !da; j++) da = konstanten[j].benutzt && konstanten[j].art == k->art && konstanten[j].wert == k->wert && (k->art == 'g' || k->art == 'M');	/* Gegenstand mit Kürzel: einer der beiden Namen genügt */
		if (da || !k->art) continue;
		if (k->art == 'z' || k->art == 'n') { if (!nur_namen(k->q.datei)) pruefung_hinweis(k->q, "%s %s wird nie benutzt", k->art == 'z' ? "zahl" : "nenne", k->name); }
		else if (k->art == 'f' && !k->wirkt) pruefung_hinweis(k->q, "das Feld %s bewirkt nichts: kein stelle oder truhe im Skript und kein \"feld\" in der Karte nennt es", kurz);
		else if (k->art == 'g' && !strchr(k->name + 13, '.')) pruefung_hinweis(k->q, "der Gegenstand %s kommt im Spiel nie vor: kein gib, keine Truhe, kein Händler nennt ihn", k->name);
		else if (k->art == 'M') pruefung_hinweis(k->q, "das Monster %s kämpft nirgends: kein Kampf nennt es", k->name);
		else if (k->art == 'b') pruefung_hinweis(k->q, "der Begleiter %s kommt nie dazu: kein Befehl nennt ihn", k->name);
	}
}

/* ==================== Ausfuehrung ==================== */
#ifdef SKRIPT_PRUEFUNG	/* Tests: welche Zeilen wurden erreicht, und Abbruch von Endlosschleifen */
void skript_erreicht(const char *datei, int zeile);
static int32_t merker_lies(int m, int32_t i);
int32_t skript_lies(const char *name) { char z[64]; int m; snprintf(z, sizeof(z), "%s", name); ohne_umlaute(z); m = suche_alias(z); if (m < 0) { int32_t w; return suche_name(z, &w) ? w : -9999; } return merker_lies(m, 0); }	/* auch feste Namen wie gegenstaende.seil */
#define SKRIPT_ZEILE skript_erreicht(dateien[laufdatei], laufzeile);
#else
#define SKRIPT_ZEILE
#endif
static int32_t stapel[STAPEL]; static int sp, tiefe;
static int32_t ergebnis; static int abgebrochen, laufzeile, laufdatei, ereignis_tiefe, laufend; static long schritte;
#define SCHRITTE_MAX 30000000L	/* so viele Anweisungen ohne eine Frage an den Spieler sind eine Endlosschleife */
int skript_laufend(void) { return laufend; }
void skript_bedient(void) { schritte = 0; }
void skript_ende(void) { abgebrochen = 1; }

int32_t skript_ergebnis(void) { return ergebnis; }
static char ergebnis_text[4096];	/* der Textspeicher wird am Ende des Ereignisses geleert */
const char *skript_ergebnis_text(void) { return ergebnis_text; }
int skript_ereignis_da(int art) { return ereignis_zahl[art] > 0; }
void skript_abbruch(const char *grund) { abgebrochen = 1; snprintf(meldung, sizeof(meldung), "%s, Zeile %d: %s", dateien[laufdatei], laufzeile, grund); fprintf(stderr, "Skript: %s\n", meldung); }
static void arena_aufraeumen(void)	/* behaelt nur Texte, die noch auf dem Stapel stehen */
{
	static char neu[sizeof(arena)]; int n = 0, i, k;
	for (i = 0; i < sp; i++) if (stapel[i] >= ARENA && stapel[i] < ARENA + arena_n) {
		const char *t = arena + (stapel[i] - ARENA); const int l = (int)(strlen(t) + strlen(skript_text_roh(stapel[i]))) + 2;
		for (k = 0; k < n; k += (int)strlen(neu + k) + 1) if (!strcmp(neu + k, t)) break;
		if (k >= n) { if (n + l > (int)sizeof(neu)) break; k = n; memcpy(neu + n, t, (size_t)l); n += l; }
		stapel[i] = ARENA + k;
	}
	memcpy(arena, neu, (size_t)n); arena_n = n;
}
int32_t skript_text_neu(const char *s) { return skript_text_paar(s, s); }	/* Texte des Spiels, schon in Grossbuchstaben */
int32_t skript_text_paar(const char *s, const char *roh)
{
	const int ls = (int)strlen(s) + 1, l = ls + (int)strlen(roh) + 1;
	if (arena_n + l > (int)sizeof(arena) && ereignis_tiefe == 1) arena_aufraeumen();
	{
	const int p = arena_n;
	if (p + l > (int)sizeof(arena)) { skript_abbruch("zu viel Text in einem Ereignis"); return SKRIPT_TEXT; }
	memcpy(arena + p, s, (size_t)ls); memcpy(arena + p + ls, roh, (size_t)(l - ls)); arena_n += l; return ARENA + p;
	}
}
char *skript_text(int32_t w)
{
	static char leer[2];
	if (w >= DAUER && w < DAUER + dauer_n) return dauertexte[w - DAUER];
	if (w >= ARENA && w < ARENA + arena_n) return arena + (w - ARENA);
	if (w >= SKRIPT_TEXT && w < SKRIPT_TEXT + text_n) return texte[w - SKRIPT_TEXT];
	skript_abbruch("hier wird ein Text gebraucht, keine Zahl"); leer[0] = 0; return leer;
}

static void platz_fehlt(const struct skript_merker *k, int32_t i) { char t[200]; snprintf(t, sizeof(t), "%s hat keinen Platz %d", k->name, (int)i); skript_abbruch(t); }
uint8_t *skript_merker_zeiger(int32_t w)
{
	const struct skript_merker *k = skript_merker(w & 4095); w >>= 12;
	if (w >= 0 && w < k->anzahl && k->groesse == 1) return (uint8_t *)k->p + w;
	skript_abbruch("dieser Merker passt hier nicht"); return NULL;
}
void skript_inhalte_umstellen(const int *neu)	/* neu[nr - 254] = heutige Nummer, 0 = gibt es nicht mehr: dann faellt er heraus */
{
	int i, k, j;
	for (i = 0; i < eigen_n; i++) if (eigen_zusatz[i].sichern == 2) {
		uint16_t *const l = (uint16_t *)eigene[i].p;
		for (k = j = 0; k < eigene[i].anzahl && l[k] != 0xffff; k++) {
			const int g = l[k] >= SKRIPT_GEGENSTAND_ERSTER && l[k] < SKRIPT_GEGENSTAND_ERSTER + SKRIPT_EIGENE_GEGENSTAENDE ? neu[l[k] - SKRIPT_GEGENSTAND_ERSTER] : l[k];
			if (g) l[j++] = (uint16_t)g;
		}
		for (; j < eigene[i].anzahl && j <= k; j++) l[j] = 0xffff;
	}
}
uint16_t *skript_inhalt_zeiger(int32_t w)
{
	const int m = w & 4095; const struct skript_merker *k; if (m < merker_n || m - merker_n >= eigen_n) return NULL;
	k = skript_merker(m); return eigen_zusatz[m - merker_n].sichern == 2 && !(w >> 12) ? (uint16_t *)k->p : NULL;
}
static int32_t merker_lies(int m, int32_t i)
{
	const struct skript_merker *k = skript_merker(m); const uint8_t *p = (const uint8_t *)k->p + i * k->groesse;
	if (i < 0 || i >= k->anzahl) { platz_fehlt(k, i); return 0; }
	if (k->lies) return k->lies(i / k->zweite, i % k->zweite);
	if (k->groesse == 1) return k->vorzeichen ? *(const int8_t *)p : *p;
	if (k->groesse == 2) { uint16_t w; memcpy(&w, p, 2); return k->vorzeichen ? (int16_t)w : w; }
	{ int32_t w; memcpy(&w, p, 4); return w; }
}
int32_t skript_merker_wert(int32_t w, int i) { return merker_lies(w & 4095, (w >> 12) + i); }
static void merker_setze(int m, int32_t i, int32_t w)
{
	const struct skript_merker *k = skript_merker(m); uint8_t *p = (uint8_t *)k->p + i * k->groesse;
	if (i < 0 || i >= k->anzahl) { platz_fehlt(k, i); return; }
	if (k->setze) { k->setze(i / k->zweite, i % k->zweite, w); return; }
	if (w >= SKRIPT_TEXT && ist_text(w)) {
		if (m < merker_n || eigen_zusatz[m - merker_n].sichern == 2) { char t[200]; snprintf(t, sizeof(t), "%s nimmt nur Zahlen, keinen Text", k->name); skript_abbruch(t); return; }
		if (w >= ARENA || eigen_zusatz[m - merker_n].sichern) w = dauertext(skript_text_roh(w));	/* der Textspeicher des Ereignisses ist danach leer */
	}
	if (k->groesse == 1) *p = (uint8_t)w; else if (k->groesse == 2) { const uint16_t v = (uint16_t)w; memcpy(p, &v, 2); } else memcpy(p, &w, 4);
}
void skript_merker_setze(int32_t w, int i, int32_t neu) { merker_setze(w & 4095, (w >> 12) + i, neu); }
static void merker_protokoll(int m, int32_t i, int32_t w)	/* nur eigene merker, die im Spielstand bleiben, und nur wenn sich der Wert aendert */
{
	const struct skript_merker *k; char t[200];
	if (!skript_protokoll_an() || m < merker_n || m - merker_n >= eigen_n || eigen_zusatz[m - merker_n].sichern != 1) return;
	k = skript_merker(m); if (i < 0 || i >= k->anzahl || (gleiche(merker_lies(m, i), w) && (w < SKRIPT_TEXT || !ist_text(w) || !strcmp(skript_text_roh(merker_lies(m, i)), skript_text_roh(w))))) return;
	if (w >= SKRIPT_TEXT) { skript_protokoll_text(t, sizeof(t), skript_text(w)); skript_protokoll(dateien[laufdatei], laufzeile, k->anzahl > 1 ? "merker %s[%d] = „%s“" : "merker %s = „%s“", k->name, (int)i, t); }
	else if (k->anzahl > 1) skript_protokoll(dateien[laufdatei], laufzeile, "merker %s[%d] = %d", k->name, (int)i, (int)w);
	else skript_protokoll(dateien[laufdatei], laufzeile, "merker %s = %d", k->name, (int)w);
}

/* Parameter liegen schon auf dem Stapel */
static int32_t lauf(int e, int anzahl)
{
	const int basis = sp - anzahl, datei_alt = laufdatei; int pc = eintraege[e].start, i; int32_t a, b;
	if (tiefe >= TIEFE || basis + eintraege[e].lokale + 64 > STAPEL) { skript_abbruch("zu viele verschachtelte Aufrufe"); sp = basis; return 0; }
	tiefe++; laufdatei = eintraege[e].datei; for (i = anzahl; i < eintraege[e].lokale; i++) stapel[basis + i] = 0;
	sp = basis + eintraege[e].lokale;
#define HOCH(w) (stapel[sp++] = (w))
#define RUNTER() (stapel[--sp])
#define ZWEI(x) b = RUNTER(); a = RUNTER(); HOCH(x); break
	while (!abgebrochen) {
		if (sp > STAPEL - 16) { skript_abbruch("Ausdruck ist zu lang"); break; }
		if (++schritte > SCHRITTE_MAX) { skript_abbruch("diese Schleife hört nie auf"); break; }
		switch (code[pc++]) {
			case OP_ZEILE: laufzeile = code[pc++]; SKRIPT_ZEILE break;
			case OP_ZAHL: HOCH(code[pc]); pc++; break;
			case OP_LOKAL: HOCH(stapel[basis + code[pc]]); pc++; break;
			case OP_SETZE_LOKAL: a = RUNTER(); stapel[basis + code[pc++]] = a; break;
			case OP_DOPPELT: a = stapel[sp - 1]; HOCH(a); break;
			case OP_PLATZ: a = RUNTER(); HOCH(a * 4096 + code[pc]); pc++; break;
			case OP_MERKER: a = RUNTER(); HOCH(merker_lies(code[pc], a)); pc++; break;
			case OP_SETZE_MERKER: b = RUNTER(); a = RUNTER(); merker_protokoll(code[pc], a, b); merker_setze(code[pc++], a, b); break;
			case OP_SETZE_LIES: b = RUNTER(); a = RUNTER(); merker_protokoll(code[pc], a, b); merker_setze(code[pc], a, b); HOCH(merker_lies(code[pc], a)); pc++; break;	/* Ergebnis in der Groesse des Merkers */
			case OP_WEG: sp--; break;
			case OP_NICHT: a = RUNTER(); HOCH(!a); break;
			case OP_WAHR: a = RUNTER(); HOCH(a != 0); break;
			case OP_MINUS: a = RUNTER(); HOCH(-a); break;
			case OP_PLUS: b = stapel[sp - 1]; a = stapel[sp - 2]; if ((a >= SKRIPT_TEXT || b >= SKRIPT_TEXT) && (ist_text(a) || ist_text(b))) a = aneinander(a, b); else a = a + b; sp -= 2; HOCH(a); break;	/* erst danach vom Stapel: sonst raeumt der Textspeicher sie weg */
			case OP_ABZUG: ZWEI(a - b);
			case OP_MAL: ZWEI(a * b);
			case OP_DURCH: b = RUNTER(); a = RUNTER(); if (!b) skript_abbruch("durch 0 geteilt"); HOCH(b ? a / b : 0); break;
			case OP_REST: b = RUNTER(); a = RUNTER(); if (!b) skript_abbruch("durch 0 geteilt"); HOCH(b ? a % b : 0); break;
			case OP_GLEICH: ZWEI(gleiche(a, b));
			case OP_UNGLEICH: ZWEI(!gleiche(a, b));
			case OP_KLEINER: ZWEI(a < b);
			case OP_GROESSER: ZWEI(a > b);
			case OP_KLEINERGLEICH: ZWEI(a <= b);
			case OP_GROESSERGLEICH: ZWEI(a >= b);
			case OP_SPRUNG: pc = code[pc]; break;
			case OP_SPRUNG_FALSCH: a = RUNTER(); pc = a ? pc + 1 : code[pc]; break;
			case OP_UND: a = RUNTER(); if (a) pc++; else { HOCH(0); pc = code[pc]; } break;
			case OP_ODER: a = RUNTER(); if (!a) pc++; else { HOCH(1); pc = code[pc]; } break;
			case OP_BEFEHL: {
				const struct skript_befehl *k = &skript_befehle[code[pc]]; const int n = code[pc + 1]; const char *m = k->muster; pc += 2;
				for (i = 0; i < n && *m; m++) {
					if (*m == '?') continue;
					if (*m == '*') break;
					if (*m == 'h' && (stapel[sp - n + i] < 0 || stapel[sp - n + i] > 6)) { skript_abbruch("diesen Helden gibt es nicht"); break; }
					if (eintraege[e].streng && k->arten[i] != '-') { char z[200]; if (!art_passt(k->name, k->arten[i], stapel[sp - n + i], NULL, z, sizeof(z))) { skript_abbruch(z); break; } }
					i++;
				}
				a = 0; if (!abgebrochen) { a = k->f(n, &stapel[sp - n]); if (skript_protokoll_an()) skript_protokoll_befehl(code[pc - 2], n, &stapel[sp - n], a, dateien[laufdatei], laufzeile); }
				sp -= n; HOCH(a); break;
			}
			case OP_FUNKTION: i = code[pc]; b = code[pc + 1]; pc += 2; a = lauf(i, b); HOCH(a); break;
			case OP_ZURUECK: a = RUNTER(); sp = basis; tiefe--; laufdatei = datei_alt; return a;
		}
	}
	sp = basis; tiefe--; laufdatei = datei_alt; return 0;
}

static int suche_genau(int art, int schluessel)
{
	unsigned int h = ereignis_h(art, schluessel); int e; h ^= h >> 15;
	for (; (e = ereignis_streu[h % (unsigned)ereignis_max]); h++) if (eintraege[e - 1].art == art && eintraege[e - 1].schluessel == schluessel) return e - 1;
	return -1;
}
static int suche_ereignis(int art, int schluessel) { int e; if (!ereignis_zahl[art]) return -1; e = suche_genau(art, schluessel); return e >= 0 ? e : suche_genau(art, SKRIPT_ALLE); }
int skript_hat_genau(int art, int schluessel) { int i; for (i = 0; i < eintrag_n; i++) if (eintraege[i].art == art && eintraege[i].schluessel == schluessel) return 1; return 0; }
int skript_hat(int art, int schluessel) { return suche_ereignis(art, schluessel) >= 0; }
/* Ereignisse, die zu oft kommen, um sie zu protokollieren */
static int protokoll_leise(int art)
{
	switch (art) {
		case EV_zeit_tick: case EV_zeit_5min: case EV_zeit_stunde: case EV_ort_bilder: case EV_dungeon_bilder: case EV_dungeon_schritt: case EV_weg_stelle: case EV_kampf_merkmale: case EV_kampf_runde: case EV_kampf_gegnerzug: case EV_kampf_vorteil: case EV_kampf_waffenbonus: case EV_gegner_harmlos: case EV_nsc_kampfzug: case EV_kampf_gegner_neu: case EV_kampf_ausfall: case EV_stadt_merkmale: case EV_feldart: case EV_wunder_bonus: case EV_feilschen_bonus: case EV_hebel_da: case EV_schmied_schritt: case EV_gespraech_schritt: case EV_gespraech_text: case EV_weg_vorstrecke: return 1;
		default: return 0;
	}
}
int skript_ereignis(int art, int schluessel, int anzahl, const int32_t *w)
{
	const struct skript_ereignisart *const k = &skript_ereignisarten[art]; int e = suche_ereignis(art, schluessel), i, v; int32_t breite_alt = 0;
	const int arena_alt = arena_n, zeile_alt = laufzeile, breite = e >= 0 && titel && !ereignis_tiefe ? streu_suche("textbreite", 0, 1) : -1;
	if (e < 0) return 0;
	if (!ereignis_tiefe) { laufend = art; schritte = 0; }
	if (breite >= 0) breite_alt = merker_lies(breite, 0);
	ereignis_tiefe++; v = schluessel != SKRIPT_ALLE && eintraege[e].schluessel == SKRIPT_ALLE;	/* Block ohne Nummer: sie ist die erste Angabe */
	for (ergebnis = k->sonst; e >= 0 && !abgebrochen; e = eintraege[e].naechster - 1) {
		if (eintraege[e].einmal) { uint8_t *const da = eigene[eintraege[e].einmal - 1].p; if (*da) continue; *da = 1; }
		for (i = 0; i < eintraege[e].parameter; i++) stapel[sp + i] = v && !i ? schluessel : i - v < anzahl ? w[i - v] : 0;
		if (skript_protokoll_an() && !protokoll_leise(art)) { if (eintraege[e].schluessel == SKRIPT_ALLE || !skript_ereignisarten[art].nummer) skript_protokoll(dateien[eintraege[e].datei], eintraege[e].zeile, "bei %s", skript_ereignisnamen[art]); else skript_protokoll(dateien[eintraege[e].datei], eintraege[e].zeile, "bei %s %d", skript_ereignisnamen[art], (int)eintraege[e].schluessel); }
		sp += eintraege[e].parameter; ergebnis = lauf(e, eintraege[e].parameter);
		if (k->ergebnis && ergebnis != k->sonst) break;	/* der erste Block, der etwas anderes sagt, gilt */
	}
	if (abgebrochen) ergebnis = k->sonst;
	ereignis_tiefe--;
	if (breite >= 0) merker_setze(breite, 0, breite_alt);
	ergebnis_text[0] = 0; if (ergebnis >= SKRIPT_TEXT) snprintf(ergebnis_text, sizeof(ergebnis_text), "%s", skript_text(ergebnis));
	arena_n = ereignis_tiefe ? arena_alt : 0; laufzeile = zeile_alt; if (!ereignis_tiefe) abgebrochen = 0;
	return 1;
}
const struct skript_truhe *skript_truhe(int nr) { return nr < truhe_n ? &truhen[nr] : NULL; }

/* ---------- fuer das Neuladen im laufenden Spiel (neuladen.c): alles, was ein geladenes Abenteuer hier hinterlaesst ----------
 * Nicht dabei: die Streutabelle der festen Namen (haengt nicht am Abenteuer), der Zustand eines laufenden Ereignisses (beim Neuladen laeuft keins)
 * und meldung (die braucht neuladen.c nach einem Fehler) */
const struct abenteuer_zustand *skript_zustand(void)
{
	static const struct abenteuer_zustand z[] = {
		ZUSTAND(code), ZUSTAND(code_n), ZUSTAND(code_max), ZUSTAND(eintraege), ZUSTAND(eintrag_n), ZUSTAND(eintrag_max),
		ZUSTAND(funktionen), ZUSTAND(funktion_n), ZUSTAND(aliase), ZUSTAND(alias_n), ZUSTAND(konstanten), ZUSTAND(konstante_n),
		ZUSTAND(ressourcen), ZUSTAND(ressource_n), ZUSTAND(rdateien), ZUSTAND(rdatei_n), ZUSTAND(texte), ZUSTAND(text_n), ZUSTAND(dateien), ZUSTAND(datei_n), ZUSTAND(datei_erste),
		ZUSTAND(truhen), ZUSTAND(truhe_n), ZUSTAND(eigene), ZUSTAND(eigen_n), ZUSTAND(eigen_zusatz), ZUSTAND(dungeons), ZUSTAND(dungeon_n), ZUSTAND(titel),
		ZUSTAND(beginn), ZUSTAND(beginn_da), ZUSTAND(beginn_q), ZUSTAND(wege), ZUSTAND(weg_n), ZUSTAND(orte), ZUSTAND(ort_n),
		ZUSTAND(gegenstaende), ZUSTAND(gegenstaende_skript), ZUSTAND(gegenstand_n), ZUSTAND(gegenstand_skript_n), ZUSTAND(kuerzel), ZUSTAND(kuerzel_gesetzt),
		ZUSTAND(begleiter), ZUSTAND(begleiter_n), ZUSTAND(monster), ZUSTAND(monster_n), ZUSTAND(landwege), ZUSTAND(landweg_n),
		ZUSTAND(stellen), ZUSTAND(stelle_n), ZUSTAND(gebaeude), ZUSTAND(gebaeude_n), ZUSTAND(eigene_dungeons), ZUSTAND(eigener_dungeon_n),
		ZUSTAND(rufe), ZUSTAND(ruf_n), ZUSTAND(platzstellen), ZUSTAND(platzstelle_n), ZUSTAND(funktion_alt), ZUSTAND(alias_alt), ZUSTAND(eintrag_alt), ZUSTAND(truhe_alt), ZUSTAND(weg_alt),
		ZUSTAND(fassung), ZUSTAND(intern_frei), ZUSTAND(version), ZUSTAND(version_da), ZUSTAND(stufe), ZUSTAND(stufe_da), ZUSTAND(nutzungen), ZUSTAND(nutzung_n), ZUSTAND(im_platz), ZUSTAND(im_befehl), ZUSTAND(mehr_n),
		ZUSTAND(ereignis_streu), ZUSTAND(ereignis_max), ZUSTAND(ereignis_zahl), ZUSTAND(herkunft_nr),
		ZUSTAND(textnamen), ZUSTAND(textname_n), ZUSTAND(textordner), ZUSTAND(textordner_n),	/* sprache nicht: die gewaehlte gilt auch nach dem Neuladen */
		ZUSTAND_ENDE
	};
	return z;
}
