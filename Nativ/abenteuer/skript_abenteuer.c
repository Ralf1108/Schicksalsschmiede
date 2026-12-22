/*
 * skript_abenteuer.c - ein Abenteuer aus Skriptdateien (*.ABT)
 *
 * Jeder Punkt der Schnittstelle fragt zuerst das Skript. Antwortet es nicht, gilt das Abenteuer darunter (basis).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "v302de.h"
#include "common.h"
#include "abenteuer.h"
#include "skript.h"
#include "welt.h"
#include "skript_abenteuer.h"
#include "seg002.h"
#include "seg007.h"
#include "seg025.h"
#include "seg092.h"

const char *const skript_ereignisnamen[EV_ZAHL] = {
#define E(n) #n,
	SKRIPT_EREIGNISSE(E)
#undef E
};
static struct abenteuer basis;

#define HELD(p) ((p) ? (int32_t)((p) - g_heroes) : -1)
#define GEGNER(p) ((int32_t)((p) - g_enemy_sheets))

/* ---------- Dungeon und Truhen ---------- */
#define DUNGEONS 16
static struct struct_chest *truhen[DUNGEONS]; static const struct skript_truhe **truhen_skript[DUNGEONS];
struct struct_chest *skript_truhe_jetzt;

struct struct_chest *skript_truhe_suchen(int d, int feld)
{
	struct struct_chest *t = d >= 0 && d < DUNGEONS ? truhen[d] : NULL;
	if (t) for (; t->pos != -1; t++) if (t->pos == feld) return t;
	return NULL;
}
static const struct skript_truhe *vorlage(const struct struct_chest *c, int *schluessel)
{
	int d;
	for (d = 0; d < DUNGEONS; d++) if (truhen[d]) {
		const struct struct_chest *t; int i;
		for (t = truhen[d], i = 0; t->pos != -1; t++, i++) if (t == c) { *schluessel = d << 16 | c->pos; return truhen_skript[d][i]; }
	}
	return NULL;
}
static void truhe_oeffnen(struct struct_chest *c)
{
	struct struct_chest *const alt = skript_truhe_jetzt; int k; const struct skript_truhe *v = vorlage(c, &k);
	if (!v) return;
	skript_truhe_jetzt = c;
	if (v->oeffnen_skript) skript_ereignis(EV_truhe_oeffnen, k, 0, NULL); else if (v->oeffnen) ((void (*)(struct struct_chest *))v->oeffnen)(c);
	skript_truhe_jetzt = alt;
}
static void truhe_beute(struct struct_chest *c)
{
	struct struct_chest *const alt = skript_truhe_jetzt; int k; const struct skript_truhe *v = vorlage(c, &k);
	if (!v) return;
	skript_truhe_jetzt = c;
	if (v->beute_skript) skript_ereignis(EV_truhe_beute, k, 0, NULL);
	else if (v->inhalt >= 0) {
		uint16_t *const l = skript_inhalt_zeiger(v->inhalt);	/* inhalt eines eigenen Abenteuers: 2 Bytes je Gegenstand */
		if (l) skript_truhe_leeren(l, get_ttx(521), get_ttx(522));	/* "... DIE TRUHE ENTHAELT", "DIE TRUHE IST LEER!" */
		else { uint8_t *const bak = c->loot.content; c->loot.content = skript_merker_zeiger(v->inhalt); if (c->loot.content) loot_simple_chest(c); c->loot.content = bak; }	/* Merker des Spiels, wie in der Schicksalsklinge: 1 Byte wie im Original */
	}
	skript_truhe_jetzt = alt;
}
static void truhe_falle(void) { int k; if (skript_truhe_jetzt && vorlage(skript_truhe_jetzt, &k)) skript_ereignis(EV_truhe_falle, k, 0, NULL); }

