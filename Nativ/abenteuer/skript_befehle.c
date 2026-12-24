/*
 * skript_befehle.c - Befehle der Skriptsprache, die mehr tun als eine Funktion des Spiels aufzurufen. Liste: befehle.txt
 * n = Zahl der Angaben, w = ihre Werte. Zahl und Art sind schon geprueft.
 */
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "v302de.h"
#include "common.h"
#include "abenteuer.h"
#include "skript.h"
#include "skript_abenteuer.h"
#include "seg002.h"
#include "seg003.h"
#include "seg004.h"
#include "seg007.h"
#include "seg025.h"
#include "seg026.h"
#include "seg027.h"
#include "seg028.h"
#include "seg029.h"
#include "seg051.h"
#include "seg047.h"
#include "seg075.h"
#include "seg092.h"
#include "seg095.h"
#include "seg096.h"
#include "seg097.h"
#include "seg098.h"
#include "seg103.h"
#include "seg104.h"
#include "seg105.h"

#define B(name) int32_t bf_##name(int n, const int32_t *w)
#define TXT(i) skript_text(w[i])
#define TXT0(i) (w[i] ? skript_text(w[i]) : NULL)

/* ---------- Text und Fragen ---------- */
B(landweg) { (void)n; (void)w; return gs_travel_route_ptr ? (int32_t)(gs_travel_route_ptr - g_land_routes) + 1 : 0; }
B(text) { return skript_text_neu(get_tx(w[0])); }
B(text2) { return skript_text_neu(get_tx2(w[0])); }
B(spieltext) { return skript_text_neu(get_ttx(w[0])); }
B(name) { return skript_text_neu(get_hero(w[0])->alias); }
B(eingabe_text) { return skript_text_neu(g_text_input_buf); }
B(gespraechstitel) { return skript_text_neu(g_dialog_title ? g_dialog_title : ""); }
B(gespraechstitel_setze) { static char t[80]; snprintf(t, sizeof(t), "%s", TXT(0)); g_dialog_title = t; return 0; }
B(sprache) { char s[8]; const char *t = TXT(0); int i; for (i = 0; t[i] && i < 7; i++) s[i] = (char)(t[i] >= 'A' && t[i] <= 'Z' ? t[i] + 32 : t[i]); s[i] = 0; skript_sprache(s); return 0; }
B(sprache_jetzt) { char s[8]; const char *t = skript_sprache_jetzt(); int i; for (i = 0; t[i] && i < 7; i++) s[i] = (char)(t[i] >= 'a' && t[i] <= 'z' ? t[i] - 32 : t[i]); s[i] = 0; return skript_text_paar(s, t); }	/* gross wie jeder Text im Skript */
B(gesicht_von) { memcpy(g_dtp2, get_hero(w[0])->pic, 0x400); return 0; }
B(ohne_anfang) { const char *t = TXT(0), *a = TXT(1); const size_t l = strlen(a); return strncmp(t, a, l) ? w[0] : skript_text_neu(t + l); }
B(schatzkarte) { g_abenteuer.schatzkarte(); return 0; }
B(reiseereignis) { if (!skript_hat_genau(EV_reiseereignis, w[0])) return 0; skript_ereignis(EV_reiseereignis, w[0], 0, NULL); return 1; }
B(gegenstandsname) { const struct skript_gegenstand *const g = skript_gegenstand(w[0]); return skript_text_neu(g || (w[0] >= 0 && w[0] < SKRIPT_GEGENSTAND_ERSTER) ? GUI_name_inflect(INFLECT_GENDER_UNSPECIFIED | INFLECT_SINGULAR | INFLECT_1ST_CASE, g ? g->titel : g_itemsname[w[0]]) : ""); }

static char puffer[4096];
B(entfaellt) { if (!skript_in_umstellung()) skript_abbruch("entfällt gibt es nur in umstellung"); return 0; }	/* wirkt nur in der Pruefung: abenteuer/versionen.mjs */
B(alter_wert) { return skript_alter_wert(TXT(0), n > 1 ? w[1] : 0); }
B(exakt_gleich) { (void)n; return !strcmp(skript_text_roh(w[0]), skript_text_roh(w[1])); }	/* wie geschrieben, = achtet nicht auf gross und klein */
B(format)	/* nur %s, %d, %i, %u, %c, %% mit Breite; alles andere bleibt stehen */
{
	static char anzeige[sizeof(puffer)]; int roh;
	for (roh = 0; roh < 2; roh++) {
	const char *v = roh ? skript_text_roh(w[0]) : TXT(0); int i = 1, k = 0;
	while (*v && k < (int)sizeof(puffer) - 600) {
		char f[16]; int l = 1;
		if (*v != '%') { puffer[k++] = *v++; continue; }
		if (v[1] == '%') { puffer[k++] = '%'; v += 2; continue; }
		while (strchr("-0123456789.l", v[l]) && v[l] && l < 12) l++;
		if (!v[l] || !strchr("sdiuc", v[l])) { puffer[k++] = *v++; continue; }
		if (i >= n) { v += l + 1; continue; }	/* zu wenige Werte: nichts einsetzen */
		memcpy(f, v, (size_t)l + 1); f[l + 1] = 0;
		if (v[l] == 's') k += snprintf(puffer + k, 600, f, roh ? skript_text_roh(w[i]) : TXT(i)); else { char *e = strchr(f, 'l'); if (e) memmove(e, e + 1, strlen(e)); k += snprintf(puffer + k, 600, f, (int)w[i]); }
		i++; v += l + 1;
	}
	puffer[k] = 0; if (!roh) memcpy(anzeige, puffer, (size_t)k + 1);
	}
	return skript_text_paar(anzeige, puffer);
}

/* Fenster: in der Breite des Abenteuers (textbreite), aber breiter, wenn der Text sonst nicht auf den Bildschirm passt. In eigenstaendigen
 * Abenteuern schon dann, wenn er hoeher als zehn Zeilen wuerde oder eine Antwort umbraeche */
