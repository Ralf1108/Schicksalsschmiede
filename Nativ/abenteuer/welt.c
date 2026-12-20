/*
 * welt.c - Orte, Kreuzungen und Wege, die ein Abenteuer selbst mitbringt
 *
 * Fuellt die Tabellen, aus denen die Reise lebt (Ortslage, Landwege, Stellen unterwegs, Wegweiser), aus den Angaben des Skripts.
 * Die Reise selbst (seg093, seg094) bleibt, wie sie ist.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "v302de.h"
#include "abenteuer.h"
#include "skript.h"
#include "welt.h"
#include "daten.h"
#include "seg002.h"
#include "seg007.h"
#include "seg032.h"

#define ORTE ((int)(sizeof(g_town_positions) / sizeof(g_town_positions[0])))
#define WEGE ((int)(sizeof(g_land_routes) / sizeof(g_land_routes[0])))
#define STELLEN 150				/* g_tevents_tab fasst 156, dahinter das Ende */
#define PUNKTE 480				/* g_trv_track_pixel_bak fasst 500 */
#define ROT 0x1c				/* Farbe der Reisespur */

static int16_t *verlauf[WEGE];

int welt_da(void) { return skript_ort(1) != NULL; }
int welt_kreuzung(int ort) { const struct skript_ort *o = skript_ort(ort); return o && o->kreuzung; }
int welt_breit(int ort) { const struct skript_ort *o = skript_ort(ort); return o && (o->plan == TOWN_ID_THORWAL || o->plan == TOWN_ID_PREM || o->plan == TOWN_ID_PHEXCAER); }

static void stirb(const char *was, const char *wer) { char z[300]; snprintf(z, sizeof(z), "%s: %s", wer, was); abenteuer_neuladen_fehler(z); fprintf(stderr, "Skript: %s\n", z); exit(1); }

/* gerade Linie von a nach b ohne den ersten Punkt */
static int linie(int16_t *z, int n, int ax, int ay, int bx, int by)
{
	const int dx = abs(bx - ax), dy = abs(by - ay), s = dx > dy ? dx : dy; int i;
	for (i = 1; i <= s; i++) {
		if (n >= PUNKTE) return -1;
		z[2 * n] = (int16_t)(ax + (bx - ax) * i / s); z[2 * n + 1] = (int16_t)(ay + (by - ay) * i / s); n++;
	}
	return n;
}

static void ein_weg(int nr, const struct skript_landweg *w)
{
	const struct skript_ort *a = skript_ort(w->von), *b = skript_ort(w->nach); struct struct_land_route *r = &g_land_routes[nr - 1];
	static int16_t z[2 * PUNKTE]; int n = 0, i, x = a->x, y = a->y;

	z[0] = (int16_t)x; z[1] = (int16_t)y; n = 1;
	for (i = 0; i <= w->punkte && n > 0; i++) {
		const int nx = i < w->punkte ? w->punkt[2 * i] : b->x, ny = i < w->punkte ? w->punkt[2 * i + 1] : b->y;
		n = linie(z, n, x, y, nx, ny); x = nx; y = ny;
	}
	if (n < 2) stirb(n < 0 ? "der Weg ist auf der Karte zu lang" : "Anfang und Ende liegen auf derselben Stelle der Karte", w->name);
	memset(r, 0, sizeof(*r));
	r->town_id_1 = (uint8_t)w->von; r->town_id_2 = (uint8_t)w->nach; r->distance = (uint8_t)w->laenge; r->speed_mod = (int8_t)w->tempo; r->encounters = (uint8_t)w->begegnungen; r->fights = (uint8_t)(w->ueberfaelle * 3);
	free(verlauf[nr - 1]); verlauf[nr - 1] = malloc((size_t)(n + 2) * 4);
	verlauf[nr - 1][0] = verlauf[nr - 1][1] = verlauf[nr - 1][2 * n + 2] = verlauf[nr - 1][2 * n + 3] = -1;
	memcpy(verlauf[nr - 1] + 2, z, (size_t)n * 4);
}

