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
#pragma pack(push, 8)	/* das Spiel wird mit -fpack-struct uebersetzt, struct stat hat unter Windows aber Luecken */
#include <sys/stat.h>
#pragma pack(pop)
#include <dirent.h>
#if defined(__EMSCRIPTEN__)
void dsa_platform_sync_savegames(void);	/* Browser: Spielstaende dauerhaft ablegen */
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
static char uebergabe_pfad[4200];	/* SPIELSTAND/UEBERGABE, ganzer Pfad. Gesetzt in abenteuer_ordner(), in der Schicksalsklinge in abenteuer_rueckkehrer() */
static char klinge_pfad[2][4096];	/* wo Spielstaende der Schicksalsklinge liegen koennen: neben SPIELSTAND und im Spielordner */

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

/* Bis 0.9.3 lagen die Staende im Spielordner, wenn er beschreibbar war. Seit dem Merge von 1.5w bleibt er unberuehrt:
 * was dort in unter (SPIELSTAND/...) liegt und hier noch fehlt, wird einmal kopiert */
static void staende_mitnehmen(const char *unter)
{
	static char alt[4400], neu[4400]; DIR *d; struct dirent *e; FILE *f; uint8_t *b; long l;	/* kein stat(): mit -fpack-struct passt dessen Struktur unter Windows nicht */

	snprintf(alt, sizeof(alt), "%s/%s", dsa_platform_get_game_dir(), unter);
	if (!GANZER_PFAD(alt, neu, sizeof(neu))) return;
	strcpy(alt, neu);
	if (!GANZER_PFAD(unter, neu, sizeof(neu)) || !strcmp(alt, neu) || !(d = opendir(alt))) return;
	while ((e = readdir(d))) {
		snprintf(alt, sizeof(alt), "%s/%s/%s", dsa_platform_get_game_dir(), unter, e->d_name); snprintf(neu, sizeof(neu), "%s/%s", unter, e->d_name);
		if (e->d_name[0] == '.' || !access(neu, 0) || !(f = fopen(alt, "rb"))) continue;	/* Ordner wie TEMP: fopen scheitert oder die Laenge ist unsinnig */
		if (!fseek(f, 0, SEEK_END) && (l = ftell(f)) > 0 && l < 64000000L && !fseek(f, 0, SEEK_SET) && (b = malloc((size_t)l))) {
			if (fread(b, 1, (size_t)l, f) == (size_t)l) datei_sicher_schreiben(neu, b, (size_t)l);
			free(b);
		}
		fclose(f);
	}
	closedir(d);
}

/* Alle Ordner mit einem Abenteuer unter abenteuer/, gesucht wie in abenteuer_suchen(). i ab 0, NULL = keiner mehr. Gleiche Namen: der erste gilt */
const char *abenteuer_mitgeliefert(int i, const char **name)
{
	static struct { char *pfad, *name; } da[64]; static int n; int o, k; char p[4400], e[64]; DIR *d; struct dirent *x;

	if (!i) {
		for (k = 0; k < n; k++) { free(da[k].pfad); free(da[k].name); }
		for (n = o = 0; o < 4; o++) {
			const char *const wo = o == 0 ? "." : o == 1 ? dsa_platform_get_game_dir() : o == 2 ? programmordner() : "";
#if !defined(__EMSCRIPTEN__)
			if (o == 3) break;	/* /abenteuer: dorthin legt die Webseite, was sie laedt */
#endif
			snprintf(p, sizeof(p), "%s/abenteuer", wo); if (!(d = opendir(p))) continue;
			while (n < 64 && (x = readdir(d))) {
				if (x->d_name[0] == '.') continue;
				for (k = 0; k < n && strcmp(da[k].name, x->d_name); k++) ;
				snprintf(p, sizeof(p), "%s/abenteuer/%s", wo, x->d_name);
				if (k < n || skript_ordner(p, e, sizeof(e)) <= 0) continue;
				if (!(da[n].pfad = malloc(strlen(p) + 1)) || !(da[n].name = malloc(strlen(x->d_name) + 1))) abort();
				strcpy(da[n].pfad, p); strcpy(da[n++].name, x->d_name);
			}
			closedir(d);
		}
	}
	if (i >= n) return NULL;
	*name = da[i].name; return da[i].pfad;
}