static int zeilen(const char *t, int breite)
{
	static char k[4200]; int l; const int davor = g_textline_maxlen;
	if (!t || !*t) return 0;
	snprintf(k, sizeof(k), "%s", t); g_textline_maxlen = breite * 32 + 32 - 8; l = GUI_count_lines(k); g_textline_maxlen = davor; return l;	/* GUI_count_lines() setzt Umbrueche in den Text */
}
static int fensterbreite(const char *text, int n, const int32_t *antworten_)	/* Ergebnis: die bisherige Breite */
{
	const int davor = g_textbox_width, eigen = abenteuer_eigenstaendig(); int i;
	for (; g_textbox_width < 9; g_textbox_width++) {
		const int z = zeilen(text, g_textbox_width); int lang = 0;
		for (i = 0; eigen && antworten_ && i < n && !lang; i++) lang = zeilen(skript_text(antworten_[i]), g_textbox_width - 1) > 1;
		if (z + n <= 22 && !lang && !(eigen && z > 10 && g_textbox_width < 7)) break;
	}
	skript_bedient(); return davor;
}
/* Den Fenstern nur Kopien geben: sie schreiben ihre Umbrueche in den Text, danach waere er nicht mehr = dem Text im Skript */
static char *kopie_fuers_fenster(int platz, const char *t)
{
	static char *k[24]; size_t l; if (!t) return NULL;
	l = strlen(t) + 1; if (!(k[platz] = realloc(k[platz], l))) abort();
	return memcpy(k[platz], t, l);
}
#define KOPIE(i) kopie_fuers_fenster(20 + (i), TXT0(i))
B(ausgabe) { const int b = fensterbreite(TXT0(0), 0, NULL); GUI_output(KOPIE(0)); g_textbox_width = b; return 0; }
B(janein) { const int b = fensterbreite(TXT(0), 2, NULL), r = GUI_bool(kopie_fuers_fenster(20, TXT(0))); g_textbox_width = b; return r; }
B(eingabe) { const int b = fensterbreite(TXT(0), 1, NULL), r = GUI_input(kopie_fuers_fenster(20, TXT(0)), w[1]); g_textbox_width = b; return r; }

static char *antwort[20];
static int antworten(int n, const int32_t *w) { int i; for (i = 0; i < 20; i++) antwort[i] = kopie_fuers_fenster(i, i < n ? TXT(i) : ""); return n > 20 ? 20 : n; }
#define ANTWORTEN antwort[0], antwort[1], antwort[2], antwort[3], antwort[4], antwort[5], antwort[6], antwort[7], antwort[8], antwort[9], \
	antwort[10], antwort[11], antwort[12], antwort[13], antwort[14], antwort[15], antwort[16], antwort[17], antwort[18], antwort[19]
B(frage) { const int k = antworten(n - 1, w + 1), b = fensterbreite(TXT0(0), k, w + 1), r = GUI_radio(KOPIE(0), k, ANTWORTEN); g_textbox_width = b; return r; }
B(frage_pflicht) { int32_t a; do a = bf_frage(n, w); while (a == -1); return a; }
B(frage_n) { antworten(n - 2, w + 2); return GUI_radio(KOPIE(0), w[1], ANTWORTEN); }
B(dialog) { const int k = antworten(n - 3, w + 3); skript_bedient(); return GUI_dialogbox(w[0] ? (unsigned char *)g_dtp2 : NULL, KOPIE(1), KOPIE(2), k, ANTWORTEN); }
B(dialog_pflicht) { int32_t a; do a = bf_dialog(n, w); while (a == -1); return a; }
B(dialog_n) { antworten(n - 4, w + 4); return GUI_dialogbox(w[0] ? (unsigned char *)g_dtp2 : NULL, KOPIE(1), KOPIE(2), w[3], ANTWORTEN); }

/* ---------- Zufall, Rechnen ---------- */
B(wuerfle) { if (w[1] < 1) { skript_abbruch("einen Würfel mit 0 Seiten gibt es nicht"); return 0; } return dice_roll(w[0], w[1], 0); }
B(probenlog) {
#if FIX_PROBENLOG
	int p[16], i; for (i = 0; i < 16; i++) p[i] = i + 2 < n ? w[i + 2] : 0; fix_probenlog(w[0], w[1] < 0 ? NULL : get_hero(w[1])->alias, n - 2, p);
#endif
	return 0;
}
B(gunstlog) {
#if FIX_PROBENLOG
	fix_plog_gunst(w[0], w[1], w[2]);
#endif
	return 0;
}
B(betrag) { return w[0] < 0 ? -w[0] : w[0]; }
B(stunden) { return HOURS(w[0]); }
B(minuten) { return MINUTES(w[0]); }
B(tage) { return DAYS(w[0]); }
B(stunde) { return gs_day_timer / HOURS(1); }
/* 365 Tage im Jahr: nach zwoelf Monaten zu 30 Tagen zaehlt das Spiel die Namenlosen Tage -5 bis -1 im Monat 13 */
B(heute) { return gs_year * 365 + (gs_day_of_month < 0 ? 365 + gs_day_of_month : (gs_month - 1) * 30 + gs_day_of_month - 1); }
B(umkehren)
{
	if (!gs_show_travel_map || !g_traveling) { skript_abbruch("umkehren geht nur unterwegs auf einem Weg"); return 0; }
	if (gs_journey_direction == JOURNEY_DIRECTION_FORWARD) gs_journey_direction = JOURNEY_DIRECTION_CHANGE_TO_BACKWARD;
	else if (gs_journey_direction == JOURNEY_DIRECTION_BACKWARD) gs_journey_direction = JOURNEY_DIRECTION_CHANGE_TO_FORWARD;
	return 0;
}
B(feld) { return DNG_POS(w[0], w[1], w[2]) + (n > 3 ? w[3] << 4 : 0); }
B(stadtort) { return TOWN_POS(w[0], w[1]); }
B(und_bits) { return w[0] & w[1]; }
B(oder_bits) { return w[0] | w[1]; }
B(xor_bits) { return w[0] ^ w[1]; }

/* ---------- Helden, Gegenstaende ---------- */
B(eigenschaft_aendern)
{
	const int platz = get_free_mod_slot();
	if (w[1] < 0 || w[1] > 13) { skript_abbruch("diese Eigenschaft gibt es nicht"); return 0; }
	set_mod_slot(platz, w[3], (uint8_t *)&get_hero(w[0])->attrib[w[1]].current, (signed char)w[2], (signed char)w[0]); return 0;
}
B(gehoert_zur_gruppe) { const struct struct_hero *const h = get_hero(w[0]); return h->typus != HERO_TYPE_NONE && h->group_id == w[1]; }
B(kann_zaubern) { return get_hero(w[0])->typus >= HERO_TYPE_HEXE; }	/* die Typen ab Hexe zaubern, siehe common.h */
B(lebt_in_gruppe) { const struct struct_hero *h; if (w[0] < 0 || w[0] > 6) return 0; h = get_hero(w[0]); return h->typus && h->group_id == gs_active_group_id && !h->flags.dead; }
B(gib) { return give_new_item_to_group(w[0], 1, n > 1 ? w[1] : 1); }

/* Lager am Weg wie TRV_found_camp_place() der Schicksalsklinge, ohne Frage: die stellt das Skript selbst */
B(rastplatz)
{
	const signed int x = g_basepos_x, y = g_basepos_y, karte = gs_show_travel_map;
	g_basepos_x = g_basepos_y = 0; gs_show_travel_map = 0;
	g_wildcamp_sleep_quality = g_replenish_stocks_mod = g_gather_herbs_mod = 0;
	if (w[0] == 1) g_replenish_stocks_mod = -3; else if (w[0] == 2) g_gather_herbs_mod = -3;
	g_good_camp_place = 1; gs_town_loc_type = LOCTYPE_WILDCAMP;
	do_location();
	gs_town_loc_type = g_good_camp_place = LOCTYPE_NONE;
	g_wildcamp_sleep_quality = g_replenish_stocks_mod = g_gather_herbs_mod = 0;
	g_request_refresh = 2; gs_show_travel_map = (uint8_t)karte; g_basepos_x = x; g_basepos_y = y;
	return 0;
}