static void truhen_aufbauen(void)
{
	const struct skript_truhe *v; int i, d, n[DUNGEONS] = { 0 };
	for (i = 0; (v = skript_truhe(i)); i++) if (v->dungeon >= 0 && v->dungeon < DUNGEONS) n[v->dungeon]++;
	for (d = 0; d < DUNGEONS; d++) if (n[d]) { truhen[d] = calloc((size_t)n[d] + 1, sizeof(struct struct_chest)); truhen[d][n[d]].pos = -1; truhen_skript[d] = calloc((size_t)n[d], sizeof(v)); n[d] = 0; }
	for (i = 0; (v = skript_truhe(i)); i++) if (v->dungeon >= 0 && v->dungeon < DUNGEONS) {
		struct struct_chest *c = &truhen[v->dungeon][n[v->dungeon]]; truhen_skript[v->dungeon][n[v->dungeon]++] = v;
		c->pos = v->feld; c->lock.mod = v->schloss; c->ap = v->ap; c->money = v->geld; c->food = v->proviant;
		if (v->oeffnen || v->oeffnen_skript) c->open = truhe_oeffnen;
		c->trap = v->falle_skript ? truhe_falle : v->falle;
		if (v->beute_skript || v->inhalt >= 0) c->loot.func = truhe_beute;
	}
}
static const struct dungeon_daten *a_dungeon(int d)
{
	static struct dungeon_daten w; const struct skript_dungeon *s = skript_dungeon(d);
	if (!s) return basis.dungeon(d);
	w.x = s->eingang[0]; w.y = s->eingang[1]; w.blick = s->eingang[2]; w.ebene = s->eingang[3]; w.bilder = s->bilder; w.abblenden = s->abblenden;
	if (skript_hat_genau(EV_dungeon_bilder, d) && skript_ereignis(EV_dungeon_bilder, d, 0, NULL) && skript_ergebnis() >= SKRIPT_TEXT) {	/* Block bilder: gilt je nach Merkern, etwa je Ebene */
		static const char *const art[] = { "holz", "marmor", "stein" }; char k[8] = ""; int i;	/* Texte stehen gross in der Schrift des Spiels */
		for (i = 0; i < 7 && skript_ergebnis_text()[i]; i++) k[i] = (char)tolower((unsigned char)skript_ergebnis_text()[i]);
		for (i = 0; i < 3; i++) if (!strcmp(k, art[i])) w.bilder = (signed char)i;
	}
	return &w;
}
/* Geld mit Wuerfeln (geld dukaten(1W6)): das Spiel zahlt es nur beim ersten Oeffnen aus, vorher darf jeder Blick neu wuerfeln */
static void geld_wuerfeln(int d)
{
	int i, k, j; for (i = 0; truhen[d][i].pos != -1; i++) {
		const struct skript_truhe *const v = truhen_skript[d][i]; int32_t s = v->geld;
		if (!v->wurf_n) continue;
		for (k = 0; k < v->wurf_n; k++) for (j = 0; j < v->wurf[k].n; j++) s += random_schick(v->wurf[k].seiten) * v->wurf[k].mal;
		truhen[d][i].money = s > 0 ? s : 0;
	}
}
static struct struct_chest *a_truhen(int d) { if (d > 0 && d < DUNGEONS && truhen[d]) geld_wuerfeln(d); return d > 0 && d < DUNGEONS && truhen[d] ? truhen[d] : basis.truhen(d); }
/* erst der Block schritt, dann die Stelle; eine Stelle gilt nur beim Betreten des Felds.
 * In eigenstaendigen Abenteuern ist feld_davor immer gepflegt und beim Betreten des Dungeons -1 */
