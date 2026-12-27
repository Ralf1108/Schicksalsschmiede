/*
 * seg076 - Dungeon: Hauptschleife, Menue, Tueren, Treppen, Kaempfe (allgemein 2/2)
 *
 * Inhalt:    do_dungeon()/DNG_step() sind der Schritt der Dungeonschleife: Menue (Gruppe
 *            teilen/vereinen, Karte, Zaubern, Lager, Tuer/Truhe/Hebel), Bewegung mit
 *            Pruefung des Zielfeldes, danach Treppen, Tueren, Truhen, Hebel und der
 *            Ereignis-Handler des jeweiligen Dungeons (g_dng_handlers). DNG_door() oeffnet,
 *            schliesst, sprengt, knackt (Dietrich) oder verzaubert (FORAMEN) Tueren.
 *            DNG_fight() startet die festen Kaempfe eines Feldes, DNG_pitfall_add_pit()
 *            die Falltuer mit Loch in der Decke darunter, DNG_waterbarrel() das Wasserfass.
 * Aufrufer:  do_dungeon() aus der Spielschleife (seg025/seg002); DNG_pitfall_add_pit(),
 *            DNG_waterbarrel() und print_msg_with_first_hero() aus den Dungeonmodulen
 *            seg077-seg092.
 * Daten:     g_dng_handlers[15] (Ereignis-Handler DNG01..DNG15), g_dng_refresh_* (wofuer
 *            die Ansicht zuletzt gezeichnet wurde), Zeiger auf Kampf-, Treppen- und
 *            Tuertabelle des Dungeons, g_lockpick_try_counter.
 * Besonders: DNG_step(): Spiegel-Abfrage "(Hyggelik && pos == (1,8,1)) || pos == (1,8,5)"
 *            greift in jedem Dungeon auf Feld (1,8,5); Rueckwaertsgehen prueft
 *            halbdurchlaessige Waende (11) nicht; g_dng_level_changed wird nie auf 0
 *            gesetzt, dadurch wird der Dietrich-Zaehler nach dem ersten Ebenenwechsel in
 *            jedem Schleifendurchlauf geloescht. DNG_waterbarrel(): Schlaeuche werden auch
 *            aus dem leeren Fass gefuellt.
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Yo seg076.c
 */

#if !defined(__BORLANDC__)
#include <stdlib.h>
#endif

#include <stdio.h>

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg003.h"
#include "seg007.h"
#include "seg025.h"
#include "seg028.h"
#include "seg032.h"
#include "seg029.h"
#include "seg047.h"
#include "seg049.h"
#include "seg074.h"
#include "seg075.h"
#include "seg076.h"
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
#include "seg096.h"
#include "seg097.h"
#include "seg098.h"
#include "seg103.h"
#if !defined(__BORLANDC__)
#include "abenteuer.h"
#endif

#if defined(__BORLANDC__)
static signed int (*g_dng_handlers[15])(void) = {
	DNG01_handler,
	DNG02_handler,
	DNG03_handler,
	DNG04_handler,
	DNG05_handler,
	DNG06_handler,
	DNG07_handler,
	DNG08_handler,
	DNG09_handler,
	DNG10_handler,
	DNG11_handler,
	DNG12_handler,
	DNG13_handler,
	DNG14_handler,
	DNG15_handler
}; // ds:0x92d6
#endif
signed int g_dng_level_changed = 0; // ds:0x9312

signed int g_dng_refresh_direction;	// ds:0xe482
signed int g_dng_refresh_y_target;	// ds:0xe484
signed int g_dng_refresh_x_target;	// ds:0xe486
unsigned char *g_dng_map_ptr;		// ds:0xe488, to DNG_MAP
signed char g_dng_floor_tex;		// ds:0xe48c, changing every timestep
struct dng_gfxtab *g_dng_gfxtab;		// ds:0xe48d, to GFXTAB(_WOOD|_STONE|_MARBLE)
unsigned char g_unkn_090[1];		// ds:0xe491, no users (probably padding)
signed int g_lockpick_try_counter; // ds:0xe492, {0..4}
unsigned char *g_dungeon_fights_buf;	// ds:0xe494, to buffer of size 630
unsigned char *g_dungeon_stairs_buf;	// ds:0xe498, to buffer of size 80
struct dungeon_door *g_dungeon_doors_buf;	// ds:0xe49c, to buffer of size 225
signed int g_get_extra_loot;		// ds:0xe4a0

/**
 * \brief   door logic
 *
 * \param   action: which menu option (icon) has been triggered?
 * ACTION_ID_ICON_7 = 135: might be 'open door', 'close door', 'smash door'. Can be distinguished by DNG_MENU_MODE
 * ACTION_ID_ICON_8 = 136: 'lockpicks'
 * ACTION_ID_ICON_9 = 137: 'foramen spell'
 */