/* Eigene Begleiter: Platz 7, Datei und Nummer der Vorlage (ARCHIVE_FILE_NPCS + 0 bis 5). Beim ersten Mal kommen
 * die eigenen Werte darueber. Geht er und kommt wieder, laedt add_npc() ihn so, wie er ging */
static int ist_begleiter(const struct skript_begleiter *b) { const struct struct_hero *h = get_hero(6); return h->typus != HERO_TYPE_NONE && !strncmp(h->name, b->titel, 15); }
B(begleiter_da) { const struct skript_begleiter *b = skript_begleiter(w[0]); return b && ist_begleiter(b); }
B(begleiter_kommt)
{
	const struct skript_begleiter *b = skript_begleiter(w[0]); struct struct_hero *h = get_hero(6); int i;
	if (!b) { skript_abbruch("diesen Begleiter gibt es nicht"); return 0; }
	if (h->typus != HERO_TYPE_NONE) return 0;
	load_in_head(b->gesicht);	/* add_npc() nimmt das Bild aus g_dtp2 */
	add_npc(ARCHIVE_FILE_NPCS + b->vorlage);
	if (strncmp(h->name, b->titel, 15)) {	/* zum ersten Mal: eigene Werte statt der Vorlage */
		memset(h->name, 0, sizeof(h->name)); strncpy(h->name, b->titel, sizeof(h->name) - 1); memcpy(h->alias, h->name, sizeof(h->alias));	/* angezeigt wird alias */
		if (b->geschlecht >= 0) { h->sex = (signed char)b->geschlecht; h->actor_sprite_id = (signed char)(h->sex ? (h->typus + 11 > 21 ? 21 : h->typus + 11) : (h->typus > 10 ? 10 : h->typus)); }
		if (b->stufe >= 0) { h->level = (signed char)b->stufe; h->ap = 50L * (b->stufe - 1) * b->stufe; }	/* AP der Stufe (g_level_ap_tab), sonst steigt er gleich auf */
		if (b->le >= 0) h->le_max = h->le = (signed short)b->le;
		if (b->ae >= 0) h->ae_max = h->ae = (signed short)b->ae;
		for (i = 0; i < 7; i++) if (b->eigenschaft[i] >= 0) h->attrib[i].normal = h->attrib[i].current = (signed char)b->eigenschaft[i];
	}
	g_refresh_status_line = 1; draw_status_line();
	return 1;
}
B(begleiter_geht)
{
	const struct struct_hero *h = get_hero(6); int i; const struct skript_begleiter *b = NULL;
	if (h->typus == HERO_TYPE_NONE) return 0;
	for (i = 1; skript_begleiter(i); i++) if (ist_begleiter(skript_begleiter(i))) b = skript_begleiter(i);
	if (!b) { skript_abbruch("der Begleiter auf Platz 7 ist kein eigener"); return 0; }
	remove_npc(b->gesicht, 0, ARCHIVE_FILE_NPCS + b->vorlage, b->titel, TXT0(0));
	return 0;
}
B(gib_held) { return give_new_item_to_hero(get_hero(w[0]), w[1], 1, n > 2 ? w[2] : 1); }
/* Proben der ganzen Gruppe: der Reihe nach, bis es einem gelingt */
static int bereit(int i) { struct struct_hero *const h = get_hero(i); return h->typus && h->group_id == gs_active_group_id && check_hero(h); }
/* ja oder nein. Den Wert des Spiels zeigt nur das Protokoll, die Schicksalsklinge nimmt talentprobe_wert.
 * Patzer: am Wert nicht zu erkennen (Zauber und Fernkampf liefern -1, zu wenig Astralenergie -99), darum setzt ihn abenteuer_wuerfel() aus den Wuerfen */
static int32_t probenwert; static int patzer, war_patzer;
static int32_t gelungen(int32_t r) { probenwert = r; war_patzer = patzer; return r > 0; }
B(talentprobe) { patzer = 0; return gelungen(test_talent(get_hero(w[0]), w[1], (signed char)w[2])); }
B(eigenschaftsprobe) { patzer = 0; return gelungen(test_attrib(get_hero(w[0]), w[1], w[2])); }
B(zauberprobe) { patzer = 0; return gelungen(test_spell(get_hero(w[0]), w[1], (signed char)w[2])); }
B(gruppenprobe) { int i; patzer = war_patzer = 0; for (i = 0; i <= 6; i++) if (bereit(i) && gelungen(test_talent(get_hero(i), w[0], (signed char)w[1]))) return i; return -1; }
B(gruppenprobe_eigenschaft) { int i; patzer = war_patzer = 0; for (i = 0; i <= 6; i++) if (bereit(i) && gelungen(test_attrib(get_hero(i), w[0], w[1]))) return i; return -1; }
B(war_patzer) { return war_patzer; }
void skript_patzer(int p) { patzer = p; }	/* fuer Tests, die das Ergebnis der Proben festlegen */
B(bester_held) { int i, b = -1; for (i = 0; i <= 6; i++) if (bereit(i) && (b < 0 || get_hero(i)->talents[w[0]] > get_hero(b)->talents[w[0]])) b = i; return b; }
static int traegt(int32_t i) { return bf_lebt_in_gruppe(1, &i); }
static int stueck(int i, int k, int32_t ding) { const struct inventory *const p = &get_hero(i)->inventory[k]; return !ding || p->item_id != ding ? 0 : g_itemsdat[ding].flags.stackable ? p->quantity : 1; }
B(anzahl_held) { int k, s = 0; for (k = 0; k < NR_HERO_INVENTORY_SLOTS; k++) s += stueck(w[0], k, w[1]); return s; }
B(anzahl_gruppe) { int i, s = 0; for (i = 0; i <= 6; i++) if (traegt(i)) { const int32_t z[2] = { i, w[0] }; s += bf_anzahl_held(2, z); } return s; }
/* Abgeben: erst zaehlen, dann nehmen. Was das Spiel nicht hergeben will, gilt als nicht da */
B(nimm_gruppe)
{
	int rest = n > 1 ? w[1] : 1, i, k;
	if (w[0] <= 0 || g_itemsdat[w[0]].flags.undroppable || bf_anzahl_gruppe(1, w) < rest) return 0;
	for (i = 0; i <= 6; i++) for (k = 0; k < NR_HERO_INVENTORY_SLOTS && rest > 0; k++) if (traegt(i)) {
		int m = stueck(i, k, w[0]); if (m > rest) m = rest;
		if (m) { drop_item(get_hero(i), k, m); rest -= m; }
	}
	return 1;
}
B(nimm_held)
{
	int rest = n > 2 ? w[2] : 1, k;
	if (w[1] <= 0 || g_itemsdat[w[1]].flags.undroppable || bf_anzahl_held(2, w) < rest) return 0;
	for (k = 0; k < NR_HERO_INVENTORY_SLOTS && rest > 0; k++) { int m = stueck(w[0], k, w[1]); if (m > rest) m = rest; if (m) { drop_item(get_hero(w[0]), k, m); rest -= m; } }
	return 1;
}
B(nimm_vom_platz)
{
	if (w[1] == -1) return 0;	/* platz_von(): nicht dabei */
	if (w[1] < 0 || w[1] >= NR_HERO_INVENTORY_SLOTS) { skript_abbruch("nimm_vom_platz: die Plätze eines Helden heißen plätze.kopf bis plätze.rucksack_16, 0 bis 22"); return 0; }
	{ const struct inventory *const p = &get_hero(w[0])->inventory[w[1]]; return p->item_id ? drop_item(get_hero(w[0]), w[1], n > 2 ? w[2] : g_itemsdat[p->item_id].flags.stackable ? p->quantity : 1) : 0; }
}
B(bezahle) { if (w[0] < 0 || get_party_money() < w[0]) return 0; add_party_money(-w[0]); return 1; }
B(dukaten) { return w[0] * 100; }
B(silber) { return w[0] * 10; }
/* Suchen unterwegs, wie an den Plaetzen am Wegrand des Originals */
B(kraeuter_suchen)
{
	int held, dauer; const int schirm = g_special_screen;
	g_talented_hero_pos = get_talented_hero_pos(TA_PFLANZENKUNDE); held = select_hero_ok(get_ttx(326)); if (held < 0) return 0;
	dauer = GUI_input(get_ttx(327), 1); if (dauer <= 0) return 0;
	g_special_screen = 1; g_gather_herbs_special = n > 1 ? w[1] : -1; gather_herbs(get_hero(held), dauer - 1, w[0]); g_gather_herbs_special = -1; g_special_screen = schirm; return 0;
}
B(vorraete_suchen)
{
	int i; for (i = 0; i <= 6; i++) g_wildcamp_replstatus[i] = g_wildcamp_herbstatus[i] = g_wildcamp_magicstatus[i] = g_wildcamp_guardstatus[i] = 0;
	replenish_stocks(w[0], 0); return 0;
}
B(auskunft_bekannt) { update_informer_cond(w[0]); return 0; }

