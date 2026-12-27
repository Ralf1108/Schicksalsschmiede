/*
 * seg032 - Kampf: Ablauf eines Kampfes (do_fight, Kampfrunden)
 *
 * Inhalt:    do_fight() bereitet einen Kampf vor (Eintrag aus FIGHT.LST, Szenario,
 *            MONSTER.DAT, FIGHTTXT.LTX, Grafiken), laesst die Kampfrunden laufen und wertet
 *            danach aus: geworfene Waffen und Beute an die Gruppe, AP, bei Flucht im
 *            Dungeon Aufteilen der Gruppe auf die Fluchtfelder. FIG_do_round() verteilt BP
 *            und Aktionsphasen und wechselt zwischen Helden- und Gegnerzug, der Akteur wird
 *            jeweils zufaellig gewaehlt. FIG_fight_continues() und Helfer pruefen, ob noch
 *            gekaempft wird.
 * Aufrufer:  do_fight() aus Stadt-, Dungeon- und Reiseereignissen (seg030, seg051, seg052,
 *            seg066-seg089, seg109-seg117); FIG_set_cb_object() und draw_fight_screen_pal()
 *            aus fast allen Kampfmodulen (seg005, seg033-seg045).
 * Daten:     g_fig_dropped_weapons[30] (geworfene Waffen, nach dem Sieg zurueck an die
 *            Gruppe), g_max_enemies (vom Aufrufer gesetzte Obergrenze der Gegnerzahl),
 *            g_current_fight_id, g_autofight.
 * Besonders: do_fight(): die Abfrage "g_max_enemies != 0" nach dem Sieg ist nie wahr, weil
 *            der Wert vorher auf 0 gesetzt wird. Mit dem verfluchten Geld aus Hyggeliks
 *            Ruine liefert do_fight() ohne Kampf 0 (= gewonnen). Kampf DFIN28 endet nach 10
 *            Runden. FIG_do_round(): toter Zweig im Heldenzug, moegliche Endlosschleife,
 *            wenn kein Held mehr Aktionsphasen hat (siehe Kommentar dort).
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Yo seg032.c
 */
#include <stdlib.h>
#include <string.h>

#if !defined(__BORLANDC__)
#include <unistd.h>
#endif

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg004.h"
#include "seg005.h"
#include "seg006.h"
#include "seg007.h"
#include "seg008.h"
#include "seg026.h"
#include "seg027.h"
#include "seg028.h"
#include "seg032.h"
#include "seg033.h"
#include "seg034.h"
#include "seg035.h"
#include "seg037.h"
#include "seg038.h"
#include "seg039.h"
#include "seg040.h"
#include "seg042.h"
#include "seg043.h"
#include "seg049.h"
#include "seg097.h"
#include "seg105.h"
#include "seg113.h"
#include "seg120.h"
#if FIX_0379
#include "seg041.h"
#endif

signed int g_fig_dropped_counter = 0;	// ds:0x5f12
static signed int g_fig_all_heroes_withdrawn = 0; // ds:0x5f14
signed int g_max_enemies = 0; // ds:0x5f16, an upper bound for the number of enemies
static const char g_str_error_on_obj_malloc[23] = "ERROR ON OBJECT MALLOC"; // ds:0x5f18

signed int g_current_fight_id;		// ds:0xe316
signed int g_autofight;			// ds:0xe318
signed int g_fig_dropped_weapons[30];	// ds:0xe31a

/**
 * \brief   sets an object to a chessboard position
 *
 * \param   y           the Y-Coordinate on the chessboard
 * \param   x           the X-Coordinate on the chessboard
 * \param   object_id   id of the object
 *			0=free, 1-7=heroes, 10-29=enemies,
 *			30-49=tails of double-size enemies,
 *			>50walls, trees, etc
 *			-3 = flee
 *
 *	This function is called multiple times when an entrant in a fight
 *	is moving. The initial placements of static objects are also done
 *	with this function.
 */
/* The functions in this file need object to be int16_t.
 * All other callers use int16_t from the header.
 */
void FIG_set_cb_object(const signed int y, const signed int x, const signed int object_id)
{
	dsa_trace_enter(321, "seg032:FIG_set_cb_object");
	/* check that the object is in the borders */
	if (!((y >= 0) && (y <= 24) && (x >= 0) && (x <= 24)))
	{
	} else {
		*(y * 25 + g_chessboard + x) = ((signed char)object_id);
	}
}

/**
 * \brief   draws the fight screen, before that sets the fight palettes if a new
 *          background has been loaded (g_pp20_index != -1)
 *
 * \param   mode        passed on to draw_fight_screen()
 */
void draw_fight_screen_pal(const signed int mode)
{
	dsa_trace_enter(322, "seg032:draw_fight_screen_pal");
	FIG_draw_pic();

	/* check for palette update */
	if (g_pp20_index != -1) {

		call_mouse_bg();

		/* clear framebuffer */
		/* TODO: add update */
		memset((void*)g_vga_memstart, 0, 320 * 200);

		/* set palettes */
		set_palette((uint8_t*)g_palette_fight1, 0x00, 0x20);
		set_palette((uint8_t*)g_palette_fight2, 0x80, 0x14);
		set_palette(g_buffer8_ptr + 0xfa02, 0x60, 0x20);

		g_pp20_index = -1;

		call_mouse();
	}

	draw_fight_screen(mode);
}

/**
 * \brief   chooses the next hero on turn
 *
 *          This is simply done randomly.
 */
signed int FIG_choose_next_hero(void)
{
	dsa_trace_enter(323, "seg032:FIG_choose_next_hero");
#if !defined(__BORLANDC__)
	signed int loop_cnt = 0;
	signed int tries[7] = {0, 0, 0, 0, 0, 0, 0};
#endif

	signed int retval;

	do {
		retval = random_schick(7) - 1;

#if !defined(__BORLANDC__)
		tries[retval]++;

		if (++loop_cnt > 200) {
			D1_ERR("Possible infinite loop in %s()\n", __func__);
			D1_ERR("I'll try to get a possible hero\n");

			retval = -1;

			/*
			 * print random statistic
			 */
			for (int i = 0; i < 7; i++)
				D1_ERR("tries[%d] = %d\n", i, tries[i]);

			/*
			 * search by hand for a hero and dump the
			 * interesting bits
			 */
			struct struct_hero *hero = get_hero(0);
			for (int i = 0; i < 7; i++, hero++) {

				D1_ERR("Hero %d typus = %x group=%x current_group=%x actions=%x\n",
					i, hero->typus,	hero->group_id, gs_active_group_id, hero->actions);

				if (hero->typus && (hero->group_id == gs_active_group_id) && hero->actions) {

					retval = i;
				}
			}

			/* exit if we didn't find a hero */
			if (retval == -1) {
				D1_ERR("Sorry, this is an infinite loop.\n");
				D1_ERR("I'll exit\n");
				exit(1);
			}

			return retval;
		}
#endif


	/* search for a hero who has a class, is in the current group and
		has action phases left in this round (hero->actions != 0) */
	} while ((get_hero(retval)->typus == HERO_TYPE_NONE) ||
			(get_hero(retval)->group_id != gs_active_group_id) ||
			(get_hero(retval)->actions == 0));

	return retval;
}

