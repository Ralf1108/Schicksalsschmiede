/*
 * ressourcen.c - eigene Bilder und Portraets eines Abenteuers als PNG, eingetragen in ressourcen.json
 *
 * Sie kommen zu denen des Spiels dazu und bekommen die Nummern dahinter: bilder.* ab 37, gesichter.* ab 71 (skript.c).
 * Ortsbild: 208 x 135 Bildpunkte, hoechstens 31 Farben und Schwarz. Farbe 0 bleibt Schwarz: Mit ihr malt das Spiel die Oberflaeche um das Bild. Daraus entsteht im Speicher ein ungepacktes ANIS-Bild ohne Bewegung.
 * Portraet: 32 x 32 Bildpunkte, jede Farbe wird zur naechsten der 32 festen Farben des Spiels (g_palette_general, seg120.c).
 * Beim Start prueft pruefung.c jedes Bild mit ressourcen_pruefen(), damit beim Spielen keines mehr scheitert.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STBI_ONLY_PNG
#define STBI_NO_SIMD
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_FAILURE_STRINGS
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "../third_party/stb_image/stb_image.h"

#include "v302de.h"
#include "abenteuer.h"
#include "skript.h"

#define ORT_B 208
#define ORT_H 135
#define KOPF_B 32

/* die Farben der Portraets, 0 bis 63 je Anteil, im Spiel 0x20 bis 0x3f */
static const uint8_t allgemein[32][3] = {
	{ 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x3f }, { 0x00, 0x00, 0x24 }, { 0x3c, 0x30, 0x28 }, { 0x3c, 0x2c, 0x24 }, { 0x3c, 0x28, 0x1c }, { 0x38, 0x24, 0x18 }, { 0x34, 0x20, 0x14 },
	{ 0x30, 0x1c, 0x14 }, { 0x28, 0x18, 0x10 }, { 0x24, 0x14, 0x0c }, { 0x1c, 0x10, 0x0c }, { 0x18, 0x0c, 0x08 }, { 0x14, 0x0c, 0x08 }, { 0x38, 0x38, 0x38 }, { 0x30, 0x30, 0x30 },
	{ 0x2c, 0x2c, 0x2c }, { 0x28, 0x28, 0x28 }, { 0x20, 0x20, 0x20 }, { 0x1c, 0x1c, 0x1c }, { 0x14, 0x14, 0x14 }, { 0x10, 0x10, 0x10 }, { 0x00, 0x3f, 0x00 }, { 0x00, 0x24, 0x00 },
	{ 0x3c, 0x38, 0x00 }, { 0x34, 0x2c, 0x00 }, { 0x28, 0x20, 0x00 }, { 0x3c, 0x18, 0x10 }, { 0x30, 0x10, 0x08 }, { 0x24, 0x0c, 0x04 }, { 0x10, 0x08, 0x04 }, { 0x3c, 0x3c, 0x3c }
};

/* die Farben der Gegenstandsbilder (GGSTS.NVF), 0 bis 63 je Anteil, im Spiel 0x40 bis 0x5f. 0x40 gilt als durchsichtig (Mauszeiger) */
static const uint8_t gegenstandsfarben[32][3] = {
	{ 0x00, 0x00, 0x00 }, { 0x38, 0x30, 0x28 }, { 0x30, 0x24, 0x1c }, { 0x24, 0x18, 0x10 }, { 0x20, 0x14, 0x0c }, { 0x18, 0x0c, 0x08 }, { 0x14, 0x08, 0x04 }, { 0x0c, 0x04, 0x00 },
	{ 0x3c, 0x38, 0x00 }, { 0x38, 0x28, 0x00 }, { 0x30, 0x1c, 0x00 }, { 0x2c, 0x14, 0x00 }, { 0x3c, 0x24, 0x00 }, { 0x3c, 0x0c, 0x00 }, { 0x3c, 0x00, 0x08 }, { 0x3c, 0x00, 0x20 },
	{ 0x00, 0x10, 0x00 }, { 0x00, 0x14, 0x00 }, { 0x00, 0x1c, 0x00 }, { 0x04, 0x20, 0x00 }, { 0x04, 0x28, 0x00 }, { 0x1c, 0x38, 0x3c }, { 0x14, 0x2c, 0x34 }, { 0x0c, 0x1c, 0x30 },
	{ 0x04, 0x0c, 0x28 }, { 0x00, 0x00, 0x24 }, { 0x10, 0x10, 0x10 }, { 0x14, 0x14, 0x14 }, { 0x1c, 0x1c, 0x1c }, { 0x24, 0x24, 0x24 }, { 0x30, 0x30, 0x30 }, { 0x3c, 0x3c, 0x3c }
};

static char meldung[300];

