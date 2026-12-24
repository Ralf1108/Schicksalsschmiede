/*
 * daten.c - Staedte, Dungeons und Kaempfe eines Abenteuers aus JSON-Dateien
 *
 * Autoren schreiben JSON, das Spiel kennt nur seine Formate von 1992. Hier entstehen sie beim Laden im Speicher:
 * Stadt .DAT (Plan, Gebaeude) und .LTX (Texte), Dungeon .DNG (Karte), .DDT (Kaempfe, Tueren, Treppen) und .DTX (Name).
 * Jeder Fehler nennt Datei und Zeile und beendet das Spiel, damit nie halbe Daten gelten.
 */
#include <ctype.h>
#include <dirent.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

#include "v302de.h"
#include "skript.h"
#include "abenteuer.h"
#include "daten.h"
#include "seg002.h"

/* Plaetze, die das Spiel fuer die Tabellen eines Dungeons und einer Stadt hat (seg120.c, seg028.c) */
#define KAEMPFE_MAX 44
#define TUEREN_MAX 44
#define TREPPEN_MAX 19
#define GEBAEUDE_MAX 149
#define STADTTEXT_MAX 5400			/* der laengste des Originals hat 5413 Bytes */

static char datei[64], meldung[700];
static jmp_buf sprung;

static void fehler(int zeile, const char *muster, ...)
{
	va_list a; const int n = snprintf(meldung, sizeof(meldung), "%s, Zeile %d: ", datei, zeile);
	va_start(a, muster); vsnprintf(meldung + n, sizeof(meldung) - (size_t)n, muster, a); va_end(a); skript_mit_umlauten(meldung + n, sizeof(meldung) - (size_t)n);
	longjmp(sprung, 1);
}
/* Hinweise: was die Sprache erlaubt, das Spiel von heute aber noch nicht kann. Es nimmt dann einen Ersatz, die Pruefung nennt ihn */
static struct { char datei[64], text[240]; int zeile; } dhinweise[64]; static int dhinweis_n;
static void hinweis(int zeile, const char *muster, ...)
{
	char z[240]; va_list a; int i;
	va_start(a, muster); vsnprintf(z, sizeof(z), muster, a); va_end(a); skript_mit_umlauten(z, sizeof(z));
	for (i = 0; i < dhinweis_n; i++) if (dhinweise[i].zeile == zeile && !strcmp(dhinweise[i].datei, datei) && !strcmp(dhinweise[i].text, z)) return;
	if (dhinweis_n == 64) return;
	snprintf(dhinweise[dhinweis_n].datei, sizeof(dhinweise[0].datei), "%s", datei); snprintf(dhinweise[dhinweis_n].text, sizeof(dhinweise[0].text), "%s", z); dhinweise[dhinweis_n++].zeile = zeile;
}
const char *daten_hinweis(int i, const char **datei, int *zeile) { if (i >= dhinweis_n) return NULL; *datei = dhinweise[i].datei; *zeile = dhinweise[i].zeile; return dhinweise[i].text; }
static void *platz(size_t n) { void *q = calloc(n ? n : 1, 1); if (!q) abort(); return q; }

/* ==================== JSON ==================== */
enum { OBJEKT, LISTE, TEXT, ZAHL, SONST };
static const char *const artname[] = { "ein Objekt { }", "eine Liste [ ]", "ein Text \"...\"", "eine ganze Zahl", "true, false oder null" };
struct wert { int art, zeile, zahl, anzahl; char *name, *text; struct wert *kind, *weiter; };	/* name = Schluessel im Objekt, ohne Umlaute */

