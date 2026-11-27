class_name KOClient
extends Node
## Login ve Game sunucusuna TCP bağlantısı.
## 1299 sunucularında varsayılan portlar: Login 15100, Game 15001.
## Kullanım:
##   var c := KOClient.new(); add_child(c)
##   c.packet_received.connect(_on_packet)
##   c.connect_to("127.0.0.1", KOClient.LOGIN_PORT)

signal connected
signal disconnected
signal packet_received(opcode: int, payload: PackedByteArray)

const LOGIN_PORT := 15100
const GAME_PORT := 15001

var _peer := StreamPeerTCP.new()
var _buffer := PackedByteArray()
var _was_connected := false


func connect_to(host: String, port: int) -> Error:
	_buffer.clear()
	return _peer.connect_to_host(host, port)


func send(packet: KOPacket) -> void:
	if _peer.get_status() == StreamPeerTCP.STATUS_CONNECTED:
		_peer.put_data(packet.to_bytes())


func close() -> void:
	_peer.disconnect_from_host()


func _process(_delta: float) -> void:
	_peer.poll()
	var status := _peer.get_status()

	if status == StreamPeerTCP.STATUS_CONNECTED:
		if not _was_connected:
			_was_connected = true
			connected.emit()
		var available := _peer.get_available_bytes()
		if available > 0:
			var res := _peer.get_data(available)
			if res[0] == OK:
				_buffer.append_array(res[1])
				var split := KOPacket.split_stream(_buffer)
				_buffer = split["rest"]
				for p: PackedByteArray in split["packets"]:
					if p.size() > 0:
						packet_received.emit(p[0], p.slice(1))
	elif _was_connected:
		_was_connected = false
		disconnected.emit()
