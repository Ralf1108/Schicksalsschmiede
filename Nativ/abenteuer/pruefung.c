/*
 * pruefung.c - prueft ein Abenteuer als Ganzes, gleich nach dem Laden
 *
 * Jede Datei fuer sich haben skript.c und daten.c schon geprueft. Hier geht es um das, was nur zusammen stimmt: Gibt es den
 * Wegweiser, den Kampf, das Feld, die das Skript nennt? Das Spiel ruft das bei jedem Start auf, das Werkzeug abenteuer/pruefen.mjs mit DSA_PRUEFEN.
 * Fehler beenden das Spiel. Hinweise gibt nur das Werkzeug aus: verdaechtig, aber vielleicht gewollt.
 * Karten und Staedte werden so gelesen, wie das Spiel sie sieht. Deshalb gilt dasselbe fuer eigene und fuer Originaldateien.
 */
#include <dirent.h>
#include <fcntl.h>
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
#include "abenteuer.h"
#include "skript.h"
#include "daten.h"
#include "welt.h"
#include "pruefung.h"
#include "seg002.h"
#include "seg027.h"

static int fehler_n, hinweis_n; static char erster[500];	/* erster: der erste Fehler, fuer pruefung_versuch */
static struct { char *text; } *hinweise;

static void melde(int fehler, struct skript_quelle q, const char *muster, va_list a)
{
	char z[500]; int n = 0, i;

	if (q.datei) n = snprintf(z, sizeof(z), q.zeile ? "%s, Zeile %d: " : "%s: ", q.datei, q.zeile);
	vsnprintf(z + n, sizeof(z) - (size_t)n, muster, a); skript_mit_umlauten(z + n, sizeof(z) - (size_t)n);
	if (fehler) { if (!fehler_n++) snprintf(erster, sizeof(erster), "%s", z); fprintf(stderr, "Skript: %s\n", z); return; }
	for (i = 0; i < hinweis_n; i++) if (!strcmp(hinweise[i].text, z)) return;
	hinweise = realloc(hinweise, (size_t)(hinweis_n + 1) * sizeof(*hinweise)); if (!hinweise) abort();
	hinweise[hinweis_n++].text = strcpy(malloc(strlen(z) + 1), z);
}
static void fehler(struct skript_quelle q, const char *muster, ...) { va_list a; va_start(a, muster); melde(1, q, muster, a); va_end(a); }
void pruefung_hinweis(struct skript_quelle q, const char *muster, ...) { va_list a; va_start(a, muster); melde(0, q, muster, a); va_end(a); }
#define hinweis pruefung_hinweis
static struct skript_quelle json(const char *name, int zeile) { static char z[4][64]; static int i; struct skript_quelle q; i = (i + 1) % 4; snprintf(z[i], sizeof(z[i]), "%s", daten_json_pfad(name)); q.datei = z[i]; q.zeile = zeile; return q; }

static int lies(int datei, uint8_t *z, int platz)
{
	const int h = load_archive_file(datei); int n;
	if (h == -1) return 0;
	n = read_archive_file(h, z, (uint16_t)platz); close(h); return n;
}
static int wort(const uint8_t *p) { return p[0] | p[1] << 8; }
static const char *kampftitel(int nummer) { static char z[4][80]; static int i; const char *const n = daten_kampf_name(nummer, NULL); i = (i + 1) % 4; if (*n) snprintf(z[i], sizeof(z[i]), "%s", n); else snprintf(z[i], sizeof(z[i]), "%d", nummer); return z[i]; }
static int gerufen(const char *befehl) { const struct skript_aufruf *a; int i; for (i = 0; (a = skript_aufruf(i)); i++) if (!strcmp(a->befehl, befehl)) return 1; return 0; }
static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };

