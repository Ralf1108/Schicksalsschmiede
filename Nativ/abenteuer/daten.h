/*
 * daten.h - Staedte, Dungeons und Kaempfe eines Abenteuers aus JSON-Dateien. Beschreibung fuer Autoren: docs/dsa-script/daten.md
 */
#ifndef DATEN_H
#define DATEN_H

#include <stdint.h>

void daten_laden(const char *ordner);			/* alle Dateien, die das Skript nennt, dazu kaempfe.json. Fehler: Meldung und Ende */
const char *daten_laden_versuch(const char *ordner);	/* ebenso, aber ein Fehler ist das Ergebnis, sonst NULL. Zum Neuladen im laufenden Spiel */
const char *daten_marken(const char *ordner, const char *name, const char *ort);	/* schon vor dem Skript: meldet jede Marke der Karte mit skript_marke(). Ergebnis: Fehler oder NULL, auch wenn die Datei fehlt */
const char *daten_kampfnamen(const char *ordner, const char *name);	/* schon vor dem Skript: merkt sich die Kaempfe dieser Datei. ordner NULL = von vorn. Ergebnis: Fehler oder NULL */
void daten_kampfnummern(void);	/* danach: gibt Kaempfen ohne nummer eine und meldet jeden Namen mit skript_kampfname() */
const char *daten_kampf_name(int nummer, int *selbst);	/* "" = der Kampf hat keinen Namen. selbst = 1: seine Nummer hat das Spiel vergeben, sie kann sich mit der naechsten Version aendern */
const char *daten_stadtbilder(const char *datei);	/* Unterordner mit den Bildern dieser Stadt, NULL = die des Spiels */
#define DATEN_AUSSEHEN_MAX 16	/* eigene Aussehen je Stadt, gleich AUSSEHEN_MAX in datseg.h */
int daten_aussehen_anzahl(const char *datei);	/* eigene Aussehen von Haeusern in dieser Stadt */
const char *daten_aussehen_ordner(const char *datei, int satz);	/* Ordner in bilder/gebaeude/ */
int daten_aussehen_form(const char *datei, int satz);	/* 0..3: die Bilder gehoeren zu HOUSE1..4 */
int daten_aussehen_feld(const char *datei, int x, int y);	/* Satz auf diesem Feld, -1 = keiner */
const char *daten_gebaeudeart_unbenutzt(int i, int *zeile);
int daten_aussehen_benutzt(const char *ordner);	/* 1 = ein Gebaeude oder eine benutzte Gebaeudeart hat dieses Aussehen */	/* i ab 0: "" = benutzt, sonst ihr Name. NULL = keine weiteren */
void daten_icon(const char *gegenstand, const char *datei, const char *pfad, int zeile);	/* icon ressourcen.name */
const char *daten_gegenstandsbild_datei(int i);	/* i ab 0: PNG aus ressourcen.json unter "gegenstände", NULL = keines mehr */
const char *daten_gegenstandsbilder(void);	/* nach dem Skript: die Bilder aus ressourcen.json an die Gegenstaende. Ergebnis: Fehler oder NULL */
const char *daten_texte(const char *ordner, const char *datei, int *da);	/* texte_<sprache> oder namen (.json), meldet jeden Text mit skript_textname(). Ergebnis: Fehler oder NULL */
const char *daten_ordner(const char *name);	/* name ohne .json: wo die Datei liegt. allgemein (texte_*, namen, ressourcen, kaempfe), andere (loesung, test), meta (versionen, nutzung), sonst orte: alle Karten */
const char *daten_json_pfad(const char *name);	/* "orte/dorf.json" oder "allgemein/namen.json", fuer Meldungen */
void daten_verweise_zaehlen(const char *ordner);	/* texte.x und namen.x in den JSON-Dateien gelten als benutzt */
void daten_sprache_neu(void);	/* nach einem Wechsel der Sprache: die Staedte neu */
const char *daten_ressourcen(const char *ordner);	/* ressourcen.json, schon vor dem Skript: meldet jede Datei mit skript_ressource_datei(). Ergebnis: Fehler oder NULL */
const char *daten_eigene(int i, const uint8_t **b, int *n);	/* alle erzeugten Dateien der Reihe nach, NULL = keine mehr */
int daten_datei(const char *name, uint32_t *laenge);	/* lesbar geoeffnet im Format des Spiels, zum Beispiel "grab.DNG", oder -1 */
const uint8_t *daten_kampf(int i, int *nummer);		/* i ab 0: struct fight, NULL = Ende */
void *daten_kampf_aufstellen(int i);	/* struct fight zum Ergaenzen: x = -1 heisst, die Datei nennt keinen Platz */
int daten_kampf_feld(int i);				/* 1 = beginnt auf einem Feld im Dungeon, 0 = nur aus dem Skript */
int daten_kampf_zeile(int nummer, const char **datei);	/* wo der Kampf steht, 0 = in keiner JSON-Datei. datei darf NULL sein */

#ifdef SKRIPT_PRUEFUNG
const char *daten_probe(const char *art, const char *json);	/* Tests: "stadt", "dungeon" oder "kaempfe" uebersetzen, "" = in Ordnung */
#endif
const char *daten_hinweis(int i, const char **datei, int *zeile);	/* i ab 0: Ersatz, den das Spiel nimmt, weil es etwas noch nicht kann. NULL = keiner mehr */
#endif