/* ---------- Truhen ---------- */
/* Inhalt eines eigenen Abenteuers: zwei Bytes je Gegenstand, 0xffff am Ende. Wie loot_simple_chest() (seg092.c), aber mit beliebig vielen:
 * ab 21 Gegenstaenden je 19 und WEITER. Was die Gruppe nimmt, verschwindet aus der Liste */
void skript_truhe_leeren(uint16_t *liste, char *voll, char *leer)
{
	static char weiter[] = "WEITER ..."; char namen[20][30], *z[20]; const int tw = g_textbox_width; int n, k, i, ab = 0, wahl;
	g_textbox_width = 7;
	for (;;) {
		for (n = 0; liste[n] != 0xffff; n++) { }
		if (!n) { GUI_output(leer); break; }
		if (ab >= n) ab = 0;
		for (k = 0, i = ab; i < n && k < (n > 20 ? 19 : 20); i++, k++) { strncpy(namen[k], GUI_name_inflect(INFLECT_GENDER_UNSPECIFIED | INFLECT_SINGULAR | INFLECT_1ST_CASE, g_itemsname[liste[i]]), 29); namen[k][29] = 0; z[k] = namen[k]; }
		if (n > 20) z[k++] = weiter;
		for (i = k; i < 20; i++) z[i] = NULL;
		wahl = GUI_radio(voll, (signed char)k, z[0], z[1], z[2], z[3], z[4], z[5], z[6], z[7], z[8], z[9], z[10], z[11], z[12], z[13], z[14], z[15], z[16], z[17], z[18], z[19]) - 1;
		if (wahl < 0) break;
		if (n > 20 && wahl == k - 1) { ab += 19; continue; }
		if (!give_new_item_to_group(liste[ab + wahl], 1, 1)) break;
		for (i = ab + wahl; liste[i] != 0xffff; i++) liste[i] = liste[i + 1];
	}
	g_textbox_width = tw;
}
static struct struct_chest kiste;	/* nur fuer die Anzeige des Inhalts */
B(beute)
{
	uint16_t *const l = skript_inhalt_zeiger(w[0]); uint8_t *p;
	if (l) { skript_truhe_leeren(l, get_ttx(521), get_ttx(522)); return 0; }	/* "MIT EINEM LEISEN KLICKEN ... ENTHAELT", "DIE TRUHE IST LEER!" */
	if ((p = skript_merker_zeiger(w[0]))) { kiste.loot.content = p; loot_simple_chest(&kiste); }
	return 0;
}
B(beute_text)
{
	uint16_t *const l = skript_inhalt_zeiger(w[0]); uint8_t *p;
	if (l) { skript_truhe_leeren(l, TXT(1), TXT(2)); return 0; }
	if ((p = skript_merker_zeiger(w[0]))) { kiste.loot.content = p; loot_chest(&kiste, TXT(1), TXT(2)); }
	return 0;
}

static struct struct_chest *laufende(void) { if (!skript_truhe_jetzt) skript_abbruch("hier ist keine Truhe offen"); return skript_truhe_jetzt; }
B(truhe_waehle) { skript_truhe_jetzt = skript_truhe_suchen(w[0], w[1]); if (!skript_truhe_jetzt) skript_abbruch("diese Truhe gibt es nicht"); return 0; }
B(truhe_beute) { struct struct_chest *t = laufende(); if (t && t->loot.func) t->loot.func(t); return 0; }
B(truhe_falle) { struct struct_chest *t = laufende(); if (t && t->trap) t->trap(); return 0; }
B(truhe_hat_falle) { struct struct_chest *t = laufende(); return t && t->trap; }
B(truhe_schloss) { struct struct_chest *t = laufende(); if (t) use_lockpicks_on_chest(t); return 0; }
B(truhe_schluessel) { struct struct_chest *t = laufende(); if (t) use_key_on_chest(t); return 0; }
B(platz_von) { return w[0] == -1 ? -1 : inv_slot_of_item(get_hero(w[0]), w[1]); }
/* Schuss- und Wurfwaffen (Waffenart 7 und 8) haben keine eigenen Werte: wie im Original zaehlt, was im Helden dahinter steht */
static int32_t kampfwert(int32_t held, size_t liste)
{
	const struct struct_hero *const h = get_hero(held);
	return ((const signed char *)h)[(int)liste + h->weapon_type];
}
B(at_waffe) { return kampfwert(w[0], offsetof(struct struct_hero, at_talent_bonus)); }
B(pa_waffe) { return kampfwert(w[0], offsetof(struct struct_hero, pa_talent_bonus)); }
/* Das Spiel will eine Liste aus Bytes, Variablen des Skripts sind groesser: dann ueber eine Kopie */
B(beute_menge)
{
	const struct skript_merker *const k = skript_merker(w[0] & 4095); uint8_t kopie[64]; int i;
	if (k->groesse == 1) { uint8_t *p = skript_merker_zeiger(w[0]); if (p) loot_multi_chest(p, TXT(1)); return 0; }
	for (i = 0; i < k->anzahl && i < 64; i++) kopie[i] = (uint8_t)skript_merker_wert(w[0], i);
	if (i < 3 || i == 64) { skript_abbruch("diese Liste passt nicht als Beute"); return 0; }
	loot_multi_chest(kopie, TXT(1));
	while (i--) skript_merker_setze(w[0], i, kopie[i]);
	return 0;
}
B(leiche)
{
	struct struct_chest *t = laufende(); uint8_t *p = skript_merker_zeiger(w[1]);
	if (!t || !p) return 0;
#if FIX_PROBENLOG
	fix_loot_corpse(t, TXT(0), (int8_t *)p);
#else
	loot_corpse(t, TXT(0), (int8_t *)p);
#endif
	return 0;
}

