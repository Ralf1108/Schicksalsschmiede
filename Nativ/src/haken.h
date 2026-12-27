/*
 * haken.h - die Stellen, an denen ein Abenteuer aus Skripten statt der Schicksalsklinge antwortet
 *
 * Der Originalcode bleibt ueberall stehen. Davor steht hoechstens eine Zeile, die beim Spielen fragt, ob ein Skript
 * laeuft (g_skript_da). Ohne Skript laeuft das Original, unter Borland bleibt von den Zeilen nichts uebrig.
 */
#ifndef HAKEN_H
#define HAKEN_H

#if defined(__BORLANDC__)

#define NATIV(anweisungen)
#define NATIV_WERT(wert)
#define SKRIPT_WERT(wert)
#define SKRIPT_WERT_WENN(bedingung, wert)
#define SKRIPT_DAZU(anweisungen)
#define SKRIPT_STATT(anweisungen)
#define SKRIPT_DAFUER(anweisungen)
#define SKRIPT_SONST_WENN(bedingung, anweisungen)

#define ITEM_ID__PLATZ 254
#define MONSTER_ID__PLATZ 78
#define TOWN_TEX__PLATZ 6
#define MONSTER_GENUS(id) g_monster_name_genders[id]
#define SPIELSTAND_SCHREIBEN save_game_state

#else

extern int g_skript_da;		/* 1 = ein Abenteuer aus Skripten laeuft, 0 = das Original in C */

#define NATIV(anweisungen) anweisungen							/* nur ausserhalb von DOS */
#define NATIV_WERT(wert) 1 ? (wert) :							/* x = NATIV_WERT(neu) alt; */
#define SKRIPT_WERT(wert) g_skript_da ? (wert) :					/* x = SKRIPT_WERT(neu) alt;  if (SKRIPT_WERT(neu) alt) */
#define SKRIPT_WERT_WENN(bedingung, wert) (g_skript_da && (bedingung)) ? (wert) :
#define SKRIPT_DAZU(anweisungen) if (g_skript_da) { anweisungen; }			/* zusaetzlich */
#define SKRIPT_STATT(anweisungen) if (g_skript_da) { anweisungen; } else		/* statt der naechsten Anweisung */
#define SKRIPT_DAFUER(anweisungen) if (g_skript_da) { anweisungen; return; }		/* statt des Rests der Funktion */
#define SKRIPT_SONST_WENN(bedingung, anweisungen) else if (g_skript_da && (bedingung)) { anweisungen; }	/* in einer Kette vor dem naechsten else */

#define ITEM_ID__PLATZ (254 + 256)	/* hinter denen des Spiels die eigenen Gegenstaende eines Abenteuers (SKRIPT_EIGENE_GEGENSTAENDE) */
#define MONSTER_ID__PLATZ (79 + 40)	/* ebenso Monster (SKRIPT_EIGENE_MONSTER), MONSTER.DAT hat 79 Saetze */
#define AUSSEHEN_MAX 16			/* eigene Aussehen von Haeusern je Stadt (gebaeudearten.json) */
#define TOWN_TEX__PLATZ (6 + AUSSEHEN_MAX)
#define MONSTER_GENUS(id) ((id) < MONSTER_ID__END ? g_monster_name_genders[id] : abenteuer_monster_genus(id))
#define SPIELSTAND_SCHREIBEN spielstand_schreiben	/* save_game_state() steht in Nativ/abenteuer/haken.c und ersetzt den alten Stand erst am Schluss */

#endif

#if FIX_PROBENLOG && !defined(__BORLANDC__)
#define SKRIPT_PLOG(anweisung) anweisung
#else
#define SKRIPT_PLOG(anweisung) (void)0
#endif

#endif