void DNG_door(const signed int action)
	/* is called from a single code position. DNG_MENU_MODE is one of 1 = DNG_MENU_MODE_OPEN_DOOR, 3 = DNG_MENU_MODE_CLOSE_DOOR, 5 = DNG_MENU_MODE_UNLOCK_DOOR */
{
	signed int x;
	signed int y;
	signed int pos;
	signed int door_unlocked;
	signed int spell_result;
	struct dungeon_door *ptr_doors;
	struct struct_hero *hero;
	signed int hero_pos;
	signed int lockpick_inv_slot;
	signed int lockpick_result;

	ptr_doors = g_dungeon_doors_buf;
	x = gs_x;
	y = gs_y;

	switch (gs_viewdir)
	{
		case NORTH: y--; break;
		case EAST:  x++; break;
		case SOUTH: y++; break;
		case WEST:  x--; break;
	}

	pos = DNG_POS(gs_dungeon_level, x, y);

	do {

		if (ptr_doors->pos == pos)
		{
#if !defined(__BORLANDC__)
			D1_INFO("Tuer: KK notwendig %d, SCHLOESSER mod = %d, FORAMEN mod = %d\n",
				ptr_doors->smash_handicap, ptr_doors->lockpick_handicap, ptr_doors->foramen_handicap);
#endif

			if (action == ACTION_ID_ICON_7)
			{
				/* 7th icon/menu option has been triggered. Might be 'open door', 'close door', 'smash door'. distinguish based on DNG_MENU_MODE */
				if (g_dng_extra_action != DNG_MENU_MODE_UNLOCK_DOOR) {
					/* either 'open door' or 'close door' */

					/* the door with the nailed skeleton in Hyggelik's ruin cannot be opened or closed.
					 * gs_dng15_door_nailed is 1 from the start and never cleared; only DNG15_riddle() (seg088)
					 * opens this door by changing the map directly. */
#if !defined(__BORLANDC__)
					const signed int tuer = g_abenteuer.tuer(x, y);

					if (tuer == TUER_ERLEDIGT) {
						/* das Abenteuer hat geantwortet */
					} else if (tuer == TUER_FREI)
					{
#else
					if (gs_dungeon_id == DUNGEON_ID_HYGGELIKS_RUINE && pos == DNG_POS(1,9,3) && gs_dng15_door_nailed)
					{
						GUI_output(get_tx(18)); /* FINAL.DTX: "IHR STEHT VOR EINER TÜR, AN DIE MIT SCHWEREN KRAMPEN..." */

#if !(FIX_0432 || FIX_0354)
					} else if (!(gs_dungeon_id == DUNGEON_ID_PIRATENHOEHLE && pos == DNG_POS(0,12,8) && gs_dng11_lever_flag != 4) &&
							!(gs_dungeon_id == DUNGEON_ID_DASPOTASCHATZ && pos == DNG_POS(0,11,1) && gs_dng06_pitdoor_flag) &&
							!(gs_dungeon_id == DUNGEON_ID_ZWERGENFESTE && gs_dng12_watertrap_water_runs))
#else
					/* Fix 432: die Schatzkammertuer der Manrek-Piratenhoehle steht laut F131.DDT auf (0,12,7), nicht auf (0,12,8): Sperre bis Hebelstellung 4 und Eisenschluessel wirken erst damit */
					/* Fix 354: die Daspota-Tuer (0,11,1) ist nur gesperrt, solange die Falltuer per Stein gesichert ist (Bit 0 von gs_dng06_pitdoor_flag) */
					} else if (!(gs_dungeon_id == DUNGEON_ID_PIRATENHOEHLE &&
#if FIX_0432
							pos == DNG_POS(0,12,7) &&
#else
							pos == DNG_POS(0,12,8) &&
#endif
							gs_dng11_lever_flag != 4) &&
							!(gs_dungeon_id == DUNGEON_ID_DASPOTASCHATZ && pos == DNG_POS(0,11,1) &&
#if FIX_0354
							(gs_dng06_pitdoor_flag & 0x01)) &&
#else
							gs_dng06_pitdoor_flag) &&
#endif
							!(gs_dungeon_id == DUNGEON_ID_ZWERGENFESTE && gs_dng12_watertrap_water_runs))
#endif
					{
						/* for this door works an IRON KEY [first type] */
						/* BEWARE: there are two types of IRON KEYs in the game */
#if !FIX_0432
						if (gs_dungeon_id == DUNGEON_ID_PIRATENHOEHLE && pos == DNG_POS(0,12,8) && get_first_hero_with_item(ITEM_ID_EISENSCHLUESSEL__1) != -1)
#else
						/* Fix 432: Eisenschluessel fuer die Tuer auf (0,12,7) */
						if (gs_dungeon_id == DUNGEON_ID_PIRATENHOEHLE && pos == DNG_POS(0,12,7) && get_first_hero_with_item(ITEM_ID_EISENSCHLUESSEL__1) != -1)
#endif
						{
							*(g_dng_map_ptr + MAP_POS(x, y)) |= 0x02;
							/* effect: ......1. i.e. door is unlocked */
						}

#endif
						if (div16(*(g_dng_map_ptr + MAP_POS(x,y))) == DNG_TILE_CLOSED_DOOR) /* if 0001.... door is closed */
						{
							/* ASSERT */
							/*
							if (g_dng_extra_action != DNG_MENU_MODE_OPEN_DOOR) {
								D1_INFO("FEHLER: DNG_MENU_MODE sollte DNG_MENU_MODE_OPEN_DOOR sein, stimmt aber nicht.\n");
							}
							*/
							door_unlocked = *(g_dng_map_ptr + MAP_POS(x,y)) & 0x02; /* read bit 1: is door unlocked? */

							if (door_unlocked != 0 || !ptr_doors->smash_handicap)
							{
								/* door closed and unlocked (or without lock: smash_handicap == 0) -> open it */

								/* clear higher 4 bits */
								*(g_dng_map_ptr + MAP_POS(x,y)) &= 0x0f;
								*(g_dng_map_ptr + MAP_POS(x,y)) |= DNG_TILE_OPEN_DOOR << 4;
								g_steptarget_front = *(g_dng_map_ptr + MAP_POS(x,y));
								DNG_open_door();

								g_new_menu_icons[6] = g_new_menu_icons[7] = g_new_menu_icons[8] = MENU_ICON_NONE;
								g_redraw_menuicons = 1;
								g_dng_extra_action = DNG_MENU_MODE_CLOSE_DOOR;
							} else {
								/* door closed and locked -> show icons for different opening methods */
								g_new_menu_icons[6] = MENU_ICON_SMASH_DOOR;
								g_new_menu_icons[7] = MENU_ICON_PICK_LOCK;
								g_new_menu_icons[8] = MENU_ICON_MAGIC;
								g_redraw_menuicons = 1;
								g_dng_extra_action = DNG_MENU_MODE_UNLOCK_DOOR;
							}

						} else if (div16(*(g_dng_map_ptr + MAP_POS(x,y))) == DNG_TILE_OPEN_DOOR) /* 0010.... i.e. door is open */
						{
							/* ASSERT */
							/*
							if (g_dng_extra_action != DNG_MENU_MODE_CLOSE_DOOR) {
								D1_INFO("FEHLER: DNG_MENU_MODE sollte DNG_MENU_MODE_CLOSE_DOOR sein, stimmt aber nicht.\n");
							}
							*/

							/* the door is open -> close it */
							DNG_close_door();

							/* clear higher 4 bits */
							*(g_dng_map_ptr + MAP_POS(x, y)) &= 0x0f;
							/* +0x02: set bit 1 'unlocked' */
							*(g_dng_map_ptr + MAP_POS(x, y)) |= (DNG_TILE_CLOSED_DOOR << 4) + 0x02;

							g_steptarget_front = *(g_dng_map_ptr + MAP_POS(x,y));
							g_dng_extra_action = DNG_MENU_MODE_OPEN_DOOR;
						}
#if FIX_0354
					} else {
						/* Fix 354: eine gesperrte Tuer meldet sich (Text 837 aus dem Datenpatch 1.2) */
						print_msg_with_first_hero(get_ttx(837)); /* "LEIDER FEHLGESCHLAGEN! DIE TUER SCHEINT DURCH ETWAS ANDERES ALS NUR DAS SCHLOSS BLOCKIERT ZU SEIN." */
#endif
					}
				} else {
					/* smash door */
					play_voc(ARCHIVE_FILE_FX14_VOC);

					if (check_heroes_KK(ptr_doors->smash_handicap))
					{
						/* clear higher 4 bits */
						*(g_dng_map_ptr + MAP_POS(x,y)) &= 0x0f;
						*(g_dng_map_ptr + MAP_POS(x,y)) |= DNG_TILE_SMASHED_DOOR << 4;

						g_steptarget_front = *(g_dng_map_ptr + MAP_POS(x,y));
						g_dng_refresh_direction = -1;
					}

					sub_hero_le(get_first_hero_available_in_group(), 1);

					if (get_second_hero_available_in_group())
					{
						sub_hero_le(get_second_hero_available_in_group(), 1);
					}
				}
			}

			if (action == ACTION_ID_ICON_8)
			{
				/* use lockpicks */

				hero = get_first_hero_available_in_group();

				if ((lockpick_inv_slot = hero_has_lockpicks(hero)) != -1)
				{
					if (lockpick_inv_slot != -2)
					{ // !=-1 and !=-2 means: leader has at least one non-broken set of lockpicks
						lockpick_result = test_talent(hero, TA_SCHLOESSER, ptr_doors->lockpick_handicap);

						play_voc(ARCHIVE_FILE_FX11_VOC);

						g_lockpick_try_counter++;
						/* Original-Bug: Why is this a global variable? Should be related to the door or to the lockpicks. */

						if (lockpick_result == -99 || g_lockpick_try_counter > 3)
						{
							/* LOCKPICK breaks if the test was unlucky,
								or at the 4th try without moving (even if this test succeeded).
								REMARK: the counter is reset in DNG_step() on every step and, after the first
								level change, on every call (g_dng_level_changed stays 1), so then only the
								unlucky test breaks the lockpicks. */
							print_msg_with_first_hero(get_ttx(533)); /* "BEI DEM VERSUCH, DAS SCHLOSS ZU KNACKEN, ZERBRECHEN %sS@DIETRICHE....." */

							hero->inventory[lockpick_inv_slot].flags.broken = 1;

							g_lockpick_try_counter = 0;

						} else if (lockpick_result <= 0) {

							/* just failed */
							print_msg_with_first_hero(get_ttx(532)); /* "LEIDER MISSLUNGEN!@%s SCHAFFT ES NICHT, DAS SCHLOSS ZU KNACKEN." */

						} else {
							/* success => the door opens */

							/* clear higher 4 bits */
							*(g_dng_map_ptr + MAP_POS(x,y)) &= 0x0f;

							/* note that the 'unlocked' flag ......1. is not explicitly set. It will be set if the party closes the door. */
							*(g_dng_map_ptr + MAP_POS(x,y)) |= DNG_TILE_OPEN_DOOR << 4;
							g_steptarget_front = *(g_dng_map_ptr + MAP_POS(x,y));
							DNG_open_door();

							add_hero_ap(hero, 1L); /* hero gets 1 AP for successful lock pick */

							g_new_menu_icons[6] = g_new_menu_icons[7] = g_new_menu_icons[8] = MENU_ICON_NONE;
							g_redraw_menuicons = 1;
						}

					} else {
						/* all LOCKPICKS are broken */
						print_msg_with_first_hero(get_ttx(531)); /* "%sS DIETRICHE SIND LEIDER ZERBROCHEN UND SOMIT NUTZLOS!" */
					}
				} else {
					/* the leader has no LOCKPICKS */
					print_msg_with_first_hero(get_ttx(530)); /* "%s HAT KEINEN DIETRICH, UM DAS SCHLOSS ZU KNACKEN!" */
				}
			}

			if (action == ACTION_ID_ICON_9)
			{
				/* use magic */
				hero_pos = select_hero_ok(get_ttx(317)); /* "WELCHER HELD SOLL MAGIE ANWENDEN?" */

				if (hero_pos != -1)
				{
					hero = get_hero(hero_pos);

					if (hero->typus < HERO_TYPE_HEXE)
					{
						/* not a spellcaster */
						GUI_output(get_ttx(330)); /* "DIESE OPTION IST AUSSCHLIESSLICH MAGIEKUNDIGEN VORBEHALTEN!" */

					} else {
						spell_result = test_spell(hero, SP_FORAMEN_FORAMINOR, ptr_doors->foramen_handicap);

						if (spell_result == -99)
						{
							/* not enough AE (test_spell() returns -99 only in this case) => just print a message */
							sprintf(g_dtp2, get_ttx(607), hero->alias); /* "%s HAT NICHT GENÜGEND ASTRALENERGIE FÜR DIESEN ZAUBER." */
							GUI_output(g_dtp2);

						} else if (spell_result <= 0)
						{
							/* failed => half AE costs */
							sub_ae_splash(hero, get_spell_cost(SP_FORAMEN_FORAMINOR, 1));

							play_voc(ARCHIVE_FILE_FX17_VOC);
						} else {
							play_voc(ARCHIVE_FILE_FX17_VOC);

							sub_ae_splash(hero, get_spell_cost(SP_FORAMEN_FORAMINOR, 0));

							/* success => the door opens */
							*(g_dng_map_ptr + MAP_POS(x,y)) &= 0x0f; /* clear higher 4 bits */
							*(g_dng_map_ptr + MAP_POS(x,y)) |= (DNG_TILE_OPEN_DOOR << 4);
							/* note that the 'unlocked' flag ......1. is not explicitly set. It will be set if the party closes the door. */
							g_steptarget_front = *(g_dng_map_ptr + MAP_POS(x,y));
							DNG_open_door();

							add_hero_ap(hero, 1L); /* hero gets 1 AP for the successful spell (comment was copied from lock picking) */

							g_new_menu_icons[6] = g_new_menu_icons[7] = g_new_menu_icons[8] = MENU_ICON_NONE;
							g_redraw_menuicons = 1;
						}
					}
				}
			}
		}

	} while ((ptr_doors++)->pos != -1);
}

