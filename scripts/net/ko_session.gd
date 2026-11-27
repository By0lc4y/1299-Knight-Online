class_name KOSession
extends Node
## Login -> sunucu listesi -> Game sunucusu girişi akışını yönetir.
## Autoload olarak "Net" adıyla yüklenir; sahne değişse de bağlantı yaşar.
##
## Akış:
##   Login: LS_VERSION_REQ -> LS_CRYPTION -> LS_LOGIN_REQ -> LS_SERVERLIST
##   Game : WIZ_VERSION_CHECK (public key gelir, şifre açılır) -> WIZ_LOGIN

signal status_changed(text: String)
signal login_failed(message: String)
signal server_list_received(servers: Array)
signal game_logged_in(nation: int)
signal game_failed(message: String)
## Sonraki adımlar (karakter seçimi vb.) için: bu sınıfın işlemediği game paketleri
signal game_packet(opcode: int, reader: KOReader)

const CLIENT_VERSION := 1299

## Sunucu listesi formatı sürüme göre değişir. 1298/1299 için ikisi de false.
## Liste yanlış görünürse (isimler bozuksa) debug_log ile paketi inceleyip ayarla.
const SERVERLIST_HAS_ECHO := false   # cevap başında uint16 echo var mı
const SERVERLIST_HAS_LAN_IP := false # her sunucuda ip'den sonra ikinci (LAN) ip var mı

var login_port := KOClient.LOGIN_PORT
var game_port := KOClient.GAME_PORT
var debug_log := OS.is_debug_build()

var account := ""
var server_version := 0
var premium_hours := 0
var servers: Array[Dictionary] = []  # {ip, name, users}
var current_server: Dictionary = {}
var nation := -1

var _password := ""
var _login: KOClient
var _game: KOClient


func _ready() -> void:
	_login = _make_client("login", _on_login_packet)
	_login.connected.connect(_on_login_connected)
	_login.connect_failed.connect(func() -> void:
		login_failed.emit("Login sunucusuna bağlanılamadı"))
	_login.disconnected.connect(func() -> void:
		login_failed.emit("Login sunucusu bağlantıyı kapattı"))

	_game = _make_client("game", _on_game_packet)
	_game.connected.connect(_on_game_connected)
	_game.connect_failed.connect(func() -> void:
		game_failed.emit("Oyun sunucusuna bağlanılamadı"))
	_game.disconnected.connect(func() -> void:
		game_failed.emit("Oyun sunucusu bağlantıyı kapattı"))


func _make_client(label: String, handler: Callable) -> KOClient:
	var c := KOClient.new()
	c.name = label.capitalize() + "Client"
	c.label = label
	c.debug_log = debug_log
	c.packet_received.connect(handler)
	add_child(c)
	return c


## Game sunucusuna paket göndermek için (sonraki adımlar)
func send_game(packet: KOPacket) -> void:
	_game.send(packet)


func logout() -> void:
	_login.close()
	_game.close()
	_password = ""
	nation = -1


# ---------------------------------------------------------------- Login

func login(host: String, acc: String, password: String) -> void:
	_game.close()
	account = acc
	_password = password
	servers.clear()
	status_changed.emit("Login sunucusuna bağlanılıyor...")
	if _login.connect_to(host, login_port) != OK:
		login_failed.emit("Geçersiz sunucu adresi")


func _on_login_connected() -> void:
	status_changed.emit("Sürüm kontrol ediliyor...")
	_login.send(KOPacket.new(Op.LS_VERSION_REQ).write_u16(CLIENT_VERSION))


func _on_login_packet(opcode: int, r: KOReader) -> void:
	match opcode:
		Op.LS_VERSION_REQ:
			server_version = r.u16()
			if server_version > CLIENT_VERSION:
				push_warning("Sunucu sürümü (%d) istemciden yeni (%d)" % [server_version, CLIENT_VERSION])
			_login.send(KOPacket.new(Op.LS_CRYPTION))

		Op.LS_CRYPTION:
			var key := r.u64()
			if key != 0:
				_login.enable_crypto(key)
			status_changed.emit("Giriş yapılıyor...")
			_login.send(KOPacket.new(Op.LS_LOGIN_REQ).mark_sensitive()
					.write_string(account).write_string(_password))

		Op.LS_LOGIN_REQ:
			var code := r.u8()
			if code != Op.AUTH_SUCCESS:
				_login.close()
				_password = ""
				login_failed.emit(Op.auth_message(code))
				return
			if r.remaining() >= 2:
				premium_hours = r.i16()
			status_changed.emit("Sunucu listesi alınıyor...")
			_login.send(KOPacket.new(Op.LS_SERVERLIST).write_u16(1))

		Op.LS_SERVERLIST:
			_parse_server_list(r)

		Op.LS_NEWS:
			pass  # Duyurular: ileride arayüzde gösterilecek

		_:
			if debug_log:
				print("[login] bilinmeyen opcode 0x%02X" % opcode)


func _parse_server_list(r: KOReader) -> void:
	if SERVERLIST_HAS_ECHO:
		r.u16()
	var count := r.u8()
	servers.clear()
	for i in count:
		var s := {}
		s["ip"] = r.string16()
		if SERVERLIST_HAS_LAN_IP:
			s["lan_ip"] = r.string16()
		s["name"] = r.string16()
		s["users"] = r.i16()
		if r.failed:
			break
		servers.append(s)
	if r.failed:
		push_warning("Sunucu listesi beklenen formatta değil; SERVERLIST_* ayarlarını kontrol et")
	status_changed.emit("%d sunucu bulundu" % servers.size())
	server_list_received.emit(servers)


# ---------------------------------------------------------------- Game

func enter_server(index: int) -> void:
	if index < 0 or index >= servers.size():
		return
	current_server = servers[index]
	_login.close()  # 1299'da login bağlantısı sunucu seçilince kapanır
	status_changed.emit("%s sunucusuna bağlanılıyor..." % current_server["name"])
	if _game.connect_to(current_server["ip"], game_port) != OK:
		game_failed.emit("Geçersiz oyun sunucusu adresi")


func _on_game_connected() -> void:
	_game.send(KOPacket.new(Op.WIZ_VERSION_CHECK))


func _on_game_packet(opcode: int, r: KOReader) -> void:
	match opcode:
		Op.WIZ_VERSION_CHECK:
			var result := r.u8()
			var version := r.u16()
			var key := r.u64()
			if result != 0 or r.failed:
				game_failed.emit("Sürüm kontrolü reddedildi (sunucu sürümü %d)" % version)
				return
			_game.enable_crypto(key)
			status_changed.emit("Oyun sunucusuna giriş yapılıyor...")
			_game.send(KOPacket.new(Op.WIZ_LOGIN).mark_sensitive()
					.write_string(account).write_string(_password))

		Op.WIZ_LOGIN:
			var n := r.u8()
			_password = ""
			if n == 0xFF or r.failed:
				game_failed.emit("Oyun sunucusu girişi reddetti")
				return
			nation = n
			status_changed.emit("Giriş tamam")
			game_logged_in.emit(nation)

		_:
			game_packet.emit(opcode, r)