/**
 * \brief   chooses the next enemy on turn
 *
 *          This is simply done randomly.
 *
 *	Orig_BUG: I had this loop running infinitely.
 *	REMARK: the loop only ends if some enemy with monster_id != 0 has attacks_left > 0.
 *	FIG_do_round() relies on its counter nr_enemy_action_phases_left_in_round being
 *	equal to the sum of all attacks_left.
 */
signed int FIG_choose_next_enemy(void)
{
	dsa_trace_enter(324, "seg032:FIG_choose_next_enemy");
	signed int retval;

#if !defined(__BORLANDC__)
	struct enemy_sheet *enemy;
	signed int i;
	signed int loop_cnt = 0;
	signed int tries[20] = {	0, 0, 0, 0, 0,
				0, 0, 0, 0, 0,
				0, 0, 0, 0, 0,
				0, 0, 0, 0, 0};
#endif

	do {

		retval = random_schick(g_nr_of_enemies) - 1;

#if !defined(__BORLANDC__)
		tries[retval]++;

		if (++loop_cnt > 200) {
			D1_ERR("Possible infinite loop in %s()\n", __func__);
			D1_ERR("I'll try to get a possible enemy\n");

			retval = -1;

			/*
			 * print random statistic
			 */
			for (i = 0; i < 20; i++)
				D1_ERR("tries[%d] = %d\n", i, tries[i]);

			/* search by hand for an enemy and dump	the interesting bits */
			enemy = &g_enemy_sheets[0];
			for (i = 0; i < g_nr_of_enemies; i++, enemy++) {

				D1_ERR("Enemy %02d %x %x\n", i, enemy->monster_id, enemy->attacks_left);

				if (enemy->monster_id && enemy->attacks_left)
						retval = i;
			}

			/* exit if we didn't find an enemy */
			if (retval == -1) {
				D1_ERR("Sorry, this is an infinite loop.\n");
				D1_ERR("I'll exit\n");
				exit(1);
			}

			return retval;
		}
		enemy = &g_enemy_sheets[retval];
#endif

	} while (g_enemy_sheets[retval].monster_id == MONSTER_ID_NONE || g_enemy_sheets[retval].attacks_left == 0);

	return retval;
}

/**
 * \brief   return the number of active enemies
 *
 *          counts enemies which are not dead, petrified, tied, mushroom or busy
 *          and which have already appeared (round_appear == 0).
 */
signed int FIG_count_active_enemies(void)
{
	dsa_trace_enter(325, "seg032:FIG_count_active_enemies");
	struct enemy_sheet *enemy;
	signed int i;
	signed int retval = 0;

	for (i = 0; i < 20; i++) {

		enemy = &g_enemy_sheets[i];

		if (enemy->monster_id && !enemy->flags.dead && !enemy->flags.petrified && !enemy->flags.tied &&
			!enemy->flags.mushroom && !enemy->flags.busy &&	!enemy->round_appear)
		{
			retval++;
		}
	}

	return retval;
}

/**
 * \brief   checks if an enemy is active
 *
 * \param   enemy       pointer to the enemy sheet
 * \return              1 if enemy can act or 0 if not.
 */
//static
signed int FIG_is_enemy_active(const struct enemy_sheet *enemy)
{
	dsa_trace_enter(326, "seg032:FIG_is_enemy_active");
	if (enemy->flags.asleep || enemy->flags.dead || enemy->flags.petrified || enemy->flags.dancing ||
		enemy->flags.mushroom ||enemy->flags.busy || enemy->flags.tame || (enemy->round_appear > 0))
	{
		return 0;
	}

	return 1;
}

/**
 * \brief   returns the first active hero
 *
 * \return the index of the first active hero.
 */
signed int FIG_get_first_active_hero(void)
{
	dsa_trace_enter(327, "seg032:FIG_get_first_active_hero");
	struct struct_hero *hero_i = get_hero(0);
	signed int i;

	for (i = 0; i <= 6; i++, hero_i++) {

		if ((hero_i->typus != HERO_TYPE_NONE) && (hero_i->group_id == gs_active_group_id) &&
			!hero_i->flags.dead && !hero_i->flags.petrified && !hero_i->flags.renegade &&
			!hero_i->flags.scared && !hero_i->flags.unconscious)
		{
			return i;
		}
	}

	return -1;
}

/**
 * \brief   1 if all (active) heroes in group escaped from the fight
 *
 * \return              1 if FIG_get_first_active_hero() returns -1
 *                      and at least one hero in the group is not dead and has
 *                      action_id == FIG_ACTION_FLEE (i.e. has fled).
 */
//static
signed int FIG_all_heroes_escaped(void)
{
	dsa_trace_enter(328, "seg032:FIG_all_heroes_escaped");
	struct struct_hero *hero_i;
	signed int i;

	if (FIG_get_first_active_hero() == -1) {

		hero_i = get_hero(0);

		for (i = 0; i <= 6; i++, hero_i++) {

			if ((hero_i->typus != HERO_TYPE_NONE) && (hero_i->group_id == gs_active_group_id) &&
				!hero_i->flags.dead && (hero_i->action_id == FIG_ACTION_FLEE))
			{
				return 1;
			}
		}

		return 0;

	} else {
		return 0;
	}
}

/**
 * \brief   checks if the fight goes on
 *
 * \return              0 if all heroes have fled (sets g_fig_all_heroes_withdrawn),
 *                      if no hero can fight any more (sets GAME_STATE_DEAD) or if no
 *                      active enemy is left; 1 otherwise.
 */
//static
signed int FIG_fight_continues(void)
{
	dsa_trace_enter(329, "seg032:FIG_fight_continues");
	if (FIG_all_heroes_escaped()) {

		g_fig_all_heroes_withdrawn = 1;

		return 0;
	}

	if (FIG_get_first_active_hero() == -1) {

		g_game_state = GAME_STATE_DEAD;

		return 0;
	}

	if (FIG_count_active_enemies() == 0) {

		return 0;
	}

	return 1;
}

#if FIX_0379
/* Fix 379: Ein Angriff setzt die BP auf 0. Die zweite Aktion durch Axxeleratus oeffnet deshalb kein Menue, sondern
 * wiederholt denselben Angriff auf dasselbe Ziel ohne jede Pruefung (Nahkampf auch gegen inzwischen weggelaufene
 * Gegner, Fernkampf durch blockierende Figuren hindurch). Jetzt nur, wenn das Ziel noch erreichbar ist - mit
 * denselben Pruefungen wie bei "Alte Optionen" (Fix 322) und dazu Munition und "zu nah". Sonst wartet der Held.
 * Ein neues Menue mit neuen BP waere eine Regelaenderung und gibt es nicht (gemeldet von Andrean, Crystals-Forum).
 * Seit 1.5n bleiben Aktion und Ziel dabei stehen, damit "Alte Optionen" danach wie im Original prueft. */
