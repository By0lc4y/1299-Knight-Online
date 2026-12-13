"""1299 Knight Online: sunucu .smd haritasindan istemcinin okuyabildigi basit bir .gtd uretir.

Kullanim:  python smd_to_gtd.py In_dungeon02.smd in_dungeon02_myko.gtd [ad]

- Yukseklikler .smd'den alinir (sunucu C3DMap::LoadTerrain ile ayni dizilis).
- Zemin dokusu yok (tile sayisi 0, renk haritasi yok): zemin duz tek renk gorunur.
- Cikti bicimi istemcinin CN3Terrain::Load (N3FORMAT_VER_1264+) okudugu bicimdir:
  int32 surum, int32 ad uzunlugu, ad, int32 N, N*N MAPDATA, yama verisi, cim, 260 bayt,
  tile sayisi 0, isik haritasi 0, nehir 0, golet 0.
Oyun verisi icermez; girdi dosyasi kullanicinin kendi .smd dosyasidir.
"""
import math
import struct
import sys

PATCH_TILE_SIZE = 8
TILE_SIZE = 4.0
NO_TILE = 1023


def smd_heights(path):
    b = open(path, "rb").read()
    n, unit = struct.unpack_from("<if", b, 0)
    if n < 9 or (n - 1) % PATCH_TILE_SIZE != 0 or unit != TILE_SIZE:
        raise SystemExit(f"desteklenmeyen smd: N={n} birim={unit}")
    vals = struct.unpack_from(f"<{n * n}f", b, 8)
    # In_dungeon02/04 ile dogrulandi: .smd yukseklik sirasi .gtd ile birebir ayni (x*n + z).
    return n, [[vals[x * n + z] for z in range(n)] for x in range(n)]


def build(n, h, name):
    out = bytearray()
    nb = name.encode("ascii")
    out += struct.pack("<ii", 0, len(nb)) + nb
    out += struct.pack("<i", n)
    bits = 1 | (NO_TILE << 11) | (NO_TILE << 21)
    for x in range(n):
        for z in range(n):
            out += struct.pack("<fI", h[x][z], bits)
    pats = (n - 1) // PATCH_TILE_SIZE
    half = PATCH_TILE_SIZE * TILE_SIZE / 2
    for px in range(pats):
        for pz in range(pats):
            ys = [h[x][z]
                  for x in range(px * PATCH_TILE_SIZE, px * PATCH_TILE_SIZE + PATCH_TILE_SIZE + 1)
                  for z in range(pz * PATCH_TILE_SIZE, pz * PATCH_TILE_SIZE + PATCH_TILE_SIZE + 1)]
            lo, hi = min(ys), max(ys)
            radius = math.sqrt(half * half * 2 + ((hi - lo) / 2) ** 2)
            out += struct.pack("<ff", (lo + hi) / 2, radius)
    out += bytes(n * n)          # cim ozellikleri
    out += bytes(260)            # cim dosya adi (MAX_PATH)
    out += struct.pack("<i", 0)  # tile doku sayisi
    out += struct.pack("<i", 0)  # isik haritasi sayisi
    out += struct.pack("<i", 0)  # nehir sayisi
    out += struct.pack("<i", 0)  # golet sayisi
    return bytes(out)


if __name__ == "__main__":
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    n, h = smd_heights(sys.argv[1])
    name = sys.argv[3] if len(sys.argv) > 3 else sys.argv[2].rsplit("\\", 1)[-1].rsplit("/", 1)[-1].split(".")[0]
    data = build(n, h, name)
    open(sys.argv[2], "wb").write(data)
    print(f"{sys.argv[2]}: N={n}, {len(data)} bayt")
