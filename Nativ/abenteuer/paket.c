/*
 * paket.c - der Ordner eines Abenteuers: eigene Dateien, neues Spiel, Spielstaende
 *
 * Jede Datei im Ordner, die heisst wie eine Datei in SCHICK.DAT, hat Vorrang vor ihr. Staedte, Dungeons und Kaempfe: daten.c.
 * Ein eigenstaendiges Abenteuer (Zeile abenteuer "Titel" im Skript) kennt die Schicksalsklinge nicht, beginnt mit der
 * Gruppe aus START.GAM und hat seine Spielstaende in SPIELSTAND/<Ordnername>.
 */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#if defined(__EMSCRIPTEN__)
int dsa_platform_sync_savegames(void);	/* Browser: Spielstaende dauerhaft ablegen */
#endif
#if defined(_WIN32)
#include <direct.h>
#include <io.h>
#define ORDNER_NEU(p) _mkdir(p)
#define GANZER_PFAD(p, z, n) _fullpath(z, p, n)
#else
#include <limits.h>
#include <unistd.h>
#define O_BINARY 0
#define ORDNER_NEU(p) mkdir(p, 0755)
#define GANZER_PFAD(p, z, n) realpath(p, z)
#endif

#include "v302de.h"
#include "abenteuer.h"
#include "skript.h"
#include "welt.h"
#include "daten.h"
#include "pruefung.h"
#include "seg002.h"
#include "seg026.h"
#include "seg028.h"
#include "seg097.h"
#include "dsa_platform.h"
#include "common.h"

uint8_t *g_dungeon_bilder;		/* Wandbilder des Dungeons */
static char ordner[4096];		/* "" = kein Ordner */
static char wahl[4096];
static char uebergabe_pfad[4200];	/* SPIELSTAND/UEBERGABE, ganzer Pfad. Gesetzt in abenteuer_ordner() */

void abenteuer_waehlen(const char *pfad)	/* gleich ganz machen: das Spiel wechselt danach den Ordner */
{
	if (GANZER_PFAD(pfad, wahl, sizeof(wahl))) return;
	fprintf(stderr, "Abenteuer nicht gefunden: %s\n", pfad); exit(1);
}
const char *abenteuer_gewaehlt(void)
{
	const char *u = getenv("DSA_ABENTEUER");
	return wahl[0] ? wahl : u && *u ? u : "ABENTEUER";
}

/* Mitgeliefertes Abenteuer: neben einem anderen, im Spielordner oder beim Programm, jeweils unter abenteuer/ */
static const char *programmordner(void)
{
	static char p[4096];
#if defined(_WIN32)
	char *g = NULL; if (_get_pgmptr(&g) || !g) return "."; snprintf(p, sizeof(p), "%s", g);
#elif defined(__linux__)
	const ssize_t l = readlink("/proc/self/exe", p, sizeof(p) - 1); if (l <= 0) return "."; p[l] = 0;
#else
	return ".";
#endif
	{ char *e = p + strlen(p); while (e > p && *e != '/' && *e != '\\') e--; *e = 0; }
	return p[0] ? p : ".";
}
const char *abenteuer_suchen(const char *name, const char *neben)
{
	static char p[4400]; char e[64]; int i;

	for (i = neben ? 0 : 1; i < 4; i++) {
		if (i == 0) snprintf(p, sizeof(p), "%s/../%s", neben, name);
		else snprintf(p, sizeof(p), "%s/abenteuer/%s", i == 1 ? "." : i == 2 ? dsa_platform_get_game_dir() : programmordner(), name);
		if (skript_ordner(p, e, sizeof(e)) > 0) return p;
	}
	return NULL;
}

/* Lesbar geoeffnete Datei, die das Abenteuer gebaut hat, oder -1 */
int abenteuer_datei(const char *name, uint32_t *laenge)
{
	if (!ordner[0]) return -1;
	return daten_datei(name, laenge);	/* nur was das Abenteuer aus JSON und PNG gebaut hat, keine Dateien des Spiels aus seinem Ordner */
}

/* Traegt die eigenen Kaempfe in die Arbeitskopie der Kampfliste ein */
void abenteuer_kaempfe(int liste)
{
	const uint8_t *k; int i, nummer;

	for (i = 0; (k = daten_kampf(i, &nummer)); i++) {
		lseek(liste, (long)sizeof(struct fight) * nummer + 2, SEEK_SET);
		write(liste, k, sizeof(struct fight));
	}
}

/* Platz fuer die Wandbilder. Hinter dem des Spiels liegt bei 0x2e248 schon der naechste Bereich, groessere bekommen eigenen. */
uint8_t *abenteuer_bilderplatz(uint32_t laenge)
{
	static uint8_t *eigen; static uint32_t gross;

	if (laenge <= 0x2e248) return (uint8_t *)g_buffer9_ptr3;
	if (laenge > gross) { free(eigen); eigen = calloc(gross = laenge, 1); if (!eigen) abort(); }
	return eigen;
}