static signed int fix_zweitaktion_ok(struct struct_hero *hero, const signed int hero_pos, const signed int x, const signed int y)
{
	dsa_trace_enter(330, "seg032:fix_zweitaktion_ok");
	signed int tx;
	signed int ty;
	signed int id = hero->target_object_id;

	if ((hero->action_id != FIG_ACTION_MELEE_ATTACK) && (hero->action_id != FIG_ACTION_RANGE_ATTACK) &&
		(hero->action_id != FIG_ACTION_SPELL))
	{
		return 1;
	}
	if (id <= 0) {
		return 1;
	}
	if (id >= 30) {
		id -= 20;	/* Schwanz eines grossen Gegners: Kopf */
	}
	if (((id >= 10) && (id < 30) && g_enemy_sheets[id - 10].flags.dead) ||
		((id < 10) && get_hero(id - 1)->flags.dead))
	{
		return 0;
	}
	if (hero->action_id == FIG_ACTION_MELEE_ATTACK) {
		if (FIG_search_obj_on_cb(id, &tx, &ty) && (manhattan_distance(x, y, tx, ty) < 2)) {
			return 1;
		}
		if ((id >= 10) && (id < 30) && FIG_search_obj_on_cb(id + 20, &tx, &ty) &&
			(manhattan_distance(x, y, tx, ty) < 2))
		{
			return 1;
		}
		return 0;
	}
	if (!check_hero_range_attack(hero, hero_pos)) {
		return 0;
	}
	if (hero->action_id == FIG_ACTION_RANGE_ATTACK) {
		if (FIG_search_obj_on_cb(id, &tx, &ty) && (manhattan_distance(x, y, tx, ty) < 2)) {
			return 0;	/* zu nah fuer einen Fernkampf */
		}
		if (!range_attack_check_ammo(hero, 1)) {
			return 0;
		}
	}
	return 1;
}
#endif

