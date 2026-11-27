class_name KOPacket
extends RefCounted
## Knight Online paket çerçevesi (1299 sunucularında kullanılan yapı):
##   [0xAA 0x55] [uzunluk: uint16 LE] [payload ...] [0x55 0xAA]
## payload'ın ilk baytı opcode'dur.
## Şifreleme (oturum anahtarı) ileride ko_client.gd içine eklenecek.

const HEADER := PackedByteArray([0xAA, 0x55])
const TAIL := PackedByteArray([0x55, 0xAA])

var opcode: int = 0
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


## KO string: uint16 uzunluk + baytlar
func write_string(s: String) -> KOPacket:
	var bytes := s.to_utf8_buffer()
	data.put_u16(bytes.size())
	data.put_data(bytes)
	return self


func to_bytes() -> PackedByteArray:
	var payload := PackedByteArray([opcode])
	payload.append_array(data.data_array)
	var out := PackedByteArray()
	out.append_array(HEADER)
	var len_buf := StreamPeerBuffer.new()
	len_buf.big_endian = false
	len_buf.put_u16(payload.size())
	out.append_array(len_buf.data_array)
	out.append_array(payload)
	out.append_array(TAIL)
	return out


## Gelen ham bayt akışından tam paketleri ayıklar.
## Dönen sözlük: { "packets": Array[PackedByteArray] (payload'lar), "rest": PackedByteArray }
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
