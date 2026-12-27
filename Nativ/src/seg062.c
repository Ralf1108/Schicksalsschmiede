/*
 * seg062 - Tempel: Wunder erbitten (ask_miracle)
 *
 * Inhalt:    ask_miracle() prueft das Ansehen der Gruppe beim Gott des Tempels (mindestens
 *            100, jede Bitte kostet 10), wuerfelt ein Wunder aus und wendet es an: je nach
 *            Gott zeitweise Eigenschafts- oder Talentboni, Heilung, Saettigung, Schutz auf
 *            See oder in der Nacht, Fluch aufheben, Waffen magisch machen oder reparieren,
 *            Krankheit heilen; der hoechste Wurf belebt einen toten Helden wieder.
 *            Die meisten Wunder sind ueber gs_ingame_timers gegen Wiederholung gesperrt.
 * Aufrufer:  do_temple() (seg061).
 * Daten:     g_temple_miracle_bonus/_dice (je Gott), Texte aus WONDER.LTX.
 * Besonders: Bekannt (Bright-Eyes, Bug 43): Praios' Magierpruefung wirkungslos. Firuns
 *            "kein Hunger und Durst" wirkt nur auf einen zufaelligen Helden. Borons Schutz
 *            vor Untoten wird nirgends ausgewertet. Fluch-/Verwandlungsaufhebung prueft bei
 *            Verwandlung weder Gruppe noch Goetterzorn.
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Yo seg062.c
 */
#include <stdio.h>
#include <string.h>

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg007.h"
#include "seg026.h"
#include "seg047.h"
#include "seg061.h"
#include "seg097.h"

static struct int8_t_15 g_temple_miracle_bonus = { 0, 2, 15, 10, 20, 5, 10, 1, 15, 3, 15, 5, 10, 0, 1 }; // ds:0x6ea4
static struct int8_t_15 g_temple_miracle_dice = { 0, 9, 9, 10, 17, 6, 10, 10, 18, 10, 19, 8, 15, 0, 10 }; // ds:0x6eb3

/**
 * \brief   ask the god of the current temple (g_temple_god) for a miracle
 *
 * Needs gs_gods_estimation >= 100, every request costs 10 points. Chance in percent:
 * god_dice + god_bonus * (estimation / 100) / 10 (+2 in Clanegh). Then a roll of 1..god_dice
 * selects the miracle, the highest roll resurrects a dead hero.
 */