/* Liest das PNG ganz. NULL = Fehler in meldung */
static uint8_t *lies(const char *pfad, int *b, int *h)
{
	FILE *f = fopen(pfad, "rb"); long n; uint8_t *d, *bild; int k;

	if (!f) { snprintf(meldung, sizeof(meldung), "lässt sich nicht öffnen"); return NULL; }
	fseek(f, 0, SEEK_END); n = ftell(f); rewind(f);
	if (n <= 0 || !(d = malloc((size_t)n))) { fclose(f); snprintf(meldung, sizeof(meldung), "ist leer"); return NULL; }
	n = (long)fread(d, 1, (size_t)n, f); fclose(f);
	bild = stbi_load_from_memory(d, (int)n, b, h, &k, 4); free(d);
	if (!bild) snprintf(meldung, sizeof(meldung), "ist kein lesbares PNG");
	return bild;
}

/* Ortsbild als ANIS-Daten nach ziel (mindestens 12 + 208 * 135 + 6 + 96 Bytes). 0 = Fehler in meldung */
static void ortsbild_rahmen(uint8_t *ziel, const uint32_t *pal, int farben)	/* alles um die Bildpunkte herum, wie ein Eintrag aus ANIS */
{
	int i; uint32_t j = 12 + ORT_B * ORT_H; uint8_t *const p = ziel + j;
	ziel[0] = 12; ziel[1] = ziel[2] = ziel[3] = 0;			/* Hauptbild */
	ziel[4] = (uint8_t)j; ziel[5] = (uint8_t)(j >> 8); ziel[6] = (uint8_t)(j >> 16); ziel[7] = 0;	/* Palettenkopf */
	ziel[8] = ORT_B; ziel[9] = 0; ziel[10] = ORT_H; ziel[11] = 0;	/* keine Bereiche, also keine Bewegung */
	p[0] = p[1] = p[2] = p[3] = 0; p[4] = 32; p[5] = 0;	/* 32 Farben, ungepackt */
	for (i = 0; i < 32; i++) { const uint32_t c = i < farben ? pal[i] : 0; p[6 + 3 * i] = (uint8_t)(c >> 18 & 63); p[7 + 3 * i] = (uint8_t)(c >> 10 & 63); p[8 + 3 * i] = (uint8_t)(c >> 2 & 63); }
}
static int ortsbild(const char *pfad, uint8_t *ziel)
{
	int b, h, i, j, farben = 1; uint32_t pal[32] = { 0 }; uint8_t *const bild = lies(pfad, &b, &h), *punkt = ziel + 12;

	if (!bild) return 0;
	if (b != ORT_B || h != ORT_H) { snprintf(meldung, sizeof(meldung), "ist %d x %d groß, ein Ortsbild muss %d x %d sein", b, h, ORT_B, ORT_H); stbi_image_free(bild); return 0; }
	for (i = 0; i < b * h; i++) {
		const uint8_t *const q = bild + 4 * i; const uint32_t c = (uint32_t)q[0] << 16 | q[1] << 8 | q[2];
		if (q[3] < 255) { snprintf(meldung, sizeof(meldung), "hat durchsichtige Stellen, ein Ortsbild muss ganz deckend sein"); stbi_image_free(bild); return 0; }
		for (j = 0; j < farben && pal[j] != c; j++) { }
		if (j == farben) {
			if (farben == 32) { snprintf(meldung, sizeof(meldung), "hat mehr als 31 Farben außer Schwarz. Umwandeln mit: python abenteuer/bild.py ort <Datei>"); stbi_image_free(bild); return 0; }
			pal[farben++] = c;
		}
		punkt[i] = (uint8_t)j;
	}
	stbi_image_free(bild);
	ortsbild_rahmen(ziel, pal, farben);
	return 1;
}

/* ---------- Wandbilder eines Dungeons als PNG: <ordner>/wand_00.png ... ----------
 * Zahl und Groesse der Bilder wie im Satz des Spiels, den der Dungeon nennt (gezaehlt in SCHICK.DAT, Dateien 181 bis 183).
 * Daraus entsteht dieselbe Datei wie SHIPSL.NVF, MARBLESL.NVF oder STONESL.NVF: Art 5, ungepackt, Bildpunkte 128 = durchsichtig,
 * 129 bis 191 = Farbe 1 bis 63, am Ende 64 Farben. Alle Bilder eines Satzes teilen sich die 63 Farben. */
