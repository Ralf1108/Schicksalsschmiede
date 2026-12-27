/* Attrappen und Testtreiber: ersetzen Bild, Eingabe, Kaempfe und Orte (Linker --wrap), protokollieren jeden Aufruf
 * und antworten wiederholbar aus einem eigenen Zufallsgenerator. Danach wird der ganze Spielzustand zusammengefasst. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>

#include "v302de.h"
#include "common.h"
#include "abenteuer.h"
#include "skript.h"
#include "daten.h"
#include "seg001.h"
#include "seg002.h"
#include "seg007.h"
#include "seg025.h"
#include "seg026.h"
#include "seg028.h"
#include "seg030.h"
#include "seg032.h"
#include "seg039.h"
#include "seg041.h"
#include "seg059.h"
#include "seg060.h"
#include "seg066.h"
#include "seg075.h"
#include "seg076.h"
#include "seg092.h"
#include "seg063.h"
#include "seg074.h"
#include "seg093.h"
#include "seg095.h"
#include "seg097.h"
#include "seg105.h"
#include "seg107.h"
#include "seg109.h"
#include "seg003.h"
#include "seg024.h"
#include "seg027.h"
#include "seg073.h"
#include "seg077.h"
#include "seg078.h"
#include "seg079.h"
#include "seg080.h"
#include "seg081.h"
#include "seg082.h"
#include "seg083.h"
#include "seg084.h"
#include "seg085.h"
#include "seg086.h"
#include "seg087.h"
#include "seg088.h"
#include "seg089.h"
#include "seg117.h"
#include "seg090.h"
#include "seg091.h"

/* ---------- Protokoll ---------- */
static uint32_t hash1, hash2, rnd, budget;
static int mitschrift, laeuft, bilder; /* bilder = echter Kampf: braucht Bildgroessen und mehr Zeit */
#define GRENZE (bilder ? 4000000u : 60000u)
EM_JS(void, js_zeile, (const char *p), { Module.zeile(p); });
EM_JS(void, js_abbruch, (int art), { throw { abbruch: art, ort: Error().stack }; });

static void misch(const void *p, size_t n)
{
	const uint8_t *b = p;
	while (n--) { hash1 = (hash1 ^ *b) * 16777619u; hash2 = (hash2 + *b++) * 2654435761u; hash2 ^= hash2 >> 15; }
}
void pruefe_budget(void) { if (laeuft && ++budget > GRENZE) js_abbruch(2); }
/* Abdeckung liegt ausserhalb des Speicherabbilds, also in JS. Schleifen ohne Bedienung enden nach 3 Mio. Aufrufen. */
EM_JS(void, js_funktion, (const char *p), { Module.funktion(p); });
static uint8_t gesehen[2048]; static uint32_t aufrufe;
void funktion_erreicht(int id, const char *name)
{
	if (!laeuft) return;
	if (id >= 0 && id < 2048 && !gesehen[id]) { gesehen[id] = 1; js_funktion(name); }
	if (++aufrufe > (bilder ? 40000000 : 3000000)) js_abbruch(2);
}
/* vom Skript je Zeile; die Nummer haelt die Zahl der Aufrufe klein */
EM_JS(void, js_zeile_erreicht, (const char *d, int z), { Module.skriptzeile(d, z); });
void skript_erreicht(const char *datei, int zeile)
{
	static const char *d; static int z;
	if (!laeuft) return;
	if (d != datei || z != zeile) js_zeile_erreicht(d = datei, z = zeile);
	if (++aufrufe > (bilder ? 40000000 : 3000000)) js_abbruch(2);
}
static void logge(const char *fmt, ...)
{
	static char z[8192];
	va_list a;
	if (!laeuft) return;
	va_start(a, fmt); vsnprintf(z, sizeof(z), fmt, a); va_end(a);
	misch(z, strlen(z) + 1);
	if (mitschrift) js_zeile(z);
	if ((budget += 100) > GRENZE) js_abbruch(2);
}
static int wuerfel(int n) { rnd = rnd * 1103515245u + 12345u; return n > 0 ? (int)((rnd >> 16) % (unsigned)n) : 0; }

/* ---------- Attrappen ---------- */
static int start_phase = 1; /* beim Start: immer die erste Auswahl */
static const char *S(const char *s) { return s ? s : "(null)"; }