static void eigener_standordner(void);
void abenteuer_ordner(const char *pfad)
{
	if (!GANZER_PFAD(pfad, ordner, sizeof(ordner))) { ordner[0] = 0; return; }
	daten_laden(ordner); pruefung(ordner);
	eigener_standordner();
}
/* abenteuer_wechseln() liest Daten und prueft selbst: vorher den Ordner nennen (die Pruefung liest schon Karten daraus), NULL = doch keiner, danach der Rest */
void abenteuer_ordner_nennen(const char *pfad) { if (!pfad || !GANZER_PFAD(pfad, ordner, sizeof(ordner))) ordner[0] = 0; }
void abenteuer_ordner_geprueft(void) { if (ordner[0]) eigener_standordner(); }
static char standordner[4096];	/* der eigene Ordner fuer Spielstaende, ganzer Pfad */
void abenteuer_in_den_ordner(void) { if (standordner[0]) chdir(standordner); }	/* prepare_dirs() wechselt beim Start in den Ordner der Schicksalsklinge */
static void staende_umziehen(const char *stand);
/* PROBEN.CSV liegt im gemeinsamen Ordner, eigene Abenteuer arbeiten in ihrem eigenen */
int abenteuer_probenlog(const char *datei)
{
	char p[4400]; const int h = open(datei, O_WRONLY | O_BINARY);
	if (h != -1 || !standordner[0] || !klinge_pfad[0][0]) return h;
	snprintf(p, sizeof(p), "%s/%s", klinge_pfad[0], datei); return open(p, O_WRONLY | O_BINARY);
}
/* Der Ordner eines Abenteuers als ganzer Pfad: das Spiel wechselt danach den Arbeitsordner */
const char *abenteuer_ganzer_pfad(const char *p, char *z, size_t n) { return p && GANZER_PFAD(p, z, n) ? z : p; }
static void eigener_standordner(void)	/* eigenstaendige Abenteuer: nach SPIELSTAND/<Ordnername> wechseln */
{
	static const char namen[5][9] = { "LEER 1", "LEER 2", "LEER 3", "LEER 4", "LEER 5" };
	const char *name; char stand[300]; static char spiel[4096]; int h;

	if (!abenteuer_eigenstaendig()) return;
	for (name = ordner + strlen(ordner); name > ordner && name[-1] != '/' && name[-1] != '\\'; name--) { }
	if (GANZER_PFAD(access("SCHICK.DAT", 0) ? dsa_platform_get_game_dir() : ".", spiel, sizeof(spiel))) dsa_platform_set_game_dir(spiel);	/* gilt auch nach dem Wechsel */
	if (!GANZER_PFAD(".", klinge_pfad[0], sizeof(klinge_pfad[0]))) klinge_pfad[0][0] = 0;
	if (!GANZER_PFAD(dsa_platform_get_game_dir(), klinge_pfad[1], sizeof(klinge_pfad[1])) || !strcmp(klinge_pfad[0], klinge_pfad[1])) klinge_pfad[1][0] = 0;
	snprintf(stand, sizeof(stand), "SPIELSTAND/%s", name);
	ORDNER_NEU("SPIELSTAND"); ORDNER_NEU(stand);
	{ char s[320]; snprintf(s, sizeof(s), "%s/GAMES.NAM", stand); if (access(s, 0)) { staende_mitnehmen(stand); ORDNER_NEU("SPIELSTAND/UEBERGABE"); staende_mitnehmen("SPIELSTAND/UEBERGABE"); } }
	{ char s[4096]; if (GANZER_PFAD("SPIELSTAND", s, sizeof(s))) snprintf(uebergabe_pfad, sizeof(uebergabe_pfad), "%s/UEBERGABE", s); }
	if (chdir(stand)) { fprintf(stderr, "Skript: kein Platz fuer Spielstaende in %s\n", stand); exit(1); }	/* sonst wuerden die des Hauptspiels ueberschrieben */
	if (!GANZER_PFAD(".", standordner, sizeof(standordner))) standordner[0] = 0;
	ORDNER_NEU("TEMP");
	if ((h = open("GAMES.NAM", O_RDONLY | O_BINARY)) == -1 && (h = open("GAMES.NAM", O_WRONLY | O_CREAT | O_BINARY, 0644)) != -1) write(h, namen, sizeof(namen));
	if (h != -1) close(h);
	staende_umziehen(klinge_pfad[0]);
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
	l = strcspn(t + weit, "\r\n"); if (l > 25) l = 25; if (!(s->titel = calloc(1, l + 4))) abort(); memcpy(s->titel, t + weit, l);	/* vier Nullen: siehe zeigname() */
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

/* Zauber und Traenke, die einen Wert eine Zeit lang aendern, stehen als Zeitgeber im Spielstand (gs_modification_timers) und zeigen mit timer_id auf den Helden.
 * Verlaesst er ihn, muss die Aenderung zurueck, sonst bliebe sie fuer immer. Wie remove_mod_timers in seg061.c, nur an einer Kopie des Helden */
static void held_loesen(struct struct_hero *h, const struct struct_modification_timer *t)
{
	int i;
	if (h->timer_id) for (i = 0; i < 100; i++) if (t[i].time_left && t[i].target == h->timer_id && t[i].offset < sizeof(*h)) ((uint8_t *)h)[t[i].offset] = (uint8_t)(((uint8_t *)h)[t[i].offset] - t[i].modifier);
	h->timer_id = 0; h->target_object_id = 0; h->jail = 0; h->escape_position = 0; h->recipe_id = h->recipe_timer = h->alchemy_inn_typeindex = 0;	/* gehoert zum Ort und zum Kampf, nicht zum Helden */
}

/* Uebergabe: am Ende eines Abenteuers die Gruppe nach SPIELSTAND/UEBERGABE/<kuerzel>.GRP, ein anderes kann sie beim Start uebernehmen.
 *   DSA-GRUPPE 1 / Titel / Steckbriefe / *helden <n> / n Helden wie im Spielstand. Begleiter (Platz 7) bleiben im Abenteuer */
/* Erst daneben als .NEU, dann umbenennen: scheitert das Schreiben (Platte voll, Datei gesperrt), bleibt die alte Datei ganz */
#if defined(_WIN32)	/* ohne windows.h, dessen Namen sich mit denen des Spiels beissen */
__declspec(dllimport) int __stdcall MoveFileExA(const char *, const char *, unsigned long);
__declspec(dllimport) void __stdcall Sleep(unsigned long);
int datei_ersetzen(const char *neu, const char *ziel)	/* nie vorher loeschen: Virenscanner und Cloud-Abgleich halten frische Dateien kurz fest */
{
	int i;
	for (i = 0; i < 10; i++) { if (MoveFileExA(neu, ziel, 1 | 8)) return 1; Sleep(50); }	/* REPLACE_EXISTING, WRITE_THROUGH */
	return 0;
}
#else
int datei_ersetzen(const char *neu, const char *ziel) { return !rename(neu, ziel); }
#endif
int datei_sicher_schreiben(const char *p, const void *d, size_t l)	/* 1 = steht da */
{
	char neu[4420]; FILE *f; int gut;
	snprintf(neu, sizeof(neu), "%s.NEU", p); if (!(f = fopen(neu, "wb"))) return 0;
	gut = fwrite(d, 1, l, f) == l; if (fclose(f)) gut = 0;
	gut = gut && datei_ersetzen(neu, p);
	if (!gut && !access(p, 0)) unlink(neu);	/* fehlt p, ist .NEU die einzige gute Fassung */
	return gut;
}
#define UEBERGABE uebergabe_pfad
static char *gruppe; static long gruppe_laenge; static int gruppe_n, gruppe_naechster, uebernommen, zuletzt_uebernommen;
static int rueckkehr;	/* Schicksalsklinge: 1 = gruppe kehrt nach dem Laden zurueck, abenteuer_rueckkehr() */
int abenteuer_uebernommen(void) { return zuletzt_uebernommen; }
int abenteuer_uebergeben(void)	/* 1 = die Gruppe liegt da, 0 = nichts zu uebergeben, -1 = laesst sich nicht schreiben */
{
	char *z = NULL, *alles; char p[4400]; size_t l; int gut, i, k, n = 0, da[SKRIPT_EIGENE_GEGENSTAENDE] = { 0 }; const struct skript_gegenstand *g;
	if (!abenteuer_eigenstaendig()) return 0;
	for (i = 0; i < 6; i++) { const struct struct_hero *h = get_hero(i); if (!h->typus || h->slot_pos < 1 || h->slot_pos > 6) continue; n++; for (k = 0; k < NR_HERO_INVENTORY_SLOTS; k++) { const int id = h->inventory[k].item_id; if (id >= SKRIPT_GEGENSTAND_ERSTER && id < SKRIPT_GEGENSTAND_ERSTER + SKRIPT_EIGENE_GEGENSTAENDE) da[id - SKRIPT_GEGENSTAND_ERSTER] = 1; } }
	if (!n || !uebergabe_pfad[0]) return 0;
	ORDNER_NEU(UEBERGABE); snprintf(p, sizeof(p), "%s/%s.GRP", UEBERGABE, skript_kuerzel());
	if (!(alles = malloc(400))) abort();
	l = (size_t)snprintf(alles, 400, "DSA-GRUPPE 1\n%.300s\n", skript_titel());
	for (i = 0; i < SKRIPT_EIGENE_GEGENSTAENDE; i++) if (da[i] && (g = skript_gegenstand(SKRIPT_GEGENSTAND_ERSTER + i))) {
		const int m = 2 * g->png_n + 300; if (!(z = realloc(z, (size_t)m))) abort();
		if (steckbrief(z, m, SKRIPT_GEGENSTAND_ERSTER + i, g)) { const size_t s = strlen(z); if (!(alles = realloc(alles, l + s + 1))) abort(); memcpy(alles + l, z, s + 1); l += s; }
	}
	free(z);
	if (!(alles = realloc(alles, l + 40 + sizeof(struct struct_hero) * (size_t)n))) abort();
	l += (size_t)sprintf(alles + l, "*helden %d\n", n);
	for (i = 0; i < 6; i++) { const struct struct_hero *h = get_hero(i); if (h->typus && h->slot_pos >= 1 && h->slot_pos <= 6) { struct struct_hero k = *h; held_loesen(&k, gs_modification_timers); memcpy(alles + l, &k, sizeof(k)); l += sizeof(k); } }
	gut = datei_sicher_schreiben(p, alles, l); free(alles);
	if (!gut) fprintf(stderr, "Skript: %s laesst sich nicht schreiben\n", p);
#if defined(__EMSCRIPTEN__)
	dsa_platform_sync_savegames();
#endif
	return gut ? 1 : -1;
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
/* ---------- Helden aus einem Spielstand der Schicksalsklinge ----------
 * Er wird nur gelesen. Aufbau (save_game_state in haken.c, wie im Original): 16 Bytes Fassung, 4 Stelle der Helden, 5952 Zustand, 286 Laengen, diese Dateien, dann alle Helden.
 * In der Gruppe ist, wer einen Platz von 1 bis 6 hat, auch wenn sie sich gerade getrennt hat. */
static int stand_helden(const char *pfad, struct struct_hero *ziel)	/* Anzahl, 0 = keiner oder kein Spielstand der Schicksalsklinge. ziel: Platz fuer 6 */
{
	enum { ZUSTAND = 16 + 4, DATEIEN = ZUSTAND + 5952, INHALT = DATEIEN + 286 * 4, ZEITGEBER = 0x2e2c - 0x2d34 };
	FILE *f = fopen(pfad, "rb"); uint8_t *d; long l, p; int i, n = 0, da[6] = { 0 }; uint32_t x; struct struct_hero h, platz[6]; struct struct_modification_timer t[100];
	if (!f) return 0;
	fseek(f, 0, SEEK_END); l = ftell(f); rewind(f);
	if (l < INHALT || l > 16000000 || !(d = malloc((size_t)l))) { fclose(f); return 0; }
	if (fread(d, 1, (size_t)l, f) != (size_t)l) l = 0;
	fclose(f);
	for (p = INHALT, i = 0; l && i < 286; i++) {
		memcpy(&x, d + DATEIEN + 4 * i, 4); if (x > (uint32_t)(l - p)) { l = 0; break; }
		if (i == ARCHIVE_FILE_PHEX2_LTX && x > 12 && !memcmp(d + p, "*spielstand ", 12)) l = 0;	/* eines eigenen Abenteuers */
		else p += (long)x;
	}
	if (l) memcpy(t, d + ZUSTAND + ZEITGEBER, sizeof(t));
	for (; l && l - p >= (long)sizeof(h); p += (long)sizeof(h)) {
		memcpy(&h, d + p, sizeof(h)); h.name[15] = h.alias[15] = 0;
		if (h.typus < 1 || h.typus > HERO_TYPE_WALDELF || h.slot_pos < 1 || h.slot_pos > 6 || da[h.slot_pos - 1]) continue;
		held_loesen(&h, t); platz[h.slot_pos - 1] = h; da[h.slot_pos - 1] = 1;
	}
	free(d);
	for (i = 0; i < 6; i++) if (da[i]) ziel[n++] = platz[i];
	return n;
}
static int gleich_ohne_gross(const char *a, const char *b) { for (; *a && *b; a++, b++) if ((*a >= 'a' && *a <= 'z' ? *a - 32 : *a) != (*b >= 'a' && *b <= 'z' ? *b - 32 : *b)) return 0; return *a == *b; }
static int gleiche_datei(const char *a, const char *b)
{
	FILE *const f = fopen(a, "rb"), *const g = fopen(b, "rb"); int x = 0, y = 1;
	if (f && g) do { x = getc(f); y = getc(g); } while (x == y && x != EOF);
	if (f) fclose(f);
	if (g) fclose(g);
	return x == y;
}
/* Die fuenf Plaetze aus GAMES.NAM in beiden Ordnern, soweit es sie gibt. START ist nur dabei, wenn er nicht mehr der mitgelieferte ist (20534 Bytes, ohne jede geaenderte Datei) */
static int staende(char namen[20][40], char pfade[20][4400], int n, int voll)
{
	const int anfang = n; int o, i, k; char p[4400], g[45], datei[16]; FILE *f; DIR *d; struct dirent *e; struct struct_hero h[6];
	for (o = 0; o < 2; o++) {
		if (!klinge_pfad[o][0]) continue;
		snprintf(p, sizeof(p), "%s/GAMES.NAM", klinge_pfad[o]); if (!(f = fopen(p, "rb"))) continue;
		memset(g, 0, sizeof(g)); i = (int)fread(g, 1, sizeof(g), f); fclose(f); if (i < 45) continue;
		for (i = 0; i < 5 && n < voll; i++) {
			g[9 * i + 8] = 0; if (!g[9 * i]) continue;
			prepare_sg_name(datei, g + 9 * i); strcat(datei, ".GAM"); if (!(d = opendir(klinge_pfad[o]))) break;
			while ((e = readdir(d))) if (gleich_ohne_gross(e->d_name, datei)) {
				struct stat s; snprintf(pfade[n], 4400, "%s/%s", klinge_pfad[o], e->d_name);
				if ((strcmp(datei, "START___.GAM") || (!stat(pfade[n], &s) && s.st_size != 20534)) && stand_helden(pfade[n], h)) {
					for (k = anfang; k < n && !gleiche_datei(pfade[k], pfade[n]); k++) ;	/* das Spiel kopiert Spielstaende aus einem Spielordner, in den es nicht schreiben darf */
					if (k == n) { snprintf(namen[n], 40, "SPIELSTAND %s", g + 9 * i); n++; }
				}
				break;
			}
			closedir(d);
		}
	}
	return n;
}
static void gruppe_aus(const struct struct_hero *h, int n)	/* wie gruppe_laden(), die Helden stehen schon da */
{
	const int kopf = 40; free(gruppe); if (!(gruppe = calloc(1, (size_t)kopf + sizeof(*h) * (size_t)n + 1))) abort();
	sprintf(gruppe, "DSA-GRUPPE 1\n-\n*helden %d\n", n); gruppe_laenge = (long)strlen(gruppe); memcpy(gruppe + gruppe_laenge, h, sizeof(*h) * (size_t)n); gruppe_laenge += (long)sizeof(*h) * n;
	gruppe_n = n; gruppe_naechster = 0;
}
static const struct struct_hero *gruppe_helden(void) { return (const struct struct_hero *)(strchr(strstr(gruppe, "\n*helden ") + 1, '\n') + 1); }

/* Zeile stufe: sind alle stark genug? 1 = weiter. Gesperrt wird nie, denn mit den Helden des Originals (Stufe 1) kaeme sonst niemand hinein */
static int stark_genug(const struct struct_hero *h, int n)
{
	char z[400]; size_t l; int i, k = 0;
	l = (size_t)snprintf(z, sizeof(z), "DIESES ABENTEUER IST F\x9aR HELDEN AB STUFE %d. ZU SCHWACH:", skript_stufe());
	for (i = 0; i < n; i++) if (h[i].level < skript_stufe()) l += (size_t)snprintf(z + l, sizeof(z) - l, "%s %s (STUFE %d)", k++ ? "," : "", h[i].alias, h[i].level);
	return !k || GUI_radio(z, 2, "TROTZDEM SPIELEN", "ZUR\x9a" "CK") == 1;
}

/* Helden beim Laden eines Spielstands, von START.GAM oder aus der Uebergabe */
int abenteuer_held_lesen(int datei, struct struct_hero *held)
{
	int n;
	if (gruppe && !rueckkehr) {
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
	static char namen[20][40], pfade[20][4400]; char *z[20]; int n, i, w, g; struct struct_hero h[6]; const int breite = g_textbox_width;
	if (!abenteuer_eigenstaendig()) return 0;
	free(gruppe); gruppe = NULL; uebernommen = zuletzt_uebernommen = 0;
	for (;;) {
		g = gruppen(namen, pfade); n = staende(namen, pfade, g, 20);	/* erst die Gruppen am Ende eines Abenteuers, dann die Spielstaende der Schicksalsklinge */
		w = GUI_radio((char *)skript_titel(), (signed char)(n ? 3 : 2), "NEU BEGINNEN", "SPIELSTAND LADEN", "HELDEN \x9a" "BERNEHMEN");
		if (w == 1) { char p[1024]; if (stark_genug(h, stand_helden(dsa_platform_resolve_path("START___.GAM", p, sizeof(p)), h))) return 1; continue; }
		if (w != 3) return 0;
		for (i = 0; i < 20; i++) z[i] = i < n ? namen[i] : NULL;
		g_textbox_width = 5;
		w = GUI_radio("WELCHE GRUPPE KOMMT MIT? SIE BRINGT IHRE AUSR\x9aSTUNG MIT.", (signed char)n, z[0], z[1], z[2], z[3], z[4], z[5], z[6], z[7], z[8], z[9], z[10], z[11], z[12], z[13], z[14], z[15], z[16], z[17], z[18], z[19]);
		g_textbox_width = breite; if (w < 1 || w > n) continue;
		if (w <= g) { if (!gruppe_laden(pfade[w - 1])) continue; memcpy(h, gruppe_helden(), sizeof(*h) * (size_t)gruppe_n); }
		else { i = stand_helden(pfade[w - 1], h); if (!i) continue; gruppe_aus(h, i); }
		if (stark_genug(h, gruppe_n)) return 1;
		free(gruppe); gruppe = NULL;
	}
}

/* ---------- zurueck in die Schicksalsklinge ----------
 * Beim Laden eines Spielstands: Helden, die in einem Abenteuer waren, ersetzen die gleichen (Name, Typ, Geschlecht) in der Gruppe. Ort, Zeit und Fortschritt bleiben.
 * Eigene Gegenstaende werden zu ihrem Vorbild, der naechste Spielstand bleibt damit einer des Originals. */
int abenteuer_rueckkehrer(void)	/* gibt es Gruppen? Nur in der Schicksalsklinge */
{
	static char namen[20][40], pfade[20][4400]; char s[4096];
	if (abenteuer_eigenstaendig()) return 0;
	free(gruppe); gruppe = NULL; rueckkehr = 0; uebergabe_pfad[0] = 0; if (GANZER_PFAD("SPIELSTAND", s, sizeof(s))) snprintf(uebergabe_pfad, sizeof(uebergabe_pfad), "%s/UEBERGABE", s);
	return gruppen(namen, pfade);
}
int abenteuer_rueckkehr_waehlen(void)	/* 1 = eine Gruppe gewaehlt */
{
	static char namen[20][40], pfade[20][4400]; char *z[20]; const int breite = g_textbox_width, n = gruppen(namen, pfade); int i, w;
	for (i = 0; i < 20; i++) z[i] = i < n ? namen[i] : NULL;
	g_textbox_width = 5;
	w = GUI_radio("AUS WELCHEM ABENTEUER KEHREN DIE HELDEN ZUR\x9a" "CK?", (signed char)n, z[0], z[1], z[2], z[3], z[4], z[5], z[6], z[7], z[8], z[9], z[10], z[11], z[12], z[13], z[14], z[15], z[16], z[17], z[18], z[19]);
	g_textbox_width = breite; rueckkehr = w >= 1 && w <= n && gruppe_laden(pfade[w - 1]);
	if (rueckkehr) uebernommen = 0;
	return rueckkehr;
}
static void in_vorbilder(struct struct_hero *h, const char *steckbriefe)
{
	const char *t; struct skript_gegenstand s; int i, k;
	for (i = 0; i < NR_HERO_INVENTORY_SLOTS; i++) {
		struct inventory *const p = &h->inventory[i]; int wie = 0; const int id = p->item_id; if (id < SKRIPT_GEGENSTAND_ERSTER) continue;
		for (t = steckbriefe; t && *t && !wie; t = strchr(t, '\n'), t = t ? t + 1 : NULL) {
			if (!strncmp(t, "*helden ", 8)) break;
			if (steckbrief_lesen(t, &s) == id) { wie = s.wie; k = g_itemsdat[wie].flags.stackable && p->quantity > 1 ? p->quantity : 1; h->load = (signed short)(h->load + (g_itemsdat[wie].weight - s.gewicht) * k); }
		}
		if (wie) p->item_id = (signed short)wie; else { memset(p, 0, sizeof(*p)); h->num_filled_inv_slots--; }
	}
}
/* Der Held h des Spielstands bekommt den Stand x aus dem Abenteuer. Was an Ort und Gruppe haengt, bleibt. Die Zeitgeber t galten seinem alten Stand. 1 = es ist derselbe Held */
static int derselbe(const struct struct_hero *h, const struct struct_hero *x) { return h->typus && h->typus == x->typus && h->sex == x->sex && !memcmp(h->name, x->name, sizeof(x->name)); }
static void held_ersetzen(struct struct_hero *h, struct struct_hero x, struct struct_modification_timer *t)
{
	int j;
	if (h->timer_id) for (j = 0; j < 100; j++) if (t[j].target == h->timer_id) memset(&t[j], 0, sizeof(t[j]));
	in_vorbilder(&x, gruppe); x.timer_id = 0; x.target_object_id = 0;
	x.group_id = h->group_id; x.slot_pos = h->slot_pos; x.temple_id = h->temple_id; x.jail = h->jail; x.viewdir = h->viewdir; x.actor_sprite_id = h->actor_sprite_id;
	x.recipe_id = h->recipe_id; x.recipe_timer = h->recipe_timer; x.alchemy_inn_typeindex = h->alchemy_inn_typeindex; x.start_gear__monolith_reward |= h->start_gear__monolith_reward;
	*h = x;
}
static struct struct_hero gruppe_held(int k) { struct struct_hero x; memcpy(&x, (const char *)gruppe_helden() + sizeof(x) * (size_t)k, sizeof(x)); return x; }
void abenteuer_rueckkehr(void)	/* nach dem Laden */
{
	char z[300]; size_t l; int i, k, n = 0;
	if (!rueckkehr) return;
	rueckkehr = 0; if (!gruppe) return;
	l = (size_t)snprintf(z, sizeof(z), "ZUR\x9a" "CKGEKEHRT:");
	for (i = 0; i < 6; i++) for (k = 0; k < gruppe_n; k++) {
		const struct struct_hero x = gruppe_held(k); if (!derselbe(get_hero(i), &x)) continue;
		held_ersetzen(get_hero(i), x, gs_modification_timers); l += (size_t)snprintf(z + l, sizeof(z) - l, "%s %s", n++ ? "," : "", x.alias); break;
	}
	free(gruppe); gruppe = NULL; g_request_refresh = 1;
	GUI_output(n ? z : "KEINER DIESER HELDEN IST IN DER GRUPPE DIESES SPIELSTANDS. ES BLEIBT ALLES, WIE ES WAR.");
}

/* ---------- am Ende eines Abenteuers: die Helden gleich in einen Spielstand der Schicksalsklinge schreiben ----------
 * Danach laedt ihn auch das Original unter DOSBox. Getauscht werden nur die Bloecke der Helden und ihre Zeitgeber, alles andere bleibt Byte fuer Byte, die Laenge auch.
 * Davor kommt die alte Datei als .BAK daneben, ohne sie wird nichts geschrieben. */
static uint8_t *datei_lesen(const char *p, long *l)
{
	FILE *f = fopen(p, "rb"); uint8_t *d = NULL; if (!f) return NULL;
	fseek(f, 0, SEEK_END); *l = ftell(f); rewind(f);
	if (*l > 0 && *l < 16000000 && (d = malloc((size_t)*l)) && fread(d, 1, (size_t)*l, f) != (size_t)*l) { free(d); d = NULL; }
	fclose(f); return d;
}
/* Tauscht die Helden der gruppe in der Datei d. Anzahl, 0 = keiner passt. dort_mehr: einer hat dort mehr Erfahrung. Das kann vom Speichern kommen (kostet je 1 AP),
 * oder die Gruppe stammt nicht von dort (die Helden des Originals heissen ueberall gleich): abenteuer_heimkehr() fragt dann nach */
static int dort_mehr;
static int stand_ersetzen(uint8_t *d, long l)
{
	enum { ZUSTAND = 16 + 4, DATEIEN = ZUSTAND + 5952, INHALT = DATEIEN + 286 * 4, ZEITGEBER = ZUSTAND + 0x2e2c - 0x2d34 };
	dort_mehr = 0; long p = INHALT; int i, k, n = 0; uint32_t x; struct struct_hero h; struct struct_modification_timer t[100];
	for (i = 0; i < 286; i++) { memcpy(&x, d + DATEIEN + 4 * i, 4); p += (long)x; }	/* stand_helden() hat die Laengen schon geprueft */
	memcpy(t, d + ZEITGEBER, sizeof(t));
	for (; l - p >= (long)sizeof(h); p += (long)sizeof(h)) {
		memcpy(&h, d + p, sizeof(h)); if (h.slot_pos < 1 || h.slot_pos > 6) continue;
		for (k = 0; k < gruppe_n; k++) {
			const struct struct_hero neu = gruppe_held(k); if (!derselbe(&h, &neu)) continue;
			if (h.ap > neu.ap) dort_mehr = 1;
			held_ersetzen(&h, neu, t); memcpy(d + p, &h, sizeof(h)); n++; break;
		}
	}
	memcpy(d + ZEITGEBER, t, sizeof(t)); return n;
}
static int stand_schreiben(const char *pfad)
{
	char bak[4410]; long l; int gut = 0; uint8_t *d = datei_lesen(pfad, &l); if (!d) return 0;
	snprintf(bak, sizeof(bak), "%s", pfad); strcpy(bak + strlen(bak) - 3, "BAK");
	if (datei_sicher_schreiben(bak, d, (size_t)l) && stand_ersetzen(d, l)) gut = datei_sicher_schreiben(pfad, d, (size_t)l);
	free(d); return gut;
}
void abenteuer_heimkehr(void)
{
	static char namen[20][40], pfade[20][4400]; char p[4400], zwilling[4400]; char *z[6]; int i, k, n, w, gut, breite = g_textbox_width;
	if (!abenteuer_eigenstaendig() || !uebergabe_pfad[0]) return;
	snprintf(p, sizeof(p), "%s/%s.GRP", UEBERGABE, skript_kuerzel()); if (access(p, 0) || !gruppe_laden(p)) return;
	for (i = k = 0, n = staende(namen, pfade, 0, 20); i < n && k < 5; i++) {
		long l; uint8_t *d = datei_lesen(pfade[i], &l); const int passt = d && stand_ersetzen(d, l); free(d); if (!passt) continue;
		if (k != i) { strcpy(namen[k], namen[i]); strcpy(pfade[k], pfade[i]); }
		k++;
	}
	if (k) {
		z[0] = "NEIN"; for (i = 0; i < 5; i++) z[i + 1] = i < k ? namen[i] : NULL;
		g_textbox_width = 6;
		w = GUI_radio("SOLLEN DIE HELDEN SO, WIE SIE JETZT SIND, IN EINEN SPIELSTAND DER SCHICKSALSKLINGE? ORT UND FORTSCHRITT BLEIBEN DORT GLEICH.", (signed char)(k + 1), z[0], z[1], z[2], z[3], z[4], z[5]) - 2;
		g_textbox_width = breite;
		if (w >= 0 && w < k) { long l; uint8_t *d = datei_lesen(pfade[w], &l); if (d) stand_ersetzen(d, l); free(d); }
		if (w >= 0 && w < k && (!dort_mehr || GUI_bool("DORT HABEN DIE HELDEN MEHR ERFAHRUNG ALS JETZT. TROTZDEM ERSETZEN?"))) {
			/* staende() nennt gleiche Dateien im Ordner fuer Spielstaende und im Spielordner nur einmal: dann beide schreiben */
			const char *const e = strrchr(pfade[w], '/'); const size_t vorn = strlen(klinge_pfad[0]);
			zwilling[0] = 0; if (vorn && klinge_pfad[1][0] && e == pfade[w] + vorn && !strncmp(pfade[w], klinge_pfad[0], vorn)) { snprintf(zwilling, sizeof(zwilling), "%s%s", klinge_pfad[1], e ? e : "/"); if (!gleiche_datei(pfade[w], zwilling)) zwilling[0] = 0; }
			gut = stand_schreiben(pfade[w]); if (gut && zwilling[0]) gut = stand_schreiben(zwilling) ? 1 : 2;
			GUI_output(gut == 1 ? "GESCHRIEBEN. DER ALTE SPIELSTAND LIEGT ALS .BAK DANEBEN." : gut ? "GESCHRIEBEN, ABER NUR IM ORDNER F\x9aR SPIELST\x8eNDE. IN DEN SPIELORDNER DARF DAS SPIEL NICHT SCHREIBEN." : "DER SPIELSTAND L\x8eSST SICH NICHT SCHREIBEN. ER IST UNVER\x8eNDERT.");
#if defined(__EMSCRIPTEN__)
			dsa_platform_sync_savegames();
#endif
		}
	}
	free(gruppe); gruppe = NULL; gruppe_n = 0;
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
 *   *dungeon 1 grab 0123a5b6...         ebenso. Dahinter - : Plan des Spiels, die geaenderte Datei liegt selbst im Spielstand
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

/* Der Text des Spielstands waechst, so weit er muss. Seit der Spielstand Dateien ueber 64 KB aufnimmt (datei_kopieren in haken.c), gibt es keine feste Grenze */
static char *stand_z; static size_t stand_platz;
static void stand_mehr(size_t n, size_t dazu) { if (n + dazu + 1 > stand_platz) { stand_platz = (n + dazu + 1) * 2; if (!(stand_z = realloc(stand_z, stand_platz))) abort(); } }

int abenteuer_sichern(void)	/* 0 = misslungen, dann darf der alte Spielstand nicht weg */
{
	char *z, p[80]; FILE *f; int i, k, l, d, nummer; size_t n; const char *name; const uint8_t *b; uint8_t *jetzt = NULL; long jl;

	if (!abenteuer_eigenstaendig()) return 1;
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
		if (!b) z[n++] = '-';	/* Plan des Spiels: seine Datei liegt selbst im Spielstand, karten_erneuern() */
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
	if (!access(STANDDATEI, 0)) chmod(STANDDATEI, 0666);
	if (datei_sicher_schreiben(STANDDATEI, z, n)) return 1;
	fprintf(stderr, "Skript: die Merker lassen sich nicht speichern\n"); return 0;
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
	for (d = 0; d < 2; d++) for (i = 1; (n = gebiet(d, i, p, &b, &l)); i++) {	/* was fehlt, holt das Spiel frisch. Ein Plan des Spiels unter derselben Nummer bleibt, mit offenen Tueren und Erkundetem */
		if (!b) { snprintf(kopf, sizeof(kopf), "*%s %d %.60s -\n", d ? "dungeon" : "ort", i, n); if (zeile_mit(stand_text, kopf)) continue; }
		chmod(p, 0666); unlink(p);
	}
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
static int stand_gehoert(int h, char name[201], int *v)	/* aus welchem Abenteuer? 0 = aus keinem eigenen */
{
	static uint32_t laengen[286]; char kopf[300]; const long anfang = 16 + 4 + 5952; long da = anfang + (long)sizeof(laengen); int i, n = 0;

	lseek(h, anfang, SEEK_SET);
	if (read(h, laengen, sizeof(laengen)) == (int)sizeof(laengen) && laengen[ARCHIVE_FILE_PHEX2_LTX]) {
		for (i = 0; i < ARCHIVE_FILE_PHEX2_LTX; i++) da += (long)laengen[i];	/* ganze 32 Bit, siehe datei_kopieren in haken.c */
		lseek(h, da, SEEK_SET); n = read(h, kopf, sizeof(kopf) - 1);
	}
	lseek(h, 0, SEEK_SET); kopf[n > 0 ? n : 0] = 0;
	return sscanf(kopf, "*spielstand %d %200[^\n]", v, name) == 2;
}
int abenteuer_passt(int h)
{
	char name[201] = ""; int v = 0;

	if (!abenteuer_eigenstaendig()) return 1;
	if (!stand_gehoert(h, name, &v)) { GUI_output("DIESER SPIELSTAND STAMMT NICHT AUS DIESEM ABENTEUER ODER IST ZU ALT."); return 0; }
	if (strcmp(name, ordnername())) { char z[400]; snprintf(z, sizeof(z), "DIESER SPIELSTAND GEH\x99RT ZU EINEM ANDEREN ABENTEUER: %s", name); GUI_output(z); return 0; }
	if (v > skript_version()) { char z[200]; snprintf(z, sizeof(z), "DIESER SPIELSTAND STAMMT AUS VERSION %d DES ABENTEUERS, HIER L\x8eUFT NUR VERSION %d.", v, skript_version()); GUI_output(z); return 0; }
	return 1;
}

/* Bis 27.12.2026 speicherten eigenstaendige Abenteuer im Ordner der Schicksalsklinge und schrieben dort ihre Namen in GAMES.NAM. Hat das Abenteuer noch
 * keinen Stand im eigenen Ordner, ziehen seine Staende um, und die Liste dort nennt wieder die Dateien der Schicksalsklinge. Geloescht wird nichts */
static int ist_stand(const char *n) { const size_t l = strlen(n); return l == 12 && gleich_ohne_gross(n + 8, ".GAM"); }
static void stand_name(const char *datei, char *z) { int l = 8; memset(z, 0, 9); memcpy(z, datei, 8); while (l > 1 && z[l - 1] == '_') z[--l] = 0; }
static void staende_umziehen(const char *von)
{
	char hier[45], dort[45], namen[5][16], p[4400], name[201]; DIR *d; struct dirent *e; FILE *f; int i, k, n = 0, h, v, frei = 0;

	if (!von[0] || !standordner[0] || !strcmp(von, standordner) || !(d = opendir("."))) return;
	while ((e = readdir(d))) n += ist_stand(e->d_name);
	closedir(d); if (n || !(d = opendir(von))) return;
	while (n < 5 && (e = readdir(d))) {
		if (!ist_stand(e->d_name)) continue;
		snprintf(p, sizeof(p), "%s/%s", von, e->d_name); if ((h = open(p, O_RDONLY | O_BINARY)) == -1) continue;
		if (stand_gehoert(h, name, &v) && !strcmp(name, ordnername())) strcpy(namen[n++], e->d_name);
		close(h);
	}
	closedir(d); if (!n) return;
	if (!(f = fopen("GAMES.NAM", "rb"))) return;
	k = (int)fread(hier, 1, 45, f); fclose(f); if (k != 45) return;
	for (i = k = 0; i < n; i++) {
		snprintf(p, sizeof(p), "%s/%s", von, namen[i]); if (rename(p, namen[i])) continue;
		stand_name(namen[i], hier + 9 * k++);
	}
	if (!k || !datei_sicher_schreiben("GAMES.NAM", hier, 45)) return;
	fprintf(stderr, "%d Spielstaende aus %s umgezogen\n", k, von);

	snprintf(p, sizeof(p), "%s/GAMES.NAM", von); if (!(f = fopen(p, "rb"))) return;
	i = (int)fread(dort, 1, 45, f); fclose(f); if (i != 45) return;
	for (i = 0; i < 5; i++) {	/* Plaetze, die das Abenteuer belegt hatte: die umgezogenen und LEER 1 bis 5 */
		char *const platz = dort + 9 * i; char z[9]; int weg = !strncmp(platz, "LEER ", 5); platz[8] = 0;
		for (k = 0; k < n; k++) { stand_name(namen[k], z); weg |= gleich_ohne_gross(z, platz); }
		if (weg) { memset(platz, 0, 9); frei++; }
	}
	if (!frei) return;
	if ((d = opendir(von))) {
		while (frei && (e = readdir(d))) {
			char z[9]; int belegt = 0;
			if (!ist_stand(e->d_name)) continue;
			snprintf(p, sizeof(p), "%s/%s", von, e->d_name); if ((h = open(p, O_RDONLY | O_BINARY)) == -1) continue;
			v = stand_gehoert(h, name, &v); close(h); if (v) continue;	/* Stand eines anderen Abenteuers: das holt ihn selbst */
			stand_name(e->d_name, z);
			for (i = 0; i < 5; i++) { char w[9]; int j; for (j = 0; j < 8; j++) { const char c = dort[9 * i + j]; w[j] = !c && !strlen(dort + 9 * i) ? 0 : c; if (!c) break; if (c == ' ' || c == '.') w[j] = '_'; } w[j] = 0; belegt |= gleich_ohne_gross(w, z); }
			for (i = 0; i < 5 && !belegt; i++) if (!dort[9 * i]) { strcpy(dort + 9 * i, z); frei--; break; }
		}
		closedir(d);
	}
	for (i = 0; i < 5; i++) if (!dort[9 * i]) sprintf(dort + 9 * i, "SPIEL %d", i);
	snprintf(p, sizeof(p), "%s/GAMES.NAM", von); datei_sicher_schreiben(p, dort, 45);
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
