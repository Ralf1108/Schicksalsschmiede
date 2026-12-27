/*
 * abenteuer.c - das geladene Abenteuer, Grundverhalten und was beide Seiten teilen
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "v302de.h"
#include "abenteuer.h"
#include "skript.h"
#include "skript_abenteuer.h"
#include "welt.h"
#include "daten.h"
#include "pruefung.h"
#include "seg002.h"
#include "seg004.h"
#include "seg024.h"
#include "seg026.h"
#include "seg027.h"
#include "seg028.h"
#include "seg029.h"
#include "seg095.h"
#include "seg113.h"

/* ---------- Grundverhalten: ein Abenteuer ohne Ereignisse ---------- */
static void nichts(void) {}
static void nichts_i(int a) {}
static void nichts_iii(int a, int b, int c) {}
static int null(void) { return 0; }
static int minus_eins_i(int a) { return -1; }
static struct struct_chest *keine_truhen(int dungeon) { return NULL; }
static int vorlage_nehmen(char *z, char *v, int g, int p, int t) { return 0; }
static char *niemand(void) { return ""; }
static void nichts_l(int32_t a) {}
static void nichts_ii(int a, int b) {}
static void nichts_g(struct enemy_sheet *g) {}
static void nichts_h(struct struct_hero *h, int a) {}
static int null_i(int a) { return 0; }
static int null_ii(int a, int b) { return 0; }
static int null_h(const struct struct_hero *h) { return 0; }
static int null_hg(const struct struct_hero *h, const struct enemy_sheet *g) { return 0; }
static int eins_i(int a) { return 1; }
static int minus_eins_iii(int a, int b, int c) { return -1; }
static int null_iii(int a, int b, int c) { return 0; }
static const struct dungeon_daten *dungeon_ueblich(int dungeon)
{
	static const struct dungeon_daten d = { 1, 1, SOUTH, 0, DUNGEON_STEIN };
	return &d;
}
static const struct spielbeginn beginn_ueblich = { 1, LOCTYPE_NONE, 0, 9, 8, 9, 9, NORTH, 8, 4, 1, 1, 15 };
static struct trv_start_point keine_wege[2] = { { -1, 0, NULL }, { -1, 0, NULL } };	/* die Suchschleifen pruefen das Ende erst nach dem ersten Eintrag */

const struct abenteuer abenteuer_leer = {
	.name = "leer",
	.beginn = &beginn_ueblich,
	.neues_spiel = nichts,
	.zeit_tick = nichts,
	.zeit_5min = nichts_l,
	.zeit_stunde = nichts,
	.zeit_tag = nichts,
	.zeit_monat = nichts,
	.hebel_da = null,
	.dungeon = dungeon_ueblich,
	.dungeon_betreten = nichts_i,
	.dungeon_verlassen = nichts,
	.dungeon_untergang = null,
	.tuer = null_ii,
	.gruppen_vereinen = null,
	.gegenstand_abgelegt = nichts_i,
	.gegenstand_benutzt = nichts_i,
	.kampf_merkmale = null_i,
	.kampf_ausfall = minus_eins_i,
	.lagerkampf = null_i,
	.kampf_runde = nichts,
	.kampf_gegner_neu = nichts_g,
	.kampf_gegnerzug = nichts_g,
	.kampf_gegner_tot = nichts_g,
	.kampf_vorteil = null_hg,
	.kampf_waffenbonus = null_h,
	.gegner_harmlos = null_i,
	.nsc_kampfzug = nichts_h,
	.nsc_treffen = null_i,
	.nsc_abschied = nichts_i,
	.stadt_merkmale = null_i,
	.feldart = minus_eins_iii,
	.wunder_bonus = null_i,
	.schmied_zu = null_i,
	.schmied_anfang = minus_eins_i,
	.schmied_schritt = nichts_i,
	.feilschen_bonus = null,
	.schatzkarte = nichts,
	.wegweiser = keine_wege,
	.haefen = keine_wege,
	.weg_gesperrt = null_i,
	.weg_vorstrecke = nichts_ii,
	.weg_umkehr = eins_i,
	.weg_abzweig = nichts,
	.reise_tag = nichts,
	.reise_treffen = null,
	.hafen_nummer = null_ii,
	.hafen_betreten = null,
	.seereise_beginn = nichts_i,
	.seereise_treffen = null,
	.dungeon_schritt = nichts,
	.truhen = keine_truhen,
	.hebel = nichts,
	.kampf_einleitung = nichts_i,
	.ort_stelle = nichts_iii,
	.gebaeude = null_iii,
	.kreuzung_ankunft = nichts_i,
	.ort_betreten = minus_eins_i,
	.sondergebaeude = nichts,
	.auskunft = nichts_i,
	.gespraech_schritt = nichts_iii,
	.gespraech_text = vorlage_nehmen,
	.kneipe_geruecht = null,
	.kneipe_zechkumpan = niemand,
	.kneipe_auftrag = null,
	.kneipe_folgen = nichts,
	.reiseereignis = nichts_i,
	.reise_begegnung = nichts_i,
	.reise_kampf = abenteuer_wegkampf,
	.seeereignis = nichts_i,
};