static struct trv_start_point liste[2 * 59 + 2]; static uint8_t wege[2 * 59][6];	/* g_abenteuer.wegweiser zeigt hierher */
static void wegweiser(void)	/* je Ort und Nummer eine Liste der Wege */
{
	const struct skript_landweg *w; int n = 0, i, e, k, m;

	for (i = 1; (w = skript_landweg(i)); i++) for (e = 0; e < 2; e++) {
		const int ort = e ? w->nach : w->von, platz = e ? w->nach_platz : w->von_platz;
		for (k = 0; k < n && !(liste[k].town_id == ort && liste[k].typeindex == platz); k++) { }
		if (k == n) { liste[n].town_id = (int8_t)ort; liste[n].typeindex = (uint8_t)platz; liste[n].linked_travel_routes = wege[n]; memset(wege[n++], 0xff, 6); }
		for (m = 0; wege[k][m] != 0xff; m++) { }
		if (m == 5) stirb("höchstens 5 Wege an einem Wegweiser", w->name);
		wege[k][m] = (uint8_t)i;
	}
	liste[n].town_id = liste[n + 1].town_id = -1;
	g_abenteuer.wegweiser = liste;
}

void welt_aufbauen(void)
{
	const struct skript_ort *o; const struct skript_landweg *w; int i, n = 0, weg = 0; const struct skript_stelle *s;

	if (!welt_da()) return;
	for (i = 0; i < ORTE; i++) g_town_positions[i].x = g_town_positions[i].y = -100;	/* nie anklickbar */
	for (i = 1; (o = skript_ort(i)); i++) { g_town_positions[i - 1].x = (int16_t)o->x; g_town_positions[i - 1].y = (int16_t)o->y; }
	for (i = 1; (w = skript_landweg(i)); i++) ein_weg(i, w);
	for (i = 0; (s = skript_stelle(i)); i++) {	/* nach Wegen geordnet, weil das Skript sie so nennt */
		if (n == STELLEN) stirb("zu viele Stellen an den Wegen", skript_landweg(s->weg)->name);
		if (s->weg != weg) weg = s->weg;
		g_tevents_tab[n].land_route_id = (int8_t)weg; g_tevents_tab[n].position = (uint8_t)s->meile; g_tevents_tab[n].tevent_id = (uint8_t)(i + 1); n++;
	}
	g_tevents_tab[n].land_route_id = -1;
	wegweiser();
}

int16_t *welt_verlauf(int weg) { return welt_da() && weg >= 1 && weg <= WEGE ? verlauf[weg - 1] : NULL; }