static const struct { int n; unsigned char masse[61][2]; } wandsatz[3] = {
	{ 58, { { 208, 79 }, { 208, 56 }, { 208, 56 }, { 19, 111 }, { 19, 111 }, { 170, 111 }, { 102, 67 }, { 56, 37 }, { 19, 135 }, { 34, 109 }, { 23, 65 }, { 12, 38 }, { 20, 46 }, { 12, 38 }, { 19, 135 }, { 34, 109 }, { 23, 65 }, { 12, 38 }, { 20, 46 }, { 12, 38 }, { 19, 111 }, { 19, 111 }, { 170, 111 }, { 102, 67 }, { 56, 37 }, { 19, 135 }, { 34, 109 }, { 23, 65 }, { 12, 38 }, { 20, 46 }, { 12, 38 }, { 117, 87 }, { 71, 53 }, { 41, 29 }, { 117, 87 }, { 71, 53 }, { 41, 29 }, { 98, 21 }, { 57, 12 }, { 24, 11 }, { 62, 12 }, { 83, 11 }, { 49, 5 }, { 27, 11 }, { 27, 5 }, { 100, 109 }, { 54, 55 }, { 28, 32 }, { 168, 21 }, { 101, 14 }, { 20, 15 }, { 98, 81 }, { 58, 51 }, { 31, 27 }, { 83, 123 }, { 108, 75 }, { 54, 38 }, { 27, 19 } } },	/* holz */
	{ 58, { { 208, 79 }, { 208, 56 }, { 208, 56 }, { 19, 117 }, { 19, 117 }, { 170, 117 }, { 102, 70 }, { 56, 37 }, { 19, 133 }, { 34, 119 }, { 23, 71 }, { 10, 38 }, { 23, 45 }, { 17, 37 }, { 19, 133 }, { 34, 119 }, { 23, 71 }, { 9, 36 }, { 23, 45 }, { 17, 37 }, { 19, 117 }, { 19, 117 }, { 170, 117 }, { 102, 69 }, { 56, 37 }, { 19, 133 }, { 34, 119 }, { 23, 71 }, { 9, 38 }, { 23, 41 }, { 17, 32 }, { 117, 91 }, { 71, 55 }, { 38, 30 }, { 117, 91 }, { 69, 55 }, { 38, 32 }, { 98, 21 }, { 57, 12 }, { 24, 11 }, { 62, 12 }, { 83, 11 }, { 49, 5 }, { 27, 11 }, { 27, 5 }, { 119, 106 }, { 70, 63 }, { 38, 33 }, { 119, 105 }, { 70, 63 }, { 39, 34 }, { 49, 103 }, { 28, 60 }, { 14, 30 }, { 52, 129 }, { 62, 56 }, { 31, 28 }, { 15, 14 } } },	/* marmor */
	{ 61, { { 208, 79 }, { 208, 56 }, { 208, 56 }, { 19, 111 }, { 19, 111 }, { 170, 111 }, { 102, 67 }, { 56, 37 }, { 19, 135 }, { 34, 109 }, { 23, 65 }, { 12, 38 }, { 20, 46 }, { 12, 38 }, { 19, 135 }, { 34, 109 }, { 23, 65 }, { 12, 38 }, { 20, 46 }, { 12, 38 }, { 19, 111 }, { 19, 111 }, { 170, 111 }, { 103, 67 }, { 57, 37 }, { 19, 135 }, { 34, 109 }, { 23, 65 }, { 12, 38 }, { 20, 46 }, { 12, 38 }, { 101, 77 }, { 61, 48 }, { 35, 26 }, { 101, 77 }, { 61, 48 }, { 35, 26 }, { 92, 17 }, { 47, 10 }, { 21, 14 }, { 46, 9 }, { 90, 16 }, { 48, 7 }, { 15, 13 }, { 41, 7 }, { 89, 63 }, { 57, 38 }, { 35, 25 }, { 91, 62 }, { 59, 39 }, { 33, 21 }, { 78, 125 }, { 48, 70 }, { 23, 35 }, { 124, 133 }, { 82, 71 }, { 48, 43 }, { 21, 18 }, { 56, 37 }, { 102, 67 }, { 148, 111 } } },	/* stein */
};
const char *ressourcen_wandbilder(const char *ordner, int stil, uint8_t **nvf, int32_t *laenge, char *datei, size_t platz)
{
	int i, j, b, h, farben = 1, n = wandsatz[stil].n; uint32_t pal[64] = { 0 }; int32_t summe = 0, ort; uint8_t *z;

	for (i = 0; i < n; i++) summe += wandsatz[stil].masse[i][0] * wandsatz[stil].masse[i][1];
	if (!(z = calloc((size_t)(3 + 8 * n + summe + 2 + 64 * 3), 1))) abort();
	z[0] = 5; z[1] = (uint8_t)n; z[2] = 0; ort = 3 + 8 * n;
	for (i = 0; i < n; i++) {
		const int w = wandsatz[stil].masse[i][0], hh = wandsatz[stil].masse[i][1]; char pfad[4400]; uint8_t *bild;
		snprintf(datei, platz, "wand_%02d.png", i); snprintf(pfad, sizeof(pfad), "%s/%s", ordner, datei);
		if (!(bild = lies(pfad, &b, &h))) { free(z); if (!strcmp(meldung, "lässt sich nicht öffnen")) snprintf(meldung, sizeof(meldung), "fehlt. Ein Satz Wandbilder hat %d Bilder, wand_00.png bis wand_%02d.png", n, n - 1); return meldung; }
		if (b != w || h != hh) { snprintf(meldung, sizeof(meldung), "ist %d x %d groß, an dieser Stelle muss es %d x %d sein", b, h, w, hh); stbi_image_free(bild); free(z); return meldung; }
		z[3 + 8 * i] = (uint8_t)w; z[4 + 8 * i] = (uint8_t)(w >> 8); z[5 + 8 * i] = (uint8_t)hh; z[6 + 8 * i] = (uint8_t)(hh >> 8);
		z[7 + 8 * i] = (uint8_t)(w * hh); z[8 + 8 * i] = (uint8_t)(w * hh >> 8); z[9 + 8 * i] = (uint8_t)(w * hh >> 16); z[10 + 8 * i] = 0;
		for (j = 0; j < w * hh; j++) {
			const uint8_t *const q = bild + 4 * j; const uint32_t c = (uint32_t)(q[0] >> 2) << 12 | (uint32_t)(q[1] >> 2) << 6 | (q[2] >> 2); int k;
			if (q[3] < 128) { z[ort + j] = 128; continue; }
			for (k = 1; k < farben && pal[k] != c; k++) { }
			if (k == farben) {
				if (farben == 64) { snprintf(meldung, sizeof(meldung), "bringt die Wandbilder über 63 Farben. Alle Bilder eines Satzes teilen sich 63 Farben und Durchsichtig. Umwandeln mit: python abenteuer/wandbilder.py farben <Ordner>"); stbi_image_free(bild); free(z); return meldung; }
				pal[farben++] = c;
			}
			z[ort + j] = (uint8_t)(128 + k);
		}
		stbi_image_free(bild); ort += w * hh;
	}
	z[ort] = 64; z[ort + 1] = 0; ort += 2;
	for (i = 0; i < 64; i++) { z[ort++] = (uint8_t)(pal[i] >> 12 & 63); z[ort++] = (uint8_t)(pal[i] >> 6 & 63); z[ort++] = (uint8_t)(pal[i] & 63); }
	datei[0] = 0; *nvf = z; *laenge = ort; return NULL;
}

