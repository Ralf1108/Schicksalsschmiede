/*
 * seg033 - Kampf: Kampfmenue eines Helden (FIG_menu)
 *
 * Inhalt:    FIG_menu() zeigt das Kampfmenue des aktiven Helden (Bewegen, Angriff, Sichern,
 *            Zaubern, Gegenstand benutzen/wechseln/wegwerfen, Waffe wechseln, Werte
 *            pruefen, Abwarten, Computerkampf, Verlassen/Laden, alte Optionen) und setzt
 *            danach action_id, Ziel und BP. Verschreckte oder fliehende Helden fliehen,
 *            abtruennige Helden, NSC und der Computerkampf gehen an AFIG_hero_turn().
 *            Greift im Endkampf F144 ein anderer Held als der Hauptakteur an, bricht das
 *            Getuemmel los (alle Gegner frei).
 * Aufrufer:  FIG_do_round() (seg032).
 * Daten:     g_finalfight_tumult (Endkampf: Getuemmel ausgeloest), g_autofight_magic (Magie
 *            im Computerkampf).
 * Besonders: Zauberziel ohne Obergrenze: ein Deko-Objekt (Id >= 50, Baum, Fass) wird als Ziel
 *            angenommen und spaeter als Gegner behandelt (Zugriff ausserhalb
 *            g_enemy_sheets). Kommentar zu WEAPON_GFX_ID_NONE berichtigt (-1).
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Yo seg033.c
 */
#include <stdio.h>
#include <string.h>

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg006.h"
#include "seg007.h"
#include "seg032.h"
#include "seg034.h"
#include "seg035.h"
#include "seg036.h"
#include "seg038.h"
#include "seg039.h"
#include "seg041.h"
#include "seg047.h"
#include "seg096.h"
#include "seg097.h"
#include "seg098.h"
#include "seg105.h"
#include "seg106.h"
#if FIX_0449
#include "seg026.h"
#endif

signed char g_finalfight_tumult = 0; // ds:0x5f30
signed char g_autofight_magic = 0; // ds:0x5f31
static const char g_red_string1[5] = "\xf1%s\xf0"; // ds:0x5f32
static const char g_red_string2[5] = "\xf1%s\xf0"; // ds:0x5f37
static const char g_space_separated_strings[6] = "%s %s"; // ds:0x5f3c
static const char g_empty_string3[1] = ""; // ds:0x5f42
static const char g_empty_string4[1] = ""; // ds:0x5f43
static const char g_empty_string5[1] = ""; // ds:0x5f44

#if FIX_0449
/* Fix 449: diese Zauber lehnen den Zaubernden als Ziel ab ("DIESER SPRUCH IST NICHT AUF SICH SELBST ANWENDBAR!"
 * u. a.). Im Original kam die Meldung erst nach der Zauberprobe, die Kampfrunde war verloren; beim Angriff auf
 * sich selbst darf man dagegen neu waehlen. Jetzt dieselbe Meldung schon bei der Zielwahl und neue Wahl. */
static signed int fix_kein_selbstziel(const signed int spell_id)
{
	dsa_trace_enter(334, "seg033:fix_kein_selbstziel");
	switch (spell_id) {
	case SP_BEHERRSCHUNG_BRECHEN:
	case SP_BAND_UND_FESSEL:
	case SP_SOMNIGRAVIS_TAUSENDSCHLAF:
	case SP_HEXENSPEICHEL:
	case SP_BLITZ_DICH_FIND:
	case SP_EISENROST_UND_GRUENER_SPAN:
	case SP_FULMINICTUS_DONNERKEIL:
	case SP_IGNIFAXIUS_FLAMMENSTRAHL:
	case SP_PLUMBUMBARUM_UND_NARRETEI:
	case SP_CH_STEIGERN:
	case SP_FF_STEIGERN:
	case SP_GE_STEIGERN:
	case SP_IN_STEIGERN:
	case SP_KK_STEIGERN:
	case SP_KL_STEIGERN:
	case SP_MU_STEIGERN:
	case SP_PARALUE_PARALEIN:
		return 1;
	}
	return 0;
}

/* dieselbe Meldung wie im Zauber selbst (Texte aus SPELLTXT.LTX, danach wieder den Kampftext laden wie use_spell()) */
static void fix_selbstziel_meldung(const struct struct_hero *hero)
{
	dsa_trace_enter(335, "seg033:fix_selbstziel_meldung");
	signed int tx_file_bak = g_tx_file_index;

	load_tx(ARCHIVE_FILE_SPELLTXT_LTX);

	if (hero->spell_id == SP_HEXENSPEICHEL) {
		sprintf(g_dtp2, get_tx(20), hero->alias); /* "%s KANN MIT HEXENSPEICHEL KEINE SELBSTHEILUNG ERREICHEN." */
	} else if (hero->spell_id == SP_BEHERRSCHUNG_BRECHEN) {
		strcpy(g_dtp2, get_tx(0)); /* "SELBSTAUFLEHNUNG IST UNMOEGLICH." */
	} else {
		strcpy(g_dtp2, get_tx(112)); /* "DIESER SPRUCH IST NICHT AUF SICH SELBST ANWENDBAR!" */
	}

	if ((tx_file_bak != -1) && (tx_file_bak != ARCHIVE_FILE_SPELLTXT_LTX)) {
		load_tx(tx_file_bak);
	}

	GUI_output(g_dtp2);
}
#endif

