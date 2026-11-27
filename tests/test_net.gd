extends SceneTree
## Ağ katmanı + yerel sunucu testi.
## Çalıştırma:  godot --headless -s res://tests/test_net.gd
## Not: Bu test istemci ile yerel sunucunun birbiriyle uyumunu doğrular. Gerçek bir
## 1299 sunucusuyla uyum için o sunucunun kaynağıyla karşılaştırma gerekir (README).

const DB_PATH := "user://test_local_db.json"

var _fails := 0
var _server: LocalServer
var _session: KOSession
var _steps: Array[Callable] = []
var _waiting := ""   # beklenen olay
var _last := {}      # son olay verisi
var _time := 0.0


func check(cond: bool, what: String) -> void:
	print("  %s %s" % ["OK  " if cond else "FAIL", what])
	if not cond:
		_fails += 1


func _initialize() -> void:
	print("== Birim testleri")
	_unit_tests()

	print("== Yerel sunucu + istemci")
	DirAccess.remove_absolute(ProjectSettings.globalize_path(DB_PATH))
	_server = LocalServer.new()
	_server.login_port = 0  # boş port
	_server.game_port = 0
	root.add_child(_server)
	check(_server.start(LocalDB.new(DB_PATH)) == OK, "yerel sunucu açıldı")
	check(_server.db.check_login("test", "1234") == Op.AUTH_SUCCESS, "varsayılan test hesabı var")
	check(FileAccess.get_file_as_string(DB_PATH).find("1234") == -1, "şifre düz metin saklanmıyor")

	_session = KOSession.new()
	_session.debug_log = false
	_session.login_port = _server.login_port
	_session.game_port = _server.game_port
	root.add_child(_session)
	_session.login_failed.connect(func(m: String) -> void: _event("login_failed", m))
	_session.game_failed.connect(func(m: String) -> void: _event("game_failed", m))
	_session.server_list_received.connect(func(s: Array) -> void: _event("servers", s))
	_session.game_logged_in.connect(func(n: int) -> void: _event("game_ok", n))

	_steps = [
		func() -> String:
			_session.login("127.0.0.1", "test", "yanlis")
			return "login_failed",
		func() -> String:
			check(_last["data"] == Op.auth_message(Op.AUTH_INVALID), "yanlış şifre reddedildi")
			_session.login("127.0.0.1", "test", "1234")
			return "servers",
		func() -> String:
			check(_last["data"].size() == 1 and _last["data"][0]["name"] == "Yerel|1", "sunucu listesi")
			_session.enter_server(0)
			return "game_ok",
		func() -> String:
			check(_last["data"] == 1, "oyun sunucusuna giriş (ırk = 1)")
			check(_server.db.get_account("test")["online"], "hesap online işaretlendi")
			# Aynı hesapla ikinci bir istemciden giriş denemesi
			var other := KOSession.new()
			other.login_port = _server.login_port
			other.debug_log = false
			root.add_child(other)
			other.login_failed.connect(func(m: String) -> void:
				other.queue_free()
				_event("login_failed", m))
			other.login("127.0.0.1", "test", "1234")
			return "login_failed",
		func() -> String:
			check(_last["data"] == Op.auth_message(Op.AUTH_IN_GAME), "zaten oyundaki hesap reddedildi")
			_session.logout()
			_session.login("127.0.0.1", "Yeniçeri", "şş12")
			return "servers",
		func() -> String:
			check(_server.db.has_account("Yeniçeri"), "yeni hesap otomatik oluşturuldu (Türkçe ad)")
			check(not _server.db.get_account("test")["online"], "çıkışta online bayrağı kalktı")
			return "",
	]
	_next.call_deferred()


func _event(kind: String, data: Variant) -> void:
	if kind != _waiting:
		check(false, "beklenmeyen olay %s (%s) — beklenen %s" % [kind, data, _waiting])
	_last = {"kind": kind, "data": data}
	_waiting = ""
	_next.call_deferred()


func _next() -> void:
	if _steps.is_empty():
		_finish()
		return
	_time = 0.0
	_waiting = _steps.pop_front().call()
	if _waiting == "":
		_finish()


func _finish() -> void:
	print("== %s" % ("TÜM TESTLER GEÇTİ" if _fails == 0 else "%d TEST BAŞARISIZ" % _fails))
	_session.logout()
	_server.stop()
	DirAccess.remove_absolute(ProjectSettings.globalize_path(DB_PATH))
	quit(1 if _fails else 0)


func _process(delta: float) -> bool:
	_time += delta
	if _waiting != "" and _time > 5.0:
		check(false, "zaman aşımı: %s bekleniyordu" % _waiting)
		_waiting = ""
		_finish()
	return false


func _unit_tests() -> void:
	var p := KOPacket.new(0x10).write_u8(7).write_string("Ağış")
	var split := KOPacket.split_stream(p.to_bytes() + PackedByteArray([0xAA]))
	check(split["packets"].size() == 1 and split["rest"].size() == 1, "paket çerçeveleme / bölme")
	var r := KOReader.new(split["packets"][0].slice(1))
	check(r.u8() == 7 and r.string16() == "Ağış" and not r.failed, "okuma + cp1254 string")
	check(KOText.encode("ĞİŞğış") == PackedByteArray([0xD0, 0xDD, 0xDE, 0xF0, 0xFD, 0xFE]), "cp1254 kodlama")
	r.u32()
	check(r.failed, "eksik veride failed bayrağı")

	var c := JvCryption.new()
	c.set_public_key(0x0123456789ABCDEF)
	var plain := "Knight Online 1299".to_ascii_buffer()
	var enc := c.crypt(plain)
	check(enc != plain and c.crypt(enc) == plain, "JvCryption simetrik")
	check(JvCryption.crc32("123456789".to_ascii_buffer()) == 0xCBF43926, "CRC32 standart test değeri")
