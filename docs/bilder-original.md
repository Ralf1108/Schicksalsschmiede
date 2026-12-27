# Bilder des Originals: was der Code erwartet

Nachschlagewerk, Stand 15.12.2026. Für Abenteuerautoren gekürzt in [dsa-script/bilder.md](dsa-script/bilder.md). Quelle: `Quelle/*.c`, `Quelle/seg008.asm`, `Nativ/abenteuer/*.c`, `Nativ/platform/vgalib.c`.
Geprüft heißt: im Code gelesen, mit Datei:Zeile. **Daten** heißt: an SCHICK.DAT (GOG) nachgezählt (entpackt und je Bild die benutzten Farbindizes gezählt). **Vermutung** ist gekennzeichnet.

## 0. Grundlagen (gelten für alle Tabellen)

**Laden und Ersetzen (geprüft).** Jedes Bild aus SCHICK.DAT läuft über `load_archive_file()` (seg002.c:1181) → `open_and_seek_dat()` (seg002.c:1050). Dort sucht der Port zuerst `abenteuer_datei(welt_dateiname(i))` im Abenteuerordner (seg002.c:1056-1062; `Nativ/abenteuer/paket.c:78`). `welt_dateiname()` (`Nativ/abenteuer/welt.c:108`) liefert für alle Bilddateien einfach `g_fnames_v302de[i]`; umgelenkt werden nur Stadtpläne/-texte und Dungeondateien. Auch TEMP-Kopien (`index | 0x8000`) holen sich ihren Inhalt beim ersten Anlegen über denselben Weg (seg002.c:1191-1243). **Ergebnis: jede Bilddatei in SCHICK.DAT ist heute schon per gleichnamiger Datei im Abenteuerordner ersetzbar.** Ausnahmen: Einträge mit leerem Namen (154, 155, 158), `load_regular_file()` (nur GAMES.NAM, seg002.c:1155), Heldenporträts (stecken in den .CHR-Spielständen), Intro (INTRODAT.*, eigener 8086-Emulator `Nativ/platform/dsa_intro.cpp`), Charaktergenerator (eigene Dateien GEN*.NVF, HEADS.DAT … über `dsa_platform_open_ci`, `Nativ/src/ngen_embed.c:45,1113ff`).
Einschränkung: `load_pp20()` hält PLAYM_UK, die vier K?BACK.DAT, KARTE-Index 5, PLAYM_US, ZUSTA_UK/US nach dem ersten Laden für die ganze Sitzung gepackt im Speicher (seg027.c:47-90); Kampffiguren werden im Heap gepuffert (seg027.c:255-280). Ein Wechsel des Ordners während einer Sitzung würde diese nicht neu laden (Vermutung: kommt nicht vor, der Ordner steht beim Start fest).

**Formate (geprüft).**
- *PP20 (Attic-Variante)*: `[LE32 gepackte Länge][4 Byte Effizienztabelle][Bitstrom][3 Byte entpackte Länge BE][1 Byte Skip]`, ohne „PP20“-Kennung. Aufruf `decomp_pp20(src, dst, src+4, len)` (seg027.c:59-66, seg028.c:737-741). Daten: BUCH.DAT beginnt `a03d0000 090a0c0d`, 0x3da0 = Dateilänge.
- *NVF*: Kopf wie bekannt. `compression_type` 0 = PP20 je Bild, 1 = Rohbytes kopieren (memmove), 2..5 = RLE (seg002.c:1279-1414). Bit 7 des Typbytes: entpackte Länge aus den letzten 4 Byte des PP20-Stroms (seg002.c:1366-1377). `image_num` wird auf 0..pics-1 begrenzt (seg002.c:1310-1314).
- *RLE* (`_decomp_rle`, seg008.asm:1314-1461): je Zeile, Byte 0x7F = Lauf `7F, Anzahl, Wert`, jedes andere Byte ist ein Bildpunkt. **Farbe 0x7F kann nur als Lauf `7F 01 7F` vorkommen.** Modus 3 = in Puffer mit Zeilenlänge width, 5 = dasselbe waagerecht gespiegelt über `g_text_output_buf` als Zeilenpuffer (300 Byte bis `g_buffer5_ptr`, seg120.c:471-472).
- *Rohbild mit Palette* („+64000+2“): 64000 Bildpunkte, dann LE16 Farbanzahl n, dann n·3 Byte RGB (seg120.c:941, seg093.c:843, seg024.c:98). Daten: KARTE.DAT 64000+2+96 (n=32), SKULL.NVF 64000+2+192 (n=64), Kampfhintergründe entpackt 64098 (n=32).
- *Palette am Dateiende* bei NVF-Dateien: `[Bilddaten][LE16 n][n·3 RGB]`; der Code nimmt immer die **letzten 3·n Byte** und ignoriert das Zählwort (seg028.c:272, seg025.c:410, seg065.c:138, seg106.c:924). Daten: Rest hinter den Bilddaten 194 = 2+192, 98 = 2+96, 290 = 2+288.
- Palettenwerte sind VGA-6-Bit (0..63); der Port maskiert mit 0x3F (`Nativ/platform/dsa_platform_sdl2.cpp:2579`).