/* ---------- eigenstaendige Abenteuer ---------- */
int abenteuer_eigenstaendig(void) { return skript_titel() != NULL; }

void abenteuer_ordner(const char *pfad)
{
	static const char namen[5][9] = { "LEER 1", "LEER 2", "LEER 3", "LEER 4", "LEER 5" };
	const char *name; char stand[300]; static char spiel[4096]; int h;

	if (!GANZER_PFAD(pfad, ordner, sizeof(ordner))) { ordner[0] = 0; return; }
	daten_laden(ordner); pruefung(ordner);
	if (!abenteuer_eigenstaendig()) return;
	for (name = ordner + strlen(ordner); name > ordner && name[-1] != '/' && name[-1] != '\\'; name--) { }
	if (GANZER_PFAD(access("SCHICK.DAT", 0) ? dsa_platform_get_game_dir() : ".", spiel, sizeof(spiel))) dsa_platform_set_game_dir(spiel);	/* gilt auch nach dem Wechsel */
	snprintf(stand, sizeof(stand), "SPIELSTAND/%s", name);
	ORDNER_NEU("SPIELSTAND"); ORDNER_NEU(stand);
	{ char s[4096]; if (GANZER_PFAD("SPIELSTAND", s, sizeof(s))) snprintf(uebergabe_pfad, sizeof(uebergabe_pfad), "%s/UEBERGABE", s); }
	if (chdir(stand)) { fprintf(stderr, "Skript: kein Platz fuer Spielstaende in %s\n", stand); exit(1); }	/* sonst wuerden die des Hauptspiels ueberschrieben */
	ORDNER_NEU("TEMP");
	if ((h = open("GAMES.NAM", O_RDONLY | O_BINARY)) == -1 && (h = open("GAMES.NAM", O_WRONLY | O_CREAT | O_BINARY, 0644)) != -1) write(h, namen, sizeof(namen));
	if (h != -1) close(h);
}

/* ---------- Gegenstaende ueber Abenteuer hinweg ----------
 * Nummern eigener Gegenstaende gelten nur in einem Spielstand. Deshalb steht zu jedem ein Steckbrief im Spielstand und in der Uebergabe:
 *   *gegenstand <nr> <voller name> <wie> <gewicht> <preis> <artikel> <Bild: die PNG-Datei in Hex-Ziffern, oder -> <Name im Spiel>
 * Das Bild steht roh drin, nicht umgewandelt: wie das Spiel es zeigt, darf sich spaeter aendern.
 * Beim Lesen bekommt jeder die Nummer, die er heute hat (umbau). Ein Steckbrief ohne passenden Gegenstand im Skript kommt als fremder dazu. */