struct abenteuer g_abenteuer;

/* Luecken mit dem Grundverhalten fuellen: alle Felder sind Zeiger */
void abenteuer_setzen(const struct abenteuer *a)
{
	void *const *quelle = (void *const *)a, *const *leer = (void *const *)&abenteuer_leer;
	void **ziel = (void **)&g_abenteuer;
	size_t i;

	for (i = 0; i < sizeof(struct abenteuer) / sizeof(void *); i++) {
		ziel[i] = quelle[i] ? quelle[i] : leer[i];
	}
}

/* Eine Fassung wird beim Start gewaehlt: 0 = das Original, die Schicksalsklinge in C. 1 = ein Abenteuer aus Skripten. */
int g_skript_da;
static int klinge_als_skript;
void abenteuer_klinge_als_skript(void) { klinge_als_skript = 1; }	/* --skript */

/* Skripte laden: erst das ergaenzte Abenteuer (unten), dann dieses. Zahl der Dateien, 0 = kein Abenteuer, -1 = Fehler, Meldung in skript_meldung() */
static int skripte(const char *ordner, const char *unten)
{
	abenteuer_setzen(&abenteuer_leer);
	if (unten && skript_lade_ordner(unten) < 0) return -1;
	return abenteuer_skript_laden(ordner, &abenteuer_leer);
}

void abenteuer_start(void)
{
	const char *ordner = abenteuer_gewaehlt(), *unten = NULL; char ergaenzt[64];

	g_skript_da = 0; abenteuer_setzen(&abenteuer_schicksalsklinge);
	if (!strcmp(ordner, "ABENTEUER") && !skript_ordner(ordner, ergaenzt, sizeof(ergaenzt))) {	/* nichts gewaehlt */
#if defined(SKRIPT_PRUEFUNG)
		if (getenv("DSA_FASSUNG") && !strcmp(getenv("DSA_FASSUNG"), "leer")) { g_skript_da = 1; abenteuer_setzen(&abenteuer_leer); return; }	/* Tests: Basissystem ohne Abenteuer */
#endif
		if (!klinge_als_skript) return;
		if (!(ordner = abenteuer_suchen("schicksalsklinge", NULL))) {
			fprintf(stderr, "Kein Abenteuer gefunden: der Ordner abenteuer/schicksalsklinge muss neben dem Programm liegen.\n"); exit(1);
		}
	}
	if (!skript_ordner(ordner, ergaenzt, sizeof(ergaenzt))) { fprintf(stderr, "Kein Abenteuer gefunden: in %s fehlt start.abt\n", ordner); exit(1); }
	if (ergaenzt[0] && !(unten = abenteuer_suchen(ergaenzt, ordner))) {
		fprintf(stderr, "Abenteuer %s nicht gefunden, %s baut darauf auf\n", ergaenzt, ordner); exit(1);
	}
	g_skript_da = 1;
	abenteuer_neuladen_vorbereiten(ordner, unten);
	if (skripte(ordner, unten) < 0) exit(1);	/* die Meldung steht schon da */
	abenteuer_ordner(ordner);
}

