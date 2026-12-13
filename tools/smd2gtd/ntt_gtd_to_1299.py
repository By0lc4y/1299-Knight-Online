"""1299 Knight Online: yeni (NTT) .gtd arazisini 1299 istemcisinin okudugu bicime cevirir.

Kullanim:  python ntt_gtd_to_1299.py In_dungeon02.gtd in_dungeon02_myko.gtd [onek=yeni_onek ...]
  BDW (NTT dokulari 1299 DTex'te yok):
    python ntt_gtd_to_1299.py In_dungeon04.gtd in_dungeon04_myko.gtd intro_2013_jong_=map_ka_nground03_
      w2016_a001_=04elmo_ground_02_ w2016_a002_=map_ka_nground04_ w2016_a003_=map_ka_nground05_

NTT bicimi (In_dungeon02/04 ile dogrulandi):
  int32 ad uzunlugu, sifreli ad (anahtar 0x0816/0x6081/0x1608), int32 surum, int32 N,
  N*N x {float yukseklik, uint32 karo}, yama basina 3 float, cim N*N bayt, char[260],
  int32 karo sayisi, int32 kaynak sayisi, kaynak x char[260] (.gtt), karo x {int16, int16},
  int32 isik haritasi sayisi, ardindan sifreli adli nehir/golet bolumleri.
1299 ciktisi: int32 0, int32 ad uzunlugu, duz ad, ayni izgara, yama basina 2 float
(yuksekliklerden yeniden hesaplanir), ayni cim ve karo tablosu, isik/nehir/golet 0.
Surum 1+ dosyalarda N ve kaynak sayisi sifreli; ikisi de dosya duzeninden bulunur.
Oyun verisi icermez; girdi kullanicinin kendi dosyasidir.
"""
import math
import struct
import sys

PATCH_TILE_SIZE = 8
TILE_SIZE = 4.0


def remap_names(names, count, esle):
    """onek=yeni_onek: .gtt dosyasi 1299 DTex'te yoksa ayni sira numarali bir 1299 dokusuna yonlendirir."""
    out = bytearray(names)
    for i in range(count):
        raw = names[i * 260:(i + 1) * 260].split(b"\0")[0].decode("ascii")
        klasor, _, dosya = raw.rpartition("\\")
        for onek, yeni in esle:
            if dosya.lower().startswith(onek.lower()):
                hane = dosya.rsplit(".", 1)[0][-1]
                yeni_ad = (klasor + "\\" if klasor else "") + yeni + hane + ".gtt"
                out[i * 260:(i + 1) * 260] = yeni_ad.encode("ascii").ljust(260, b"\0")
                break
    return bytes(out)


def convert(src, name, esle=()):
    b = open(src, "rb").read()
    o = 0
    (name_len,) = struct.unpack_from("<i", b, o)
    if not 1 <= name_len <= 255:
        raise SystemExit("NTT basligi degil (ad uzunlugu)")
    o += 4 + name_len
    version, n = struct.unpack_from("<ii", b, o)
    o += 8
    if version < 0:
        raise SystemExit(f"desteklenmeyen surum: {version}")
    if version >= 1:
        # Surum 1+: N ve kaynak sayisi alanlari sifreli. N'yi dosya duzeninden buluruz:
        # karo tablosundaki ilk .gtt adi tam beklenen yerde olmali.
        n = None
        for aday in (33, 65, 129, 257, 513, 1025):
            p = aday - 1
            k = o + aday * aday * 8 + (p // PATCH_TILE_SIZE) ** 2 * 12 + aday * aday + 260 + 8
            if b".gtt" in b[k:k + 260].lower():
                n = aday
                break
        if n is None:
            raise SystemExit("surum 1 dosyasinda harita boyu bulunamadi")
    if n < 9 or (n - 1) % PATCH_TILE_SIZE:
        raise SystemExit(f"desteklenmeyen boyut: {n}")
    grid = b[o:o + n * n * 8]
    o += n * n * 8
    pats = (n - 1) // PATCH_TILE_SIZE
    o += pats * pats * 12
    grass = b[o:o + n * n]
    o += n * n
    grass_name = b[o:o + 260]
    o += 260
    tile_count, src_count = struct.unpack_from("<ii", b, o)
    if version >= 1:
        src_count = 0  # sifreli; ardisik .gtt adlarini sayariz
        while b".gtt" in b[o + 8 + src_count * 260:o + 8 + (src_count + 1) * 260].lower():
            src_count += 1
    if not (0 <= tile_count <= 1023 and 0 <= src_count <= 1024):
        raise SystemExit(f"karo tablosu okunamadi: {tile_count} {src_count}")
    o += 8
    names = b[o:o + src_count * 260]
    o += src_count * 260
    refs = b[o:o + tile_count * 4]
    o += tile_count * 4
    names = remap_names(names, src_count, esle)
    for i in range(src_count):
        if b".gtt" not in names[i * 260:(i + 1) * 260].lower():
            raise SystemExit("kaynak adi .gtt degil, bicim farkli")

    h = [struct.unpack_from("<f", grid, 8 * i)[0] for i in range(n * n)]  # [x*n+z]
    out = bytearray()
    nb = name.encode("ascii")
    out += struct.pack("<ii", 0, len(nb)) + nb + struct.pack("<i", n) + grid
    half = PATCH_TILE_SIZE * TILE_SIZE / 2
    for px in range(pats):
        for pz in range(pats):
            ys = [h[x * n + z]
                  for x in range(px * PATCH_TILE_SIZE, px * PATCH_TILE_SIZE + PATCH_TILE_SIZE + 1)
                  for z in range(pz * PATCH_TILE_SIZE, pz * PATCH_TILE_SIZE + PATCH_TILE_SIZE + 1)]
            lo, hi = min(ys), max(ys)
            out += struct.pack("<ff", (lo + hi) / 2, math.sqrt(half * half * 2 + ((hi - lo) / 2) ** 2))
    out += grass + grass_name
    out += struct.pack("<i", tile_count)
    if tile_count:
        out += struct.pack("<i", src_count) + names + refs
    out += struct.pack("<iii", 0, 0, 0)  # isik haritasi, nehir, golet
    return bytes(out), n, tile_count, src_count


if __name__ == "__main__":
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    name = sys.argv[2].replace("\\", "/").rsplit("/", 1)[-1].split(".")[0]
    esle = [a.split("=", 1) for a in sys.argv[3:] if "=" in a]
    data, n, tc, sc = convert(sys.argv[1], name, esle)
    open(sys.argv[2], "wb").write(data)
    print(f"{sys.argv[2]}: N={n}, karo={tc}, gtt={sc}, {len(data)} bayt")
