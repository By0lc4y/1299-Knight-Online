class_name KOReader
extends RefCounted
## Gelen paket verisini (opcode hariç) sırayla okur. Little-endian.
## Veri yetmezse 0 / "" döner ve `failed` true olur; çağıran taraf kontrol edebilir.

var failed := false
var _buf := StreamPeerBuffer.new()


func _init(bytes: PackedByteArray) -> void:
	_buf.big_endian = false
	_buf.data_array = bytes
	_buf.seek(0)


func remaining() -> int:
	return _buf.get_size() - _buf.get_position()


func _need(n: int) -> bool:
	if remaining() < n:
		failed = true
		return false
	return true


func u8() -> int:
	return _buf.get_u8() if _need(1) else 0


func u16() -> int:
	return _buf.get_u16() if _need(2) else 0


func i16() -> int:
	return _buf.get_16() if _need(2) else 0


func u32() -> int:
	return _buf.get_u32() if _need(4) else 0


func i32() -> int:
	return _buf.get_32() if _need(4) else 0


func u64() -> int:
	return _buf.get_64() if _need(8) else 0


func bytes(n: int) -> PackedByteArray:
	if n <= 0 or not _need(n):
		return PackedByteArray()
	return _buf.get_data(n)[1]


## uint16 uzunluklu KO string
func string16() -> String:
	return KOText.decode(bytes(u16()))


## uint8 uzunluklu KO string (bazı oyun paketlerinde kullanılır)
func string8() -> String:
	return KOText.decode(bytes(u8()))


static func hex(data: PackedByteArray) -> String:
	var parts := PackedStringArray()
	for b in data:
		parts.append("%02X" % b)
	return " ".join(parts)