static void a_dungeon_schritt(void)
{
	const int d = gs_dungeon_id, hier = DNG_POS(gs_dungeon_level, gs_x, gs_y), neu = hier != gs_dng_pos_bak;

	if (!skript_ereignis(EV_dungeon_schritt, d, 0, NULL)) basis.dungeon_schritt();
	if (!skript_dungeon_stellen(d) && !skript_titel()) return;
	if (neu && gs_dungeon_id == d && hier == DNG_POS(gs_dungeon_level, gs_x, gs_y)) skript_ereignis(EV_dungeon_stelle, d << 16 | hier, 0, NULL);
	if (gs_dungeon_id == d) gs_dng_pos_bak = DNG_POS(gs_dungeon_level, gs_x, gs_y);
}
static void a_ort_stelle(int ort, int x, int y) { skript_ereignis(EV_ort_stelle, ort << 16 | x << 8 | y, 0, NULL); }
/* Ein Gebaeude heisst im Skript wie im Stadtplan. Danach geht es weiter wie ueblich, oder die Gruppe steht wieder auf der Strasse */
static int a_gebaeude(int ort, int art, int nummer)
{
	const struct skript_gebaeude *g; int i, erledigt; const int x = gs_x, y = gs_y; const char *const name = art == LOCTYPE_SIGNPOST || art == LOCTYPE_MARKET ? NULL : get_tx(gs_town_locdata);

	for (i = 0; (g = skript_gebaeude(i)) && !(name && g->ort == ort && !strcmp(g->name, name)); i++) { }
	if (!g) return 0;
	skript_ereignis(EV_gebaeude, i, 0, NULL); erledigt = skript_ergebnis() != 0 || art == LOCTYPE_SPECIAL;	/* ein Sondergebaeude hat kein Inneres: die Gruppe bleibt immer davor */
	if (gs_dungeon_id || gs_town_id != ort || gs_show_travel_map || g_game_state != GAME_STATE_MAIN || gs_x != x || gs_y != y) return 1;
	if (erledigt) leave_location();
	return erledigt;
}
/* Unterwegs und an Kreuzungen steht g_basepos fuer die Uhr und das Namensschild auf der Karte (set_town_marker_and_textbox,
 * bis zu 80 Punkte daneben). Textfenster und Dialoge des Skripts gehoeren in die Mitte, wie bei TRV_event() der Schicksalsklinge.
 * Hat das Skript die Lage selbst geaendert (Dungeon, Karte), bleibt sie so. */
static void mittig(int ereignis, int nr)
{
	const signed int x = g_basepos_x, y = g_basepos_y;
	g_basepos_x = g_basepos_y = 0;
	skript_ereignis(ereignis, nr, 0, NULL);
	if (!g_basepos_x && !g_basepos_y) { g_basepos_x = x; g_basepos_y = y; }
}
static void a_weg_stelle(int nr) { mittig(EV_weg_stelle, nr); }
static void a_kreuzung_ankunft(int k) { mittig(EV_kreuzung_ankunft, k); }
static int a_welt_merkmale(int ort) { return (skript_ereignis_da(EV_stadt_merkmale) ? skript_ereignis(EV_stadt_merkmale, ort, 0, NULL) ? skript_ergebnis() : 0 : 0) | (welt_breit(ort) ? STADT_BREIT : 0); }
static void a_kampf_einleitung(int kampf) { const int32_t w[] = { kampf }; if (!skript_ereignis(EV_kampf_einleitung, gs_dungeon_id, 1, w)) basis.kampf_einleitung(kampf); }

/* ---------- Texte als Ergebnis ---------- */
static char *a_kneipe_zechkumpan(void)
{
	static char name[80];
	if (!skript_hat(EV_kneipe_zechkumpan, SKRIPT_ALLE)) return basis.kneipe_zechkumpan();
	skript_ereignis(EV_kneipe_zechkumpan, SKRIPT_ALLE, 0, NULL); snprintf(name, sizeof(name), "%s", skript_ergebnis_text()); return name;
}
/* Das Skript bekommt person, nummer, vorlage und liefert den fertigen Text oder 0 = unveraendert */
static int a_gespraech_text(char *ziel, char *muster, int gespraech, int person, int nummer)
{
	int32_t w[3];
	if (!skript_hat(EV_gespraech_text, gespraech)) return basis.gespraech_text(ziel, muster, gespraech, person, nummer);
	w[0] = person; w[1] = nummer; w[2] = skript_text_neu(muster);
	skript_ereignis(EV_gespraech_text, gespraech, 3, w);
	strcpy(ziel, skript_ergebnis() ? skript_ergebnis_text() : muster); return 1;
}