static int umbau[SKRIPT_EIGENE_GEGENSTAENDE];	/* alte Nummer - 254 -> heutige, 0 = gibt es nicht */
static int steckbrief(char *z, int platz, int nr, const struct skript_gegenstand *g)	/* Laenge, 0 = kein Platz */
{
	int n = snprintf(z, (size_t)platz, "*gegenstand %d %s %d %d %d %d ", nr, g->voll, (int)g->wie, (int)g->gewicht, (int)g->preis, (int)g->artikel), i;
	if (n + 2 * g->png_n + 80 > platz) return 0;
	if (g->png) for (i = 0; i < g->png_n; i++) n += sprintf(z + n, "%02x", g->png[i]); else z[n++] = '-';
	n += snprintf(z + n, (size_t)(platz - n), " %s\n", g->titel);
	return n < platz ? n : 0;
}
static int steckbrief_lesen(const char *t, struct skript_gegenstand *s)	/* alte Nummer, 0 = keiner */
{
	static char voll[80]; int nr, wie, gewicht, preis, artikel, weit = 0, i, bild = 0; size_t l; unsigned b;
	if (sscanf(t, "*gegenstand %d %79s %d %d %d %d %n", &nr, voll, &wie, &gewicht, &preis, &artikel, &bild) != 6 || !bild) return 0;
	l = strspn(t + bild, "0123456789abcdef-"); weit = bild + (int)l; while (t[weit] == ' ') weit++;
	if (!l || weit == bild + (int)l) return 0;
	if (nr < SKRIPT_GEGENSTAND_ERSTER || nr >= SKRIPT_GEGENSTAND_ERSTER + SKRIPT_EIGENE_GEGENSTAENDE || wie < 1 || wie >= ITEM_ID__END || !strchr(voll, '.')) return 0;
	memset(s, 0, sizeof(*s)); s->voll = strcpy(malloc(strlen(voll) + 1), voll); s->wie = wie; s->gewicht = gewicht; s->preis = preis; s->artikel = artikel;
	if (l > 2 && l % 2 == 0) {
		s->png_n = (int32_t)(l / 2); s->png = malloc(l / 2); s->bild = malloc(256); if (!s->png || !s->bild) abort();
		for (i = 0; i < s->png_n; i++) { sscanf(t + bild + 2 * i, "%2x", &b); s->png[i] = (uint8_t)b; }
		if (ressourcen_gegenstandsbild(s->png, s->png_n, s->bild)) { free(s->png); free(s->bild); s->png = s->bild = NULL; s->png_n = 0; }	/* unlesbar: Bild des Vorbilds */
	}
	l = strcspn(t + weit, "\r\n"); if (l > 25) l = 25; s->titel = malloc(l + 1); memcpy(s->titel, t + weit, l); s->titel[l] = 0;
	return nr;
}
static void steckbriefe_lesen(const char *t)	/* alle Zeilen *gegenstand: umbau fuellen */
{
	struct skript_gegenstand s; int alt;
	for (; t && *t; t = strchr(t, '\n'), t = t ? t + 1 : NULL) if ((alt = steckbrief_lesen(t, &s))) umbau[alt - SKRIPT_GEGENSTAND_ERSTER] = skript_gegenstand_steckbrief(&s);
	abenteuer_gegenstaende();
}
static void held_umstellen(struct struct_hero *h)
{
	int i;
	for (i = 0; i < NR_HERO_INVENTORY_SLOTS; i++) {
		const int id = h->inventory[i].item_id;
		if (id < SKRIPT_GEGENSTAND_ERSTER || id >= SKRIPT_GEGENSTAND_ERSTER + SKRIPT_EIGENE_GEGENSTAENDE) continue;
		if (umbau[id - SKRIPT_GEGENSTAND_ERSTER]) h->inventory[i].item_id = (signed short)umbau[id - SKRIPT_GEGENSTAND_ERSTER];
		else { memset(&h->inventory[i], 0, sizeof(h->inventory[i])); h->num_filled_inv_slots--; fprintf(stderr, "Skript: %s verliert einen Gegenstand, den es hier nicht mehr gibt (%d)\n", h->name, id); }
	}
}

/* Uebergabe: am Ende eines Abenteuers die Gruppe nach SPIELSTAND/UEBERGABE/<kuerzel>.GRP, ein anderes kann sie beim Start uebernehmen.
 *   DSA-GRUPPE 1 / Titel / Steckbriefe / *helden <n> / n Helden wie im Spielstand. Begleiter (Platz 7) bleiben im Abenteuer */