/* ---------- Bild, Gruppe und Karte ---------- */
B(bild) { if (!abenteuer_ortsbild_gibt_es(w[0])) return 0; load_ani(w[0]); draw_main_screen(); init_ani(0); return 0; }
B(bild_ende) { disable_ani(); g_request_refresh = 1; return 0; }
B(musik)	/* nur die Musikstuecke, eine andere Datei aus einer Variablen bliebe still oder braeche ab */
{
	switch (w[0]) {
	case ARCHIVE_FILE_THORWAL_XMI: case ARCHIVE_FILE_SUMMARY_XMI: case ARCHIVE_FILE_TEMPLE_XMI: case ARCHIVE_FILE_TERMS_XMI:
	case ARCHIVE_FILE_SMITH_XMI: case ARCHIVE_FILE_INN_XMI: case ARCHIVE_FILE_HEALER_XMI: case ARCHIVE_FILE_CAMP_XMI:
	case ARCHIVE_FILE_VICTORY_XMI: case ARCHIVE_FILE_DUNGEON_XMI: case ARCHIVE_FILE_COMBAT_XMI: case ARCHIVE_FILE_OUTRO_XMI:
		set_audio_track(w[0]); break;
	}
	return 0;
}
B(versetze) { gs_x = w[0]; gs_y = w[1]; gs_viewdir = w[2]; DNG_update_pos(); return 0; }
/* Wie versetze, aber auf jede Ebene: so lassen sich Raeume auf eigene Ebenen legen und per Skript verbinden */
B(springe)
{
	const int e = (w[0] >> 12) & 15, x = (w[0] >> 8) & 15, y = w[0] & 15;
	if (!gs_dungeon_id) { skript_abbruch("springe geht nur im Dungeon"); return 0; }
	if (w[0] < 0 || w[0] > 0xffff || w[1] < 0 || w[1] > 3) { skript_abbruch("springe: dieses Feld oder diese Blickrichtung gibt es nicht"); return 0; }
	if (g_dng_loaded_dungeon_id != gs_dungeon_id || g_area_prepared != AREA_TYPE_DUNGEON) {	/* gleich nach dungeon_betreten: noch nichts geladen, das Spiel zeichnet beim Vorbereiten */
		gs_dungeon_level = e; gs_x = x; gs_y = y; gs_viewdir = w[1]; return 0;
	}
	if (e != gs_dungeon_level) { g_dng_level_changed = 1; gs_dungeon_level = e; load_area_description(1); }
	gs_x = x; gs_y = y; gs_viewdir = w[1]; DNG_update_pos(); return 0;
}
/* Woher kam die Gruppe? h[0]: 1 = Stadt, 2 = Kreuzung, 3 = unterwegs. h[1] Ort, dann Feld und Blick davor. Auf der Landkarte betritt sie ihn erst, wenn die Reise so weit ist */
B(dungeon_betreten)
{
	int32_t *const h = skript_herkunft(); const int haus = skript_laufend() == EV_gebaeude;
	if (h && !gs_dungeon_id) {
		h[0] = skript_laufend() == EV_kreuzung_ankunft ? 2 : gs_show_travel_map ? 3 : 1; h[1] = gs_town_id;
		h[2] = haus ? gs_x_bak : gs_x; h[3] = haus ? gs_y_bak : gs_y; h[4] = haus ? REVERSE_VIEWDIR(gs_viewdir) : gs_viewdir;
	}
	if (gs_show_travel_map) gs_travel_detour = w[0]; else DNG_enter_dungeon(w[0]);
	return 0;
}
B(auf_karte)
{
	if (!skript_ort(w[0])) { skript_abbruch("auf_karte: das ist kein eigener Ort"); return 0; }
	gs_town_typeindex = w[0]; gs_current_signpost_typeindex = 1; gs_town_id = gs_town_loc_type = 0; gs_show_travel_map = 1; return 0;
}
B(versetze_stadt) { if (n < 4) { const int32_t z[4] = { w[0], w[1] >> 8 & 255, w[1] & 255, w[2] }; return bf_versetze_stadt(4, z); }	/* ort, feld mit Namen, blick */
	gs_town_id = w[0]; gs_x = w[1]; gs_y = w[2]; gs_viewdir = w[3]; gs_town_loc_type = LOCTYPE_NONE; g_fading_state = 3; return 0; }
static void in_die_stadt(int ort, int x, int y, int blick) { const int32_t z[4] = { ort, x, y, blick & 3 }; bf_versetze_stadt(4, z); gs_x_bak = gs_x; gs_y_bak = gs_y; }	/* dort gilt keine Stelle noch einmal */
B(dungeon_verlassen)
{
	int32_t *const h = skript_herkunft(); const int art = h ? h[0] : 0, zurueck = gs_journey_direction == JOURNEY_DIRECTION_BACKWARD; int32_t ziel;
	if (h && !gs_dungeon_id) return 0;
	leave_dungeon(); if (!art) return 0;
	h[0] = 0; ziel = art != 3 || zurueck ? h[1] : gs_journey_destination_town_id;
	if (art == 2 || (art == 3 && skript_ort(ziel) && skript_ort(ziel)->kreuzung)) return bf_auf_karte(1, &ziel);
	if (art == 1 || zurueck) in_die_stadt(ziel, h[2], h[3], h[4] + (art == 3 ? 2 : 0));
	else in_die_stadt(gs_travel_destination_town_id, gs_travel_destination_x, gs_travel_destination_y, gs_travel_destination_viewdir + 2);
	return 0;
}
B(abenteuer_ende) { if (n && w[0]) bf_ausgabe(1, w);
	switch (abenteuer_uebergeben()) {
	case 1: abenteuer_heimkehr(); break;	/* sonst laese sie die Gruppe eines frueheren Durchgangs */
	case -1: GUI_output((char*)"DIE HELDEN LASSEN SICH NICHT F\x9aR ANDERE ABENTEUER AUFHEBEN. IST DIE PLATTE VOLL?");
	}
	g_game_state = GAME_STATE_OUTRO; skript_ende(); return 0; }