/* ==================== Dungeons ==================== */
static struct { int da, ebenen; uint8_t k[16][320]; uint8_t d[4000]; int dn; char erreicht[16][256]; } g;	/* der gerade gepruefte */
static int art_(int e, int x, int y) { return g.k[e][y * 16 + x] >> 4; }
static int begehbar(int e, int x, int y) { const int a = art_(e, x, y); return a != DNG_TILE_WALL && a != DNG_TILE_BLOCKER && a != DNG_TILE_CHEST; }
static int dungeon_lies(int d)
{
	uint8_t b[16 * 320]; int n;
	memset(&g, 0, sizeof(g)); n = lies(ARCHIVE_FILE_DNGS - 1 + d, b, sizeof(b)); g.ebenen = n / 320; memcpy(g.k, b, (size_t)g.ebenen * 320);
	g.dn = lies(ARCHIVE_FILE_DNGS_DDT + d, g.d, sizeof(g.d)); return g.ebenen;
}
static void laufe(int e, int x, int y)	/* alles, was man von hier zu Fuss erreicht. Tueren und oeffnbare Waende gelten als offen */
{
	static uint16_t s[16 * 256 + 8]; int n = 0, i, t;
	if (g.erreicht[e][y * 16 + x] || !begehbar(e, x, y)) return;
	g.erreicht[e][y * 16 + x] = 1; s[n++] = (uint16_t)(e << 8 | y << 4 | x);
	while (n) {
		const int f = s[--n], fe = f >> 8, fx = f & 15, fy = f >> 4 & 15; const int a = art_(fe, fx, fy);
		for (i = 0; i < 4; i++) {
			const int nx = fx + dx[i], ny = fy + dy[i];
			if (nx < 0 || nx > 15 || ny < 0 || ny > 15 || g.erreicht[fe][ny * 16 + nx] || !begehbar(fe, nx, ny)) continue;
			g.erreicht[fe][ny * 16 + nx] = 1; s[n++] = (uint16_t)(fe << 8 | ny << 4 | nx);
		}
		if (a == DNG_TILE_STAIR_DOWN || a == DNG_TILE_STAIR_UP) for (t = wort(g.d + 2); g.dn > 4 && t + 8 <= g.dn && wort(g.d + 4 + t) != 0xffff; t += 4) {
			const uint8_t *p = g.d + 4 + t; int ze, zx = p[2] & 15, zy = p[3] & 15;
			if ((wort(p) & 0xff0f) != (fe << 12 | fx << 8 | fy)) continue;
			ze = fe + (p[2] & 0x80 ? 1 : -1);
			if (ze >= 0 && ze < g.ebenen && begehbar(ze, zx, zy) && !g.erreicht[ze][zy * 16 + zx]) { g.erreicht[ze][zy * 16 + zx] = 1; s[n++] = (uint16_t)(ze << 8 | zy << 4 | zx); }
		}
		if (a == DNG_TILE_PIT && fe + 1 < g.ebenen && begehbar(fe + 1, fx, fy) && !g.erreicht[fe + 1][fy * 16 + fx]) { g.erreicht[fe + 1][fy * 16 + fx] = 1; s[n++] = (uint16_t)((fe + 1) << 8 | fy << 4 | fx); }
	}
}
static int nah(int e, int x, int y)	/* betretbar oder von einem Nachbarfeld aus zu bedienen */
{
	int i;
	if (g.erreicht[e][y * 16 + x]) return 1;
	if (!begehbar(e, x, y)) for (i = 0; i < 4; i++) { const int nx = x + dx[i], ny = y + dy[i]; if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && g.erreicht[e][ny * 16 + nx]) return 1; }
	return 0;
}
static void ein_dungeon(int d)
{
	const char *const name = skript_dungeondatei(d); const struct skript_dungeon *const s = skript_dungeon(d); const struct skript_truhe *t; struct skript_quelle q; int i, art, f, e, x, y, stellen = 0;

	if (!dungeon_lies(d)) return;
	if (!s) { fehler(json(name, 0), "der Dungeon braucht im Skript einen eingang"); return; }
	if (s->eingang[3] >= g.ebenen) fehler(s->q, "eingang: Ebene %d gibt es nicht, der Dungeon hat %d", s->eingang[3], g.ebenen);
	else if (!begehbar(s->eingang[3], s->eingang[0], s->eingang[1])) fehler(s->q, "eingang: auf Feld %d,%d,%d kann niemand stehen", s->eingang[3], s->eingang[0], s->eingang[1]);
	else laufe(s->eingang[3], s->eingang[0], s->eingang[1]);
	{	/* springe fuehrt auf jede Ebene: von seinem Ziel aus ist alles erreichbar, was man dort zu Fuss erreicht. Welcher Dungeon gemeint ist, weiss die Pruefung nicht, also gilt es fuer alle */
		const struct skript_aufruf *a;
		for (i = 0; (a = skript_aufruf(i)); i++) if (!strcmp(a->befehl, "springe") && (a->fest & 1)) {
			e = a->wert[0] >> 12 & 15; x = a->wert[0] >> 8 & 15; y = a->wert[0] & 15;
			if (e < g.ebenen && begehbar(e, x, y)) laufe(e, x, y);
		}
	}
	if (skript_titel() && !skript_dungeon_ausgang(d)) {	/* kommt man wieder hinaus? */
		static const char *const hinaus[] = { "dungeon_verlassen", "dungeon_betreten", "dungeon_aus", "abenteuer_ende", NULL }; const struct skript_aufruf *a; int k, da = 0;
		for (i = 0; !da && (a = skript_aufruf(i)); i++) if (!a->dungeon || a->dungeon == d) for (k = 0; hinaus[k]; k++) da |= !strcmp(a->befehl, hinaus[k]);
		if (!da) hinweis(s->q, "aus diesem Dungeon führt nichts hinaus. Ein Feld der Karte bekommt in felder die art ausgang, oder das Skript ruft dungeon_verlassen");
	}
	for (i = 0; skript_eintrag(i, &art, &f, &q); i++) if (art == EV_dungeon_stelle && f >> 16 == d) {
		const int ohne = skript_eintrag_ohne_weg(i);
		e = f >> 12 & 15; x = f >> 8 & 15; y = f & 15; stellen++;
		if (e >= g.ebenen) fehler(q, "stelle: Ebene %d gibt es nicht, der Dungeon hat %d", e, g.ebenen);
		else if (!begehbar(e, x, y)) fehler(q, "stelle: das Feld %d,%d,%d kann niemand betreten", e, x, y);
		else if (!g.erreicht[e][y * 16 + x]) { if (!ohne) hinweis(q, "stelle: zum Feld %d,%d,%d führt vom Eingang kein Weg", e, x, y); }
		else if (ohne) hinweis(q, "stelle: ohne_weg ist hier unnötig, zum Feld %d,%d,%d führt vom Eingang ein Weg", e, x, y);
	}
	for (i = 0; (t = skript_truhe(i)); i++) if (t->dungeon == d) {
		e = t->feld >> 12 & 15; x = t->feld >> 8 & 15; y = t->feld & 15;
		if (e >= g.ebenen) fehler(t->q, "truhe: Ebene %d gibt es nicht, der Dungeon hat %d", e, g.ebenen);
		else if (art_(e, x, y) != DNG_TILE_CHEST) { if (name) fehler(t->q, "truhe: auf Feld %d,%d,%d steht in der Karte keine Truhe (C)", e, x, y); }
		else if (!nah(e, x, y)) { if (!t->ohne_weg) hinweis(t->q, "truhe: zum Feld %d,%d,%d führt vom Eingang kein Weg", e, x, y); }
		else if (t->ohne_weg) hinweis(t->q, "truhe: ohne_weg ist hier unnötig, zum Feld %d,%d,%d führt vom Eingang ein Weg", e, x, y);
	}
	if (!name) return;	/* der Rest nur fuer eigene Karten */
	for (e = 0; e < g.ebenen; e++) for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) {
		const int a = art_(e, x, y); const char *was = NULL;
		if (a == DNG_TILE_CHEST) { for (i = 0; (t = skript_truhe(i)) && !(t->dungeon == d && t->feld == (e << 12 | x << 8 | y)); i++) { } if (!t) hinweis(json(name, 0), "Ebene %d, Feld %d,%d: zu dieser Truhe steht nichts im Skript", e, x, y); was = NULL; }
		else if (a == DNG_TILE_CLOSED_DOOR) was = "Tür"; else if (a == DNG_TILE_STAIR_DOWN || a == DNG_TILE_STAIR_UP) was = "Treppe";
		if (was && !g.erreicht[e][y * 16 + x]) hinweis(json(name, 0), "Ebene %d, Feld %d,%d: zu dieser %s führt vom Eingang kein Weg", e, x, y, was);
	}
	for (i = 0; i + 14 <= wort(g.d); i += 14) {
		const uint8_t *p = g.d + 4 + i; f = wort(p); if (f == 0xffff) break;
		e = f >> 12; x = f >> 8 & 15; y = f & 15;
		if (!g.erreicht[e][y * 16 + x]) hinweis(json(name, daten_kampf_zeile(wort(p + 2), NULL)), "Kampf %s: zum Feld %d,%d,%d führt vom Eingang kein Weg", kampftitel(wort(p + 2)), e, x, y);
	}
	for (i = wort(g.d + 2); i + 8 <= g.dn && (f = wort(g.d + 4 + i)) != 0xffff; i += 4) {
		const uint8_t *p = g.d + 4 + i; const int z = (f >> 12) + (p[2] & 0x80 ? 1 : -1);
		if (z >= 0 && z < g.ebenen && !begehbar(z, p[2] & 15, p[3] & 15)) fehler(json(name, 0), "Treppe auf Feld %d,%d,%d: am Ziel %d,%d,%d kann niemand stehen", f >> 12, f >> 8 & 15, f & 15, z, p[2] & 15, p[3] & 15);
	}
}
static void dungeons(void)
{
	const int eigene = skript_dungeondatei(1) != NULL; int d;
	for (d = 1; d <= 15; d++) if (eigene ? skript_dungeondatei(d) != NULL : skript_dungeon(d) != NULL) ein_dungeon(d);
}