#define UEBERGABE uebergabe_pfad
static char *gruppe; static long gruppe_laenge; static int gruppe_n, gruppe_naechster, uebernommen, zuletzt_uebernommen;
int abenteuer_uebernommen(void) { return zuletzt_uebernommen; }
void abenteuer_uebergeben(void)
{
	char *z = NULL; char p[4400]; FILE *f; int i, k, n = 0, da[SKRIPT_EIGENE_GEGENSTAENDE] = { 0 }; const struct skript_gegenstand *g;
	if (!abenteuer_eigenstaendig()) return;
	for (i = 0; i < 6; i++) { const struct struct_hero *h = get_hero(i); if (!h->typus || h->slot_pos < 1 || h->slot_pos > 6) continue; n++; for (k = 0; k < NR_HERO_INVENTORY_SLOTS; k++) { const int id = h->inventory[k].item_id; if (id >= SKRIPT_GEGENSTAND_ERSTER && id < SKRIPT_GEGENSTAND_ERSTER + SKRIPT_EIGENE_GEGENSTAENDE) da[id - SKRIPT_GEGENSTAND_ERSTER] = 1; } }
	if (!n) return;
	if (!uebergabe_pfad[0]) return;
	ORDNER_NEU(UEBERGABE); snprintf(p, sizeof(p), "%s/%s.GRP", UEBERGABE, skript_kuerzel());
	if (!(f = fopen(p, "wb"))) { fprintf(stderr, "Skript: %s laesst sich nicht schreiben\n", p); return; }
	fprintf(f, "DSA-GRUPPE 1\n%s\n", skript_titel());
	for (i = 0; i < SKRIPT_EIGENE_GEGENSTAENDE; i++) if (da[i] && (g = skript_gegenstand(SKRIPT_GEGENSTAND_ERSTER + i))) {
		const int m = 2 * g->png_n + 300; if (!(z = realloc(z, (size_t)m))) abort();
		if (steckbrief(z, m, SKRIPT_GEGENSTAND_ERSTER + i, g)) fputs(z, f);
	}
	free(z);
	fprintf(f, "*helden %d\n", n);
	for (i = 0; i < 6; i++) { const struct struct_hero *h = get_hero(i); if (h->typus && h->slot_pos >= 1 && h->slot_pos <= 6) fwrite(h, sizeof(*h), 1, f); }
	fclose(f);
#if defined(__EMSCRIPTEN__)
	dsa_platform_sync_savegames();
#endif
}
static int gruppe_laden(const char *p)	/* 1 = gelesen, die Helden kommen beim Laden von START.GAM an die Stelle der Startgruppe */
{
	FILE *f = fopen(p, "rb"); const char *h; long l;
	free(gruppe); gruppe = NULL; gruppe_n = 0;
	if (!f) return 0;
	fseek(f, 0, SEEK_END); l = ftell(f); rewind(f);
	if (l <= 0 || !(gruppe = malloc((size_t)l + 1))) { fclose(f); return 0; }
	gruppe_laenge = (long)fread(gruppe, 1, (size_t)l, f); gruppe[gruppe_laenge] = 0; fclose(f);
	if (strncmp(gruppe, "DSA-GRUPPE 1\n", 13) || !(h = strstr(gruppe, "\n*helden ")) || sscanf(h, "\n*helden %d", &gruppe_n) != 1 || gruppe_n < 1 || gruppe_n > 6
		|| (h = strchr(h + 1, '\n')) == NULL || gruppe + gruppe_laenge - (h + 1) < (long)sizeof(struct struct_hero) * gruppe_n) { free(gruppe); gruppe = NULL; gruppe_n = 0; GUI_output("DIESE GRUPPE L\x8eSST SICH NICHT LESEN."); return 0; }
	gruppe_naechster = 0; return 1;
}
/* Helden beim Laden eines Spielstands, von START.GAM oder aus der Uebergabe */
int abenteuer_held_lesen(int datei, struct struct_hero *held)
{
	int n;
	if (gruppe) {
		const char *h = strchr(strstr(gruppe, "\n*helden ") + 1, '\n') + 1;
		if (!gruppe_naechster) { int i; for (i = 0; i < SKRIPT_EIGENE_GEGENSTAENDE; i++) umbau[i] = 0; steckbriefe_lesen(gruppe); }
		if (gruppe_naechster >= gruppe_n) { free(gruppe); gruppe = NULL; return 0; }
		memcpy(held, h + sizeof(*held) * (size_t)gruppe_naechster++, sizeof(*held));
		held->group_id = gs_active_group_id; held->slot_pos = (signed char)gruppe_naechster; held_umstellen(held);
		uebernommen = gruppe_naechster; return (int)sizeof(*held);
	}
	n = (int)read(datei, held, sizeof(*held));
	if (n == (int)sizeof(*held) && abenteuer_eigenstaendig()) held_umstellen(held);
	return n;
}
/* Gruppen in UEBERGABE: Titel nach namen, Pfade nach pfade. Anzahl, hoechstens 20 */
static int gruppen(char namen[20][40], char pfade[20][4400])
{
	DIR *d = uebergabe_pfad[0] ? opendir(UEBERGABE) : NULL; struct dirent *e; int n = 0; FILE *f; char z[80];
	if (!d) return 0;
	while (n < 20 && (e = readdir(d))) {
		const size_t l = strlen(e->d_name); if (l < 5 || strcmp(e->d_name + l - 4, ".GRP")) continue;
		snprintf(pfade[n], 4400, "%s/%s", UEBERGABE, e->d_name);
		if (!(f = fopen(pfade[n], "rb"))) continue;
		if (fgets(z, sizeof(z), f) && !strcmp(z, "DSA-GRUPPE 1\n") && fgets(z, sizeof(z), f)) { z[strcspn(z, "\r\n")] = 0; snprintf(namen[n], 40, "%s", z); n++; }
		fclose(f);
	}
	closedir(d); return n;
}
int abenteuer_neu_beginnen(void)
{
	static char namen[20][40], pfade[20][4400]; char *z[20]; int n, i, w;
	if (!abenteuer_eigenstaendig()) return 0;
	free(gruppe); gruppe = NULL; uebernommen = zuletzt_uebernommen = 0;
	for (;;) {
		n = gruppen(namen, pfade);
		w = GUI_radio((char *)skript_titel(), (signed char)(n ? 3 : 2), "NEU BEGINNEN", "SPIELSTAND LADEN", "HELDEN \x9a" "BERNEHMEN");
		if (w != 3) return w == 1;
		for (i = 0; i < 20; i++) z[i] = i < n ? namen[i] : NULL;
		w = GUI_radio("WELCHE GRUPPE KOMMT MIT? SIE BRINGT IHRE AUSR\x9aSTUNG MIT.", (signed char)n, z[0], z[1], z[2], z[3], z[4], z[5], z[6], z[7], z[8], z[9], z[10], z[11], z[12], z[13], z[14], z[15], z[16], z[17], z[18], z[19]);
		if (w >= 1 && w <= n && gruppe_laden(pfade[w - 1])) return 1;
	}
}