B(flucht_nach) { int i; for (i = 0; i < 4; i++) g_fig_escape_position[i] = w[0]; return 0; }
static uint8_t *kartenplatz(int32_t x, int32_t y) { if (x < 0 || x > 15 || y < 0 || y > 15) { skript_abbruch("dieses Kartenfeld gibt es nicht"); return NULL; } return &g_dng_map[y * 16 + x]; }
/* statt x, y auch ein Feld (Name aus felder oder feld()): es muss auf der Ebene liegen, auf der die Gruppe steht, denn nur deren Karte ist geladen */
static uint8_t *kartenplatz_feld(int32_t f)
{
	if (f < 0 || f > 0xffff) { skript_abbruch("dieses Kartenfeld gibt es nicht"); return NULL; }
	if ((f >> 12 & 15) != gs_dungeon_level) { skript_abbruch("kartenfeld: das Feld liegt auf einer anderen Ebene als die Gruppe"); return NULL; }
	return kartenplatz(f >> 8 & 15, f & 15);
}
B(kartenfeld) { const uint8_t *p = n < 2 ? kartenplatz_feld(w[0]) : kartenplatz(w[0], w[1]); return p ? *p >> 4 : 0; }
B(kartenfeld_setze)
{
	if (n < 3) { uint8_t *p = kartenplatz_feld(w[0]); if (p) *p = (uint8_t)(w[1] << 4 | (*p & 15)); return 0; }
	{ uint8_t *p = kartenplatz(w[0], w[1]); if (p) *p = (uint8_t)(w[2] << 4 | (n > 3 ? w[3] & 15 : *p & 15)); }
	return 0;
}

/* ---------- Protokoll fuer das Log (skript.h) ---------- */
int skript_protokoll_an(void) { static int an = -1; if (an < 0) an = getenv("DSA_PROTOKOLL") && *getenv("DSA_PROTOKOLL") && !getenv("DSA_PRUEFEN"); return an; }
void skript_protokoll(const char *datei, int zeile, const char *format, ...)
{
	va_list a; if (!skript_protokoll_an()) return;
	if (datei) fprintf(stderr, "Protokoll: %s:%d  ", datei, zeile); else fputs("Protokoll: ", stderr);	/* ohne Stelle: was das Spiel selbst tut, etwa ein Kampf aus der Karte */ va_start(a, format); vfprintf(stderr, format, a); va_end(a); fputc('\n', stderr); fflush(stderr);
}
void skript_protokoll_text(char *ziel, size_t platz, const char *t)	/* Zeichen des Spiels (DOS) nach UTF-8, Zeilenwechsel als Leerzeichen, hoechstens 60 Zeichen */
{
	size_t n = 0; int k = 0; char ohne[300];
	if (t && t[0] == '<' && strlen(t) < sizeof(ohne) && t[strlen(t) - 1] == '>' && !strchr(t + 1, '<')) { snprintf(ohne, sizeof(ohne), "%.*s", (int)strlen(t) - 2, t + 1); t = ohne; }	/* ganz in Anfuehrungszeichen: die setzt das Protokoll selbst */
	for (; t && *t && k < 60 && n + 4 < platz; t++, k++) {
		const unsigned char c = (unsigned char)*t; const char *u = c == 0x84 ? "ä" : c == 0x94 ? "ö" : c == 0x81 ? "ü" : c == 0x8e ? "Ä" : c == 0x99 ? "Ö" : c == 0x9a ? "Ü" : c == 0xe1 ? "ß" : c == 0x82 ? "é" : NULL;
		if (!u && c == '<') u = "„"; else if (!u && c == '>') u = "“";	/* so stehen Anfuehrungszeichen in den Texten des Spiels */
		if (u) { memcpy(ziel + n, u, strlen(u)); n += strlen(u); } else ziel[n++] = c < 32 || c >= 0x80 ? ' ' : (char)c;
	}
	if (t && *t && n + 4 < platz) { memcpy(ziel + n, "…", 3); n += 3; }
	ziel[n] = 0;
}
static const char *wertname(char art, int32_t w)	/* "schloesser" fuer ein Talent, "amulett_einfach" fuer einen Gegenstand, sonst NULL */
{
	const struct skript_angabeart *a; const struct skript_name *s; size_t l;
	for (a = skript_angabearten; a->art && a->art != art; a++) { }
	if (!a->art) return NULL;
	if (art == 'g' && skript_gegenstand(w)) return skript_gegenstand(w)->name + 13;
	l = strlen(a->vorsatz);
	for (s = skript_namen; s->name; s++) if (s->wert == w && !strncmp(s->name, a->vorsatz, l) && s->name[l] == '.') return s->name + l + 1;
	return NULL;
}
static const char *const PROTOKOLL_BEFEHLE[] = { "janein", "eingabe", "frage", "frage_pflicht", "frage_n", "dialog", "dialog_pflicht", "dialog_n", "dialog_kurz",
	"talentprobe", "eigenschaftsprobe", "zauberprobe", "talentprobe_wert", "eigenschaftsprobe_wert", "zauberprobe_wert", "zauberprobe_gruppe", "gruppenprobe", "gruppenprobe_eigenschaft", "kampf", "schaden", "schaden_gruppe",
	"ap", "ap_jeder", "ap_verteilt", "ap_verlust", "begleiter_kommt", "begleiter_geht", "begleiter_dazu", "gib", "gib_held", "nimm_held", "nimm_vom_platz", "nimm_gruppe", "gib_geld", "bezahle",
	"versetze", "versetze_stadt", "dungeon_aus", "abenteuer_ende", NULL };
