class_name KOPacket
extends RefCounted
## Giden KO paketi. Çerçeve (1299 sunucularında kullanılan yapı):
##   [0xAA 0x55] [uzunluk: uint16 LE] [gövde ...] [0x55 0xAA]
## Şifre kapalıyken gövde = opcode + veri. Şifre açıkken gövde KOClient'ta
## şifrelenir (bkz. jv_cryption.gd).


var opcode: int = 0
## true ise içerik (şifre vb.) debug loguna yazılmaz
var sensitive := false
var data := StreamPeerBuffer.new()


func _init(op: int = 0) -> void:
	opcode = op
	data.big_endian = false


func write_u8(v: int) -> KOPacket:
	data.put_u8(v)
	return self


func write_u16(v: int) -> KOPacket:
	data.put_u16(v)
	return self


func write_u32(v: int) -> KOPacket:
	data.put_u32(v)
	return self


func write_u64(v: int) -> KOPacket:
	data.put_64(v)
	return self


func write_bytes(b: PackedByteArray) -> KOPacket:
	data.put_data(b)
	return self


func mark_sensitive() -> KOPacket:
	sensitive = true
	return self


## KO string: uint16 uzunluk + Windows-1254 baytlar
func write_string(s: String) -> KOPacket:
	var bytes := KOText.encode(s)
	data.put_u16(bytes.size())
	data.put_data(bytes)
	return self


## KO string: uint8 uzunluk
func write_string8(s: String) -> KOPacket:
	var bytes := KOText.encode(s)
	data.put_u8(bytes.size())
	data.put_data(bytes)
	return self


## opcode + veri (şifrelenmemiş gövde)
func payload() -> PackedByteArray:
	var p := PackedByteArray([opcode])
	p.append_array(data.data_array)
	return p


## Şifresiz, çerçevelenmiş paket
func to_bytes() -> PackedByteArray:
	return frame(payload())


static func frame(body: PackedByteArray) -> PackedByteArray:
	var out := PackedByteArray()
	out.append(0xAA)
	out.append(0x55)
	out.append(body.size() & 0xFF)
	out.append((body.size() >> 8) & 0xFF)
	out.append_array(body)
	out.append(0x55)
	out.append(0xAA)
	return out


## Gelen ham bayt akışından tam paketleri ayıklar.
## Dönen sözlük: { "packets": Array[PackedByteArray] (gövdeler), "rest": PackedByteArray }
static func split_stream(buffer: PackedByteArray) -> Dictionary:
	var packets: Array[PackedByteArray] = []
	var i := 0
	while buffer.size() - i >= 6:
		if buffer[i] != 0xAA or buffer[i + 1] != 0x55:
			i += 1  # senkron kaybı: başlığı ara
			continue
		var length := buffer[i + 2] | (buffer[i + 3] << 8)
		var total := 4 + length + 2
		if buffer.size() - i < total:
			break  # paket henüz tamamlanmadı
		if buffer[i + 4 + length] == 0x55 and buffer[i + 5 + length] == 0xAA:
			packets.append(buffer.slice(i + 4, i + 4 + length))
			i += total
		else:
			i += 1
	return {"packets": packets, "rest": buffer.slice(i)}