/* ---------- alle uebrigen Punkte ---------- */
static void a_neues_spiel(void) { skript_ereignis(EV_neues_spiel, SKRIPT_ALLE, 0, NULL); }
static void a_zeit_tick(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_zeit_tick, SKRIPT_ALLE, 0, w)) basis.zeit_tick(); }
static void a_zeit_5min(int32_t a) { const int32_t w[] = { a }; if (!skript_ereignis(EV_zeit_5min, SKRIPT_ALLE, 1, w)) basis.zeit_5min(a); }
static void a_zeit_stunde(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_zeit_stunde, SKRIPT_ALLE, 0, w)) basis.zeit_stunde(); }
static void a_zeit_tag(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_zeit_tag, SKRIPT_ALLE, 0, w)) basis.zeit_tag(); }
static void a_zeit_monat(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_zeit_monat, SKRIPT_ALLE, 0, w)) basis.zeit_monat(); }
static int a_hebel_da(void) { static const int32_t *w = NULL; return skript_ereignis(EV_hebel_da, SKRIPT_ALLE, 0, w) ? skript_ergebnis() : basis.hebel_da(); }
static void a_hebel(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_hebel, SKRIPT_ALLE, 0, w)) basis.hebel(); }
static void a_dungeon_betreten(int a) { if (skript_titel()) gs_dng_pos_bak = -1; static const int32_t *w = NULL; if (!skript_ereignis(EV_dungeon_betreten, a, 0, w)) basis.dungeon_betreten(a); }
static void a_dungeon_verlassen(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_dungeon_verlassen, SKRIPT_ALLE, 0, w)) basis.dungeon_verlassen(); }
static int a_dungeon_untergang(void) { static const int32_t *w = NULL; return skript_ereignis(EV_dungeon_untergang, SKRIPT_ALLE, 0, w) ? skript_ergebnis() : basis.dungeon_untergang(); }
static int a_tuer(int a, int b) { const int32_t w[] = { a, b }; return skript_ereignis(EV_tuer, SKRIPT_ALLE, 2, w) ? skript_ergebnis() : basis.tuer(a, b); }
static int a_gruppen_vereinen(void) { static const int32_t *w = NULL; return skript_ereignis(EV_gruppen_vereinen, SKRIPT_ALLE, 0, w) ? skript_ergebnis() : basis.gruppen_vereinen(); }
static void a_gegenstand_abgelegt(int a) { static const int32_t *w = NULL; if (!skript_ereignis(EV_gegenstand_abgelegt, a, 0, w)) basis.gegenstand_abgelegt(a); }
static void a_gegenstand_benutzt(int a) { static const int32_t *w = NULL; if (!skript_ereignis(EV_gegenstand_benutzt, a, 0, w)) basis.gegenstand_benutzt(a); }
static int a_kampf_merkmale(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_kampf_merkmale, a, 0, w) ? skript_ergebnis() : basis.kampf_merkmale(a); }
static int a_kampf_ausfall(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_kampf_ausfall, a, 0, w) ? skript_ergebnis() : basis.kampf_ausfall(a); }
static int a_lagerkampf(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_lagerkampf, a, 0, w) ? skript_ergebnis() : basis.lagerkampf(a); }
static void a_kampf_runde(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_kampf_runde, SKRIPT_ALLE, 0, w)) basis.kampf_runde(); }
static void a_kampf_gegner_neu(struct enemy_sheet *a) { const int32_t w[] = { GEGNER(a) }; if (!skript_ereignis(EV_kampf_gegner_neu, SKRIPT_ALLE, 1, w)) basis.kampf_gegner_neu(a); }
static void a_kampf_gegnerzug(struct enemy_sheet *a) { const int32_t w[] = { GEGNER(a) }; if (!skript_ereignis(EV_kampf_gegnerzug, SKRIPT_ALLE, 1, w)) basis.kampf_gegnerzug(a); }
static void a_kampf_gegner_tot(struct enemy_sheet *a) { const int32_t w[] = { GEGNER(a) }; if (!skript_ereignis(EV_kampf_gegner_tot, SKRIPT_ALLE, 1, w)) basis.kampf_gegner_tot(a); }
static int a_kampf_vorteil(const struct struct_hero *a, const struct enemy_sheet *b) { const int32_t w[] = { HELD(a), GEGNER(b) }; return skript_ereignis(EV_kampf_vorteil, SKRIPT_ALLE, 2, w) ? skript_ergebnis() : basis.kampf_vorteil(a, b); }
static int a_kampf_waffenbonus(const struct struct_hero *a) { const int32_t w[] = { HELD(a) }; return skript_ereignis(EV_kampf_waffenbonus, SKRIPT_ALLE, 1, w) ? skript_ergebnis() : basis.kampf_waffenbonus(a); }
static int a_gegner_harmlos(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_gegner_harmlos, a, 0, w) ? skript_ergebnis() : basis.gegner_harmlos(a); }
static void a_nsc_kampfzug(struct struct_hero *a, int b) { const int32_t w[] = { HELD(a), b }; if (!skript_ereignis(EV_nsc_kampfzug, SKRIPT_ALLE, 2, w)) basis.nsc_kampfzug(a, b); }
static int a_nsc_treffen(int a) { const int32_t w[] = { a }; return skript_ereignis(EV_nsc_treffen, SKRIPT_ALLE, 1, w) ? skript_ergebnis() : basis.nsc_treffen(a); }
static void a_nsc_abschied(int a) { static const int32_t *w = NULL; if (!skript_ereignis(EV_nsc_abschied, a, 0, w)) basis.nsc_abschied(a); }
static int a_stadt_merkmale(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_stadt_merkmale, a, 0, w) ? skript_ergebnis() : basis.stadt_merkmale(a); }
static int a_feldart(int a, int b, int c) { const int32_t w[] = { b, c }; return skript_ereignis(EV_feldart, a, 2, w) ? skript_ergebnis() : basis.feldart(a, b, c); }
static int a_wunder_bonus(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_wunder_bonus, a, 0, w) ? skript_ergebnis() : basis.wunder_bonus(a); }
static int a_schmied_zu(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_schmied_zu, a, 0, w) ? skript_ergebnis() : basis.schmied_zu(a); }
static int a_schmied_anfang(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_schmied_anfang, a, 0, w) ? skript_ergebnis() : basis.schmied_anfang(a); }
static void a_schmied_schritt(int a) { static const int32_t *w = NULL; if (!skript_ereignis(EV_schmied_schritt, a, 0, w)) basis.schmied_schritt(a); }
static int a_feilschen_bonus(void) { static const int32_t *w = NULL; return skript_ereignis(EV_feilschen_bonus, SKRIPT_ALLE, 0, w) ? skript_ergebnis() : basis.feilschen_bonus(); }
static void a_schatzkarte(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_schatzkarte, SKRIPT_ALLE, 0, w)) basis.schatzkarte(); }
static int a_ort_betreten(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_ort_betreten, a, 0, w) ? skript_ergebnis() : basis.ort_betreten(a); }
static void a_sondergebaeude(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_sondergebaeude, gs_town_typeindex, 0, w)) basis.sondergebaeude(); }
static void a_auskunft(int a) { static const int32_t *w = NULL; if (!skript_ereignis(EV_auskunft, a, 0, w)) basis.auskunft(a); }
static void a_gespraech_schritt(int a, int b, int c) { const int32_t w[] = { b, c }; if (!skript_ereignis(EV_gespraech_schritt, a, 2, w)) basis.gespraech_schritt(a, b, c); }
static int a_kneipe_geruecht(void) { static const int32_t *w = NULL; return skript_ereignis(EV_kneipe_geruecht, SKRIPT_ALLE, 0, w) ? skript_ergebnis() : basis.kneipe_geruecht(); }
static int a_kneipe_auftrag(void) { static const int32_t *w = NULL; return skript_ereignis(EV_kneipe_auftrag, SKRIPT_ALLE, 0, w) ? skript_ergebnis() : basis.kneipe_auftrag(); }
static void a_kneipe_folgen(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_kneipe_folgen, SKRIPT_ALLE, 0, w)) basis.kneipe_folgen(); }
static int a_weg_gesperrt(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_weg_gesperrt, a, 0, w) ? skript_ergebnis() : basis.weg_gesperrt(a); }
static void a_weg_vorstrecke(int a, int b) { const int32_t w[] = { a, b }; if (!skript_ereignis(EV_weg_vorstrecke, SKRIPT_ALLE, 2, w)) basis.weg_vorstrecke(a, b); }
static int a_weg_umkehr(int a) { static const int32_t *w = NULL; return skript_ereignis(EV_weg_umkehr, a, 0, w) ? skript_ergebnis() : basis.weg_umkehr(a); }
static void a_weg_abzweig(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_weg_abzweig, SKRIPT_ALLE, 0, w)) basis.weg_abzweig(); }
static void a_reise_tag(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_reise_tag, SKRIPT_ALLE, 0, w)) basis.reise_tag(); }
static int a_reise_treffen(void) { static const int32_t *w = NULL; return skript_ereignis(EV_reise_treffen, SKRIPT_ALLE, 0, w) ? skript_ergebnis() : basis.reise_treffen(); }
static int a_hafen_nummer(int a, int b) { const int32_t w[] = { a, b }; return skript_ereignis(EV_hafen_nummer, SKRIPT_ALLE, 2, w) ? skript_ergebnis() : basis.hafen_nummer(a, b); }
static int a_hafen_betreten(void) { static const int32_t *w = NULL; return skript_ereignis(EV_hafen_betreten, SKRIPT_ALLE, 0, w) ? skript_ergebnis() : basis.hafen_betreten(); }
static void a_seereise_beginn(int a) { const int32_t w[] = { a }; if (!skript_ereignis(EV_seereise_beginn, SKRIPT_ALLE, 1, w)) basis.seereise_beginn(a); }
static int a_seereise_treffen(void) { static const int32_t *w = NULL; return skript_ereignis(EV_seereise_treffen, SKRIPT_ALLE, 0, w) ? skript_ergebnis() : basis.seereise_treffen(); }
/* Gibt es einen Block ohne Nummer, laeuft der und startet das einzelne Ereignis selbst mit dem Befehl reiseereignis */
static void a_reiseereignis(int a)
{
	const int32_t w[] = { a };
	if (skript_stelle(a - 1)) a_weg_stelle(a);	/* eigene Welt: alle Ereignisse am Weg sind Stellen */
	else if (skript_hat_genau(EV_reiseereignis, SKRIPT_ALLE)) skript_ereignis(EV_reiseereignis, SKRIPT_ALLE, 1, w);
	else if (!skript_ereignis(EV_reiseereignis, a, 0, w)) basis.reiseereignis(a);
}
static void a_reise_begegnung(int a) { static const int32_t *w = NULL; if (welt_da() && skript_hat(EV_reise_begegnung, a)) mittig(EV_reise_begegnung, a); else if (!skript_ereignis(EV_reise_begegnung, a, 0, w)) basis.reise_begegnung(a); }
static void a_reise_kampf(void) { static const int32_t *w = NULL; if (!skript_ereignis(EV_reise_kampf, SKRIPT_ALLE, 0, w)) basis.reise_kampf(); }
static void a_seeereignis(int a) { static const int32_t *w = NULL; if (!skript_ereignis(EV_seeereignis, a, 0, w)) basis.seeereignis(a); }

