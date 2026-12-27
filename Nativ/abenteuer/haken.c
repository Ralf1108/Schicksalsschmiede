/*
 * haken.c - was die Haken im Spielcode (Quelle/haken.h) brauchen und fuer eine Zeile zu lang ist
 *
 * skript_*: laeuft nur, wenn ein Abenteuer aus Skripten geladen ist. stand_*: Speichern und Laden, in jeder Fassung.
 */
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#if defined(_WIN32)
#include <io.h>
#endif

#include "v302de.h"
#include "seg002.h"
#include "seg026.h"
#include "seg028.h"
#include "seg032.h"
#include "seg055.h"
#include "seg058.h"
#include "seg065.h"
#include "seg075.h"
#include "seg094.h"
#include "seg097.h"
#include "dsa_platform.h"

/* ---------- Gespraech, Kampf, Beginn ---------- */
void TLK_inn(const signed int state);
void TLK_ghandel(const signed int state);
void TLK_khandel(const signed int state);
void TLK_whandel(const signed int state);

void skript_gespraech(void)
{
	switch (g_tlk_id) {	/* Gespraeche mit Haendlern, Schmieden und Wirten gibt es in jedem Abenteuer */
		case 1:  TLK_inn(g_dialog_state); break;
		case 13: TLK_schmied(g_dialog_state); break;
		case 14: TLK_ghandel(g_dialog_state); break;
		case 15: TLK_khandel(g_dialog_state); break;
		case 16: TLK_whandel(g_dialog_state); break;
		default: g_abenteuer.gespraech_schritt(g_tlk_id, g_dialog_informer, g_dialog_state);
	}
}

void skript_schmied_anfang(void)
{
	g_dialog_next_state = g_abenteuer.schmied_anfang(gs_town_typeindex);
	if (gs_smith_kicked_flags[gs_town_typeindex]) g_dialog_next_state = 1;
	else if (g_dialog_next_state == -1) g_dialog_next_state = 4;
}

void skript_lagerkampf(int dungeon)
{
	const int kampf = g_abenteuer.lagerkampf(dungeon);
	if (kampf) do_fight(kampf);
}

struct monster *skript_monsterplatz(void)	/* hinter den 79 des Spiels haben hier die eigenen Monster Platz */
{
	static struct monster platz[MONSTER_ID__PLATZ];
	return platz;
}

void skript_beginn_ort(void)
{
	const struct spielbeginn *const b = g_abenteuer.beginn;

	gs_town_id = gs_town_id_bak = b->stadt; gs_town_loc_type = b->ortsart; gs_town_typeindex = b->ortsnummer;
	gs_x = b->x; gs_y = b->y; gs_x_bak = b->x_davor; gs_y_bak = b->y_davor; gs_viewdir = gs_viewdir_bak = b->blick;
}

void skript_beginn_zeit(void)
{
	const struct spielbeginn *const b = g_abenteuer.beginn;

	gs_day_timer = HOURS(b->stunde); gs_day_of_week = b->wochentag; gs_day_of_month = b->tag; gs_month = b->monat; gs_year = b->jahr;
}

/* ---------- Dungeon ---------- */
void skript_dungeon_eingang(int dungeon, signed int *x, signed int *y, signed int *blick, signed int *ebene)
{
	const struct dungeon_daten *const d = g_abenteuer.dungeon(dungeon);

	*x = d->x; *y = d->y; *blick = d->blick; *ebene = d->ebene;
	g_abenteuer.dungeon_betreten(dungeon);
}

signed int skript_dungeon_schritt(void) { g_abenteuer.dungeon_schritt(); return 0; }

int skript_bildersatz(void)
{
	gs_dungeon_gfx_style = g_abenteuer.dungeon(gs_dungeon_id)->bilder;
	return gs_dungeon_gfx_style == DUNGEON_HOLZ ? ARCHIVE_FILE_SHIPSL_NVF : (gs_dungeon_gfx_style == DUNGEON_MARMOR ? ARCHIVE_FILE_MARBLESL_NVF : ARCHIVE_FILE_STONESL_NVF);
}

/* Der Block waende des Dungeons nennt einen anderen Satz, etwa auf einer anderen Ebene: neu vorbereiten */
void skript_dungeonbilder_pruefen(void)
{
	if ((g_dng_loaded_dungeon_id == gs_dungeon_id) && (g_area_prepared == AREA_TYPE_DUNGEON) && (g_abenteuer.dungeon(gs_dungeon_id)->bilder != gs_dungeon_gfx_style)) g_area_prepared = AREA_TYPE_NONE;
}

/* Kampf ohne Angabe "flucht": zurueck auf das Feld, von dem die Gruppe kam, sonst auf ein Nachbarfeld mit Gang.
 * gs_x_bak ist hier noch das Feld vor dem Schritt (DNG_step setzt es erst danach) */