/* ---------- Bilder einer Stadt als PNG mit Farbtabelle: <ordner>/HOUSE1_00.png ... ----------
 * Wie python abenteuer/stadtbilder.py: Es zaehlt die Nummer jeder Farbe, nicht ihr Aussehen (Gebaeude 0x80 bis 0x9f, Himmel 0xa0 bis 0xbf,
 * Boden 0x00 bis 0x1f). Zahl und Groesse der Bilder wie in der Datei des Spiels. Die Farben selbst stehen in TDIVERSE_00.png (0x80 bis 0xbf)
 * und TFLOOR2_00.png (0x00 bis 0x1f); fehlt eine davon, bleiben die des Spiels. Daraus entsteht dieselbe Datei wie HOUSE1.NVF: Art 5,
 * zeilenweise gepackt (0x7f, Anzahl, Farbe). */
static uint32_t gross_endian(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
/* PNG mit Farbtabelle: die Nummern der Bildpunkte, je einer ein Byte, und die Farbtabelle (768 Bytes, 0 bis 255). NULL = Fehler in meldung */
static uint8_t *lies_nummern(const char *pfad, int *b, int *h, uint8_t *farben)
{
	FILE *f = fopen(pfad, "rb"); long n; uint8_t *d, *z = NULL, *bild = NULL, *idat = NULL; int tiefe = 0, art = -1, platz = 0, idat_n = 0, roh_n, zeile, x, y; size_t o = 8;

	*b = *h = 0;
	if (!f) { snprintf(meldung, sizeof(meldung), "lässt sich nicht öffnen"); return NULL; }
	fseek(f, 0, SEEK_END); n = ftell(f); rewind(f);
	if (n < 8 || !(d = malloc((size_t)n))) { fclose(f); snprintf(meldung, sizeof(meldung), "ist leer"); return NULL; }
	n = (long)fread(d, 1, (size_t)n, f); fclose(f);
	if (n < 8 || memcmp(d, "\x89PNG\r\n\x1a\n", 8)) { free(d); snprintf(meldung, sizeof(meldung), "ist kein PNG"); return NULL; }
	if (farben) memset(farben, 0, 768);
	while (o + 12 <= (size_t)n) {
		const uint32_t l = gross_endian(d + o); const uint8_t *const c = d + o + 8;
		if (o + 12 + l > (size_t)n) break;
		if (!memcmp(d + o + 4, "IHDR", 4) && l >= 13) { *b = (int)gross_endian(c); *h = (int)gross_endian(c + 4); tiefe = c[8]; art = c[9]; if (c[12]) art = -2; }
		else if (!memcmp(d + o + 4, "PLTE", 4) && farben) memcpy(farben, c, l < 768 ? l : 768);
		else if (!memcmp(d + o + 4, "IDAT", 4)) {
			if (idat_n + (int)l > platz) { uint8_t *neu = realloc(idat, (size_t)(platz = 2 * (idat_n + (int)l))); if (!neu) abort(); idat = neu; }
			memcpy(idat + idat_n, c, l); idat_n += (int)l;
		}
		o += 12 + l;
	}
	free(d);
	if (art == -2) { free(idat); snprintf(meldung, sizeof(meldung), "ist mit Zeilensprung gespeichert (interlaced), das geht nicht. Ohne Zeilensprung speichern"); return NULL; }
	if (art != 3 || (tiefe != 1 && tiefe != 2 && tiefe != 4 && tiefe != 8) || *b <= 0 || *h <= 0 || *b > 4096 || *h > 4096) {
		free(idat); snprintf(meldung, sizeof(meldung), "braucht eine Farbtabelle (PNG mit Palette), denn es zählen die Nummern der Farben. Auspacken mit: python abenteuer/stadtbilder.py auspacken <Ordner>"); return NULL;
	}
	zeile = (*b * tiefe + 7) / 8;
	if (!idat || !(z = (uint8_t *)stbi_zlib_decode_malloc((const char *)idat, idat_n, &roh_n)) || roh_n < (zeile + 1) * *h) { free(idat); free(z); snprintf(meldung, sizeof(meldung), "ist kein lesbares PNG"); return NULL; }
	free(idat);
	for (y = 0; y < *h; y++) {	/* Filter zurueckrechnen, ein Byte je Bildpunkt beim Vergleich */
		uint8_t *const r = z + y * (zeile + 1) + 1; const uint8_t *const v = y ? z + (y - 1) * (zeile + 1) + 1 : NULL; const int filter = r[-1];
		for (x = 0; x < zeile; x++) {
			const int a = x ? r[x - 1] : 0, u = v ? v[x] : 0, c = x && v ? v[x - 1] : 0;
			switch (filter) {
			case 1: r[x] = (uint8_t)(r[x] + a); break;
			case 2: r[x] = (uint8_t)(r[x] + u); break;
			case 3: r[x] = (uint8_t)(r[x] + (a + u) / 2); break;
			case 4: { const int p0 = a + u - c, pa = abs(p0 - a), pb = abs(p0 - u), pc = abs(p0 - c); r[x] = (uint8_t)(r[x] + (pa <= pb && pa <= pc ? a : pb <= pc ? u : c)); break; }
			}
		}
	}
	if (!(bild = malloc((size_t)(*b * *h)))) abort();
	for (y = 0; y < *h; y++) for (x = 0; x < *b; x++) {
		const uint8_t *const r = z + y * (zeile + 1) + 1; const int bit = x * tiefe;
		bild[y * *b + x] = (uint8_t)(tiefe == 8 ? r[x] : r[bit >> 3] >> (8 - tiefe - (bit & 7)) & ((1 << tiefe) - 1));
	}
	free(z); return bild;
}
static const struct { char name[10]; int farben, ab; } stadtdatei[9] = {	/* Farben am Ende der Datei, so viele wie im Spiel, ab dieser Nummer */
	{ "HOUSE1", 0, 0 }, { "HOUSE2", 0, 0 }, { "HOUSE3", 0, 0 }, { "HOUSE4", 0, 0 }, { "TDIVERSE", 64, 0x80 }, { "TFLOOR1", 32, 0 }, { "TFLOOR2", 32, 0 }, { "FINGER", 0, 0 }, { "LTURM", 64, 0x80 }
};
const char *ressourcen_stadtdatei(int i) { return i >= 0 && i < 9 ? stadtdatei[i].name : NULL; }
const char *ressourcen_stadtbilder(const char *ordner, int i, const uint8_t *alt, int32_t alt_n, uint8_t **nvf, int32_t *laenge, char *datei, size_t platz)
{
	char pfad[4400]; FILE *f; int k, n, y, b, h; int32_t o, ende = 0, platz_z; uint8_t *z, *bild, farben[768];

	*nvf = NULL; *laenge = 0;
	snprintf(datei, platz, "%s_00.png", stadtdatei[i].name); snprintf(pfad, sizeof(pfad), "%s/%s", ordner, datei);
	if (!(f = fopen(pfad, "rb"))) { datei[0] = 0; return NULL; }	/* keine eigenen: die des Spiels */
	fclose(f);
	if (alt_n < 3 || (alt[0] & 0x7f) != 5) { snprintf(meldung, sizeof(meldung), "die Datei %s.NVF des Spiels fehlt", stadtdatei[i].name); return meldung; }
	n = alt[1] | alt[2] << 8;
	for (k = 0, platz_z = 3 + 8 * n + 2 + 3 * 64; k < n; k++) platz_z += 3 * ((alt[3 + 8 * k] | alt[4 + 8 * k] << 8) + 1) * (alt[5 + 8 * k] | alt[6 + 8 * k] << 8);	/* schlimmster Fall beim Packen */
	if (!(z = calloc((size_t)platz_z, 1))) abort();
	z[0] = 5; z[1] = (uint8_t)n; z[2] = (uint8_t)(n >> 8); o = 3 + 8 * n;
	for (k = 0; k < n; k++) {
		const int w = alt[3 + 8 * k] | alt[4 + 8 * k] << 8, hh = alt[5 + 8 * k] | alt[6 + 8 * k] << 8; const int32_t start = o;
		ende += (int32_t)(alt[7 + 8 * k] | alt[8 + 8 * k] << 8 | alt[9 + 8 * k] << 16);
		snprintf(datei, platz, "%s_%02d.png", stadtdatei[i].name, k); snprintf(pfad, sizeof(pfad), "%s/%s", ordner, datei);
		if (!(bild = lies_nummern(pfad, &b, &h, NULL))) { free(z); if (!strcmp(meldung, "lässt sich nicht öffnen")) snprintf(meldung, sizeof(meldung), "fehlt. %s hat %d Bilder, %s_00.png bis %s_%02d.png", stadtdatei[i].name, n, stadtdatei[i].name, stadtdatei[i].name, n - 1); return meldung; }
		if (b != w || h != hh) { snprintf(meldung, sizeof(meldung), "ist %d x %d groß, im Spiel %d x %d", b, h, w, hh); free(bild); free(z); return meldung; }
		for (y = 0; y < hh; y++) {	/* das Spiel entpackt zeilenweise, kein Lauf ueber das Zeilenende */
			const uint8_t *const p = bild + y * w; int x = 0, m;
			while (x < w) {
				for (m = 1; x + m < w && p[x + m] == p[x] && m < 255; m++) { }
				if (m > 3 || p[x] == 0x7f) { z[o++] = 0x7f; z[o++] = (uint8_t)m; z[o++] = p[x]; } else { memset(z + o, p[x], (size_t)m); o += m; }
				x += m;
			}
		}
		free(bild);
		z[3 + 8 * k] = (uint8_t)w; z[4 + 8 * k] = (uint8_t)(w >> 8); z[5 + 8 * k] = (uint8_t)hh; z[6 + 8 * k] = (uint8_t)(hh >> 8);
		z[7 + 8 * k] = (uint8_t)(o - start); z[8 + 8 * k] = (uint8_t)((o - start) >> 8); z[9 + 8 * k] = (uint8_t)((o - start) >> 16); z[10 + 8 * k] = 0;
	}
	if (stadtdatei[i].farben) {
		const int m = stadtdatei[i].farben; const char *const quelle = m == 64 ? "TDIVERSE_00.png" : "TFLOOR2_00.png"; int eigene;
		z[o++] = (uint8_t)m; z[o++] = 0;
		snprintf(pfad, sizeof(pfad), "%s/%s", ordner, quelle);
		eigene = (f = fopen(pfad, "rb")) != NULL; if (f) fclose(f);
		if (eigene) {
			if (!(bild = lies_nummern(pfad, &b, &h, farben))) { snprintf(datei, platz, "%s", quelle); free(z); return meldung; }
			free(bild);
			for (k = 0; k < 3 * m; k++) z[o++] = (uint8_t)(farben[stadtdatei[i].ab * 3 + k] >> 2);
		} else {	/* die Farben des Spiels: hinter den Bildern */
			const int32_t q = 3 + 8 * n + ende + 2;
			if (q + 3 * m > alt_n) { snprintf(datei, platz, "%s_00.png", stadtdatei[i].name); snprintf(meldung, sizeof(meldung), "die Farben der Datei %s.NVF des Spiels fehlen", stadtdatei[i].name); free(z); return meldung; }
			memcpy(z + o, alt + q, (size_t)(3 * m)); o += 3 * m;
		}
	}
	datei[0] = 0; *nvf = z; *laenge = o; return NULL;
}

/* Portraet: 1024 Bytes nach ziel, Farben 0x20 bis 0x3f. 0 = Fehler in meldung */
static int kopf(const char *pfad, uint8_t *ziel)
{
	int b, h, i, j; uint8_t *const bild = lies(pfad, &b, &h);

	if (!bild) return 0;
	if (b != KOPF_B || h != KOPF_B) { snprintf(meldung, sizeof(meldung), "ist %d x %d groß, ein Porträt muss %d x %d sein", b, h, KOPF_B, KOPF_B); stbi_image_free(bild); return 0; }
	for (i = 0; i < KOPF_B * KOPF_B; i++) {
		const uint8_t *const q = bild + 4 * i; long best = -1; int wahl = 0;
		for (j = 0; j < 32; j++) {
			const long r = q[0] - allgemein[j][0] * 4L, g = q[1] - allgemein[j][1] * 4L, bl = q[2] - allgemein[j][2] * 4L, d = 3 * r * r + 4 * g * g + 2 * bl * bl;
			if (best < 0 || d < best) { best = d; wahl = j; }
		}
		ziel[i] = (uint8_t)(0x20 + wahl);
	}
	stbi_image_free(bild);
	return 1;
}

/* Gegenstandsbild: 16 x 16, 256 Bytes nach ziel. Durchsichtige Stellen werden 0x40, alle anderen die naechste der uebrigen 31 Farben.
 * NULL = gut, sonst der Fehler */
const char *ressourcen_gegenstandsbild(const uint8_t *png, int32_t n, uint8_t *ziel)
{
	int b, h, i, j, k; uint8_t *const bild = stbi_load_from_memory(png, (int)n, &b, &h, &k, 4);

	if (!bild) { snprintf(meldung, sizeof(meldung), "ist kein lesbares PNG"); return meldung; }
	if (b != 16 || h != 16) { snprintf(meldung, sizeof(meldung), "ist %d x %d groß, ein Gegenstandsbild muss 16 x 16 sein", b, h); stbi_image_free(bild); return meldung; }
	for (i = 0; i < 256; i++) {
		const uint8_t *const q = bild + 4 * i; long best = -1; int wahl = 0;
		if (q[3] >= 128) for (j = 1; j < 32; j++) {
			const long r = q[0] - gegenstandsfarben[j][0] * 4L, g = q[1] - gegenstandsfarben[j][1] * 4L, bl = q[2] - gegenstandsfarben[j][2] * 4L, d = 3 * r * r + 4 * g * g + 2 * bl * bl;
			if (best < 0 || d < best) { best = d; wahl = j; }
		}
		ziel[i] = (uint8_t)(0x40 + wahl);
	}
	stbi_image_free(bild);
	return NULL;
}

/* Landkarte: 320 x 200, hoechstens 31 Farben. Farbe 28 bleibt die rote Reisespur des Spiels, mit ihr malt es auch die Orte.
 * Ziel wie KARTE.DAT: 64000 Bildpunkte, 2 Bytes Farbanzahl, 32 Farben je 3 Bytes 0 bis 63 */
#define KARTE_B 320
#define KARTE_H 200
#define SPUR 28
static char karte_pfad[4400];
const char *ressourcen_karte_pfad(void) { return karte_pfad[0] ? karte_pfad : NULL; }
static char ordner_hier[4400];
void ressourcen_ordner(const char *ordner) { snprintf(ordner_hier, sizeof(ordner_hier), "%s", ordner); }
static const char *relativ(const char *pfad) { const size_t l = strlen(ordner_hier); return l && !strncmp(pfad, ordner_hier, l) && pfad[l] == '/' ? pfad + l + 1 : strrchr(pfad, '/') ? strrchr(pfad, '/') + 1 : pfad; }
void ressourcen_karte(const char *pfad) { snprintf(karte_pfad, sizeof(karte_pfad), "%s", pfad ? pfad : ""); }
static int karte(const char *pfad, uint8_t *ziel)
{
	int b, h, i, j, farben = 0; uint32_t pal[31]; uint8_t *const bild = lies(pfad, &b, &h), *const p = ziel + KARTE_B * KARTE_H + 2;

	if (!bild) return 0;
	if (b != KARTE_B || h != KARTE_H) { snprintf(meldung, sizeof(meldung), "ist %d x %d groß, die Landkarte muss %d x %d sein", b, h, KARTE_B, KARTE_H); stbi_image_free(bild); return 0; }
	for (i = 0; i < b * h; i++) {
		const uint8_t *const q = bild + 4 * i; const uint32_t c = (uint32_t)q[0] << 16 | q[1] << 8 | q[2];
		if (q[3] < 255) { snprintf(meldung, sizeof(meldung), "hat durchsichtige Stellen, die Landkarte muss ganz deckend sein"); stbi_image_free(bild); return 0; }
		for (j = 0; j < farben && pal[j] != c; j++) { }
		if (j == farben) {
			if (farben == 31) { snprintf(meldung, sizeof(meldung), "hat mehr als 31 Farben. Umwandeln mit: python abenteuer/bild.py karte <Datei>"); stbi_image_free(bild); return 0; }
			pal[farben++] = c;
		}
		ziel[i] = (uint8_t)(j < SPUR ? j : j + 1);
	}
	stbi_image_free(bild);
	ziel[KARTE_B * KARTE_H] = 32; ziel[KARTE_B * KARTE_H + 1] = 0;
	for (j = 0; j < 31; j++) {
		const uint32_t c = j < farben ? pal[j] : 0; const int k = j < SPUR ? j : j + 1;
		p[3 * k] = (uint8_t)(c >> 18 & 63); p[3 * k + 1] = (uint8_t)(c >> 10 & 63); p[3 * k + 2] = (uint8_t)(c >> 2 & 63);
	}
	return 1;
}

/* ---------- fuer das Spiel ---------- */
/* Das Bild war beim Laden noch gut, der Autor hat es seitdem geaendert: melden und Ersatz zeigen, nicht das Spiel beenden */
static void kaputt(const char *pfad) { fprintf(stderr, "Skript: %s %s\n", pfad, meldung); fflush(stderr); }
int abenteuer_eigene_karte(uint8_t *ziel)
{
	static uint8_t neu[KARTE_B * KARTE_H + 2 + 96]; uint8_t spur[3];
	if (!karte_pfad[0]) return 0;
	memcpy(spur, ziel + KARTE_B * KARTE_H + 2 + 3 * SPUR, 3);	/* das Rot des Spiels behalten */
	if (!karte(karte_pfad, neu)) { kaputt(karte_pfad); return 0; }	/* dann die Karte des Spiels */
	memcpy(ziel, neu, sizeof(neu));
	memcpy(ziel + KARTE_B * KARTE_H + 2 + 3 * SPUR, spur, 3);
	return 1;
}
int abenteuer_eigenes_ortsbild(signed int nr, uint8_t *ziel)
{
	const char *const pfad = skript_ressource_pfad('a', nr, NULL);
	if (!pfad) return 0;
	if (!ortsbild(pfad, ziel)) { const uint32_t schwarz = 0; kaputt(pfad); memset(ziel + 12, 0, ORT_B * ORT_H); ortsbild_rahmen(ziel, &schwarz, 1); }	/* 0 hiesse Bild des Spiels, dessen Nummern enden bei 36 */
	return 1;
}
int abenteuer_eigenes_portraet(signed int nr, uint8_t *ziel)
{
	const char *const pfad = skript_ressource_pfad('h', nr, NULL);
	if (!pfad) { if (nr <= 70) return 0; memset(ziel, 0x20, 1024); return 1; }	/* falsche Nummer aus einer Variablen: leer statt hinter der Datei lesen */
	if (!kopf(pfad, ziel)) { kaputt(pfad); memset(ziel, 0x20, 1024); }	/* leeres Bild */
	return 1;
}
int abenteuer_ortsbild_gibt_es(signed int nr) { return (nr >= 1 && nr <= 36) || skript_ressource_pfad('a', nr, NULL); }

/* ---------- fuer pruefung.c: jedes eigene Bild einmal ganz lesen ---------- */
const char *ressourcen_pruefen(int i, const char **datei)
{
	static uint8_t platz[KARTE_B * KARTE_H + 2 + 96]; const char *name, *pfad; int art;

	if (karte_pfad[0] && !i--) {
		*datei = relativ(karte_pfad);
		return karte(karte_pfad, platz) ? "" : meldung;
	}
	for (art = 0; art < 2; art++) {
		const char a = art ? 'h' : 'a'; int32_t nr;
		for (nr = art ? 71 : 37; nr < (art ? 71 : 37) + SKRIPT_EIGENE_BILDER; nr++) {
			if (!(pfad = skript_ressource_pfad(a, nr, &name)) || i--) continue;
			*datei = relativ(pfad);
			if (art ? kopf(pfad, platz) : ortsbild(pfad, platz)) return "";
			return meldung;
		}
	}
	return NULL;
}

/* fuer das Neuladen im laufenden Spiel, siehe neuladen.c */
const struct abenteuer_zustand *ressourcen_zustand(void)
{
	static const struct abenteuer_zustand z[] = { ZUSTAND(karte_pfad), ZUSTAND_ENDE };
	return z;
}
