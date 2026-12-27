/*
 * neuladen.c - das Abenteuer neu laden, waehrend das Spiel laeuft. Beschreibung: docs/live-skript.md
 *
 * Ausloeser: F9 (abenteuer_neuladen_taste, setzt die Plattform) oder, mit der Umgebungsvariablen DSA_BEOBACHTEN=1,
 * eine geaenderte Datei im Ordner des Abenteuers. Ausgefuehrt wird an einer ruhigen Stelle: zu Beginn eines Durchgangs
 * von game_loop(), wenn kein Kampf und kein Ereignis laeuft und die Gruppe in einem Ort oder Dungeon steht.
 *
 * Ablauf, wie Speichern und Laden, nur ohne Datei dazwischen:
 * 1. Gebiet und Stand des Abenteuers wegschreiben: load_area_description(0), abenteuer_sichern() nach TEMP/PHEX2.LTX
 * 2. Alle Variablen der Module (zustand.h) beiseitelegen und die vom Programmstart einsetzen, dann alles neu laden
 * 3. Gelungen: den Stand einlesen wie nach dem Laden eines Spielstands. Ueber die Namen finden Merker, Orte, Dungeons und
 *    Gegenstaende ihren neuen Platz, Karten entstehen aus den heutigen Dateien plus dem, was der Spieler veraendert hat.
 *    Fehler: die beiseitegelegten Variablen zurueck, Meldung zeigen, mit der alten Fassung weiterspielen.
 * Der Speicher der alten Fassung wird nie freigegeben: Zeiger darauf koennen noch im Spiel stehen. Pro Neuladen bleiben
 * so einige hundert KB liegen, fuer eine Sitzung beim Schreiben eines Abenteuers ist das ohne Belang.
 */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#pragma pack(push, 8)	/* das Spiel wird mit -fpack-struct uebersetzt, struct stat hat unter Windows aber Luecken */
#include <sys/stat.h>
#pragma pack(pop)
#include <dirent.h>
#if defined(_WIN32)
#define GANZER_PFAD(p, z, n) _fullpath(z, p, n)
#else
#include <limits.h>
#define GANZER_PFAD(p, z, n) realpath(p, z)
#endif

#include "v302de.h"
#include "abenteuer.h"
#include "skript.h"
#include "seg028.h"
#include "seg097.h"
#include "seg096.h"

int abenteuer_neuladen_taste;

typedef const struct abenteuer_zustand *(*zustand_liste)(void);
static const zustand_liste module[] = { skript_zustand, skript_abenteuer_zustand, daten_zustand, welt_zustand, ressourcen_zustand, abenteuer_zustand, pruefung_zustand };
#define MODULE ((int)(sizeof(module) / sizeof(module[0])))

/* Abbild der Variablen: alle = auch die Tabellen des Spiels */
static char *abbild(int alle)
{
	size_t n = 1; int m; const struct abenteuer_zustand *z; char *b, *p;
	for (m = 0; m < MODULE; m++) for (z = module[m](); z->p; z++) if (alle || !z->spiel) n += z->n;
	if (!(b = p = malloc(n))) abort();
	for (m = 0; m < MODULE; m++) for (z = module[m](); z->p; z++) if (alle || !z->spiel) { memcpy(p, z->p, z->n); p += z->n; }
	return b;
}
static void einsetzen(const char *b, int alle)
{
	int m; const struct abenteuer_zustand *z;
	for (m = 0; m < MODULE; m++) for (z = module[m](); z->p; z++) if (alle || !z->spiel) { memcpy(z->p, b, z->n); b += z->n; }
}

static char *anfang;				/* die Variablen vom Programmstart, vor dem ersten Laden */
static char ordner[4400], unten[4400];		/* ganze Pfade: das Spiel wechselt nach dem Start in den Ordner der Spielstaende */
static char meldung[700];
static jmp_buf *abbruch;			/* waehrend des Neuladens: Fehler, die sonst das Spiel beenden, kehren hierher zurueck */
static int wunsch, beobachten;
static unsigned long stand_geladen, stand_zuletzt; static time_t geprueft;
static int hinweis_offen; static time_t hinweis_seit;	/* "NEU GELADEN" in der Ortszeile, ohne Wegklicken */

