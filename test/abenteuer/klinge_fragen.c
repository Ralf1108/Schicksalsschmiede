/*
 * klinge_fragen.c - was die Schicksalsklinge in C auf die Fragen aus abenteuer.h antworten wuerde
 *
 * Nur fuer Tests. Im Spiel laeuft ohne Skript der Originalcode in Quelle/, er stellt diese Fragen nie. pruefe.mjs ruft
 * aber auch einzelne Fragen auf (E_FRAGE in einstiege.h) und vergleicht die Antworten des Skripts mit denen hier. Wo das
 * Original eine eigene Funktion hat, ruft diese Datei sie auf, sonst steht hier die Bedingung aus dem Original.
 */
#include <stdio.h>
#include <string.h>
#include "v302de.h"
#include "seg002.h"
#include "seg003.h"
#include "seg004.h"
#include "seg007.h"
#include "seg024.h"
#include "seg025.h"
#include "seg026.h"
#include "seg027.h"
#include "seg028.h"
#include "seg029.h"
#include "seg030.h"
#include "seg031.h"
#include "seg032.h"
#include "seg047.h"
#include "seg066.h"
#include "seg068.h"
#include "seg069.h"
#include "seg070.h"
#include "seg071.h"
#include "seg072.h"
#include "seg073.h"
#include "seg074.h"
#include "seg075.h"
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
#include "seg090.h"
#include "seg091.h"
#include "seg092.h"
#include "seg095.h"
#include "seg096.h"
#include "seg097.h"
#include "seg103.h"
#include "seg105.h"
#include "seg109.h"
#include "seg113.h"
#include "seg116.h"
#include "seg117.h"
#include "seg106.h"
#include "seg008.h"
#include "seg033.h"
#include "seg036.h"
#include "seg037.h"
#include "seg038.h"
#include "seg039.h"
#include "seg041.h"
#include "seg050.h"
#include "seg059.h"
#include "seg061.h"
#include "seg076.h"
#include "seg093.h"
#include "seg094.h"
#include "seg107.h"
#include "seg120.h"

static signed int (*const dungeon_handler[15])(void) = {
	DNG01_handler, DNG02_handler, DNG03_handler, DNG04_handler, DNG05_handler,
	DNG06_handler, DNG07_handler, DNG08_handler, DNG09_handler, DNG10_handler,
	DNG11_handler, DNG12_handler, DNG13_handler, DNG14_handler, DNG15_handler
};

static void sk_dungeon_schritt(void)
{
	dungeon_handler[gs_dungeon_id - 1]();
}

/* keine besonderen Truhen in der Goblinhoehle (5) */
static struct struct_chest *sk_truhen(int dungeon)
{
	static struct struct_chest *const truhen[15] = {
		g_dng01_specialchests, g_dng02_specialchests, g_dng03_specialchests, g_dng04_specialchests, NULL,
		g_dng06_specialchests, g_dng07_specialchests, g_dng08_specialchests, g_dng09_specialchests, g_dng10_specialchests,
		g_dng11_specialchests, g_dng12_specialchests, g_dng13_specialchests, g_dng14_specialchests, g_dng15_specialchests
	};
	return truhen[dungeon - 1];
}

static int sk_ort_betreten(int stadt) { return stadt == TOWN_ID_DASPOTA ? enter_location_daspota() : -1; }
static void sk_gespraech_schritt(int gespraech, int person, int zustand) { g_tlk_id = gespraech; g_dialog_informer = person; g_dialog_state = zustand; talk_switch(); }
static void sk_reise_begegnung(int landweg) { journey_random_encounter(landweg); }
static void sk_seeereignis(int art) { if (art == SEE_KRAKE) octopus_attack(); else if (art == SEE_PIRATEN) pirates_attack(); }
static void sk_reiseereignis(int nummer)
{
#if FIX_0464
	if (nummer == 146) { gs_travel_route_ptr = &g_land_routes[LROUTE_ID_OBERORKE_FELSTEYN - 1]; nummer = 71; }	/* Kraeuterplatz als eigene Nummer, wie im Skript. Auf dem Weg selbst prueft tevent_071 (seg112.c) */
#endif
	TRV_event(nummer);
}

