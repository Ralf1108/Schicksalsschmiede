/*
 * abenteuer.h - Schnittstelle zwischen Basissystem und Abenteuer
 *
 * Das Basissystem (Regeln, Kampf, Magie, Helden, Oberflaeche) kennt keine Orte, Personen und Ereignisse.
 * Laeuft ein Skript (g_skript_da), fragt es an festen Stellen das geladene Abenteuer: g_abenteuer.<punkt>(...). Diese
 * Stellen stehen als je eine Zeile im Spielcode, siehe Quelle/haken.h. Ohne Skript laeuft dort der Originalcode.
 *
 * Neuer Punkt: hier eintragen, Grundverhalten in abenteuer.c (abenteuer_leer) angeben, im Abenteuer umsetzen.
 * Nicht belegte Punkte bekommen beim Setzen das Grundverhalten; das Basissystem ruft ohne Pruefung auf.
 */
#ifndef ABENTEUER_H
#define ABENTEUER_H

#include "common.h"
#include "datseg.h"

enum { SEE_KRAKE, SEE_PIRATEN };
enum { TUER_FREI, TUER_GESPERRT, TUER_ERLEDIGT };	/* ERLEDIGT = das Abenteuer hat selbst geantwortet */
enum { DUNGEON_HOLZ, DUNGEON_MARMOR, DUNGEON_STEIN };	/* Bildersatz der Waende, gleich gs_dungeon_gfx_style */

/* Merkmale eines Kampfs */
#define KAMPF_ZWEIKAMPF		1	/* nur der Hauptheld kaempft, kein Zauber, kein Computerkampf; stirbt er, ist das Spiel aus */
#define KAMPF_LAGER_WILDNIS	2	/* Ueberfall auf das Lager: die Wache ist wach */
#define KAMPF_LAGER_DUNGEON	4

/* Merkmale einer Stadt */
#define STADT_WACHE		1	/* Stadtgarde, Verhaftung, Ereignisse auf der Strasse */
#define STADT_BREIT		2	/* Karte 32 statt 16 Felder breit */

struct dungeon_daten {
	signed char x, y, blick, ebene;	/* Eingang */
	signed char bilder;		/* DUNGEON_* */
	signed char abblenden;		/* 1 = Stadtbild langsam ausblenden */
};

struct spielbeginn {
	signed char stadt, ortsart, ortsnummer;
	signed char x, y, x_davor, y_davor, blick;
	signed char stunde, wochentag, tag, monat, jahr;
};

struct abenteuer {
	const char *name;
	const struct spielbeginn *beginn;
	void (*neues_spiel)(void);				/* nur eigenstaendige Abenteuer: die Gruppe aus START.GAM steht bereit */

	/* --- Zeit --- */
	void (*zeit_tick)(void);				/* jeder Zeitschritt: kurz halten */
	void (*zeit_5min)(int32_t anzahl);
	void (*zeit_stunde)(void);
	void (*zeit_tag)(void);					/* nach Mitternacht, Datum ist schon weitergestellt */
	void (*zeit_monat)(void);

	/* --- Dungeon --- */
	void (*dungeon_schritt)(void);				/* nach jedem Schritt: gs_dungeon_id, gs_dungeon_level, gs_x, gs_y */
	struct struct_chest *(*truhen)(int dungeon);		/* Truhentabelle, Ende pos == -1; NULL = keine */
	int (*hebel_da)(void);					/* 1 = auf diesem Feld gibt es ein Hebelsymbol */
	void (*hebel)(void);					/* Hebelsymbol angeklickt */
	const struct dungeon_daten *(*dungeon)(int dungeon);
	void (*dungeon_betreten)(int dungeon);
	void (*dungeon_verlassen)(void);
	int (*dungeon_untergang)(void);				/* je Schritt: 1 = der Dungeon begraebt die Gruppe */
	int (*tuer)(int x, int y);				/* TUER_*, vor dem Oeffnen und Schliessen */
	int (*gruppen_vereinen)(void);				/* 1 = statt der ueblichen Vereinigung geschah etwas anderes */
	void (*gegenstand_abgelegt)(int gegenstand);
	void (*gegenstand_benutzt)(int gegenstand);		/* Schriftstuecke und Sonderstuecke ohne allgemeine Regel */
	void (*kampf_einleitung)(int kampf);			/* Text vor einem Kampf im Dungeon */