/* Wegweiser oder Haefen: der n-te ohne eigene Wege bekommt die n-te Liste der Spieldatei. Ergebnis NULL = keine im Skript */
static struct trv_start_point *wegeliste(int hafen)
{
	const struct skript_weg *g; struct trv_start_point *l; int i, n = 0, nr = 0;
	for (i = 0; (g = skript_weg(i)); i++) n += g->hafen == hafen;
	if (!n) return NULL;
	l = calloc((size_t)n + 2, sizeof(*l)); n = 0;
	for (i = 0; (g = skript_weg(i)); i++) if (g->hafen == hafen) {
		l[n].town_id = g->ort; l[n].typeindex = (uint8_t)g->platz; l[n].linked_travel_routes = g->wege ? g->wege : wege_original(hafen, nr++);
		if (!l[n++].linked_travel_routes) { abenteuer_neuladen_fehler(hafen ? "zu viele Haefen ohne eigene Wege" : "zu viele Wegweiser ohne eigene Wege"); fprintf(stderr, "Skript: zu viele %s ohne eigene Wege\n", hafen ? "Haefen" : "Wegweiser"); exit(1); }
	}
	l[n].town_id = l[n + 1].town_id = -1; return l;
}
static struct spielbeginn lage_beginn;	/* g_abenteuer.beginn zeigt hierher */
static const struct spielbeginn *anfangslage(void)
{
	struct spielbeginn *const b = &lage_beginn; const int32_t *w = skript_beginn(); signed char *z = (signed char *)b; int i;
	if (!w) return NULL;
	for (i = 0; i < 13; i++) z[i] = (signed char)w[i];
	return b;
}