/**
 * \brief   shows a message with the name of the first available hero of the group
 *
 * \param   msg         format string with one %s for the hero's name
 */
void print_msg_with_first_hero(char *msg)
{
	dsa_trace_enter(622, "seg076:print_msg_with_first_hero");
	struct struct_hero *hero = get_first_hero_available_in_group();

	sprintf(g_text_output_buf, msg, hero->alias);

	GUI_input(g_text_output_buf, 0);
	
	return;
}

/**
 * \brief   A trapdoor opens: a pit is added to the floor of the current square and a pit
 *          in the ceiling to the square below.
 *          In the dark (gs_dungeon_light != 0) the whole group falls, otherwise
 *          (light) DNG_pitfall() lets a random number of heroes fall.
 *
 * \param   max_damage  Each fallen hero takes a random amount of LE damage
 *                      in the range [1 .. max_damage].
 */
void DNG_pitfall_add_pit(const signed int max_damage)
{
	dsa_trace_enter(623, "seg076:DNG_pitfall_add_pit");
	play_voc(ARCHIVE_FILE_FX18_VOC);

	/* add a pit in the floor to the dungeon tile */
	*(g_dng_map_ptr + MAP_POS(gs_x, gs_y)) &= 0x0f; /* clear higher 4 bits */
	*(g_dng_map_ptr + MAP_POS(gs_x, gs_y)) |= (DNG_TILE_PIT << 4);

	if (gs_dungeon_light != 0)
	{
		/* light is off (gs_dungeon_light: 0 = light, 1/2 = dark; former comment said "light is on") */

		signed int i;
		struct struct_hero *hero;
#if FIX_PROBENLOG
		/* Probenlog (Art 9, Typ 11): im Dunkeln stuerzt die ganze Gruppe, Wurf 0 = kein Wurf */
		signed int plog_w[6];
#endif

		GUI_output(get_ttx(517)); /* "HOLLA, WAS IST DAS?@DER BODEN HIER SCHEINT MORSCH ZU SEIN, ER GIBT@..." */
		// Floor fails under your weight; you drop below.

		/* drop one level down */
		DNG_inc_level();

		/* add a pit in the ceiling to the dungeon tile */
		*(g_dng_map_ptr + MAP_POS(gs_x, gs_y)) &= 0x0f; /* clear higher 4 bits */
		*(g_dng_map_ptr + MAP_POS(gs_x, gs_y)) |= (DNG_TILE_PIT_IN_CEILING << 4);

		/* damage the heroes */
		hero = get_hero(0);
		for (i = 0; i <= 6; i++, hero++)
		{
			/* TODO: need to check if the hero is dead ? */
			if ((hero->typus != HERO_TYPE_NONE) && (hero->group_id == gs_active_group_id))
			{
#if FIX_PROBENLOG
				plog_w[0] = 11;
				plog_w[1] = 0;
				plog_w[2] = plog_w[3] = gs_group_member_counts[gs_active_group_id];
				plog_w[4] = random_schick(max_damage);
				plog_w[5] = max_damage;
				fix_probenlog(9, hero->alias, 6, plog_w);
				sub_hero_le(hero, plog_w[4]);
#else
				sub_hero_le(hero, random_schick(max_damage));
#endif
			}
		}
	} else {
		/* light is on */

		if (DNG_pitfall(max_damage))
		{
			/* Only some of the heroes fell; the active group consists of those remaining on the upper level. */

			/* move one level down */
			gs_dungeon_level++;
			load_area_description(1);

			/* add a pit in the ceiling to the dungeon tile */
			*(g_dng_map_ptr + MAP_POS(gs_x, gs_y)) &= 0x0f; /* clear higher 4 bits */
			*(g_dng_map_ptr + MAP_POS(gs_x, gs_y)) |= (DNG_TILE_PIT_IN_CEILING << 4);

			/* move one level up */
			gs_dungeon_level--;

			gs_x = gs_x_bak;
			gs_y = gs_y_bak;

			load_area_description(1);

			DNG_update_pos();
		} else {
			/* All heroes fell. So they form the active group on the lower floor. */

			/* add a pit in the ceiling to the dungeon tile */
			*(g_dng_map_ptr + MAP_POS(gs_x, gs_y)) &= 0x0f; /* clear higher 4 bits */
			*(g_dng_map_ptr + MAP_POS(gs_x, gs_y)) |= (DNG_TILE_PIT_IN_CEILING << 4);
		}
	}
}