	/* --- Kampf: g_current_fight_id, g_fight_round --- */
	int (*kampf_merkmale)(int kampf);			/* KAMPF_* */
	int (*kampf_ausfall)(int kampf);			/* -1 = findet statt, sonst Ergebnis von do_fight() */
	int (*lagerkampf)(int dungeon);				/* Kampf beim Ueberfall auf das Lager, 0 = keiner; dungeon 0/1 */
	void (*kampf_runde)(void);				/* nach jeder Runde */
	void (*kampf_gegner_neu)(struct enemy_sheet *gegner);
	void (*kampf_gegnerzug)(struct enemy_sheet *gegner);
	void (*kampf_gegner_tot)(struct enemy_sheet *gegner);
	int (*kampf_vorteil)(const struct struct_hero *held, const struct enemy_sheet *gegner);	/* Zuschlag auf AT, PA, TP */
	int (*kampf_waffenbonus)(const struct struct_hero *held);	/* Anzeige der TP */
	int (*gegner_harmlos)(int monster);			/* 1 = Treffer richten keinen Schaden an */
	void (*nsc_kampfzug)(struct struct_hero *held, int platz);

	/* --- Begleiter (Heldenplatz 6) --- */
	int (*nsc_treffen)(int kneipe);				/* 1 = in dieser Kneipe sprach ein moeglicher Begleiter */
	void (*nsc_abschied)(int nsc);				/* taeglich: will er gehen? NSC.LTX ist geladen */

	/* --- Orte --- */
	int (*stadt_merkmale)(int stadt);			/* STADT_* */
	int (*feldart)(int stadt, int x, int y);		/* Farbe auf der Stadtkarte TOWN_TILE_*, -1 = nach Ortsliste */
	int (*wunder_bonus)(int gott);				/* Tempel */
	int (*schmied_zu)(int schmied);
	int (*schmied_anfang)(int schmied);			/* erster Gespraechszustand, -1 = ueblich */
	void (*schmied_schritt)(int zustand);
	int (*feilschen_bonus)(void);
	void (*schatzkarte)(void);				/* Optionen: Karte ansehen */
	void (*ort_stelle)(int stadt, int x, int y);		/* neues Feld auf der Strasse */
	int (*gebaeude)(int stadt, int art, int nummer);	/* vor dem Betreten, gs_town_locdata = Textnummer: 1 = das Abenteuer hat alles erledigt */
	void (*kreuzung_ankunft)(int kreuzung);			/* auf der Landkarte; gs_travel_detour = Dungeon, der jetzt folgt */
	int (*ort_betreten)(int stadt);				/* eigene Behandlung des Ortsfelds: 0/1 = Ergebnis von enter_location(), -1 = wie ueblich */
	void (*sondergebaeude)(void);				/* LOCTYPE_SPECIAL: gs_town_id, gs_town_typeindex */
	void (*auskunft)(int person);				/* LOCTYPE_INFORMER, person ab 0 */

	/* --- Gespraeche --- */
	void (*gespraech_schritt)(int gespraech, int person, int zustand);
	int (*gespraech_text)(char *ziel, char *vorlage, int gespraech, int person, int text);	/* 1 = ziel gefuellt, 0 = Vorlage unveraendert nehmen */

	/* --- Kneipe --- */
	int (*kneipe_geruecht)(void);				/* Nummer des Geruechts */
	char *(*kneipe_zechkumpan)(void);			/* Name eines Zechkumpans */
	int (*kneipe_auftrag)(void);				/* 1 = der Wirt hat etwas zur Handlung erzaehlt */
	void (*kneipe_folgen)(void);				/* die Gruppe folgt einem Informanten */

