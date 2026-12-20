"""Zeichnet das Aussehen "muehle" (bilder/gebaeude/muehle/HOUSE1_00.png bis HOUSE1_19.png) ganz neu, ohne Bildpunkte des Spiels.

Vom Spiel kommen nur die Umrisse der schraegen Waende (wo die Wand im Bild liegt), damit die Bilder in die Stadtansicht passen.
Dafuer zuerst die Bilder des Spiels auspacken:

    python abenteuer/stadtbilder.py auspacken <ordner>
    python abenteuer/muehle/quelle/muehle_bilder.py <ordner>

Farben: nur 128 bis 159, die Farben der Haeuser. 128 ist durchsichtig.
Bild 0 bis 3: Seite mit der Tuer, nah bis fern. 10 bis 13: die andere Seite, hier mit dem Wasserrad.
4 bis 9 und 14 bis 19: dieselben Seiten schraeg, gerechnet aus 0 und 10."""
import math
import os
import random
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from schraeg import kleiner, schraeg  # noqa: E402

ZIEL = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'bilder', 'gebaeude', 'muehle')
LEER = 128
# Farben der Haeuser (Nummern der Palette)
WEISS, HELL, GRAU1, GRAU2, GRAU3, GRAU4, DUNKEL, SCHWARZ = 129, 130, 131, 132, 133, 134, 135, 136
HAUT1, HAUT2, HAUT3, HOLZ1, HOLZ2, HOLZ3, HOLZ4, ROTBRAUN = 137, 138, 139, 140, 141, 142, 143, 144
ROT1, ROT2, ROT3 = 145, 146, 147
GRUEN1, GRUEN2, GRUEN3, GRUEN4, GRUEN5 = 148, 149, 150, 151, 152
GOLD1, GOLD2, GOLD3 = 153, 154, 155
BLAU1, BLAU2, BLAU3, BLAU4 = 156, 157, 158, 159


def leer(b, h, palette):
    bild = Image.new('P', (b, h), LEER)
    bild.putpalette(palette)
    return bild