/**
 * \brief   one pass of the dungeon loop: menu, movement and events
 *
 * \return              always 0 (the result of the dungeon handler is not used)
 */
signed int DNG_step(void)
{
	dsa_trace_enter(624, "seg076:DNG_step");
	signed int dng_tile;
	signed int l_di; /* REMARK: answer, i, ... */
	signed int (*dungeon_handler)(void);
	signed int retval;
	signed int tw_bak;
	signed int old_value;
	signed int x;
	signed int y;
	signed int pos;

	g_new_menu_icons[0] = MENU_ICON_SPLIT_GROUP;
	old_value = g_new_menu_icons[1];
	g_new_menu_icons[1] = (g_can_merge_group == -1 ? MENU_ICON_MERGE_GROUP_GRAYED : MENU_ICON_MERGE_GROUP);

	if (g_new_menu_icons[1] != old_value)
	{
		g_redraw_menuicons = 1;
	}

	g_new_menu_icons[2] = MENU_ICON_SWITCH_GROUP;
	g_new_menu_icons[3] = MENU_ICON_INFO;
	g_new_menu_icons[4] = MENU_ICON_MAP;
	g_new_menu_icons[5] = MENU_ICON_MAGIC;

	if (g_dng_extra_action == DNG_MENU_MODE_PLAIN && g_new_menu_icons[6] != MENU_ICON_CAMP)
	{
		g_new_menu_icons[6] = MENU_ICON_CAMP;
		g_redraw_menuicons = 1;
	}

	if (g_request_refresh != 0)
	{
		draw_main_screen();
		GUI_print_loc_line(get_tx(0)); /* DTX[0]: Name des Dungeons */
		g_request_refresh = g_redraw_menuicons = 0;
		g_dng_refresh_x_target = -1;
	}

	if (g_redraw_menuicons && g_pp20_index == 0)
	{
		draw_icons();
		g_redraw_menuicons = 0;
	}

	if (gs_viewdir != g_dng_refresh_direction || gs_x != g_dng_refresh_x_target || gs_y != g_dng_refresh_y_target)
	{
		DNG_update_pos();
		set_automap_tiles(gs_x, gs_y);
		DNG_fight();
	}

	/* TODO: potential bug: g_dng_level_changed is set to 1, but never back to 0 */
	/* REMARK: confirmed, no code sets it back to 0. After the first level change this block runs
	 * on every call, so g_lockpick_try_counter is always 0 when DNG_door() is called. */
	if ((gs_x != gs_x_bak) || (gs_y != gs_y_bak) || (signed char)g_dng_level_changed)
	{
		g_can_merge_group = can_merge_group();
		g_lockpick_try_counter = 0;
#if FIX_0087
		/* Fix 87: den Ebenenwechsel nur einmal auswerten */
		g_dng_level_changed = 0;
#endif
	}

	gs_x_bak = gs_x;
	gs_y_bak = gs_y;
	gs_viewdir_bak = gs_viewdir;

	handle_movement_input();

	if (g_mouse_rightclick_event || g_action_id == KEY_SCAN_CODE_PAGE_UP)
	{
		tw_bak = g_textbox_width;
		g_textbox_width = 3;

		for (l_di = retval = 0; l_di < 9; l_di++)
		{
			if (g_new_menu_icons[l_di] != MENU_ICON_NONE)
			{
				retval++;
			}
		}

		l_di = GUI_radio(get_ttx(534), (signed char)retval, /* "DUNGEON OPTIONEN" */
					get_ttx(535), /* "GRUPPE TEILEN" */
					get_ttx(536), /* "GRUPPEN VEREINEN" */
					get_ttx(537), /* "NÄCHSTE GRUPPE" */
					get_ttx(538), /* "SPIELSTAND" */
					get_ttx(539), /* "KARTE" */
					get_ttx(213), /* "ZAUBER SPRECHEN" */
					g_dng_extra_action == DNG_MENU_MODE_PLAIN ? get_ttx(306) :( /* "LAGER" */
						g_dng_extra_action == DNG_MENU_MODE_OPEN_DOOR ? get_ttx(540) :( /* "TÜR ÖFFNEN" */
						g_dng_extra_action == DNG_MENU_MODE_CLOSE_DOOR ? get_ttx(787) :( /* "TÜRE SCHLIESSEN" */
						g_dng_extra_action == DNG_MENU_MODE_UNLOCK_DOOR ? get_ttx(542) :( /* "TÜR EINSCHLAGEN" */
						g_dng_extra_action == 4 ? get_ttx(555) : get_ttx(541))))), /* "HEBEL BETÄTIGEN" / "TRUHE ÖFFNEN" */
					get_ttx(543), /* "SCHLOSS KNACKEN" */
					get_ttx(544)) - 1; /* "FORAMEN SPRECHEN" */

		if (l_di != -2)
		{
			g_action_id = l_di + ACTION_ID_ICON_1;
		}

		g_textbox_width = tw_bak;
	}

	l_di = 0;

	if (g_action_id == ACTION_ID_ICON_1)
	{
		GRP_split();
		g_can_merge_group = can_merge_group();

	} else if (g_action_id == ACTION_ID_ICON_2)
	{
		/* merge groups or reach hands through the mirror */
		pos = DNG_POS(gs_dungeon_level, gs_x, gs_y);

		/* Original-Bug: missing parentheses. The test for Hyggelik's ruin only covers the first
		 * position, so on square (1,8,5) of every dungeon "merge groups" shows the mirror text
		 * and sets gs_dng15_reached_hands instead of merging the groups. */
#if !defined(__BORLANDC__)
		if (g_abenteuer.gruppen_vereinen()) {
#else
#if FIX_0088
		/* Fix 88: beide Felder nur in Hyggeliks Ruine */
		if (gs_dungeon_id == DUNGEON_ID_HYGGELIKS_RUINE && (pos == DNG_POS(1,8,1) || pos == DNG_POS(1,8,5)))
#else
		if ((gs_dungeon_id == DUNGEON_ID_HYGGELIKS_RUINE && pos == DNG_POS(1,8,1)) || pos == DNG_POS(1,8,5))
#endif
		{
			GUI_output(get_tx(33)); /* FINAL.DTX: "IHR KÖNNT EUCH DURCH DIE BEIDEN SPIEGEL DIE HÄNDE REICHEN..." */

			gs_dng15_reached_hands = 1;
#endif
		} else {
			GRP_merge();
#if FIX_0089
			/* Fix 89: Symbol ausgrauen (Bright-Eyes-Fix zu Original-Bug 19)
			 * Original-Bug 19: After merging groups in a dungeon, the icon "merge groups" is not grayed.
			 * Compare to the corresponding code in town_step() in seg066.cpp, where the following line is present. */
			g_can_merge_group = -1;
#endif
			/* TODO: if a "dark" group was merged with a "lighted" group, make group "lighted". */
		}

	} else if (g_action_id == ACTION_ID_ICON_3)
	{
		GRP_switch_to_next(0);

	} else if (g_action_id == ACTION_ID_ICON_4)
	{
		game_options();

	} else if (g_action_id == ACTION_ID_ICON_5)
	{
		show_automap();

	} else if (g_action_id == ACTION_ID_ICON_6)
	{
		if (select_magic_user() > 0)
		{
			g_dng_refresh_direction = -1;
		}

	} else if (g_action_id == ACTION_ID_ICON_7 && g_dng_extra_action == DNG_MENU_MODE_PLAIN)
	{
		gs_town_loc_type = LOCTYPE_AREA_CAMP;
		g_area_camp_area_type = AREA_TYPE_DUNGEON; /* AREA_CAMP takes place in dungeon */
		l_di = 1;

	} else if (g_action_id == KEY_SCAN_CODE_ARROW_LEFT)
	{
		update_direction(3);
		g_new_menu_icons[6] = g_new_menu_icons[7] = g_new_menu_icons[8] = MENU_ICON_NONE;

	} else if (g_action_id == KEY_SCAN_CODE_ARROW_RIGHT)
	{
		update_direction(1);
		g_new_menu_icons[6] = g_new_menu_icons[7] = g_new_menu_icons[8] = MENU_ICON_NONE;

	} else if (g_action_id == KEY_SCAN_CODE_ARROW_UP)
	{
		if ((dng_tile = div16(g_steptarget_front)) == DNG_TILE_SEMIPERMEABLE_WALL)
		{
			dng_tile = 1 << gs_viewdir;

			if (g_steptarget_front & dng_tile & 0x0f)
				/* can only be entered if flag no. <direction> is set. */
			{
				DNG_timestep(1);
			}

		} else if ((dng_tile = div16(g_steptarget_front)) != DNG_TILE_WALL &&
				dng_tile != DNG_TILE_CLOSED_DOOR && /* closed door */
				dng_tile != DNG_TILE_REMOVABLE_WALL &&
				dng_tile != DNG_TILE_CHEST &&
				dng_tile != DNG_TILE_BLOCKER)
		{
			DNG_timestep(1);
		} else {
			no_way();
		}

	} else if (g_action_id == KEY_SCAN_CODE_ARROW_DOWN)
	{
		/* Original-Bug: unlike the step forward, a semipermeable wall (DNG_TILE_SEMIPERMEABLE_WALL)
		 * is not checked here, so it can always be passed walking backwards (vermutlich). */
#if FIX_0090
		/* Fix 90: rueckwaerts gilt das Richtungsflag der Gegenrichtung (wie vorwaerts).
		 * Ausnahme: Waende ganz ohne Richtungsflag (0xB0) bleiben rueckwaerts durchlaessig wie im Original.
		 * Nur so erreicht man den Giftflaschenraum (Ruine des Schwarzmagiers, Ebene 3, Wand 1,3) und die
		 * Truhenkammer im Drachenhort (Ebene 1, Wand 3,7); beide Raeume haben keinen anderen Zugang. */
		if ((dng_tile = div16(g_steptarget_back)) == DNG_TILE_SEMIPERMEABLE_WALL)
		{
			if (!(g_steptarget_back & 0x0f) || (g_steptarget_back & (1 << REVERSE_VIEWDIR(gs_viewdir)) & 0x0f))
			{
				DNG_timestep(-1);
			} else {
				no_way();
			}

		} else
#endif
		if ((dng_tile = div16(g_steptarget_back)) != DNG_TILE_WALL &&
				dng_tile != DNG_TILE_CLOSED_DOOR &&
				dng_tile != DNG_TILE_REMOVABLE_WALL &&
				dng_tile != DNG_TILE_CHEST &&
				dng_tile != DNG_TILE_BLOCKER)
		{
			DNG_timestep(-1);
		} else {
			no_way();
		}

	} else if (g_action_id >= ACTION_ID_ICON_7 &&
			g_action_id <= ACTION_ID_ICON_9 &&
			g_new_menu_icons[g_action_id - ACTION_ID_ICON_1] != -1)
	{
		if (g_dng_extra_action == DNG_MENU_MODE_OPEN_DOOR || g_dng_extra_action == DNG_MENU_MODE_CLOSE_DOOR || g_dng_extra_action == DNG_MENU_MODE_UNLOCK_DOOR)
		{
			DNG_door(g_action_id);
		} else if (g_action_id == ACTION_ID_ICON_7 && g_dng_extra_action == DNG_MENU_MODE_OPEN_CHEST)
		{
			loot_special_chest(1);

			if (g_get_extra_loot)
			{
				x = gs_x;
				y = gs_y;

				switch (gs_viewdir)
				{
					case NORTH: y--; break;
					case EAST:  x++; break;
					case SOUTH: y++; break;
					case WEST:  x--; break;
				}

				*(g_dng_map_ptr + MAP_POS(x,y)) |= (0x02);
				/* set bit 1, for a chest: 'opened' (see DNG_TILE_CHEST) */
			}
#if !defined(__BORLANDC__)
		} else if (g_action_id == ACTION_ID_ICON_7)
#else
		} else if (g_action_id == ACTION_ID_ICON_7 && (!gs_dng15_lever_south || !gs_dng15_lever_north))
#endif
		{
#if !defined(__BORLANDC__)
			g_abenteuer.hebel();
#else
			DNG15_riddle();
#endif
		}
	}

	if ((gs_dungeon_id != DUNGEON_ID_NONE) && (g_dng_loaded_dungeon_id != -1) && !l_di)
	{
		DNG_use_stairs();
		DNG_see_door();
		DNG_see_chest();
		DNG_see_lever();

#if !defined(__BORLANDC__)
		g_abenteuer.dungeon_schritt();
#else
		dungeon_handler = g_dng_handlers[gs_dungeon_id - 1];

		retval = dungeon_handler();
#endif
	}

	return 0;
}