	/* --- Reise --- */
	struct trv_start_point *wegweiser, *haefen;		/* Listen, Ende town_id == -1 */
	int (*weg_gesperrt)(int landweg);			/* 1 = gesperrt; den Text vom Winter gibt es nur ohne eigene Orte */
	void (*weg_vorstrecke)(int landweg, int loeschen);	/* zusaetzliche Strecke auf die Karte zeichnen */
	int (*weg_umkehr)(int landweg);				/* 1 = Umkehren moeglich */
	void (*weg_abzweig)(void);				/* nach der Landreise: weiter auf einem abzweigenden Weg */
	void (*reise_tag)(void);				/* auswuerfeln, gs_travel_distance_per_18_hours = Strecke bis morgen */
	int (*reise_treffen)(void);				/* 1 = Treffen fand statt */
	int (*hafen_nummer)(int von, int nach);			/* Ankunftshafen, wenn er in der Liste fehlt; 0 = keiner */
	int (*hafen_betreten)(void);				/* 1 = die Gruppe ist schon abgereist */
	void (*seereise_beginn)(int seeweg);
	int (*seereise_treffen)(void);				/* 1 = Treffen fand statt */
	void (*reiseereignis)(int nummer);
	void (*reise_begegnung)(int landweg);			/* zufaellige Begegnung */
	void (*reise_kampf)(void);				/* zufaelliger Kampf mit Wild */
	void (*seeereignis)(int art);				/* SEE_* */
};

extern uint8_t g_trv_journey_random_encounter_stats[14][7];	/* seg117.c, aus der Spieldatei */
void hero_disappear(struct struct_hero *, const signed int, const signed int);	/* seg113.c */
extern struct abenteuer g_abenteuer;
extern int g_skript_da;				/* 1 = ein Abenteuer aus Skripten laeuft, 0 = das Original in C */
void abenteuer_start(void);			/* beim Programmstart: Fassung waehlen und laden */
void abenteuer_klinge_als_skript(void);		/* --skript: die Schicksalsklinge aus abenteuer/schicksalsklinge statt aus C */
void abenteuer_setzen(const struct abenteuer *a);