int abenteuer_startstand(void)
{
	char pfad[1024];

	return open(dsa_platform_resolve_path("START___.GAM", pfad, sizeof(pfad)), O_RDONLY | O_BINARY);
}

void abenteuer_anfang(void)
{
	if (uebernommen) {	/* die Gruppe aus der Uebergabe steht ganz in der Gruppe, die gerade spielt */
		int i; for (i = 0; i < 6; i++) gs_group_member_counts[i] = 0;
		gs_group_member_counts[gs_active_group_id] = gs_total_hero_counter = (int8_t)uebernommen; zuletzt_uebernommen = uebernommen; uebernommen = 0;
	}
	skript_anfangswerte();
	if (skript_beginn()) {	/* START.GAM steht im Tempel von Thorwal */
		const struct spielbeginn *const b = g_abenteuer.beginn;

		gs_town_id = gs_town_id_bak = b->stadt; gs_town_loc_type = b->ortsart; gs_town_loc_type_bak = LOCTYPE_NONE; gs_town_typeindex = b->ortsnummer; gs_dungeon_id = DUNGEON_ID_NONE;
		gs_x = b->x; gs_y = b->y; gs_x_bak = b->x_davor; gs_y_bak = b->y_davor; gs_viewdir = gs_viewdir_bak = b->blick;
		gs_day_timer = HOURS(b->stunde); gs_day_of_week = b->wochentag; gs_day_of_month = b->tag; gs_month = b->monat; gs_year = b->jahr;
	}
	g_abenteuer.neues_spiel();
}

/* ---------- was im Spielstand zum Abenteuer gehoert ----------
 * Eine Textdatei. Das Spiel hebt im Spielstand ohnehin jede Datei aus TEMP auf, die es veraendert hat (Dungeonkarten ...), mit Platz fuer 286 Namen.
 * Dieser gehoert einem Text der Schicksalsklinge, den das Spiel nie veraendert (geprueft: nur Dungeons, Staedte, Kampfliste und Haendler kommen nach TEMP).
 *
 *   *spielstand <version> <ordner>      Kopf
 *   name wert wert ...                  Merker, siehe skript.c
 *   *ort 2 flomersheim 0123a5b6...      Nummer und Name jedes Orts. Dahinter, was im Spiel am eigenen Stadtplan anders wurde:
 *                                       je 8 Ziffern Stelle, Byte im Plan, Byte jetzt
 *   *dungeon 1 grab 0123a5b6...         ebenso
 *   *kampf 23                           dieser eigene Kampf hat schon stattgefunden, seine Aufstellung im Spielstand gilt
 *   *sprache en                         die Sprache der Texte (texte_en.json), gewaehlt mit sprache im Skript oder beim Start
 *
 * Beim Laden entstehen eigene Karten und Kaempfe neu aus den heutigen Dateien des Abenteuers, darauf kommt, was der Spieler veraendert hat.
 * Aendert eine neue Version eine Karte, gilt das so auch in alten Spielstaenden. Das Spiel merkt sich Orte und Dungeons als Nummer, die mit der
 * Reihenfolge im Skript wechselt. Ueber die Namen findet das Laden die heutige Nummer. */
#define STANDDATEI "TEMP/PHEX2.LTX"
#define KAMPFDATEI "TEMP/FIGHT.LST"
static char *stand_text; static int stand_version;	/* zwischen Lesen und Umstellen */

static const char *ordnername(void) { const char *n = ordner + strlen(ordner); while (n > ordner && n[-1] != '/' && n[-1] != '\\') n--; return n; }
static const uint8_t *eigene_karte(const char *datei, const char *endung, int *laenge)
{
	char n[80]; const char *name; const uint8_t *b; int i;
	if (datei) { snprintf(n, sizeof(n), "%s.%s", datei, endung); for (i = 0; (name = daten_eigene(i, &b, laenge)); i++) if (!strcmp(name, n)) return b; }
	return NULL;
}
/* Ort oder Dungeon Nummer i: Name oder NULL = keiner mehr. p = seine Datei in TEMP, b = der eigene Plan oder NULL */
static const char *gebiet(int dungeon, int i, char *p, const uint8_t **b, int *l)
{
	const struct skript_ort *const o = dungeon ? NULL : skript_ort(i);
	if (dungeon ? !skript_dungeonname(i) : !o) return NULL;
	sprintf(p, "TEMP/%s", g_fnames_v302de[i - 1 + (dungeon ? ARCHIVE_FILE_DNGS : ARCHIVE_FILE_CITY_DAT)]);
	*b = eigene_karte(dungeon ? skript_dungeondatei(i) : o->datei, dungeon ? "DNG" : "DAT", l); return dungeon ? skript_dungeonname(i) : o->name;
}