/* ==================== Staedte und Wege ==================== */
static struct stadt { int da, breit, orte; uint8_t k[512]; uint8_t o[900]; } staedte[53];
static int strasse(int ort, int x, int y) { const struct stadt *const s = &staedte[ort]; return x >= 0 && x < s->breit && y >= 0 && y < 16 && s->k[y * s->breit + x] >> 4 == TOWN_TILE_STREET; }
static struct skript_quelle stadtdatei(const struct skript_ort *o) { return o->datei ? json(o->datei, 0) : o->q; }
static int wegweiser_da(int ort, int platz)
{
	const struct stadt *const s = &staedte[ort]; int i;
	for (i = 0; i < s->orte; i++) if (s->o[i * 6 + 2] == LOCTYPE_SIGNPOST && s->o[i * 6 + 3] == platz) return 1;
	return 0;
}
static const char *stadttext(int ort, int nr)	/* Texte der Stadt, "" = gibt es nicht */
{
	static uint8_t b[13000]; static int welche = -1, n; int i;
	if (welche != ort) { n = lies(ARCHIVE_FILE_CITY_LTX + ort, b, sizeof(b) - 1); if (n < 0) n = 0; b[n] = 0; welche = ort; }
	for (i = 0; i < n && nr > 0; i++) nr -= !b[i];
	return i < n ? (const char *)b + i : "";
}
static const char *lesbar(const char *s)	/* Zeichensatz des Spiels nach UTF-8 */
{
	static char z[200]; int n = 0;
	for (; *s && n < 190; s++) { const unsigned char c = (unsigned char)*s; const char *const u = c == 0x8e ? "Ä" : c == 0x99 ? "Ö" : c == 0x9a ? "Ü" : NULL; if (u) { z[n++] = u[0]; z[n++] = u[1]; } else z[n++] = (char)c; }
	z[n] = 0; return z;
}
static void gebaeude(void)	/* die im Skript genannten muss es im Stadtplan geben */
{
	const struct skript_gebaeude *g; int i, j;
	for (i = 0; (g = skript_gebaeude(i)); i++) if (staedte[g->ort].da) {
		const struct stadt *const s = &staedte[g->ort];
		for (j = 0; j < s->orte; j++) { const uint8_t *const p = s->o + j * 6; if (p[2] != LOCTYPE_SIGNPOST && p[2] != LOCTYPE_MARKET && !strcmp(stadttext(g->ort, wort(p + 4)), g->name)) break; }
		if (j == s->orte) fehler(g->q, "gebäude: im Stadtplan von %s heißt keins %s", skript_ort(g->ort)->name, lesbar(g->name));
	}
}
static void eine_stadt(int nr, const struct skript_ort *o)
{
	struct stadt *const s = &staedte[nr]; const struct skript_landweg *w; static uint8_t b[512 + 64 + 900]; static uint16_t stapel[600]; char da[512] = { 0 }; int n = lies(ARCHIVE_FILE_CITY_DAT - 1 + nr, b, sizeof(b)), karte, i, j, k = 0;

	s->breit = welt_breit(nr) ? 32 : 16; karte = s->breit * 16; if (n < karte + 64) { fehler(o->q, "der Stadtplan von %s lässt sich nicht lesen", o->name); return; }
	s->da = 1; memcpy(s->k, b, (size_t)karte); n -= karte + 64; if (n > (int)sizeof(s->o)) n = sizeof(s->o);
	memcpy(s->o, b + karte + 64, (size_t)n); for (i = 0; (i + 1) * 6 <= n && wort(s->o + i * 6) != 0xffff; i++) { } s->orte = i;
	for (i = 0; i < s->orte; i++) {
		const uint8_t *const p = s->o + i * 6;
		if (p[2] == LOCTYPE_SIGNPOST) {
			const int z = wort(p + 4), zx = z >> 8, zy = z & 15;
			if (o->datei) {
				for (j = 1; (w = skript_landweg(j)) && !(w->von == nr && w->von_platz == p[3]) && !(w->nach == nr && w->nach_platz == p[3]); j++) { }
				if (!w) hinweis(stadtdatei(o), "Wegweiser %d: hier beginnt und endet kein Weg", p[3]);
				for (j = 0; j < i; j++) if (s->o[j * 6 + 2] == LOCTYPE_SIGNPOST && s->o[j * 6 + 3] == p[3]) hinweis(stadtdatei(o), "den Wegweiser %d gibt es mehrfach, angekommen wird nur bei einem", p[3]);
			}
			if (zx < s->breit && zy < 16 && !da[zy * s->breit + zx] && !k) { da[zy * s->breit + zx] = 1; stapel[k++] = (uint16_t)(zy * s->breit + zx); }
		} else if (p[2] == LOCTYPE_SPECIAL && o->datei && !skript_ereignis_da(EV_sondergebaeude)) {
			const struct skript_gebaeude *h; const char *const name = stadttext(nr, wort(p + 4));
			for (j = 0; (h = skript_gebaeude(j)) && !(h->ort == nr && !strcmp(h->name, name)); j++) { }
			if (!h) hinweis(stadtdatei(o), "im Gebäude %s (sonder) geschieht nichts, im Ort %s fehlt gebäude \"...\"", lesbar(name), o->name);
		}
	}
	if (!o->datei) return;
	if (!k && skript_beginn() && skript_beginn()[0] == nr && strasse(nr, (int)skript_beginn()[5], (int)skript_beginn()[6])) { const int f = (int)(skript_beginn()[6] * s->breit + skript_beginn()[5]); da[f] = 1; stapel[k++] = (uint16_t)f; }	/* ein Dorf ohne Wegweiser */
	if (!k) return;
	while (k) { const int f = stapel[--k], x = f % s->breit, y = f / s->breit; for (j = 0; j < 4; j++) if (strasse(nr, x + dx[j], y + dy[j]) && !da[(y + dy[j]) * s->breit + x + dx[j]]) { da[(y + dy[j]) * s->breit + x + dx[j]] = 1; stapel[k++] = (uint16_t)((y + dy[j]) * s->breit + x + dx[j]); } }
	for (i = 0; i < s->orte; i++) {
		const int x = s->o[i * 6 + 1], y = s->o[i * 6] & 15; int offen = da[y * s->breit + x];
		for (j = 0; j < 4; j++) { const int nx = x + dx[j], ny = y + dy[j]; if (strasse(nr, nx, ny) && da[ny * s->breit + nx]) offen = 1; }
		if (!offen) hinweis(stadtdatei(o), "Feld %d,%d: vom ersten Wegweiser führt keine Straße zu diesem Gebäude", x, y);
	}
}
static void welt(void)
{
	const struct skript_ort *o; const struct skript_landweg *w; const struct skript_aufruf *a; const int32_t *const b = skript_beginn(); struct skript_quelle q; char da[53] = { 0 }; int i, j, art, f, neu = 1, anfang = 0, dungeon = 0;

	for (i = 1; (o = skript_ort(i)); i++) if (!o->kreuzung) eine_stadt(i, o);
	gebaeude();
	for (i = 1; (w = skript_landweg(i)); i++) for (j = 0; j < 2; j++) {
		const int ort = j ? w->nach : w->von, platz = j ? w->nach_platz : w->von_platz;
		if (staedte[ort].da && !wegweiser_da(ort, platz)) fehler(w->q, "der Weg %s nennt den Wegweiser %d von %s, im Stadtplan gibt es ihn nicht", w->name, platz, skript_ort(ort)->name);
	}
	for (i = 0; skript_eintrag(i, &art, &f, &q); i++) if (art == EV_ort_stelle && staedte[f >> 16].da && !strasse(f >> 16, f >> 8 & 255, f & 15)) fehler(q, "stelle: auf Feld %d,%d von %s ist keine Straße, dort kommt niemand hin", f >> 8 & 255, f & 15, skript_ort(f >> 16)->name);
	if (b && b[0] >= 1 && (o = skript_ort(b[0])) && !o->kreuzung) {
		da[b[0]] = 1; anfang = 1;
		if (staedte[b[0]].da && !strasse(b[0], b[5], b[6])) fehler(skript_beginn_quelle(), "beginn: auf Feld %d,%d von %s ist keine Straße", (int)b[5], (int)b[6], o->name);
	} else if (b && skript_ort(1)) fehler(skript_beginn_quelle(), "beginn: das ist keiner der eigenen Orte");
	if (!skript_ort(1)) return;
	for (i = 0; (a = skript_aufruf(i)); i++) if (!strcmp(a->befehl, "versetze_stadt") || !strcmp(a->befehl, "auf_karte")) { if (!(a->fest & 1)) return; if (skript_ort(a->wert[0])) { da[a->wert[0]] = 1; anfang = 1; } }	/* ohne feste Zahl laesst sich nichts sagen */
	if (!anfang) return;
	while (neu) for (neu = 0, i = 1; (w = skript_landweg(i)); i++) if (da[w->von] != da[w->nach]) { da[w->von] = da[w->nach] = 1; neu = 1; }
	for (i = 0; (a = skript_aufruf(i)); i++) if (!strcmp(a->befehl, "dungeon_betreten")) dungeon = 1;	/* dann darf eine Kreuzung auch nur zum Dungeon fuehren */
	for (i = 1; (o = skript_ort(i)); i++) {
		int n = 0, sack; for (j = 1; (w = skript_landweg(j)); j++) n += w->von == i || w->nach == i;
		sack = o->kreuzung && n == 1 && !(dungeon && skript_hat_genau(EV_kreuzung_ankunft, i));
		if (o->ohne_weg) { if (da[i] && !sack) hinweis(o->q, "ohne_weg ist hier unnötig, nach %s führt ein Weg%s", o->name, o->kreuzung ? " und weiter" : ""); }
		else if (!da[i]) hinweis(o->q, "nach %s führt vom Beginn kein Weg", o->name);
		else if (sack) hinweis(o->q, "an der Kreuzung %s gibt es nur einen Weg, dort geht es nicht weiter", o->name);
	}
}