/* Ordner des Abenteuers, siehe paket.c */
extern uint8_t *g_dungeon_bilder;
void abenteuer_waehlen(const char *pfad);	/* --abenteuer ORDNER, sonst DSA_ABENTEUER oder ABENTEUER im Spielordner */
const char *abenteuer_gewaehlt(void);
const char *abenteuer_suchen(const char *name, const char *neben);	/* mitgelieferter Ordner oder NULL */
void abenteuer_ordner(const char *pfad);
int abenteuer_probenlog(const char *datei);	/* PROBEN.CSV zum Schreiben oeffnen, -1 = gibt es nicht */
const char *abenteuer_ganzer_pfad(const char *p, char *z, size_t n);
void abenteuer_in_den_ordner(void);		/* eigenstaendige Abenteuer: ihr Ordner fuer Spielstaende. Aufruf in prepare_dirs(), siehe prepare_sources.py */
void abenteuer_ordner_nennen(const char *pfad);
void abenteuer_ordner_geprueft(void);
const char *abenteuer_mitgeliefert(int i, const char **name);	/* alle Ordner unter abenteuer/, i ab 0, NULL = keiner mehr */
int abenteuer_wechseln(const char *pfad);	/* neuladen.c: aus dem Original in ein Abenteuer, 1 = gelungen */
signed int start_waehlen(void);			/* menue.c: "WAS SOLL GESTARTET WERDEN?" mit SONDEROPTIONEN */
int abenteuer_datei(const char *name, uint32_t *laenge);	/* eine Datei, die das Abenteuer aus JSON und PNG gebaut hat (Stadtplan, Dungeon, Wand- und Stadtbilder), sonst -1 */
void abenteuer_kaempfe(int liste);
uint8_t *abenteuer_bilderplatz(uint32_t laenge);
void abenteuer_gegenstaende(void);
void abenteuer_monster(void);	/* nach dem Laden von MONSTER.DAT: eigene Monster ab 79 einrichten */
int abenteuer_monster_bekannt(int monster);
int abenteuer_monster_genus(int monster);
void abenteuer_besiegt(int monster);	/* ein Gegner ist besiegt: ins Protokoll */
void abenteuer_wuerfel(int art, const char *name, int n, const int *w);	/* eine Zeile des Probenlogs ins Protokoll */
void abenteuer_wegkampf(void);	/* Vorgabe: Überfall auf eigenen Wegen */	/* Geschlecht eines eigenen Monsters: 0 der, 1 die, 2 das */	/* Platz in gs_known_monsters: eigene zaehlen als ihr Vorbild */	/* nach dem Laden von ITEMS.DAT: eigene Gegenstaende ab 254 einrichten */
void ressourcen_karte(const char *pfad);
void ressourcen_ordner(const char *ordner);	/* Ordner des Abenteuers, damit Meldungen Pfade wie bilder/halle.png nennen */
const char *ressourcen_wandbilder(const char *ordner, int stil, uint8_t **nvf, int32_t *laenge, char *datei, size_t platz);	/* <ordner>/wand_00.png ... als Wandsatz im Format des Spiels, stil 0 holz, 1 marmor, 2 stein. NULL = gut, sonst Fehler zu datei */
const char *ressourcen_stadtdatei(int i);	/* HOUSE1, HOUSE2 ... LTURM, i 0 bis 8, sonst NULL */
const char *ressourcen_stadtbilder(const char *ordner, int i, const uint8_t *alt, int32_t alt_n, uint8_t **nvf, int32_t *laenge, char *datei, size_t platz);	/* <ordner>/<NAME>_00.png ... als Datei des Spiels (alt: die Datei des Spiels, fuer Zahl und Groesse). nvf NULL = keine eigenen. NULL = gut, sonst Fehler zu datei */
const char *ressourcen_gegenstandsbild(const uint8_t *png, int32_t n, uint8_t *ziel);	/* PNG 16 x 16 als 256 Bytes in den Farben der Gegenstandsbilder. NULL = gut, sonst Fehler */
int abenteuer_gegenstandsbild(signed int bild, uint8_t *ziel);	/* Bildnummer aus ITEMS.DAT: 1 = ziel enthaelt ein eigenes Bild, 16 x 16 */
const char *ressourcen_karte_pfad(void);	/* eigene Landkarte aus ressourcen.json, NULL = die des Spiels */
int abenteuer_eigene_karte(uint8_t *karte);	/* 1 = Bild und Farben in karte (wie KARTE.DAT) ersetzt */
int abenteuer_eigenes_ortsbild(signed int nr, uint8_t *ziel);	/* ressourcen.json: 1 = ziel enthaelt das Bild wie ein Eintrag aus ANIS, 0 = eines des Spiels */
int abenteuer_eigenes_portraet(signed int nr, uint8_t *ziel);	/* 1 = ziel enthaelt 1024 Bytes wie in IN_HEADS.NVF, 0 = eines des Spiels */
int abenteuer_ortsbild_gibt_es(signed int nr);
int abenteuer_stadtbilder_anders(void);	/* in der Stadt: 1 = der Block bilder nennt jetzt einen anderen Satz */
int abenteuer_stadtbilder_wechsel(void);	/* 1 = die Stadt hat andere Bilder als die zuletzt geladenen (eigener Satz, \"bilder\" im Stadtplan) */
int abenteuer_aussehen_anzahl(void);		/* eigene Aussehen von Haeusern in dieser Stadt (gebaeudearten.json), 0 = keine */
int abenteuer_aussehen_form(int satz);		/* zu welcher der vier Hausformen (0..3) die Bilder dieses Satzes gehoeren */
void abenteuer_aussehen_waehlen(int satz);	/* lenkt HOUSEn.NVF beim Laden auf die Bilder dieses Satzes, -1 = zurueck */
signed char abenteuer_aussehen(int x, int y);	/* Feld der Stadt: Satz 0.., -1 = die Bilder des Spiels */
const char *ressourcen_pruefen(int i, const char **datei);	/* i ab 0: "" = gut, sonst Fehler. NULL = keine weiteren */
int abenteuer_eigenstaendig(void);		/* 1 = baut nicht auf der Schicksalsklinge auf */
struct struct_hero;
int abenteuer_neu_beginnen(void);		/* 1 = mit START.GAM beginnen, dazu vielleicht eine Gruppe aus der Uebergabe */
int abenteuer_held_lesen(int datei, struct struct_hero *held);	/* einen Helden beim Laden lesen, Gegenstaende auf heutige Nummern. 0 = keiner mehr */
int abenteuer_uebernommen(void);		/* Helden aus der Uebergabe beim letzten Neubeginn, 0 = keine */
int abenteuer_uebergeben(void);		/* bei abenteuer_ende: die Gruppe fuer andere Abenteuer aufheben */
int abenteuer_rueckkehrer(void);			/* Schicksalsklinge: Gruppen, die aus einem Abenteuer zurueckkehren koennen */
int abenteuer_rueckkehr_waehlen(void);		/* 1 = Gruppe gewaehlt, sie ersetzt nach dem Laden die gleichen Helden */
void abenteuer_rueckkehr(void);
void abenteuer_heimkehr(void);			/* nach abenteuer_uebergeben(): die Helden auf Wunsch in einen Spielstand der Schicksalsklinge schreiben */
int abenteuer_startstand(void);
void abenteuer_anfang(void);
int datei_ersetzen(const char *neu, const char *ziel);	/* neu an die Stelle von ziel, 1 = gelungen. Sonst bleibt ziel, wie es war */
int datei_sicher_schreiben(const char *pfad, const void *daten, size_t laenge);	/* erst daneben als .NEU, dann ersetzen */
int abenteuer_sichern(void);			/* eigene Merker als Datei nach TEMP, bevor der Spielstand sie einsammelt */
void abenteuer_lesen(void);			/* und zurueck, nachdem er sie ausgepackt hat */
int abenteuer_passt(int stand);			/* offener Spielstand: 1 = gehoert zu diesem Abenteuer und ist nicht neuer, sonst Meldung. Vor dem Laden fragen */
void abenteuer_geladen(void);			/* nach dem Laden: Umstellung auf die heutige Version des Abenteuers */