static void sk_zeit_monat(void)
{
	if (gs_got_main_quest) {
		gs_quested_months++;
	}
}

static int sk_kampf_merkmale(int kampf)
{
	switch (kampf) {
		case FIGHT_ID_F144:
			return KAMPF_ZWEIKAMPF;
		case FIGHT_ID_CAMPFIGHT1: case FIGHT_ID_CAMPFIGHT2: case FIGHT_ID_CAMPFIGHT3: case FIGHT_ID_CAMPFIGHT4:
			return KAMPF_LAGER_WILDNIS;
		case FIGHT_ID_DCAMPFIGHT1: case FIGHT_ID_DCAMPFIGHT2: case FIGHT_ID_DCAMPFIGHT3: case FIGHT_ID_DCAMPFIGHT4:
			return KAMPF_LAGER_DUNGEON;
	}
	return 0;
}

static int sk_lagerkampf(int dungeon)
{
	static const signed short kampf[2][4] = {
		{ FIGHT_ID_CAMPFIGHT1, FIGHT_ID_CAMPFIGHT2, FIGHT_ID_CAMPFIGHT3, FIGHT_ID_CAMPFIGHT4 },
		{ FIGHT_ID_DCAMPFIGHT1, FIGHT_ID_DCAMPFIGHT2, FIGHT_ID_DCAMPFIGHT3, FIGHT_ID_DCAMPFIGHT4 }
	};
	return kampf[dungeon != 0][random_schick(4) - 1];
}

static int sk_kampf_waffenbonus(const struct struct_hero *held)
{
	return held->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id == ITEM_ID_DAS_SCHWERT_GRIMRING && g_current_fight_id == FIGHT_ID_F144 ? 5 : 0;
}

static int sk_gegner_harmlos(int monster)
{
	return monster == MONSTER_ID_HESHTOT__WEAK;
}

static int sk_stadt_merkmale(int stadt)
{
	switch (stadt) {
		case TOWN_ID_THORWAL: case TOWN_ID_PREM: case TOWN_ID_PHEXCAER: return STADT_WACHE | STADT_BREIT;
		case TOWN_ID_OBERORKEN: return STADT_WACHE;
	}
	return 0;
}

static int sk_feldart(int stadt, int x, int y)
{
	switch (stadt << 16 | TOWN_POS(x, y)) {
		case TOWN_ID_THORWAL << 16 | TOWN_POS(4, 13):
			return TOWN_TILE_BLACK_FINGER;		/* Schwarzer Finger */
		case TOWN_ID_THORWAL << 16 | TOWN_POS(5, 2):	/* Ausgang nach Vaermhag, steht in einem Haus */
		case TOWN_ID_GUDDASUNDEN << 16 | TOWN_POS(1, 14):	/* Hafen, steht in einem Haus */
			return TOWN_TILE_SIGNPOST;
		case TOWN_ID_THORWAL << 16 | TOWN_POS(5, 1): case TOWN_ID_THORWAL << 16 | TOWN_POS(5, 4):
		case TOWN_ID_THORWAL << 16 | TOWN_POS(3, 6): case TOWN_ID_THORWAL << 16 | TOWN_POS(13, 8):
		case TOWN_ID_THORWAL << 16 | TOWN_POS(20, 11): case TOWN_ID_THORWAL << 16 | TOWN_POS(5, 5):
		case TOWN_ID_THORWAL << 16 | TOWN_POS(3, 10):
		case TOWN_ID_PREM << 16 | TOWN_POS(28, 9):	/* Herberge "Zur Trutz" */
			return TOWN_TILE_INN_OR_TAVERN;
	}
	return -1;
}