/* Loesungsweg (loesung.mjs): Antworten kommen aus JS, Kaempfe gelten als gewonnen */
static int spielt, eingabe;
EM_JS(int, js_antwort, (const char *kopf, const char *liste), { return Module.antwort(kopf, liste); });
EM_JS(void, js_eingabe, (const char *kopf, char *ziel), { Module.eingabe(kopf, ziel); });
EM_JS(int, js_startwahl, (const char *kopf, const char *liste), { return Module.startwahl ? Module.antwort(kopf, liste, Module.startwahl) : 1; });	/* Startmenue, nur in menue.mjs */
static int antworten_lassen(const char *kopf, int n, va_list a)
{
	static char l[4096]; int i; l[0] = 0;
	for (i = 0; i < n; i++) { strncat(l, S(va_arg(a, char *)), sizeof(l) - strlen(l) - 2); strcat(l, "\n"); }
	return start_phase && !spielt ? js_startwahl(S(kopf), l) : js_antwort(S(kopf), l);
}

static int umbricht;	/* wie GUI_count_lines(): Umbrueche landen im uebergebenen Text. Nur im Sprachtest, sonst traefe es auch Texte des Spiels */
EMSCRIPTEN_KEEPALIVE void fenster_umbrechen(int an) { umbricht = an; }
static void umbrechen(char *s) { if (umbricht && s && (s = strchr(s, ' '))) *s = 0x0d; }
void __wrap_GUI_output(char *s) { if (spielt) js_antwort(S(s), NULL); else if (start_phase) js_startwahl(S(s), NULL); logge("GUI_output(%s)", S(s)); umbrechen(s); }
static int wild;
signed int __wrap_GUI_input(char *s, const signed int digits)
{
	int r = 0, i, m = 1;
	if (spielt) { js_eingabe(S(s), g_text_input_buf); return digits > 4 ? 0 : atoi(g_text_input_buf); }
	if (!s || !*s) { logge("GUI_input(leer)"); return -1; }
	if (digits) {
		for (i = 0; i < digits && i < 4; i++) m *= 10;
		r = wuerfel(6) ? wuerfel(m) : -1;
		if (r >= 0) sprintf(g_text_input_buf, "%d", r); else g_text_input_buf[0] = 0;
	}
	if (wild && digits > 4 && wuerfel(3)) { static const char *const loesung[] = { "MARBO", "SPINNENNETZ", "MACTANS", "TAIRACH" }; strcpy(g_text_input_buf, loesung[wuerfel(4)]); r = 0; }
	logge("GUI_input(%s,%d)=%d", s, digits, r);
	return r;
}
static int g_autofight_echt;	/* im ausgekaempften Kampf: Computerkampf ohne Magie */
static signed int bool_antwort(char *s) { if (g_autofight_echt) { logge("GUI_bool(%s)=0 im Kampf", S(s)); return 0; } if (spielt) return js_antwort(S(s), "JA\nNEIN\n") == 1; int r = start_phase ? 1 : wuerfel(3) > 0; logge("GUI_bool(%s)=%d", S(s), r); return r; }
signed int __wrap_GUI_bool(char *s) { const int r = bool_antwort(s); umbrechen(s); return r; }
signed int __wrap_GUI_radio(char *kopf, const signed int n, ...)
{
	va_list a; int i, r = start_phase ? 1 : (wuerfel(9) ? wuerfel((signed char)n) + 1 : -1);
	if (g_autofight_echt && (signed char)n == 13) r = 11;	/* Kampfmenue: COMPUTERKAMPF */
	else if (spielt || start_phase) { va_start(a, n); r = antworten_lassen(kopf, (signed char)n, a); va_end(a); }
	if (bilder && n == 13 && (wuerfel(5) || r == 12)) r = 11; /* Kampfmenue: meist COMPUTERKAMPF, nie VERLASSEN */
	logge("GUI_radio(%s,%d)=%d", S(kopf), n, r); umbrechen(kopf);
	va_start(a, n); for (i = 0; i < (signed char)n; i++) logge("  %s", S(va_arg(a, char *))); va_end(a);
	return r;
}
signed int __wrap_GUI_dialogbox(unsigned char *bild, char *name, char *text, signed int n, ...)
{
	va_list a; int i, r = (signed char)n ? (wuerfel(12) ? wuerfel((signed char)n) + 1 : -1) : -1;
	if (spielt) { va_start(a, n); r = antworten_lassen(text, (signed char)n, a); va_end(a); }
	logge("GUI_dialogbox(%d,%s,%s,%d)=%d", bild != NULL, S(name), S(text), n, r);
	va_start(a, n); for (i = 0; i < (signed char)n; i++) logge("  %s", S(va_arg(a, char *))); va_end(a);
	return r;
}
void __wrap_GUI_dialog_na(const signed int kopf, char *t) { logge("GUI_dialog_na(%d,%s)", kopf, S(t)); }
static int kampf_ausgang, proben;	/* Loesungsweg: 0 gewonnen, 1 verloren, 2 geflohen, -1 wirklich auskaempfen (Computerkampf); Proben 1 = gelingen, -1 = misslingen, -99 = Patzer, 0 = Wuerfel */
extern void skript_patzer(int p);
static int probe(int r) { if (!spielt || !proben) return r; skript_patzer(proben == -99); return proben; }	/* der Wurf davor kann ein Patzer gewesen sein, hier zaehlt nur die Vorgabe */
signed int __real_test_talent(const struct struct_hero *, const signed int, signed char); signed int __real_test_attrib(const struct struct_hero *, const signed int, const signed int);
signed int __wrap_test_talent(const struct struct_hero *h, const signed int t, signed char e) { const int r = __real_test_talent(h, t, e); return probe(r); }
signed int __wrap_test_attrib(const struct struct_hero *h, const signed int t, const signed int e) { const int r = __real_test_attrib(h, t, e); return probe(r); }
signed int __real_test_spell(struct struct_hero *, const signed int, signed char);
signed int __wrap_test_spell(struct struct_hero *h, const signed int t, signed char e) { const int r = __real_test_spell(h, t, e); return h->typus < HERO_TYPE_HEXE || r == -99 ? r : probe(r); }	/* wer nicht zaubern kann oder zu wenig Astralenergie hat, wuerfelt nicht */
static int flucht_zuletzt;	/* wohin die Flucht aus dem letzten Kampf gefuehrt haette, fuer Tests: *flucht */
signed int __real_do_fight(const signed int);
signed int __wrap_do_fight(const signed int id)
{
	int i, r = wuerfel(8); r = r < 5 ? 0 : r - 4;
	if (id == 0) { logge("do_fight(0)"); return 0; }
	if (spielt && kampf_ausgang == -1) { const int b = bilder; g_autofight_echt = bilder = 1; r = __real_do_fight(id); g_autofight_echt = 0; bilder = b; logge("do_fight(%d)=%d ausgekaempft", id, r); return r; }
	if (spielt) { char t[30]; sprintf(t, "KAMPF %d", id); js_antwort(t, NULL); r = kampf_ausgang; }
	logge("do_fight(%d)=%d lose=%d init=%d max=%d esc=%d,%d,%d,%d", id, r, g_fig_discard, g_fig_initiative, g_max_enemies,
		g_fig_escape_position[0], g_fig_escape_position[1], g_fig_escape_position[2], g_fig_escape_position[3]);
	flucht_zuletzt = g_fig_escape_position[0];
	for (i = 0; i < 4; i++) g_fig_escape_position[i] = 0;
	g_fig_initiative = 0; g_max_enemies = 0;
	return r;
}
static signed int held(const char *n, char *t, int abbruch)
{
	int r, k, frei[7], c = 0;
	for (k = 0; k < 7; k++) if (get_hero(k)->typus && get_hero(k)->group_id == gs_active_group_id && !get_hero(k)->flags.dead) frei[c++] = k;
	if (spielt && c) { char l[400] = "\x02\n"; for (k = 0; k < c; k++) { strcat(l, get_hero(frei[k])->alias); strcat(l, "\n"); } r = js_antwort(S(t), l); return r < 1 ? (abbruch ? -1 : frei[0]) : frei[r - 1]; }
	r = (!c || (abbruch && !wuerfel(8))) ? (abbruch ? -1 : 0) : frei[wuerfel(c)];
	logge("%s(%s)=%d", n, S(t), r);
	return r;
}
signed int __wrap_select_hero_ok(char *t) { return held("select_hero_ok", t, 1); }
signed int __wrap_select_hero_ok_forced(char *t) { return held("select_hero_ok_forced", t, 0); }
signed int __wrap_select_hero_from_group(char *t) { return held("select_hero_from_group", t, 1); }
void __wrap_do_location(void)
{
	if (!laeuft) js_abbruch(1); /* Spiel ist bereit */
	if (spielt && gs_town_loc_type == LOCTYPE_WILDCAMP) { timewarp_until_time_of_day(HOURS(8)); return; }	/* sonst bleibt es auf der Reise Nacht */
	logge("do_location(typ=%d,index=%d,daten=%d)", gs_town_loc_type, gs_town_typeindex, gs_town_locdata);
}
void __real_do_dungeon(void);
void __real_do_town(void);
void __wrap_do_town(void) { if (!laeuft) js_abbruch(1); __real_do_town(); }	/* oder auf der Straße */
void __wrap_do_dungeon(void) { if (!laeuft) js_abbruch(1); __real_do_dungeon(); }	/* eigenes Abenteuer beginnt im Dungeon */
void __wrap_handle_gui_input(void) { if (spielt) { g_action_id = eingabe; eingabe = 0; return; } static const int a[] = { 0, 0, 1, 129, 130, 131, 132, 133, 134, 135, 136, 137 }; g_action_id = a[wuerfel(12)]; logge("handle_gui_input()=%d", (int)g_action_id); }
void __wrap_handle_movement_input(void) { __wrap_handle_gui_input(); }	/* WASD des Hauptprojekts: dieselbe Eingabe beim Laufen */