/* ==================== Kaempfe ==================== */
static struct scenario platz; static struct monster m[80]; static int monster;
#define FREI(x, y) ((x) >= 0 && (x) < 24 && (y) >= 0 && (y) < 24 && !platz.board[(y) * 25 + (x)])
static const int hx[4] = { -1, 0, 1, 0 }, hy[4] = { 0, 1, 0, -1 };	/* hinteres Feld je Blick im Kampf: ost, nord, west, sued der Spieltabelle */
static int zwei_felder(int id) { int s; for (s = 0; s < 4 && id < monster && g_double_size_actor_sprite_id_table[s] != -1; s++) if (m[id].actor_sprite_id == g_double_size_actor_sprite_id_table[s]) return 1; return 0; }

/* Nennt die JSON-Datei keine Plaetze, gelten die eines Kampfs im Original auf demselben Kampfplatz. Reichen sie nicht, die freien Felder daneben */
static char belegt[24][24];
static int passt(int x, int y, int b, int lang) { return FREI(x, y) && !belegt[y][x] && (!lang || (FREI(x + hx[b], y + hy[b]) && !belegt[y + hy[b]][x + hx[b]])); }
static void belege(int x, int y, int b, int lang) { if (FREI(x, y)) belegt[y][x] = 1; if (lang && FREI(x + hx[b], y + hy[b])) belegt[y + hy[b]][x + hx[b]] = 1; }
static int aufstellen(struct fight *f, int nummer, struct skript_quelle q)
{
	static uint8_t liste[257 * sizeof(struct fight) + 512]; static int bytes; const int n = (int)((bytes ? bytes : (bytes = lies(ARCHIVE_FILE_FIGHT_LST, liste, sizeof(liste)))) - 2) / (int)sizeof(struct fight);
	const struct fight *const o = (const struct fight *)(liste + 2); int i, j, k, gut = 0;

	memset(belegt, 0, sizeof(belegt));
	for (i = 0; i < 20; i++) if (f->enemies[i].monster_id && f->enemies[i].x >= 0) belege(f->enemies[i].x, f->enemies[i].y, f->enemies[i].viewdir & 3, zwei_felder(f->enemies[i].monster_id));
	if (f->heroes[0].x < 0) {
		for (k = 0; k < n && !gut; k++) if (o[k].scenario_id == f->scenario_id) for (gut = 1, i = 0; i < 7 && gut; i++) {
			if (!passt(o[k].heroes[i].x, o[k].heroes[i].y, 0, 0)) gut = 0;
			for (j = 0; j < i; j++) if (o[k].heroes[j].x == o[k].heroes[i].x && o[k].heroes[j].y == o[k].heroes[i].y) gut = 0;
		}
		if (!gut) { fehler(q, "Kampf %s: helden fehlt, und für den Kampfplatz %d kennt das Spiel keine passende Aufstellung. Nimm einen anderen Kampfplatz oder nenne 7 Plätze", kampftitel(nummer), f->scenario_id); return 0; }
		memcpy(f->heroes, o[k - 1].heroes, sizeof(f->heroes)); for (i = 0; i < 7; i++) f->heroes[i].round_appear = 0;
	}
	for (i = 0; i < 7; i++) belege(f->heroes[i].x, f->heroes[i].y, 0, 0);
	for (i = 0; i < 20; i++) if (f->enemies[i].monster_id && f->enemies[i].x < 0) {
		struct fight_enemy *const e = &f->enemies[i]; const int lang = zwei_felder(e->monster_id); int weit;
		for (weit = 0; weit < 8 && e->x < 0; weit++) for (k = 0; k < n && e->x < 0; k++) if (o[k].scenario_id == f->scenario_id) for (j = 0; j < 20 && e->x < 0; j++) if (o[k].enemies[j].monster_id) {
			const int b = o[k].enemies[j].viewdir & 3; int dx_, dy_;
			for (dy_ = -weit; dy_ <= weit && e->x < 0; dy_++) for (dx_ = -weit; dx_ <= weit && e->x < 0; dx_++) if (passt(o[k].enemies[j].x + dx_, o[k].enemies[j].y + dy_, b, lang)) { e->x = (int8_t)(o[k].enemies[j].x + dx_); e->y = (int8_t)(o[k].enemies[j].y + dy_); e->viewdir = (int8_t)b; }
		}
		if (e->x < 0) { fehler(q, "Kampf %s: für Gegner %d ist auf dem Kampfplatz %d kein Platz bekannt. Nenne x, y und blick", kampftitel(nummer), i + 1, f->scenario_id); return 0; }
		belege(e->x, e->y, e->viewdir & 3, lang);
	}
	return 1;
}