/* Der Text des Spielstands waechst, so weit er muss. Seit der Spielstand Dateien ueber 64 KB aufnimmt (datei_kopieren in seg026.c), gibt es keine feste Grenze */
static char *stand_z; static size_t stand_platz;
static void stand_mehr(size_t n, size_t dazu) { if (n + dazu + 1 > stand_platz) { stand_platz = (n + dazu + 1) * 2; if (!(stand_z = realloc(stand_z, stand_platz))) abort(); } }

void abenteuer_sichern(void)
{
	char *z, p[80]; FILE *f; int i, k, l, d, nummer; size_t n; const char *name; const uint8_t *b; uint8_t *jetzt = NULL; long jl;

	if (!abenteuer_eigenstaendig()) return;
	stand_mehr(0, 300 + (size_t)skript_sichern_platz()); z = stand_z;
	n = (size_t)sprintf(z, "*spielstand %d %.200s\n*sprache %.7s\n", skript_version(), ordnername(), skript_sprache_jetzt());
	n += (size_t)skript_sichern(z + n, (int)(stand_platz - n));
	{ const struct skript_gegenstand *g; int i; for (i = SKRIPT_GEGENSTAND_ERSTER; (g = skript_gegenstand(i)); i++) { const size_t m = 2 * (size_t)g->png_n + 300; stand_mehr(n, m); z = stand_z; n += (size_t)steckbrief(z + n, (int)m, i, g); } }
	if ((f = fopen(KAMPFDATEI, "rb"))) {
		static uint8_t k1[sizeof(struct fight)];
		for (i = 0; (b = daten_kampf(i, &nummer)); i++)
			if (!fseek(f, (long)sizeof(struct fight) * nummer + 2, SEEK_SET) && fread(k1, sizeof(struct fight), 1, f) == 1 && memcmp(k1, b, sizeof(struct fight))) { int selbst; const char *const name = daten_kampf_name(nummer, &selbst); stand_mehr(n, 100); z = stand_z; n += (size_t)(selbst ? sprintf(z + n, "*kampf %d %s\n", nummer, name) : sprintf(z + n, "*kampf %d\n", nummer)); }
		fclose(f);
	}
	for (d = 0; d < 2; d++) for (i = 1; (name = gebiet(d, i, p, &b, &l)); i++) {
		stand_mehr(n, strlen(name) + 40); z = stand_z;
		n += (size_t)sprintf(z + n, "*%s %d %s ", d ? "dungeon" : "ort", i, name); k = 0;
		if (b && (f = fopen(p, "rb"))) {
			fseek(f, 0, SEEK_END); jl = ftell(f); rewind(f);
			if (jl > 0 && (jetzt = realloc(jetzt, (size_t)jl))) {
				const int g = (int)fread(jetzt, 1, (size_t)jl, f); if (g < l) l = g;
				for (; k < l; k++) if (jetzt[k] != b[k]) { stand_mehr(n, 10); z = stand_z; n += (size_t)sprintf(z + n, "%04x%02x%02x", k, b[k], jetzt[k]); }
			}
			fclose(f);
		}
		z[n++] = '\n';
	}
	free(jetzt);
	if (!(f = fopen(STANDDATEI, "wb")) || fwrite(z, 1, n, f) != n) fprintf(stderr, "Skript: die Merker lassen sich nicht speichern\n");
	if (f) fclose(f);
}