**Zeichenroutinen und Transparenz (geprüft).** `do_pic_copy(mode)` (seg004.c:1136) → `_pic_copy` (seg008.asm:706-1033), Bildschirmbreite fest 320, Zuschnitt an `g_pic_copy_rect`:
- Modus 0: deckend.
- Modus 1: Zielpunkte mit Farbe **≥ 0xC8 (FRAME_COLOR) bleiben stehen** (Rahmen/Oberfläche schützt sich selbst). Mit `g_pic_copy_flag` (nur Ortsbild, seg004.c:119) unten ein festes Fenster, das trotzdem geschrieben wird (seg008.asm:712-716, 883-905).
- Modus 2: **Quellfarbe 0 durchsichtig**.
- Modus 3: Ausschnitt aus 320 breiter Quelle, deckend.
- `copy_solid`/`copy_solid_permuted` (seg008.asm:1236-1312): Farbe `solid` durchsichtig. Stadt/Dungeon: **128 (0x80)**, Stadt-Boden (TFLOOR): **0**, Türanimation: **0**.
- `restore_rect` / `restore_rect_rle(..., 2)` (seg004.c:613, 641): Farbe 0 durchsichtig.
- `make_ggst_cursor` (seg002.c:1732): Gegenstandsbild als Mauszeiger, Farbe **0x40** gilt als Hintergrund.

## 1. Oberfläche / Rahmen

| Datei | Format | Größe | Palette | Transparenz | Wo gezeigt | Fundstelle |
|---|---|---|---|---|---|---|
| PLAYM_UK (0, ARCHIVE_FILE_PLAYM_UK) | PP20 ganz, `load_pp20`, gepuffert | 320x200 fest (Kopie 0,0-319,199) | keine im Bild; 0xE0-0xFF aus `g_palette_special` (Code, datseg.c:2097); 0x00 schwarz. Daten: benutzt 0, 225-248, 253, 255 | Modus 0 | Spielmaske für Stadt/Dungeon/Orte | seg029.c:60-91, seg027.c:41 |
| PLAYM_US (214) | wie PLAYM_UK | 320x200 | wie PLAYM_UK | 0 | Spielmaske, wenn `g_playmask_us` | seg029.c:64-65 |
| ZUSTA_UK (20) / ZUSTA_US (215) | PP20 ganz, gepuffert | 320x200 (64000 ohne Palette) | 0x00-0x1F aus `g_statuspage_palette` (seg046.c:40); Daten: 0..30 | 0 | Charakterbogen | seg046.c:293-308 |
| POPUP.DAT (153) | PP20, entpackt nach `g_popup` | Stücke 16x8 (links/rechts) und 32x8 (Mitte), Versätze fest 0x000-0x580 | Daten: 216-223 (=0xD8-0xDF `g_palette_textbox`), 242 | 0 | Rahmen jeder Textbox | seg027.c:698-709, seg096.c:1000-1046 |
| ICONS (15) | roh, 576 Byte je Bild, `seek(icon_id*576)` | 24x24 fest (x..x+23) | keine eigene; Daten: 0-63 und 224-255 | Spielmaske Modus 0; Optionsbuch Modus 2 | 9 Menüknöpfe rechts; Icons im Optionsbuch | seg029.c:299-340, seg025.c:697-720 |
| BICONS (6) | roh, 9×576 | 24x24 | Daten: 224, 235-237 | 0 | leere Knopfplätze | seg029.c:337 |
| COMPASS (18) | NVF Typ 2, PP20 je Bild, 4 Bilder (Blickrichtung) | 52x22 fest (94,115)-(145,136) | Daten: 225-239, 255 → `g_palette_special` | Modus 2 (0) | Kompass unter dem 3D-Fenster | seg002.c:4535-4583, seg027.c:712 |
| OBJECTS.NVF (7) Bild 12-15 | NVF Typ 3, PP20 | Himmel 79x21, Berge 79x20, Sonne/Mond 8x8 (feste Puffer-Versätze 0x683/0xcaf/0xcef) | Werte ≠0 werden +0xE0 verschoben (`array_add`, seg004.c:815) → Bild muss 0..31 nutzen; 0xFA-0xFC je Tag/Nacht aus Code (seg004.c:44-45, 900) | Modus 2 (0) | Sonnenuhr (241,31) bzw. auf der Reisekarte | seg004.c:780-816, 866-960 |
| OBJECTS.NVF Bild 16 | wie oben | 91x33 (3003 Byte, `array_add(...,3003,0xe0)`) | +0xE0 | Modus 2 | grauer Rahmen der Uhr auf der Reisekarte | seg028.c:494-508, seg004.c:947-957 |
| GGSTS.NVF (13) | NVF Typ 2, PP20, 165 Bilder | 16x16 fest (x..x+15) | Daten: 64-95 → 0x40-0x5F (`g_palette_unknown4`, seg120.c:594) | Modus 0; 0x40 = Hintergrund für Zeiger | Gegenstandsbilder: Inventar, Händler, Zeiger | seg026.c:564-576, seg046.c:323-345, seg056.c:197 |
| BUCH.DAT (177) | PP20 ganz | 320x200 + 2 + 32 Farben (renderbuf+64002) | 0x00-0x1F aus der Datei | 0 | Optionsmenü, Tagebuch | seg025.c:513, 583; seg024.c:65, 98 |
| FONT6 (11) | 1-Bit-Glyphen, 592 Byte | keine Bitmap im eigentlichen Sinn | Textfarben 0xC8-0xCA | – | alle Texte | seg026.c:465 |