#define STUMM0(n) void __wrap_##n(void) { logge(#n "()"); }
#define STUMM1(n) void __wrap_##n(const signed int a) { logge(#n "(%d)", a); }
#define STUMMU(n) void __wrap_##n(uint16_t a) { logge(#n "(%d)", a); }
#define STILL0(n) void __wrap_##n(void) {}
STUMM0(do_merchant) STUMM0(do_smith) STUMM0(do_temple) STUMM0(do_tavern) STUMM0(do_inn) STUMM0(do_healer) STUMM0(talk_merchant)
STUMM0(show_treasure_map) int32_t __wrap_bf_schatzkarte(int n, const int32_t *w) { logge("show_treasure_map()"); return 0; }
 STUMM0(show_hyggelik_ani) STUMM0(final_intro) STUMM0(show_outro) STUMM0(show_automap)
STUMM0(disable_ani) STUMM0(draw_main_screen) STUMM0(draw_status_line) STUMM0(GRP_merge) STUMM0(GRP_split)
STUMM1(load_ani) STUMM1(load_in_head) STUMM1(play_voc) STUMM1(vsync_or_key) STUMM1(status_menu)
STUMMU(init_ani)
STILL0(refresh_colors) STILL0(update_wallclock) STILL0(wait_for_keypress) STILL0(call_mouse) STILL0(call_mouse_bg) STILL0(draw_compass)
STILL0(game_over_screen)
void __real_write_chr_temp(const signed int);
void __real_save_npc(const signed int);
void __wrap_write_chr_temp(const signed int a) { if (spielt) __real_write_chr_temp(a); else logge("write_chr_temp(%d)", a); }
void __wrap_save_npc(const signed int a) { if (spielt) __real_save_npc(a); else logge("save_npc(%d)", a); }
void __real_wait_for_vsync(void);
void __real_set_and_spin_lock(void);
void __wrap_set_and_spin_lock(void) { if (!spielt) __real_set_and_spin_lock(); }	/* wartet auf die Uhr, die es hier nicht gibt */
void __wrap_wait_for_vsync(void) { if (bilder) __real_wait_for_vsync(); } /* treibt den Zeitgeber, den Kampfbilder brauchen */
int32_t __real_process_nvf_extraction(struct nvf_extract_desc *nvf);
int32_t __wrap_process_nvf_extraction(struct nvf_extract_desc *nvf) { return bilder ? __real_process_nvf_extraction(nvf) : 0; }