static const char *p;
static int zeile, tiefe;
static void luecke(void) { for (; *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'; p++) if (*p == '\n') zeile++; }

static void kommentar(void) { if (!strncmp(p, "//", 2) || !strncmp(p, "/*", 2) || *p == '#') fehler(zeile, "JSON kennt keine Kommentare, dafür gibt es \"notiz\": \"...\""); }
static char *zeichenkette(void)
{
	char *z, *s; const char *e;

	kommentar(); if (*p != '"') fehler(zeile, "hier fehlt ein Text in Anführungszeichen");
	for (e = ++p; *e && *e != '"' && *e != '\n'; e++) if (*e == '\\' && e[1]) e++;
	if (*e != '"') fehler(zeile, "Text endet nicht, es fehlt \"");
	z = s = platz((size_t)(e - p) + 1);
	while (p < e) {
		if (*p != '\\') { *s++ = *p++; continue; }
		p++;
		if (*p == 'u') {	/* ein Zeichen der Form ä */
			unsigned int c = 0; int i;
			for (i = 1; i < 5; i++) {
				const char q = p[i];
				if (!isxdigit((unsigned char)q)) fehler(zeile, "nach \\u stehen vier Ziffern 0-9, a-f");
				c = c << 4 | (unsigned int)(q <= '9' ? q - '0' : (q | 32) - 'a' + 10);
			}
			if (!c) fehler(zeile, "\\u0000 geht nicht");
			if (c < 0x80) *s++ = (char)c;
			else if (c < 0x800) { *s++ = (char)(0xc0 | c >> 6); *s++ = (char)(0x80 | (c & 63)); }
			else { *s++ = (char)(0xe0 | c >> 12); *s++ = (char)(0x80 | (c >> 6 & 63)); *s++ = (char)(0x80 | (c & 63)); }
			p += 5;
		} else if (*p == '"' || *p == '\\' || *p == '/') *s++ = *p++;
		else if (*p == 'n') { *s++ = '\r'; p++; }	/* Zeilenwechsel im Textfenster */
		else fehler(zeile, "\\%c gibt es hier nicht", *p);
	}
	p = e + 1; return z;
}

static struct wert *lies_wert(void)
{
	struct wert *w = platz(sizeof(*w)), **ende = &w->kind, *k; char auf;

	luecke(); auf = *p; w->zeile = zeile;
	if (++tiefe > 20) fehler(zeile, "zu tief verschachtelt");
	if (auf == '{' || auf == '[') {
		const char zu = auf == '{' ? '}' : ']';
		w->art = auf == '{' ? OBJEKT : LISTE; p++; luecke();
		if (*p == zu) p++;
		else for (;;) {
			char *n = NULL; int z;
			luecke(); z = zeile;
			if (auf == '{') {
				n = zeichenkette(); skript_ohne_umlaute(n); luecke();
				if (*p != ':') fehler(zeile, "nach \"%s\" fehlt :", n);
				p++;
				for (k = w->kind; k; k = k->weiter) if (!strcmp(k->name, n)) fehler(z, "\"%s\" gibt es schon in Zeile %d", n, k->zeile);
			}
			k = lies_wert(); k->name = n; *ende = k; ende = &k->weiter; w->anzahl++; luecke();
			if (*p == zu) { p++; break; }
			if (*p != ',') fehler(zeile, "hier fehlt , oder %c", zu);
			p++; luecke(); if (*p == zu) fehler(zeile, "nach dem letzten Eintrag darf kein , stehen");
		}
	} else if (auf == '"') { w->art = TEXT; w->text = zeichenkette(); }
	else if (auf == '-' || isdigit((unsigned char)auf)) {
		char *e; const long z = strtol(p, &e, 10);
		if (e == p || *e == '.' || *e == 'e' || *e == 'E' || z < -99999 || z > 99999) fehler(zeile, "hier geht nur eine ganze Zahl");
		w->art = ZAHL; w->zahl = (int)z; p = e;
	} else if (!strncmp(p, "true", 4) || !strncmp(p, "null", 4)) { w->art = SONST; p += 4; }
	else if (!strncmp(p, "false", 5)) { w->art = SONST; p += 5; }
	else if (!*p) fehler(zeile, "die Datei endet zu früh");
	else { kommentar(); fehler(zeile, "das ist kein JSON: %.10s", p); }
	tiefe--; return w;
}
static struct wert *lies_json(const char *text)
{
	struct wert *w;

	p = text; zeile = 1; tiefe = 0; if (!strncmp(p, "\xef\xbb\xbf", 3)) p += 3;
	w = lies_wert(); luecke();
	if (*p) fehler(zeile, "nach dem Ende steht noch etwas: %.10s", p);
	if (w->art != OBJEKT) fehler(1, "die Datei muss mit { beginnen");
	return w;
}
static void weg(struct wert *w) { while (w) { struct wert *n = w->weiter; weg(w->kind); free(w->name); free(w->text); free(w); w = n; } }

/* ---------- Zugriff ---------- */
static void art(const struct wert *w, int a) { if (w->art != a) fehler(w->zeile, "%s%shier gehört %s hin", w->name ? w->name : "", w->name ? ": " : "", artname[a]); }
/* Nur diese Schluessel gibt es, Tippfehler sollen auffallen. "notiz" geht immer */
static void schluessel(const struct wert *o, const char *liste)
{
	const struct wert *k; char s[80], l[300];

	art(o, OBJEKT); snprintf(l, sizeof(l), " %s ", liste);
	for (k = o->kind; k; k = k->weiter) {
		snprintf(s, sizeof(s), " %s ", k->name);
		if (strcmp(s, " notiz ") && !strstr(l, s)) fehler(k->zeile, "\"%s\" gibt es hier nicht. Möglich: %s", k->name, liste);
	}
}
static int gibt(const struct wert *o, const char *n) { const struct wert *k; for (k = o->kind; k; k = k->weiter) if (!strcmp(k->name, n)) return 1; return 0; }
static struct wert *feld(const struct wert *o, const char *n, int a)	/* NULL = fehlt */
{
	struct wert *k; for (k = o->kind; k; k = k->weiter) if (!strcmp(k->name, n)) { art(k, a); return k; }
	return NULL;
}
static struct wert *muss(const struct wert *o, const char *n, int a) { struct wert *k = feld(o, n, a); if (!k) fehler(o->zeile, "hier fehlt \"%s\"", n); return k; }
static int zahl(const struct wert *o, const char *n, int von, int bis, int sonst)	/* sonst < von: Pflicht */
{
	const struct wert *k = sonst < von ? muss(o, n, ZAHL) : feld(o, n, ZAHL);

	if (!k) return sonst;
	if (k->zahl < von || k->zahl > bis) fehler(k->zeile, "%s: %d bis %d", n, von, bis);
	return k->zahl;
}
static int auswahl(const struct wert *k, const char *const *liste)	/* Platz in der Liste */
{
	char z[300] = "", t[80]; int i;

	art(k, TEXT); snprintf(t, sizeof(t), "%s", k->text); skript_ohne_umlaute(t);
	for (i = 0; liste[i]; i++) if (!strcmp(t, liste[i])) return i;
	for (i = 0; liste[i]; i++) { strcat(z, i ? ", " : ""); strcat(z, liste[i]); }
	fehler(k->zeile, "\"%.60s\" gibt es nicht. Möglich: %s", k->text, z); return 0;
}
static const char *const richtung[] = { "nord", "ost", "sued", "west", NULL };
static int blick(const struct wert *o, const char *n) { return auswahl(muss(o, n, TEXT), richtung); }
static int benannt(const struct wert *k, const char *vorsatz, const char *wort)	/* Monster und Gegenstaende heissen wie im Skript, vorsatz.name */
{
	char z[100]; int32_t w;

	art(k, TEXT); snprintf(z, sizeof(z), "%s", k->text); skript_ohne_umlaute(z);
	if (strncmp(z, vorsatz, strlen(vorsatz)) || z[strlen(vorsatz)] != '.') {	/* wie im Skript: mit der Gruppe davor */
		char mit[100]; int32_t v; snprintf(mit, sizeof(mit), "%s.%s", vorsatz, z);
		if (skript_fester_name(mit, &v) || skript_eigener_name(mit, &v)) fehler(k->zeile, "%s: \"%.60s\" heißt wie im Skript \"%s\"", wort, k->text, mit);
		fehler(k->zeile, "%s \"%.60s\" gibt es nicht. Hier steht ein Name mit %s. davor, alle Namen stehen in namen.md", wort, k->text, vorsatz);
	}
	if (!skript_fester_name(z, &w) && !skript_eigener_name(z, &w)) fehler(k->zeile, "%s \"%.60s\" gibt es nicht, alle Namen stehen in namen.md", wort, k->text);
	if (!w) fehler(k->zeile, "%s: hier fehlt ein Name", wort);
	return (int)w;
}

/* ---------- Ausgabe ---------- */
struct puffer { uint8_t *b; int n, platz; };
static void raus(struct puffer *z, int b)
{
	if (z->n == z->platz) { z->b = realloc(z->b, (size_t)(z->platz = 2 * z->platz + 256)); if (!z->b) abort(); }
	z->b[z->n++] = (uint8_t)b;
}
static void wort(struct puffer *z, int w) { raus(z, w); raus(z, w >> 8); }
static void viele(struct puffer *z, int b, int n) { while (n-- > 0) raus(z, b); }
static void dazu(struct puffer *z, const struct puffer *q) { int i; for (i = 0; i < q->n; i++) raus(z, q->b[i]); free(q->b); }
static void fest(struct puffer *z, const char *s) { do raus(z, *s); while (*s++); }	/* schon im Zeichensatz des Spiels */
static void schrift(struct puffer *z, const struct wert *k)
{
	char s[900]; int n;

	const char *t, *f;
	art(k, TEXT); t = skript_textverweis(k->text, &f); if (f) fehler(k->zeile, "%s", f);
	if (!t && skript_texte_da()) hinweis(k->zeile, "Text direkt in der Datei. Er gehört nach texte_de.json oder namen.json, hier steht dann \"texte.name\" oder \"namen.name\"");
	n = skript_schrift(t ? t : k->text, s, sizeof(s));
	if (n == -1) fehler(k->zeile, "ein Zeichen in diesem Text kennt das Spiel nicht: %.40s", k->text);
	if (n < 0 || n > 420) fehler(k->zeile, "der Text passt in kein Fenster, höchstens 420 Zeichen");
	fest(z, s);
}

static struct { char name[80]; struct puffer z; } fertig[2 * 52 + 3 * 15 + 1 + 15 + 9 * 16 + 4 * 64];	/* + 15 Wandsaetze, 16 Bildersaetze von Staedten, 64 eigene Aussehen von Haeusern */
static int fertig_n, ersetzen;	/* ersetzen: die Staedte neu, nach einem Wechsel der Sprache */
static void ablegen(const char *name, const char *endung, struct puffer z)
{
	char n[80]; int i;

	snprintf(n, sizeof(n), "%s.%s", name, endung);
	for (i = 0; i < fertig_n; i++) if (!strcmp(fertig[i].name, n)) { if (ersetzen) fertig[i].z = z; return; }	/* zwei Orte mit demselben Plan */
	if (fertig_n == (int)(sizeof(fertig) / sizeof(fertig[0]))) fehler(0, "zu viele Bilder und Pläne, höchstens 64 eigene Aussehen von Häusern");
	strcpy(fertig[fertig_n].name, n); fertig[fertig_n++].z = z;
}
static struct { int nummer, zeile, feld, selbst; char datei[64], name[64]; struct fight k; } kaempfe[257];	/* selbst: die Nummer hat das Spiel vergeben, der Name zaehlt */
static int kampf_n;

/* Ein Plan aus 16 Texten mit 16 Zeichen */
static void plan16(const struct wert *l, char z[16][17])
{
	const struct wert *k; int y = 0;

	art(l, LISTE); if (l->anzahl != 16) fehler(l->zeile, "ein Plan hat 16 Zeilen, hier sind es %d", l->anzahl);
	for (k = l->kind; k; k = k->weiter, y++) {
		art(k, TEXT); if (strlen(k->text) != 16) fehler(k->zeile, "eine Zeile des Plans hat 16 Zeichen, hier sind es %d", (int)strlen(k->text));
		strcpy(z[y], k->text);
	}
}
static int planzeile(const struct wert *l, int y) { const struct wert *k = l->kind; while (y--) k = k->weiter; return k->zeile; }

/* ==================== Kaempfe ==================== */
static int hat(const struct wert *o, const char *n) { const struct wert *k = o->kind; while (k && strcmp(k->name, n)) k = k->weiter; return k != NULL; }
static const char *const kampfblick[] = { "ost", "sued", "west", "nord", NULL };	/* im Kampf zaehlt das Spiel anders */
static void brettfeld(const struct wert *k, int8_t *x, int8_t *y, int8_t *b)
{
	if (k->art == TEXT || (!hat(k, "x") && !hat(k, "y") && !hat(k, "blick"))) { *x = *y = -1; *b = 0; return; }	/* den Platz sucht pruefung.c aus */
	*x = (int8_t)zahl(k, "x", 0, 23, -1); *y = (int8_t)zahl(k, "y", 0, 23, -1); *b = (int8_t)auswahl(muss(k, "blick", TEXT), kampfblick);
}
/* "kampfplatz": Nummer 1 bis 251 oder ein Name, "kampfplätze.dungeon_raum". Ohne Angabe ein passender: im Dungeon ein Raum, sonst Gelaende. Beide kennen eine Aufstellung aus dem Original */
static int kampfplatz(const struct wert *q, int dungeon)
{
	const struct wert *k; char z[100]; int32_t w;
	for (k = q->kind; k && strcmp(k->name, "kampfplatz"); k = k->weiter) { }
	if (!k) return dungeon ? 203 : 209;
	if (k->art == ZAHL) { if (k->zahl < 1 || k->zahl > 251) fehler(k->zeile, "kampfplatz: 1 bis 251 oder ein Name wie kampfplätze.dungeon_raum"); return k->zahl; }
	art(k, TEXT); snprintf(z, sizeof(z), "%s", k->text); skript_ohne_umlaute(z);
	if (strncmp(z, "kampfplaetze.", 13) || !skript_fester_name(z, &w)) fehler(k->zeile, "kampfplatz \"%.60s\" gibt es nicht. Möglich: eine Nummer von 1 bis 251 oder ein Name mit kampfplätze. davor, alle stehen in namen.md", k->text);
	return (int)w;
}
/* Kaempfe mit "name": im Skript kaempfe.name. Die Nummer darf dann fehlen, das Spiel nimmt die kleinste freie.
   Gelesen schon vor dem Skript, denn dort stehen die Namen */
static struct { char name[64], datei[64]; int nummer, selbst, zeile; } kampfnamen[257]; static int kampfname_n;
static void kampfname(const struct wert *q, char *z)	/* z[64], "" = der Kampf hat keinen Namen */
{
	const struct wert *const k = feld(q, "name", TEXT); z[0] = 0; if (!k) return;
	if (!*k->text || strlen(k->text) > 40 || strspn(k->text, "abcdefghijklmnopqrstuvwxyz0123456789_\xc3\xa4\xb6\xbc\x9f") != strlen(k->text)) fehler(k->zeile, "name: der Name eines Kampfs besteht aus kleinen Buchstaben, Ziffern und _, nicht \"%.60s\"", k->text);
	snprintf(z, 64, "%s", k->text); skript_ohne_umlaute(z);
}
static int kampfnummer(const struct wert *q, const char *name, int *selbst)
{
	int i, n; *selbst = 0;
	if (gibt(q, "nummer")) return zahl(q, "nummer", 1, 257, 0);
	if (!*name) fehler(q->zeile, "ein Kampf braucht einen \"name\", im Skript heißt er dann kämpfe.name, oder eine \"nummer\" von 1 bis 257");
	*selbst = 1;
	for (i = 0; i < kampfname_n; i++) if (!strcmp(kampfnamen[i].name, name)) return kampfnamen[i].nummer;
	for (n = 1; n < 257; n++) { for (i = 0; i < kampf_n && kaempfe[i].nummer != n; i++) { } if (i == kampf_n) break; }	/* nur in Tests ohne Skript */
	return n;
}
static void ein_kampf(const struct wert *q, int dungeon)
{
	struct fight f; const struct wert *l, *k; char name[64]; int i, j, selbst, nummer;

	kampfname(q, name); nummer = kampfnummer(q, name, &selbst);

	memset(&f, 0, sizeof(f)); snprintf(f.name, sizeof(f.name), "KAMPF%d", nummer);
	for (i = 0; i < kampf_n; i++) if (kaempfe[i].nummer == nummer) fehler(q->zeile, "Kampf %d gibt es schon in %s, Zeile %d", nummer, kaempfe[i].datei, kaempfe[i].zeile);
	f.scenario_id = (int16_t)kampfplatz(q, dungeon);
	l = muss(q, "gegner", LISTE); if (!l->anzahl || l->anzahl > 20) fehler(l->zeile, "gegner: 1 bis 20");
	for (i = 0, k = l->kind; k; k = k->weiter, i++) {
		if (k->art != TEXT) schluessel(k, "art x y blick runde");
		f.enemies[i].monster_id = (int8_t)benannt(k->art == TEXT ? k : muss(k, "art", TEXT), "monster", "monster");
		brettfeld(k, &f.enemies[i].x, &f.enemies[i].y, &f.enemies[i].viewdir); f.enemies[i].round_appear = k->art == TEXT ? 0 : (int8_t)zahl(k, "runde", 0, 100, 0);
		for (j = 0; j < i; j++) if (f.enemies[i].x >= 0 && f.enemies[j].x == f.enemies[i].x && f.enemies[j].y == f.enemies[i].y && f.enemies[j].round_appear == f.enemies[i].round_appear) fehler(k->zeile, "auf %d,%d steht schon ein Gegner", f.enemies[i].x, f.enemies[i].y);
	}
	l = feld(q, "helden", LISTE); for (i = 0; !l && i < 7; i++) f.heroes[i].x = -1;
	if (l && l->anzahl != 7) fehler(l->zeile, "helden: genau 7 Plätze, hier sind es %d", l->anzahl);
	for (i = 0, k = l ? l->kind : NULL; k; k = k->weiter, i++) {
		schluessel(k, "x y blick"); muss(k, "x", ZAHL); brettfeld(k, &f.heroes[i].x, &f.heroes[i].y, &f.heroes[i].viewdir);
		for (j = 0; j < i; j++) if (f.heroes[j].x == f.heroes[i].x && f.heroes[j].y == f.heroes[i].y) fehler(k->zeile, "auf %d,%d steht schon ein Held", f.heroes[i].x, f.heroes[i].y);
		for (j = 0; j < 20; j++) if (f.enemies[j].monster_id && !f.enemies[j].round_appear && f.enemies[j].x == f.heroes[i].x && f.enemies[j].y == f.heroes[i].y) fehler(k->zeile, "auf %d,%d steht schon ein Gegner", f.heroes[i].x, f.heroes[i].y);
	}
	i = 0;
	if ((l = feld(q, "beute", LISTE))) {
		if (l->anzahl > 30) fehler(l->zeile, "beute: höchstens 30 Gegenstände");
		for (k = l->kind; k; k = k->weiter) f.loot[i++] = (int16_t)benannt(k, "gegenstaende", "gegenstand");
	}
	for (j = 0; j < 20; j++) {	/* dazu die Beute eigener Monster aus dem Skript (beute im Block monster) */
		const struct skript_monster *const m = f.enemies[j].monster_id ? skript_monster((uint8_t)f.enemies[j].monster_id) : NULL; int b;
		for (b = 0; m && b < m->beute_n; b++) { if (i == 30) fehler(q->zeile, "beute: mit der Beute der Monster mehr als 30 Gegenstände"); f.loot[i++] = (int16_t)m->beute[b]; }
	}
	if ((l = feld(q, "geld", OBJEKT))) {
		schluessel(l, "dukaten silber heller"); f.ducats = (int16_t)zahl(l, "dukaten", 0, 3000, 0); f.silver = (int16_t)zahl(l, "silber", 0, 30000, 0); f.heller = (int16_t)zahl(l, "heller", 0, 30000, 0);
	}
	kaempfe[kampf_n].nummer = nummer; kaempfe[kampf_n].zeile = q->zeile; kaempfe[kampf_n].feld = 0; kaempfe[kampf_n].selbst = selbst; strcpy(kaempfe[kampf_n].name, name); strcpy(kaempfe[kampf_n].datei, datei); kaempfe[kampf_n++].k = f;
}
#define KAMPF_SCHLUESSEL "name nummer kampfplatz gegner helden beute geld"
static void nur_kaempfe(const struct wert *d)
{
	const struct wert *k;
	schluessel(d, "kaempfe"); for (k = muss(d, "kaempfe", LISTE)->kind; k; k = k->weiter) { schluessel(k, KAMPF_SCHLUESSEL); ein_kampf(k, 0); }
}

/* ==================== Dungeon ==================== */
static char karte[16][16][17];
/* Felder mit Namen: "felder": { "h": "harun", "t": { "name": "tor", "art": "tür" }, "0,5,2": "spinnen" }.
   Links ein Buchstabe, der im Plan steht (darunter liegt ein Gang oder die genannte Art), oder die Lage: Ebene,x,y, in der Stadt x,y.
   Im Plan ist jedes Feld ein Zeichen, damit er ein Bild bleibt. In "art" steht dafür ein Wort. Hieß bis 0.9 "marken" mit "feld" für die Art */
static const struct { const char *wort, *zeige; char zeichen; } feldwoerter[] = {
	{ "gang", "gang", '.' }, { "tuer", "tür", 'D' }, { "saeule", "säule", 'B' }, { "truhe", "truhe", 'C' }, { "geheimwand", "geheimwand", 'G' }, { "treppe_hinab", "treppe_hinab", 'v' }, { "treppe_hinauf", "treppe_hinauf", '^' },
	{ "ausgang", "ausgang", '^' }, { "ausgang_hinab", "ausgang_hinab", 'v' } };	/* Treppe, die aus dem Dungeon fuehrt: ohne tore und ohne Zeile im Skript */
static struct { char name[64]; int feld, zeile; char wirkt; } marken[200]; static int marken_n;	/* wirkt: 1 = setzt im Plan eine Tür, Truhe …, 2 = Ausgang */
static int lage_lesen(const char *t, int stadt_, int plaene, int *w)	/* "0,5,2", in der Stadt und im Dungeon mit einer Ebene "5,2"; 1 = eine Lage */
{
	int n = 0; const char *p = t;
	for (;;) { if (*p < '0' || *p > '9') return 0; w[n] = 0; while (*p >= '0' && *p <= '9') { w[n] = w[n] * 10 + *p++ - '0'; if (w[n] > 99) return 0; } n++; if (*p != ',' || n == 3) break; p++; while (*p == ' ') p++; }
	if (*p || !(n == 2 && (stadt_ || plaene == 1)) && !(n == 3 && !stadt_)) return 0;
	if (n == 2) { w[2] = w[1]; w[1] = w[0]; w[0] = 0; }
	return 1;
}
static void marken_einlesen(const struct wert *d, char (*plan_)[17], int plaene, int stadt_, const char *erlaubt)
{
	const struct wert *l, *k; int i, y;

	marken_n = 0;
	if ((l = feld(d, "marken", OBJEKT))) fehler(l->zeile, "marken heißt jetzt felder, die Art steht dort in art statt in feld: \"k\": {\"name\": \"kiste\", \"art\": \"truhe\"}");
	for (k = (l = feld(d, "felder", OBJEKT)) ? l->kind : NULL; k; k = k->weiter) {
		const char *name, *unten = "gang"; char *p, zeichen[2] = "."; int n = 0, lage[3], ist_lage, raus_ = 0;
		if (!strcmp(k->name, "notiz")) continue;
		ist_lage = lage_lesen(k->name, stadt_, plaene, lage);
		if (!ist_lage && (strlen(k->name) != 1 || !((k->name[0] >= 'a' && k->name[0] <= 'z') || (k->name[0] >= '0' && k->name[0] <= '9')) || strchr(stadt_ ? "abcd" : "v", k->name[0])))
			fehler(k->zeile, "felder: links steht ein kleiner Buchstabe oder eine Ziffer aus dem Plan, außer %s, oder die Lage wie \"%s\", nicht \"%s\"", stadt_ ? "a, b, c und d" : "v", stadt_ || plaene == 1 ? "5,2" : "0,5,2", k->name);
		if (k->art == OBJEKT) { schluessel(k, "name art"); name = muss(k, "name", TEXT)->text; if (feld(k, "art", TEXT)) unten = feld(k, "art", TEXT)->text; } else { art(k, TEXT); name = k->text; }
		{	/* das Wort zum Zeichen im Plan */
			char w[40], liste[200] = ""; size_t f; int gefunden = 0;
			snprintf(w, sizeof(w), "%s", unten); skript_ohne_umlaute(w);
			for (f = 0; f < sizeof(feldwoerter) / sizeof(*feldwoerter); f++) if (strchr(erlaubt, feldwoerter[f].zeichen)) {
				if (!strcmp(w, feldwoerter[f].wort)) { gefunden = 1; zeichen[0] = feldwoerter[f].zeichen; raus_ = !strncmp(w, "ausgang", 7); }
				snprintf(liste + strlen(liste), sizeof(liste) - strlen(liste), "%s%s", *liste ? ", " : "", feldwoerter[f].zeige);
			}
			if (!gefunden) fehler(k->zeile, "felder: art ist eins dieser Wörter: %s, nicht \"%.40s\"", liste, unten);
			unten = zeichen;
		}
		if (!*name || strlen(name) > 40 || strspn(name, "abcdefghijklmnopqrstuvwxyz0123456789_\xc3\xa4\xb6\xbc\x9f") != strlen(name)) fehler(k->zeile, "felder: ein Name besteht aus kleinen Buchstaben, Ziffern und _, nicht \"%.60s\"", name);
		if (marken_n == 200) fehler(k->zeile, "felder: höchstens 200");
		if (ist_lage) {
			char *const z = &plan_[lage[0] * 16 + lage[2]][lage[1]];
			if (lage[0] >= plaene || lage[1] > 15 || lage[2] > 15) fehler(k->zeile, "felder: das Feld %s gibt es nicht", k->name);
			if (*z == '#') fehler(k->zeile, "felder: %s liegt in einer Wand", k->name);
			if (unten[0] != '.') *z = unten[0];
			snprintf(marken[marken_n].name, sizeof(marken[0].name), "%s", name); skript_ohne_umlaute(marken[marken_n].name);
			marken[marken_n].feld = stadt_ ? lage[1] << 8 | lage[2] : lage[0] << 12 | lage[1] << 8 | lage[2];
			marken[marken_n].zeile = k->zeile; marken[marken_n].wirkt = raus_ ? 2 : unten[0] != '.';
			for (i = 0; i < marken_n; i++) if (!strcmp(marken[i].name, marken[marken_n].name)) fehler(k->zeile, "felder: den Namen %s gibt es schon", name);
			marken_n++; continue;
		}
		for (i = 0; i < plaene; i++) for (y = 0; y < 16; y++) while ((p = strchr(plan_[i * 16 + y], k->name[0]))) {
			const int x = (int)(p - plan_[i * 16 + y]); *p = unten[0]; if (n++ || marken_n == 200) fehler(k->zeile, "felder: %s steht mehrmals im Plan, ein Buchstabe ist genau ein Feld", k->name);
			snprintf(marken[marken_n].name, sizeof(marken[0].name), "%s", name); skript_ohne_umlaute(marken[marken_n].name); marken[marken_n].feld = stadt_ ? x << 8 | y : i << 12 | x << 8 | y;
			marken[marken_n].zeile = k->zeile; marken[marken_n].wirkt = raus_ ? 2 : unten[0] != '.';
			for (i = 0; i < marken_n; i++) if (!strcmp(marken[i].name, marken[marken_n].name)) fehler(k->zeile, "felder: den Namen %s gibt es schon", name);
			i = marken[marken_n++].feld >> 12; if (stadt_) i = 0;
		}
		if (!n) fehler(k->zeile, "felder: %s steht nicht im Plan", k->name);
	}
}
/* Nennt die Karte den Namen anderswo, etwa "feld": "kiste"? Dann wirkt das Feld. Der Block felder selbst zählt nicht */
static int genannt(const struct wert *w, const char *name)
{
	const struct wert *k;
	for (k = w->kind; k; k = k->weiter) {
		if (k->name && !strcmp(k->name, "felder") && w->art == OBJEKT) continue;
		if (k->art == TEXT) { char z[80]; snprintf(z, sizeof(z), "%s", k->text); skript_ohne_umlaute(z); if (!strcmp(z, name)) return 1; }
		if ((k->art == OBJEKT || k->art == LISTE) && genannt(k, name)) return 1;
	}
	return 0;
}
static int ebenen;
struct ort3 { int e, x, y; };
static struct ort3 feld3(const struct wert *o, const char *n)	/* [ebene, x, y] oder der Name aus felder */
{
	const struct wert *l, *k; int i = 0, w[3]; struct ort3 f;

	for (k = o->kind; k && strcmp(k->name, n); k = k->weiter) { }
	if (k && k->art == TEXT) {	/* Name aus felder */
		char z[80]; snprintf(z, sizeof(z), "%s", k->text); skript_ohne_umlaute(z);
		for (i = 0; i < marken_n; i++) if (!strcmp(marken[i].name, z)) { f.e = marken[i].feld >> 12; f.x = marken[i].feld >> 8 & 15; f.y = marken[i].feld & 15; return f; }
		fehler(k->zeile, "%s: das Feld \"%.60s\" steht nicht in felder", n, k->text);
	}
	l = muss(o, n, LISTE); i = 0;

	if (l->anzahl != 3 && !(l->anzahl == 2 && ebenen == 1)) fehler(l->zeile, ebenen == 1 ? "%s: [x, y] oder [Ebene, x, y]" : "%s: [Ebene, x, y]", n);
	if (l->anzahl == 2) w[i++] = 0;	/* nur eine Ebene: [x, y] */
	for (k = l->kind; k; k = k->weiter) { art(k, ZAHL); w[i++] = k->zahl; }
	if (w[0] < 0 || w[0] >= ebenen || w[1] < 0 || w[1] > 15 || w[2] < 0 || w[2] > 15) fehler(l->zeile, "%s: das Feld %d,%d,%d gibt es nicht", n, w[0], w[1], w[2]);
	f.e = w[0]; f.x = w[1]; f.y = w[2]; return f;
}
static char zeichen(struct ort3 f) { return karte[f.e][f.y][f.x]; }
static int stelle(struct ort3 f, int b) { return f.e << 12 | f.x << 8 | b << 4 | f.y; }
static const struct wert *eintrag(const struct wert *l, struct ort3 f)	/* der Eintrag zu diesem Feld */
{
	const struct wert *k; for (k = l ? l->kind : NULL; k; k = k->weiter) if (stelle(feld3(k, "feld"), 0) == stelle(f, 0)) return k;
	return NULL;
}
static void nur_auf(const struct wert *l, const char *schluessel_, const char *erlaubt, const char *was)
{
	const struct wert *k;

	for (k = l ? l->kind : NULL; k; k = k->weiter) schluessel(k, schluessel_);
	for (k = l ? l->kind : NULL; k; k = k->weiter) {
		const struct ort3 f = feld3(k, "feld");
		if (!strchr(erlaubt, zeichen(f))) fehler(k->zeile, "auf Feld %d,%d,%d steht in der Karte %s", f.e, f.x, f.y, was);
		if (eintrag(l, f) != k) fehler(k->zeile, "dieses Feld hat schon einen Eintrag");
	}
}
/* Tuerwerte: die Sprache erlaubt 0 bis 255, das Spiel liest ein Byte mit Vorzeichen (struct dungeon_door, int8_t).
   Ueber 127 waere es negativ und die Tuer ginge immer auf, deshalb 127: Einschlagen schafft dann keine Gruppe, Schloss und Foramen kaum jemand */
static int tuerwert(const struct wert *t, const char *name)
{
	const int w = t ? zahl(t, name, 0, 255, 0) : 0;
	if (w <= 127) return w;
	hinweis(t->zeile, "Tür: %s %d, das Spiel rechnet höchstens mit 127 und nimmt 127. %s", name, w, !strcmp(name, "einschlagen") ? "So viel Körperkraft haben zwei Helden nie, einschlagen geht also nicht" : "Die Probe gelingt dann fast nie");
	return 127;
}

static const int schritt4[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };	/* nord, ost, sued, west */
static void dungeon(const struct wert *d, const char *name)
{
	static const char *const boden = "#.DBCG"; static const uint8_t bodenwert[] = { 0xf0, 0x01, 0x11, 0x70, 0x80, 0xa0 };	/* Bit 0: beleuchtet */
	const struct wert *k, *l, *treppen, *tore, *tueren;
	struct puffer dng = { 0 }, kl = { 0 }, tl = { 0 }, sl = { 0 }, ddt = { 0 }, dtx = { 0 }; struct ort3 f; int n = 0;

	schluessel(d, "name ebenen marken felder treppen tore tueren kaempfe"); l = muss(d, "ebenen", LISTE); ebenen = l->anzahl;
	if (ebenen < 1 || ebenen > 15) fehler(l->zeile, "ebenen: 1 bis 15");
	for (k = l->kind; k; k = k->weiter) plan16(k, karte[n++]);
	marken_einlesen(d, &karte[0][0], ebenen, 0, ".DBCGv^");
	nur_auf(treppen = feld(d, "treppen", LISTE), "feld bild ziel zielblick", "v^", "keine Treppe (v oder ^)");
	nur_auf(tore = feld(d, "tore", LISTE), "feld bild", "v^", "keine Treppe (v oder ^)");
	nur_auf(tueren = feld(d, "tueren", LISTE), "feld einschlagen schloss foramen", "D", "keine Tür (D)");
	for (f.e = 0, k = l->kind; k; k = k->weiter, f.e++) {
		for (f.y = 0; f.y < 16; f.y++) for (f.x = 0; f.x < 16; f.x++) {
			const char c = zeichen(f); const char *const b = strchr(boden, c);
			if (c == 'v' || c == '^') {
				const struct wert *const t = eintrag(treppen, f), *const u = eintrag(tore, f); int a = 0, i, b = -1;
				for (i = 0; i < marken_n; i++) if (marken[i].wirkt == 2 && marken[i].feld == (f.e << 12 | f.x << 8 | f.y)) a = 1;
				if (a && t) fehler(t->zeile, "Ebene %d, Feld %d,%d ist in felder ein Ausgang und führt aus dem Dungeon. Eine Treppe zu einer anderen Ebene hat die art treppe_hinauf oder treppe_hinab", f.e, f.x, f.y);
				if (!a && !t == !u) fehler(planzeile(k, f.y), "Ebene %d, Feld %d,%d: eine Treppe braucht einen Eintrag in treppen (zu einer anderen Ebene) oder in felder die art ausgang (hinaus)", f.e, f.x, f.y);
				if (a && !u) {	/* das Bild zeigt zum Gang davor */
					for (i = 0; i < 4 && b < 0; i++) { const int x = f.x + schritt4[i][0], y = f.y + schritt4[i][1]; if (x >= 0 && x < 16 && y >= 0 && y < 16 && karte[f.e][y][x] != '#') b = i; }
					if (b < 0) fehler(planzeile(k, f.y), "Ebene %d, Feld %d,%d: der Ausgang ist eingemauert, neben ihm liegt kein Gang", f.e, f.x, f.y);
				} else b = blick(t ? t : u, "bild");
				raus(&dng, (c == 'v' ? 0x30 : 0x40) | b);
			} else if (b) raus(&dng, bodenwert[b - boden]);
			else fehler(planzeile(k, f.y), "Ebene %d, Feld %d,%d: das Zeichen %c gibt es nicht. Möglich: # . D v ^ B C G", f.e, f.x, f.y, c);
			if (c == 'D') {	/* auch ohne Angaben noetig, sonst laesst sich die Tuer nicht oeffnen */
				const struct wert *const t = eintrag(tueren, f);
				wort(&tl, stelle(f, 0)); raus(&tl, tuerwert(t, "einschlagen")); raus(&tl, tuerwert(t, "schloss")); raus(&tl, tuerwert(t, "foramen"));
			}
		}
		viele(&dng, 0, 64);
	}
	if (tl.n > TUEREN_MAX * 5) fehler(l->zeile, "höchstens %d Türen in einem Dungeon", TUEREN_MAX);
	if ((l = feld(d, "kaempfe", LISTE))) {
		for (k = l->kind; k; k = k->weiter) {
			schluessel(k, KAMPF_SCHLUESSEL " feld flucht fluchtblick ap"); ein_kampf(k, 1);
			for (l = k->kind; l && strcmp(l->name, "feld"); l = l->weiter) { }
			if (!l) { schluessel(k, KAMPF_SCHLUESSEL); continue; }	/* ohne Feld: nur aus dem Skript */
			kaempfe[kampf_n - 1].feld = 1; f = feld3(k, "feld"); if (zeichen(f) != '.') fehler(k->zeile, "feld: hier ist kein Gang");
			wort(&kl, stelle(f, 0)); wort(&kl, kaempfe[kampf_n - 1].nummer);
			if (!gibt(k, "flucht")) {	/* ohne Angabe: zurueck auf das Feld, von dem die Gruppe kam (DNG_fight) */
				if (gibt(k, "fluchtblick")) fehler(k->zeile, "fluchtblick ohne flucht: entweder beide oder keins, dann flieht die Gruppe auf das Feld, von dem sie kam");
				for (n = 0; n < 4; n++) wort(&kl, 0xffff);
			} else {
				const struct ort3 von = f; int b = -1;
				f = feld3(k, "flucht"); if (zeichen(f) != '.') fehler(k->zeile, "flucht: hier ist kein Gang");
				if (f.e == von.e) b = f.x == von.x && f.y == von.y - 1 ? 0 : f.y == von.y && f.x == von.x + 1 ? 1 : f.x == von.x && f.y == von.y + 1 ? 2 : f.y == von.y && f.x == von.x - 1 ? 3 : -1;
				if (gibt(k, "fluchtblick")) b = blick(k, "fluchtblick");	/* ohne Angabe: weg vom Kampf, wenn flucht ein Nachbarfeld ist */
				else if (b < 0) fehler(k->zeile, "fluchtblick fehlt: flucht ist kein Nachbarfeld des Kampfs, wohin die Gruppe dann schaut, sagt fluchtblick");
				for (n = 0; n < 4; n++) wort(&kl, stelle(f, b));
			}
			wort(&kl, zahl(k, "ap", 0, 30000, 0));
		}
		if (kl.n > KAEMPFE_MAX * 14) fehler(feld(d, "kaempfe", LISTE)->zeile, "höchstens %d Kämpfe in einem Dungeon", KAEMPFE_MAX);
	}
	if (treppen && treppen->anzahl > TREPPEN_MAX) fehler(treppen->zeile, "höchstens %d Treppen in einem Dungeon", TREPPEN_MAX);
	for (k = treppen ? treppen->kind : NULL; k; k = k->weiter) {
		const struct ort3 z = feld3(k, "ziel");
		f = feld3(k, "feld"); if (zeichen(z) == '#') fehler(k->zeile, "ziel: dort ist eine Wand");
		if (abs(z.e - f.e) != 1) fehler(k->zeile, "ziel: eine Treppe führt genau eine Ebene höher oder tiefer");
		wort(&sl, stelle(f, 0)); raus(&sl, z.x | (z.e > f.e ? 0x80 : 0)); raus(&sl, z.y | blick(k, "zielblick") << 4);
	}
	viele(&kl, 0xff, 2); viele(&tl, 0xff, 2); viele(&tl, 0, 3); viele(&sl, 0xff, 2); viele(&sl, 0, 2);
	wort(&ddt, kl.n); wort(&ddt, kl.n + tl.n); dazu(&ddt, &kl); dazu(&ddt, &tl); dazu(&ddt, &sl); schrift(&dtx, muss(d, "name", TEXT));
	ablegen(name, "DNG", dng); ablegen(name, "DDT", ddt); ablegen(name, "DTX", dtx);
}

/* ==================== Stadt ==================== */
/* Vorhandene Laeden mit ihren Preisen und Waren, ohne die von Thorwal. Jedes Gebaeude bekommt einen eigenen. */
static const uint8_t v_kneipe[] = { 13, 20, 22, 30, 38, 44, 59, 70, 75, 86, 0 }, v_heiler[] = { 7, 10, 11, 17, 20, 25, 27, 0 },
	v_kraemer[] = { 19, 24, 29, 33, 41, 46, 50, 56, 60, 73, 82, 86, 0 }, v_waffen[] = { 17, 31, 47, 55, 61, 71, 76, 88, 0 }, v_kraeuter[] = { 13, 18, 27, 37, 51, 54, 72, 75, 0 },
	v_herberge[] = { 12, 14, 18, 27, 31, 44, 49, 56, 66, 70, 0 }, v_schmied[] = { 9, 11, 12, 19, 26, 27, 30, 33, 37, 0 };
static const char *const gebaeudeart[] = { "kneipe", "heiler", "kraemer", "waffenhaendler", "kraeuterhaendler", "herberge", "schmied", "tempel", "sonder", "markt", "wegweiser", NULL };
enum { A_TEMPEL = 7, A_SONDER, A_MARKT, A_WEGWEISER };
static const struct { int ortsart; const uint8_t *vorrat; } bau[] = { { 3, v_kneipe }, { 4, v_heiler }, { 5, v_kraemer }, { 5, v_waffen }, { 5, v_kraeuter }, { 7, v_herberge }, { 8, v_schmied },
	{ 2, NULL }, { 17, NULL }, { 9, NULL }, { 12, NULL } };	/* LOCTYPE_... */
static const char *const goetter[] = { "praios", "rondra", "efferd", "travia", "boron", "hesinde", "firun", "phex", "peraine", "ingerimm", "rahja", "swafnir", "ifirn", NULL };
static const uint8_t tempel[] = { 61, 11, 13, 8, 62, 63, 18, 9, 12, 22, 64, 7, 23 };
static const int schritt[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };

static struct { const struct wert *g; int art, nr, text, form, satz; } haeuser[52];	/* A..Z Gebaeude, dahinter a..z Wohnhaeuser */
static int hnr(char c) { return c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? 26 + c - 'a' : -1; }
static char plan[16][17];
static char letzter_ordner[4200];

/* ==================== Gebaeudearten: allgemein/gebaeudearten.json ==================== */
/* Eine Art ist "wie" eine feste Art (oder wohnhaus) und hat ein Aussehen: eines der vier Haeuser des Spiels
   (aussehen.steinhaus ...) oder eigene Bilder in bilder/gebaeude/<ordner>/HOUSEn_00.png. Die Form n nimmt das Spiel
   aus dem Dateinamen, die vier Formen sind fast gleich gross */
#define WOHNHAUS (-2)
static const char *const formname[] = { "steinhaus", "blockhaus", "fachwerk", "ziegeldach", NULL };
static struct gart { char name[64], ordner[64]; int basis, form, zeile, benutzt; } *garten; static int garten_n;
static void aussehen_lesen(const struct wert *k, int *form, char *ordner)	/* form 1..4, ordner "" = Bilder des Spiels */
{
	char t[80]; int i, n = 0; FILE *f;

	art(k, TEXT); snprintf(t, sizeof(t), "%s", k->text); skript_ohne_umlaute(t); ordner[0] = 0;
	if (!strncmp(t, "aussehen.", 9)) {
		for (i = 0; formname[i] && strcmp(t + 9, formname[i]); i++) { }
		if (!formname[i]) fehler(k->zeile, "aussehen: \"%.40s\" gibt es nicht. Häuser des Spiels: aussehen.steinhaus, aussehen.blockhaus, aussehen.fachwerk, aussehen.ziegeldach, oder der Name eines Ordners in bilder/gebaeude/", k->text);
		*form = i + 1; return;
	}
	if (!*t || strlen(t) > 40 || strspn(t, "abcdefghijklmnopqrstuvwxyz0123456789_") != strlen(t))
		fehler(k->zeile, "aussehen: der Name eines Ordners in bilder/gebaeude/ (kleine Buchstaben ohne Umlaute, Ziffern und _) oder aussehen.steinhaus, aussehen.blockhaus, aussehen.fachwerk, aussehen.ziegeldach, nicht \"%.40s\"", k->text);
	snprintf(ordner, 64, "%s", t); *form = 0;
	if (!letzter_ordner[0]) { *form = 1; return; }	/* Probe ohne Ordner */
	for (i = 1; i <= 4; i++) {
		char pfad[4400]; snprintf(pfad, sizeof(pfad), "%s/bilder/gebaeude/%s/HOUSE%d_00.png", letzter_ordner, t, i);
		if ((f = fopen(pfad, "rb"))) { fclose(f); if (!*form) *form = i; n++; }
	}
	if (!n) fehler(k->zeile, "aussehen %s: in bilder/gebaeude/%s fehlen die Bilder, sie heißen wie die eines Hauses des Spiels, etwa HOUSE3_00.png bis HOUSE3_19.png", t, t);
	if (n > 1) fehler(k->zeile, "aussehen %s: in bilder/gebaeude/%s liegen Bilder mehrerer Häuser (HOUSE1_ … HOUSE4_), ein Aussehen hat nur eines", t, t);
}
static void gebaeudearten_lesen(const struct wert *d)
{
	const struct wert *k; int i;

	free(garten); garten = NULL; garten_n = 0;
	art(d, OBJEKT);
	for (k = d->kind; k; k = k->weiter) {
		struct gart *g; char z[80];
		if (!strcmp(k->name, "notiz")) continue;
		snprintf(z, sizeof(z), "%s", k->name); skript_ohne_umlaute(z);
		if (!*z || strlen(z) > 40 || strspn(z, "abcdefghijklmnopqrstuvwxyz0123456789_") != strlen(z)) fehler(k->zeile, "gebäudearten: ein Name aus kleinen Buchstaben, Ziffern und _, nicht \"%.40s\"", k->name);
		for (i = 0; i < garten_n; i++) if (!strcmp(garten[i].name, z)) fehler(k->zeile, "gebäudearten: %s gibt es schon", k->name);
		garten = realloc(garten, (size_t)(garten_n + 1) * sizeof(*garten)); if (!garten) abort();
		g = &garten[garten_n++]; memset(g, 0, sizeof(*g)); snprintf(g->name, sizeof(g->name), "%s", z); g->zeile = k->zeile;
		schluessel(k, "wie aussehen");
		{	const struct wert *const w = muss(k, "wie", TEXT); char t[40]; snprintf(t, sizeof(t), "%s", w->text); skript_ohne_umlaute(t);
			g->basis = !strcmp(t, "wohnhaus") ? WOHNHAUS : auswahl(w, gebaeudeart);
			if (g->basis == A_MARKT || g->basis == A_WEGWEISER || g->basis == A_TEMPEL) fehler(w->zeile, "gebäudearten: %s hat kein eigenes Aussehen, nur Häuser haben eines", t);
		}
		g->form = 1; if (feld(k, "aussehen", TEXT)) aussehen_lesen(feld(k, "aussehen", TEXT), &g->form, g->ordner);
	}
}
static const struct gart *gart_suche(const struct wert *k)	/* "gebaeudearten.x" oder NULL, wenn eine feste Art dasteht */
{
	char t[80]; int i;
	art(k, TEXT); snprintf(t, sizeof(t), "%s", k->text); skript_ohne_umlaute(t);
	if (strncmp(t, "gebaeudearten.", 14)) return NULL;
	for (i = 0; i < garten_n; i++) if (!strcmp(garten[i].name, t + 14)) { garten[i].benutzt = 1; return &garten[i]; }
	fehler(k->zeile, "art: %.60s gibt es nicht, eigene Arten stehen in allgemein/gebaeudearten.json", k->text); return NULL;
}
const char *daten_gebaeudeart_unbenutzt(int i, int *zeile) { if (i >= garten_n) return NULL; *zeile = garten[i].zeile; return garten[i].benutzt ? "" : garten[i].name; }

/* Eigene Aussehen je Stadt: welche Ordner, und welches Feld zeigt welchen */
static struct saussehen { char datei[64], ordner[DATEN_AUSSEHEN_MAX][64]; int n; signed char form[DATEN_AUSSEHEN_MAX], feld[16][16]; } *saussehen; static int saussehen_n;
static const struct saussehen *aussehen_der_stadt(const char *datei) { int i; for (i = 0; datei && i < saussehen_n; i++) if (!strcmp(saussehen[i].datei, datei)) return &saussehen[i]; return NULL; }
int daten_aussehen_anzahl(const char *datei) { const struct saussehen *const a = aussehen_der_stadt(datei); return a ? a->n : 0; }
const char *daten_aussehen_ordner(const char *datei, int satz) { const struct saussehen *const a = aussehen_der_stadt(datei); return a && satz >= 0 && satz < a->n ? a->ordner[satz] : NULL; }
int daten_aussehen_form(const char *datei, int satz) { const struct saussehen *const a = aussehen_der_stadt(datei); return a && satz >= 0 && satz < a->n ? a->form[satz] : -1; }
int daten_aussehen_feld(const char *datei, int x, int y) { const struct saussehen *const a = aussehen_der_stadt(datei); return a && x >= 0 && x < 16 && y >= 0 && y < 16 ? a->feld[y][x] : -1; }
int daten_aussehen_benutzt(const char *ordner)
{
	int i, k;
	for (i = 0; i < garten_n; i++) if (garten[i].benutzt && !strcmp(garten[i].ordner, ordner)) return 1;
	for (i = 0; i < saussehen_n; i++) for (k = 0; k < saussehen[i].n; k++) if (!strcmp(saussehen[i].ordner[k], ordner)) return 1;
	return 0;
}
static int strasse(int x, int y)
{
	char c; if (x < 0 || x > 15 || y < 0 || y > 15) return 0;
	c = plan[y][x]; return c == '.' || (c >= 'A' && c <= 'Z' && haeuser[hnr(c)].g && haeuser[hnr(c)].art == A_MARKT);
}
static int tuer(const struct wert *g, int x, int y)	/* Richtung zur Strasse, -1 = keine */
{
	static const int folge[4] = { 2, 1, 3, 0 }; int i, t;

	if (g && feld(g, "tuer", TEXT)) {
		t = auswahl(feld(g, "tuer", TEXT), richtung); if (strasse(x + schritt[t][0], y + schritt[t][1])) return t;
		fehler(g->zeile, "%s auf Feld %d,%d: vor der Tür ist keine Straße", g->name, x, y);
	}
	for (i = 0; i < 4; i++) if (strasse(x + schritt[folge[i]][0], y + schritt[folge[i]][1])) return folge[i];
	return -1;
}
/* Bildersatz je Stadt: "häuser": "ordner" im Stadtplan. Die Bilddateien der Stadt (HOUSE1.NVF ...) kommen zuerst aus diesem Unterordner */
static struct { char datei[64], ordner[64]; } *stadtbilder; static int stadtbild_n;
const char *daten_stadtbilder(const char *datei) { int i; for (i = 0; datei && i < stadtbild_n; i++) if (!strcmp(stadtbilder[i].datei, datei)) return stadtbilder[i].ordner; return NULL; }

static void stadt(const struct wert *d, const char *name, const char *titel)
{
	static const char *const boden = ".,~", *const haus = "abcd"; static const uint8_t bodenwert[] = { 0x00, 0xb0, 0xa0 };
	int anzahl[16] = { 0 }, texte = 1, x, y, i, n, weiser = 0; const struct wert *k, *l, *pl; struct puffer dat = { 0 }, orte = { 0 }, ltx = { 0 };
	struct saussehen sa; memset(&sa, 0, sizeof(sa)); memset(sa.feld, -1, sizeof(sa.feld)); snprintf(sa.datei, sizeof(sa.datei), "%s", name);

	if (feld(d, "bilder", TEXT)) fehler(feld(d, "bilder", TEXT)->zeile, "bilder heißt im Stadtplan jetzt häuser: \"häuser\": \"%.40s\"", feld(d, "bilder", TEXT)->text);
	schluessel(d, "plan marken felder gebaeude haustuer geruechte haeuser"); pl = muss(d, "plan", LISTE); plan16(pl, plan); marken_einlesen(d, plan, 1, 1, "."); memset(haeuser, 0, sizeof(haeuser)); fest(&ltx, titel);
	if ((l = feld(d, "gebaeude", OBJEKT))) for (k = l->kind; k; k = k->weiter) {
		if (!strcmp(k->name, "notiz")) continue;
		const struct gart *g; const int klein = k->name[0] >= 'a' && k->name[0] <= 'z';
		if (strlen(k->name) != 1 || hnr(k->name[0]) < 0 || strchr("abcd", k->name[0])) fehler(k->zeile, "gebaeude: ein Großbuchstabe von A bis Z für ein Gebäude, ein kleiner von e bis z für ein Wohnhaus mit eigenem Aussehen, nicht \"%s\"", k->name);
		if (feld(k, "haus", ZAHL)) fehler(feld(k, "haus", ZAHL)->zeile, "haus heißt jetzt aussehen: \"aussehen\": \"aussehen.%s\"", formname[(feld(k, "haus", ZAHL)->zahl - 1) & 3]);
		schluessel(k, klein ? "art aussehen tuer notiz" : "art name aussehen tuer gott nummer"); i = hnr(k->name[0]); haeuser[i].g = k; haeuser[i].nr = -1; haeuser[i].form = 1; haeuser[i].satz = -1;
		{	char ordner[64] = "";
			if ((g = gart_suche(muss(k, "art", TEXT)))) { haeuser[i].art = g->basis; haeuser[i].form = g->form; snprintf(ordner, sizeof(ordner), "%s", g->ordner); }
			else if (klein) { char t[40]; snprintf(t, sizeof(t), "%s", feld(k, "art", TEXT)->text); skript_ohne_umlaute(t); if (strcmp(t, "wohnhaus")) fehler(feld(k, "art", TEXT)->zeile, "%s: ein kleiner Buchstabe ist ein Wohnhaus, art ist wohnhaus oder eine eigene Art mit \"wie\": \"wohnhaus\"", k->name); haeuser[i].art = WOHNHAUS; }
			else {
				char t[40]; snprintf(t, sizeof(t), "%s", feld(k, "art", TEXT)->text); skript_ohne_umlaute(t);
				haeuser[i].art = !strcmp(t, "wohnhaus") ? WOHNHAUS : auswahl(feld(k, "art", TEXT), gebaeudeart);
			}
			if (klein != (haeuser[i].art == WOHNHAUS)) fehler(k->zeile, klein ? "%s: ein kleiner Buchstabe ist ein Wohnhaus, diese Art ist keins" : "%s: ein Wohnhaus hat einen kleinen Buchstaben von e bis z", k->name);
			if (feld(k, "aussehen", TEXT)) { if (haeuser[i].art == A_TEMPEL || haeuser[i].art == A_MARKT || haeuser[i].art == A_WEGWEISER) fehler(feld(k, "aussehen", TEXT)->zeile, "%s: nur Häuser haben ein Aussehen", k->name); aussehen_lesen(feld(k, "aussehen", TEXT), &haeuser[i].form, ordner); }
			if (ordner[0]) {	/* eigene Bilder: ein Satz je Ordner in dieser Stadt */
				for (n = 0; n < sa.n && strcmp(sa.ordner[n], ordner); n++) { }
				if (n == sa.n) { if (n == DATEN_AUSSEHEN_MAX) fehler(k->zeile, "höchstens %d eigene Aussehen in einer Stadt", DATEN_AUSSEHEN_MAX); snprintf(sa.ordner[n], 64, "%s", ordner); sa.form[n] = (signed char)(haeuser[i].form - 1); sa.n++; }
				haeuser[i].satz = n;
			}
		}
		if (klein && feld(d, "felder", OBJEKT) && gibt(feld(d, "felder", OBJEKT), k->name)) fehler(k->zeile, "%s steht schon unter felder, ein Buchstabe hat nur eine Bedeutung", k->name);
		for (y = 0; y < 16 && !strchr(plan[y], k->name[0]); y++) { }
		if (y == 16) fehler(k->zeile, "das Gebäude %s steht nicht im Plan", k->name);
	}
	for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) {
		const char c = plan[y][x]; const char *b; int a, t;
		if ((b = strchr(boden, c))) { raus(&dat, bodenwert[b - boden]); continue; }
		if ((b = strchr(haus, c))) { t = tuer(NULL, x, y); raus(&dat, (0x20 + 0x20 * (int)(b - haus)) | (t < 0 ? 0 : t)); continue; }
		i = hnr(c); if (i < 0 || !haeuser[i].g) fehler(planzeile(pl, y), "Feld %d,%d: das Zeichen %c gibt es nicht. Boden: . , ~  Wohnhäuser: a b c d, oder e bis z unter \"gebaeude\"  Gebäude: A bis Z, erklärt unter \"gebaeude\"", x, y, c);
		k = haeuser[i].g; a = haeuser[i].art; sa.feld[y][x] = (signed char)haeuser[i].satz;
		if (a == WOHNHAUS) { t = tuer(k, x, y); raus(&dat, (0x20 * haeuser[i].form) | (t < 0 ? 0 : t)); continue; }	/* wie a bis d, ohne Eintrag in der Ortsliste */
		wort(&orte, x << 8 | y); raus(&orte, bau[a].ortsart);
		if (a == A_MARKT) { raus(&dat, 0); raus(&orte, 1); wort(&orte, 0); continue; }
		if ((t = tuer(k, x, y)) < 0) fehler(k->zeile, "%s auf Feld %d,%d: daneben ist keine Straße", k->name, x, y);
		if (a == A_WEGWEISER) { raus(&dat, 0xc0); weiser++; raus(&orte, zahl(k, "nummer", 1, 99, weiser)); wort(&orte, (x + schritt[t][0]) << 8 | t << 4 | (y + schritt[t][1])); continue; }
		raus(&dat, (a == A_TEMPEL ? 0x10 : 0x20 * haeuser[i].form) | t);	/* Form 1..4 aus dem Aussehen */
		if (haeuser[i].nr < 0) {	/* mehrere Felder mit demselben Buchstaben sind dasselbe Gebaeude */
			if (a == A_TEMPEL) haeuser[i].nr = tempel[auswahl(muss(k, "gott", TEXT), goetter)];
			else if (a == A_SONDER) haeuser[i].nr = zahl(k, "nummer", 1, 255, ++anzahl[a]);	/* das Skript nennt das Gebaeude beim Namen, die Nummer zaehlt das Spiel selbst */
			else {
				for (n = 0; bau[a].vorrat[n]; n++) { }
				if (anzahl[a] == n) fehler(k->zeile, "höchstens %d von der Art %s in einer Stadt", n, gebaeudeart[a]);
				haeuser[i].nr = bau[a].vorrat[anzahl[a]++];
			}
			schrift(&ltx, muss(k, "name", TEXT)); haeuser[i].text = texte++;
		}
		raus(&orte, haeuser[i].nr); wort(&orte, haeuser[i].text);
	}
	if (orte.n > GEBAEUDE_MAX * 6) fehler(pl->zeile, "höchstens %d Felder mit Gebäuden", GEBAEUDE_MAX);
	viele(&dat, 0, 64); dazu(&dat, &orte); viele(&dat, 0xff, 6);
	if ((l = feld(d, "haustuer", LISTE))) {
		if (l->anzahl != 2) fehler(l->zeile, "haustuer: genau zwei Texte, wenn jemand da ist und wenn nicht");
		for (k = l->kind; k; k = k->weiter) schrift(&ltx, k);
	} else { fest(&ltx, "NIEMAND \x99" "FFNET."); fest(&ltx, "NIEMAND \x99" "FFNET."); }
	if ((l = feld(d, "geruechte", LISTE)) && (l->anzahl < 1 || l->anzahl > 10)) fehler(l->zeile, "geruechte: 1 bis 10");
	for (i = 0, k = NULL; i < 10; i++) {	/* das Spiel wuerfelt immer aus zehn */
		if (!l) { fest(&ltx, "HEUTE GIBT ES NICHTS NEUES."); continue; }
		k = k && k->weiter ? k->weiter : l->kind; schrift(&ltx, k);
	}
	if ((k = feld(d, "haeuser", TEXT))) {
		for (i = 0; k->text[i]; i++) if (!islower((unsigned char)k->text[i]) && !isdigit((unsigned char)k->text[i]) && k->text[i] != '_') fehler(k->zeile, "häuser: der Name eines Unterordners, nur Kleinbuchstaben, Ziffern und _");
		if (!i || i >= 64) fehler(k->zeile, "häuser: der Name eines Unterordners");
		if (daten_stadtbilder(name)) goto fertig_bilder;
		stadtbilder = realloc(stadtbilder, (size_t)(stadtbild_n + 1) * sizeof(*stadtbilder)); if (!stadtbilder) abort();
		snprintf(stadtbilder[stadtbild_n].datei, 64, "%s", name); snprintf(stadtbilder[stadtbild_n++].ordner, 64, "%s", k->text);
	}
fertig_bilder:
	{	struct saussehen *z = (struct saussehen *)aussehen_der_stadt(name);
		if (!z) { saussehen = realloc(saussehen, (size_t)(saussehen_n + 1) * sizeof(*saussehen)); if (!saussehen) abort(); z = &saussehen[saussehen_n++]; }
		*z = sa;
	}
	if (ltx.n > STADTTEXT_MAX) fehler(d->zeile, "zu viel Text in der Stadt: %d Zeichen, höchstens %d. Sind es weniger als zehn Gerüchte, zählen sie mehrfach", ltx.n, STADTTEXT_MAX);
	ablegen(name, "DAT", dat); ablegen(name, "LTX", ltx);
}

/* ==================== Laden ==================== */
/* Feste Ordner im Abenteuer, oben liegt nur start.abt, weitere Skripte in skripte/ (skript.c):
   orte/ Karten (Stadtplaene, Dungeons), allgemein/ Texte, Namen, Ressourcen, Kaempfe, andere/ Loesung und Tests, meta/ was die Werkzeuge schreiben */
const char *daten_ordner(const char *name)	/* name ohne .json */
{
	static const char *const fest[][2] = { { "namen", "allgemein" }, { "ressourcen", "allgemein" }, { "kaempfe", "allgemein" }, { "gebaeudearten", "allgemein" }, { "loesung", "andere" }, { "tests", "andere" }, { "versionen", "meta" }, { "nutzung", "meta" } }; size_t i;
	if (!strncmp(name, "texte_", 6)) return "allgemein";
	for (i = 0; i < sizeof(fest) / sizeof(*fest); i++) if (!strcmp(name, fest[i][0])) return fest[i][1];
	return "orte";
}
const char *daten_json_pfad(const char *name)	/* "orte/dorf.json", "allgemein/namen.json": so heisst die Datei in Meldungen */
{
	static char z[4][80]; static int i; i = (i + 1) % 4;
	snprintf(z[i], sizeof(z[i]), "%s/%s.json", daten_ordner(name), name); return z[i];
}
static char *inhalt(const char *ordner, const char *name)	/* NULL = gibt es nicht */
{
	char pfad[4400], *t; FILE *f; long n;

	snprintf(datei, sizeof(datei), "%s", daten_json_pfad(name)); snprintf(pfad, sizeof(pfad), "%s/%s", ordner, datei);
	if (!(f = fopen(pfad, "rb"))) return NULL;
	fseek(f, 0, SEEK_END); n = ftell(f); rewind(f); t = platz((size_t)n + 1); n = (long)fread(t, 1, (size_t)n, f); t[n] = 0; fclose(f); return t;
}
const char *daten_marken(const char *ordner, const char *name, const char *ort)
{
	char *volatile t = NULL; struct wert *volatile w = NULL; const struct wert *l, *k; int i, n = 0;

	if (setjmp(sprung)) return meldung;
	if (!(t = inhalt(ordner, name))) {	/* gleich hier melden, sonst fehlen erst lauter Marken */
		char p[4400]; FILE *f; int oben; snprintf(p, sizeof(p), "%s/%s.json", ordner, name); oben = (f = fopen(p, "rb")) != NULL; if (f) fclose(f);
		snprintf(meldung, sizeof(meldung), "%s fehlt, die Karte von %s%s", datei, ort, oben ? ". Sie liegt im Ordner des Abenteuers, Karten gehören nach orte/" : ""); return meldung;
	}
	w = lies_json(t); if ((l = feld(w, "ebenen", LISTE))) skript_ebenen(ort, l->anzahl);
	if (!feld(w, "marken", OBJEKT) && !feld(w, "felder", OBJEKT)) { weg(w); free(t); return NULL; }	/* marken: meldet marken_einlesen() */
	if ((l = feld(w, "plan", LISTE))) { plan16(l, plan); marken_einlesen(w, plan, 1, 1, "."); }
	else { l = muss(w, "ebenen", LISTE); if (l->anzahl > 15) fehler(l->zeile, "ebenen"); for (k = l->kind; k; k = k->weiter) plan16(k, karte[n++]); marken_einlesen(w, &karte[0][0], n, 0, ".DBCGv^"); }
	for (i = 0; i < marken_n; i++) skript_marke(ort, marken[i].name, marken[i].feld, datei, marken[i].zeile, marken[i].wirkt ? marken[i].wirkt : genannt(w, marken[i].name));
	weg(w); free(t); return NULL;
}
const char *daten_kampfnamen(const char *ordner, const char *name)
{
	char *volatile t = NULL; struct wert *volatile w = NULL; const struct wert *l, *k; int i;

	if (!ordner) { kampfname_n = 0; return NULL; }
	if (setjmp(sprung)) return meldung;
	if (!(t = inhalt(ordner, name))) return NULL;	/* fehlt eine Karte, meldet das daten_marken() */
	w = lies_json(t);
	if ((l = feld(w, "kaempfe", LISTE))) for (k = l->kind; k; k = k->weiter) {
		char z[64]; int nr, da = 0; if (k->art != OBJEKT) continue;	/* den Fehler meldet daten_laden() */
		kampfname(k, z); nr = gibt(k, "nummer") ? zahl(k, "nummer", 1, 257, 0) : 0;
		if (!*z && !nr) continue;
		for (i = 0; *z && i < kampfname_n; i++) if (!strcmp(kampfnamen[i].name, z)) { fehler(k->zeile, "den Kampf %s gibt es schon in %s, Zeile %d", z, kampfnamen[i].datei, kampfnamen[i].zeile); da = 1; }
		if (da || kampfname_n == 257) continue;
		strcpy(kampfnamen[kampfname_n].name, z); snprintf(kampfnamen[kampfname_n].datei, 64, "%s", datei);
		kampfnamen[kampfname_n].nummer = nr; kampfnamen[kampfname_n].selbst = !nr; kampfnamen[kampfname_n++].zeile = k->zeile;
	}
	weg(w); free(t); return NULL;
}
void daten_kampfnummern(void)
{
	int i, k, n = 1;
	for (i = 0; i < kampfname_n; i++) {
		if (!kampfnamen[i].nummer) { for (;; n++) { for (k = 0; k < kampfname_n && kampfnamen[k].nummer != n; k++) { } if (k == kampfname_n) break; } kampfnamen[i].nummer = n; }
		if (kampfnamen[i].name[0]) skript_kampfname(kampfnamen[i].name, kampfnamen[i].nummer, kampfnamen[i].datei, kampfnamen[i].zeile);
	}
}
const char *daten_kampf_name(int nummer, int *selbst)
{
	int i; if (selbst) *selbst = 0;
	for (i = 0; i < kampf_n; i++) if (kaempfe[i].nummer == nummer) { if (selbst) *selbst = kaempfe[i].selbst; return kaempfe[i].name; }
	return "";
}
/* eigene Gegenstandsbilder: erst nach dem Skript, denn erst dann sind die Gegenstaende bekannt */
static struct { char name[60], pfad[4400], datei[200]; int zeile; } gbild[SKRIPT_EIGENE_GEGENSTAENDE]; static int gbild_n;
const char *daten_gegenstandsbild_datei(int i) { return i < gbild_n ? gbild[i].datei : NULL; }
/* icon ressourcen.name im Gegenstand, aus skript.c. Zweimal derselbe Gegenstand: der zweite gilt (die Pruefung liest das Skript mehrmals) */
void daten_icon(const char *gegenstand, const char *datei, const char *pfad, int zeile)
{
	int i;
	for (i = 0; i < gbild_n && strcmp(gbild[i].name, gegenstand); i++) { }
	if (i == gbild_n) { if (gbild_n == SKRIPT_EIGENE_GEGENSTAENDE) return; gbild_n++; }
	snprintf(gbild[i].name, sizeof(gbild[0].name), "%s", gegenstand); snprintf(gbild[i].datei, sizeof(gbild[0].datei), "%s", datei); snprintf(gbild[i].pfad, sizeof(gbild[0].pfad), "%s", pfad); gbild[i].zeile = zeile;
}
const char *daten_gegenstandsbilder(void)
{
	char n[80]; int32_t w; int i; const char *e; const struct skript_gegenstand *g;
	for (i = 0; i < gbild_n; i++) {
		uint8_t *const b = malloc(256), *png; long l; FILE *f; if (!b) abort();
		snprintf(n, sizeof(n), "gegenstaende.%s", gbild[i].name); skript_ohne_umlaute(n);
		if (!skript_eigener_name(n, &w) || !(g = skript_gegenstand(w)) || g->fremd) { snprintf(meldung, sizeof(meldung), "ressourcen.json, Zeile %d: %s gibt es im Skript nicht. Ein Bild bekommen nur Gegenstände aus gegenstand", gbild[i].zeile, n); return meldung; }
		/* die Datei bleibt, wie sie ist: sie reist im Spielstand mit, umgewandelt wird bei jedem Laden neu */
		if (!(f = fopen(gbild[i].pfad, "rb"))) { snprintf(meldung, sizeof(meldung), "ressourcen.json, Zeile %d: %s gibt es nicht", gbild[i].zeile, gbild[i].datei); return meldung; }
		fseek(f, 0, SEEK_END); l = ftell(f); rewind(f);
		if (l <= 0) { fclose(f); snprintf(meldung, sizeof(meldung), "%s: ist leer", gbild[i].datei); return meldung; }
		if (!(png = malloc((size_t)l))) abort(); l = (long)fread(png, 1, (size_t)l, f); fclose(f);
		if ((e = ressourcen_gegenstandsbild(png, (int32_t)l, b))) { snprintf(meldung, sizeof(meldung), "%s: %s", gbild[i].datei, e); return meldung; }
		skript_gegenstandsbild(n + 13, b, png, (int32_t)l);
	}
	return NULL;
}
const char *daten_ressourcen(const char *ordner)	/* nur Namen fuer Dateien und Ordner, {"pistole": "bilder/pistole.png", "wand": "bilder/wand"}. Wofuer, sagt das Skript */
{
	char *volatile t = NULL; struct wert *volatile w = NULL; const struct wert *k; const char *f; char pfad[4400];

	ressourcen_karte(NULL); ressourcen_ordner(ordner); gbild_n = 0;
	if (setjmp(sprung)) return meldung;
	if (!(t = inhalt(ordner, "ressourcen"))) return NULL;
	w = lies_json(t); art(w, OBJEKT);
	for (k = w->kind; k; k = k->weiter) if (strcmp(k->name, "notiz")) {
		char d[200]; int i, ordner_ist; DIR *o; FILE *da;
		art(k, TEXT); snprintf(d, sizeof(d), "%s", k->text); for (i = 0; d[i]; i++) if (d[i] == '\\') d[i] = '/';
		if (!d[0] || d[0] == '/' || strstr(d, "..") || strchr(d, ':')) fehler(k->zeile, "%s: eine Datei oder ein Ordner im Ordner des Abenteuers, zum Beispiel \"bilder/%s.png\"", k->name, k->name);
		while (strlen(d) > 1 && d[strlen(d) - 1] == '/') d[strlen(d) - 1] = 0;
		snprintf(pfad, sizeof(pfad), "%s/%s", ordner, d);
		if ((o = opendir(pfad))) { closedir(o); ordner_ist = 1; }
		else if ((da = fopen(pfad, "rb"))) { fclose(da); ordner_ist = 0; if (strlen(d) < 5 || strcmp(d + strlen(d) - 4, ".png")) fehler(k->zeile, "%s: Bilder sind PNG-Dateien, mit .png am Ende", d); }
		else fehler(k->zeile, "%s gibt es nicht", d);
		if ((f = skript_ressource_datei(k->name, d, ordner, k->zeile, ordner_ist))) fehler(k->zeile, "%s", f);
	}
	weg(w); free(t); return NULL;
}
/* texte_<sprache>.json oder namen.json: {"name": "Text", ...}, jeder Eintrag geht an skript_textname(). *da = 0: die Datei gibt es nicht. Ergebnis: Fehler oder NULL */
const char *daten_texte(const char *ordner, const char *datei, int *da)
{
	char *volatile t = NULL; struct wert *volatile w = NULL; const struct wert *k; const char *f; char name[40];

	*da = 0; snprintf(name, sizeof(name), "%s", datei);
	if (setjmp(sprung)) return meldung;
	if (!(t = inhalt(ordner, name))) return NULL;
	*da = 1; w = lies_json(t); art(w, OBJEKT);
	for (k = w->kind; k; k = k->weiter) if (strcmp(k->name, "notiz")) { art(k, TEXT); if ((f = skript_textname(k->name, k->text, k->zeile))) fehler(k->zeile, "%s", f); }
	weg(w); free(t); return NULL;
}
/* Welche texte. und namen. nennen die JSON-Dateien? Nur gezaehlt, damit die Pruefung keinen als unbenutzt meldet. Fehler meldet erst daten_laden() */
void daten_verweise_zaehlen(const char *ordner)
{
	DIR *d; struct dirent *e; char *t, *p, *q, n[80], o[4400]; const char *f; int k;
	for (k = 0; k < 2; k++) {	/* orte/ und allgemein/ */
	snprintf(o, sizeof(o), "%s/%s", ordner, k ? "allgemein" : "orte");
	if (!(d = opendir(o))) continue;
	while ((e = readdir(d))) {
		const size_t l = strlen(e->d_name);
		if (l < 6 || l > 60 || strcmp(e->d_name + l - 5, ".json") || !strncmp(e->d_name, "texte_", 6) || !strcmp(e->d_name, "namen.json")) continue;
		snprintf(n, sizeof(n), "%.*s", (int)l - 5, e->d_name); if (strcmp(daten_ordner(n), k ? "allgemein" : "orte") || !(t = inhalt(ordner, n))) continue;
		for (p = t; (p = strchr(p, '"')); p = q + 1) {
			if (!(q = strchr(p + 1, '"'))) break;
			if (q - p < 70 && (!strncmp(p + 1, "texte.", 6) || !strncmp(p + 1, "namen.", 6))) { char v[72]; snprintf(v, sizeof(v), "%.*s", (int)(q - p - 1), p + 1); skript_textverweis(v, &f); }
		}
		free(t);
	}
	closedir(d);
	}
}
/* Neue Sprache: die Staedte neu, ihre Haustuer und Geruechte koennen aus texte_<sprache>.json kommen. Wirkt beim naechsten Betreten */
void daten_sprache_neu(void)
{
	int i; char *t; struct wert *w; const struct skript_ort *o; const char *n;
	if (!letzter_ordner[0]) return;
	if (setjmp(sprung)) { ersetzen = 0; fprintf(stderr, "Skript: %s\n", meldung); return; }
	ersetzen = 1;
	for (i = 1; (o = skript_ort(i)); i++) if (o->datei && (t = inhalt(letzter_ordner, o->datei))) { w = lies_json(t); stadt(w, o->datei, o->titel); weg(w); free(t); }
	for (i = 1; (n = skript_dungeondatei(i)); i++) if ((t = inhalt(letzter_ordner, n))) { struct puffer dtx = { 0 }; w = lies_json(t); schrift(&dtx, muss(w, "name", TEXT)); ablegen(n, "DTX", dtx); weg(w); free(t); }	/* nur der Name, dungeon() truege die Kaempfe doppelt ein */
	ersetzen = 0;
}
/* Bilder einer Stadt (oder eines Aussehens) im Unterordner rel als PNG: daraus HOUSE1.NVF ... unter rel/ */
static const char *stadtbilder_bauen(const char *ordner, const char *rel)
{
	static uint8_t alt[65000]; int i;
	for (i = 0; ressourcen_stadtdatei(i); i++) {
		char pfad[4400], d[40], name[200], nvfname[16]; uint8_t *nvf; int32_t l; int nr, n, h; const char *f; FILE *da; struct puffer z;
		snprintf(pfad, sizeof(pfad), "%s/%s/%s_00.png", ordner, rel, ressourcen_stadtdatei(i));
		if (!(da = fopen(pfad, "rb"))) continue;
		fclose(da);
		snprintf(nvfname, sizeof(nvfname), "%s.NVF", ressourcen_stadtdatei(i));
		for (nr = 0; nr <= ARCHIVE_FILE_OUTRO_XMI && !(g_fnames_v302de[nr] && !strcmp(g_fnames_v302de[nr], nvfname)); nr++) { }
		n = 0; if (nr <= ARCHIVE_FILE_OUTRO_XMI && (h = load_archive_file(nr)) != -1) { n = read_archive_file(h, alt, sizeof(alt)); close(h); }
		snprintf(pfad, sizeof(pfad), "%s/%s", ordner, rel);
		f = ressourcen_stadtbilder(pfad, i, alt, n, &nvf, &l, d, sizeof(d));
		if (!f && nvf && l > 64000) { free(nvf); snprintf(d, sizeof(d), "%s_00.png", ressourcen_stadtdatei(i)); f = "und die anderen Bilder dieser Datei ergeben mehr als 64000 Bytes, das Spiel liest nicht mehr. Weniger Farbwechsel in einer Zeile helfen"; }
		if (f) { snprintf(meldung, sizeof(meldung), "%s/%s %s", rel, d, f); return meldung; }
		snprintf(name, sizeof(name), "%s/%s", rel, ressourcen_stadtdatei(i)); z.b = nvf; z.n = z.platz = l; ersetzen = 1; ablegen(name, "NVF", z); ersetzen = 0;
	}
	return NULL;
}
/* Fehler: Meldung als Ergebnis, sonst NULL */
const char *daten_laden_versuch(const char *ordner)
{
	int i; char *t; struct wert *w; const struct skript_ort *o; const char *n;

	snprintf(letzter_ordner, sizeof(letzter_ordner), "%s", ordner);
	if (setjmp(sprung)) return meldung;
	free(garten); garten = NULL; garten_n = 0; saussehen_n = 0;
	if ((t = inhalt(ordner, "gebaeudearten"))) { w = lies_json(t); gebaeudearten_lesen(w); weg(w); free(t); }
	for (i = 1; (o = skript_ort(i)); i++) if (o->datei) {
		if (!(t = inhalt(ordner, o->datei))) { snprintf(meldung, sizeof(meldung), "%s fehlt, der Stadtplan von %s", datei, o->name); return meldung; }
		w = lies_json(t); stadt(w, o->datei, o->titel); weg(w); free(t);
	}
	for (i = 1; (n = skript_dungeondatei(i)); i++) {
		if (!(t = inhalt(ordner, n))) { snprintf(meldung, sizeof(meldung), "%s fehlt, die Karte eines Dungeons", datei); return meldung; }
		w = lies_json(t); dungeon(w, n); weg(w); free(t);
	}
	if ((t = inhalt(ordner, "kaempfe"))) { w = lies_json(t); nur_kaempfe(w); weg(w); free(t); }
	for (i = 1; i <= 15; i++) {	/* eigene Wandbilder als PNG: daraus die Datei des Spiels, welt_dateiname() lenkt im Dungeon dorthin */
		static const char *const satz[3] = { "SHIPSL", "MARBLESL", "STONESL" }; const struct skript_dungeon *const k = skript_dungeon(i);
		char pfad[4400], d[40], name[64]; uint8_t *nvf; int32_t l; const char *f; struct puffer z;
		if (!k || !k->wand) continue;
		snprintf(pfad, sizeof(pfad), "%s/%s", ordner, k->wand);
		if ((f = ressourcen_wandbilder(pfad, k->bilder, &nvf, &l, d, sizeof(d)))) { snprintf(meldung, sizeof(meldung), "%s/%s %s", k->wand, d, f); return meldung; }
		snprintf(name, sizeof(name), "%s/%s", k->wand, satz[(int)k->bilder]); z.b = nvf; z.n = z.platz = l; ersetzen = 1; ablegen(name, "NVF", z); ersetzen = 0;	/* beim Neuladen der neue Stand */
	}
	{	/* Bilder einer Stadt als PNG (HOUSE1_00.png ...) in einem Unterordner: daraus die Dateien des Spiels, welt_dateiname() lenkt in der Stadt dorthin.
		   Ebenso die eigenen Aussehen in bilder/gebaeude/<name>/ (gebaeudearten.json), welt.c lenkt beim Laden eines Satzes dorthin */
		static const char *const wo[2] = { "", "bilder/gebaeude/" }; int s;
		for (s = 0; s < 2; s++) {
			char oben[4400]; DIR *dd; struct dirent *e;
			snprintf(oben, sizeof(oben), "%s/%s", ordner, wo[s]); dd = opendir(oben);
			while (dd && (e = readdir(dd))) {
				char rel[140]; const char *f;
				if (e->d_name[0] == '.' || !strcmp(e->d_name, "quelle") || strlen(e->d_name) > 60) continue;
				snprintf(rel, sizeof(rel), "%s%s", wo[s], e->d_name);
				if ((f = stadtbilder_bauen(ordner, rel))) { closedir(dd); return f; }
			}
			if (dd) closedir(dd);
		}
	}
	return NULL;
}
void daten_laden(const char *ordner) { if (daten_laden_versuch(ordner)) { fprintf(stderr, "Skript: %s\n", meldung); exit(1); } }

/* Das Spiel liest seine Dateien ueber eine Nummer der Laufzeitbibliothek, darum eine namenlose Datei, die sich selbst loescht */
int daten_datei(const char *name, uint32_t *laenge)
{
	int i, h; FILE *f;

	for (i = 0; i < fertig_n && strcmp(fertig[i].name, name); i++) { }
	if (i == fertig_n) return -1;
	if (!(f = tmpfile())) { fprintf(stderr, "Skript: kein Platz fuer eine Zwischendatei (%s)\n", name); exit(1); }
	fwrite(fertig[i].z.b, 1, (size_t)fertig[i].z.n, f); fflush(f); h = dup(fileno(f)); fclose(f); lseek(h, 0, SEEK_SET);
	*laenge = (uint32_t)fertig[i].z.n; return h;
}

const char *daten_eigene(int i, const uint8_t **b, int *n) { if (i >= fertig_n) return NULL; *b = fertig[i].z.b; *n = fertig[i].z.n; return fertig[i].name; }

const uint8_t *daten_kampf(int i, int *nummer) { if (i >= kampf_n) return NULL; *nummer = kaempfe[i].nummer; return (const uint8_t *)&kaempfe[i].k; }

void *daten_kampf_aufstellen(int i) { return i < kampf_n ? &kaempfe[i].k : NULL; }
int daten_kampf_feld(int i) { return kaempfe[i].feld; }
int daten_kampf_zeile(int nummer, const char **wo)
{
	int i; for (i = 0; i < kampf_n; i++) if (kaempfe[i].nummer == nummer) { if (wo) *wo = kaempfe[i].datei; return kaempfe[i].zeile; }
	return 0;
}

#ifdef SKRIPT_PRUEFUNG
const char *daten_probe(const char *was, const char *json)
{
	struct wert *w;

	meldung[0] = 0; fertig_n = kampf_n = 0; strcpy(datei, "probe.json");
	if (setjmp(sprung)) return meldung;
	w = lies_json(json);
	if (!strcmp(was, "stadt")) stadt(w, "probe", "PROBE"); else if (!strcmp(was, "dungeon")) dungeon(w, "probe"); else nur_kaempfe(w);
	weg(w); return meldung;
}
#endif

/* fuer das Neuladen im laufenden Spiel, siehe neuladen.c */
const struct abenteuer_zustand *daten_zustand(void)
{
	static const struct abenteuer_zustand z[] = { ZUSTAND(fertig), ZUSTAND(fertig_n), ZUSTAND(kaempfe), ZUSTAND(kampf_n), ZUSTAND(kampfnamen), ZUSTAND(kampfname_n), ZUSTAND(stadtbilder), ZUSTAND(stadtbild_n),
		ZUSTAND(gbild), ZUSTAND(gbild_n), ZUSTAND(dhinweise), ZUSTAND(dhinweis_n), ZUSTAND(marken), ZUSTAND(marken_n), ZUSTAND(garten), ZUSTAND(garten_n), ZUSTAND(saussehen), ZUSTAND(saussehen_n), ZUSTAND_ENDE };
	return z;
}