static void kaempfe(void)
{
	struct scenario *const davor = g_scenario_buf; static uint8_t roh[80 * sizeof(struct monster) + 2]; const uint8_t *k; int i, j, n, nummer;

	if (!daten_kampf(0, &nummer)) return;
	if ((n = lies(ARCHIVE_FILE_MONSTER_DAT, roh, sizeof(roh))) > 0) { monster = n / (int)sizeof(struct monster); if (monster > 80) monster = 80; memcpy(m, roh, (size_t)monster * sizeof(struct monster)); }
	for (i = 0; (k = daten_kampf(i, &nummer)); i++) {
		const struct fight *const f = (const struct fight *)k; const char *datei; const int zeile = daten_kampf_zeile(nummer, &datei); struct skript_quelle q; q.datei = datei; q.zeile = zeile;
		g_scenario_buf = &platz; load_scenario(f->scenario_id); g_scenario_buf = davor;
		if (!aufstellen(daten_kampf_aufstellen(i), nummer, q)) continue;
		for (j = 0; j < 20; j++) if (f->enemies[j].monster_id) {
			const int x = f->enemies[j].x, y = f->enemies[j].y, id = f->enemies[j].monster_id;
			if (!FREI(x, y)) { fehler(q, "Kampf %s: Gegner %d steht auf %d,%d in einem Hindernis. Was frei ist, zeigt python Nativ/tools/kampfplatz.py %d", kampftitel(nummer), j + 1, x, y, f->scenario_id); continue; }
			if (zwei_felder(id)) {
				const int b = f->enemies[j].viewdir & 3, sx = x + hx[b], sy = y + hy[b]; int l;
				if (!FREI(sx, sy)) hinweis(q, "Kampf %s: Gegner %d ist zwei Felder lang, sein hinteres Feld %d,%d ist nicht frei", kampftitel(nummer), j + 1, sx, sy);
				for (l = 0; l < 20; l++) if (l != j && f->enemies[l].monster_id && f->enemies[l].round_appear == f->enemies[j].round_appear && f->enemies[l].x == sx && f->enemies[l].y == sy) hinweis(q, "Kampf %s: Gegner %d ist zwei Felder lang, auf seinem hinteren Feld %d,%d steht Gegner %d", kampftitel(nummer), j + 1, sx, sy, l + 1);
			}
		}
		for (j = 0; j < 7; j++) if (!FREI(f->heroes[j].x, f->heroes[j].y)) fehler(q, "Kampf %s: Held %d steht auf %d,%d in einem Hindernis. Was frei ist, zeigt python Nativ/tools/kampfplatz.py %d", kampftitel(nummer), j + 1, f->heroes[j].x, f->heroes[j].y, f->scenario_id);
	}
}