void FIG_do_round(void)
{
	dsa_trace_enter(331, "seg032:FIG_do_round");
	signed int i;
	signed int nr_hero_act_phases_left_in_round; /* total number over all heroes */
	signed int nr_enemy_action_phases_left_in_round; /* total number over all enemies */
	signed int actor_id; /* dual use: hero_id, enemy_id */
	signed int x_coord;
	signed int y_coord;
	signed int nr_action_phases_left_in_turn; /* number of action phases left in the turn of an actor */
	signed char is_enemies_turn; /* 0: heroes' turn; 1: enemies' turn (former comment had it the wrong way round) */
	struct struct_hero *hero;
	struct enemy_sheet *enemy;
	signed int x;
	signed int y;
	struct struct_fighter *p_fighter;
#if FIX_0379
	signed int fix_ohne_menue;
#endif

	/* A round is the phase of a fight where all heroes and enemies get their number of BP (Bewegungspunkte; depending on load, enemy type etc.) and use them to perform a series of actions.
	 * Actions are performed in action phases, An action phase consists of one or more actions by the active actor, where the actions 'melee attack', 'ranged attack',
	 * 'cast spell', 'use item', 'guard' (and others?) terminate the phase and 'move', 'change weapon', 'change item' etc. do not.
	 * The total number of action phases per round of an actor is usually 1, but can be 2 for certain types of enmies or with active Axxeleratus or Boeser Blick spells.
	 *
	 * A round is divided into turns, which alternate between heroes' and enemies' turns.
	 * In a turn, a number of action phases is performed by actors on the active side.
	 * This number of action phases depends on the relation between the number of remaining action phases of the heroes and the enemies.
	 * Phase by phase the actor on the active side is picked randomly among the actors which have action phases left. */

	if (!FIG_fight_continues()) {

		/* this fight is over */
		g_in_fight = 0;
	}

#if !defined(__BORLANDC__)
	D1_INFO("Kampfrunde %d beginnt\n", g_fight_round);
#endif

	nr_hero_act_phases_left_in_round = 0;

	/* initialize heroes' #action phases and BP */
	for (i = 0; i <= 6; (g_fig_hero_parry_action_used[i] = 0), i++) {

		hero = get_hero(i);

		if ((hero->typus != HERO_TYPE_NONE) && (hero->group_id == gs_active_group_id) && (hero->action_id != FIG_ACTION_FLEE))
		{
			/* set #action phases to 1 */
			hero->actions = 1;

			/* give this hero 8 BP */
			hero->fight_bp_left = 8;

			if (hero->attrib[ATTRIB_KK].current * 50 <= hero->load) {

				/* load at least 50% of carrying capacity: give BP malus -1 */
				hero->fight_bp_left--;
			}

			if (hero->attrib[ATTRIB_KK].current * 75 <= hero->load) {

				/* load at least 75% of carrying capacity: give additional BP malus -2 */
				hero->fight_bp_left -= 2;
			}

			if (hero->attrib[ATTRIB_KK].current * 100 <= hero->load) {

				/* load at least 100% of carrying capacity: give additional give BP malus -2 */
				hero->fight_bp_left -= 2;
			}

			hero->escape_position = 0;

			nr_hero_act_phases_left_in_round++;

			if (hero->axxeleratus) {

				/* Axxeleratus => BP + 4 ... */
				hero->fight_bp_left += 4;

				/* ... and one extra action phase */
				hero->actions++;

				nr_hero_act_phases_left_in_round++;
			}

			if (hero->attrib[ATTRIB_KK].current * 110 <= hero->load) {

				/* load at least 110% of carrying capacity: set BP to 1 */
				hero->fight_bp_left = 1;
			}
		}
	}

	nr_enemy_action_phases_left_in_round = 0;

	for (i = 0; i < g_nr_of_enemies; i++) {

		/* set #phases */
		g_enemy_sheets[i].attacks_left = g_enemy_sheets[i].attacks;

		nr_enemy_action_phases_left_in_round += g_enemy_sheets[i].attacks;

		/* set BP */
		g_enemy_sheets[i].bp = g_enemy_sheets[i].bp_orig;

		g_fig_enemy_parry_action_used[i + 10] = 0;
	}

	nr_action_phases_left_in_turn = 0;

	/* the variable is set up 'the wrong way round',
	 * as it will be flipped in the first run */
	is_enemies_turn = (g_fig_initiative == 2 ? 1 : (g_fig_initiative == 1 ? 0 : random_interval(0, 1)));

	while ((g_in_fight) && (nr_hero_act_phases_left_in_round + nr_enemy_action_phases_left_in_round > 0)) {

		if (g_autofight == 2) {

			g_autofight = 0;
		}

		/* decide if heroes or enemies are next */
		if (nr_action_phases_left_in_turn == 0) {

			/* flip turn */
			is_enemies_turn ^= 1;

			if (!is_enemies_turn) {
				/* heroes' turn */

				/* this might be an Original-Bug:
				 * The code block here is similar, but not equivalent to to the corresponding block for the enemies' turn below.
				 * I'd expect first to check nr_hero_act_phases_left_in_round == 0 -> switch turn to enemies
				 * and then check nr_hero_act_phases_left_in_round <= nr_enemy_action_phases_left_in_round
				 * as below in the corresponding lines for the enemies.
				 * REMARK: the branch 'nr_hero_act_phases_left_in_round == 0' is dead code, as then the
				 * first condition (0 <= nr_enemy...) is always true. If the heroes have no phases left
				 * but the enemies have, the heroes still get one phase and FIG_choose_next_hero() finds
				 * no hero -> endless loop. Probably possible if the only hero able to act has kept
				 * action_id == FIG_ACTION_FLEE (failed flight): he is not counted at the start of the
				 * round, but FIG_fight_continues() still sees him (vermutlich, not tested). */
#if FIX_0007
				/* Fix 7: erst auf 0 Heldenphasen pruefen und den Zug an die Gegner geben (wie im Gegnerzweig) */
				if (nr_hero_act_phases_left_in_round == 0) {

					is_enemies_turn = 1;

				} else
#endif
				if (nr_hero_act_phases_left_in_round <= nr_enemy_action_phases_left_in_round) {

					nr_action_phases_left_in_turn = 1;

				} else if (nr_hero_act_phases_left_in_round == 0) {

					is_enemies_turn = 1;

				} else if (nr_enemy_action_phases_left_in_round) {

					nr_action_phases_left_in_turn = nr_hero_act_phases_left_in_round / nr_enemy_action_phases_left_in_round;
				} else {

					nr_action_phases_left_in_turn = nr_hero_act_phases_left_in_round;
				}
			}

			if (is_enemies_turn == 1) {
				/* enemies' turn */

				if (nr_enemy_action_phases_left_in_round == 0) {

					is_enemies_turn = 0;
					nr_action_phases_left_in_turn = 1;

				} else if (nr_enemy_action_phases_left_in_round <= nr_hero_act_phases_left_in_round) {

					nr_action_phases_left_in_turn = 1;

				} else {
					nr_action_phases_left_in_turn = (nr_hero_act_phases_left_in_round ?
							nr_enemy_action_phases_left_in_round / nr_hero_act_phases_left_in_round :
							nr_enemy_action_phases_left_in_round);
				}
			}
		}

		if (((unsigned char)is_enemies_turn) == 0) {

			/* heroes on turn */
			actor_id = FIG_choose_next_hero();

			hero = get_hero(actor_id);

			hero->actions--;

			if (hero->flags.asleep && !hero->flags.dead) {

				/* hero asleep and is not dead: 74% chance of waking up */

				if (random_schick(100) < 75) {

					/* awake him (or her) */
					hero->flags.asleep = 0;

					p_fighter = FIG_get_fighter(hero->fighter_id);

					p_fighter->nvf_no = hero->viewdir;
					p_fighter->reload = -1;
					p_fighter->offsetx = 0;
					p_fighter->offsety = 0;
				}
			}

#if FIX_0455
			/* Fix 455: check_hero() lehnt flags.renegade ab; ein durch Boeser Blick verhexter Held muss aber ziehen */
			if (FIG_search_obj_on_cb(actor_id + 1, &x_coord, &y_coord) &&
				(check_hero(hero) || (hero->flags.renegade && hero->typus && !hero->flags.asleep &&
				!hero->flags.dead && !hero->flags.petrified && !hero->flags.unconscious &&
				(hero->action_id != FIG_ACTION_FLEE))))
#else
			if (FIG_search_obj_on_cb(actor_id + 1, &x_coord, &y_coord) && check_hero(hero))
#endif
			{
				if (hero->blind_timer) {

					hero->blind_timer--;

				} else {

					if (hero->ecliptifactus_timer) {

						hero->ecliptifactus_timer--;
					}

					/* save the object id (hero_pos + 1) of the active hero:
					 * FIG_draw_char_pic() (seg006) shows the portrait of this hero */
					g_fig_char_pic = actor_id + 1;

					/* select a fight action */
#if FIX_0379
					/* ohne BP oeffnet FIG_menu() kein Menue, die Aktion der ersten Phase bleibt stehen */
					fix_ohne_menue = (hero->fight_bp_left <= 0);
#endif
					FIG_menu(hero, actor_id, x_coord, y_coord);
#if FIX_0379
					/* 1.5n: der Held wartet, aber Aktion und Ziel bleiben stehen. Frueher wurden sie hier auf
					 * "Abwarten" gesetzt; dann wiederholte "Alte Optionen" in der naechsten Runde dieses Abwarten
					 * und liess die BP stehen (zweite Aktion mit vollem Menue), statt wie im Original "HIER
					 * BRAUCHST DU KEINE KRAFT MEHR ZU VERSCHWENDEN" zu melden und neu waehlen zu lassen. */
					if (fix_ohne_menue && !fix_zweitaktion_ok(hero, actor_id, x_coord, y_coord)) {
						/* warten: keine Aktion ausfuehren */
					} else
#endif
					if ((hero->action_id == FIG_ACTION_MELEE_ATTACK) || (hero->action_id == FIG_ACTION_SPELL) ||
						(hero->action_id == FIG_ACTION_USE_ITEM) || (hero->action_id == FIG_ACTION_RANGE_ATTACK))
					{

						FIG_do_hero_action(hero, actor_id);

						if (hero->target_object_id >= 10) {

							/* hero did attack some enemy (by weapon/spell/item etc.) */

							/* if the tail of a double-size enemy has been attacked, ... */
							if (hero->target_object_id >= 30) {

								/* write the target_object_id of the head to target_object_id */
								hero->target_object_id -= 20;
							}

							/* TODO: seems that (hero->target_object_id) gives better results than (hero->target_object_id - 10) */
							/* REMARK: the TODO is unfounded: object ids 10..29 belong to g_enemy_sheets[0..19], so "- 10" is right. */
							if (g_enemy_sheets[hero->target_object_id - 10].flags.dead)
							{
								/* attacked enemy is dead */
								if (is_in_byte_array(g_enemy_sheets[hero->target_object_id - 10].actor_sprite_id, g_double_size_actor_sprite_id_table))
								{
									/* attacked dead enemy is double-size */
									/* goal: remove tail part */

									FIG_search_obj_on_cb(hero->target_object_id + 20, &x, &y);
									/* (x,y) are the coordinates of the tail of the enemy. redundant as p_fighter->cbx, p_fighter->cby could have been used later. */

									p_fighter = FIG_get_fighter(g_enemy_sheets[hero->target_object_id - 10].fighter_id);
									/* intermediate: p_fighter points to the fighter assigned to the enemy */

									p_fighter = FIG_get_fighter(g_fig_double_size_fighter_id_table[p_fighter->double_size]);
									/* p_fighter now points the fighter entry of the tail part of the enemy */
									// assert((p_fighter->cbx == x) && (p_fighter->cby == y))

									/* Probably, the following if-then-else-condition is not necessary as the condition is always true. */
									if (p_fighter->object_id >= 0) {
										/* The object_id of something is stored in the figher.object_id (meaning that the tail part is standing on it),
										 * restore that to the cb */
										/* BAE-TODO: passing of the 3rd parameter is different */
										/* REMARK: here the original passes object_id as a char (mov al,..; push ax),
										 * as if this call saw a prototype with a char parameter. Attic's C code
										 * obviously had differing prototypes, which C allows and C++ does not. */
										NATIV(FIG_set_cb_object(y, x, (signed char)p_fighter->object_id); if (0))	/* WebAssembly bricht Aufrufe ueber einen fremden Funktionstyp ab */
										((void (*)(const signed int, const signed int, const signed char))FIG_set_cb_object)(y, x, p_fighter->object_id);
									} else {
										/* otherwise, set the square in the cb to 0 (free) */
										FIG_set_cb_object(p_fighter->cby, p_fighter->cbx, 0);
									}
								}
							}
						}

						herokeeping();
					}

					/* no active hero portrait any more */
					g_fig_char_pic = 0;
				}
			}

			if (!FIG_fight_continues()) {

				/* this fight is over */
				g_in_fight = 0;
			}

			nr_hero_act_phases_left_in_round--;

		} else {
			/* enemies on turn */

			actor_id = FIG_choose_next_enemy();

			enemy = &g_enemy_sheets[actor_id];

			enemy->attacks_left--;

			if (FIG_search_obj_on_cb(actor_id + 10, &x_coord, &y_coord) && FIG_is_enemy_active(enemy))
			{
				if (enemy->blind) {

					enemy->blind--;

				} else {

					g_fig_enemy_pic = actor_id + 10;

					enemy->action_id = 1; /* FIG_ACTION_MOVE */

					FIG_enemy_turn(enemy, actor_id, x_coord, y_coord);

					if ((enemy->action_id == FIG_ACTION_MELEE_ATTACK) || (enemy->action_id == FIG_ACTION_SPELL) ||
						(enemy->action_id == FIG_ACTION_USE_ITEM) || (enemy->action_id == FIG_ACTION_RANGE_ATTACK))
					{

						FIG_do_enemy_action(enemy, actor_id);

						if (enemy->target_object_id >= 10) {

							/* enemy attacks another enemy (by weapon/spell etc.) */

							/* if the tail of a double-size enemy has been attacked,
							 * replace enemy->target_object_id by the main id of that enemy */
							if (enemy->target_object_id >= 30) {

								enemy->target_object_id -= 20;
							}

							/* TODO: seems that (hero->target_object_id) gives better results than (hero->target_object_id - 10) */
							/* REMARK: the TODO is unfounded: object ids 10..29 belong to g_enemy_sheets[0..19], so "- 10" is right. */
							if (g_enemy_sheets[enemy->target_object_id - 10].flags.dead) /* check 'dead' flag */
							{

								/* attacked enemy is dead */
								if (is_in_byte_array(g_enemy_sheets[enemy->target_object_id - 10].actor_sprite_id, g_double_size_actor_sprite_id_table))
								{
									/* attacked dead enemy is double-size */
									/* goal: remove tail part */
									FIG_search_obj_on_cb(enemy->target_object_id + 20, &x, &y);
									/* (x,y) are the coordinates of the tail of the enemy. redundant as p_fighter->cbx, p_fighter->cby could have been used later. */


									p_fighter = FIG_get_fighter(g_enemy_sheets[enemy->target_object_id - 10].fighter_id);
									/* intermediate: p_fighter points to the fighter assigned to the killed enemy */

									p_fighter = FIG_get_fighter(g_fig_double_size_fighter_id_table[p_fighter->double_size]);
									/* p_fighter now points the fighter assigned to the tail part of the killed enemy */
									/* should be true: (p_fighter->cbx == x) and (p_fighter->cby == y) */

									/* Probably, the following if-then-else-condition is not necessary as the condition is always true. */
									if (p_fighter->object_id >= 0) {
										/* The object_id of something is stored in the figher.object_id (meaning that the tail part is standing on it),
										 * restore that to the cb */
#if !defined(__BORLANDC__)
										FIG_set_cb_object(y, x, p_fighter->object_id);
#else
										FIG_set_cb_object(y, x, (_AL = p_fighter->object_id, _AX));
#endif
									} else {
										/* otherwise, set the square in the cb to 0 (free) */
										FIG_set_cb_object(p_fighter->cby, p_fighter->cbx, 0);
									}
								}
							}
						}
#if FIX_0008
						/* Fix 8: Schwanzteil eines durch eigenen Patzer getoeteten Doppelgegners vom Schachbrett nehmen
						 * (Bright-Eyes-Fix, Original-Bug 3) */
						/* Original-Bug 3:
						 * Tails of dead/disappeared two-squared enemies must be removed separately.
						 * Otherwise, those tails are an obstacle for movement (by another bug) or can be used
						 * as a target of the 'Skelettarius' spell, which may result in weired situations, see
						 * https://www.crystals-dsa-foren.de/showthread.php?tid=5191&pid=166089#pid166089
						 *
						 * The tails are removed correctly (by some code above) if the enemies have been
						 * killed "regularly" by a hero (melee/ranged attack/spell/item) or by a (renegade) enemy.
						 * However, it has been forgotten for escaped enemies, as well as enemies which killed
						 * themselves by a critical melee attack failure. (Hopefully, this list is complete.)
						 *
						 * The following adds the missing code for self-killed enemies.
						 * The case of escaped enemies is dealt with in seg005.cpp
						 * It cannot be treated here as the fighter object of the tail is
						 * removed in seg005.cpp, which would be needed to restore the object under the tail. */

						if (enemy->flags.dead) { /* check 'dead' flag */

							/* attacking enemy is dead because of critical attack failure */
							if (is_in_byte_array(enemy->actor_sprite_id, g_double_size_actor_sprite_id_table)) {
								/* attacking dead enemy is double-size */
								/* goal: remove tail part */

								p_fighter = FIG_get_fighter(enemy->fighter_id);
								/* intermediate: p_fighter points to the fighter assigned to the enemy */

								p_fighter = FIG_get_fighter(g_fig_double_size_fighter_id_table[p_fighter->double_size]);
								/* p_fighter now points the fighter assigned to the tail part of the enemy */
								/* assert((p_fighter->cbx == x) && (p_fighter->cby == y)) */

								/* restore the object_id stored at fighter.object_id (meaning that the tail part is standing on it) to the chessboard. */
								FIG_set_cb_object(p_fighter->cby, p_fighter->cbx, p_fighter->object_id);
							}
						}
#endif

						herokeeping();
					}

					g_fig_enemy_pic = 0;
				}
			}

			if (!FIG_fight_continues()) {

				g_in_fight = 0;
			}

			nr_enemy_action_phases_left_in_round--;
		}

		nr_action_phases_left_in_turn--;


		if (g_fig_cb_marker_id != -1) {

			FIG_remove_from_list(g_fig_cb_marker_id, 0);
			g_fig_cb_marker_id = -1;
		}

		if (g_fig_cb_selector_id[0] != -1) {

			FIG_remove_from_list(g_fig_cb_selector_id[0], 0);
			g_fig_cb_selector_id[0] = -1;
		}
	}

#if !defined(__BORLANDC__)
	D1_INFO("Kampfrunde %d endet\n", g_fight_round);
#endif

}