static const char *zeile_mit(const char *t, const char *anfang)	/* die Zeile hinter dem Anfang oder NULL */
{
	const size_t l = strlen(anfang);
	for (; t && *t; t = strchr(t, '\n'), t = t ? t + 1 : NULL) if (!strncmp(t, anfang, l)) return t + l;
	return NULL;
}
#define FORT 99	/* diesen Ort oder Dungeon hat das Abenteuer nicht mehr */
static void karten_erneuern(void)
{
	char p[100], kopf[100], name[100]; const char *n, *t; const uint8_t *b; int i, l, d, alt_nr, nummer, neu[2][60]; FILE *f;

	for (d = 0; d < 2; d++) for (i = 0; i < 60; i++) neu[d][i] = FORT;
	for (d = 0; d < 2; d++) for (i = 1; gebiet(d, i, p, &b, &l); i++) { chmod(p, 0666); unlink(p); }	/* was fehlt, holt das Spiel frisch */
	for (t = stand_text; t && *t; t = strchr(t, '\n'), t = t ? t + 1 : NULL) {
		int weit = 0;
		if (sscanf(t, "*ort %d %99s %n", &alt_nr, name, &weit) == 2) d = 0; else if (sscanf(t, "*dungeon %d %99s %n", &alt_nr, name, &weit) == 2) d = 1; else continue;
		for (i = 1; (n = gebiet(d, i, p, &b, &l)) && strcmp(n, name); i++) { }
		if (!n || alt_nr < 1 || alt_nr > 59) continue;
		neu[d][alt_nr] = i;
		if (b && weit && t[weit - 1] == ' ') {
			uint8_t *const z = malloc((size_t)l); const char *q = t + weit; unsigned stelle, alt, jetzt; if (!z) abort();
			memcpy(z, b, (size_t)l);
			for (; *q != '\n' && sscanf(q, "%4x%2x%2x", &stelle, &alt, &jetzt) == 3; q += 8) if ((int)stelle < l && b[stelle] == alt) z[stelle] = (uint8_t)jetzt;	/* hat die neue Version die Stelle geaendert, gilt sie */
			if ((f = fopen(p, "wb"))) { fwrite(z, 1, (size_t)l, f); fclose(f); }
			free(z);
		}
	}
	if (skript_ort(1)) {
		int32_t *const h = skript_herkunft();
		if (gs_town_id > 0 && gs_town_id < 60) gs_town_id = neu[0][gs_town_id];
		if (gs_town_id_bak > 0 && gs_town_id_bak < 60) gs_town_id_bak = neu[0][gs_town_id_bak];
		if (h && h[0] && h[1] > 0 && h[1] < 60 && (h[1] = neu[0][h[1]]) == FORT) h[0] = 0;
	}
	if (skript_dungeonname(1) && gs_dungeon_id > 0 && gs_dungeon_id < 60) gs_dungeon_id = neu[1][gs_dungeon_id];
	if (!access(KAMPFDATEI, 0)) {
		chmod(KAMPFDATEI, 0666); if (!(f = fopen(KAMPFDATEI, "r+b"))) return;
		/* Kaempfe ohne feste Nummer finden sich ueber ihren Namen, die Nummer kann in der neuen Version eine andere sein. Darum erst alle lesen, dann schreiben */
		struct fight *const neue = calloc(258, sizeof(struct fight)); if (!neue) abort();
		for (i = 0; (b = daten_kampf(i, &nummer)); i++) {
			int selbst, alt = 0; const char *const kn = daten_kampf_name(nummer, &selbst); memcpy(&neue[i], b, sizeof(struct fight));
			if (!selbst) { snprintf(kopf, sizeof(kopf), "*kampf %d\n", nummer); if (zeile_mit(stand_text, kopf)) alt = nummer; }
			else for (t = stand_text; t && *t; t = strchr(t, '\n'), t = t ? t + 1 : NULL) if (sscanf(t, "*kampf %d %99[^\n]", &alt_nr, name) == 2 && !strcmp(name, kn)) alt = alt_nr;
			if (alt > 0 && alt <= 257) { fseek(f, (long)sizeof(struct fight) * alt + 2, SEEK_SET); if (fread(&neue[i], sizeof(struct fight), 1, f) != 1) memcpy(&neue[i], b, sizeof(struct fight)); }
		}
		for (i = 0; daten_kampf(i, &nummer); i++) { fseek(f, (long)sizeof(struct fight) * nummer + 2, SEEK_SET); fwrite(&neue[i], sizeof(struct fight), 1, f); }
		free(neue);
		fclose(f);
	}
}
void abenteuer_lesen(void)
{
	FILE *f; size_t n; long l;

	if (!abenteuer_eigenstaendig()) return;
	free(stand_text); stand_text = NULL; skript_anfangswerte();
	skript_gegenstaende_zuruecksetzen(); { int i; for (i = 0; i < SKRIPT_EIGENE_GEGENSTAENDE; i++) umbau[i] = SKRIPT_GEGENSTAND_ERSTER + i; }	/* alte Spielstaende ohne Steckbriefe: Nummern wie im Skript */
	abenteuer_gegenstaende();
	if (!(f = fopen(STANDDATEI, "rb"))) return;	/* neues Spiel */
	fseek(f, 0, SEEK_END); l = ftell(f); rewind(f); if (l < 0) l = 0;
	if (!(stand_text = malloc((size_t)l + 1))) abort();
	n = fread(stand_text, 1, (size_t)l, f); stand_text[n] = 0; fclose(f); 
	stand_version = skript_version(); sscanf(stand_text, "*spielstand %d", &stand_version);
	{ char s[8]; const char *z = zeile_mit(stand_text, "*sprache "); if (z && sscanf(z, "%7[a-z]", s) == 1 && strcmp(s, skript_sprache_jetzt())) skript_sprache(s); }	/* die Sprache, in der gespielt wurde */
	steckbriefe_lesen(stand_text); skript_lesen(stand_text); skript_inhalte_umstellen(umbau); karten_erneuern();
}