/* ==================== Was das Skript aufruft ==================== */
static int liegt(int32_t w, int von, int bis) { return w >= von && w <= bis; }
static void aufrufe(void)
{
	const struct skript_aufruf *a; const char *datei; const uint8_t *k; int i, j, nummer, offen = 0, kaempfe_da[258] = { 0 };

	for (i = 0; (a = skript_aufruf(i)); i++) {
		const char *const b = a->befehl; const int32_t *const w = a->wert; const int f = a->fest;
		if (!strcmp(b, "kampf")) {
			if (!(f & 1)) { offen = 1; continue; }
			if (!liegt(w[0], 0, 257)) { fehler(a->q, "kampf: es gibt nur die Nummern 1 bis 257"); continue; }
			kaempfe_da[w[0]] = 1; if (skript_titel() && !daten_kampf_zeile(w[0], &datei)) hinweis(a->q, "kampf: den Kampf %d beschreibt keine JSON-Datei, es läuft der des Originals", (int)w[0]);
		} else if (!strcmp(b, "dungeon_betreten")) {
			if (f & 1 && (!liegt(w[0], 1, 15) || (skript_dungeondatei(1) && !skript_dungeondatei(w[0])))) fehler(a->q, "dungeon_betreten: diesen Dungeon gibt es nicht");
			else if (f & 1 && skript_titel() && !skript_dungeon(w[0])) fehler(a->q, "dungeon_betreten: dieser Dungeon hat im Skript keinen eingang");
		} else if (!strcmp(b, "auf_karte")) {
			if (f & 1 && (!skript_ort(w[0]) || !skript_ort(w[0])->kreuzung)) fehler(a->q, "auf_karte: das ist keine eigene Kreuzung");
		} else if (!strcmp(b, "versetze_stadt")) {
			if (f & 1 && skript_ort(1) && (!skript_ort(w[0]) || skript_ort(w[0])->kreuzung)) fehler(a->q, "versetze_stadt: das ist kein eigener Ort");
			else if (a->n == 3) {	/* ort, Feld mit Namen, blick */
				if ((f & 3) == 3 && skript_ort(1) && staedte[w[0]].da && !strasse(w[0], w[1] >> 8 & 255, w[1] & 255)) fehler(a->q, "versetze_stadt: auf Feld %d,%d von %s ist keine Straße", (int)(w[1] >> 8 & 255), (int)(w[1] & 255), skript_ort(w[0])->name);
				if (f & 4 && !liegt(w[2], 0, 3)) fehler(a->q, "versetze_stadt: der Blick ist nord, ost, süd oder west");
			} else {
				if ((f & 7) == 7 && skript_ort(1) && staedte[w[0]].da && !strasse(w[0], w[1], w[2])) fehler(a->q, "versetze_stadt: auf Feld %d,%d von %s ist keine Straße", (int)w[1], (int)w[2], skript_ort(w[0])->name);
				if (f & 8 && !liegt(w[3], 0, 3)) fehler(a->q, "versetze_stadt: der Blick ist nord, ost, süd oder west");
			}
		} else if (!strcmp(b, "versetze") || !strcmp(b, "kartenfeld") || !strcmp(b, "kartenfeld_setze")) {
			if (b[0] == 'k' && a->n < (b[10] ? 3 : 2)) { if (f & 1 && !liegt(w[0], 0, 0xffff)) fehler(a->q, "%s: dieses Feld gibt es nicht", b); }	/* ein Feld mit Namen statt x, y */
			else if ((f & 1 && !liegt(w[0], 0, b[0] == 'v' ? 31 : 15)) || (f & 2 && !liegt(w[1], 0, 15))) fehler(a->q, "%s: dieses Feld gibt es nicht", b);
			if (b[0] == 'v' && f & 4 && !liegt(w[2], 0, 3)) fehler(a->q, "versetze: der Blick ist nord, ost, süd oder west");
		}
	}
	for (i = 0; !offen && (k = daten_kampf(i, &nummer)); i++) if (!daten_kampf_feld(i) && !kaempfe_da[nummer]) { struct skript_quelle q; j = daten_kampf_zeile(nummer, &datei); q.datei = datei; q.zeile = j; hinweis(q, "Kampf %s hat kein feld, und das Skript beginnt ihn nie", kampftitel(nummer)); }
	if (skript_titel() && !skript_beginn() && !skript_ereignis_da(EV_neues_spiel)) { struct skript_quelle q = { "start.abt", 0 }; hinweis(q, "wo das Abenteuer beginnt, steht nirgends: es fehlt beginn oder bei neues_spiel"); }
}

/* ==================== Dateien im Ordner ==================== */
static int gleich(const char *a, const char *b) { for (; *a && *b; a++, b++) if ((*a | 32) != (*b | 32)) return 0; return *a == *b; }
/* Bildersatz einer Stadt: jeder Unterordner ausser quelle/, darin HOUSE1_00.png ... wie die Dateien des Spiels. Zahl und Groesse
 * der Bilder prueft daten.c beim Bauen. Welcher Satz gilt, sagt der Stadtplan ("bilder") oder der Block bilder im Skript */