struct stair_struct {
	int16_t pos;
	int8_t target_x;
	int8_t target_y;
};

/**
 * \brief   if the group stands on stairs: moves it to the target of the stairs
 *
 *          target_x: bits 0..3 x, bit 7 = downstairs, bit 6 = one more level;
 *          target_y: bits 0..3 y, bits 4.. new view direction.
 */
void DNG_use_stairs(void)
{
	dsa_trace_enter(625, "seg076:DNG_use_stairs");
	signed int target_pos;
	struct stair_struct *stair_ptr;
	stair_ptr = (struct stair_struct*)g_dungeon_stairs_buf;

	target_pos = DNG_POS(gs_dungeon_level, gs_x, gs_y);

#if !defined(__BORLANDC__)
	if (sizeof(struct stair_struct) != 4)
	{
		D1_INFO("sizeof(struct stair_struct) = %ld\n", sizeof(struct stair_struct));
		exit(-1);
	}
#endif

	do {
		if (stair_ptr->pos == target_pos)
		{
			/* found the current stairs */
			gs_x = (stair_ptr->target_x & 0x0f);
			gs_y = (stair_ptr->target_y & 0x0f);
			gs_viewdir = (stair_ptr->target_y >> 4);

			if (stair_ptr->target_x & 0x80)
			{
				/* downstairs */
				if (stair_ptr->target_x & 0x40)
				{
					gs_dungeon_level++;
				}

				DNG_inc_level();

			} else {
				/* upstairs */
				if (stair_ptr->target_x & 0x40)
				{
					gs_dungeon_level--;
				}

				DNG_dec_level();
			}

			set_automap_tiles(gs_x, gs_y);

			break;
		}

	} while ((stair_ptr++)->pos != -1);
}