void ask_miracle(void)
{
	dsa_trace_enter(494, "seg062:ask_miracle");
	signed int miracle_dice_roll;
	signed int j;
	struct struct_hero *hero;
	signed int disease_id;
	signed int fi_bak;
	signed int const_zero; // always zero
	signed int bonus;
	signed int no_spellcaster_in_group;
	signed int i;
	signed int mod_slot;
	signed int item_id;
	struct int8_t_15 god_bonus = g_temple_miracle_bonus;
	//struct dummy15 god_bonus = {{0, 2, 15, 10, 20, 5, 10, 1, 15, 3, 15, 5, 10, 0, 1}};
	struct int8_t_15 god_dice = g_temple_miracle_dice;
	//struct dummy15 god_dice = {{0, 9, 9, 10, 17, 6, 10, 10, 18, 10, 19, 8, 15, 0, 10}};

	const_zero = 0;
	fi_bak = g_text_file_index;

	load_tx2(ARCHIVE_FILE_WONDER_LTX);

	strcpy(g_dtp2, get_tx2(0)); /* "Eure Bitten werden nicht erhoert" */

	/* check gods estimation */
	if (gs_gods_estimation[g_temple_god] >= 100) {

		bonus = (god_bonus.a[g_temple_god] * (gs_gods_estimation[g_temple_god] / 100) / 10) - const_zero;

		SKRIPT_STATT(bonus += g_abenteuer.wunder_bonus(g_temple_god))
		if (gs_town_id == TOWN_ID_CLANEGH) {
			bonus += 2;
		}

#if FIX_PROBENLOG
		{
			int32_t plog_alt = gs_gods_estimation[g_temple_god];

			gs_gods_estimation[g_temple_god] -= 10L;
			fix_plog_gunst(g_temple_god, plog_alt, 3); /* Probenlog Typ 23: Goettergunst */
		}
#else
		gs_gods_estimation[g_temple_god] -= 10L;
#endif

		if (random_schick(100) <= god_dice.a[g_temple_god] + bonus) {

			miracle_dice_roll = random_schick(god_dice.a[g_temple_god]);

			if (god_dice.a[g_temple_god] == miracle_dice_roll) {
				// For all gods: Highest possible dice roll -> resurrect a hero
				miracle_resurrect(get_tx2(35)); /* "@%s WEILT WIEDER UNTER DEN LEBENDEN." */
			} else {
				switch (g_temple_god) {
				case GOD_ID_PRAIOS: {
					no_spellcaster_in_group = 1;

#if FIX_0061
					/* Fix 61: alle Helden der Gruppe pruefen, ein Zauberkundiger verhindert das Praios-Wunder (Bright-Eyes-Fix) */
					for (i = 0; i <= 6; i++) {
						if (((get_hero(i))->typus >= HERO_TYPE_HEXE) && ((get_hero(i))->group_id == gs_active_group_id)) {
							no_spellcaster_in_group = 0;
						}
					}
#else
					for (i = 0; gs_group_member_counts[gs_active_group_id] > i; i++) {
						if ((get_hero(i))->typus >= HERO_TYPE_HEXE) {
							/* Original-Bug 43:
								The implementation of Praios miracles suggests that Praios only grants miracles to groups without spellcasters.
								This fits the lore that Praios hates magic.
								However, the way is implemented, the check does not make any difference.
								In principle, this bug is irrelevant, since there is no regular Praios temple in the game (but see Original-Bug 24).
								REMARK: the loop also runs over the hero slots 0..n-1 instead of the members of the group.
							*/
							no_spellcaster_in_group = 1;
						}
					}
#endif

					// Praios doesn't like groups with spellcasters.
					if (no_spellcaster_in_group != 0) {

						if (miracle_dice_roll <= 5) {

							/* MU+1 for 1 day */
							if (!gs_ingame_timers[INGAME_TIMER_PRAIOS_MU]) {

								miracle_modify((uint8_t*)&get_hero(0)->attrib[ATTRIB_MU].current - (uint8_t*)get_hero(0), DAYS(1), 1);
								strcpy(g_dtp2, get_tx2(1)); /* "IHR ERHALTET ZUSPRACHE VON PRAIOS UND EUER ALLER MUT STEIGT DARAUFHIN." */

								gs_ingame_timers[INGAME_TIMER_PRAIOS_MU] = DAYS(1);
							}

						} else if (miracle_dice_roll <= 7) {

							/* MR+99 for 3 days */
							if (!gs_ingame_timers[INGAME_TIMER_PRAIOS_MR]) {

								i = get_random_hero();

								if ((i != -1) && !(get_hero(i))->flags.gods_pissed) {

									mod_slot = get_free_mod_slot();
									set_mod_slot(mod_slot, DAYS(3), (uint8_t*)&(get_hero(i))->mr, 99, (signed char)i);

									sprintf(g_dtp2, get_tx2(2), (get_hero(i))->alias); /* "PRAIOS ERWEIST %s DIE GNADE GEGEN MAGIE UNEMPFINDLICH ZU WERDEN." */
									gs_ingame_timers[INGAME_TIMER_PRAIOS_MR] = DAYS(3);
								}
							}

						} else if (miracle_dice_roll <= 8) {

							/* remove a transformation or a curse of one hero.
							 * REMARK: a transformed hero is taken without checking group and gods_pissed.
							 * The inner loop reuses i, which is harmless because of the break. */
							for (i = 0; i <= 6; i++) {

								hero = get_hero(i);

#if FIX_0062
								/* Fix 62: nur Helden der aktiven Gruppe ohne Goetterzorn (wie im renegade-Zweig) */
								if (hero->flags.transformed && (hero->group_id == gs_active_group_id) && !hero->flags.gods_pissed) {
#else
								if (hero->flags.transformed) {
#endif

									hero->flags.transformed = 0;

									for (i = 0; i <= 6; i++) {
										hero->attrib[i].current++;
									}

									sprintf(g_dtp2,	get_ttx(565), hero->alias); /* "DER FLUCH WIRD VON %s GENOMMEN, UND ALLE EIGENSCHAFTEN STEIGEN WIEDER!" */
									break;

								} else {
									if (hero->flags.renegade && (hero->group_id == gs_active_group_id) && !hero->flags.gods_pissed)
									{
										hero->flags.renegade = 0;

										sprintf(g_dtp2,	get_tx2(3), hero->alias); /* "PRAIOS IST GNÄDIG.@%s IST NICHT LÄNGER VERFLUCHT." */
										break;
									}
								}
							}
						}
					}
					break;
				}
				case GOD_ID_RONDRA: {
					if (miracle_dice_roll <= 5) {
						if (!gs_ingame_timers[INGAME_TIMER_RONDRA_SWORDS]) {

							miracle_modify((uint8_t*)&get_hero(0)->talents[TA_SCHWERTER] - (uint8_t*)get_hero(0), DAYS(3), 1); /* for 3 days: talent 'Schwerter' + 1 */
							miracle_modify((uint8_t*)&get_hero(0)->at_talent_bonus[WEAPON_TYPE_SCHWERT] - (uint8_t*)get_hero(0), DAYS(3), 1); /* for 3 days: AT + 1 */
							gs_ingame_timers[INGAME_TIMER_RONDRA_SWORDS] = DAYS(3);

							strcpy(g_dtp2, get_tx2(4)); /* "RONDRA VERLEIHT EUCH ALLEN EINEN GESCHICKTEREN SCHWERTARM." */
						}
					} else if (miracle_dice_roll <= 7) {
						/* "Rondra breitet ihre Aura ueber euch aus, so dass keine Magie mehr wirken kann. */
						/* spellcasting is blocked (heroes and foes) */
						gs_ingame_timers[INGAME_TIMER_RONDRA_NO_SPELLS] = HOURS(6);

						strcpy(g_dtp2, get_tx2(5)); /* "RONDRA BREITET IHRE AURA ÜBER EUCH AUS, SODASS KEINE MAGIE MEHR WIR..." */

					} else if (miracle_dice_roll <= 8) {

						if (!gs_ingame_timers[INGAME_TIMER_RONDRA_MAGIC_WEAPON]) {

							miracle_weapon(get_tx2(6), 0); /* "%s VON %s WIRD VON RONDRA ZUR MAGISCHEN WAFFE ERHOBEN!" */

							gs_ingame_timers[INGAME_TIMER_RONDRA_MAGIC_WEAPON] = DAYS(1);
						}
					}
					break;
				}
				case GOD_ID_EFFERD: {
					if (miracle_dice_roll <= 5) {
						/* "Efferd verleiht euch die Gabe, Wasser zu finden." */
						/* searching for water in a wildcamp will always be successful */
						gs_ingame_timers[INGAME_TIMER_EFFERD_FIND_WATER] = DAYS(3);
						strcpy(g_dtp2, get_tx2(7)); /* "EFFERD VERLEIHT EUCH DIE GABE WASSER ZU FINDEN." */
					} else if (miracle_dice_roll <= 8) {
						/* "Efferd gewaehrt euch seinen Schutz auf Wasser." */
						gs_ingame_timers[INGAME_TIMER_EFFERD_SAFE_PASSAGE] = DAYS(3);
						strcpy(g_dtp2, get_tx2(8)); /* "EFFERD GEWÄHRT EUCH SEINEN SCHUTZ AUF WASSER." */
					} else if (miracle_dice_roll <= 9) {
						if (!gs_ingame_timers[INGAME_TIMER_EFFERD_SWIM]) {

							/* Schwimmen +2 for 4 days */
							miracle_modify((uint8_t*)&get_hero(0)->talents[TA_SCHWIMMEN] - (uint8_t*)get_hero(0), DAYS(4), 2);
							strcpy(g_dtp2, get_tx2(9)); /* "ES SCHEINT, ALS HÄTTE EFFERD BESSERE SCHWIMMER AUS EUCH GEMACHT." */

							gs_ingame_timers[INGAME_TIMER_EFFERD_SWIM] = DAYS(4);
						}
					}
					break;
				}
				case GOD_ID_TRAVIA: {
					if (miracle_dice_roll <= 10) {
						/* "Die ganze Gruppe wird von Travia goettlich gesaettigt." */
						for (i = 0; i <= 6; i++) {

							hero = get_hero(i);

							if ((hero->typus != HERO_TYPE_NONE) && (hero->group_id == gs_active_group_id) && !hero->flags.gods_pissed)
							{
								hero->hunger = hero->thirst = 0;
							}
						}

						strcpy(g_dtp2, get_tx2(10)); /* "DIE GANZE GRUPPE WIRD VON TRAVIA GÖTTLICH GESÄTTIGT." */

					} else if (miracle_dice_roll <= 15) {
						miracle_heal_hero(dice_roll(1, 6, 2), get_tx2(11)); /* "TRAVIA GEWÄHRT %s %d LE-%s." */
					} else if (miracle_dice_roll <= 16) {
						/* "Travia gewaehrt der Gruppe ihren Schutz in der Nacht */
						gs_ingame_timers[INGAME_TIMER_TRAVIA_SAFE_REST] = DAYS(7);
						strcpy(g_dtp2, get_tx2(12)); /* "TRAVIA GEWÄHRT DER GRUPPE IHREN SCHUTZ IN DER NACHT." */
					}
					break;
				}
				case GOD_ID_BORON: {
					if (miracle_dice_roll <= 3) {
						/* "Boron gewaehrt euch Schutz vor Untoten" */
						/* does not have an impact anywhere: INGAME_TIMER_BORON_UNDEAD is never read */
						gs_ingame_timers[INGAME_TIMER_BORON_UNDEAD] = DAYS(3);
						strcpy(g_dtp2, get_tx2(13)); /* "BORON GEWÄHRT EUCH SCHUTZ VOR UNTOTEN." */
					} else if (miracle_dice_roll <= 4) {
						miracle_resurrect(get_tx2(14)); /* "BORON SEI GEPRIESEN!@ER SENDET %s ZURÜCK ZU DEN LEBENDEN!" */
					} else if (miracle_dice_roll <= 5) {
						if (!gs_ingame_timers[INGAME_TIMER_BORON_TA]) {

							miracle_modify((uint8_t*)&get_hero(0)->attrib[ATTRIB_TA].current - (uint8_t*)get_hero(0), DAYS(4), -1);
							strcpy(g_dtp2, get_tx2(15)); /* "BORON NIMMT EUCH DIE TOTENANGST." */
							gs_ingame_timers[INGAME_TIMER_BORON_TA] = DAYS(4);
						}
					}
					break;
				}
				case GOD_ID_HESINDE: {
					if (miracle_dice_roll <= 3) {
						if (!gs_ingame_timers[INGAME_TIMER_HESINDE_ANALUES]) {

							miracle_modify((uint8_t*)&get_hero(0)->spells[SP_ANALUES_ARCANSTRUKTUR] - (uint8_t*)get_hero(0), DAYS(4), 1);
							strcpy(g_dtp2, get_tx2(16)); /* "HESINDE STEIGERT EURE FÄHIGKEIT ARTEFAKTE ZU ANALYSIEREN." */
							gs_ingame_timers[INGAME_TIMER_HESINDE_ANALUES] = DAYS(4);
						}
					} else if (miracle_dice_roll <= 6) {
						/* unset transformation or renegade state of the first feasible hero */
						for (i = 0; i <= 6; i++) {

							hero = get_hero(i);

#if FIX_0062
							/* Fix 62: nur Helden der aktiven Gruppe ohne Goetterzorn (wie im renegade-Zweig) */
							if (hero->flags.transformed && (hero->group_id == gs_active_group_id) && !hero->flags.gods_pissed) {
#else
							if (hero->flags.transformed) {
#endif

								hero->flags.transformed = 0;

								for (i = 0; i <= 6; i++) {
									hero->attrib[i].current++;
								}

								sprintf(g_dtp2,	get_ttx(565), hero->alias); /* "DER FLUCH WIRD VON %s GENOMMEN, UND ALLE EIGENSCHAFTEN STEIGEN WIEDER!" */
								break;
							} else if (hero->flags.renegade && (hero->group_id == gs_active_group_id) && !hero->flags.gods_pissed)
							{
								hero->flags.renegade = 0;

								sprintf(g_dtp2,	get_tx2(17), hero->alias); /* "HESINDE BEFREIT %s VON SEINEM FLUCH." */
								break;
							}
						}
					} else if (miracle_dice_roll <= 7) {

						if (!gs_ingame_timers[INGAME_TIMER_HESINDE_MR]) {

							miracle_modify((uint8_t*)&get_hero(0)->mr - (uint8_t*)get_hero(0), DAYS(3), 5);
							strcpy(g_dtp2, get_tx2(18)); /* "HESINDE UMHÜLLT EUCH ALLE MIT EINEM SCHUTZ VOR MAGIE." */
							gs_ingame_timers[INGAME_TIMER_HESINDE_MR] = DAYS(3);
						}
					}
					break;
				}
				case GOD_ID_FIRUN: case GOD_ID_IFIRN: {
					if (miracle_dice_roll <= 5) {
						/* hunting in a wildcamp will always be successful */
						gs_ingame_timers[INGAME_TIMER_FIRUN_HUNT] = DAYS(3);
						strcpy(g_dtp2, get_tx2(19)); /* "EUCH WIRD GLÜCK BEI DER JAGD GEWÄHRT." */
					} else if (miracle_dice_roll <= 8) {
						gs_ingame_timers[INGAME_TIMER_FIRUN_HUNT] = DAYS(7);
						strcpy(g_dtp2, get_tx2(19)); /* "EUCH WIRD GLÜCK BEI DER JAGD GEWÄHRT." */
					} else if (miracle_dice_roll <= 9) {
						/* "Ihr verspuert keinen Hunger oder Durst mehr." */
						/* sated for 7 days. REMARK: only one random hero, although the text addresses all ("IHR") */
						if (!gs_ingame_timers[INGAME_TIMER_FIRUN_SATED]) {
#if FIX_0063
							/* Fix 63: alle Helden der Gruppe sind satt (der Text spricht alle an) */
							miracle_modify((uint8_t*)&get_hero(0)->hunger_timer - (uint8_t*)get_hero(0), DAYS(7), 1);

							for (i = 0; i <= 6; i++) {
								if (((get_hero(i))->typus != HERO_TYPE_NONE) && ((get_hero(i))->group_id == gs_active_group_id) &&
									!(get_hero(i))->flags.dead && !(get_hero(i))->flags.gods_pissed)
								{
									(get_hero(i))->hunger = (get_hero(i))->thirst = 0;
								}
							}

							strcpy(g_dtp2, get_tx2(20)); /* "IHR VERSPUERT KEINEN HUNGER UND DURST MEHR." */
							gs_ingame_timers[INGAME_TIMER_FIRUN_SATED] = DAYS(7);
						}
#else

							i = get_random_hero();

							if (i != -1 && !(get_hero(i))->flags.gods_pissed) {

								mod_slot = get_free_mod_slot();
								set_mod_slot(mod_slot, DAYS(7), (uint8_t*)&(get_hero(i))->hunger_timer, 1, (signed char)i);

								(get_hero(i))->hunger = (get_hero(i))->thirst = 0;

								sprintf(g_dtp2, get_tx2(20), (get_hero(i))->alias); /* "IHR VERSPÜRT KEINEN HUNGER UND DURST MEHR." */
								gs_ingame_timers[INGAME_TIMER_FIRUN_SATED] = DAYS(7);
							}
						}
#endif
					}
					break;
				}
				case GOD_ID_TSA: {
					if (miracle_dice_roll <= 10) {
						/* heal 2D6 LE of a hero */
						miracle_heal_hero(dice_roll(2, 6, 0), get_tx2(21)); /* "TSA HAUCHT %s %d LE-%s EIN." */
					} else if (miracle_dice_roll <= 15) {
						/* completely heal all heroes */

						hero = get_hero(0);
						for (i = 0; i <= 6; i++, hero++) {

							if ((hero->typus != HERO_TYPE_NONE) && (hero->group_id == gs_active_group_id) &&
								!hero->flags.dead && !hero->flags.gods_pissed)
							{
								/* heal hero completely */
								/* this looks like adding more LE than missing, but the excess LE will be dealt with in add_hero_le */
								add_hero_le(hero, hero->le_max);
							}
						}

						strcpy(g_dtp2, get_tx2(22)); /* "TSA HEILT DIE GANZE GRUPPE." */

					} else if (miracle_dice_roll <= 18) {
						miracle_resurrect(get_tx2(23)); /* "TSA SEI GELOBT!@%s WEILT WIEDER UNTER DEN LEBENDEN." */
					}
					break;
				}
				case GOD_ID_PHEX: {
					/* PHEX wants a bit more estimation */
					if (gs_gods_estimation[g_temple_god] > 500L) {

						if (miracle_dice_roll <= 5) {
							if (!gs_ingame_timers[INGAME_TIMER_PHEX_THIEF]) {
								/* Taschendiebstahl +1 for 3 days */
								miracle_modify((uint8_t*)&get_hero(0)->talents[TA_TASCHENDIEBSTAHL] - (uint8_t*)get_hero(0), DAYS(3), 1);
								/* Schloesser knacken +1 for 3 days */
								miracle_modify((uint8_t*)&get_hero(0)->talents[TA_SCHLOESSER] - (uint8_t*)get_hero(0), DAYS(3), 1);
								strcpy(g_dtp2, get_tx2(24)); /* "PHEX LÄSST ALLE DIEBESHERZEN HÖHER SCHLAGEN." */
								gs_ingame_timers[INGAME_TIMER_PHEX_THIEF] = DAYS(3);
							}
						} else if (miracle_dice_roll <= 8) {
							if (!gs_ingame_timers[INGAME_TIMER_PHEX_FEILSCHEN]) {
								/* Feilschen +1 for 3 days */
								miracle_modify((uint8_t*)&get_hero(0)->talents[TA_FEILSCHEN] - (uint8_t*)get_hero(0), DAYS(3), 1);
								strcpy(g_dtp2, get_tx2(25)); /* "PHEX HAUCHT ALLEN EINE KRÄMERSEELE EIN." */
								gs_ingame_timers[INGAME_TIMER_PHEX_FEILSCHEN] = DAYS(3);
							}
						} else if (miracle_dice_roll <= 9) {
							if (!gs_ingame_timers[INGAME_TIMER_PHEX_FF]) {
								/* FF +1 for 3 days */
								miracle_modify((uint8_t*)&get_hero(0)->attrib[ATTRIB_FF].current - (uint8_t*)get_hero(0), DAYS(3), 1);
								strcpy(g_dtp2, get_tx2(26)); /* "PHEX LEGT ALLEN EINEN ZAUBER AUF DIE FINGER." */
								gs_ingame_timers[INGAME_TIMER_PHEX_FF] = DAYS(3);
							}
						}
					}
					break;
				}
				case GOD_ID_PERAINE: {
					if (miracle_dice_roll <= 10) {
						miracle_heal_hero(dice_roll(1, 6, 0), get_tx2(27)); /* "PERAINE GEWÄHRT %s %d LE-%s." */
					} else if (miracle_dice_roll <= 16) {
						miracle_heal_hero(dice_roll(2, 6, 0), get_tx2(27)); /* "PERAINE GEWÄHRT %s %d LE-%s." */
					} else if (miracle_dice_roll <= 18) {

						for (i = 0; i <= 6; i++) {
							hero = get_hero(i);
							disease_id = hero_is_diseased(hero);

							if (disease_id != DISEASE_ID_NONE && (hero->group_id == gs_active_group_id) && !hero->flags.gods_pissed)
							{
								hero->disease[disease_id].status = DISEASE_STATUS_RECOVER;
								hero->disease[disease_id].time_counter = 0;

								sprintf(g_dtp2,	get_tx2(28), hero->alias); /* "%s WIRD DURCH PERAINE VON SEINER KRANKHEIT BEFREIT." */
								break;
							}
						}
					}
					break;
				}
				case GOD_ID_INGERIMM: {
					if (miracle_dice_roll <= 5) {
						/* "Ingerimm segnet alle eure Waffen." */
						/* decrease BF of all weapons of all heroes by 2, but not below 0 */

						for (i = 0; i <= 6; i++) {
							hero = get_hero(i);

							if ((hero->typus != HERO_TYPE_NONE) && (hero->group_id == gs_active_group_id) &&
								!hero->flags.dead && !hero->flags.gods_pissed)
							{

								for (j = 0; j < NR_HERO_INVENTORY_SLOTS; j++) {

									if ((item_id = hero->inventory[j].item_id) && g_itemsdat[item_id].flags.weapon)
									{
										if (hero->inventory[j].bf > 0) {
											hero->inventory[j].bf--;
										}

										if (hero->inventory[j].bf > 0) {
											hero->inventory[j].bf--;
										}
									}
								}
							}
						}

						strcpy(g_dtp2, get_tx2(29)); /* "INGERIMM SEGNET ALLE EURE WAFFEN." */

					} else if (miracle_dice_roll <= 6) {
						if (!gs_ingame_timers[INGAME_TIMER_INGERIMM_MAGIC_WEAPON]) {
							miracle_weapon(get_tx2(30), 0); /* "%s VON %s WIRD VON INGERIMM ZUR MAGISCHEN WAFFE UMGEARBEITET!" */
							gs_ingame_timers[INGAME_TIMER_INGERIMM_MAGIC_WEAPON] = DAYS(1);
						}
					} else if (miracle_dice_roll <= 7) {
						miracle_weapon(get_tx2(31), 1); /* "%s VON %s WIRD VON INGERIMM WIEDER HERGESTELLT." */
					}
					break;
				}
				case GOD_ID_RAHJA: {
					if (miracle_dice_roll <= 8) {
						if (!gs_ingame_timers[INGAME_TIMER_RAHJA_TALENTS]) {
							/* Betoeren +2 for 7 days */
							miracle_modify((uint8_t*)&get_hero(0)->talents[TA_BETOEREN] - (uint8_t*)get_hero(0), DAYS(7), 2);
							/* Tanzen +2 for 7 days */
							miracle_modify((uint8_t*)&get_hero(0)->talents[TA_TANZEN] - (uint8_t*)get_hero(0), DAYS(7), 2);
							strcpy(g_dtp2, get_tx2(32)); /* "RAHJA LÄSST EUCH FÜR EINIGE ZEIT ZU BETÖRENDEN TÄNZERN WERDEN." */
							gs_ingame_timers[INGAME_TIMER_RAHJA_TALENTS] = DAYS(7);
						}
					} else if (miracle_dice_roll <= 13) {
						if (!gs_ingame_timers[INGAME_TIMER_RAHJA_CH]) {
							/* CH +1 for 3 days */
							miracle_modify((uint8_t*)&get_hero(0)->attrib[ATTRIB_CH].current - (uint8_t*)get_hero(0), DAYS(3), 1);
							strcpy(g_dtp2, get_tx2(33)); /* "RAHJA VERHILFT EUCH ALLEN ZU EINER GESTEIGERTEN AUSSTRAHLUNG." */
							gs_ingame_timers[INGAME_TIMER_RAHJA_CH] = DAYS(3);
						}
					} else if (miracle_dice_roll <= 14) {

						if (!gs_ingame_timers[INGAME_TIMER_RAHJA_TALENTS_PERMANENT]) {

							hero = get_hero(0);
							for (i = 0; i <= 6; i++, hero++) {

								if ((hero->typus != HERO_TYPE_NONE) && (hero->group_id == gs_active_group_id) &&
									!hero->flags.dead && !hero->flags.gods_pissed)
								{
									/* permanent Betoeren +1 */
									hero->talents[TA_BETOEREN]++;
									/* permanent Tanzen +1 */
									hero->talents[TA_TANZEN]++;
								}
							}

							strcpy(g_dtp2, get_tx2(34)); /* "RAHJA SEI GEPREISEN!@ALLE KÖNNEN BLEIBEND BESSER TANZEN UND BETÖREN." */
							gs_ingame_timers[INGAME_TIMER_RAHJA_TALENTS_PERMANENT] = DAYS(7);
						}

					}
					break;
				}
				/* NO miracles for SWAFNIR */
				}
			}
		}
	}

	/* print the output */
	GUI_output(g_dtp2);

	/* restore text file except for WONDER.LTX, TAVERN.TLK and except for dialogs */
	if ((fi_bak != -1) && (fi_bak != ARCHIVE_FILE_WONDER_LTX)
		&& (fi_bak != ARCHIVE_FILE_TAVERN_TLK)
		&& (fi_bak < 156 || fi_bak > 176)) {
		load_tx2(fi_bak);
	}
}