/* ---------- Zustand ---------- */
struct merker { const char *name; void *p; int len; };
/* erst nur die Deklarationen aus datseg_status.h, dann die Liste */
#define STATUS_VAR(off, len, var)
#define STATUS_DUMMY(off, len, var)
#define STATUS_PTR(off, len, var)
#define STATUS_SKIP(off, len, var)
#include "datseg_status.h"
#undef STATUS_VAR
#undef STATUS_DUMMY
#undef STATUS_PTR
#undef STATUS_SKIP
static const struct merker merker[] = {
#define STATUS_VAR(off, len, var) { #var, (void*)&(var), (len) },
#define STATUS_DUMMY(off, len, var)
#define STATUS_PTR(off, len, var)
#define STATUS_SKIP(off, len, var)
#include "datseg_status.h"
#undef STATUS_VAR
#undef STATUS_DUMMY
#undef STATUS_PTR
#undef STATUS_SKIP
};
#define ANZ_MERKER ((int)(sizeof(merker) / sizeof(merker[0])))
#define HELDEN_BYTES (7 * (int)sizeof(struct struct_hero))
static uint8_t vorher[16384], helden_vorher[7 * sizeof(struct struct_hero)], karte_vorher[512];

static void vergleiche(const char *name, const uint8_t *alt, const uint8_t *neu, int n)
{
	int i, z = 0;
	if (!memcmp(alt, neu, n)) return;
	for (i = 0; i < n; i++) if (alt[i] != neu[i] && z++ < 24) logge("= %s[%d] %d->%d", name, i, alt[i], neu[i]);
	if (z >= 24) { uint32_t h = 2166136261u; for (i = 0; i < n; i++) h = (h ^ neu[i]) * 16777619u; logge("= %s insgesamt %d Bytes, Summe %08x", name, z, h); }
}
static void merke_zustand(void)
{
	int i, o = 0;
	for (i = 0; i < ANZ_MERKER; o += merker[i++].len) memcpy(vorher + o, merker[i].p, merker[i].len);
	memcpy(helden_vorher, g_heroes, HELDEN_BYTES); memcpy(karte_vorher, g_dng_map, 512);
}
/* Schreibt alle Unterschiede zum Beginn des Falls ins Protokoll; auch nach einem Abbruch aufrufbar */
EMSCRIPTEN_KEEPALIVE void ende(void)
{
	int i, o = 0; char n[16];
	budget = aufrufe = 0;
	for (i = 0; i < ANZ_MERKER; o += merker[i++].len) { vergleiche(merker[i].name, vorher + o, merker[i].p, merker[i].len); budget = 0; }
	for (i = 0; i < 7; i++) { sprintf(n, "held%d", i); vergleiche(n, helden_vorher + i * sizeof(struct struct_hero), (uint8_t*)get_hero(i), sizeof(struct struct_hero)); budget = 0; }
	vergleiche("karte", karte_vorher, g_dng_map, 512);
	logge("= sonst: zustand=%d neu=%d blende=%d feld=%d zufall=%04x breite=%d", g_game_state, g_request_refresh, g_fading_state, gs_dng_pos_bak, g_random_schick_seed, g_textbox_width);
	laeuft = 0;
}
extern const char *g_dsa_last_func;
EMSCRIPTEN_KEEPALIVE const char *zuletzt(void) { return g_dsa_last_func; }
EMSCRIPTEN_KEEPALIVE uint32_t summe1(void) { return hash1; }
EMSCRIPTEN_KEEPALIVE uint32_t summe2(void) { return hash2; }