## 2. Städte 3D (Fenster 208x135 bei (16,2))

| Datei | Format | Größe | Palette | Transparenz | Wo gezeigt | Fundstelle |
|---|---|---|---|---|---|---|
| TDIVERSE.NVF (185) | NVF Typ 5, RLE (comp 3, gespiegelt 5), 9 Bilder | Bild 0 **muss 208 breit** sein (wird ohne Zeilenabstand in den 208er-Puffer entpackt), Daten 208x67; übrige aus Datei, Lage aus `g_tex_descr_table` | 64 Farben am Ende → 0x80-0xBF (Gebäude 0x80-0x9F, Himmel 0xA0-0xBF), nur tagsüber (7-20 Uhr) übernommen | Bild 0 deckend; Rest 128 | Himmel, Tempel, Wegweiser usw. | seg028.c:205-215, seg066.c:1042-1069, 1657-1772 |
| TFLOOR1.NVF (184) / TFLOOR2.NVF (287) | NVF Typ 5, RLE | Bild 0 208 breit, Daten 208x68; Himmel + Boden = 135 Zeilen | 32 Farben am Ende → 0x00-0x1F; TFLOOR2 nur bei `g_large_buf` (im Port immer) | Bild 0 deckend; Wasser/Gras (tex_set 0) Farbe 0 | Boden, Wasser, Gras | seg028.c:217-222, seg066.c:1364-1410 |
| HOUSE1-4.NVF (186-189) | NVF Typ 5, RLE, je 20 Bilder | aus Datei; Lage/Bildnummer fest aus Codetabellen (`g_visual_square_tex_house*`, `g_tex_descr_table`) | keine eigene, nutzen 0x80-0x9F von TDIVERSE; Daten 127/128-160 | 128 | Häuser; seltenster Typ wird nicht geladen | seg028.c:180-200, seg066.c:1415ff |
| FINGER.NVF (232) / LTURM.NVF (233) | NVF Typ 5, RLE, 4 Bilder | aus Datei | wie Häuser (LTURM hat eine Palette am Ende, die nicht benutzt wird) | 128 | Schild Gasthaus/Taverne bzw. Händler (tex_set 232/233) | seg028.c:286-293, seg066.c:1693-1696 |
| TOWNPAL.DAT (141) | 288 Byte = 3×32 RGB | – | Morgen-Zielpaletten Boden/Gebäude/Himmel; Abend-Ziele im Code (`g_*_fade_palette`) | – | Dämmerung 6-7 und 20-21 Uhr | seg027.c:740, seg002.c:2487-2540 |