/* ---------- Dateien ---------- */
static const char *mit_endung(const char *name, const char *endung) { static char z[80]; snprintf(z, sizeof(z), "%s.%s", name, endung); return z; }
/* Stadt: .DAT (Plan) und .LTX (Texte). Dungeon: .DNG (Karte), .DDT (Kaempfe, Tueren, Treppen), .DTX (Texte) */
static const struct skript_ort *stadtdatei(int index, int *text)
{
	*text = index > ARCHIVE_FILE_CITY_LTX; return index >= ARCHIVE_FILE_CITY_DAT && index <= ARCHIVE_FILE_CITY_LTX + ORTE ? skript_ort(index - (*text ? ARCHIVE_FILE_CITY_LTX : ARCHIVE_FILE_CITY_DAT - 1)) : NULL;
}
int welt_dateinummer(int index)
{
	int text; const struct skript_ort *o = stadtdatei(index, &text);
	return o && o->plan ? (text ? ARCHIVE_FILE_CITY_LTX : ARCHIVE_FILE_CITY_DAT - 1) + o->plan : index;
}
/* Bilder der Stadt: eigener Satz je Stadt, siehe daten_stadtbilder() */
int welt_stadtbild(int index)
{
	switch (index) {
	case ARCHIVE_FILE_HOUSE1_NVF: case ARCHIVE_FILE_HOUSE2_NVF: case ARCHIVE_FILE_HOUSE3_NVF: case ARCHIVE_FILE_HOUSE4_NVF: case ARCHIVE_FILE_TDIVERSE_NVF:
	case ARCHIVE_FILE_TFLOOR1_NVF: case ARCHIVE_FILE_TFLOOR2_NVF: case ARCHIVE_FILE_FINGER_NVF: case ARCHIVE_FILE_LTURM_NVF: return 1;
	}
	return 0;
}
static char aktuell[64]; static int geladen;	/* Unterordner der Bilder, die gerade gelten, "" = die des Spiels */
const char *welt_stadtbilder(void) { return aktuell[0] ? aktuell : NULL; }
/* Bei jedem Vorbereiten der Stadt: der Satz aus dem Stadtplan, oder was der Block bilder des Orts sagt */
static signed char hat[256];	/* zu hat_block: 0 = noch nicht gefragt, 1 = nein, 2 = ja */
static int hat_block(int ort)	/* gemerkt, denn do_town fragt bei jedem Schritt */
{
	if (ort < 0 || ort > 255) return 0;
	if (!hat[ort]) hat[ort] = (signed char)(1 + skript_hat_genau(EV_ort_bilder, ort));
	return hat[ort] == 2;
}
static void satz(char *neu, size_t platz)
{
	const struct skript_ort *const o = skript_ort(gs_town_id); const char *j = o ? daten_stadtbilder(o->datei) : NULL; int i;

	snprintf(neu, platz, "%s", j ? j : "");
	if (o && hat_block(gs_town_id) && skript_ereignis(EV_ort_bilder, gs_town_id, 0, NULL) && skript_ergebnis() >= SKRIPT_TEXT) {
		snprintf(neu, platz, "%s", skript_ergebnis_text());	/* Texte stehen gross in der Schrift des Spiels */
		for (i = 0; neu[i]; i++) neu[i] = (char)tolower((unsigned char)neu[i]);
	}
}
/* In der Stadt bei jedem Schritt: hat ein Merker den Satz geaendert? Dann bereitet das Spiel die Stadt neu vor */
int abenteuer_stadtbilder_anders(void)
{
	char neu[64];
	if (!geladen || !hat_block(gs_town_id)) return 0;
	satz(neu, sizeof(neu)); return strcmp(neu, aktuell) != 0;
}
int abenteuer_stadtbilder_wechsel(void)
{
	char neu[64];

	satz(neu, sizeof(neu));
	if (geladen && !strcmp(aktuell, neu)) return 0;
	snprintf(aktuell, sizeof(aktuell), "%s", neu); geladen = 1;
	return 1;
}

/* Eigene Aussehen von Haeusern (gebaeudearten.json): je Stadt einige Saetze, jedes Feld zeigt einen oder keinen */
static const char *stadt_datei(void) { const struct skript_ort *const o = gs_dungeon_id ? NULL : skript_ort(gs_town_id); return o ? o->datei : NULL; }
static int gewaehlt = -1;	/* Satz, dessen Datei gerade geladen wird */
int abenteuer_aussehen_anzahl(void) { return daten_aussehen_anzahl(stadt_datei()); }
int abenteuer_aussehen_form(int satz) { return daten_aussehen_form(stadt_datei(), satz); }
void abenteuer_aussehen_waehlen(int satz) { gewaehlt = satz; }
signed char abenteuer_aussehen(int x, int y) { const char *const d = stadt_datei(); return d ? (signed char)daten_aussehen_feld(d, x, y) : -1; }

