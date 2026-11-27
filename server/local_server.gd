class_name LocalServer
extends Node
## Yerel test sunucusu: Login + Game girişini LocalDB üzerinden karşılar.
## Amaç sadece istemciyi gerçek sunucu olmadan deneyebilmek.
## Şimdilik desteklenen: sürüm, LS_CRYPTION, login, sunucu listesi,
## WIZ_VERSION_CHECK (şifre açılır), WIZ_LOGIN.
##
## Ayrı çalıştırmak için:  godot --headless -s res://server/run_local_server.gd

signal log_message(text: String)

const SERVER_VERSION := 1299

var login_port := KOClient.LOGIN_PORT
var game_port := KOClient.GAME_PORT
## Hesap yoksa ilk girişte otomatik oluşturulsun mu (yerel deneme kolaylığı)
var auto_register := true
var db: LocalDB

var _login_srv := TCPServer.new()
var _game_srv := TCPServer.new()
var _conns: Array[Dictionary] = []


func start(database: LocalDB = null) -> Error:
	db = database if database != null else LocalDB.new()
	db.reset_online()
	var err := _login_srv.listen(login_port, "127.0.0.1")
	if err != OK:
		return err
	err = _game_srv.listen(game_port, "127.0.0.1")
	if err != OK:
		_login_srv.stop()
		return err
	login_port = _login_srv.get_local_port()
	game_port = _game_srv.get_local_port()
	_log("Yerel sunucu açık (login %d, game %d)" % [login_port, game_port])
	return OK


func stop() -> void:
	for c in _conns:
		_on_close(c)
		c["peer"].disconnect_from_host()
	_conns.clear()
	_login_srv.stop()
	_game_srv.stop()


func is_running() -> bool:
	return _login_srv.is_listening()


func _exit_tree() -> void:
	stop()


func _process(_delta: float) -> void:
	while _login_srv.is_connection_available():
		_conns.append(_new_conn(_login_srv.take_connection(), false))
	while _game_srv.is_connection_available():
		_conns.append(_new_conn(_game_srv.take_connection(), true))

	for c in _conns.duplicate():
		var peer: StreamPeerTCP = c["peer"]
		peer.poll()
		if peer.get_status() != StreamPeerTCP.STATUS_CONNECTED:
			_on_close(c)
			_conns.erase(c)
			continue
		var n := peer.get_available_bytes()
		if n <= 0:
			continue
		c["buf"].append_array(peer.get_data(n)[1])
		var split := KOPacket.split_stream(c["buf"])
		c["buf"] = split["rest"]
		for body: PackedByteArray in split["packets"]:
			body = _unwrap(c, body)
			if body.is_empty():
				continue
			var r := KOReader.new(body.slice(1))
			if c["game"]:
				_handle_game(c, body[0], r)
			else:
				_handle_login(c, body[0], r)


func _new_conn(peer: StreamPeerTCP, game: bool) -> Dictionary:
	peer.set_no_delay(true)
	return {"peer": peer, "game": game, "buf": PackedByteArray(),
			"crypto": JvCryption.new(), "recv_seq": 0, "account": ""}


func _on_close(c: Dictionary) -> void:
	if c["game"] and c["account"] != "":
		db.set_online(c["account"], false)
		_log("%s çıkış yaptı" % c["account"])
		c["account"] = ""


## Şifreli istemci paketini çözer: [u32 sıra][opcode+veri][u32 crc]
func _unwrap(c: Dictionary, body: PackedByteArray) -> PackedByteArray:
	var crypto: JvCryption = c["crypto"]
	if not crypto.enabled:
		return body
	var dec := crypto.crypt(body)
	if dec.size() < 9:
		return PackedByteArray()
	var seq := KOReader.new(dec).u32()
	var crc := KOReader.new(dec.slice(dec.size() - 4)).u32()
	if crc != JvCryption.crc32(dec.slice(0, dec.size() - 4)) or seq != c["recv_seq"] + 1:
		_log("Geçersiz şifreli paket (sıra/CRC), bağlantı kesiliyor")
		c["peer"].disconnect_from_host()
		return PackedByteArray()
	c["recv_seq"] = seq
	return dec.slice(4, dec.size() - 4)


func _send(c: Dictionary, p: KOPacket) -> void:
	var crypto: JvCryption = c["crypto"]
	var body := p.payload()
	if crypto.enabled:
		var b := StreamPeerBuffer.new()
		b.big_endian = false
		b.put_u16(JvCryption.SERVER_MAGIC)
		b.put_u16(0)
		b.put_u8(0)
		b.put_data(body)
		body = crypto.crypt(b.data_array)
	c["peer"].put_data(KOPacket.frame(body))


# ------------------------------------------------------------------ Login

func _handle_login(c: Dictionary, opcode: int, r: KOReader) -> void:
	match opcode:
		Op.LS_VERSION_REQ:
			_send(c, KOPacket.new(opcode).write_u16(SERVER_VERSION))
		Op.LS_CRYPTION:
			_send(c, KOPacket.new(opcode).write_u64(0))  # login şifresiz
		Op.LS_LOGIN_REQ:
			var acc := r.string16()
			var pw := r.string16()
			if auto_register and not db.has_account(acc) and acc != "" and pw != "":
				db.create_account(acc, pw, 1)
				_log("Yeni hesap oluşturuldu: %s" % acc)
			var code := db.check_login(acc, pw)
			if code == Op.AUTH_SUCCESS and db.get_account(acc).get("online", false):
				code = Op.AUTH_IN_GAME
			_log("Login %s -> %s" % [acc, Op.auth_message(code)])
			var p := KOPacket.new(opcode).write_u8(code)
			if code == Op.AUTH_SUCCESS:
				p.write_u16(int(db.get_account(acc).get("premium_hours", 0))).write_string(acc)
			_send(c, p)
		Op.LS_SERVERLIST:
			var list := db.servers()
			var p := KOPacket.new(opcode).write_u8(list.size())
			for s: Dictionary in list:
				p.write_string(s["ip"]).write_string(s["name"]).write_u16(_online_count())
			_send(c, p)


func _online_count() -> int:
	var n := 0
	for c in _conns:
		if c["game"] and c["account"] != "":
			n += 1
	return n


# ------------------------------------------------------------------ Game

func _handle_game(c: Dictionary, opcode: int, r: KOReader) -> void:
	match opcode:
		Op.WIZ_VERSION_CHECK:
			var key := Crypto.new().generate_random_bytes(8).decode_s64(0)
			_send(c, KOPacket.new(opcode).write_u8(0).write_u16(SERVER_VERSION).write_u64(key).write_u8(0))
			c["crypto"].set_public_key(key)  # bu cevaptan sonra şifreli
		Op.WIZ_LOGIN:
			var acc := r.string16()
			var pw := r.string16()
			var ok: bool = db.check_login(acc, pw) == Op.AUTH_SUCCESS \
					and not db.get_account(acc).get("online", false)
			if ok:
				c["account"] = acc
				db.set_online(acc, true)
				_log("%s oyun sunucusuna girdi" % acc)
			_send(c, KOPacket.new(opcode).write_u8(int(db.get_account(acc)["nation"]) if ok else 0xFF))
		_:
			_log("Henüz desteklenmeyen game opcode 0x%02X" % opcode)


func _log(text: String) -> void:
	print("[yerel sunucu] ", text)
	log_message.emit(text)