void skript_fluchtfelder(void)
{
	static const signed char dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
	signed int r, ziel = -1, art;

	for (r = 0; r < 4; r++) {
		const signed int x = gs_x + dx[r], y = gs_y + dy[r];
		if (x < 0 || x > 15 || y < 0 || y > 15) continue;
		art = g_dng_map[y * 16 + x] >> 4;
		if (art != 0 && art != 2) continue;	/* Gang oder offene Tuer */
		if (x == gs_x_bak && y == gs_y_bak) { ziel = r; break; }
		if (ziel < 0) ziel = r;
	}
	r = ziel < 0 ? DNG_POS_DIR(gs_dungeon_level, gs_x, gs_y, (gs_viewdir + 2) & 3)
		: DNG_POS_DIR(gs_dungeon_level, gs_x + dx[ziel], gs_y + dy[ziel], ziel);
	g_fig_escape_position[NORTH] = g_fig_escape_position[EAST] = g_fig_escape_position[SOUTH] = g_fig_escape_position[WEST] = r;
}

/* ---------- Stadt ---------- */
signed char g_visual_square_aussehen[29];

/* Eigene Aussehen der Haeuser dieser Stadt (gebaeudearten.json): je Satz die ganze Datei HOUSEn.NVF in einem
 * eigenen Speicher, nicht im Puffer der Stadtbilder, der dafuer zu klein ist. g_town_tex[6 + satz] zeigt hinein. */
void skript_haeuser_laden(void)
{
	static uint8_t *speicher[AUSSEHEN_MAX];
	const int n = abenteuer_aussehen_anzahl();
	int s, datei, form; uint16_t l;

	for (s = 0; s < AUSSEHEN_MAX; s++) {
		free(speicher[s]);
		speicher[s] = NULL;
		g_town_tex[6 + s] = NULL;
	}
	for (s = 0; s < n && s < AUSSEHEN_MAX; s++) {
		form = abenteuer_aussehen_form(s);
		if (form < 0 || form > 3 || !(speicher[s] = (uint8_t *)malloc(65000))) continue;
		abenteuer_aussehen_waehlen(s);
		datei = load_archive_file(ARCHIVE_FILE_HOUSE1_NVF + form);
		abenteuer_aussehen_waehlen(-1);
		if (datei == -1) continue;
		l = read_archive_file(datei, speicher[s], 65000);
		close(datei);
		if (l) g_town_tex[6 + s] = speicher[s];
	}
}

/* Der Morgen blendet zu TOWNPAL.DAT, das sind die Farben von Boden und Gebaeuden des Spiels: bei eigenem Satz dessen */
void skript_stadtfarben(void)
{
	memcpy(g_townpal_buf, g_buffer11_ptr, 0x60);
	memcpy(g_townpal_buf + 0x60, g_town_tex[0] - 0xc0, 0xc0);
}

/* Eigenes Aussehen: gleiche Form, Bilder aus dem eigenen Puffer */
signed int skript_hausbild(signed int art, signed int feld, signed int satz)
{
	const signed int a = g_visual_square_aussehen[feld];
	return art >= TOWN_TILE_HOUSE_1 && art <= TOWN_TILE_HOUSE_4 && a >= 0 && a < AUSSEHEN_MAX && g_town_tex[6 + a] ? 190 + a : satz;
}

/* Die Gruppe steht auf einem neuen Feld. 1 = das Skript hat sie woandershin gebracht */
int skript_ort_stelle(void)
{
	const signed int ort = gs_town_id;

	if (gs_x == gs_x_bak && gs_y == gs_y_bak) return 0;
	gs_x_bak = gs_x;
	gs_y_bak = gs_y;
	g_abenteuer.ort_stelle(ort, gs_x, gs_y);
	return gs_town_id != ort || gs_dungeon_id || gs_show_travel_map || g_game_state != GAME_STATE_MAIN;
}

/* Eigene Welt, nach einer Landreise: 0 = in einem Ort, 1 = an einer Kreuzung, die Reise geht auf der Karte weiter, 2 = die Reise ist zu Ende */
int skript_kreuzung(void)
{
	const signed int ziel = gs_journey_direction == JOURNEY_DIRECTION_BACKWARD ? gs_town_id : gs_journey_destination_town_id;
	const signed int angekommen = ziel != gs_town_id;

	if (!welt_kreuzung(ziel) || gs_travel_detour || g_game_state != GAME_STATE_MAIN) return 0;
	gs_town_id = gs_town_typeindex = ziel;
	gs_current_signpost_typeindex = 1;
	set_town_marker_and_textbox(ziel);
	g_mouse_rightclick_event = g_mouse_leftclick_event = g_action_id = 0;
	if (angekommen) g_abenteuer.kreuzung_ankunft(ziel);
	if (!gs_travel_detour && g_game_state == GAME_STATE_MAIN) return 1;
	if (gs_travel_detour) DNG_enter_dungeon(gs_travel_detour);
	return 2;
}