Bildschirm: `do_pic_copy(1)` von (16,2) bis (223,136), Oberfläche ≥0xC8 bleibt (seg066.c:2224-2229). Palette: 0x00-0x1F `gs_palette_floor`, 0x80-0xBF `gs_palette_buildings`+`gs_palette_sky` (seg066.c:2297-2298, Spielstandswerte).

## 3. Dungeons 3D

| Datei | Format | Größe | Palette | Transparenz | Wo gezeigt | Fundstelle |
|---|---|---|---|---|---|---|
| SHIPSL.NVF (181), MARBLESL.NVF (183), STONESL.NVF (182) | NVF Typ 5, RLE (comp 3; Decke/Boden je Schritt 3/5) | **Bild 0 = Decke 208x79, Bild 1/2 = Boden 208x56** (fest: Boden ab Versatz 0x4030 = 208·79; Daten bestätigen). Bilder 8-13 ↔ 14-19 tauschen je Schritt. Übrige aus Datei, Lage/Nummer aus `g_dng_gfxtab`, `g_dng_tex_*` | 64 Farben am Dateiende → 0x80-0xBF, je nach Licht um bis zu 30 abgedunkelt (`DNG_lights`) | Wände usw. **128**; Türbild 31 beim Öffnen **0** | 3D-Ansicht; Wahl je Dungeon über `g_abenteuer.dungeon(id)->bilder` (Holz/Marmor/Stein) | seg028.c:51-133, seg075.c:432-466, 745-835, 1087-1150; seg003.c:149-216 |

## 4. Kampf

| Datei | Format | Größe | Palette | Transparenz | Wo gezeigt | Fundstelle |
|---|---|---|---|---|---|---|
| KDBACK/KCBACK/KLBACK/KSBACK.DAT (1-4), KDLBACK/KCLBACK/KLLBACK/KSLBACK.DAT (201-204) | PP20 ganz, ≤30000 Byte gepackt, nach `g_buffer8_ptr` | 320x200 + 2 + 32 Farben | 0x60-0x7F aus der Datei (`g_buffer8_ptr+0xfa02`); Daten: 0 und 96-127 | deckend (memcpy 64000, Modus 3 für Teilflächen) | Kampfbildschirm; `fig_background_id` 0-3 → Datei 1-4, 4-7 → 201-204 | seg032.c:1235-1245, seg028.c:732-745, seg032.c:110-131, seg006.c:157 |
| MFIGS (24) / WFIGS (234) / MONSTER (16) | je Figur ein NVF Typ 2 mit PP20-Bildern, Lage aus *.TAB | **32x40 fest** (Kämpferpuffer 0x508 = 32·40+8; `width=0x20,height=0x28`) | 0x00-0x1F `g_palette_fight1` (datseg.c:2062); Daten: 0-31 | Modus 2 (0) | Helden (männlich 1-43, weiblich 45-87) und Gegner (ab 89); Gegnerbild Bild 1 links oben | seg027.c:149-296, seg039.c:328-343, 615-636, seg006.c:507-560 |
| FIGHTOBJ.NVF (199) | NVF Typ 3, PP20, 63 Bilder | aus Datei | Daten: 97-128 → Palette des Hintergrunds (0x60-0x7F) + 0x80 | Modus 2 | Hindernisse/Schiffsteile auf dem Feld (Feldwert 50+n) | seg032.c:1228-1230, seg040.c:255-320 |
| WEAPONS.NVF (176) | NVF Typ 2, PP20, 144 Bilder | 14x14 | 0x00-0x1F | Modus 2 | Waffen in der Hand | seg032.c:1252-1254, seg005.c:894-905 |
| SPELLOBJ.NVF (178) | NVF Typ 3, PP20, 30 Bilder | aus Datei; Geschoss ≤400 Byte, Zaubereffekt ≤1300 Byte Puffer | 0x00-0x1F | Modus 2 | Geschosse, Zauberwirkung | seg032.c:1257-1259, seg045.c:162-167, 277-283 |
| OBJECTS.NVF Bild 10, 11 | PP20 | 22x11 (Puffer je 300) | Daten 201/202 (Textfarben) | Modus 2 | Feldmarke, Auswahlrahmen | seg040.c:211-228 |
| OBJECTS.NVF Bild 17 | PP20 | 76x49 (3724 Byte fest im Code) | alle Punkte ≠0 werden zu 0x80+Farbe (0x81-0x8E, `g_palette_fight2` 0x80-0x93) | Modus 2 | Stern mit Schadenszahl unten links (0,150)-(75,198) | seg040.c:230-236, seg005.c:135-145, 257-266 |

