class_name LocalDB
extends RefCounted
## Yerel sunucunun hesap işlemleri. Veriler GameDB tablolarında tutulur
## (server/db/game_db.gd). İlk açılışta "test" / "1234" hesabı oluşturulur.
## Eski sürümün user://local_db.json dosyası varsa hesaplar otomatik taşınır.

const LEGACY_PATH := "user://local_db.json"

var db: GameDB


func _init(db_dir: String = GameDB.DEFAULT_DIR, seed_dir: String = GameDB.SEED_DIR) -> void:
	db = GameDB.new(db_dir, seed_dir)
	if db_dir == GameDB.DEFAULT_DIR:
		_migrate_legacy()
	if db.count("accounts") == 0:
		create_account("test", "1234", 1)
	if db.count("servers") == 0:
		db.put("servers", {"id": 1, "name": "Yerel|1", "ip": "127.0.0.1"})


func has_account(account: String) -> bool:
	return db.has_row("accounts", account)


func get_account(account: String) -> Dictionary:
	return db.get_row("accounts", account)


## nation: 0 = seçilmedi, 1 = Ulus 1, 2 = Ulus 2
func create_account(account: String, password: String, nation := 0) -> bool:
	if account.strip_edges() == "" or has_account(account):
		return false
	var row := db.new_row("accounts")
	row["account"] = account.strip_edges()
	row["nation"] = nation
	if db.put("accounts", row) != "":
		return false
	return db.set_password(account, password) == ""


## Op.AUTH_* kodu döner
func check_login(account: String, password: String) -> int:
	var acc := get_account(account)
	if acc.is_empty():
		return Op.AUTH_NOT_FOUND
	if not db.check_password(account, password):
		return Op.AUTH_INVALID
	if acc["banned"]:
		return Op.AUTH_BANNED
	return Op.AUTH_SUCCESS


func set_online(account: String, online: bool) -> void:
	var acc := get_account(account)
	if not acc.is_empty() and acc["online"] != online:
		var row := acc.duplicate()
		row["online"] = online
		db.put("accounts", row, account)


## Sunucu kapanırken / açılırken takılı kalmış online bayraklarını temizler
func reset_online() -> void:
	for acc in db.rows("accounts"):
		if acc["online"]:
			set_online(acc["account"], false)


func servers() -> Array[Dictionary]:
	return db.rows("servers")


func _migrate_legacy() -> void:
	if not FileAccess.file_exists(LEGACY_PATH):
		return
	var d = JSON.parse_string(FileAccess.get_file_as_string(LEGACY_PATH))
	if d is Dictionary and d.get("accounts") is Dictionary:
		for k: String in d["accounts"]:
			var a: Dictionary = d["accounts"][k]
			if has_account(a.get("account", k)):
				continue
			var row := db.new_row("accounts")
			for field in ["account", "nation", "premium_hours", "banned", "created", "salt", "password_hash"]:
				if a.has(field):
					row[field] = a[field]
			db.put("accounts", row)
	DirAccess.rename_absolute(ProjectSettings.globalize_path(LEGACY_PATH),
			ProjectSettings.globalize_path(LEGACY_PATH + ".tasindi"))
