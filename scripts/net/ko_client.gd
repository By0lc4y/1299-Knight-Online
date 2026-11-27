class_name KOClient
extends Node
## Login veya Game sunucusuna tek bir TCP bağlantısı.
## 1299 sunucularında varsayılan portlar: Login 15100, Game 15001.
## Kullanım:
##   var c := KOClient.new(); add_child(c)
##   c.packet_received.connect(_on_packet)
##   c.connect_to("127.0.0.1", KOClient.LOGIN_PORT)

signal connected
signal connect_failed
signal disconnected
signal packet_received(opcode: int, reader: KOReader)

const LOGIN_PORT := 15100
const GAME_PORT := 15001
const CONNECT_TIMEOUT := 8.0

## true ise gelen/giden paketler hex olarak konsola yazılır (sunucu ile format doğrulamak için)
var debug_log := false
var label := "net"
var crypto := JvCryption.new()

var _peer := StreamPeerTCP.new()
var _buffer := PackedByteArray()
var _connecting := false
var _was_connected := false
var _connect_time := 0.0
var _send_seq := 0


func connect_to(host: String, port: int) -> Error:
	close()
	_buffer.clear()
	crypto.disable()
	_send_seq = 0
	var err := _peer.connect_to_host(host, port)
	_connecting = err == OK
	_connect_time = 0.0
	return err


## Sunucudan gelen public key ile oturum şifrelemesini açar.
func enable_crypto(public_key: int) -> void:
	crypto.set_public_key(public_key)
	_send_seq = 0


func is_open() -> bool:
	return _peer.get_status() == StreamPeerTCP.STATUS_CONNECTED


func send(packet: KOPacket) -> void:
	if not is_open():
		return
	var body := packet.payload()
	if debug_log:
		var shown := "<gizli>" if packet.sensitive else KOReader.hex(body.slice(1))
		print("[%s] >> %02X  %s" % [label, packet.opcode, shown])
	if crypto.enabled:
		_send_seq += 1
		var b := StreamPeerBuffer.new()
		b.big_endian = false
		b.put_u32(_send_seq)
		b.put_data(body)
		b.put_u32(JvCryption.crc32(b.data_array))
		body = crypto.crypt(b.data_array)
	_peer.put_data(KOPacket.frame(body))


## Sessizce kapatır (disconnected sinyali gönderilmez).
func close() -> void:
	_connecting = false
	_was_connected = false
	_peer.disconnect_from_host()


func _process(delta: float) -> void:
	_peer.poll()
	var status := _peer.get_status()

	if _connecting:
		_connect_time += delta
		if status == StreamPeerTCP.STATUS_CONNECTED:
			_connecting = false
			_was_connected = true
			_peer.set_no_delay(true)
			connected.emit()
		elif status == StreamPeerTCP.STATUS_ERROR or status == StreamPeerTCP.STATUS_NONE \
				or _connect_time > CONNECT_TIMEOUT:
			close()
			connect_failed.emit()
		return

	if status == StreamPeerTCP.STATUS_CONNECTED:
		var available := _peer.get_available_bytes()
		if available > 0:
			var res := _peer.get_data(available)
			if res[0] == OK:
				_buffer.append_array(res[1])
				var split := KOPacket.split_stream(_buffer)
				_buffer = split["rest"]
				for p: PackedByteArray in split["packets"]:
					_handle_body(p)
	elif _was_connected:
		_was_connected = false
		disconnected.emit()


func _handle_body(body: PackedByteArray) -> void:
	if crypto.enabled:
		var dec := crypto.crypt(body)
		if dec.size() >= 6 and dec[0] == (JvCryption.SERVER_MAGIC & 0xFF) \
				and dec[1] == (JvCryption.SERVER_MAGIC >> 8):
			body = dec.slice(5)
		elif debug_log:
			print("[%s] şifre çözülemedi, düz paket varsayılıyor: %s" % [label, KOReader.hex(body)])
	if body.is_empty():
		return
	if debug_log:
		print("[%s] << %02X  %s" % [label, body[0], KOReader.hex(body.slice(1))])
	packet_received.emit(body[0], KOReader.new(body.slice(1)))