static int sk_wunder_bonus(int gott)
{
	return gs_town_id == TOWN_ID_CLANEGH ? 2 : 0;
}

static int sk_schmied_anfang(int schmied)
{
	return schmied == 17 ? 27 : (schmied == 1 && gs_dng14_cellarexit_flag ? 28 : -1);
}

#if !FIX_0337
static int sk_schmied_zu(int schmied) { return schmied == 1 && gs_dng14_cellarexit_flag; }
#else
static int sk_schmied_zu(int schmied) { return 0; }	/* Fix 337: Gurthag bleibt nach dem Kellerausgang nutzbar */
#endif

static int sk_feilschen_bonus(void)
{
#if FIX_0078
	/* Fix 78: Harika hilft nur, wenn sie in der aktiven Gruppe und handlungsfaehig ist */
	return (get_hero(6)->npc_id == NPC_HARIKA) && (get_hero(6)->group_id == gs_active_group_id) && check_hero(get_hero(6)) ? 2 : 0;
#else
	return get_hero(6)->npc_id == NPC_HARIKA ? 2 : 0;
#endif
}

static void sk_hebel(void)
{
	if (!gs_dng15_lever_south || !gs_dng15_lever_north) {
		DNG15_riddle();
	}
}

static int sk_weg_gesperrt(int landweg)
{
	return !get_current_season() && (landweg == LROUTE_ID_OTTARJE_ORVIL || landweg == LROUTE_ID_FELSTEYN_ORKANGER ||
		landweg == LROUTE_ID_RYBON_THOSS || landweg == LROUTE_ID_SKJAL_ORVIL || landweg == LROUTE_ID_SKELELLE_PHEXCAER);
}

static void sk_weg_vorstrecke(int landweg, int loeschen)
{
	if (landweg != LROUTE_ID__CROSSLINK) return;
	if (!(g_journey_crosslink_status & 1)) {
		if (gs_town_id == TOWN_ID_PEILINEN) {
			TM_draw_track(LROUTE_ID_PEILINEN_ROVAMUND, 9, 0, loeschen);
		} else {
			TM_draw_track(LROUTE_ID_PEILINEN_ROVAMUND, 17, 1, loeschen);
		}
	} else {
		if (gs_town_id == TOWN_ID_KRAVIK) {
			TM_draw_track(LROUTE_ID_KRAVIK_SKELELLE, 8, 0, loeschen);
		} else {
			TM_draw_track(LROUTE_ID_KRAVIK_SKELELLE, 17, 1, loeschen);
		}
	}
}

static int sk_weg_umkehr(int landweg)
{
	return landweg != LROUTE_ID__CROSSLINK;
}

static void sk_reise_tag(void)
{
	gs_journey_olvir_treborn_flag = 0;
	if (gs_quested_months > 3) {
		const signed int wurf = random_schick(100);

		if ((gs_journey_olvir_treborn_flag = wurf <= FIX_TC_OLVIR_TREBORN)) {
			gs_journey_olvir_treborn_position = random_schick(gs_travel_distance_per_18_hours);
		}
#if FIX_PROBENLOG
		{
			signed int w[4] = { 13, wurf, FIX_TC_OLVIR_TREBORN, gs_journey_olvir_treborn_flag };
			fix_probenlog(9, NULL, 4, w);
		}
#endif
	}
}

static int sk_reise_treffen(void)
{
	signed int x, y;

	if (!gs_journey_olvir_treborn_flag || gs_travel_distance_per_18_hours < gs_journey_olvir_treborn_position) {
		return 0;
	}
	gs_town_typeindex = (random_schick(100) <= FIX_TC_OLVIR ? INFORMER_ID_OLVIR + 1 : INFORMER_ID_TREBORN + 1);
	x = g_basepos_x;
	y = g_basepos_y;
	g_basepos_x = g_basepos_y = 0;
	do_informer();
	g_basepos_x = x;
	g_basepos_y = y;
#if FIX_0341
	/* Fix 341 (teilweise): die Begegnung nur einmal je Reise */
	gs_journey_olvir_treborn_flag = 0;
#endif
	return 1;
}

