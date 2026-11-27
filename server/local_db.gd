class_name LocalDB
extends RefCounted
## Yerel test veritabanı (JSON dosyası). Sadece yerel deneme içindir.
## Konum: user://local_db.json
##   Windows: %APPDATA%\Godot\app_userdata\1299 Knight Online\local_db.json
## İlk çalıştırmada "test" / "1234" hesabı otomatik oluşturulur.
## Şifreler düz değil, tuzlu SHA-256 olarak saklanır.

const DEFAULT_PATH := "user://local_db.json"

var path := DEFAULT_PATH
var data := {}


func _init(db_path: String = DEFAULT_PATH) -> void:
	path = db_path
	load_or_create()


func load_or_create() -> void:
	if FileAccess.file_exists(path):
		var parsed = JSON.parse_string(FileAccess.get_file_as_string(path))
		if parsed is Dictionary:
			data = parsed
			return
		push_warning("Veritabanı okunamadı, yeniden oluşturuluyor: " + path)
	data = {
		"version": 1,
		"servers": [{"name": "Yerel|1", "ip": "127.0.0.1"}],
		"accounts": {},
	}
	create_account("test", "1234", 1)
	save()


func save() -> void:
	var f := FileAccess.open(path, FileAccess.WRITE)
	if f == null:
		push_error("Veritabanı yazılamadı: " + path)
		return
	f.store_string(JSON.stringify(data, "\t"))


func has_account(account: String) -> bool:
	return data["accounts"].has(account.to_lower())


func get_account(account: String) -> Dictionary:
	return data["accounts"].get(account.to_lower(), {})


## nation: 0 = seçilmedi, 1 = Karus, 2 = El Morad
func create_account(account: String, password: String, nation := 0) -> bool:
	var key := account.to_lower()
	if key == "" or data["accounts"].has(key):
		return false
	var salt := _random_hex(8)
	data["accounts"][key] = {
		"account": account,
		"salt": salt,
		"password_hash": _hash(salt, password),
		"nation": nation,
		"premium_hours": 0,
		"banned": false,
		"online": false,
		"created": Time.get_datetime_string_from_system(),
	}
	save()
	return true


## Op.AUTH_* kodu döner
func check_login(account: String, password: String) -> int:
	var acc := get_account(account)
	if acc.is_empty():
		return Op.AUTH_NOT_FOUND
	if acc["password_hash"] != _hash(acc["salt"], password):
		return Op.AUTH_INVALID
	if acc.get("banned", false):
		return Op.AUTH_BANNED
	return Op.AUTH_SUCCESS


func set_online(account: String, online: bool) -> void:
	var acc := get_account(account)
	if not acc.is_empty():
		acc["online"] = online
		save()


static func _hash(salt: String, password: String) -> String:
	return (salt + password).sha256_text()


static func _random_hex(n: int) -> String:
	var c := Crypto.new()
	return c.generate_random_bytes(n).hex_encode()