/**
 * \brief   loads some special textures for the ghost ship
 *
 *          REMARK: draws the fight objects 58..61 (scenario board values 108..111)
 *          directly into the background buffer g_buffer8_ptr, so they never become
 *          fighters. FIG_chessboard_init() marks their squares as escape squares (-3),
 *          FIG_draw_scenario() skips them. That they are ship parts is not verified.
 *          The loops only run up to 23, row/column 24 of the 25x25 board is skipped.
 */
void FIG_load_ship_sprites(void)
{
	dsa_trace_enter(332, "seg032:FIG_load_ship_sprites");
	signed int object_id;
	signed int cb_x;
	signed int cb_y;
	signed int width;
	signed int height;
	signed int const_x = 10;
	signed int const_y = 118;
	signed int x;	// REMARK: x,y are screen coordinates
	signed int y;
	uint8_t *ptr;
	struct nvf_extract_desc nvf;


	for (cb_y = 0; cb_y < 24; cb_y++) {

		for (cb_x = 0; cb_x < 24; cb_x++) {

			object_id = g_scenario_buf->board[25 * cb_y + cb_x];

			if ((object_id >= 108) && (object_id <= 111)) {

				object_id -= 50;

				if (g_figobj_gfxbuf_table[object_id]) {

					/* this sprite has already been buffered */

					ptr = g_figobj_gfxbuf_table[object_id];

				} else {
					/* this sprite has not been used yet */

					ptr = g_fightobj_buf_seek_ptr;

					nvf.dst = ptr;
					nvf.src = g_fightobj_buf;
					nvf.image_num = object_id;
					nvf.compression_type = 0;
					nvf.width = &width;
					nvf.height = &height;

					process_nvf_extraction(&nvf);

					/* buffer this picture */
					g_figobj_gfxbuf_table[object_id] = g_fightobj_buf_seek_ptr;
					g_figobj_gfxwidth_table[object_id] = width;
					g_figobj_gfxheight_table[object_id] = height;

					/* adjust the pointer */
					g_fightobj_buf_seek_ptr +=  width * height + 8;

					/* adjust the counter */
					g_fightobj_buf_freespace -= width * height + 8L;

					/* check for memory allocation error */
					if (g_fightobj_buf_freespace < 0L) {

						GUI_input((char*)g_str_error_on_obj_malloc, 0);
					}
				}


				/* calculate screen coordinates */
				x = const_x - g_figobj_gfxwidth_table[object_id] / 2 + 10 * (cb_x + cb_y);
				y = const_y - g_figobj_gfxheight_table[object_id] + 5 * (cb_x - cb_y);

				x += g_gfxtab_obj_offset_x[object_id];
				y += g_gfxtab_obj_offset_y[object_id];

				/* set screen coordinates */
				g_pic_copy.x1 = x;
				g_pic_copy.y1 = y;
				g_pic_copy.x2 = x + g_figobj_gfxwidth_table[object_id] - 1;
				g_pic_copy.y2 = y + g_figobj_gfxheight_table[object_id] - 1;
				g_pic_copy.src = g_figobj_gfxbuf_table[object_id];
				g_pic_copy.dst = g_buffer8_ptr;

				do_pic_copy(2);

				g_pic_copy.dst = g_vga_memstart;
			}
		}
	}
}