/* ---------- Spielstand ----------
 * Er entsteht als <Name>.NEU und ersetzt den alten erst, wenn er ganz geschrieben ist. Scheitert etwas (Platte voll),
 * raeumt save_game_state() auf: der alte Stand, sein Name in der Liste und die AP der Helden bleiben, wie sie waren. */
static struct { char datei[24]; signed int platz; char name[9]; int32_t ap[6]; int fehler; } neu;

static int speicherfehler(void) { GUI_output(get_ttx(348)); return 0; }	/* "SPEICHERFEHLER!@EVENTUELL DISKETTE VOLL?@FUNKTION WIRD ABGEBROCHEN!" */

/* Welchen Stand laden? Helden, die in einem eigenen Abenteuer waren, koennen in einen der Schicksalsklinge zurueckkehren.
 * Ergebnis wie GUI_radio() - 1 in load_game_state(): 0 bis 4, 5 = keinen */
signed int stand_waehlen(void)
{
	signed int mehr = abenteuer_rueckkehrer() ? 7 : 6, w;

	for (;;) {
		w = GUI_radio(get_ttx(0), (signed char)mehr, g_savegame_names[0], g_savegame_names[1], g_savegame_names[2],
			g_savegame_names[3], g_savegame_names[4], get_ttx(737), "HELDEN ZUR\x9a" "CKHOLEN") - 1;
		if (w != 6) return w;
		if (abenteuer_rueckkehr_waehlen()) mehr = 6;
	}
}

/* Kopiert n Bytes in Stuecken durch g_renderbuf_ptr. Das Original liest jede Datei des Spielstands in einem Zug und nimmt nur
 * 16 Bit der Laenge. Der Haken davor kopiert die vollen 64 KB, das Original den Rest. Ergebnis: kopierte Bytes */
uint32_t datei_kopieren(int von, int nach, uint32_t n)
{
	uint32_t ganz = 0;

	while (n) {
		const unsigned int stueck = n > 32000 ? 32000 : (unsigned int)n;
		const int gelesen = _read(von, g_renderbuf_ptr, stueck);
		if (gelesen <= 0 || write(nach, g_renderbuf_ptr, (unsigned int)gelesen) != gelesen) { neu.fehler = 1; break; }
		ganz += (uint32_t)gelesen; n -= (uint32_t)gelesen;
	}
	return ganz;
}

/* Erst die Merker des Abenteuers nach TEMP. Geht das nicht, bleibt der alte Spielstand stehen */
int stand_beginnen(signed int platz, const char *name)
{
	int i;

	load_area_description(1);
	if (!abenteuer_sichern()) return speicherfehler();
	neu.platz = platz; neu.fehler = 0;
	memcpy(neu.name, g_savegame_names[platz], sizeof(neu.name));
	for (i = 0; i < 6; i++) neu.ap[i] = get_hero(i)->ap;
	prepare_sg_name(neu.datei, (char *)name);
	strcat(neu.datei, ".NEU");
	return 1;
}

const char *stand_datei(void) { return neu.datei; }

signed int stand_fertig(int datei)
{
	char ziel[24], alt[24];

	if (close(datei)) neu.fehler = 1;
	prepare_sg_name(ziel, g_savegame_names[neu.platz]); strcat(ziel, ".GAM");
	if (neu.fehler || !datei_ersetzen(neu.datei, ziel)) return speicherfehler();
	neu.datei[0] = '\0';
	/* hiess der Platz vorher anders: dessen Datei weg, aber erst wenn die Namensliste den neuen kennt */
	prepare_sg_name(alt, neu.name); strcat(alt, ".GAM");
	if (!datei_sicher_schreiben(g_fnames_v302de[207], &g_savegame_names[0][0], 45)) speicherfehler();
	else if (strcmp(ziel, alt)) unlink(alt);
	return 1;
}

signed int save_game_state(void)
{
	signed int i, gut;

	neu.datei[0] = '\0';
	gut = spielstand_schreiben();
	if (!gut && neu.datei[0]) {
		unlink(neu.datei);
		memcpy(g_savegame_names[neu.platz], neu.name, sizeof(neu.name));
		for (i = 0; i < 6; i++) get_hero(i)->ap = neu.ap[i];
	}
#if defined(__EMSCRIPTEN__)
	if (gut) dsa_platform_sync_savegames();
#endif
	return gut;
}
