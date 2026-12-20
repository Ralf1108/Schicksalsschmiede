"""Bildersatz einer Stadt: die Bilder des Spiels als PNG auspacken, bearbeiten und als Unterordner ins Abenteuer legen.
Das Spiel liest die PNG selbst ("häuser": "<Unterordner>" im Stadtplan, oder bilder/gebaeude/<name>/ für ein einzelnes Haus) und baut daraus beim Laden die Dateien des Spiels.

  python abenteuer/stadtbilder.py auspacken <PNG-Ordner>                PNG aus der eigenen Kopie des Spiels
  python abenteuer/stadtbilder.py auspacken <PNG-Ordner> <NVF-Ordner>   PNG aus NVF-Dateien (HOUSE1.NVF ...), etwa einem alten Bildersatz
  python abenteuer/stadtbilder.py einpacken <PNG-Ordner> <Zielordner>   NVF-Dateien, nur zum Vergleich mit dem, was das Spiel baut

Jedes Bild wird ein PNG mit Farbtabelle (256 Farben), zum Beispiel HOUSE1_00.png. Beim Bearbeiten zählt die Nummer der
Farbe, nicht ihr Aussehen: Gebäude nutzen 0x80 bis 0x9f, der Himmel 0xa0 bis 0xbf, der Boden 0x00 bis 0x1f. 0x80 ist bei
Gebäuden durchsichtig, 0x00 bei Teilen des Bodens. Größe und Zahl der Bilder müssen bleiben.
Die Farben selbst nimmt einpacken nur aus zwei Dateien: Gebäude und Himmel aus TDIVERSE_00.png, Boden aus TFLOOR2_00.png.
Eine Datei, von der kein Bild da ist, nimmt das Spiel aus SCHICK.DAT. Fehlt TDIVERSE_00.png oder TFLOOR2_00.png, bleiben die Farben des Spiels. Die Spieldateien liest es aus DSA_GAME_DIR oder dem GOG-Ordner.
Was aus dem Spiel ausgepackt wird, sind Originaldaten: nicht veröffentlichen. Braucht: pip install pillow
"""
import os, pathlib, re, struct, sys
from PIL import Image

WURZEL = pathlib.Path(__file__).resolve().parent.parent
DATEIEN = ['HOUSE1', 'HOUSE2', 'HOUSE3', 'HOUSE4', 'TDIVERSE', 'TFLOOR1', 'TFLOOR2', 'FINGER', 'LTURM']
FARBEN = {'TDIVERSE': 64, 'TFLOOR1': 32, 'TFLOOR2': 32, 'LTURM': 64}   # Farbtabelle am Ende der Datei, so viele Farben wie im Spiel


def spiel():
    ordner = pathlib.Path(os.environ.get('DSA_GAME_DIR') or r'C:\Program Files\GOG Galaxy\Games\Realms of Arkania')
    kopf = (WURZEL / 'Quelle/common.h').read_text(encoding='latin-1'); d = (ordner / 'SCHICK.DAT').read_bytes()
    def datei(name):
        i = int(re.search(rf'ARCHIVE_FILE_{name}_NVF\s*=\s*(\d+)', kopf)[1]); a, b = struct.unpack_from('<2I', d, i * 4); return d[a:b]
    return datei


def rle_aus(q, b, h):
    aus = bytearray(); i = 0
    while len(aus) < b * h:
        if q[i] == 0x7f: aus += bytes([q[i + 2]]) * q[i + 1]; i += 3
        else: aus.append(q[i]); i += 1
    return bytes(aus)


def rle_ein(punkte):
    aus = bytearray(); i = 0
    while i < len(punkte):
        n = 1
        while i + n < len(punkte) and punkte[i + n] == punkte[i] and n < 255: n += 1
        if n > 3 or punkte[i] == 0x7f: aus += bytes([0x7f, n, punkte[i]])
        else: aus += bytes([punkte[i]]) * n
        i += n
    return bytes(aus)


def bilder(nvf):
    n = struct.unpack_from('<H', nvf, 1)[0]; masse = [struct.unpack_from('<HHI', nvf, 3 + 8 * i) for i in range(n)]; o = 3 + 8 * n; aus = []
    for b, h, l in masse: aus.append((b, h, rle_aus(nvf[o:o + l], b, h))); o += l
    return aus, nvf[o:]


def auspacken(ziel, aus=None):
    datei = spiel(); ziel = pathlib.Path(ziel); ziel.mkdir(parents=True, exist_ok=True)
    if aus:   # aus einem Ordner mit NVF-Dateien, was fehlt aus dem Spiel
        vom_spiel = datei; aus = pathlib.Path(aus)
        datei = lambda name: (aus / f'{name}.NVF').read_bytes() if (aus / f'{name}.NVF').exists() else vom_spiel(name)
    pal = [0] * 768
    _, rest = bilder(datei('TDIVERSE')); pal[0x80 * 3:0xc0 * 3] = [v * 4 + v // 16 for v in rest[2:2 + 192]]
    _, rest = bilder(datei('TFLOOR2')); pal[0:96] = [v * 4 + v // 16 for v in rest[2:2 + 96]]
    for name in DATEIEN:
        for k, (b, h, punkte) in enumerate(bilder(datei(name))[0]):
            im = Image.frombytes('P', (b, h), punkte); im.putpalette(pal); im.save(ziel / f'{name}_{k:02d}.png')
    print(f'{ziel}: {len(list(ziel.glob("*.png")))} Bilder')


def einpacken(quelle, ziel):
    datei = spiel(); quelle = pathlib.Path(quelle); ziel = pathlib.Path(ziel); ziel.mkdir(parents=True, exist_ok=True)
    def farben(name, ab, n):
        pal = Image.open(quelle / f'{name}_00.png').getpalette() or []
        pal += [0] * (768 - len(pal)); return bytes(v >> 2 for v in pal[ab * 3:(ab + n) * 3])
    for name in DATEIEN:
        alt, _ = bilder(datei(name)); pfade = [quelle / f'{name}_{k:02d}.png' for k in range(len(alt))]
        if not all(p.exists() for p in pfade): continue
        kopf, daten = bytearray([5]) + struct.pack('<H', len(alt)), bytearray()
        for p, (b, h, _) in zip(pfade, alt):
            im = Image.open(p)
            if im.mode != 'P': sys.exit(f'{p.name}: braucht eine Farbtabelle (PNG mit Palette), damit die Nummern der Farben bleiben')
            if im.size != (b, h): sys.exit(f'{p.name}: ist {im.size[0]} x {im.size[1]} groß, im Spiel {b} x {h}')
            z = b''.join(rle_ein(im.tobytes()[y * b:(y + 1) * b]) for y in range(h))   # das Spiel entpackt zeilenweise, kein Lauf über das Zeilenende
            kopf += struct.pack('<HHI', b, h, len(z)); daten += z
        if name in FARBEN:
            n = FARBEN[name]; daten += struct.pack('<H', n) + (farben('TDIVERSE', 0x80, n) if n == 64 else farben('TFLOOR2', 0, n))
        (ziel / f'{name}.NVF').write_bytes(kopf + daten); print(f'{ziel / name}.NVF: {len(alt)} Bilder')


if __name__ == '__main__':
    if len(sys.argv) in (3, 4) and sys.argv[1] == 'auspacken': auspacken(*sys.argv[2:])
    elif len(sys.argv) == 4 and sys.argv[1] == 'einpacken': einpacken(sys.argv[2], sys.argv[3])
    else: sys.exit(__doc__)