/**
 * \brief   the heroes encounter a fight
 *
 * \param   fight_id    id of the fight
 * \return              0 = fight won; also without a fight if the group has taken the cursed money
 *                          in Hyggelik's ruin (gs_dng15_took_cursed_money), callers then treat the fight as won;
 *                      1 = no enemies -> no fight, or all heroes have fled;
 *                      2 = fight lost (no hero able to fight any more, GAME_STATE_DEAD);
 *                      3 = single hero with active Visibili sneaked around -> no fight;
 *                      4 = fight left by 'VERLASSEN / LADEN' (GAME_STATE_FIGQUIT)
 */
signed int do_fight(const signed int fight_id)
{
	dsa_trace_enter(333, "seg032:do_fight");
	signed int i;

	signed int handle;
	signed int j;
	signed int escape_position_known;
	signed int group_id;
	signed int group_size;
	signed int retval = 0;
	struct struct_hero *hero;
	struct struct_hero *ptr;
	signed int nr_escape_positions;
	signed int x_target_bak;
	signed int y_target_bak;
	signed int dungeon_level_bak;
	signed int direction_bak;
	signed int tw_bak;
	signed int escape_positions[6];
#if FIX_0009
	signed int max_enemies_bak = 0;
#endif

#if !FIX_0186
	if ((gs_group_member_counts[gs_active_group_id] == 1) && (get_hero(0)->invisible != 0))
	{
		/* group consists of a single hero with an active Visibili spell */
		/* TODO: potential Original-Bug: what about groups with >= 2 heroes where all have an active Visibili? */
		return 3;
	}
#else
	/* Fix 186: der Kampf faellt aus, wenn alle lebenden Helden der Gruppe unsichtbar sind */
	{
		struct struct_hero *vis_hero = get_hero(0);
		signed int vis_i;
		signed int vis_seen = 0;
		signed int vis_all = 1;

		for (vis_i = 0; vis_i <= 6; vis_i++, vis_hero++) {
			if ((vis_hero->typus != HERO_TYPE_NONE) && (vis_hero->group_id == gs_active_group_id) && !(vis_hero->flags.dead)) {
				vis_seen = 1;
				if (vis_hero->invisible == 0) {
					vis_all = 0;
				}
			}
		}
		if (vis_seen && vis_all) {
			return 3;
		}
	}
#endif
#if FIX_0192
	/* Fix 192: der Gardianum-Schild gilt fuer einen Kampf */
	gs_gardianum_used_ae = 0;
#endif

	SKRIPT_STATT(const signed int ausfall = g_abenteuer.kampf_ausfall(fight_id); if (ausfall != -1) return ausfall)
#if !FIX_0362
	if (gs_dng15_took_cursed_money) {
		return 0;
	}
#else
	/* Fix 362: der Fluch der Goldmuenzen wirkt nur in Hyggeliks Ruine; dort faellt der Kampf aus (3 wie bei Visibili:
	 * kein Sieg, keine AP) statt als gewonnen zu gelten, ausserhalb wird normal gekaempft (Osterpatch NRS 2016) */
	if (gs_dng15_took_cursed_money && (gs_dungeon_id == DUNGEON_ID_HYGGELIKS_RUINE)) {
		return 3;
	}
#endif

	if (!count_fight_enemies(fight_id)) {
		return 1;
	}

	g_timers_disabled = 1;

	g_current_fight_id = fight_id;

	tw_bak = g_textbox_width;
	g_textbox_width = 3;

	/* set some pointers */
	g_scenario_buf = (struct scenario*)(((HugePt)g_buffer8_ptr) + 64100L);
	g_monster_dat_buf = (struct monster*)(((HugePt)g_scenario_buf) + sizeof(struct scenario));
	g_current_fight = (struct fight*)(((HugePt)g_monster_dat_buf) + 79L * sizeof(struct monster));
	SKRIPT_DAZU(g_monster_dat_buf = skript_monsterplatz())

	read_fight_lst(fight_id);

	load_scenario(g_current_fight->scenario_id);

	if (!g_current_fight->intro_seen) {

		GUI_print_fight_intro_msg(fight_id);

		g_current_fight->intro_seen = 1;
	}

#if FIX_PROBENLOG
	/* Probenlog (Art 9, Typ 1): Kampfbeginn und Gegnerzahl (w[2] > 0: gewuerfelte Obergrenze, w[2] == 0: feste Kampfliste).
	 * Werte: Typ, Kampf, Obergrenze (0 = fest), Gegner in der Kampfliste, davon tatsaechlich im Kampf */
	{
		signed int w[5];
		signed int k;

		w[0] = 1;
		w[1] = fight_id;
		w[2] = g_max_enemies;
		for (w[3] = w[4] = 0, k = 0; k < 20; k++) {
			if (g_current_fight->enemies[k].monster_id) {
				w[3]++;
				if ((g_max_enemies <= 0) || (k < g_max_enemies)) {
					w[4]++;
				}
			}
		}
		fix_probenlog(9, NULL, 5, w);
	}
#endif

	if (g_max_enemies > 0) {

		/* reduce number of enemies to MAX_ENEMIES */
		memset(&g_current_fight->enemies[g_max_enemies], 0, sizeof(struct fight_enemy) * (20 - g_max_enemies));
#if FIX_0009
		/* Fix 9: Kuerzung merken, die Abfrage nach dem Sieg braucht sie */
		max_enemies_bak = g_max_enemies;
#endif
		g_max_enemies = 0;
	}

	/* state that we are in a fight */
	g_in_fight = 1;

	/* set some vars to 0 */
	g_autofight = g_fight_round = g_fig_all_heroes_withdrawn = 0;

	/* set some vars to -1 */
	g_fig_figure1 = g_fig_figure2 = -1;
	g_fight_figs_index = -1;

	g_request_refresh = 1;

	g_action_table_primary = &g_action_table_menu[0];

	g_wallclock_update = 0;

	/* open MONSTER.DAT */
	handle = load_archive_file(ARCHIVE_FILE_MONSTER_DAT);
	read_archive_file(handle, (uint8_t*)g_monster_dat_buf, 79 * sizeof(struct monster));
	close(handle);
	SKRIPT_DAZU(abenteuer_monster())

	/* clear all dropped weapons */
	g_fig_dropped_counter = 0;
	for (i = 0; i < 30; i++) {
		g_fig_dropped_weapons[i] = 0;
	}

	load_tx(ARCHIVE_FILE_FIGHTTXT_LTX);

	/* open OBJECTS.NVF */
	handle = load_archive_file(ARCHIVE_FILE_OBJECTS_NVF);
	read_archive_file(handle, g_objects_nvf_buf, 3000);
	close(handle);

	FIG_chessboard_init();

	FIG_preload_gfx();

	/* open FIGHTOBJ.NVF */
	handle = load_archive_file(ARCHIVE_FILE_FIGHTOBJ_NVF);
	read_archive_file(handle, g_fightobj_buf, 16919);
	close(handle);

	disable_ani();
	call_mouse_bg();

	if (g_scenario_buf->fig_background_id > FIG_BACKGROUND_ID_SHIP_BORDERED) {

		/* fig_background_id == 4, 5, 6, 7 corresponds to archive_file_id 201, 202, 203, 204 */
		load_fightbg(g_scenario_buf->fig_background_id + 197);

	} else {

		/* fig_background_id == 0, 1, 2, 3 corresponds to archive_file_id 1, 2, 3, 4 */
		load_fightbg(g_scenario_buf->fig_background_id + 1);

	}

	FIG_load_ship_sprites();

	FIG_draw_scenario();

	/* open WEAPONS.NVF */
	handle = load_archive_file(ARCHIVE_FILE_WEAPONS_NVF);
	read_archive_file(handle, g_weapons_nvf_buf, 6483);
	close(handle);

	/* open SPELLOBJ.NVF */
	handle = load_archive_file(ARCHIVE_FILE_SPELLOBJ_NVF);
	read_archive_file(handle, g_spellobj_nvf_buf, 3935);
	close(handle);

	FIG_init_enemies();

	FIG_init_heroes();

	set_audio_track(ARCHIVE_FILE_COMBAT_XMI);

	/* the fight happens in this loop */
	while (g_in_fight) {

		if (g_request_refresh) {

			draw_fight_screen_pal(0);
			g_request_refresh = 0;
		}

		/* TODO: isnt that bogus? */
		if (g_in_fight) {

			/* fight a round */
			FIG_do_round();

			/* increment round counter */
			g_fight_round++;

			timewarp(FIGHT_ROUNDS(1)); /* 1 fight round == 6 seconds == 9 ticks */

			if (g_in_fight) {
				FIG_latecomers();
			}

			SKRIPT_STATT(g_abenteuer.kampf_runde())
			if ((fight_id == FIGHT_ID_DFIN28) && (g_fight_round >= 10)) {

				/* This fight ends after 10 rounds (g_fight_round has already been incremented) */
				g_in_fight = 0;
			}
		}
	}

	call_mouse();

	if (g_have_mouse == 2) {

		while (g_mouse_refresh_flag < 0) {

			call_mouse();
		}
	}

	/* aftermath */

	if (g_game_state != GAME_STATE_FIGQUIT) {

		hero = get_hero(0);
		for (i = 0; i <= 6; i++, hero++) {

			if ((hero->typus != HERO_TYPE_NONE) && (hero->group_id == gs_active_group_id))
			{
				hero->flags.tied = 0;
				hero->flags.asleep = 0;
				hero->flags.chamaelioni = 0;
				hero->flags.duplicatus = 0;
				hero->flags.scared = 0;

				hero->blind_timer = 0;				/* unset blindness (set counter to 0) */
				hero->ecliptifactus_timer = 0;			/* unset 'Ecliptifactus' (set counter to 0) */
				hero->action_id = FIG_ACTION_MOVE;
#if FIX_0405
				/* Fix 405: Angriffsart (aggressiv/vorsichtig) nicht in den naechsten Kampf mitnehmen */
				hero->fight_atpa_mod = 0;
#endif
			}
		}

		if (g_game_state != GAME_STATE_MAIN) {

			/* GAME_STATE is neither GAME_STATE_FIGQUIT nor GAME_STATE_MAIN. Does that mean that the fight is lost??
			 * Yes: FIG_fight_continues() sets GAME_STATE_DEAD if no hero can fight any more. */

			if ((SKRIPT_WERT(!(g_abenteuer.kampf_merkmale(fight_id) & KAMPF_ZWEIKAMPF)) fight_id != FIGHT_ID_F144) && count_heroes_available()) {

				g_game_state = GAME_STATE_MAIN;

				if (g_traveling) {

					gs_travel_detour = 99;

					ptr = get_hero(0);
					for (j = 0; j <= 6; j++, ptr++) {

						if ((ptr->typus != HERO_TYPE_NONE) && (ptr->group_id == gs_active_group_id))
						{
							hero_disappear(ptr, j, -2);
						}
					}
				}

				GRP_switch_to_next(2);

				if (gs_town_id != TOWN_ID_NONE) {
					g_fading_state = 3;
				}
			}

			retval = 2;
		}

		if (g_fig_all_heroes_withdrawn) {
			retval = 1;
		}

		if (retval == 0) {

			/* the heroes won the fight => loot */

			/* give automatically dropped items to the heroes */
			i = 0;
			while (g_fig_dropped_weapons[i]) {
				give_new_item_to_group(g_fig_dropped_weapons[i++], 0, 1);
			}

			FIG_loot_enemies();

			FIG_split_ap();

#if FIX_0312
			/* Fix 312: gefesselte Gegner eines gewonnenen Kampfes gelten als besiegt (sonst schreibt
			 * write_fight_lst() sie zurueck und sie kaempfen beim naechsten Betreten erneut) */
			for (i = 0; i < 20; i++) {
				if (g_enemy_sheets[i].flags.tied) {
					g_enemy_sheets[i].flags.dead = 1;
				}
			}
#endif

			/* REMARK: this condition is never true: g_max_enemies has already been reset to 0
			 * after shortening the enemy list above, and nothing sets it during the fight.
			 * Original-Bug? The enemies of a shortened fight are never marked as dead here. */
#if FIX_0009
			/* Fix 9: gemerkte Kuerzung pruefen (g_max_enemies ist hier schon 0) */
			if ((max_enemies_bak != 0) && !g_fig_discard) {
#else
			if ((g_max_enemies != 0) && !g_fig_discard) {
#endif

				for (i = 0; i < 20; i++) {
					g_enemy_sheets[i].flags.dead = 1;
				}
			}
		}

		if ((retval != 2) && !g_fig_discard) {

			FIG_tidy_enemies();

			write_fight_lst();
		}

		if ((retval == 1) && (gs_dungeon_id != DUNGEON_ID_NONE)) {

			/* heroes escaped and fight was in a dungeon => distribute escaped heroes and split group */
			/* REMARK: the loops below use the first gs_group_member_counts[...] hero slots. This relies on
			 * GRP_sort_heroes() having moved the heroes of the active group to the front.
			 * An NPC (slot 6) in the group is not covered. */

			nr_escape_positions = 0;

			for (i = 0; gs_group_member_counts[gs_active_group_id] > i; i++) {

				hero = get_hero(i);

				if (hero->escape_position) {

					escape_position_known = 0;

					for (j = 0; j < nr_escape_positions; j++) {

						if (escape_positions[j] == hero->escape_position) {
							escape_position_known = 1;
						}
					}

					if (escape_position_known == 0) {
						escape_positions[nr_escape_positions++] = hero->escape_position;
					}
				}
			}

			if (nr_escape_positions > 0) {

				for (i = 0; nr_escape_positions - 1 > i; i++) {

					group_id = 0;
					while (gs_group_member_counts[group_id] != 0) {
						group_id++;
					}

					group_size = gs_group_member_counts[gs_active_group_id];
					x_target_bak = gs_x;
					y_target_bak = gs_y;
					direction_bak = gs_viewdir;
					dungeon_level_bak = gs_dungeon_level;

					gs_x = ((escape_positions[i] >> 8) & 0x0f); /* bits 8..11 */
					gs_y = (escape_positions[i] & 0x0f); /* bits 0..3 */
					gs_viewdir = ((escape_positions[i] & 0xf0) >> 4); /* bits 4..7 */
					gs_dungeon_level = (escape_positions[i] >> 12); /* bits 12..15 */

					for (j = 0; j < group_size; j++) {

						hero = get_hero(j);

						if (escape_positions[i] == hero->escape_position) {

							hero->group_id = (signed char)group_id;
							hero->escape_position = 0;
							gs_group_member_counts[group_id]++;
							gs_group_member_counts[gs_active_group_id]--;
						}
					}

					GRP_save_pos(group_id | 0x8000);
					gs_x = x_target_bak;
					gs_y = y_target_bak;
					gs_viewdir = (signed char)direction_bak;
					gs_dungeon_level = dungeon_level_bak;
				}

				group_size = gs_group_member_counts[gs_active_group_id];

				for (j = 0; j < group_size; j++) {
					get_hero(j)->escape_position = 0;
				}

				gs_x = ((escape_positions[i] >> 8) & 0x0f);
				gs_y = (escape_positions[i] & 0x0f);
				gs_viewdir = ((escape_positions[i] & 0xf0) >> 4);

				gs_dungeon_level_bak = gs_dungeon_level;
				gs_dungeon_level = (escape_positions[i] >> 12);

				if (gs_dungeon_level != gs_dungeon_level_bak) {
					load_area_description(1);
				}
			}
		}

	} else {
		/* GAME_STATE == GAME_STATE_FIGQUIT */
		gs_travel_detour = 99;
		retval = 4;
	}

	g_fig_initiative = g_always_zero4 = 0;
	g_fig_discard = 0;
	g_max_enemies = 0;
	g_in_fight = 0;
	g_request_refresh = 1;
	g_current_ani = -1;
	g_area_prepared = AREA_TYPE_NONE;
	g_timers_disabled = 0;
	g_autofight = 0;
	g_check_party = 1;
	g_textbox_width = tw_bak;
	g_pp20_index = -2;

	call_mouse_bg();

	/* clear the screen */
	/* TODO: add update */
	memset((void*)g_vga_memstart, 0, 320 * 200);

	refresh_colors();

	g_gui_box_bg_buf = g_renderbuf_ptr;

	if (!gs_show_travel_map) {
		prepare_area(gs_dungeon_id != DUNGEON_ID_NONE ? 0 : 1);
	}

#if FIX_0410
	/* Fix 410: im Dungeon nach jedem Kampf wieder die Dungeonmusik (bisher nur in DNG_fight()) */
	if (gs_dungeon_id != DUNGEON_ID_NONE) {
		set_audio_track(ARCHIVE_FILE_DUNGEON_XMI);
	}
#endif

	load_wallclock_nvf();
	call_mouse();

	if ((gs_town_id != TOWN_ID_NONE) && !gs_show_travel_map) {
		g_fading_state = 3;
	}

	return retval;
}
