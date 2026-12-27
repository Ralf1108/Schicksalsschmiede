/* Einstiege ins Abenteuer. Jede Art wird erst eingerichtet (vorbereiten=1, ohne Protokoll), dann ausgefuehrt.
 * Rueckgabe 0 beim Vorbereiten: diesen Fall gibt es nicht. Neue Einstiege hinten anfuegen, Nummern stehen in pruefe.mjs. */
enum { E_FELD, E_TRUHE, E_REISE, E_GEBAEUDE, E_AUSKUNFT, E_GESPRAECH, E_DASPOTA, E_KAMPFTEXT, E_GEGENSTAND, E_STUNDEN, E_KNEIPE, E_NSC, E_BETRETEN, E_BEGEGNUNG, E_SONDER,
	E_KAMPF, E_TUER, E_SCHRITT, E_SCHMIED, E_ABSCHIED, E_KARTE, E_ABLEGEN, E_HAFEN, E_REISEWEG, E_TODESFALLE, E_DIALOG, E_FRAGE };

extern signed int __real_do_fight(const signed int);

static void im_dungeon(int dungeon, int pos)
{
	gs_town_id = gs_town_loc_type = 0; gs_dungeon_id = dungeon; gs_dungeon_level = pos >> 8;
	gs_x = pos & 15; gs_y = (pos >> 4) & 15; gs_viewdir = wuerfel(4); gs_dng_pos_bak = wuerfel(8) ? -1 : DNG_POS(gs_dungeon_level, gs_x, gs_y);
	gs_travel_destination_town_id = 1; gs_journey_destination_town_id = 5; gs_travel_destination_x = 3; gs_travel_destination_y = 4;
	load_area_description(1); load_dungeon_ddt();
	update_visual_squares();
	load_tx(ARCHIVE_FILE_DNGS_DTX + dungeon);
	g_dng_loaded_dungeon_id = dungeon; g_area_prepared = AREA_TYPE_DUNGEON;
}
static void in_ort(int ort)
{
	gs_dungeon_id = 0; gs_dungeon_level = 0; gs_town_id = ort; gs_town_loc_type = 0; gs_viewdir = wuerfel(4);
	load_area_description(1); load_tx(ARCHIVE_FILE_CITY_LTX + ort);
	g_town_loaded_town_id = ort; g_area_prepared = AREA_TYPE_TOWN;
}
static int truhe_auf(int dungeon, int pos)
{
	struct struct_chest *c = g_abenteuer.truhen(dungeon);
	if (c) for (; c->pos != -1; c++) if (c->pos == pos) return 1;
	return 0;
}
/* Fragen und kleine Punkte ohne eigenen Einstieg: a = Punkt, b = Angabe */
static void frage(int a, int b)
{
	struct abenteuer *const g = &g_abenteuer; int w = 0, i, k;
	switch (a) {
	case 0: w = g->kampf_merkmale(b); break;
	case 1: w = g->lagerkampf(b & 1); break;
	case 2: w = g->gegner_harmlos(b); break;
	case 3: w = g->stadt_merkmale(b); break;
	case 4: for (i = 0; i < 32; i++) for (k = 0; k < 16; k++) if ((w = g->feldart(b, i, k)) != -1) logge("feldart %d,%d = %d", i, k, w); break;
	case 5: w = g->wunder_bonus(b); break;
	case 6: w = g->schmied_zu(b); break;
	case 7: w = g->schmied_anfang(b); break;
	case 8: w = g->feilschen_bonus(); break;
	case 9: w = g->weg_gesperrt(b); break;
	case 10: w = g->weg_umkehr(b); break;
	case 11: g_journey_crosslink_status = wuerfel(2); gs_town_id = wuerfel(2) ? (g_journey_crosslink_status ? TOWN_ID_KRAVIK : TOWN_ID_PEILINEN) : 1; strecke_stumm = 1; g->weg_vorstrecke(b, 0); strecke_stumm = 0; break;
	case 12: for (i = 1; i <= 52; i++) if ((w = g->hafen_nummer(b, i))) logge("hafen %d", i); break;
	case 13: gs_travel_distance_per_18_hours = 1 + wuerfel(300); g->reise_tag(); g->seereise_beginn(b); break;
	case 14: gs_travel_distance_per_18_hours = 300; gs_journey_olvir_treborn_flag = wuerfel(2); gs_journey_olvir_treborn_position = 5; w = g->reise_treffen(); break;
	case 15: gs_travel_distance_per_18_hours = 300; gs_passage_deadship_flag = wuerfel(2); gs_passage_deadship_position = 5; w = g->seereise_treffen(); break;
	case 16: w = g->hafen_betreten(); break;
	case 17: g->zeit_monat(); break;
	case 18: gs_current_informer = b; g->kneipe_folgen(); break;
	case 19: if (b) { gs_town_id = b / 100; gs_town_typeindex = b % 100; } load_tlk(ARCHIVE_FILE_TAVERN_TLK); w = g->kneipe_auftrag(); break;
	case 20: g->seeereignis(b); break;
	case 21: g->reise_kampf(); break;
	case 23: {	/* Anfang, Wegweiser, Haefen */
		const struct trv_start_point *l = b ? g->haefen : g->wegweiser; const signed char *s = (const signed char *)g->beginn;
		for (i = 0; i < 13; i++) logge("beginn %d", s[i]);
		for (; l->town_id != -1; l++) { logge("%s %d,%d", b ? "hafen" : "wegweiser", l->town_id, l->typeindex); for (i = 0; l->linked_travel_routes[i] != 0xff; i++) logge("  weg %d", l->linked_travel_routes[i]); }
		break;
	}
	case 22: g_current_fight_id = b; g_fight_round = wuerfel(12); w = g->kampf_waffenbonus(get_hero(0)); break;
	}
	logge("Antwort %d, weiter %d, Zustand %d", w, g_in_fight, g_dialog_next_state);
}
static void mit_nsc(int nsc)	/* 0 = ohne; Daten eines Helden genuegen */
{
	struct struct_hero *h = get_hero(6);
	if (!nsc) return;
	memcpy(h, get_hero(1 + nsc % 5), sizeof(struct struct_hero));
	h->npc_id = nsc; h->slot_pos = 7; h->group_id = gs_active_group_id; gs_total_hero_counter++; gs_group_member_counts[0]++;
	give_new_item_to_hero(h, ITEM_ID_LANGBOGEN, 1, 1); give_new_item_to_hero(h, ITEM_ID_PFEIL, 1, 20);
}
static int tuer_vor_uns(void)
{
	int x = gs_x + (gs_viewdir == EAST) - (gs_viewdir == WEST), y = gs_y + (gs_viewdir == SOUTH) - (gs_viewdir == NORTH);
	if (x < 0 || y < 0 || x > 15 || y > 15) return 0;
	x = g_dng_map[y * 16 + x] >> 4;
	return x == DNG_TILE_CLOSED_DOOR || x == DNG_TILE_OPEN_DOOR;
}
extern const struct abenteuer klinge_fragen;	/* klinge_fragen.c */
static int einstieg(int art, int a, int b, int vorbereiten)
{
	if (!g_skript_da) abenteuer_setzen(&klinge_fragen);
	switch (art) {
	case E_FELD: if (vorbereiten) { im_dungeon(a, b); return wild || (g_dng_map[b & 255] >> 4) != DNG_TILE_WALL; } else g_abenteuer.dungeon_schritt(); break;
	case E_TRUHE: /* jede zweite Saat: Truhe ist schon offen, dann zaehlt nur der Inhalt */
		if (vorbereiten) { im_dungeon(a, b); if (!truhe_auf(a, DNG_POS(gs_dungeon_level, gs_x, gs_y))) return 0; if (wuerfel(2)) g_dng_map[b & 255] |= 2; else g_dng_map[b & 255] &= ~2; }
		else loot_special_chest(0);
		break;
	case E_REISE: if (vorbereiten) { in_ort(1); gs_town_id = 0; gs_show_travel_map = 1; if (b > 0) gs_travel_route_ptr = &g_land_routes[b - 1]; } else g_abenteuer.reiseereignis(a); break;	/* b: Landweg, 0 = keiner */
	case E_GEBAEUDE: if (vorbereiten) { in_ort(a); gs_town_loc_type = LOCTYPE_SPECIAL; gs_town_typeindex = b; } else do_special_buildings(); break;
	case E_AUSKUNFT: if (vorbereiten) { in_ort(1); gs_town_loc_type = LOCTYPE_INFORMER; gs_town_typeindex = a; } else do_informer(); break;
	case E_GESPRAECH: if (vorbereiten) in_ort(1); else do_talk(a, b); break;
	case E_DASPOTA:
		if (vorbereiten) { in_ort(TOWN_ID_DASPOTA); if (a >= 150 || g_locations_tab[a].pos == -1) return 0; gs_x = (g_locations_tab[a].pos >> 8) & 255; gs_y = g_locations_tab[a].pos & 255; }
		else g_abenteuer.ort_betreten(TOWN_ID_DASPOTA);
		break;
	case E_KAMPFTEXT: if (vorbereiten) im_dungeon(a, 0); else GUI_print_fight_intro_msg(b); break;
	case E_GEGENSTAND:
		if (vorbereiten) { if (b) im_dungeon(b, 0); else in_ort(1); memset(&get_hero(0)->inventory[7], 0, sizeof(struct inventory)); get_hero(0)->inventory[7].item_id = a; get_hero(0)->inventory[7].quantity = 2; }
		else use_item(7, 0);
		break;
	case E_STUNDEN: if (vorbereiten) im_dungeon(a, 0); else timewarp(HOURS(b)); break;
	case E_KNEIPE: if (vorbereiten) { in_ort(a); gs_town_loc_type = LOCTYPE_TAVERN; gs_town_typeindex = b; } else talk_tavern(); break;
	case E_NSC: if (vorbereiten) in_ort(a); else npc_meetings(b); break;
	case E_BETRETEN: if (vorbereiten) in_ort(1); else DNG_enter_dungeon(a); break;
	case E_BEGEGNUNG: if (vorbereiten) { in_ort(1); gs_town_id = 0; } else g_abenteuer.reise_begegnung(a); break;
	case E_SONDER: /* a 0/1 = Seeereignis, 10 = Hebel in Dungeon 15 */
		if (vorbereiten) { if (a == 10) im_dungeon(15, 256 + 16 * (b ? 5 : 1) + 8); else { in_ort(1); gs_town_id = 0; } }
		else if (a == 10) g_abenteuer.hebel(); else g_abenteuer.seeereignis(a);
		break;
	case E_DIALOG: /* ein einzelner Gespraechsschritt: a = Gespraech * 8 + Person, b = Zustand */
		if (vorbereiten) { in_ort(a >> 3 >= 3 && a >> 3 <= 5 ? TOWN_ID_DASPOTA : 1 + wuerfel(52)); load_informer_tlk((a >> 3) + ARCHIVE_FILE_DIALOGS_TLK); g_tlk_id = a >> 3; g_dialog_informer = a & 7; g_dialog_state = b; g_dialog_next_state = g_dialog_done = 0; }
		else { g_abenteuer.gespraech_schritt(a >> 3, a & 7, b); logge("weiter %d fertig %d", g_dialog_next_state, g_dialog_done); }
		break;
	case E_FRAGE: if (vorbereiten) { in_ort(1 + wuerfel(52)); gs_town_typeindex = wuerfel(90); } else frage(a, b); break;
	/* ab hier Stellen im Basissystem mit Sonderfaellen des Abenteuers */
	case E_KAMPF: /* echter Kampf, vom Rechner gespielt; b = Gruppe im Dungeon 15 */
		if (vorbereiten) { if (b) im_dungeon(b, 0); else { in_ort(1); gs_town_id = 0; } gs_main_acting_hero = get_hero(0); gs_tevent071_orcstatue = wuerfel(2); mit_nsc(wuerfel(7)); g_autofight = wuerfel(3) > 0; }
		else logge("Kampfende %d", __real_do_fight(a));
		break;
	case E_TUER:
		if (vorbereiten) { im_dungeon(a, b); if (!tuer_vor_uns()) return 0; g_dng_map_ptr = g_dng_map; g_dng_extra_action = wuerfel(2) ? DNG_MENU_MODE_OPEN_DOOR : DNG_MENU_MODE_UNLOCK_DOOR; if (wuerfel(2)) give_new_item_to_hero(get_hero(0), ITEM_ID_EISENSCHLUESSEL__1, 1, 1); }
		else DNG_door(ACTION_ID_ICON_7 + (b & 1) * wuerfel(3));
		break;
	case E_SCHRITT: if (vorbereiten) { im_dungeon(a, b); if ((g_dng_map[b & 255] >> 4) == DNG_TILE_WALL) return 0; g_dng_map_ptr = g_dng_map; } else DNG_step(); break;
	case E_SCHMIED: if (vorbereiten) { in_ort(1); gs_town_typeindex = a; gs_smith_kicked_flags[a] = wuerfel(2); } else do_talk(13, 0); break;
	case E_ABSCHIED: if (vorbereiten) { in_ort(b); mit_nsc(a); gs_npc_months = wuerfel(9) ? wuerfel(8) : 99; } else npc_farewell(); break;
	case E_KARTE: if (vorbereiten) in_ort(a); else { int x, y; for (x = 0; x < 32; x++) for (y = 0; y < 16; y++) { int f = get_maploc(x, y); if (f) logge("%d,%d=%d", x, y, f); } } break;
	case E_ABLEGEN:
		if (vorbereiten) { im_dungeon(b >> 8 == 2 ? 11 : 12, b & 255); gs_dungeon_level = b >> 8 == 1; memset(&get_hero(0)->inventory[7], 0, sizeof(struct inventory)); get_hero(0)->inventory[7].item_id = a; get_hero(0)->inventory[7].quantity = 2; }
		else drop_item(get_hero(0), 7, 1);
		break;
	case E_HAFEN: if (vorbereiten) { in_ort(a); gs_town_loc_type = LOCTYPE_HARBOR; gs_town_typeindex = 1; gs_quested_months = wuerfel(40); gs_day_timer = HOURS(10); } else do_harbor(); break;
	case E_REISEWEG: if (vorbereiten) { in_ort(a); gs_town_loc_type = LOCTYPE_SIGNPOST; gs_town_typeindex = b; } else do_travel_mode(); break;
	case E_TODESFALLE: if (vorbereiten) { im_dungeon(a, 136); gs_deathtrap = b; gs_deathtrap_steps = 1 + wuerfel(2); g_dng_map_ptr = g_dng_map; } else DNG_timestep(1); break;
	default: return 0;
	}
	return 1;
}