static int sk_hafen_nummer(int von, int nach)
{
#if FIX_0139
	if (nach == TOWN_ID_HJALSINGOR && von == TOWN_ID_OVERTHORN) return 1;
#endif
	return 0;
}

static int sk_hafen_betreten(void)
{
	if ((gs_quested_months > 2) && !gs_treasure_maps[6] &&
		gs_informer_flags[INFORMER_ID_SWAFNILD] && (random_schick(100) <= gs_quested_months + 4))
	{
		do_talk(12, 0);
		if (g_swafnild_traveled) {
			g_swafnild_traveled = 0;
			return 1;
		}
	}
	return 0;
}

static void sk_seereise_beginn(int seeweg)
{
	gs_passage_deadship_flag = 0;
	if (seeweg <= 6 && gs_quest_deadship && !gs_quest_deadship_done) {
		const signed int wurf = random_schick(100);

		if ((gs_passage_deadship_flag = wurf <= 20)) {
			gs_passage_deadship_position = random_schick(gs_travel_distance_per_18_hours);
		}
#if FIX_PROBENLOG
		{
			signed int w[4] = { 6, wurf, 20, gs_passage_deadship_flag };
			fix_probenlog(9, NULL, 4, w);
		}
#endif
	}
}

static int sk_seereise_treffen(void)
{
	if (gs_passage_deadship_flag != 0 && gs_travel_distance_per_18_hours >= gs_passage_deadship_position && !gs_quest_deadship_done) {
		prolog_ghostship();
		gs_passage_deadship_flag = 0;
		return 1;
	}
	return 0;
}

/* Traviatempel in Thorwal, 17. Praios 15 Hal, 8 Uhr */
static const struct spielbeginn beginn = { TOWN_ID_THORWAL, LOCTYPE_TEMPLE, 1, 9, 8, 9, 9, NORTH, 8, 4, 17, 1, 15 };

const struct abenteuer klinge_fragen = {
	.dungeon_schritt = sk_dungeon_schritt,
	.truhen = sk_truhen,
	.ort_betreten = sk_ort_betreten,
	.gespraech_schritt = sk_gespraech_schritt,
	.reiseereignis = sk_reiseereignis,
	.reise_begegnung = sk_reise_begegnung,
	.seeereignis = sk_seeereignis,
	.zeit_monat = sk_zeit_monat,
	.kampf_merkmale = sk_kampf_merkmale,
	.lagerkampf = sk_lagerkampf,
	.kampf_waffenbonus = sk_kampf_waffenbonus,
	.gegner_harmlos = sk_gegner_harmlos,
	.stadt_merkmale = sk_stadt_merkmale,
	.feldart = sk_feldart,
	.wunder_bonus = sk_wunder_bonus,
	.schmied_anfang = sk_schmied_anfang,
	.schmied_zu = sk_schmied_zu,
	.feilschen_bonus = sk_feilschen_bonus,
	.hebel = sk_hebel,
	.weg_gesperrt = sk_weg_gesperrt,
	.weg_vorstrecke = sk_weg_vorstrecke,
	.weg_umkehr = sk_weg_umkehr,
	.reise_tag = sk_reise_tag,
	.reise_treffen = sk_reise_treffen,
	.hafen_nummer = sk_hafen_nummer,
	.hafen_betreten = sk_hafen_betreten,
	.seereise_beginn = sk_seereise_beginn,
	.seereise_treffen = sk_seereise_treffen,
	.kneipe_auftrag = tavern_quest_infos,
	.kneipe_folgen = tavern_follow_informer,
	.reise_kampf = do_wild8_fight,
	.beginn = &beginn,
	.wegweiser = g_signposts,
	.haefen = g_harbors,
};