static void ein_satz(const char *ordner, const char *u)
{
	static uint8_t alt[65000]; static char w[200]; char pfad[4400], name[16]; int i, k, nr, n, gibt = 0; DIR *d; struct dirent *e; struct skript_quelle q;

	snprintf(pfad, sizeof(pfad), "%s/%s", ordner, u); q.datei = w; q.zeile = 0;
	if (!(d = opendir(pfad))) return;
	while ((e = readdir(d))) {
		const char *s; int passt = 0;
		if (e->d_name[0] == '.') continue;
		snprintf(w, sizeof(w), "%s/%s", u, e->d_name);
		for (i = 0; !passt && (s = ressourcen_stadtdatei(i)); i++) {
			const size_t l = strlen(s); char rest;
			if (strncmp(e->d_name, s, l) || e->d_name[l] != '_' || sscanf(e->d_name + l + 1, "%2d.pn%c", &nr, &rest) != 2 || rest != 'g' || strlen(e->d_name + l + 1) != 6) continue;
			snprintf(name, sizeof(name), "%s.NVF", s); n = 0;
			for (k = 0; k <= ARCHIVE_FILE_OUTRO_XMI; k++) if (g_fnames_v302de[k] && !strcmp(g_fnames_v302de[k], name)) { n = lies(k, alt, sizeof(alt)); break; }
			passt = n >= 3 && nr < wort(alt + 1);
		}
		if (passt) gibt++;
		else hinweis(q, "gehört zu keinem Bild einer Stadt und bleibt ungenutzt. Möglich: HOUSE1_00.png …, TDIVERSE_00.png …, TFLOOR1_00.png, TFLOOR2_00.png …, FINGER_00.png …, LTURM_00.png …, auspacken mit python abenteuer/stadtbilder.py");
	}
	closedir(d);
	if (!gibt) { snprintf(w, sizeof(w), "%s", u); hinweis(q, "Unterordner ohne Bilder einer Stadt"); }
}
/* Unterordner mit Wandbildern eines Dungeons (bilder marmor "wand")? Dann nur fremde Dateien darin melden, die Bilder prueft daten.c */
static int wandsatz(const char *ordner, const char *u)
{
	/* u kann auch bilder/wand sein */
	static const int anzahl[3] = { 58, 58, 61 }; const struct skript_dungeon *k; char pfad[4400], *w = NULL; int i, n = 0, nr; DIR *d; struct dirent *e; struct skript_quelle q;

	for (i = 1; i <= 15; i++) if ((k = skript_dungeon(i)) && k->wand && !strcmp(k->wand, u)) { w = k->wand; if (anzahl[(int)k->bilder] > n) n = anzahl[(int)k->bilder]; }
	if (!w) return 0;
	snprintf(pfad, sizeof(pfad), "%s/%s", ordner, u);
	if (!(d = opendir(pfad))) return 1;
	while ((e = readdir(d))) {
		static char z[140]; char rest;
		if (e->d_name[0] == '.') continue;
		if (sscanf(e->d_name, "wand_%2d.pn%c", &nr, &rest) == 2 && rest == 'g' && strlen(e->d_name) == 11 && nr < n) continue;
		snprintf(z, sizeof(z), "%s/%s", u, e->d_name); q.datei = z; q.zeile = 0;
		hinweis(q, "gehört zu keinem Wandbild und bleibt ungenutzt. Ein Satz hat wand_00.png bis wand_%02d.png", n - 1);
	}
	closedir(d); return 1;
}
/* bilder/gebaeude/<name>: eigene Aussehen von Haeusern. Ein Ordner, den keine Gebaeudeart und kein Gebaeude nennt, ist ein Hinweis */
static void aussehen_pruefen(const char *ordner)
{
	char pfad[4400]; DIR *d; struct dirent *e; struct skript_quelle q;
	snprintf(pfad, sizeof(pfad), "%s/bilder/gebaeude", ordner);
	if (!(d = opendir(pfad))) return;
	while ((e = readdir(d))) {
		static char z[300];
		if (e->d_name[0] == '.' || !strncmp(e->d_name, "vorlage_", 8) || daten_aussehen_benutzt(e->d_name)) continue;   /* vorlage_*: ausgepackte Häuser des Spiels */
		snprintf(z, sizeof(z), "bilder/gebaeude/%s", e->d_name); q.datei = z; q.zeile = 0;
		hinweis(q, "kein Gebäude und keine Gebäudeart hat dieses Aussehen, es bleibt ungenutzt");
	}
	closedir(d);
}
static void gebaeudearten_pruefen(void)
{
	const char *n; int i, zeile; struct skript_quelle q;
	for (i = 0; (n = daten_gebaeudeart_unbenutzt(i, &zeile)); i++) if (*n) {
		static char z[300]; snprintf(z, sizeof(z), "gebäudearten.%s", n); q.datei = "allgemein/gebaeudearten.json"; q.zeile = zeile;
		hinweis(q, "%s steht in keinem Stadtplan", z);
	}
}
/* Ordner, in dem Dateien aus ressourcen.json liegen (etwa bilder/)? Dann ist er kein Bildersatz einer Stadt. Was darin niemand nennt, ist ein Hinweis */
static int stadtsatz(const char *u) { const struct skript_ort *o; const char *s; int i; for (i = 1; (o = skript_ort(i)); i++) if (!o->kreuzung && (s = daten_stadtbilder(o->datei)) && !strcmp(s, u)) return 1; return 0; }
static int ressourcenordner(const char *ordner, const char *u)
{
	const size_t l = strlen(u); const char *r; char pfad[4400], v[300]; int i, da = 0; DIR *d, *s; struct dirent *e; struct skript_quelle q;

	for (i = 0; !da && (r = skript_ressource_nr(i, NULL)); i++) da = !strncmp(r, u, l) && (r[l] == '/' || !r[l]);
	if (stadtsatz(u)) return 0;
	if (!da && strcmp(u, "bilder")) return 0;	/* bilder/ ist immer der Ordner fuer Bilder, auch wenn ressourcen.json nichts daraus nennt */
	snprintf(pfad, sizeof(pfad), "%s/%s", ordner, u);
	if (!(d = opendir(pfad))) return 1;
	while ((e = readdir(d))) {
		static char z[300]; int genannt = 0;
		if (e->d_name[0] == '.') continue;
		snprintf(v, sizeof(v), "%s/%s", u, e->d_name);
		if (!strcmp(v, "bilder/gebaeude")) { aussehen_pruefen(ordner); continue; }	/* eigene Aussehen von Haeusern, nicht aus ressourcen.json */
		for (i = 0; !genannt && (r = skript_ressource_nr(i, NULL)); i++) genannt = !strcmp(r, v);
		snprintf(pfad, sizeof(pfad), "%s/%s", ordner, v);
		if ((s = opendir(pfad))) { closedir(s); if (stadtsatz(v)) { ein_satz(ordner, v); continue; } if (genannt ? wandsatz(ordner, v) : ressourcenordner(ordner, v)) continue; }
		else if (genannt) continue;
		snprintf(z, sizeof(z), "%s", v); q.datei = z; q.zeile = 0; hinweis(q, "ressourcen.json nennt das nicht, es bleibt ungenutzt");
	}
	closedir(d); return 1;
}
static void stadtbilder(const char *ordner)
{
	const struct skript_ort *o; const char *u; char pfad[4400]; int i; DIR *d, *s; struct dirent *e; struct skript_quelle q;

	for (i = 1; (o = skript_ort(i)); i++) if (!o->kreuzung && (u = daten_stadtbilder(o->datei))) {
		static char z[80]; snprintf(z, sizeof(z), "%s.json", o->datei); q.datei = z; q.zeile = 0;
		snprintf(pfad, sizeof(pfad), "%s/%s", ordner, u);
		if (!(s = opendir(pfad))) fehler(q, "häuser: den Ordner %s gibt es nicht", u); else closedir(s);
	}
	if (!(d = opendir(ordner))) return;
	while ((e = readdir(d))) {
		if (e->d_name[0] == '.' || !strcmp(e->d_name, "quelle") || !strcmp(e->d_name, "orte") || !strcmp(e->d_name, "allgemein") || !strcmp(e->d_name, "andere") || !strcmp(e->d_name, "meta") || !strcmp(e->d_name, "skripte")) continue;	/* die festen Ordner prueft dateien() */
		snprintf(pfad, sizeof(pfad), "%s/%s", ordner, e->d_name);
		if ((s = opendir(pfad))) { closedir(s); if (!wandsatz(ordner, e->d_name) && !ressourcenordner(ordner, e->d_name)) ein_satz(ordner, e->d_name); }
	}
	closedir(d);
}