/* ---------- Ausgangslage ---------- */
static const char *const streuen[] = { "gs_dng", "gs_quest", "gs_got", "gs_tevent", "gs_informer", "gs_known", "gs_beorn", "gs_olvir", "gs_swafnild",
	"gs_isleif", "gs_ragna", "gs_jurge", "gs_umbrik", "gs_eliane", "gs_algrid", "gs_tiomar", "gs_hermit", "gs_estorik", "gs_otta", "gs_daspota", "gs_thorwal", "gs_phex", "gs_unicorn_get", NULL };
#define WILD 100000
static void lage(uint32_t saat)
{
	int i, k;
	rnd = saat * 2654435761u + 99991u; wuerfel(2);
	g_random_schick_seed = (uint16_t)(saat * 7919u + 12345u); g_random_schick_seed2 = (int16_t)(saat * 31u & 0x7fff);
	gs_day_of_month = 1 + wuerfel(30); gs_month = 1 + wuerfel(12); gs_day_timer = HOURS(wuerfel(24));
	gs_unicorn_hero_ptr = get_hero(0); gs_ruin_hero = get_hero(0);
	g_autofight = 0; g_game_state = GAME_STATE_MAIN; g_dialogbox_lock = 0; g_textbox_width = 3;
	if (saat % 4 == 0) return; /* jede vierte Saat: unberuehrter Spielstand */
	for (i = 0; i < ANZ_MERKER; i++) for (k = 0; streuen[k]; k++)
		if (!strncmp(merker[i].name, streuen[k], strlen(streuen[k]))) {
			if (strstr(merker[i].name, "chest")) ; /* Listen mit Endezeichen */
			else if (merker[i].len <= 2 && !wuerfel(4)) memset(merker[i].p, 0, merker[i].len), *(uint8_t*)merker[i].p = wuerfel(3);
			else if (strstr(merker[i].name, "flags") && !wuerfel(2)) ((uint8_t*)merker[i].p)[wuerfel(merker[i].len)] = 1;
			break;
		}
	for (i = 0; i < 7; i++) if (get_hero(i)->typus) {
		get_hero(i)->le = 5 + wuerfel(get_hero(i)->le_max > 5 ? get_hero(i)->le_max - 4 : 1);
		for (k = 0; k < 3; k++) give_new_item_to_hero(get_hero(i), 1 + wuerfel(250), 1, 1 + wuerfel(3));
	}
	if (saat < WILD) return;
	/* Wilde Lage, nur zum Vergleich zweier Fassungen: volle Rucksaecke, seltene Merkerwerte, geteilte Gruppe, Blickrichtung */
	for (i = 0; i < 7; i++) if (get_hero(i)->typus) {
		for (k = HERO_INVENTORY_SLOT_KNAPSACK_1; k < NR_HERO_INVENTORY_SLOTS; k++) if (wuerfel(4)) { get_hero(i)->inventory[k].item_id = 1 + wuerfel(252); get_hero(i)->inventory[k].quantity = 1; }
		if (!wuerfel(3)) get_hero(i)->ae = wuerfel(get_hero(i)->ae_max + 1);
		if (!wuerfel(5)) get_hero(i)->flags.encouraged = 1;
		if (!wuerfel(5)) get_hero(i)->flags.gods_pissed = 1;
	}
	for (i = 0; i < ANZ_MERKER; i++) for (k = 0; streuen[k]; k++)
		if (!strncmp(merker[i].name, streuen[k], strlen(streuen[k])) && !strstr(merker[i].name, "chest") && !strstr(merker[i].name, "loot")) {
			if (merker[i].len <= 2 && !wuerfel(4)) *(uint8_t*)merker[i].p = wuerfel(8);
			else if (merker[i].len > 4 && merker[i].len < 40) ((uint8_t*)merker[i].p)[wuerfel(merker[i].len)] = wuerfel(5);
			break;
		}
	for (i = 0; i < 10; i++) gs_treasure_maps[i] = wuerfel(3);
	gs_viewdir = wuerfel(4); gs_deathtrap = !wuerfel(4) * (1 + wuerfel(2)); gs_deathtrap_steps = 1 + wuerfel(30);
	set_party_money(wuerfel(3) ? wuerfel(30000) : wuerfel(50));
	if (!wuerfel(3) && get_hero(1)->typus) { get_hero(1)->group_id = 1; gs_group_member_counts[1]++; gs_group_member_counts[0]--; }
	if (get_hero(5)->typus && !wuerfel(6)) get_hero(5)->flags.dead = 1;
	/* was sonst nie vorkommt: Gegenstaende der Handlung, verfluchte Helden, spaete Monate, laufende Uhren */
	{
		static const unsigned char selten[] = { ITEM_ID_DAS_SCHWERT_GRIMRING, ITEM_ID_SEIL, ITEM_ID_STRICKLEITER, ITEM_ID_HAMMER, ITEM_ID_KRIEGSBEIL, ITEM_ID_ORKDOKUMENT, ITEM_ID_SCHULDBUCH, ITEM_ID_EMPFEHLUNGSSCHREIBEN__HETMAN, ITEM_ID_BEUTEL, ITEM_ID_LANGBOGEN, ITEM_ID_PFEIL };
		for (i = 0; i < 3; i++) if (get_hero(i)->typus && wuerfel(2)) get_hero(i)->inventory[HERO_INVENTORY_SLOT_KNAPSACK_1 + i].item_id = selten[wuerfel((int)sizeof(selten))];
	}
	k = wuerfel(6); if (get_hero(k)->typus && wuerfel(2)) { if (wuerfel(2)) get_hero(k)->flags.renegade = 1; else get_hero(k)->flags.transformed = 1; }
	if (wuerfel(2)) { gs_year = 15 + wuerfel(3); gs_day_of_week = wuerfel(7); gs_got_main_quest = 1; gs_quested_months = wuerfel(12); gs_npc_months = wuerfel(8); }
	if (!wuerfel(3)) { gs_dng07_poison_timer = 1 + wuerfel(900); gs_drug_timer = wuerfel(3); gs_unicorn_get_map = 1; gs_unicorn_timer_hours = wuerfel(40); gs_dng02_sphaerenriss_timer_hours = wuerfel(8); }
	if (!wuerfel(4)) { gs_year = 17; gs_month = 10; gs_day_of_month = 8 + wuerfel(8); }
	gs_orcdocument_read_flag = wuerfel(2); if (wuerfel(2)) { gs_got_main_quest = 0; gs_heard_announce = wuerfel(2); }
	gs_journey_destination_town_id = 1 + wuerfel(52); gs_journey_direction = wuerfel(2) ? JOURNEY_DIRECTION_FORWARD : JOURNEY_DIRECTION_BACKWARD;
	if (!wuerfel(4)) set_party_money(wuerfel(2));
	if (!wuerfel(3)) {	/* alles gelingt oder alles misslingt */
		const int gut = wuerfel(2); int j;
		for (i = 0; i < 6; i++) if (get_hero(i)->typus) {
			for (j = 0; j < 14; j++) get_hero(i)->attrib[j].current = gut == (j < 7) ? 20 : 1;
			memset(get_hero(i)->talents, gut ? 18 : -10, sizeof(get_hero(i)->talents));
		}
	}
	if (!wuerfel(3)) { gs_treborn_date = wuerfel(2); gs_alrik_derondan = wuerfel(2); gs_bank_deposit = wuerfel(4000) - 2000; gs_academy_daily_curse = gs_academy_daily_ident = 0; gs_current_informer = wuerfel(16); }
}
EM_JS(int, js_held, (int nr, uint8_t *ziel, int n), { return Module.held(nr, ziel, n); });
/* Vor der Momentaufnahme: Gruppe aus den mitgelieferten Helden auffuellen */
EMSCRIPTEN_KEEPALIVE int gruppe(void)
{
	int i, n = 0;
	for (i = 0; i < 6; i++) {
		if (!get_hero(i)->typus && js_held(i, (uint8_t*)get_hero(i), sizeof(struct struct_hero))) {
			get_hero(i)->slot_pos = i + 1; get_hero(i)->group_id = 0;
		}
		n += get_hero(i)->typus != 0;
	}
	gs_active_group_id = 0; gs_total_hero_counter = gs_group_member_counts[0] = n;
	return n;
}