Kampfpalette (seg032.c:123-125): 0x00-0x1F Figuren, 0x60-0x7F Hintergrund, 0x80-0x93 Marken/Sterne. 0x20-0x5F bleiben aus `refresh_colors` (Porträts).

## 5. Gesichter / Porträts

| Datei | Format | Größe | Palette | Transparenz | Wo gezeigt | Fundstelle |
|---|---|---|---|---|---|---|
| IN_HEADS.NVF (179) | **kein NVF**: roh, 1024 Byte je Kopf, `seek(head*1024)`; 72704/1024 = 71 Köpfe | 32x32 fest | Daten: 32-63 → 0x20-0x3F `g_palette_general` | Modus 0 | Dialogbild (Textbox +6,+7), Kopf 41 = Totenkopf in der Heldenleiste | seg026.c:1321-1337, seg097.c:676-689, seg029.c:197-211 |
| Heldenbild `hero->pic` (in .CHR/.NPC) | roh 1024 Byte im Heldensatz | 32x32 | 0x20-0x3F; andere Gruppe: +0x40 → 0x60-0x7F (`g_palette_unknown1`) | 0 | Heldenleiste (posx,157), Charakterbogen (16,9), Kampf (2,10) | hero.h:247, seg029.c:191-238, seg046.c:311-319, seg006.c:470-487 |
| SPLASHES.DAT (236) | NVF Typ 4, Bilder roh kopiert (comp 1), Inhalt RLE; ≤3000 Byte gelesen, Puffer 1000 | 32x32 fest | Daten: 56-61 → 0x20-0x3F | `restore_rect_rle` Modus 2 (0) | Treffer-Spritzer LE (rot)/AE über dem Porträt | seg028.c:609-635, seg002.c:4142-4150 |
| SPSTAR.NVF (131) | **kein NVF**: 3×1024 Byte roh | 32x32 | Daten: 46-63 → 0x20-0x3F | Modus 2 | Sterne über dem Porträt nach einem Zauber | seg098.c:65-110 |
| TEMPICON (180) | NVF Typ 2, PP20, 13 Bilder, ≤7000 Byte | 41x23 (Daten); Ziel (99,88)-(139,110) fest | keine; Palette des Tempelbilds (ANIS 3, 0x00-0x1F); Daten 0-24 | Modus 0 | Gottessymbol im Tempel | seg026.c:1344-1367, seg061.c:122-146 |

## 6. Karten

| Datei | Format | Größe | Palette | Transparenz | Wo gezeigt | Fundstelle |
|---|---|---|---|---|---|---|
| KARTE.DAT (5) | **roh** (nicht PP20), 64098 Byte gelesen | 320x200 + 2 + 32 Farben | 0x00-0x1F aus der Datei (`+64000+2`); Daten 0-31; Port malt Orte in Farbe 0x1C hinein (`welt_karte`) | deckend | Reisekarte, Hafen | seg028.c:525-531, seg093.c:843, seg063.c:528; welt.c:134 |
| OBJECTS.NVF Bild 0-9 | NVF Typ 3, PP20 | 9x9 (100 Byte Raster) | Daten 0, 200-202 (Textfarben) | Modus 0 (0 wird schwarz gemalt) | Ortsmarken auf der Reisekarte | seg094.c:240-262, seg002.c:3675-3720 |
| SKARTE.NVF (206) | NVF Typ 3, PP20, 10 Teile, ≤30000 Byte | aus Datei; Lage fest `g_tmap_x/y` | 32 Farben am Dateiende → 0x00-0x1F; Daten 0-20 | Modus 0 | Schatzkarte (Hyggeliks Karte) | seg025.c:332-415; Port: skript_bild.c:31-66 (`teilebild`, beliebige Datei, gleiche Regeln) |

## 7. Animationen / Zwischensequenzen