/**
 * \brief   combat menu
 *
 * \param   hero        pointer to the hero
 * \param   hero_pos    position of the hero in the group (object id = hero_pos + 1)
 * \param   x           x-coordinate on the chessboard
 * \param   y           y-coordinate on the chessboard
 */
void FIG_menu(struct struct_hero *hero, const signed int hero_pos, signed int x, signed int y)
{
	dsa_trace_enter(336, "seg033:FIG_menu");
	signed int selected;
	signed int first_menu;
	signed int txt_tabpos_bak;
	signed int done;
	signed int target_x;
	signed int target_y;
	signed int weapon_gfx_id_ranged;
	signed char target_object_id;
	signed int weapon_gfx_id_1;
	signed int weapon_gfx_id_ranged_2;
	signed char at;
	signed char pa;
	struct item_stats *p_itemsdat;
	struct weapon_stats *weapon;
	struct spell_descr *spell_description;
	signed int damage_lo;
	signed int damage_hi;
	signed int weapon_id;
	signed int radio_i;
	signed int i; /* dual use: mod_slot, enemy_id */
	struct struct_fighter *p_fighter;
	signed int tw_bak;
	signed int inventary_slot_knapsack[16];

	first_menu = 1;
	done = 0;

	while ((done == 0) && (hero->fight_bp_left > 0)) {

		if (g_fig_cb_marker_id != -1) {
			FIG_remove_from_list(g_fig_cb_marker_id, 0);
			g_fig_cb_marker_id = -1;
		}

		FIG_init_list_elem(hero_pos + 1);
		draw_fight_screen_pal(0);

		if (hero->flags.scared || (hero->action_id == FIG_ACTION_FLEE)) {

			hero->flags.tied = 0; /* unset 'tied' flag (why??) */
			hero->flags.petrified = 0; /* unset 'petrified' flag (why???) */

			if (FIG_find_path_to_target((uint8_t*)hero, hero_pos, x, y, 5) != -1) {
				FIG_prepare_hero_ani(hero, hero_pos); /* probably: execute hero movement based on path saved in g_fig_move_pathdir. */
			}
			done = 1;

		} else if (hero->flags.renegade || (hero->npc_id > 0)|| (g_autofight != 0)) {

			hero->action_id = FIG_ACTION_WAIT;

			if (((SKRIPT_WERT(!(g_abenteuer.kampf_merkmale(g_current_fight_id) & KAMPF_ZWEIKAMPF)) g_current_fight_id != FIGHT_ID_F144) || (g_finalfight_tumult)) &&
				(hero->fight_bp_left >= 3))
			{
				AFIG_hero_turn(hero, hero_pos, x, y);
			}
			done = 1;
		} else {

			selected = -1;
			do {
				g_basepos_x = ((x + y < 15) ? 90 : -90);
				g_basepos_y = ((x + y < 15) ? -30 : 30);

				/* prepare question with BP */
				sprintf(g_dtp2, get_tx(18), hero->fight_bp_left); /* "WAS WILLST DU TUN?@DU HAST NOCH %d BP" */

				txt_tabpos_bak = g_txt_tabpos[0];
				g_txt_tabpos[0] = g_basepos_x + 204;

				call_mouse();

				weapon_id = hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id;

				if (!g_itemsdat[weapon_id].flags.weapon || (g_itemsdat[weapon_id].flags.weapon && hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.broken)) {
					/* test 'broken' flag */
					/* no weapon or weapon broken, use red color for "change weapon" */
					sprintf(g_text_output_buf, (char*)g_red_string1, get_tx(24)); /* "WAFFE WECHSELN~(2)" */
				} else {
					/* good weapon, no special color */
					strcpy(g_text_output_buf, get_tx(24)); /* "WAFFE WECHSELN~(2)" */
				}

				if (hero->attrib[ATTRIB_KK].current * 110 <= hero->load) {
					/* too much weight, use red color for "drop item" */
					sprintf(g_text_output_buf + 50, (char*)g_red_string2, get_tx(46)); /* "GGST. WEGWERFEN~(1)" */
				} else {
					/* weight ok, no special color */
					strcpy(g_text_output_buf + 50, get_tx(46)); /* "GGST. WEGWERFEN~(1)" */
				}

				/* show radio menu. The 13th option "ALTE OPTIONEN" is only offered in the first menu of this turn */
				selected = GUI_radio(g_dtp2, first_menu != 0 ? 13 : 12,
							get_tx(19), /* "BEWEGEN~(1/F)" */
							get_tx(20), /* "ANGRIFF~(3)" */
							get_tx(21), /* "SICHERN~(3)" */
							get_tx(22), /* "ZAUBERN~(5)" */
							get_tx(23), /* "GGST. BENUTZEN~(3)" */
							g_text_output_buf + 50,
							g_text_output_buf,
							get_tx(16), /* "GGST. WECHSELN~(2)" */
							get_tx(26), /* "WERTE PRÜFEN" */
							get_tx(25), /* "ABWARTEN" */
							get_tx(34), /* "COMPUTERKAMPF" */
							get_tx(51), /* "VERLASSEN / LADEN" */
							get_tx(27)); /* "ALTE OPTIONEN" */

				call_mouse_bg();
				g_txt_tabpos[0] = txt_tabpos_bak;
				g_basepos_x = 0;
				g_basepos_y = 0;

			} while (selected == -1);

			first_menu = 0;

			if (selected == FIG_ACTION_MOVE) {
				/* MOVE / BEWEGEN */

				if (hero->flags.tied) {

					/* Probe: MU + 2 */
					if (test_attrib(hero, ATTRIB_MU, 2) > 0) {

						/* Success */
						hero->flags.tied = 0;

					} else if (hero->attrib[ATTRIB_MU].current > 4) {
						/* Failure */
						/* MU - 2 for 7 hours */
						i = get_free_mod_slot();
						set_mod_slot(i, HOURS(7), (uint8_t*)&hero->attrib[ATTRIB_MU].current, -2, (signed char)hero_pos);
					}
				}

				if (!hero->flags.tied) {

					hero->action_id = FIG_ACTION_MOVE;

					if (hero->fight_bp_left > 0) {
						/* let the player select a move destination */

						call_mouse();

						FIG_move_hero(hero, hero_pos, &x, &y);

						call_mouse_bg();

						/* Moving destroys an active 'Chamaelioni' spell */
						hero->flags.chamaelioni = 0; /* unset 'chamaelioni' flag.  (???) */
						/* TODO: What if the target square agreed with the starting square (such that no movement has happened? */

					} else {
						/* no BP left */
						sprintf(g_dtp2, get_tx(17), hero->alias); /* "%s HAT LEIDER NICHT MEHR SO VIELE BEWEGUNGSPUNKTE IN DIESER RUNDE." */
						GUI_output(g_dtp2);
					}

				} else {
					sprintf(g_dtp2,	get_tx(7), hero->alias); /* "%s IST GEBANNT UND KANN SICH NICHT BEWEGEN!" */
					GUI_output(g_dtp2);
				}
			} else if (selected == FIG_ACTION_MELEE_ATTACK) {
				/* ATTACK / ANGRIFF */

				if (hero->fight_bp_left >= 3) {

					target_x = x;
					target_y = y;
					target_object_id = -5;
					if ((weapon_gfx_id_ranged = FIG_weapon_gfx_id_ranged(hero)) == WEAPON_GFX_ID_NONE) {
						/* not a range weapon */
						call_mouse();

						target_object_id = FIG_cb_select_target(&target_x, &target_y, 1);

						call_mouse_bg();
					} else {
						if (range_attack_check_ammo(hero, 1)) {

							/* a range weapon */
							call_mouse();

							target_object_id = FIG_cb_select_target(&target_x, &target_y, 99);

							call_mouse_bg();
						}
					}

					if (target_object_id != -5) {

						if ((target_object_id <= 0) || (target_object_id >= 50)) {
							GUI_output(get_tx(28)); /* "UNGÜLTIGES ZIEL!" */
						} else if (target_object_id == (hero_pos + 1)) {
							GUI_output(get_tx(3)); /* "BIST DU VERRÜCKT?@ICH BEGEHE DOCH KEINEN SELBSTMORD!" */
						} else if (((target_object_id < 10) && get_hero(target_object_id - 1)->flags.dead) ||
								//((target_object_id >= 10) && (target_object_id < 30) && (g_enemy_sheets[target_object_id - 10].flags.dead || g_enemy_sheets[target_object_id - 10].flags.dead)) ||
								((target_object_id >= 10) && (target_object_id < 30) && (g_enemy_sheets[target_object_id - 10].flags.dead || g_enemy_sheets[target_object_id - 10].flags.mushroom)) ||
								/* TODO: check target_object_id < 50 */
								//((target_object_id >= 30) && (g_enemy_sheets[target_object_id - 30].flags.dead || g_enemy_sheets[target_object_id - 30].flags.mushroom)))
								((target_object_id >= 30) && (g_enemy_sheets[target_object_id - 30].flags.dead || g_enemy_sheets[target_object_id - 30].flags.mushroom)))
						{
							GUI_output(get_tx(29)); /* "HIER BRAUCHST DU KEINE KRAFT MEHR ZU VERSCHWENDEN" */

							hero->action_id = FIG_ACTION_MOVE;

							/* set target id to 0 */
							hero->target_object_id = 0;

						} else if (
								(weapon_gfx_id_ranged != WEAPON_GFX_ID_NONE)
								&& (manhattan_distance(x, y, target_x, target_y) < 2)
						) {
							/* too close for ranged attack */

							GUI_output(get_ttx(508)); /* "ZU NAH!" */

							hero->action_id = FIG_ACTION_MOVE;

							/* set target id to 0 */
							hero->target_object_id = 0;

						} else {
							hero->fight_atpa_mod = 0;

							if (weapon_gfx_id_ranged == WEAPON_GFX_ID_NONE) {

								selected = -1;

								do {
									call_mouse();

									selected = GUI_radio(get_ttx(584), 3, get_ttx(585), get_ttx(586), get_ttx(587)); /* "WIE WILLST DU ATTACKIEREN?" / "AGGRESSIV" / "NORMAL" / "VORSICHTIG" */

									call_mouse_bg();

								} while (selected == -1);

								hero->fight_atpa_mod = selected == 1 ? 2 : (selected == 2) ? 0 : -2;
							}

							/* set target id */
							hero->target_object_id = target_object_id;
							/* set BP to 0 */
							hero->fight_bp_left = 0;

							/* the condition weapon_gfx_id_ranged > 0 is a bit crude.
							 * It distinuishes WEAPON_GFX_ID_NONE == -1
							 * from the WEAPON_GFX_ID_RANGED_... values 3, 4 and 5
							 */
							hero->action_id = (weapon_gfx_id_ranged > 0 ? FIG_ACTION_RANGE_ATTACK : FIG_ACTION_MELEE_ATTACK);

							done = 1;
						}
					}
				} else {
					/* no BP left */
					sprintf(g_dtp2,	get_tx(17), hero->alias); /* "%s HAT LEIDER NICHT MEHR SO VIELE BEWEGUNGSPUNKTE IN DIESER RUNDE." */
					GUI_output(g_dtp2);
				}
			} else if (selected == FIG_ACTION_GUARD) {
				/* GUARD / SICHERN */

				if (hero->fight_bp_left >= 3) {

					/* set BP to 0 */
					hero->fight_bp_left = 0;

					hero->action_id = FIG_ACTION_GUARD;

					done = 1;
				} else {
					/* no BP left */
					sprintf(g_dtp2, get_tx(17), hero->alias); /* "%s HAT LEIDER NICHT MEHR SO VIELE BEWEGUNGSPUNKTE IN DIESER RUNDE." */
					GUI_output(g_dtp2);
				}

			} else if (selected == FIG_ACTION_SPELL) {
				/* CAST SPELL / ZAUBERN */

				if (hero->typus < HERO_TYPE_HEXE) {
					/* not a spellcaster */
					GUI_output(get_ttx(215)); /* "DIESER HELD KANN NICHT ZAUBERN!" */
				} else {

					if (hero->fight_bp_left >= 5) {

						call_mouse();
						hero->spell_id = select_spell(hero, 0);
						call_mouse_bg();

						if (hero->spell_id > 0) {

							hero->action_id = FIG_ACTION_MOVE;
							hero->target_object_id = 0;

							spell_description = &g_spell_descriptions[hero->spell_id];

							if (spell_description->where_to_use == -1) {

								/* not a combat spell */
								GUI_output(get_ttx(592)); /* "DIES IST KEIN ZAUBER, DER IM KAMPF ANWENDBAR WÄRE!" */

							} else {

								if (spell_description->target_type) {

									target_x = x;
									target_y = y;
									/* weapon_id is reused as maximal range for FIG_cb_select_target():
									 * 1 for touch spells, 99 for ranged spells */
									weapon_id = 1;

									if (spell_description->range > 0) {
										weapon_id = 99;
									}

									call_mouse();

									target_object_id = FIG_cb_select_target(&target_x, &target_y, weapon_id);

									call_mouse_bg();

									/* REMARK: unlike the attack and item branches, object ids >= 50 are not rejected here.
									 * FIG_cb_select_target() can return a decoration object (tree, barrel, stone), which is
									 * then accepted as spell target and later treated as an enemy by FIG_do_hero_action()
									 * (index outside g_enemy_sheets). Original-Bug? */
									if (target_object_id != -99) {

#if FIX_0011
										/* Fix 11: Deko-Objekte (Id >= 50, nicht begehbar) wie im Angriffszweig abweisen */
										if ((target_object_id < 0) || (target_object_id >= 50)) {
#else
										if (target_object_id < 0) {
#endif
											GUI_output(get_tx(28)); /* "UNGÜLTIGES ZIEL!" */

										} else if ((target_object_id == 0) && (spell_description->target_type != 4))
										{
											GUI_output(get_tx(4)); /* "DIESER SPRUCH KANN NICHT AUF LEERE FELDER GESPROCHEN WERDEN." */

										} else if ((target_object_id < 10) &&
											(spell_description->target_type != 2) &&
											(spell_description->target_type != 3))
										{
											GUI_output(get_tx(5)); /* "AUF HELDEN IST DIESER SPRUCH NICHT ANWENDBAR." */

										} else if ((target_object_id >= 10) &&	(target_object_id < 50) &&
											(spell_description->target_type != 1) &&
											(spell_description->target_type != 3))
										{
											GUI_output(get_tx(6)); /* "AUF MONSTER IST DIESER SPRUCH NICHT ANWENDBAR." */

#if FIX_0449
										} else if ((target_object_id == hero_pos + 1) && fix_kein_selbstziel(hero->spell_id)) {
											/* Fix 449: Zauber, die nicht auf sich selbst wirken: Meldung und neue Wahl */
											fix_selbstziel_meldung(hero);
#endif
#if FIX_0446
										} else if ((hero->spell_id != SP_SKELETTARIUS_KRYPTADUFT) &&
											(((target_object_id < 10) && get_hero(target_object_id - 1)->flags.dead) ||
											((target_object_id >= 10) && (target_object_id < 30) && g_enemy_sheets[target_object_id - 10].flags.dead) ||
											((target_object_id >= 30) && (target_object_id < 50) && g_enemy_sheets[target_object_id - 30].flags.dead)))
										{
											/* Fix 446: Zauber auf einen Toten wie beim Angriff abweisen, statt die Runde zu
											 * verbrauchen (ausser Skelettarius, der genau dafuer da ist). Gemeldet von Andrean. */
											GUI_output(get_tx(29)); /* "HIER BRAUCHST DU KEINE KRAFT MEHR ZU VERSCHWENDEN" */
#endif
										} else {
											hero->action_id = FIG_ACTION_SPELL;
											hero->target_object_id = target_object_id;
											done = 1;
										}
									}
								} else {
									hero->action_id = FIG_ACTION_SPELL;
									hero->target_object_id = 0;
									done = 1;
								}
							}
						}

						if ((hero->action_id == FIG_ACTION_SPELL) &&
							(get_spell_cost(hero->spell_id, 1) > hero->ae))
						{
							/* not enough AE */
							GUI_output(get_ttx(337)); /* "DAZU FEHLT LEIDER DIE ASTRALENERGIE!" */
							hero->action_id = FIG_ACTION_MOVE;
							done = 0;
						}
					} else {
						/* no BP left */
						sprintf(g_dtp2, get_tx(17), hero->alias); /* "%s HAT LEIDER NICHT MEHR SO VIELE BEWEGUNGSPUNKTE IN DIESER RUNDE." */
						GUI_output(g_dtp2);
					}
				}
			} else if (selected == FIG_ACTION_USE_ITEM) {
				/* USE ITEM / GGST. BENUTZEN */

					if (hero->fight_bp_left >= 3) {

						if (is_in_int_array(hero->inventory[HERO_INVENTORY_SLOT_LEFT_HAND].item_id, g_attack_items))
						{
							target_x = x;
							target_y = y;
							call_mouse();

							target_object_id = FIG_cb_select_target(&target_x, &target_y, 99);

							call_mouse_bg();
							hero->target_object_id = target_object_id;
						} else {
							hero->target_object_id = 0;
						}

						if ((hero->target_object_id < 0) || hero->target_object_id >= 50) {
							hero->target_object_id = 0;
							GUI_output(get_tx(28)); /* "UNGÜLTIGES ZIEL!" */
						} else {
							/* set BP to 0 */
							hero->fight_bp_left = 0;

							hero->action_id = FIG_ACTION_USE_ITEM;
							done = 1;
						}
					} else {
						/* no BP left */
						sprintf(g_dtp2,	get_tx(17), hero->alias); /* "%s HAT LEIDER NICHT MEHR SO VIELE BEWEGUNGSPUNKTE IN DIESER RUNDE." */
						GUI_output(g_dtp2);
					}
			} else if (selected == FIG_ACTION_CHANGE_ITEM) {
				/* EXCHANGE ITEM / GGST. WECHSELN */
					if (hero->fight_bp_left >= 2) {

						radio_i = 0;

						for (i = HERO_INVENTORY_SLOT_KNAPSACK_1; i < NR_HERO_INVENTORY_SLOTS; i++) {

							weapon_id = hero->inventory[i].item_id;

							if (weapon_id != 0) {

								inventary_slot_knapsack[radio_i] = i;

								g_radio_name_list[radio_i] = (g_dtp2 + 30 * radio_i);

								strcpy(g_radio_name_list[radio_i], GUI_name_base_form(g_itemsname[weapon_id]));

								radio_i++;
							}
						}

						if (radio_i == 0) {
							sprintf(g_dtp2,	get_ttx(750), hero->alias); /* "%s HAT ÜBERHAUPT NICHTS IM GEPÄCK!" */
							GUI_output(g_dtp2);
						} else {
							if (hero->inventory[HERO_INVENTORY_SLOT_LEFT_HAND].item_id == ITEM_ID_NONE) {
								sprintf(g_text_output_buf, get_tx(60), hero->alias); /* "WELCHEN GEGENSTAND SOLL %s NEHMEN?" */
							} else {
								sprintf(g_text_output_buf, get_tx(31), hero->alias, /* "DURCH WELCHEN GEGENSTAND SOLL %s %s ERSETZEN?" */
									GUI_name_inflect_with_article(
										INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_4TH_CASE,
										hero->inventory[HERO_INVENTORY_SLOT_LEFT_HAND].item_id,
										INFLECT_NAME_TYPE_ITEM
									)
								);
							}

							call_mouse();
							tw_bak = g_textbox_width;
							g_textbox_width = 6;

							selected = GUI_radio(g_text_output_buf, radio_i,
									g_radio_name_list[0], g_radio_name_list[1],
									g_radio_name_list[2], g_radio_name_list[3],
									g_radio_name_list[4], g_radio_name_list[5],
									g_radio_name_list[6], g_radio_name_list[7],
									g_radio_name_list[8], g_radio_name_list[9],
									g_radio_name_list[10], g_radio_name_list[11],
									g_radio_name_list[12], g_radio_name_list[13],
									g_radio_name_list[14], g_radio_name_list[15]);

							g_textbox_width = tw_bak;

							call_mouse_bg();

							if (selected != -1) {

								/* subtract 2 BP */
								hero->fight_bp_left -= 2;
								move_item(HERO_INVENTORY_SLOT_LEFT_HAND, inventary_slot_knapsack[selected -1], hero);
							}
						}
					} else {
						/* no BP left */
						sprintf(g_dtp2,	get_tx(17), hero->alias); /* "%s HAT LEIDER NICHT MEHR SO VIELE BEWEGUNGSPUNKTE IN DIESER RUNDE." */
						GUI_output(g_dtp2);
					}

			} else if (selected == FIG_ACTION_CHANGE_WEAPON) {
				/* CHANGE WEAPON / WAFFE WECHSELN */
					if (hero->fight_bp_left >= 2) {

						radio_i = 0;

						for (i = HERO_INVENTORY_SLOT_KNAPSACK_1; i < NR_HERO_INVENTORY_SLOTS; i++) {

							weapon_id = hero->inventory[i].item_id;

							if (g_itemsdat[weapon_id].flags.weapon) {

								inventary_slot_knapsack[radio_i] = i;

								g_radio_name_list[radio_i] = (g_dtp2 + 40 * radio_i);

								sprintf(g_radio_name_list[radio_i],
									g_space_separated_strings, /* "%s %s" */
									GUI_name_base_form(g_itemsname[weapon_id]),
									hero->inventory[i].flags.broken ? get_ttx(478) : g_empty_string3); /* "@(ZERBROCHEN)" */

								radio_i++;
							}
						}

						if (radio_i == 0) {
							sprintf(g_dtp2,	get_tx(1), hero->alias); /* "%s HAT LEIDER KEINE WAFFEN IM GEPÄCK!" */
							GUI_output(g_dtp2);
						} else {
							sprintf(g_text_output_buf, get_tx(2), hero->alias, /* "DURCH WELCHE WAFFE SOLL %s %s ERSETZEN?" */
								GUI_name_inflect_with_article(
									INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_4TH_CASE,
									hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id,
									INFLECT_NAME_TYPE_ITEM
								)
							);

							call_mouse();
							tw_bak = g_textbox_width;
							g_textbox_width = 6;

							selected = GUI_radio(g_text_output_buf, radio_i,
									g_radio_name_list[0], g_radio_name_list[1],
									g_radio_name_list[2], g_radio_name_list[3],
									g_radio_name_list[4], g_radio_name_list[5],
									g_radio_name_list[6], g_radio_name_list[7],
									g_radio_name_list[8], g_radio_name_list[9],
									g_radio_name_list[10], g_radio_name_list[11],
									g_radio_name_list[12], g_radio_name_list[13],
									g_radio_name_list[14], g_radio_name_list[15]);

							g_textbox_width = tw_bak;

							call_mouse_bg();

							if (selected != -1) {

								/* subtract 2 BP */
								hero->fight_bp_left -= 2;

								weapon_gfx_id_1 = FIG_weapon_gfx_id_ranged(hero);

								move_item(HERO_INVENTORY_SLOT_RIGHT_HAND, inventary_slot_knapsack[selected - 1], hero);

								weapon_gfx_id_ranged_2 = FIG_weapon_gfx_id_ranged(hero);

								if (weapon_gfx_id_1 != weapon_gfx_id_ranged_2) {

									p_fighter = FIG_get_fighter(hero->fighter_id);

									if (weapon_gfx_id_ranged_2 != WEAPON_GFX_ID_NONE) {
										p_fighter->nvf_no = g_nvftab_figures_rangeweapon[hero->actor_sprite_id - 1][weapon_gfx_id_ranged_2][hero->viewdir];
									} else {
										p_fighter->nvf_no = hero->viewdir;
									}

									p_fighter->reload = -1;

									draw_fight_screen_pal(0);
								}
							}
						}
					} else {
						/* no BP left */
						sprintf(g_dtp2, get_tx(17), hero->alias); /* "%s HAT LEIDER NICHT MEHR SO VIELE BEWEGUNGSPUNKTE IN DIESER RUNDE." */
						GUI_output(g_dtp2);
					}
			} else if (selected == FIG_ACTION_CHECK_VALUES) {
				/* CHECK VALUES / WERTE PRUEFEN */

				weapon_gfx_id_1 = FIG_weapon_gfx_id_melee(hero);

				if (weapon_gfx_id_1 == WEAPON_GFX_ID_NONE) {

					weapon_gfx_id_1 = FIG_weapon_gfx_id_ranged(hero);

					if (weapon_gfx_id_1 == WEAPON_GFX_ID_NONE) {

						/* calculate AT and PA values for "BARE HANDS" */
						at = hero->at_talent_bonus[0] - hero->rs_be / 2;
						if (hero->rs_be & 1) {
							at--;
						}

						pa = hero->pa_talent_bonus[0] - hero->rs_be / 2;

						/* set damage bounds: 1W6 */
						damage_lo = 1;
						damage_hi = 6;

					} else {

						/* calculate AT and PA values for range weapons */
						at = hero->at_talent_bonus[hero->weapon_type] - hero->rs_be / 2 + hero->weapon_at_mod;

						if (hero->rs_be & 1) {
							at--;
						}
						pa = hero->pa_talent_bonus[hero->weapon_type] - hero->rs_be / 2 + hero->weapon_pa_mod;


						p_itemsdat = &g_itemsdat[hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id];
						weapon = &g_weapon_stats_table[p_itemsdat->item_type_stats_id];

						calc_damage_range(weapon->damage_d6, 6, weapon->damage_const, &damage_lo, &damage_hi);

					}
				} else {
					/* calculate AT and PA values for melee weapons */
					at = hero->at_talent_bonus[hero->weapon_type] - hero->rs_be / 2 + hero->weapon_at_mod;

					if (hero->rs_be & 1) {
						at--;
					}
					pa = hero->pa_talent_bonus[hero->weapon_type] - hero->rs_be / 2 + hero->weapon_pa_mod;


					p_itemsdat = &g_itemsdat[hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id];
					weapon = &g_weapon_stats_table[p_itemsdat->item_type_stats_id];

					calc_damage_range(weapon->damage_d6, 6, weapon->damage_const, &damage_lo, &damage_hi);

					/* "THE SWORD GRIMRING" gets a damage bonus + 5 in the final fight */
					SKRIPT_STATT(damage_lo += g_abenteuer.kampf_waffenbonus(hero); damage_hi += g_abenteuer.kampf_waffenbonus(hero))
					if ((hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id == ITEM_ID_DAS_SCHWERT_GRIMRING) && (g_current_fight_id == FIGHT_ID_F144)) {
						damage_lo += 5;
						damage_hi += 5;
					}

					/* weapon_id is reused here: KK above the KK threshold of the weapon = damage bonus */
					weapon_id = hero->attrib[ATTRIB_KK].current + hero->attrib[ATTRIB_KK].mod - weapon->damage_kk_bonus;

					if (weapon_id > 0) {
						damage_lo += weapon_id;
						damage_hi += weapon_id;
					}
				}

				if (at < 0) {
					at = 0;
				}

				if (pa < 0) {
					pa = 0;
				}

				sprintf(g_dtp2,	get_tx(0), hero->alias, /* "%s@%s DER %d.STUFE@@AT: %d PA: %d RS: %d@%s TP %d-%d@@LE: %d/%d AE:..." */
					/* typus */
					get_ttx((hero->sex != 0 ? 0x251 : 9) + hero->typus), /* TEXT.LTX 10..21 / 594..605: Heldentyp (m/w) */
					/* level */
					hero->level,
					/* AT and PA value */
					at, pa,
					/* RS */
					hero->rs_bonus,
					/* weapon name */
					GUI_name_base_form(g_itemsname[hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id]),
					/* damage bounds */
					damage_lo, damage_hi,
					/* LE */
					hero->le, hero->le_max,
					/* AE */
					hero->ae, hero->ae_max,
					/* poison */
					hero_is_poisoned(hero) ? get_tx(36) : (char*)g_empty_string4, /* "@@VERGIFTET" */
					/* renegade */
					hero->flags.renegade == 1 ? get_tx(38) : (char*)g_empty_string5); /* "@VERZAUBERT" */

				GUI_output(g_dtp2);

			} else if (selected == FIG_ACTION_WAIT) {
				/* WAIT / ABWARTEN */

				done = 1;
				hero->action_id = FIG_ACTION_WAIT;
				/* set BP to 0 */
				hero->fight_bp_left = 0;
				/* set target id to 0 */
				hero->target_object_id = 0;

			} else if (selected == FIG_ACTION_COMPUTER_FIGHT) {
				/* COMPUTER FIGHT / COMPUTERKAMPF */

				if (SKRIPT_WERT(!(g_abenteuer.kampf_merkmale(g_current_fight_id) & KAMPF_ZWEIKAMPF)) g_current_fight_id != FIGHT_ID_F144) {

					call_mouse();

					/* use magic in autofight */
					g_autofight_magic = GUI_bool(get_tx(53)); /* "SOLL IN DIESEM KAMPF MAGIE ANGEWENDET WERDEN?" */

					call_mouse_bg();

					g_autofight = 1;
				}

			} else if (selected == FIG_ACTION_DROP_ITEM) {

				/* DROP ITEM / GGST. WEGWERFEN */
				if (hero->fight_bp_left >= 1) {

					radio_i = 0;

					for (i = HERO_INVENTORY_SLOT_KNAPSACK_1; i < NR_HERO_INVENTORY_SLOTS; i++) {

						weapon_id = hero->inventory[i].item_id;

						if (weapon_id != 0) {

							inventary_slot_knapsack[radio_i] = i;

							g_radio_name_list[radio_i] = (g_dtp2 + 30 * radio_i);

							strcpy(g_radio_name_list[radio_i], GUI_name_base_form(g_itemsname[weapon_id]));

							radio_i++;
						}
					}

					if (radio_i == 0) {
						sprintf(g_dtp2,	get_ttx(750), hero->alias); /* "%s HAT ÜBERHAUPT NICHTS IM GEPÄCK!" */
						GUI_output(g_dtp2);
					} else {
						sprintf(g_text_output_buf, get_tx(47), hero->alias); /* "WELCHEN GEGENSTAND WEGWERFEN?" */

						call_mouse();
						tw_bak = g_textbox_width;
						g_textbox_width = 6;

						selected = GUI_radio(g_text_output_buf, radio_i,
								g_radio_name_list[0], g_radio_name_list[1],
								g_radio_name_list[2], g_radio_name_list[3],
								g_radio_name_list[4], g_radio_name_list[5],
								g_radio_name_list[6], g_radio_name_list[7],
								g_radio_name_list[8], g_radio_name_list[9],
								g_radio_name_list[10], g_radio_name_list[11],
								g_radio_name_list[12], g_radio_name_list[13],
								g_radio_name_list[14], g_radio_name_list[15]);

						g_textbox_width = tw_bak;

						call_mouse_bg();

						if (selected != -1) {

							drop_item(hero, inventary_slot_knapsack[selected -1], -1);

							/* subtract 1 BP */
							hero->fight_bp_left--;
						}
					}
				} else {
					/* no BP left */
					sprintf(g_dtp2, get_tx(17), hero->alias); /* "%s HAT LEIDER NICHT MEHR SO VIELE BEWEGUNGSPUNKTE IN DIESER RUNDE." */
					GUI_output(g_dtp2);
				}

			} else if (selected == FIG_ACTION_QUIT_AND_LOAD) {
				/* QUIT AND RELOAD / VERLASSEN / LADEN */

				call_mouse();

				if (GUI_bool(get_tx(52))) { /* "WIRKLICH VERLASSEN UND NEU LADEN?" */
					done = 1;
					g_in_fight = 0;
					g_game_state = GAME_STATE_FIGQUIT;
				}

				call_mouse_bg();

			} else if (selected == FIG_ACTION_REPEAT_OPTION) {
				/* REPEAT OPTIONS / ALTE OPTION */

				done = 1;

				/* check last action and target_object_id */
				if (((hero->action_id == FIG_ACTION_SPELL) || (hero->action_id == FIG_ACTION_MELEE_ATTACK) ||
					(hero->action_id == FIG_ACTION_RANGE_ATTACK)) && (hero->target_object_id > 0))
				{

					/* TODO: check fighter_id upper bound */
					//if (((hero->target_object_id >= 10) && g_enemy_sheets[hero->target_object_id - 10].flags.dead) || /* check 'dead' flag */
					if (((hero->target_object_id >= 10) && g_enemy_sheets[hero->target_object_id - 10].flags.dead) || /* check 'dead' flag */
						((hero->target_object_id < 10) && get_hero(hero->target_object_id - 1)->flags.dead))
					{

						GUI_output(get_tx(29)); /* "HIER BRAUCHST DU KEINE KRAFT MEHR ZU VERSCHWENDEN" */
						hero->action_id = FIG_ACTION_WAIT;
						hero->target_object_id = 0;
						done = 0;

					/* TODO: check fighter_id upper bound */
					} else if (((hero->target_object_id >= 10) && g_enemy_sheets[hero->target_object_id - 10].flags.scared) || /* check 'scared' flag */
						((hero->target_object_id < 10) && get_hero(hero->target_object_id - 1)->flags.scared))
					{

						/* GUI_output(get_tx(29)); */
						hero->action_id = FIG_ACTION_WAIT;
						hero->target_object_id = 0;
						done = 0;

					} else if (((hero->action_id == FIG_ACTION_SPELL) || (hero->action_id == FIG_ACTION_RANGE_ATTACK)) && !check_hero_range_attack(hero, hero_pos))
					{
						/* GUI_output(get_tx(29)); */
						hero->action_id = FIG_ACTION_WAIT;
						hero->target_object_id = 0;
						done = 0;
					}
#if FIX_0445
					/* Fix 445: "Alte Optionen" mit Fernwaffe ohne Munition: Meldung und neu waehlen, statt die Runde
					 * zu verlieren (wie bei der normalen Zielwahl; gemeldet von Andrean, Crystals-Forum) */
					else if ((hero->action_id == FIG_ACTION_RANGE_ATTACK) && !range_attack_check_ammo(hero, 1))
					{
						hero->action_id = FIG_ACTION_WAIT;
						hero->target_object_id = 0;
						done = 0;
					}
#endif
#if FIX_0322
					/* Fix 322: alte Nahkampfoption nur, wenn das Ziel (Kopf oder Schwanz) noch direkt daneben steht */
					else if ((hero->action_id == FIG_ACTION_MELEE_ATTACK) &&
						!(FIG_search_obj_on_cb(hero->target_object_id, &target_x, &target_y) &&
							(manhattan_distance(x, y, target_x, target_y) < 2)) &&
						!((hero->target_object_id >= 10) && (hero->target_object_id < 30) &&
							FIG_search_obj_on_cb(hero->target_object_id + 20, &target_x, &target_y) &&
							(manhattan_distance(x, y, target_x, target_y) < 2)))
					{
						hero->action_id = FIG_ACTION_WAIT;
						hero->target_object_id = 0;
						done = 0;
					}
#endif
				}
#if FIX_0448
				/* Fix 448: "Alte Optionen" liess die BP stehen. Angriff, Sichern, Gegenstand benutzen und Abwarten
				 * setzen sie im Menue auf 0; wiederholt ueber "Alte Optionen" blieben sie voll, darum oeffnete die
				 * zweite Aktion durch Axxeleratus ein Menue mit allen BP statt den Angriff zu wiederholen.
				 * Jetzt wie die gewaehlte Aktion (Zaubern laesst die BP auch im Menue stehen). Gemeldet von Andrean. */
				if (done && ((hero->action_id == FIG_ACTION_MELEE_ATTACK) || (hero->action_id == FIG_ACTION_RANGE_ATTACK) ||
					(hero->action_id == FIG_ACTION_GUARD) || (hero->action_id == FIG_ACTION_USE_ITEM) ||
					(hero->action_id == FIG_ACTION_WAIT)))
				{
					hero->fight_bp_left = 0;
				}
#endif
			}
		}
	}

	/* final fight vs. Orkchampion */
	if ((SKRIPT_WERT(g_abenteuer.kampf_merkmale(g_current_fight_id) & KAMPF_ZWEIKAMPF) g_current_fight_id == FIGHT_ID_F144) &&
		(get_hero_pos(gs_main_acting_hero) != hero_pos) &&
		((hero->action_id == FIG_ACTION_MELEE_ATTACK) ||
			(hero->action_id == FIG_ACTION_RANGE_ATTACK) ||
			(hero->action_id == FIG_ACTION_SPELL) ||
			(hero->action_id == FIG_ACTION_USE_ITEM)))
	{

		for (i = 0; i < 20; i++) {
			g_enemy_sheets[i].flags.tied = 0;
		}

		g_finalfight_tumult = 1;
	}
}