/* Passt der Spielstand? Danach steht die Datei wieder am Anfang. 5952 = STATUS_DOS_LENGTH, der Statusblock des Originals */
int abenteuer_passt(int h)
{
	static uint32_t laengen[286]; char kopf[300], name[201] = ""; const long anfang = 16 + 4 + 5952; long da = anfang + (long)sizeof(laengen); int i, v = 0, n = 0;

	if (!abenteuer_eigenstaendig()) return 1;
	lseek(h, anfang, SEEK_SET);
	if (read(h, laengen, sizeof(laengen)) == (int)sizeof(laengen) && laengen[ARCHIVE_FILE_PHEX2_LTX]) {
		for (i = 0; i < ARCHIVE_FILE_PHEX2_LTX; i++) da += (long)laengen[i];	/* ganze 32 Bit, siehe datei_kopieren in seg026.c */
		lseek(h, da, SEEK_SET); n = read(h, kopf, sizeof(kopf) - 1);
	}
	lseek(h, 0, SEEK_SET); kopf[n > 0 ? n : 0] = 0;
	if (sscanf(kopf, "*spielstand %d %200[^\n]", &v, name) != 2) { GUI_output("DIESER SPIELSTAND STAMMT NICHT AUS DIESEM ABENTEUER ODER IST ZU ALT."); return 0; }
	if (strcmp(name, ordnername())) { char z[400]; snprintf(z, sizeof(z), "DIESER SPIELSTAND GEH\x99RT ZU EINEM ANDEREN ABENTEUER: %s", name); GUI_output(z); return 0; }
	if (v > skript_version()) { char z[200]; snprintf(z, sizeof(z), "DIESER SPIELSTAND STAMMT AUS VERSION %d DES ABENTEUERS, HIER L\x8eUFT NUR VERSION %d.", v, skript_version()); GUI_output(z); return 0; }
	return 1;
}

static void an_den_anfang(void)	/* der Ort, an dem die Gruppe stand, ist in dieser Version weg */
{
	const struct spielbeginn *const b = g_abenteuer.beginn; int d; const struct skript_dungeon *s;

	if (skript_beginn()) {
		gs_dungeon_id = DUNGEON_ID_NONE; gs_dungeon_level = 0; gs_town_id = gs_town_id_bak = b->stadt; gs_town_loc_type = LOCTYPE_NONE; gs_x = b->x; gs_y = b->y; gs_x_bak = b->x_davor; gs_y_bak = b->y_davor; gs_viewdir = b->blick; return;
	}
	for (d = 1; d < 16; d++) if (skript_dungeondatei(d) && (s = skript_dungeon(d))) { gs_dungeon_id = d; gs_dungeon_level = s->eingang[3]; gs_x = s->eingang[0]; gs_y = s->eingang[1]; gs_viewdir = s->eingang[2]; return; }
}
void abenteuer_geladen(void)
{
	int d, e, x, y, t, art; const struct skript_dungeon *s;

	if (!abenteuer_eigenstaendig() || !stand_text) return;
	if (stand_version < skript_version()) skript_umstellen(stand_version, stand_text);
	free(stand_text); stand_text = NULL; d = gs_dungeon_id; t = gs_town_id; e = gs_dungeon_level; x = gs_x; y = gs_y;
	if (d ? !skript_dungeondatei(d) && skript_dungeondatei(1) : t && skript_ort(1) && (!skript_ort(t) || skript_ort(t)->kreuzung)) { an_den_anfang(); load_area_description(1); return; }
	load_area_description(1);	/* die Umstellung kann die Gruppe versetzt haben */
	if (d) {
		art = x < 0 || x > 15 || y < 0 || y > 15 ? DNG_TILE_WALL : g_dng_map[y * 16 + x] >> 4;
		if ((art == DNG_TILE_WALL || art == DNG_TILE_BLOCKER || art == DNG_TILE_CHEST) && (s = skript_dungeon(d))) { gs_dungeon_level = s->eingang[3]; gs_x = s->eingang[0]; gs_y = s->eingang[1]; gs_viewdir = s->eingang[2]; load_area_description(1); }
	} else if (t && gs_town_loc_type == LOCTYPE_NONE && skript_ort(t) && skript_ort(t)->datei && x >= 0 && x < 16 && y >= 0 && y < 16 && g_dng_map[y * 16 + x]) { an_den_anfang(); load_area_description(1); }
}