def dach(d, b, h, zufall):
    """Strohdach als Kante oben: Halme in Braun und Gold, unten eine dunkle Kante."""
    for x in range(b):
        tief = h - 2 + zufall.randint(-1, 2)
        for y in range(tief):
            d.point((x, y), fill=zufall.choice([HAUT1, HAUT2, HAUT3, HAUT3, GOLD2, HOLZ1]))
        d.point((x, tief), fill=HOLZ4)
        d.point((x, tief + 1), fill=SCHWARZ)
    for _ in range(b // 2):  # dunkle Halme
        x = zufall.randrange(b)
        y = zufall.randrange(max(1, h - 4))
        d.line((x, y, x + zufall.choice([-1, 0, 1]), y + 3), fill=HOLZ2)


def mauer(d, x0, y0, x1, y1, zufall):
    """Bruchsteinmauer: Reihen aus Steinen mit Licht oben links und Schatten unten rechts."""
    d.rectangle((x0, y0, x1, y1), fill=GRAU4)
    y = y0
    while y < y1:
        hoehe = zufall.randint(9, 13)
        x = x0 - zufall.randint(0, 10)
        while x < x1:
            breite = zufall.randint(13, 24)
            a, b = max(x0, x + 1), min(x1, x + breite - 1)
            c, e = y + 1, min(y1, y + hoehe - 1)
            if b - a > 2 and e - c > 2:
                d.rounded_rectangle((a, c, b, e), radius=3, fill=zufall.choice([HELL, GRAU1, GRAU1, GRAU2]))
                d.line((a + 1, c, b - 2, c), fill=WEISS)
                d.line((a, c + 1, a, e - 2), fill=WEISS)
                d.line((a + 2, e, b, e), fill=GRAU3)
                d.line((b, c + 2, b, e), fill=GRAU3)
                for _ in range(2):  # Flecken
                    d.point((zufall.randint(a + 1, b - 1), zufall.randint(c + 1, e - 1)), fill=GRAU2)
            x += breite
        y += hoehe


def tuer(d, x0, y0, x1, y1):
    d.rectangle((x0 - 3, y0 - 3, x1 + 3, y1), fill=SCHWARZ)  # Rahmen
    d.rectangle((x0 - 2, y0 - 2, x1 + 2, y1), fill=HOLZ4)
    d.rectangle((x0, y0, x1, y1), fill=HOLZ2)
    for x in range(x0 + 6, x1, 7):  # Bretter
        d.line((x, y0, x, y1), fill=HOLZ4)
        d.line((x + 1, y0, x + 1, y1), fill=HOLZ1)
    for y in (y0 + 10, y1 - 12):  # Beschlaege
        d.rectangle((x0 + 1, y, x1 - 1, y + 2), fill=DUNKEL)
        d.line((x0 + 1, y, x1 - 1, y), fill=GRAU2)
    d.rectangle((x1 - 8, (y0 + y1) // 2, x1 - 5, (y0 + y1) // 2 + 3), fill=GRAU3)  # Griff
    for i in range(3):  # Stufen
        d.rectangle((x0 - 6 + 2 * i, y1 + 1 + 2 * i, x1 + 6 - 2 * i, y1 + 2 + 2 * i), fill=[GRAU2, GRAU3, GRAU4][i])


def fenster(d, x0, y0, x1, y1):
    d.rectangle((x0 - 3, y0 - 3, x1 + 3, y1 + 3), fill=HOLZ4)
    d.rectangle((x0 - 2, y0 - 2, x1 + 2, y1 + 2), fill=HOLZ3)
    d.rectangle((x0, y0, x1, y1), fill=BLAU1)
    d.rectangle((x0, y0, x1, (y0 + y1) // 2 - 4), fill=BLAU2)
    d.line((x0 + 2, y0 + 2, x0 + 8, y0 + 2), fill=BLAU4)  # Glanz
    xm, ym = (x0 + x1) // 2, (y0 + y1) // 2
    d.rectangle((xm - 1, y0, xm + 1, y1), fill=HOLZ3)
    d.rectangle((x0, ym - 1, x1, ym + 1), fill=HOLZ3)
    d.rectangle((x0 - 5, y1 + 3, x1 + 5, y1 + 6), fill=GRAU2)  # Sims
    d.line((x0 - 5, y1 + 3, x1 + 5, y1 + 3), fill=WEISS)


def rad(d, cx, cy, r, winkel=0.0):
    """Wasserrad: Kranz, Speichen, Nabe und Schaufeln."""
    for k in range(12):  # Schaufeln
        a = winkel + k * math.pi / 6
        x, y = cx + (r + 3) * math.cos(a), cy + (r + 3) * math.sin(a)
        dx, dy = 5 * math.cos(a), 5 * math.sin(a)
        nx, ny = -2.5 * math.sin(a), 2.5 * math.cos(a)
        punkte = [(x - dx + nx, y - dy + ny), (x + dx + nx, y + dy + ny), (x + dx - nx, y + dy - ny), (x - dx - nx, y - dy - ny)]
        d.polygon(punkte, fill=HOLZ2, outline=SCHWARZ)
    d.ellipse((cx - r, cy - r, cx + r, cy + r), outline=SCHWARZ, width=1)
    d.ellipse((cx - r + 1, cy - r + 1, cx + r - 1, cy + r - 1), outline=HOLZ3, width=4)
    d.ellipse((cx - r + 2, cy - r + 2, cx + r - 2, cy + r - 2), outline=HOLZ1, width=1)
    d.ellipse((cx - r + 5, cy - r + 5, cx + r - 5, cy + r - 5), outline=SCHWARZ, width=1)
    for k in range(8):  # Speichen
        a = winkel + k * math.pi / 4 + math.pi / 8
        d.line((cx, cy, cx + (r - 5) * math.cos(a), cy + (r - 5) * math.sin(a)), fill=HOLZ4, width=3)
        d.line((cx, cy, cx + (r - 5) * math.cos(a), cy + (r - 5) * math.sin(a)), fill=HOLZ2, width=1)
    d.ellipse((cx - 7, cy - 7, cx + 7, cy + 7), fill=HOLZ4, outline=SCHWARZ)
    d.ellipse((cx - 3, cy - 3, cx + 3, cy + 3), fill=DUNKEL)


def wasser(d, x0, y0, x1, y1, zufall):
    d.rectangle((x0, y0, x1, y1), fill=BLAU1)
    for y in range(y0 + 1, y1, 3):
        x = x0 + zufall.randint(0, 6)
        while x < x1:
            l = zufall.randint(4, 10)
            d.line((x, y, min(x1, x + l), y), fill=zufall.choice([BLAU2, BLAU3, BLAU3]))
            x += l + zufall.randint(3, 8)
    d.line((x0, y0, x1, y0), fill=BLAU4)


def sack(d, x0, y0, x1, y1):
    d.rounded_rectangle((x0, y0 + 4, x1, y1), radius=5, fill=GOLD1, outline=GOLD3)
    d.line((x0 + 3, y0 + 7, x0 + 3, y1 - 3), fill=WEISS)
    d.line((x1 - 3, y0 + 8, x1 - 3, y1 - 2), fill=GOLD2)
    xm = (x0 + x1) // 2
    d.polygon([(xm - 4, y0 + 5), (xm + 4, y0 + 5), (xm + 2, y0), (xm - 2, y0)], fill=GOLD2, outline=GOLD3)
    d.line((xm - 4, y0 + 4, xm + 4, y0 + 4), fill=HOLZ4)


def mahlstein(d, cx, cy, r):
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=GRAU1, outline=SCHWARZ)
    d.ellipse((cx - r + 3, cy - r + 3, cx + r - 3, cy + r - 3), outline=GRAU2)
    for k in range(6):  # Rillen
        a = k * math.pi / 3
        d.line((cx + 5 * math.cos(a), cy + 5 * math.sin(a), cx + (r - 3) * math.cos(a + 0.4), cy + (r - 3) * math.sin(a + 0.4)), fill=GRAU3)
    d.ellipse((cx - 4, cy - 4, cx + 4, cy + 4), fill=DUNKEL)


def schild(d, x0, y0, x1, y1):
    d.rectangle((x0, y0, x1, y1), fill=GOLD2, outline=HOLZ4)
    d.line((x0 + 1, y0 + 1, x1 - 1, y0 + 1), fill=GOLD1)
    cx, cy, r = (x0 + x1) // 2, (y0 + y1) // 2, (y1 - y0) // 2 - 2
    d.ellipse((cx - r, cy - r, cx + r, cy + r), outline=HOLZ4)
    for k in range(4):
        a = k * math.pi / 4
        d.line((cx - r * math.cos(a), cy - r * math.sin(a), cx + r * math.cos(a), cy + r * math.sin(a)), fill=HOLZ4)
    d.line((x0 + 4, y0 - 4, x0 + 4, y0), fill=SCHWARZ)  # Ketten
    d.line((x1 - 4, y0 - 4, x1 - 4, y0), fill=SCHWARZ)


def gras(d, x0, x1, y, zufall):
    for x in range(x0, x1, 2):
        if zufall.random() < 0.6:
            d.line((x, y, x + zufall.choice([-1, 0, 1]), y - zufall.randint(2, 6)), fill=zufall.choice([GRUEN2, GRUEN3, GRUEN4]))


def vorn_tuer(palette):
    """Bild 0: die Seite mit der Tuer, 170 x 115."""
    zufall = random.Random(7)
    b, h = 170, 115
    bild = leer(b, h, palette)
    d = ImageDraw.Draw(bild)
    mauer(d, 0, 14, b - 1, h - 6, zufall)
    d.rectangle((0, h - 5, b - 1, h - 1), fill=SCHWARZ)
    dach(d, b, 16, zufall)
    tuer(d, 26, 44, 60, h - 12)
    schild(d, 28, 28, 58, 40)
    fenster(d, 98, 42, 136, 72)
    mahlstein(d, 82, h - 22, 14)
    sack(d, 132, h - 34, 150, h - 7)
    sack(d, 148, h - 30, 166, h - 7)
    sack(d, 141, h - 52, 158, h - 31)
    gras(d, 0, 20, h - 6, zufall)
    gras(d, 66, 72, h - 6, zufall)
    return bild


def vorn_rad(palette):
    """Bild 10: die andere Seite mit dem Wasserrad, 170 x 116."""
    zufall = random.Random(11)
    b, h = 170, 116
    bild = leer(b, h, palette)
    d = ImageDraw.Draw(bild)
    mauer(d, 0, 14, b - 1, h - 6, zufall)
    dach(d, b, 16, zufall)
    fenster(d, 112, 40, 148, 68)
    d.rectangle((0, h - 15, 112, h - 1), fill=SCHWARZ)  # Graben
    wasser(d, 0, h - 13, 110, h - 1, zufall)
    d.rectangle((112, h - 5, b - 1, h - 1), fill=SCHWARZ)
    gras(d, 116, b, h - 6, zufall)
    d.rectangle((52, 70, 60, h - 14), fill=HOLZ4)  # Lager des Rads
    rad(d, 56, 80, 42, winkel=0.2)
    for x, y in ((14, h - 14), (20, h - 15), (92, h - 14), (98, h - 15), (30, h - 12)):  # Gischt
        d.point((x, y), fill=WEISS)
        d.point((x + 1, y - 1), fill=BLAU4)
    return bild


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        sys.exit(1)
    spiel = sys.argv[1]
    os.makedirs(ZIEL, exist_ok=True)
    vorlagen = [Image.open(os.path.join(spiel, f'HOUSE1_{n:02d}.png')) for n in range(20)]
    palette = vorlagen[0].getpalette()
    tuerseite, radseite = vorn_tuer(palette), vorn_rad(palette)
    for n in range(20):
        vorn = tuerseite if n < 10 else radseite
        k = n % 10
        if k == 0:
            bild = vorn
        elif k < 4:
            bild = kleiner(vorn, vorlagen[n].size)
        else:
            bild = schraeg(vorn, vorlagen[n])
        assert bild.size == vorlagen[n].size, (n, bild.size, vorlagen[n].size)
        bild.save(os.path.join(ZIEL, f'HOUSE1_{n:02d}.png'))
    print(f'{ZIEL}: 20 Bilder')


if __name__ == '__main__':
    main()