/**
 * \brief   sets the door icon and menu mode if the group faces a door
 */
void DNG_see_door(void)
{
	dsa_trace_enter(626, "seg076:DNG_see_door");
	signed int dng_tile;

	if ((dng_tile = div16(g_steptarget_front)) == DNG_TILE_CLOSED_DOOR || dng_tile == DNG_TILE_OPEN_DOOR)
	{
		/* standing directly in front of a door, facing it */
		if (g_new_menu_icons[6] != MENU_ICON_OPEN_CLOSE_DOOR && g_new_menu_icons[6] != MENU_ICON_SMASH_DOOR)
		{
			g_new_menu_icons[6] = MENU_ICON_OPEN_CLOSE_DOOR;
			g_redraw_menuicons = 1;
		}

		if (g_new_menu_icons[6] != MENU_ICON_SMASH_DOOR)
		{
			g_dng_extra_action = (dng_tile == DNG_TILE_CLOSED_DOOR ? DNG_MENU_MODE_OPEN_DOOR : DNG_MENU_MODE_CLOSE_DOOR);
		}

	} else {
		if (g_new_menu_icons[6] != MENU_ICON_NONE &&
			(g_dng_extra_action == DNG_MENU_MODE_OPEN_DOOR || g_dng_extra_action == DNG_MENU_MODE_CLOSE_DOOR || g_dng_extra_action == DNG_MENU_MODE_UNLOCK_DOOR))
		{
			/* no door ahead any more (moved or turned away); former comment: "standing two squares away from a door, facing it" */
			g_new_menu_icons[6] = g_new_menu_icons[7] = g_new_menu_icons[8] = MENU_ICON_NONE;
			g_redraw_menuicons = 1;
			g_dng_extra_action = DNG_MENU_MODE_PLAIN;
		}
	}
}

