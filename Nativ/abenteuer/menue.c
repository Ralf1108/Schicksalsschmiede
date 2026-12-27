/*
 * menue.c - das Startmenue "WAS SOLL GESTARTET WERDEN?" mit SONDEROPTIONEN: aus dem Original in den Skriptmodus
 *
 * Das Spiel startet als Original in C. Erst wer hier ein Abenteuer waehlt, wechselt zu den Skripten, wie mit --skript oder
 * --abenteuer beim Start. Zur Auswahl steht, was unter abenteuer/ im Ordner der Spielstaende, im Spielordner oder beim
 * Programm liegt. Ein Fehler im Abenteuer wird gemeldet, das Original bleibt dann, wie es war.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#if defined(_WIN32)
#include <io.h>
#endif

#include "v302de.h"
#include "abenteuer.h"
#include "skript.h"
#include "seg002.h"
#include "seg097.h"
#include "seg120.h"

#define JE_SEITE 14

static struct eintrag { char titel[40], *pfad; } liste[64];
static int liste_n;

static int vergleich(const void *a, const void *b) { return strcmp(((const struct eintrag *)a)->titel, ((const struct eintrag *)b)->titel); }

static void liste_lesen(void)
{
	const char *pfad, *name; char titel[200], z[200]; int i, l;

	for (i = 0; i < liste_n; i++) free(liste[i].pfad);
	for (liste_n = i = 0; liste_n < 64 && (pfad = abenteuer_mitgeliefert(i, &name)); i++) {
		struct eintrag *const e = &liste[liste_n++];
		if (!strcmp(name, "schicksalsklinge")) strcpy(titel, "Die Schicksalsklinge als Skript");
		else if (!skript_ordner_titel(pfad, titel, sizeof(titel))) snprintf(titel, sizeof(titel), "%s", name);
		if (skript_schrift(titel, z, sizeof(z)) <= 0 && skript_schrift(name, z, sizeof(z)) <= 0) strcpy(z, "?");
		if ((l = (int)strlen(z)) > 34) strcpy(z + 31, "...");
		strcpy(e->titel, z);
		if (!(e->pfad = malloc(strlen(pfad) + 1))) abort();
		strcpy(e->pfad, pfad);
	}
	qsort(liste, (size_t)liste_n, sizeof(liste[0]), vergleich);
}

/* Was main() vor dem Menue fuer das Original getan hat, noch einmal fuer das Abenteuer */
static int wechseln(const char *pfad)
{
	int datei;

	if (!abenteuer_wechseln(pfad)) return 0;
	prepare_dirs();	/* TEMP im eigenen Ordner leeren */
	abenteuer_gegenstaende();
	skript_beginn_ort(); skript_beginn_zeit();
	if ((datei = load_regular_file(ARCHIVE_FILE_GAMES_NAM)) != -1) { read(datei, (uint8_t *)&g_savegame_names, 45); close(datei); }	/* eigene Spielstaende */
	return 1;
}

static int abenteuer_auswahl(void)	/* 1 = ein Abenteuer laeuft */
{
	static char frage[] = "WELCHES ABENTEUER?", weitere[] = "WEITERE ...", zurueck[] = "ZUR\x9a" "CK",
		keine[] = "KEIN ABENTEUER GEFUNDEN. ABENTEUER LIEGEN ALS ORDNER UNTER \"ABENTEUER\" NEBEN DEM PROGRAMM.";
	char *z[JE_SEITE + 2]; int ab = 0, i, n, k, w;

	liste_lesen();
	if (!liste_n) { GUI_output(keine); return 0; }
	for (;;) {
		n = liste_n - ab > JE_SEITE ? JE_SEITE : liste_n - ab;
		for (i = 0; i < JE_SEITE + 2; i++) z[i] = NULL;
		for (k = 0; k < n; k++) z[k] = liste[ab + k].titel;
		if (liste_n > JE_SEITE) z[k++] = weitere;
		z[k++] = zurueck;
		w = GUI_radio(frage, (signed char)k, z[0], z[1], z[2], z[3], z[4], z[5], z[6], z[7], z[8], z[9], z[10], z[11], z[12], z[13], z[14], z[15]);
		if (w < 1 || w == k) return 0;
		if (w > n) { ab = ab + JE_SEITE < liste_n ? ab + JE_SEITE : 0; continue; }
		if (wechseln(liste[ab + w - 1].pfad)) return 1;
	}
}

/* Ergebnis wie GUI_radio() - 1 in main(): 0 = Hauptprogramm, 1 = Generierung */
signed int start_waehlen(void)
{
	static char sonder[] = "SONDEROPTIONEN", skript[] = "SKRIPT-MODUS: EIGENE ABENTEUER", zurueck[] = "ZUR\x9a" "CK";
	const int breite = g_textbox_width; int w, laeuft;

	if (g_skript_da) return abenteuer_eigenstaendig() ? 0 : GUI_radio(get_ttx(820), 2, get_ttx(821), get_ttx(822)) - 1;
	for (;;) {
		if ((w = GUI_radio(get_ttx(820), 3, get_ttx(821), get_ttx(822), sonder) - 1) != 2) return w;
		g_textbox_width = 6; laeuft = 0;
		while (!laeuft && GUI_radio(sonder, 2, skript, zurueck) == 1) laeuft = abenteuer_auswahl();
		g_textbox_width = breite;
		if (laeuft) return 0;
	}
}