void skript_protokoll_befehl(int befehl, int n, const int32_t *w, int32_t r, const char *datei, int zeile)
{
	static signed char gewaehlt[1024]; const struct skript_befehl *const k = &skript_befehle[befehl]; const char *m = k->muster, *const name = k->name;
	char z[700], t[200]; size_t l; int i, j, antwort = -1;
	if (!skript_protokoll_an() || befehl >= 1024) return;
	if (!gewaehlt[befehl]) { gewaehlt[befehl] = -1; for (i = 0; PROTOKOLL_BEFEHLE[i]; i++) if (!strcmp(name, PROTOKOLL_BEFEHLE[i])) gewaehlt[befehl] = 1; }
	if (gewaehlt[befehl] < 0) return;
	snprintf(z, sizeof(z), "%s", strcmp(name, "nimm_vom_platz") ? name : "nimm_held"); l = strlen(z);
	for (i = j = 0; i < n && l + 80 < sizeof(z); i++) {	/* Angaben: Held mit Namen, Text in Anfuehrungszeichen, feste Namen ohne Vorsatz */
		const char mu = m && m[j] && m[j] != '*' ? m[j] : 0, ar = k->arten && k->arten[i] ? k->arten[i] : '-'; const char *nm;
		while (m && m[j] == '?') j++;
		if (m && m[j] && m[j] != '*') j++;
		if (!strncmp(name, "frage", 5) || !strncmp(name, "dialog", 6)) {	/* nur die Frage, die Antworten stehen beim Ergebnis */
			if (i == (name[0] == 'd' ? 2 : 0) && w[i] >= SKRIPT_TEXT) { skript_protokoll_text(t, 50, skript_text(w[i])); l += (size_t)snprintf(z + l, sizeof(z) - l, " „%s“", t); }
			continue;
		}
		if (w[i] >= SKRIPT_TEXT) { skript_protokoll_text(t, 80, skript_text(w[i])); l += (size_t)snprintf(z + l, sizeof(z) - l, "%s„%s“", i ? ", " : " ", t); }
		else if ((mu == 'h' || mu == 'H') && w[i] >= 0 && w[i] <= 6) { skript_protokoll_text(t, 60, get_hero(w[i])->alias); l += (size_t)snprintf(z + l, sizeof(z) - l, "%s%s", i ? ", " : " ", t); }
		else if ((nm = wertname(ar, w[i]))) l += (size_t)snprintf(z + l, sizeof(z) - l, "%s%s", i ? ", " : " ", nm);
		else l += (size_t)snprintf(z + l, sizeof(z) - l, "%s%d", i ? ", " : " ", (int)w[i]);
	}
	/* Ergebnis in Worten */
	if (!strcmp(name, "frage") || !strcmp(name, "frage_pflicht")) antwort = r;
	else if (!strcmp(name, "frage_n")) antwort = r >= 1 ? r + 1 : -1;
	else if (!strcmp(name, "dialog") || !strcmp(name, "dialog_pflicht") || !strcmp(name, "dialog_kurz")) antwort = r >= 1 ? r + 2 : -1;
	else if (!strcmp(name, "dialog_n")) antwort = r >= 1 ? r + 3 : -1;
	if (antwort >= 1 && antwort < n && w[antwort] >= SKRIPT_TEXT) { skript_protokoll_text(t, 80, skript_text(w[antwort])); snprintf(z + l, sizeof(z) - l, " → %d „%s“", (int)r, t); }
	else if (!strncmp(name, "frage", 5) || !strncmp(name, "dialog", 6)) snprintf(z + l, sizeof(z) - l, " → %s", r < 1 ? "keine Antwort" : "?");
	else if (!strcmp(name, "janein")) snprintf(z + l, sizeof(z) - l, " → %s", r ? "ja" : "nein");
	else if (!strcmp(name, "eingabe")) { skript_protokoll_text(t, 80, g_text_input_buf); snprintf(z + l, sizeof(z) - l, " → „%s“", t); }
	else if (!strncmp(name, "gruppenprobe", 12) || !strcmp(name, "zauberprobe_gruppe")) { if (r >= 0 && r <= 6) { skript_protokoll_text(t, 60, get_hero(r)->alias); snprintf(z + l, sizeof(z) - l, " → gelungen: %s", t); } else snprintf(z + l, sizeof(z) - l, " → niemandem gelungen"); }
	else if (strstr(name, "probe")) snprintf(z + l, sizeof(z) - l, " → %s (%d)", r > 0 ? "gelungen" : (strstr(name, "_wert") ? r == -99 : war_patzer) ? "Patzer" : "misslungen", (int)(strstr(name, "_wert") ? r : probenwert));
	else if (!strcmp(name, "kampf")) snprintf(z + l, sizeof(z) - l, " → %s (%d)", r == 0 ? "gewonnen" : r == 1 ? "verloren" : r == 2 ? "geflohen" : "Ende", (int)r);
	skript_protokoll(datei, zeile, "%s", z);
}
const char *skript_protokoll_monster(int id)	/* Name eines Monsters ohne monster., auch eines eigenen */
{
	static char z[40]; const struct skript_name *s; const struct skript_monster *const m = skript_monster(id);
	if (m) return m->name + 8;
	for (s = skript_namen; s->name; s++) if (s->wert == id && !strncmp(s->name, "monster.", 8)) return s->name + 8;
	snprintf(z, sizeof(z), "%d", id); return z;
}