| Datei | Format | Größe | Palette | Transparenz | Wo gezeigt | Fundstelle |
|---|---|---|---|---|---|---|
| ANIS (22) + ANIS.TAB (23) | eigenes Format: Kopf [0] LE32 Versatz Hauptbild, [4] Versatz Palettenkopf (6 Byte: u16, u16, Farbanzahl, Packflag), [8] u16 Breite, [10] u8 Höhe, [11] u8 Bereiche, [12..] Versätze der Bereiche; Hauptbild und Bereiche PP20 wenn Packflag | aus Datei; alle 36 Daten 208x135 | 32 Farben → 0x00-0x1F (`set_ani_pal` setzt fest 0x20, seg004.c:1018) | Hauptbild und Bereiche Modus 1 (Ziel ≥0xC8 bleibt) | Ortsbilder (Tempel, Händler, Kneipe, Reiseereignisse…), bei (16,2); Skript `bild` | seg027.c:303-528, seg004.c:93-150, 271-356 |
| GUERTEL.NVF (132) | NVF Typ 5, RLE, 12 Bilder, bis 128000 Byte gelesen | aus Datei; Daten 103x67, Rahmen fest (159,49)-(263,117), Bild bei (160,50) | 32 Farben am Ende → **0x80-0x9F** | Modus 0 | Totenkopfgürtel anlegen | seg106.c:903-990 |
| FACE.NVF (134) | NVF Typ 5, RLE | Bild 0 320x200 (Vollbild), Bild 1 320x20 bei y=20 | 96 Farben am Ende → 0x00-0x5F | Bild 1 Modus 2 | vor dem Endkampf | seg065.c:116-200 |
| HYGBACK.NVF (135) | NVF Typ 4, RLE | 320x200 | 64 Farben am Ende → 0x00-0x3F | 0 | Hintergrund der Hyggelik-Szene | seg065.c:276-300 |
| HYGGELIK.NVF (136) | NVF Typ 5, RLE, 26 Bilder | aus Datei, Lage fest im Code | keine, nutzt HYGBACK-Palette | Modus 2 | Hyggeliks Geist | seg065.c:300-400 |
| OUTRO1-3.NVF (138-140) | NVF Typ 2, PP20, 1 Bild | aus Datei, waagerecht mittig, y=0 | 64 Farben am Ende → 0x00-0x3F | 0 | Abspann | seg065.c:452-560 |
| SKULL.NVF (137) | **kein NVF**: roh 64000 + 2 + 64 Farben | 320x200 | 0x00-0x3F aus der Datei | deckend (memcpy) | Spiel verloren | seg120.c:915-955 |

## 8. Sonstiges

| Datei | Format | Größe | Palette | Transparenz | Wo gezeigt | Fundstelle |
|---|---|---|---|---|---|---|
| Mauszeiger | 16x16 Bitmasken im Code | 16x16 | Farbe 0xFF | Maske | überall | datseg.c:2134, seg004.c:677-712 |
| Automap-Kacheln | im Code | 7x7 | `g_palette_fight2` | – | Automap | seg074.c:14, 42 |
| FONT8 (12) | 1-Bit | – | – | – | wird nirgends geladen | seg097.c:15 |
| ATTIC (152) | leer (0 Byte) | – | – | – | – | Daten |
| Intro | INTRODAT.* in INTRO_E.OVL-Emulation | 320x200 | eigen | – | Start | Nativ/platform/dsa_intro.cpp |
| Charaktergenerator | GEN1-11.NVF, HEADS.DAT, DSALOGO.DAT, GENTIT.DAT, D*.DAT, TYPPIC.DAT… | – | eigen | – | Heldenerschaffung | Nativ/src/ngen_embed.c:1113-1163 (nicht untersucht) |

## Paletten

| Bereich | Inhalt, wer setzt ihn | Fundstelle |
|---|---|---|
| 0x00 | schwarz (`set_color`) | seg120.c:590, seg029.c:89 |
| 0x00-0x1F | **Szene**: Ortsbild ANIS, Stadtboden (TFLOOR/`gs_palette_floor`), KARTE.DAT, BUCH.DAT, SKARTE, Charakterbogen (`g_statuspage_palette`), im Kampf Figuren (`g_palette_fight1`) | seg004.c:1018-1022, seg066.c:2297, seg093.c:843, seg046.c:298, seg032.c:123 |
| 0x20-0x3F | `g_palette_general`: Porträts, IN_HEADS, SPSTAR, SPLASHES, Teile der ICONS | seg120.c:595 |
| 0x40-0x5F | `g_palette_unknown4`: Gegenstandsbilder GGSTS | seg120.c:594 |
| 0x60-0x7F | `g_palette_unknown1` (Vermutung: graue Porträts, da +0x40); im Kampf Hintergrundpalette | seg120.c:596, seg029.c:226, seg032.c:125 |
| 0x80-0xBF | 3D-Fenster: Stadt 0x80-0x9F Gebäude, 0xA0-0xBF Himmel; Dungeon 64 Farben aus der NVF; Kampf 0x80-0x93 `g_palette_fight2`; Gürtel 0x80-0x9F | seg066.c:2298, seg075.c:1145, seg032.c:124, seg106.c:929 |
| 0xC8-0xCA | Textfarben; **0xC8 = FRAME_COLOR**, ab hier schützt Modus 1 | seg120.c:593, seg008.asm:712 |
| 0xD8-0xDF | Textbox (POPUP) | seg120.c:592 |
| 0xE0-0xFF | `g_palette_special` (Spielmaske, Kompass, Icons, Sonnenuhr); 0xFA-0xFC Tag/Nacht der Uhr | seg029.c:91, seg004.c:900 |
| 0xFF | weiß, Mauszeiger | seg120.c:591 |
| Vollbilder | SKULL, HYGBACK, OUTRO: 0x00-0x3F; FACE: 0x00-0x5F; der Rest (UI-Farben) bleibt gesetzt | seg120.c:941, seg065.c:144, 300, 480 |