static void ganz(const char *p, char *z, size_t n) { if (!p) { z[0] = 0; return; } if (!GANZER_PFAD(p, z, n)) snprintf(z, n, "%s", p); }

/* Aenderungen im Ordner erkennen: Name, Groesse und Zeit jeder Datei, tief Ebenen Unterordner (bilder/gebaeude/<name>/). quelle/ sind Vorlagen des Autors, das Spiel liest sie nicht */
static unsigned long fingerabdruck(const char *o, int tief)
{
	DIR *d = opendir(o); struct dirent *e; unsigned long summe = 0; char p[4700]; struct stat s;
	if (!d) return 0;
	while ((e = readdir(d))) {
		unsigned long h = 5381; const char *c;
		if (e->d_name[0] == '.') continue;
		snprintf(p, sizeof(p), "%s/%s", o, e->d_name);
		if (stat(p, &s)) continue;
		if (S_ISDIR(s.st_mode)) { if (tief && strcmp(e->d_name, "quelle")) summe += fingerabdruck(p, tief - 1) * 31; continue; }
		for (c = e->d_name; *c; c++) h = h * 33 + (unsigned char)*c;
		summe += h ^ ((unsigned long)s.st_size * 2654435761u) ^ ((unsigned long)s.st_mtime * 40503u);	/* Summe: die Reihenfolge im Ordner zaehlt nicht */
	}
	closedir(d);
	return summe;
}

void abenteuer_neuladen_vorbereiten(const char *o, const char *u)
{
	const char *b = getenv("DSA_BEOBACHTEN");
	if (!anfang) anfang = abbild(0);
	ganz(o, ordner, sizeof(ordner)); ganz(u, unten, sizeof(unten));
	beobachten = b && *b && *b != '0';
	if (beobachten) { stand_geladen = stand_zuletzt = fingerabdruck(ordner, 3); geprueft = time(NULL); fprintf(stderr, "Neu laden: beobachte %s\n", ordner); }
}

void abenteuer_neuladen_fehler(const char *text)
{
	if (!abbruch) return;
	snprintf(meldung, sizeof(meldung), "%s", text); longjmp(*abbruch, 1);
}
const char *abenteuer_neuladen_meldung(void) { return meldung; }

/* Meldung im Spiel: in der Schrift des Spiels, Unbekanntes als ? */
static void zeigen(const char *kopf, const char *text)
{
	char z[600], s[4]; int n = snprintf(z, sizeof(z), "%s", kopf);
	for (; *text && n < (int)sizeof(z) - 4; text++) {
		const unsigned char c = (unsigned char)*text; int l = 1;
		if (c >= 0xc0) { l = c >= 0xf0 ? 4 : c >= 0xe0 ? 3 : 2; }
		memcpy(s, text, (size_t)l); s[l] = 0; text += l - 1;
		if (skript_schrift(s, z + n, (int)sizeof(z) - n) > 0) n += (int)strlen(z + n); else z[n++] = '?';
		z[n] = 0;
	}
	GUI_output(z);
}

/* Aus dem Original in ein Abenteuer (menue.c). 1 = es laeuft. Bei einem Fehler: Meldung, und das Original bleibt, wie es war */
int abenteuer_wechseln(const char *pfad)
{
	char ergaenzt[64], *alt; const char *u = NULL; jmp_buf sprung; volatile int gut = 0;

	meldung[0] = 0;
	skript_ordner(pfad, ergaenzt, sizeof(ergaenzt));
	if (ergaenzt[0] && !(u = abenteuer_suchen(ergaenzt, pfad))) snprintf(meldung, sizeof(meldung), "es baut auf %s auf, und das fehlt", ergaenzt);
	else {
		alt = abbild(1); abenteuer_neuladen_vorbereiten(pfad, u); abenteuer_ordner_nennen(ordner); g_skript_da = 1;
		abbruch = &sprung;
		if (!setjmp(sprung)) gut = abenteuer_neu_einlesen(ordner, unten[0] ? unten : NULL, meldung, sizeof(meldung));
		abbruch = NULL;
		if (!gut) { einsetzen(alt, 1); g_skript_da = 0; ordner[0] = unten[0] = 0; beobachten = 0; abenteuer_ordner_nennen(NULL); }
		free(alt);
	}
	if (gut) { abenteuer_ordner_geprueft(); return 1; }
	fprintf(stderr, "Abenteuer %s: %s\n", pfad, meldung);
	zeigen("DAS ABENTEUER L\x8e" "SST SICH NICHT LADEN.\x40\x40", meldung);
	return 0;
}

