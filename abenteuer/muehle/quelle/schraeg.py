"""Hilfen fuer die Bilder eines Hauses: verkleinern und schraeg stellen (wie das Spiel die Seitenwaende zeigt)."""
from PIL import Image

LEER = 128  # Farbe 128: durchsichtig


def kleiner(bild, groesse):
    """Verkleinern ohne neue Farben: naechster Bildpunkt."""
    return bild.resize(groesse, Image.NEAREST)


def schraeg(vorn, vorlage, gespiegelt=True):
    """Die Vorderansicht vorn so verzerren, dass sie die Umrisse von vorlage (eine schraege Wand des Spiels) fuellt.
    Je Spalte der Vorlage: oberer und unterer Rand der Wand. Die Lage auf der Wand folgt der Tiefe (1 / Hoehe)."""
    w, h = vorlage.size
    vp = vorlage.load()
    raender = []
    for x in range(w):
        ys = [y for y in range(h) if vp[x, y] != LEER]
        raender.append((min(ys), max(ys)) if ys else None)
    hoehen = [b - a + 1 if r else 0 for r in raender for a, b in [r or (0, 0)]]
    gueltig = [x for x in range(w) if raender[x]]
    if not gueltig:
        return vorlage.copy()
    tief = {x: 1.0 / hoehen[x] for x in gueltig}
    t0, t1 = min(tief.values()), max(tief.values())
    nah = max(gueltig, key=lambda x: hoehen[x])
    neu = Image.new('P', (w, h), LEER)
    neu.putpalette(vorlage.getpalette())
    sp = vorn.load()
    np_ = neu.load()
    sw, sh = vorn.size
    for x in gueltig:
        u = 0.0 if t1 == t0 else (tief[x] - t0) / (t1 - t0)  # 0 = nah, 1 = fern
        sx = int(u * (sw - 1))
        if gespiegelt == (nah > w // 2):
            sx = sw - 1 - sx
        a, b = raender[x]
        for y in range(a, b + 1):
            sy = int((y - a) * (sh - 1) / max(1, b - a))
            np_[x, y] = sp[sx, sy]
    return neu