Paletten-Animation: nur Überblendungen (`pal_fade`, `pal_fade_in`), keine Farbzyklen: Dämmerung in der Stadt (seg002.c:2487-2540), Ein-/Ausblenden der Stadt/des Dungeons (seg066.c:2270-2290, seg025.c:840-880, seg075.c:1735-1750), Reisekarte verlassen (seg093.c:1105-1121), Licht im Dungeon (seg075.c:1087-1150, je Stufe −3 auf alle 64 Farben). Bereiche 0xC0-0xC7 und 0xCB-0xD7: kein `set_palette` darauf gefunden (Vermutung: ungenutzt).

## Grenzen

Puffer (Rechnung aus seg120.c:449-478: `g_buffer9_ptr` liegt 133580 Byte hinter dem Anfang des globalen Puffers, Größe 357000 → 223420 Byte bis zum Ende; GGSTS-Puffer `g_buffer10_ptr` bei buffer9+166229, Figurenpuffer bei +183000/+203000, seg120.c:571-581):

| Grenze | Wert | Fundstelle |
|---|---|---|
| Vollbild-Arbeitspuffer `g_renderbuf_ptr` | 65000 Byte (64000 + Palette) | seg120.c:455-463 |
| Kampfhintergrund gepackt | ≤ 30000 Byte | seg028.c:736 |
| Ortsbild (ANIS) | 36 Einträge (ANIS.TAB 148 Byte gelesen), Höhe ≤ 255 (u8), ≤ 10 Bereiche, ≤ 20 Bilder und ≤ 42 Wechsel je Bereich, ungeprüft (Überlauf) | seg027.c:720, datseg.h:169-180, seg002.c:196 |
| Ortsbild Zeichenfläche | 208x135 bei (16,2), Bereiche an (posx..+208, posy..+135) abgeschnitten | seg029.c:93-94, seg004.c:271-275 |
| 3D-Fenster | 208x135 fest, Decke 208x79, Boden 208x56 | seg066.c:1765, seg075.c:453, 805-813 |
| Dungeon-NVF | Original 0x2e248 = 189000 Byte (danach Türpuffer); Port: größere bekommen eigenen Speicher | seg003.c:157, paket.c:102 (`abenteuer_bilderplatz`) |
| Stadttexturen gesamt (3 Häuser + TDIVERSE + TFLOOR) | bis Ende des globalen Puffers ≈ 223420 Byte ab buffer9 (Vermutung aus der Rechnung; Port ohne Sonderbehandlung); überschreiben GGSTS- und Figurenpuffer, die deshalb neu geladen werden | seg028.c:233-252, seg026.c:575 |
| FINGER/LTURM | liest bis 64000 nach `g_buffer7_ptr`, aber nur 22008 Byte bis `g_buffer9_ptr` (dort liegen die Stadttexturen) → **≤ 22008 Byte** | seg028.c:290, seg120.c:474-476 |
| OBJECTS.NVF | Uhr/Reisekarte lesen nur **2000 Byte** (Bilder 0-16 müssen darin liegen, Daten: enden bei 1743), Kampf 3000 Byte in 3400-Byte-Puffer | seg004.c:786, seg028.c:497, seg094.c:250, seg032.c:1220 |
| FIGHTOBJ / WEAPONS / SPELLOBJ | Puffer **genau** 16919 / 6483 (0x1953) / 3935 (0xf5f) Byte = heutige Dateigröße | seg032.c:1229-1258, seg040.c:158-164 |
| FIGHTOBJ | 63 Bilder (Tabellen 0..62) | seg040.c:178-181 |
| GGSTS.NVF | Puffer genau 16771 Byte = Dateigröße; Bildnummer aus ITEMS.DAT (int16) | seg026.c:572, seg120.c:581 |
| Kampffigur | eine Figur (NVF) ≤ 20000 Byte, Länge als uint16 gelesen; Einzelbild 32x40 (Puffer 0x508) | seg027.c:171, 248; seg039.c:343 |
| Figurenzahl | MFIGS/WFIGS 43 (TAB 172 Byte), MONSTER 36 (TAB 144 Byte) | seg027.c:724-733, 195-210 |
| POPUP.DAT | entpackt ≤ 1665 Byte (`schick_alloc(1673)+8`), gepackt ≤ 500 | seg120.c:531, seg027.c:699 |
| ICONS/BICONS | je 576 Byte, 9 Plätze (5184), Knopfpositionen fest | seg029.c:297-307, seg120.c:533, datseg.c:2358 |
| COMPASS | 5000 Byte gelesen, Puffer `g_buffer6_ptr` nur 2200 bis zum nächsten | seg027.c:713, seg120.c:473-474 |
| TEMPICON | ≤ 7000 Byte | seg026.c:1356 |
| SPLASHES | ≤ 3000 Byte gelesen, beide Bilder zusammen ≤ 1000 Byte | seg028.c:618, seg120.c:528 |
| SKARTE / `teilebild` | ≤ 30000 Byte, höchstens 10 Teile, feste Lagen | seg025.c:367, 386; skript_bild.c:40 |
| FACE/HYGBACK/HYGGELIK/OUTRO | ≤ 64000 Byte gelesen; GUERTEL ≤ 128000 | seg065.c:135, 290, 305, 473; seg106.c:917-919 |
| Mittlerer Zeilenpuffer für gespiegelte RLE-Bilder | 300 Byte (`g_text_output_buf`) | seg002.c:1392, seg120.c:471-472 |
| Porträts | 32x32 fest, Leistenplätze x = 3, 46, 89, 132, 175, 218, 275 | datseg.c:2369 |
| Wahl der Bildersätze | Dungeon: 3 Sätze; Stadt: ein fester Satz für alle Städte; Kampf: 8 Hintergründe (`fig_background_id` 0-7) | seg028.c:76-78, 180-222; seg032.c:1235 |