/* JSON-Dateien in orte/, allgemein/, andere/ und meta/: liegt jede am richtigen Ort, liest das Spiel jede Karte? */
static void json_dateien(const char *ordner, const char *u)
{
	char o[4400], z[80]; DIR *d; struct dirent *e; int i;
	snprintf(o, sizeof(o), "%s/%s", ordner, u);
	if (!(d = opendir(o))) return;
	while ((e = readdir(d))) {
		const char *const n = e->d_name, *const p = strrchr(n, '.'); const struct skript_ort *ort; const char *w; int da = 0; char name[80]; struct skript_quelle q;
		if (n[0] == '.') continue;
		snprintf(z, sizeof(z), "%s/%.50s", u, n); q.datei = z; q.zeile = 0;
		if (!p || !gleich(p, ".json")) { hinweis(q, "hier liest das Spiel nur JSON-Dateien. Bilder gehören nach bilder/, Skripte (.abt) nach skripte/, nur start.abt bleibt oben"); continue; }
		snprintf(name, sizeof(name), "%.*s", (int)(p - n), n);
		if (strcmp(w = daten_ordner(name), u)) { hinweis(q, !strcmp(w, "orte") ? "hier liest das Spiel nur texte_*.json, namen.json, ressourcen.json und kaempfe.json (allgemein/), loesung.json und tests.json (andere/), versionen.json und nutzung.json (meta/). Karten gehören nach orte/" : "gehört nach %s/", w); continue; }
		if (strcmp(u, "orte")) continue;
		for (i = 1; !da && (ort = skript_ort(i)); i++) if (ort->datei) da = !strcmp(ort->datei, name);
		for (i = 1; !da && (w = skript_dungeondatei(i)); i++) da = !strcmp(w, name);
		if (!da) hinweis(q, "keine Zeile im Skript nennt diese Datei");
	}
	closedir(d);
}

static void dateien(const char *ordner)
{
	DIR *const d = opendir(ordner); struct dirent *e; int i;

	json_dateien(ordner, "orte"); json_dateien(ordner, "allgemein"); json_dateien(ordner, "andere"); json_dateien(ordner, "meta");
	if (!d) return;
	while ((e = readdir(d))) {
		const char *const n = e->d_name, *const p = strrchr(n, '.'); struct skript_quelle q; char z[64]; int da = 0; q.datei = n; q.zeile = 0;
		if (!p || p == n) continue;
		(void)i;
		if (gleich(p, ".json")) {
			snprintf(z, sizeof(z), "%.*s", (int)(p - n) > 50 ? 50 : (int)(p - n), n);
			hinweis(q, "hier liest das Spiel keine JSON-Dateien, sie gehört nach %s/", daten_ordner(z));
		} else if (gleich(p, ".nvf")) {
			hinweis(q, "Dateien des Spiels liest es nicht aus dem Abenteuer, nur PNG. Wandbilder: wände im Dungeon, Bilder einer Stadt: python abenteuer/stadtbilder.py");
		} else if (gleich(p, ".png")) {
			const char *pfad; int32_t nr; int k;
			if ((pfad = ressourcen_karte_pfad()) && !strcmp(strrchr(pfad, '/') + 1, n)) da = 1;
			for (k = 0; k < 2; k++) for (nr = k ? 71 : 37; !da && nr < (k ? 71 : 37) + SKRIPT_EIGENE_BILDER; nr++) if ((pfad = skript_ressource_pfad(k ? 'h' : 'a', nr, NULL)) && !strcmp(strrchr(pfad, '/') + 1, n)) da = 1;
			for (k = 0; !da && (pfad = daten_gegenstandsbild_datei(k)); k++) da = !strcmp(pfad, n);
			for (k = 0; !da && (pfad = skript_ressource_nr(k, NULL)); k++) da = !strcmp(pfad, n);
			if (!da) hinweis(q, "ressourcen.json nennt dieses Bild nicht, es bleibt ungenutzt");
		}
	}
	closedir(d);
}

static void pruefen(const char *ordner)
{
	int i;

	kaempfe(); dungeons(); welt(); aufrufe(); stadtbilder(ordner); gebaeudearten_pruefen();
	{ const char *m, *datei; struct skript_quelle q; q.zeile = 0; for (i = 0; (m = ressourcen_pruefen(i, &datei)); i++) if (*m) { q.datei = datei; fehler(q, "%s", m); } }
	{ const char *m, *datei; int z; struct skript_quelle q; for (i = 0; (m = daten_hinweis(i, &datei, &z)); i++) { q.datei = datei; q.zeile = z; hinweis(q, "%s", m); } }
}
int pruefung_versuch(const char *ordner, char *fehler, size_t platz)
{
	fehler_n = 0; erster[0] = 0; pruefen(ordner);
	snprintf(fehler, platz, "%s", erster); return fehler_n;
}
void pruefung(const char *ordner)
{
	const int pruefung_nur = getenv("DSA_PRUEFEN") != NULL; int i;

	pruefen(ordner);
	if (pruefung_nur) {
		skript_ungenutztes(); dateien(ordner); skript_nutzung();
		if (skript_titel()) {	/* fuer versionen.json, siehe abenteuer/pruefen.mjs */
			const struct skript_ort *o; const char *n; int nummer;
			printf("Aufbau: version %d\n", skript_version()); skript_aufbau();
			for (i = 1; (o = skript_ort(i)); i++) printf("Aufbau: %s %s\n", o->kreuzung ? "kreuzung" : "ort", o->name);
			for (i = 1; (n = skript_dungeonname(i)); i++) printf("Aufbau: dungeon %s\n", n);
			for (i = 0; daten_kampf(i, &nummer); i++) { int selbst; const char *const k = daten_kampf_name(nummer, &selbst); if (selbst) printf("Aufbau: kampf %s\n", k); else printf("Aufbau: kampf %d\n", nummer); }
			{ const struct skript_gegenstand *g; for (i = SKRIPT_GEGENSTAND_ERSTER; (g = skript_gegenstand(i)); i++) printf("Aufbau: gegenstand %s %d\n", g->name + 13, i); }
		}
		for (i = 0; i < hinweis_n; i++) printf("Hinweis: %s\n", hinweise[i].text);
		if (fehler_n) printf("%d Fehler, %d Hinweise\n", fehler_n, hinweis_n); else printf("In Ordnung, %d Hinweise\n", hinweis_n);
		fflush(stdout);
	}
	if (fehler_n || pruefung_nur) exit(fehler_n ? 1 : 0);
}

/* fuer das Neuladen im laufenden Spiel, siehe neuladen.c */
const struct abenteuer_zustand *pruefung_zustand(void)
{
	static const struct abenteuer_zustand z[] = { ZUSTAND(fehler_n), ZUSTAND(hinweis_n), ZUSTAND(hinweise), ZUSTAND(erster), ZUSTAND(g), ZUSTAND(staedte), ZUSTAND_ENDE };
	return z;
}