#include <unistd.h>
EMSCRIPTEN_KEEPALIVE uint32_t speicherende(void) { return (uint32_t)(uintptr_t)sbrk(0); }

/* Reisekarte: nur fuer die Frage nach der Vorstrecke stumm, sonst echt */
static int strecke_stumm;
void __real_TM_draw_track(signed int, signed int, signed int, signed int);
void __wrap_TM_draw_track(signed int weg, signed int punkte, signed int richtung, signed int loeschen)
{
	if (strecke_stumm) logge("strecke(%d,%d,%d,%d)", weg, punkte, richtung, loeschen); else __real_TM_draw_track(weg, punkte, richtung, loeschen);
}

/* ---------- Einstiege ins Abenteuer ---------- */
#include "einstiege.h"

EMSCRIPTEN_KEEPALIVE int fall(int art, int a, int b, uint32_t saat, int mit)
{
	hash1 = 2166136261u; hash2 = 1; budget = aufrufe = 0; mitschrift = mit; start_phase = 0;
	lage(saat); wild = saat >= WILD;
	if (!einstieg(art, a, b, 1)) return 0;
	if (wild && gs_dungeon_id) { int k; gs_viewdir_bak = wuerfel(4); for (k = 0; k < 256; k++) if ((g_dng_map[k] >> 4) == DNG_TILE_CLOSED_DOOR && !wuerfel(6)) g_dng_map[k] = DNG_TILE_OPEN_DOOR << 4; }
	if (wild && get_hero(1)->group_id == 1) {	/* die zweite Gruppe steht im selben Dungeon */
		gs_groups_dungeon_id[1] = gs_dungeon_id; gs_groups_dng_level[1] = wuerfel(2) ? gs_dungeon_level : wuerfel(3); gs_groups_x[1] = wuerfel(16); gs_groups_y[1] = wuerfel(16);
		{ static const signed char ort[][2] = { { 8, 1 }, { 8, 5 }, { 10, 11 }, { 11, 6 }, { 11, 8 }, { 3, 6 }, { 1, 2 }, { 11, 11 }, { 7, 13 } }; const int o = wuerfel(10); if (o < 9) { gs_groups_x[1] = ort[o][0]; gs_groups_y[1] = ort[o][1]; } }
	}
	merke_zustand();
	bilder = art == E_KAMPF;
	laeuft = 1;
	einstieg(art, a, b, 0);
	return 1;
}

