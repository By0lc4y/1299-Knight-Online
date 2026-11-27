class_name JvCryption
extends RefCounted
## KO oturum şifrelemesi (JvCryption). XOR tabanlıdır: şifreleme ve çözme aynı işlemdir.
## Sunucu, WIZ_VERSION_CHECK cevabında 64 bit "public key" gönderir; istemci bunu
## sabit private key ile XOR'layıp 8 baytlık oturum anahtarını üretir.
##
## Paket gövdeleri (şifre açıkken):
##   İstemci -> Sunucu: crypt( [u32 sıra no (1'den başlar)] [opcode + veri] [u32 CRC32] )
##   Sunucu -> İstemci: crypt( [u16 0x1EFC] [u16 sıra] [u8 0] [opcode + veri] )
##
## NOT: Sabitler ve CRC32 varyantı açık kaynak 1298/1299 sunucu kaynağına göre yazıldı.
## Kullandığın sunucunun kaynağıyla karşılaştırıp doğrulanmalı (bkz. README).

const PRIVATE_KEY := 0x1207500120128966
const SERVER_MAGIC := 0x1EFC

var enabled := false
var _tkey := PackedByteArray()


func set_public_key(public_key: int) -> void:
	var buf := StreamPeerBuffer.new()
	buf.big_endian = false
	buf.put_64(public_key ^ PRIVATE_KEY)
	_tkey = buf.data_array
	enabled = true


func disable() -> void:
	enabled = false
	_tkey = PackedByteArray()


## JvEncryptionFast / JvDecryptionFast (ikisi aynı)
func crypt(data: PackedByteArray) -> PackedByteArray:
	var out := data.duplicate()
	var n := out.size()
	var lkey := (n * 157) & 0xFF
	var rkey := 2157
	for i in n:
		var rsk := (rkey >> 8) & 0xFF
		out[i] = out[i] ^ rsk ^ _tkey[i % 8] ^ lkey
		rkey = (rkey * 2171) & 0xFFFFFFFF  # C++'taki 32 bit int taşmasını taklit eder
	return out


# --- CRC32 (IEEE, başlangıç 0xFFFFFFFF, son XOR'lu = standart CRC-32) ---

static var _crc_table := PackedInt64Array()


static func crc32(data: PackedByteArray) -> int:
	if _crc_table.is_empty():
		_crc_table.resize(256)
		for n in 256:
			var c := n
			for _k in 8:
				c = (0xEDB88320 ^ (c >> 1)) if (c & 1) else (c >> 1)
			_crc_table[n] = c
	var crc := 0xFFFFFFFF
	for b in data:
		crc = _crc_table[(crc ^ b) & 0xFF] ^ (crc >> 8)
	return crc ^ 0xFFFFFFFF