const char *welt_dateiname(int index)
{
	int text, i; const struct skript_ort *o = stadtdatei(index, &text); const char *d;
	static const struct { int ab; char endung[4]; } dungeon[] = { { ARCHIVE_FILE_DNGS - 1, "DNG" }, { ARCHIVE_FILE_DNGS_DDT, "DDT" }, { ARCHIVE_FILE_DNGS_DTX, "DTX" } };

	if (o && o->datei) return mit_endung(o->datei, text ? "LTX" : "DAT");
	if (gewaehlt >= 0 && index >= ARCHIVE_FILE_HOUSE1_NVF && index <= ARCHIVE_FILE_HOUSE4_NVF && (d = daten_aussehen_ordner(stadt_datei(), gewaehlt))) {
		static char z[140]; snprintf(z, sizeof(z), "bilder/gebaeude/%s/%s", d, g_fnames_v302de[index]); return z;
	}
	if (welt_stadtbild(index) && (d = welt_stadtbilder())) { static char z[140]; snprintf(z, sizeof(z), "%s/%s", d, g_fnames_v302de[index]); return z; }
	for (i = 0; i < 3; i++) if (index > dungeon[i].ab && index <= dungeon[i].ab + 15 && (d = skript_dungeondatei(index - dungeon[i].ab))) return mit_endung(d, dungeon[i].endung);
	if (index == ARCHIVE_FILE_SHIPSL_NVF || index == ARCHIVE_FILE_MARBLESL_NVF || index == ARCHIVE_FILE_STONESL_NVF) {	/* eigene Wandbilder des Dungeons, gebaut in daten.c */
		const struct skript_dungeon *const k = skript_dungeon(gs_dungeon_id); const int stil = index == ARCHIVE_FILE_SHIPSL_NVF ? 0 : index == ARCHIVE_FILE_MARBLESL_NVF ? 1 : 2;
		if (k && k->wand && k->bilder == stil) { static char z[80]; snprintf(z, sizeof(z), "%s/%s", k->wand, g_fnames_v302de[index]); return z; }
	}
	return g_fnames_v302de[welt_dateinummer(index)];
}

/* ---------- Texte: Reihenfolge der Textdatei eines eigenen Orts: Namen, zwei Antworten an der Haustuer, zehn Geruechte ---------- */
static int namen_im_ort(void)
{
	const struct location *l; int n = 0;
	for (l = &g_locations_tab[0]; l->pos != -1; l++) if (l->loctype != LOCTYPE_SIGNPOST && l->loctype != LOCTYPE_HARBOR && l->locdata > n) n = l->locdata;
	return n + 1;
}
int welt_haustext(int ort, int sonst) { const struct skript_ort *o = skript_ort(ort); return !o || o->plan ? sonst : namen_im_ort(); }
int welt_geruecht(void) { const struct skript_ort *o = skript_ort(gs_town_id); return !o || o->plan ? 0 : namen_im_ort() + 1 + random_schick(10); }

void welt_texte(int datei)
{
	const struct skript_ort *o; int i;
	for (i = 1; (o = skript_ort(i)); i++) { g_text_ltx_index[235 + i] = (char *)o->titel; if (datei == ARCHIVE_FILE_MAPTEXT_LTX) g_tx_index[i - 1] = (char *)o->titel; }
}

void welt_karte(uint8_t *karte)
{
	const struct skript_ort *o; int i, a;
	abenteuer_eigene_karte(karte);	/* aus ressourcen.json, sonst bleibt die des Spiels */
	for (i = 1; (o = skript_ort(i)); i++) for (a = 0; a < (o->kreuzung ? 1 : 4); a++) karte[(o->y + a / 2) * 320 + o->x + a % 2] = ROT;
}

#define EIGENES_BILD 1000	/* Bildnummern eigener Gegenstandsbilder, GGSTS.NVF hat 165 */
int abenteuer_gegenstandsbild(signed int bild, uint8_t *ziel)
{
	const struct skript_gegenstand *const g = bild >= EIGENES_BILD ? skript_gegenstand(SKRIPT_GEGENSTAND_ERSTER + bild - EIGENES_BILD) : NULL;
	if (!g || !g->bild) return 0;
	memcpy(ziel, g->bild, 256); return 1;
}
/* Eigene Gegenstaende: Werte, Bild und Art vom Vorbild (wie), dazu Name, Gewicht, Preis und Artikel aus dem Skript.
 * Benutzen geht nur mit benutzbar, dann fragt use_item() (seg107.c) das Skript. Kein Haendler fuehrt sie (commonness 0) */