/**
 * \brief   sets the chest icon and menu mode if the group faces a chest
 */
void DNG_see_chest(void)
{
	dsa_trace_enter(627, "seg076:DNG_see_chest");
	if (div16(g_steptarget_front) == DNG_TILE_CHEST)
	{
		/* standing directly in front of a treasure chest, facing it */
		if (g_new_menu_icons[6] != MENU_ICON_OPEN_CHEST)
		{
			g_new_menu_icons[6] = MENU_ICON_OPEN_CHEST;
			g_redraw_menuicons = 1;
			g_dng_extra_action = DNG_MENU_MODE_OPEN_CHEST;
		}

	} else {
		if (g_new_menu_icons[6] != MENU_ICON_NONE && g_dng_extra_action == DNG_MENU_MODE_OPEN_CHEST)
		{
			/* no chest ahead any more (moved or turned away); former comment: "standing two squares away from a treasure chest, facing it" */
			g_new_menu_icons[6] = g_new_menu_icons[7] = g_new_menu_icons[8] = MENU_ICON_NONE;
			g_redraw_menuicons = 1;
			g_dng_extra_action = DNG_MENU_MODE_PLAIN;
		}
	}
}

/**
 * \brief   dungeon mode of the game loop: loads the dungeon if needed and runs DNG_step()
 */
void do_dungeon(void)
{
	dsa_trace_enter(628, "seg076:do_dungeon");
	signed int tw_bak;

#if !defined(__BORLANDC__)
	/* der Block bilder des Dungeons nennt einen anderen Satz, etwa auf einer anderen Ebene: neu vorbereiten */
	if ((g_dng_loaded_dungeon_id == gs_dungeon_id) && (g_area_prepared == AREA_TYPE_DUNGEON) && (g_abenteuer.dungeon(gs_dungeon_id)->bilder != gs_dungeon_gfx_style)) g_area_prepared = AREA_TYPE_NONE;
#endif
	if ((g_dng_loaded_dungeon_id != gs_dungeon_id) || g_area_prepared || g_dng_init_flag)
	{
		g_dng_map_ptr = g_dng_map;

		prepare_area(0);

		set_audio_track(ARCHIVE_FILE_DUNGEON_XMI);
#if defined(__BORLANDC__)
		g_dng_gfxtab = (struct dng_gfxtab*)(MK_FP(_DS, (!gs_dungeon_gfx_style ? FP_OFF(&g_dng_gfxtab_wood) : (gs_dungeon_gfx_style == 1 ? FP_OFF(&g_dng_gfxtab_marble) : FP_OFF(&g_dng_gfxtab_stone)))));
#else
		g_dng_gfxtab = (!gs_dungeon_gfx_style ? g_dng_gfxtab_wood : (gs_dungeon_gfx_style == 1 ? g_dng_gfxtab_marble : g_dng_gfxtab_stone));
#endif

		g_dng_init_flag = 0;
		g_request_refresh = 1;
	}

	g_current_ani = -1;

	gs_dungeon_id_bak = gs_dungeon_id;

	tw_bak = g_textbox_width;
	g_textbox_width = 7;

	DNG_step();

	g_textbox_width = tw_bak;
}

#if !defined(__BORLANDC__)
#pragma pack(1)
#endif
struct dungeon_fight {
	int16_t pos;
	int16_t fight_id;
	int16_t flee_north;
	int16_t flee_east;
	int16_t flee_south;
	int16_t flee_west;
	int16_t ap;
};
#if !defined(__BORLANDC__)
#pragma pack()
#endif

STATIC_ASSERT(sizeof(struct dungeon_fight) == 14, struct_dungeon_fight_needs_to_be_14_bytes);

/**
 * \brief   starts the fixed fights of the current square (dungeon fight table)
 *
 *          The AP of the table entry are given only if do_fight() returns 0 (won).
 */