/* Wuerfe des Spiels im Protokoll, aus den Zeilen des Probenlogs (fix_probenlog, Bedeutung der Werte dort) */
static const char *pname(const char *dos) { static char z[2][80]; static int k; k ^= 1; skript_protokoll_text(z[k], sizeof(z[k]), dos ? dos : "?"); return z[k]; }
static const char *tname(const char *t) { return t ? t : "?"; }	/* Namen von Talenten und Zaubern stehen schon in UTF-8 im Programm */
static const char *pergebnis(int e) { return e == -99 ? "Patzer" : e > 0 ? "gelungen" : "misslungen"; }
static const char *kurz(int a) { static const char *const K[] = { "MU", "KL", "CH", "FF", "GE", "IN", "KK", "AG", "HA", "RA", "GG", "TA", "NG", "JZ" }; return a >= 0 && a < 14 ? K[a] : "?"; }
void abenteuer_wuerfel(int art, const char *name, int n, const int *w)
{
	static char vorher[160];	/* Talent- oder Zauberprobe: die Wuerfe folgen in der Dreifachprobe */
	char z[300]; size_t l = 0; int i;
	if ((art == 1 && n >= 5 && w[4] == -99) || (art == 3 && n >= 11 && w[10] == -99) || (art == 4 && n >= 6 && w[3] == 1 && w[5] == -1)) patzer = 1;
	if (!skript_protokoll_an()) return;
	if (art == 4 && n >= 6 && w[3] == 0) { snprintf(vorher, sizeof(vorher), "%s Talentprobe %s (TaW %d, %+d)", pname(name), tname(w[0] >= 0 && w[0] < TA__END ? names_talent[w[0]] : NULL), w[1], w[2]); return; }
	if (art == 5 && n >= 3) { snprintf(vorher, sizeof(vorher), "%s Zauberprobe %s (ZfW %d, %+d)", pname(name), tname(w[0] >= 0 && w[0] < SP__END ? names_spell[w[0]] : NULL), w[1], w[2]); return; }
	if (art == 9 && n >= 5 && w[0] == 1) { skript_protokoll(NULL, 0, "Kampf %d beginnt, %d Gegner", w[1], w[4]); return; }
	if (art == 3 && n >= 11) {
		if (vorher[0]) l = (size_t)snprintf(z, sizeof(z), "%s:", vorher);
		else l = (size_t)snprintf(z, sizeof(z), "%s Probe %s/%s/%s (%+d):", pname(name), kurz(w[0]), kurz(w[1]), kurz(w[2]), w[6]);
		for (i = 0; i < 3; i++) if (w[7 + i]) l += (size_t)snprintf(z + l, sizeof(z) - l, "%s W20 %d gegen %s %d", i ? "," : "", w[7 + i], kurz(w[i]), w[3 + i]);
		snprintf(z + l, sizeof(z) - l, " → %s (%d)", pergebnis(w[10]), w[10]); vorher[0] = 0;
	} else if (art == 1 && n >= 5) snprintf(z, sizeof(z), "%s Probe %s %d (%+d): W20 %d → %s (%d)", pname(name), kurz(w[0]), w[1], w[2], w[3], pergebnis(w[4]), w[4]);
	else if (art == 4 && n >= 6) snprintf(z, sizeof(z), "%s Fernkampf %s (Wert %d, %+d): W20 %d → %s", pname(name), tname(w[0] >= 0 && w[0] < TA__END ? names_talent[w[0]] : NULL), w[1], w[2], w[4], w[5] > 0 ? "Treffer" : "daneben");
	else if ((art == 6 || art == 7) && n >= 4) {
		char wer[80], gegen[80];
		snprintf(wer, sizeof(wer), "%s", w[3] == 0 ? pname(name) : skript_protokoll_monster(w[2]));
		snprintf(gegen, sizeof(gegen), "%s", w[3] == 0 ? (w[2] < 0 ? "einen Helden" : skript_protokoll_monster(w[2])) : w[3] == 1 ? pname(name) : "einen Gegner");
		if (art == 6 && (w[3] == 3 || w[3] == 4)) snprintf(z, sizeof(z), "Kampf: %s schlägt nach dem Patzer zurück%s%s, AT %d, W20 %d → %s", w[3] == 3 ? pname(name) : skript_protokoll_monster(w[2]), w[3] == 4 ? " gegen " : "", w[3] == 4 ? pname(name) : "", w[0], w[1], w[1] <= w[0] && w[1] != 20 ? "trifft" : "daneben");	/* freier Gegenschlag, seg042.c */
		else if (art == 6 && w[3] == 2) snprintf(z, sizeof(z), "Kampf: %s greift an, AT %d, W20 %d → %s", wer, w[0], w[1], w[1] <= w[0] && w[1] != 20 ? "trifft" : "daneben");	/* das Ziel nennt die Zeile zum Schaden */
		else if (art == 6) snprintf(z, sizeof(z), "Kampf: %s greift %s an, AT %d, W20 %d → %s", wer, gegen, w[0], w[1], w[1] <= w[0] && w[1] != 20 ? "trifft" : "daneben");
		else snprintf(z, sizeof(z), "Kampf: %s pariert, PA %d, W20 %d → %s", w[3] == 0 ? (w[2] < 0 ? pname(name) : skript_protokoll_monster(w[2])) : w[3] == 1 ? pname(name) : "ein Gegner", w[0], w[1], w[1] <= w[0] && w[1] != 20 ? "gelungen" : "misslungen");
	} else if (art == 9 && n >= 17 && (w[0] == 17 || w[0] == 18)) {	/* Schaden eines Treffers, Werte siehe seg041.c */
		static const char *const SONDER17[] = { "", ", versteinert", ", nur magische Waffen wirken", ", auf LE + 1 begrenzt", ", Kukris" }, *const SONDER18[] = { "", ", versteinert", ", nur magische Waffen wirken", ", Totenkopfgürtel" };
		char ziel[80];
		if (w[14] == 2) snprintf(ziel, sizeof(ziel), "%s", skript_protokoll_monster(w[15]));
		else if (w[0] == 18 && name) snprintf(ziel, sizeof(ziel), "%s", pname(name));
		else if (w[15] >= 1 && w[15] <= 7) snprintf(ziel, sizeof(ziel), "%s", pname(get_hero(w[15] - 1)->alias));
		else snprintf(ziel, sizeof(ziel), "einen Helden");
		if (w[0] == 17) {
			l = (size_t)snprintf(z, sizeof(z), "Schaden: %s trifft %s mit %dW6%+d = %d", pname(name), ziel, w[3], w[4], w[5] + w[4]);
			if (w[6]) l += (size_t)snprintf(z + l, sizeof(z) - l, ", %s %+d", w[2] == 1 ? "Entfernung" : "KK", w[6]);
			if (w[8]) l += (size_t)snprintf(z + l, sizeof(z) - l, ", gegen diese Gegner %+d", w[8]);
			if (w[9]) l += (size_t)snprintf(z + l, sizeof(z) - l, ", Saft Kraft Monstermacht %+d", w[9]);
			if (w[11] == 1) l += (size_t)snprintf(z + l, sizeof(z) - l, ", Ecliptifactus verdoppelt");
			snprintf(z + l, sizeof(z) - l, ", RS %d%s → %d TP", w[12], w[13] >= 0 && w[13] <= 4 ? SONDER17[w[13]] : "", w[16] > 0 ? w[16] : 0);
		} else {
			l = (size_t)snprintf(z, sizeof(z), "Schaden: %s trifft %s mit %dW%d%+d = %d", skript_protokoll_monster(w[1]), ziel, w[4], w[5], w[6], w[7] + w[6]);
			if (w[8] >= 0) l += (size_t)snprintf(z + l, sizeof(z) - l, ", Fernkampf 80 %% = %d", w[8]);
			if (w[10]) l += (size_t)snprintf(z + l, sizeof(z) - l, ", %+d", w[10]);
			if (w[12]) l += (size_t)snprintf(z + l, sizeof(z) - l, ", Saft Kraft Monstermacht %+d", w[12]);
			if (w[13] == 1) l += (size_t)snprintf(z + l, sizeof(z) - l, ", Waffe zerbrochen, halbiert");
			snprintf(z + l, sizeof(z) - l, ", RS %d%s → %d TP", w[9], w[11] >= 0 && w[11] <= 3 ? SONDER18[w[11]] : "", w[16] > 0 ? w[16] : 0);
		}
	} else {
		static const char *const TYP9[24] = { NULL, "Kampfbeginn", "Überfall im Nachtlager", "Überfall beim Lagern im Dungeon", NULL, NULL, NULL, NULL, NULL,
			"Krankheitsprobe", "Gardianum", "Sturz", "Zufallsbegegnung", "Treffen unterwegs", "Regeneration im Schlaf", "Wundfieber", "Schaden durch Zauber",
			NULL, NULL, "Tür einschlagen", "Erdrutsch", "Krakenmolch", "Krankheitsverlauf", "Göttergunst" };
		const char *was = art == 8 ? "Stufenanstieg" : art == 9 && n > 0 && w[0] >= 0 && w[0] < 24 && TYP9[w[0]] ? TYP9[w[0]] : NULL;
		if (was) { l = (size_t)snprintf(z, sizeof(z), "Würfel, %s%s%s:", was, name ? ", " : "", name ? pname(name) : ""); if (art == 9) { w++; n--; } }	/* Werte wie im Probenlog, siehe die Kommentare im Spielcode */
		else l = (size_t)snprintf(z, sizeof(z), "Würfel (Art %d%s%s):", art, name ? ", " : "", name ? pname(name) : "");
		for (i = 0; i < n && l < sizeof(z) - 12; i++) l += (size_t)snprintf(z + l, sizeof(z) - l, " %d", w[i]);
	}
	skript_protokoll(NULL, 0, "%s", z);
}
void abenteuer_besiegt(int monster) { if (skript_protokoll_an()) skript_protokoll(NULL, 0, "Kampf: %s besiegt", skript_protokoll_monster((uint8_t)monster)); }