/* ---------- Loesungsweg ---------- */
void __real_do_location(void); void __real_handle_input(void); signed int do_travel_mode(void);
void __wrap_handle_input(void)	/* Landkarte: im Stand den Wegweiser oeffnen, unterwegs nichts druecken */
{
	if (!spielt || !gs_show_travel_map) { __real_handle_input(); return; }
	g_action_id = 0; g_mouse_leftclick_event = 0; g_mouse_rightclick_event = !g_traveling;
}
extern int32_t skript_lies(const char *name);
static int neu_geladen;
EMSCRIPTEN_KEEPALIVE void spiel_tun(int was, int wert)	/* 0 = Bedienung in der Dungeonschleife, 1 = speichern, 2 = laden, 8 = neu laden wie mit F9 */
{
	spielt = laeuft = 1; mitschrift = 0; budget = aufrufe = 0; start_phase = 0;
	if (was == 0) { eingabe = wert; g_lockpick_try_counter = 0; if (gs_dungeon_id) __real_do_dungeon(); }	/* wie die Hauptschleife: nach dem Verlassen nicht mehr, sonst laedt load_dungeon_ddt fuer Dungeon 0 eine fremde Datei und schreibt ueber den Puffer der Kaempfe hinaus */
	if (was == 3) {	/* ein Durchgang der Hauptschleife: Haus, Stadt, Dungeon oder Reise */
		eingabe = wert; g_lockpick_try_counter = 0; g_mouse_rightclick_event = 0;	/* der Klick vom Wegweiser */
		if (gs_town_loc_type == LOCTYPE_SIGNPOST) __real_do_location();
		else if (gs_town_loc_type) { char t[60]; sprintf(t, "HAUS %d,%d,%s", gs_town_loc_type, gs_town_typeindex, get_tx(gs_town_locdata)); js_antwort(t, NULL); leave_location(); }
		else if (gs_town_id) __real_do_town();
		else if (gs_dungeon_id) __real_do_dungeon();
		else if (gs_show_travel_map) do_travel_mode();
	}
	if (was == 1) save_game_state();
	if (was == 2) load_game_state();
	if (was == 8) neu_geladen = abenteuer_neu_laden();
	if (was == 4) timewarp(HOURS(wert));
	if (was == 5) kampf_ausgang = wert;
	if (was == 6) proben = wert;
	if (was == 7) {	/* der erste Held mit diesem Gegenstand benutzt ihn */
		const signed int held = get_first_hero_with_item(wert);
		if (held >= 0) use_item(inv_slot_of_item(get_hero(held), wert), held); else js_antwort("NIEMAND HAT DEN GEGENSTAND", NULL);
	}
	laeuft = spielt = 0;
}
EMSCRIPTEN_KEEPALIVE int spiel_wert(const char *name) { return !strcmp(name, "*dungeonbilder") ? gs_dungeon_gfx_style : !strcmp(name, "*flucht") ? flucht_zuletzt : skript_lies(name); }	/* *dungeonbilder nur fuer Tests: 0 Holz, 1 Marmor, 2 Stein */
EMSCRIPTEN_KEEPALIVE const char *spiel_text(const char *name) { const int w = skript_lies(name); return w >= SKRIPT_TEXT ? skript_text_roh(w) : NULL; }	/* Merker, der einen Text haelt */
EMSCRIPTEN_KEEPALIVE uint8_t *spiel_karte(void) { return g_dng_map; }
EMSCRIPTEN_KEEPALIVE const char *neuladen_meldung(void) { return neu_geladen ? "" : abenteuer_neuladen_meldung(); }	/* nach spiel_tun(8): "" = gelungen */
EMSCRIPTEN_KEEPALIVE int spiel_breite(void) { return g_map_size_x; }
EMSCRIPTEN_KEEPALIVE int gruppe_aus_uebergabe(void) { return abenteuer_uebernommen(); }	/* Helden, die beim letzten Neubeginn aus der Uebergabe kamen */
EMSCRIPTEN_KEEPALIVE int skript_laeuft(void) { return g_skript_da; }
EMSCRIPTEN_KEEPALIVE int spiel_ende(void) { return g_game_state == GAME_STATE_OUTRO; }	/* abenteuer_ende ist gelaufen */