## Offen/unsicher

- Ob RLE-Läufe über das Zeilenende hinausgehen dürfen: `_decomp_rle` zieht die Lauflänge vom Zeilenrest ab und schreibt weiter (seg008.asm:1374-1388). Vermutung: der Packer muss Läufe am Zeilenende beenden.
- Rolle von 0x60-0x7F außerhalb des Kampfs: Vermutung „graue Porträts“ aus der +0x40-Verschiebung (seg029.c:226); Inhalt von `g_palette_unknown1` nicht angesehen.
- Die Stadt-Obergrenze (≈223420 Byte) ist aus Zeigerrechnung, nicht getestet. Ebenso, ob im Port `g_large_buf` immer 1 ist (seg120.c:536-544 mit festem `freemem = 357000`: ja).
- OBJECTS.NVF Bild 18 (51x41): keine Verwendung gefunden (Suche nach `image_num = 18`).
- In SHIPSL/MARBLESL/TFLOOR2/HOUSE kommen laut Daten einzelne Farben außerhalb der gesetzten Palette vor (32, 56, 72, 126, 127, 156-159). Vermutung: unbenutzte Bilder oder Reste; nicht geprüft, welche Bilder.
- Die Angaben zur Lage jedes Einzelbilds (Tabellen `g_dng_gfxtab`, `g_tex_descr_table`, `g_gfxtab_*`, Hyggelik-Koordinaten) sind nicht einzeln aufgelistet; sie sind fest im Code, ein Ersatzbild muss also dieselbe Nummer und für die Wirkung etwa dieselbe Größe haben.
- Kommentar in common.h:1434-1441 (0-3 = „Leer“-Dateien KD**L**BACK) widerspricht dem Code (seg032.c:1235-1245: 0-3 → KDBACK..KSBACK, 4-7 → KDLBACK..KSLBACK). Hier gilt der Code.
- Charaktergenerator und Intro nicht untersucht.