int abenteuer_skript_laden(const char *ordner, const struct abenteuer *b)
{
	const int n = skript_lade_ordner(ordner); struct abenteuer a;

	if (n <= 0) return n;
	abenteuer_setzen(skript_titel() ? &abenteuer_leer : b); basis = g_abenteuer; a = basis;
#define E(n) if (skript_ereignis_da(EV_##n)) a.n = a_##n;
	E(neues_spiel)
	E(dungeon_schritt)
	E(ort_stelle)
	E(kreuzung_ankunft)
	E(gebaeude)
	if (skript_ereignis_da(EV_dungeon_stelle) || skript_titel()) a.dungeon_schritt = a_dungeon_schritt;
	if (skript_titel()) a.dungeon_betreten = a_dungeon_betreten;
	if (skript_ereignis_da(EV_weg_stelle)) a.reiseereignis = a_reiseereignis;
	E(kampf_einleitung)
	E(kneipe_zechkumpan)
	E(gespraech_text)
	E(zeit_tick)
	E(zeit_5min)
	E(zeit_stunde)
	E(zeit_tag)
	E(zeit_monat)
	E(hebel_da)
	E(hebel)
	E(dungeon_betreten)
	E(dungeon_verlassen)
	E(dungeon_untergang)
	E(tuer)
	E(gruppen_vereinen)
	E(gegenstand_abgelegt)
	E(gegenstand_benutzt)
	E(kampf_merkmale)
	E(kampf_ausfall)
	E(lagerkampf)
	E(kampf_runde)
	E(kampf_gegner_neu)
	E(kampf_gegnerzug)
	E(kampf_gegner_tot)
	E(kampf_vorteil)
	E(kampf_waffenbonus)
	E(gegner_harmlos)
	E(nsc_kampfzug)
	E(nsc_treffen)
	E(nsc_abschied)
	E(stadt_merkmale)
	E(feldart)
	E(wunder_bonus)
	E(schmied_zu)
	E(schmied_anfang)
	E(schmied_schritt)
	E(feilschen_bonus)
	E(schatzkarte)
	E(ort_betreten)
	E(sondergebaeude)
	E(auskunft)
	E(gespraech_schritt)
	E(kneipe_geruecht)
	E(kneipe_auftrag)
	E(kneipe_folgen)
	E(weg_gesperrt)
	E(weg_vorstrecke)
	E(weg_umkehr)
	E(weg_abzweig)
	E(reise_tag)
	E(reise_treffen)
	E(hafen_nummer)
	E(hafen_betreten)
	E(seereise_beginn)
	E(seereise_treffen)
	E(reiseereignis)
	E(reise_begegnung)
	E(reise_kampf)
	E(seeereignis)
#undef E
	truhen_aufbauen(); a.truhen = a_truhen; a.dungeon = a_dungeon;
	{
		const struct spielbeginn *anfang = anfangslage(); struct trv_start_point *w = wegeliste(0), *h = wegeliste(1);
		if (anfang) a.beginn = anfang;
		if (w) a.wegweiser = w;
		if (h) a.haefen = h;
	}
	if (welt_da()) { a.stadt_merkmale = a_welt_merkmale; if (!skript_ereignis_da(EV_kneipe_geruecht)) a.kneipe_geruecht = welt_geruecht; }
	abenteuer_setzen(&a); welt_aufbauen();
	return n;
}

/* fuer das Neuladen im laufenden Spiel, siehe neuladen.c */
const struct abenteuer_zustand *skript_abenteuer_zustand(void)
{
	static const struct abenteuer_zustand z[] = { ZUSTAND(basis), ZUSTAND(truhen), ZUSTAND(truhen_skript), ZUSTAND(skript_truhe_jetzt), ZUSTAND(lage_beginn), ZUSTAND_ENDE };
	return z;
}