/* Fuer das Neuladen im laufenden Spiel (neuladen.c): wie abenteuer_start, dazu was abenteuer_ordner() prueft, aber ohne Ende bei einem Fehler */
int abenteuer_neu_einlesen(const char *ordner, const char *unten, char *fehler, size_t platz)
{
	const int n = skripte(ordner, unten); const char *f;

	fehler[0] = 0;
	if (n < 0) { snprintf(fehler, platz, "%s", skript_meldung()); return 0; }
	if (n == 0) { snprintf(fehler, platz, "im Ordner %s steht kein Abenteuer mehr", ordner); return 0; }
	if ((f = daten_laden_versuch(ordner))) { snprintf(fehler, platz, "%s", f); return 0; }
	if (pruefung_versuch(ordner, fehler, platz)) return 0;
	return 1;
}

/* fuer das Neuladen im laufenden Spiel, siehe neuladen.c */
const struct abenteuer_zustand *abenteuer_zustand(void)
{
	static const struct abenteuer_zustand z[] = { ZUSTAND(g_abenteuer), ZUSTAND_ENDE };
	return z;
}

/* ---------- Schalter, die Basissystem und Abenteuer teilen ---------- */
uint8_t g_trv_journey_random_encounter_stats[14][7];	/* liest das Basissystem aus der Spieldatei, benutzt seg117 */
signed int g_combo_mode;			/* 0 = einfach, 1 = Taverne/Herberge in einem Haus, 2 = in den anderen Teil wechseln */
signed char g_travel_event_active = 0;		/* 1 = ein Reiseereignis laeuft */
unsigned char g_event_ani_busy;			/* 1 = das Ereignis zeigt ein eigenes Bild */

/*
 * Ein Held (oder der NSC auf Platz 6) scheidet aus: temple_id = Tempel, -1 = tot, -2 = ohne Neuzeichnen.
 * Gehoert zu den Regeln, steht im Original aber in seg113 bei den Reiseereignissen.
 */
void hero_disappear(struct struct_hero *hero, const signed int pos, const signed int temple_id)
{
	/* decrement the number of heroes */
	gs_total_hero_counter--;

	/* load a new savegame if no hero is present */
	/* TODO: potential Original-Bug: What if only the NPC is left? */
	/* (gs_total_hero_counter zaehlt den NSC mit; bleibt nur er uebrig, laeuft das Spiel weiter) */
	if (!gs_total_hero_counter) {
		g_game_state = GAME_STATE_DEAD;
	}
#if FIX_0080
	/* Fix 80: die Spielschleife prueft die Gruppen (der NSC allein zaehlt dort nicht) */
	g_check_party = 1;
#endif

	/* decrement group counter */
	gs_group_member_counts[gs_active_group_id]--;

	/* write temple_id to character sheet */
	hero->temple_id = temple_id;

	/* reset position in group */
	hero->slot_pos = 0;

	if (pos == 6) {
		/* NPC */
		/* Fehler im Original: npc_id ist 1..6, die Datei des NSC ist ARCHIVE_FILE_NPCS + npc_id - 1 und sein
		 * Timer gs_npc_timers[npc_id] (vgl. add_npc()/remove_npc() in seg095). Hier wird die Datei des
		 * naechsten NSC ueberschrieben (bei Erwo: ARCHIVE_FILE_FINGER_NVF) und der Timer des naechsten
		 * NSC auf -1 gesetzt (bei Erwo: gs_npc_timers[7] = gs_tlk_tav_firstinfo); der verschwundene NSC
		 * selbst bleibt in seiner Taverne anwerbbar. */
#if FIX_0264
		/* Fix 264: Datei und Timer des NSC selbst (npc_id 1..6, wie add_npc()/remove_npc()) */
		save_npc(ARCHIVE_FILE_NPCS + get_hero(6)->npc_id - 1);

		gs_npc_timers[get_hero(6)->npc_id] = -1;
#else
		save_npc(ARCHIVE_FILE_NPCS + get_hero(6)->npc_id);

		/* reset NPC timer */
		gs_npc_timers[get_hero(6)->npc_id + 1] = -1;
#endif
	} else {
		/* Regular Hero */
		write_chr_temp(pos);
	}

	/* set typus to 0 */
	hero->typus = 0;

	if (temple_id != -2) {
		draw_main_screen();
		init_ani(2);
		g_request_refresh = 1;
	}

	/* set flag to check all heroes */
	g_check_party = 1;
}