/* Pruefung der JSON-Dateien (daten.mjs) */
EMSCRIPTEN_KEEPALIVE const char *daten(const char *art, const char *json) { return daten_probe(art, json); }
EMSCRIPTEN_KEEPALIVE int daten_lies(const char *name, uint8_t *ziel)	/* dieselben Bytes, die das Spiel bekommt */
{
	uint32_t l = 0; const int h = daten_datei(name, &l); if (h == -1) return -1;
	l = (uint32_t)read(h, ziel, l); close(h); return (int)l;
}
EMSCRIPTEN_KEEPALIVE int daten_eigen_lies(const char *name, uint8_t *ziel, int platz)	/* wie daten_lies, ohne Zwischendatei, -1 = gibt es nicht, sonst die Laenge */
{
	const uint8_t *b; int i, n; const char *e;
	for (i = 0; (e = daten_eigene(i, &b, &n)); i++) if (!strcmp(e, name)) { if (ziel) memcpy(ziel, b, (size_t)(n < platz ? n : platz)); return n; }
	return -1;
}
EMSCRIPTEN_KEEPALIVE int daten_kampf_lies(int i, uint8_t *ziel) { int n; const uint8_t *k = daten_kampf(i, &n); if (!k) return -1; memcpy(ziel, k, sizeof(struct fight)); return n; }

/* Pruefung der Skriptsprache (sprache.mjs): Text laden, Ereignis zeit_tag ausfuehren */
EMSCRIPTEN_KEEPALIVE const char *sprache(const char *text)
{
	static char z[600]; int ok = skript_lade_text(text, "probe.abt");
	if (ok) ok = skript_ereignis(EV_zeit_tag, 0, 0, NULL);
	if (skript_meldung()[0]) return skript_meldung();
	if (skript_ergebnis() >= SKRIPT_TEXT) return skript_ergebnis_text();
	snprintf(z, sizeof(z), ok ? "%d" : "kein Ereignis", (int)skript_ergebnis()); return z;
}
