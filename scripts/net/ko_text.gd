class_name KOText
extends RefCounted
## KO sunucuları metinleri UTF-8 değil, Windows kod sayfasıyla gönderir.
## Türk sunucuları için Windows-1254 (Ğ Ü Ş İ Ö Ç ğ ü ş ı ö ç).
## Godot'da bu kod sayfası olmadığı için dönüşümü burada yapıyoruz.

## 0x80-0xFF aralığında Latin-1'den farklı olan baytlar -> Unicode
const _SPECIAL := {
	0x80: 0x20AC, 0x82: 0x201A, 0x83: 0x0192, 0x84: 0x201E, 0x85: 0x2026,
	0x86: 0x2020, 0x87: 0x2021, 0x88: 0x02C6, 0x89: 0x2030, 0x8A: 0x0160,
	0x8B: 0x2039, 0x8C: 0x0152, 0x91: 0x2018, 0x92: 0x2019, 0x93: 0x201C,
	0x94: 0x201D, 0x95: 0x2022, 0x96: 0x2013, 0x97: 0x2014, 0x98: 0x02DC,
	0x99: 0x2122, 0x9A: 0x0161, 0x9B: 0x203A, 0x9C: 0x0153, 0x9F: 0x0178,
	0xD0: 0x011E, 0xDD: 0x0130, 0xDE: 0x015E,  # Ğ İ Ş
	0xF0: 0x011F, 0xFD: 0x0131, 0xFE: 0x015F,  # ğ ı ş
}

static var _reverse := {}


static func decode(bytes: PackedByteArray) -> String:
	var s := ""
	for b in bytes:
		if b == 0:
			break  # C tarzı sonlandırıcı
		if b < 0x80:
			s += char(b)
		elif _SPECIAL.has(b):
			s += char(_SPECIAL[b])
		elif b >= 0xA0:
			s += char(b)  # Latin-1 ile aynı
		else:
			s += "?"
	return s


static func encode(s: String) -> PackedByteArray:
	if _reverse.is_empty():
		for k: int in _SPECIAL:
			_reverse[_SPECIAL[k]] = k
	var out := PackedByteArray()
	for i in s.length():
		var c := s.unicode_at(i)
		if c < 0x80:
			out.append(c)
		elif _reverse.has(c):
			out.append(_reverse[c])
		elif c >= 0xA0 and c <= 0xFF and not _SPECIAL.has(c):
			out.append(c)
		else:
			out.append(0x3F)  # '?'
	return out