void DNG_fight(void)
{
	dsa_trace_enter(629, "seg076:DNG_fight");
	signed int target_pos;
	struct dungeon_fight *fight_ptr = (struct dungeon_fight*)g_dungeon_fights_buf;

	target_pos = DNG_POS(gs_dungeon_level, gs_x, gs_y);

#if !defined(__BORLANDC__)
	/* eigene Dungeons ohne feste Kaempfe: die Liste besteht nur aus dem Endezeichen.
	 * Die Schleife unten schaut erst danach auf das Ende und liest dann, was zuvor im Puffer stand */
	if (fight_ptr->pos == -1) return;
	/* Die Gruppe hat den Dungeon gerade verlassen (leave_dungeon): DNG_step() laeuft noch einmal mit den Koordinaten
	 * der Stadt, der Puffer enthaelt da schon anderes. Ohne Endezeichen liest die Schleife ueber den Puffer hinaus */
	if (!gs_dungeon_id) return;
#endif
	do {
		if (fight_ptr->pos == target_pos)
		{
			/* set positions of heroes which escape from the fight */
			g_fig_escape_position[NORTH] = fight_ptr->flee_north;
			g_fig_escape_position[EAST] = fight_ptr->flee_east;
			g_fig_escape_position[SOUTH] = fight_ptr->flee_south;
			g_fig_escape_position[WEST] = fight_ptr->flee_west;
#if !defined(__BORLANDC__)
			/* Abenteuer ohne Angabe "flucht" (alle vier -1): zurueck auf das Feld, von dem die Gruppe kam, sonst auf ein
			 * Nachbarfeld mit Gang. gs_x_bak ist hier noch das Feld vor dem Schritt (DNG_step setzt es erst danach) */
			if (fight_ptr->flee_north == -1) {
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
#endif

			/* execute the fight */
			if (!do_fight(fight_ptr->fight_id))
			{
				add_hero_ap_all(fight_ptr->ap);
			}

			/* play the music for the DUNGEON again */
			set_audio_track(ARCHIVE_FILE_DUNGEON_XMI);
		}

	} while ((++fight_ptr)->pos != -1);
}

/**
 * \brief   the group finds a barrel of water
 *
 * \param   unit_ptr    pointer to the number of water units
 */
void DNG_waterbarrel(uint8_t *unit_ptr)
{
	dsa_trace_enter(630, "seg076:DNG_waterbarrel");
	signed int inv_slot;
	signed int hero_i;
	signed int answer;
	signed int units_needed;
	signed int hero_refilled;
	signed int hero_refilled_counter;
	signed int done;
	struct struct_hero *hero;

	done = 0;

	/* TODO: check the value of unit_ptr first and skip if unit_ptr <= 0*/

	do {
		sprintf(g_dtp2,	get_ttx(781), *unit_ptr); /* "IHR FINDET EIN GROSSES FASS MIT %d EINHEITEN WASSER.@WOLLT IHR" */

		answer = GUI_radio(g_dtp2, 3, get_ttx(782), get_ttx(783), get_ttx(784)); /* "EUREN DURST STILLEN?" / "EURE VORRÄTE AUFFRISCHEN?" / "DIE FINGER DAVON LASSEN?" */

		if (answer == 1) {

			/* drink */
			hero = get_hero(0);
			for (hero_i = 0; hero_i <= 6; hero_i++, hero++) {

				if ((hero->typus != HERO_TYPE_NONE) && (hero->group_id == gs_active_group_id) &&
					!hero->flags.dead)
				{
					/* 1 unit of water <=> 10 Points of thirst */

					units_needed = (hero->thirst + 9) / 10;
					/* +9 means: round up */

					if (*unit_ptr <= units_needed)
					{
						/* not enough units in the barrel for this hero */
						hero->thirst -= *unit_ptr * 10;

						if (hero->thirst < 0)
						{
							hero->thirst = 0;
						}

						*unit_ptr = 0;

						GUI_output(get_ttx(785)); /* "DAS FASS IST NUN LEER." */

						break;
					} else {
						/* this hero quenches his/her thirst completely */
						*unit_ptr -= units_needed;
						hero->thirst = 0;
					}
				}
			}

		} else	if (answer == 2) {

			/* replenish WATERSKINS */
			hero = get_hero(0);
			for (hero_refilled_counter = hero_i = 0; hero_i <= 6; hero_i++, hero++)
			{
				if ((hero->typus != HERO_TYPE_NONE) && (hero->group_id == gs_active_group_id) &&
					!hero->flags.dead)
				{
					for (inv_slot = hero_refilled = 0; inv_slot < NR_HERO_INVENTORY_SLOTS; inv_slot++)
					{
						if (hero->inventory[inv_slot].item_id == ITEM_ID_WASSERSCHLAUCH)
						{
							units_needed = 0;

#if FIX_0447
							/* Fix 447: ein leerer Schlauch hat beide Bits gesetzt (beim Trinken wird erst half_empty,
							 * dann zusaetzlich empty gesetzt). Darum zuerst auf "leer" pruefen: 2 Einheiten statt 1.
							 * Gemeldet von Andrean (Crystals-Forum). */
							if (hero->inventory[inv_slot].flags.empty) {

								units_needed = 2;

							} else if (hero->inventory[inv_slot].flags.half_empty) {

								units_needed = 1;
							}
#else
							if (hero->inventory[inv_slot].flags.half_empty) {

								units_needed = 1;

							} else if (hero->inventory[inv_slot].flags.empty) {

								units_needed = 2;
							}
#endif

#if FIX_0091
							/* Fix 91: erst nachsehen, was im Fass ist: aus einem leeren Fass nichts fuellen,
							 * mit der letzten Einheit wird ein leerer Schlauch nur halb voll */
							if ((units_needed != 0) && (*unit_ptr > 0))
							{
								hero_refilled = 1;

								if (*unit_ptr < units_needed) {
									hero->inventory[inv_slot].flags.empty = 0;
									hero->inventory[inv_slot].flags.half_empty = 1;
								} else {
									hero->inventory[inv_slot].flags.half_empty = hero->inventory[inv_slot].flags.empty = 0;
								}
#else
							if (units_needed != 0)
							{
								hero_refilled = 1;

								/* refill waterskin */
								hero->inventory[inv_slot].flags.half_empty = hero->inventory[inv_slot].flags.empty = 0;
#endif

								/* Original-Bug: the skin is refilled before checking the barrel. With
								 * *unit_ptr == 0 (or 1 for an empty skin) every further skin is still filled
								 * and "DAS FASS IST NUN LEER." is shown again and again. */
								if (*unit_ptr <= units_needed) {

									/* empty the barrel completely */
									GUI_output(get_ttx(785)); /* "DAS FASS IST NUN LEER." */

									*unit_ptr = 0;

								} else {
									/* remove units from the barrel */
									*unit_ptr -= units_needed;
								}
							}
						}
					}

					if (hero_refilled) {
						hero_refilled_counter++;
					}
				}
			}

			/* print a message if no hero used the barrel */
			if (!hero_refilled_counter) {
#if FIX_0091
				/* Fix 91 (Teil 2): wenn das Fass schon leer war, "DAS FASS IST NUN LEER." statt "VORRAETE SIND NOCH ALLE VOLL." */
				GUI_output(*unit_ptr == 0 ? get_ttx(785) : get_ttx(786));
#else
				GUI_output(get_ttx(786)); /* "EURE VORRÄTE SIND NOCH ALLE VOLL." */
#endif
			}

			done = 1;
		} else {
			/* stay away or pushed ESC */
			done = 1;
		}

	} while (!done);
}

/**
 * \brief   sets the lever icon in Hyggelik's ruin (DNG15) on the two mirror squares
 */
void DNG_see_lever(void)
{
	dsa_trace_enter(631, "seg076:DNG_see_lever");
	signed int target_pos;

	target_pos = DNG_POS(gs_dungeon_level, gs_x, gs_y);

#if !defined(__BORLANDC__)
	if (g_abenteuer.hebel_da())
#else
	if (gs_dungeon_id == DUNGEON_ID_HYGGELIKS_RUINE &&
		(target_pos == DNG_POS(1,8,1) || target_pos == DNG_POS(1,8,5)) &&
		(!gs_dng15_lever_south || !gs_dng15_lever_north))
#endif
	{
		if (g_new_menu_icons[6] == MENU_ICON_NONE)
		{
			g_new_menu_icons[6] = MENU_ICON_MOVE_LEVER;
			g_redraw_menuicons = 1;
			g_dng_extra_action = DNG_MENU_MODE_LEVER;
		}

	} else if (g_new_menu_icons[6] != MENU_ICON_NONE && g_dng_extra_action == DNG_MENU_MODE_LEVER)
	{
			g_new_menu_icons[6] = MENU_ICON_NONE;
			g_redraw_menuicons = 1;
			g_dng_extra_action = DNG_MENU_MODE_PLAIN;
	}
}