/* ---------- Neu laden, waehrend das Spiel laeuft: neuladen.c, Beschreibung in docs/live-skript.md ---------- */
#include "zustand.h"
extern int abenteuer_neuladen_taste;		/* F9: setzt die Plattform */
void abenteuer_neuladen_vorbereiten(const char *ordner, const char *unten);	/* abenteuer_start, vor dem ersten Laden. unten = das ergaenzte Abenteuer oder NULL */
void abenteuer_neuladen_pruefen(void);		/* game_loop, bei jedem Durchgang: F9 oder ein geaenderter Ordner (DSA_BEOBACHTEN) */
int abenteuer_neu_laden(void);			/* 1 = gelungen. Bei einem Fehler laeuft die alte Fassung weiter */
const char *abenteuer_neuladen_meldung(void);	/* der letzte Fehler beim Neuladen, "" = keiner */
int abenteuer_neu_einlesen(const char *ordner, const char *unten, char *fehler, size_t platz);	/* abenteuer.c: Skripte, Daten, Pruefung. 1 = gelungen */

extern const struct abenteuer abenteuer_leer;

/* ---------- haken.c: was die Haken in Quelle/ (Quelle/haken.h) brauchen und fuer eine Zeile zu lang ist ---------- */
#include "welt.h"
extern signed char g_visual_square_aussehen[29];	/* je sichtbarem Feld der Stadt: eigenes Aussehen 0.., -1 = das des Spiels */
void skript_gespraech(void);
void skript_schmied_anfang(void);
void skript_lagerkampf(int dungeon);
void skript_beginn_ort(void);
void skript_beginn_zeit(void);	/* spaeter als der Ort: dazwischen laesst init_game_state() Zeit vergehen */
void skript_fluchtfelder(void);
signed int skript_dungeon_schritt(void);
int skript_bildersatz(void);
void skript_dungeonbilder_pruefen(void);
void skript_dungeon_eingang(int dungeon, signed int *x, signed int *y, signed int *blick, signed int *ebene);
void skript_haeuser_laden(void);
void skript_stadtfarben(void);
signed int skript_hausbild(signed int art, signed int feld, signed int satz);
int skript_ort_stelle(void);
int skript_kreuzung(void);
struct monster *skript_monsterplatz(void);
signed int stand_waehlen(void);
int stand_beginnen(signed int platz, const char *name);
const char *stand_datei(void);
uint32_t datei_kopieren(int von, int nach, uint32_t n);
signed int stand_fertig(int datei);
signed int spielstand_schreiben(void);		/* seg026.c */

#endif