int abenteuer_neu_laden(void)
{
	char *alt; jmp_buf sprung; volatile int gut = 0; const clock_t beginn = clock();

	meldung[0] = 0; wunsch = 0;
	if (!anfang || !ordner[0]) { snprintf(meldung, sizeof(meldung), "kein Abenteuer aus einem Ordner geladen"); fprintf(stderr, "Neu laden: %s\n", meldung); return 0; }
	if (beobachten) stand_geladen = stand_zuletzt = fingerabdruck(ordner, 3);	/* auch nach einem Fehler erst bei der naechsten Aenderung wieder */
	load_area_description(0);	/* Karte, Automap und Orte des Gebiets nach TEMP */
	if (!abenteuer_sichern()) {	/* sonst kaeme danach ein alter Stand der Merker zurueck */
		snprintf(meldung, sizeof(meldung), "die Merker lassen sich nicht nach TEMP schreiben, ist die Platte voll?");
		load_area_description(2);
		fprintf(stderr, "Neu laden: Fehler, die alte Fassung laeuft weiter: %s\n", meldung);
		zeigen("NEU LADEN GEHT NICHT, DIE ALTE FASSUNG L\x8e" "UFT WEITER.\x40\x40", meldung);
		return 0;
	}				/* Merker, Gegenstaende, Kaempfe und Aenderungen an eigenen Karten nach TEMP/PHEX2.LTX */
	alt = abbild(1); einsetzen(anfang, 0);
	abbruch = &sprung;
	if (!setjmp(sprung)) gut = abenteuer_neu_einlesen(ordner, unten[0] ? unten : NULL, meldung, sizeof(meldung));
	abbruch = NULL;
	if (!gut) {
		einsetzen(alt, 1); free(alt);
		load_area_description(2);
		fprintf(stderr, "Neu laden: Fehler, die alte Fassung laeuft weiter: %s\n", meldung);
		zeigen("NEU LADEN GEHT NICHT, DIE ALTE FASSUNG L\x8e" "UFT WEITER.\x40\x40", meldung);
		g_request_refresh = 1;
		return 0;
	}
	free(alt);
	abenteuer_lesen();		/* wie nach dem Laden eines Spielstands, siehe paket.c */
	abenteuer_gegenstaende();
	g_area_prepared = AREA_TYPE_NONE; g_request_refresh = 1;
	load_area_description(2);
	abenteuer_geladen();
	hinweis_offen = 1; hinweis_seit = 0;
	printf("Neu geladen: %s (%ld ms)\n", ordner, (long)((clock() - beginn) * 1000 / CLOCKS_PER_SEC)); fflush(stdout);
	return 1;
}

/* An jedem Durchgang von game_loop(). Ruhig ist es, wenn kein Kampf laeuft und die Gruppe in einem Ort oder Dungeon steht */
void abenteuer_neuladen_pruefen(void)
{
	const int ruhig = g_game_state == GAME_STATE_MAIN && !g_in_fight && (gs_town_id != TOWN_ID_NONE || gs_dungeon_id != DUNGEON_ID_NONE);

	/* Hinweis: erst wenn der Ort neu gezeichnet ist, nach drei Sekunden wieder der Ortsname */
	if (hinweis_offen && ruhig && !g_request_refresh) { GUI_print_loc_line((char*)"NEU GELADEN."); hinweis_offen = 0; hinweis_seit = time(NULL); }
	else if (hinweis_seit && time(NULL) - hinweis_seit >= 3) { hinweis_seit = 0; if (ruhig) g_request_refresh = 1; }
	if (abenteuer_neuladen_taste) { abenteuer_neuladen_taste = 0; wunsch = 1; }
	if (beobachten && time(NULL) != geprueft) {	/* hoechstens einmal je Sekunde; erst laden, wenn der Ordner eine Sekunde lang gleich bleibt */
		const unsigned long f = fingerabdruck(ordner, 3);
		geprueft = time(NULL);
		if (f != stand_geladen && f == stand_zuletzt) wunsch = 1;
		stand_zuletzt = f;
	}
	if (!wunsch || !ruhig) return;
	abenteuer_neu_laden();
}