void abenteuer_gegenstaende(void)
{
	const struct skript_gegenstand *g; int i;
	for (i = SKRIPT_GEGENSTAND_ERSTER; i < ITEM_ID__PLATZ && (g = skript_gegenstand(i)); i++) {
		struct item_stats *const s = &g_itemsdat[i];
		*s = g_itemsdat[g->wie];
		if (g->gewicht >= 0) s->weight = (int16_t)g->gewicht;
		if (g->preis >= 0) {
			if (g->preis <= 32767) { s->price_unit = 1; s->price = (int16_t)g->preis; }
			else if (g->preis <= 327670) { s->price_unit = 10; s->price = (int16_t)(g->preis / 10); }
			else { s->price_unit = 100; s->price = (int16_t)(g->preis / 100); }
		}
		if (g->benutzbar) { s->flags.usable = 1; s->flags.herb_potion = 0; }
		else if (!s->flags.herb_potion) s->flags.usable = 0;	/* das Vorbild wuerde seine eigene Wirkung ausloesen */
		s->commonness = 0;
		if (g->bild) s->item_sprite_id = (int16_t)(EIGENES_BILD + i - SKRIPT_GEGENSTAND_ERSTER);
		g_itemsname[i] = g->titel;
		g_item_name_genders[i] = (signed char)(g->artikel >= 0 ? g->artikel : g_item_name_genders[g->wie]);
	}
}

/* Eigene Monster: Bild, Angriffe, Zauber und alles Uebrige vom Vorbild, dazu Name und Werte aus dem Skript.
 * monster_id im Satz ist die eigene Nummer, so findet das Spiel den Namen (g_monnames_index) */
void abenteuer_monster(void)
{
	const struct skript_monster *m; int i;
	for (i = SKRIPT_MONSTER_ERSTER; i < MONSTER_ID__PLATZ && (m = skript_monster(i)); i++) {
		struct monster *const s = &g_monster_dat_buf[i];
		*s = g_monster_dat_buf[m->wie]; s->monster_id = (int8_t)i;
		if (m->le >= 0) s->le = (uint16_t)m->le;
		if (m->ae >= 0) s->ae = (uint16_t)m->ae;
		if (m->mr >= 0) s->mr = (uint16_t)m->mr;
		if (m->tp >= 0) { s->dam1 = (int16_t)m->tp; s->dam2 = 0; }
		if (m->at >= 0) s->at = (int8_t)m->at;
		if (m->pa >= 0) s->pa = (int8_t)m->pa;
		if (m->rs >= 0) s->rs = (int8_t)m->rs;
		if (m->ap >= 0) s->first_ap = (int8_t)m->ap;
		if (m->bp >= 0) s->bp = (int8_t)m->bp;
		g_monnames_index[i] = m->titel;
	}
}
int abenteuer_monster_genus(int nr) { const struct skript_monster *m = skript_monster(nr); return !m ? 0 : m->artikel >= 0 ? m->artikel : m->wie < MONSTER_ID__END ? g_monster_name_genders[m->wie] : 0; }
int abenteuer_monster_bekannt(int nr) { const struct skript_monster *m = skript_monster(nr); return m ? m->wie : nr; }

/* Überfall auf eigenen Wegen (überfälle am Weg): 5 bis 10 Gegner im Kampf WILD8 aus der Kampfliste des Spiels, wie in der Schicksalsklinge */
void abenteuer_wegkampf(void)
{
	const signed int x = g_basepos_x, y = g_basepos_y;
	gs_journey_fight_flag = 0;
	if (!welt_da()) return;
	g_basepos_x = g_basepos_y = 0; gs_show_travel_map = 0;
	g_max_enemies = random_interval(5, 10); g_fig_discard = 1;
	do_fight(FIGHT_ID_WILD8);
	gs_show_travel_map = 1; g_basepos_x = x; g_basepos_y = y;
}

/* fuer das Neuladen im laufenden Spiel, siehe neuladen.c */
const struct abenteuer_zustand *welt_zustand(void)
{
	static const struct abenteuer_zustand z[] = { ZUSTAND(verlauf), ZUSTAND(liste), ZUSTAND(wege), ZUSTAND(aktuell), ZUSTAND(geladen), ZUSTAND(hat),
		ZUSTAND_SPIEL(g_town_positions), ZUSTAND_SPIEL(g_land_routes), ZUSTAND_SPIEL(g_tevents_tab), ZUSTAND_ENDE };
	return z;
}
