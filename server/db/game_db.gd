class_name GameDB
extends RefCounted
## Tablo tabanlı yerel veritabanı. Her tablo ayrı bir JSON dosyasıdır:
##   <klasör>/<tablo>.json  ->  { "next_id": 5, "rows": [ {...}, {...} ] }
## Şema: server/db/db_schema.gd
## İlk açılışta içerik tabloları res://data/seed/ klasöründen kopyalanır.
## Varsayılan klasör: user://db
##   Windows: %APPDATA%\Godot\app_userdata\1299 Knight Online\db

signal changed(table: String)

const DEFAULT_DIR := "user://db"
const SEED_DIR := "res://data/seed"

var dir := DEFAULT_DIR
var seed_dir := SEED_DIR
## tablo -> { "next_id": int, "rows": { anahtar(String): Dictionary } }
var _tables := {}


func _init(db_dir: String = DEFAULT_DIR, seed: String = SEED_DIR) -> void:
	dir = db_dir
	seed_dir = seed
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(dir))
	for t: String in DBSchema.TABLES:
		_load_table(t)


func absolute_dir() -> String:
	return ProjectSettings.globalize_path(dir)


# ------------------------------------------------------------------ Okuma

func table_names() -> Array:
	return DBSchema.TABLES.keys()


func rows(table: String) -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	var t: Dictionary = _tables.get(table, {})
	for k: String in t.get("rows", {}):
		out.append(t["rows"][k])
	var key: String = DBSchema.table(table)["key"]
	out.sort_custom(func(a: Dictionary, b: Dictionary) -> bool:
		return str(a[key]).naturalnocasecmp_to(str(b[key])) < 0)
	return out


func count(table: String) -> int:
	return _tables.get(table, {}).get("rows", {}).size()


func get_row(table: String, key: Variant) -> Dictionary:
	if key == null:
		return {}
	return _tables.get(table, {}).get("rows", {}).get(_key_str(table, key), {})


func has_row(table: String, key: Variant) -> bool:
	return not get_row(table, key).is_empty()


func find(table: String, field: String, value: Variant) -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	for r in rows(table):
		if r.get(field) == value:
			out.append(r)
	return out


## Kaydın ekranda görünen adı: "#3 Eğitim Kılıcı"
func label(table: String, row: Dictionary) -> String:
	var t := DBSchema.table(table)
	var key: String = t["key"]
	var lbl: String = t["label"]
	if key == lbl:
		return str(row.get(key, ""))
	return "#%s  %s" % [row.get(key, "?"), row.get(lbl, "")]


# ------------------------------------------------------------------ Yazma

## Şema varsayılanlarıyla yeni (kaydedilmemiş) bir kayıt
func new_row(table: String) -> Dictionary:
	var row := {}
	for f: Dictionary in DBSchema.table(table)["fields"]:
		row[f["name"]] = DBSchema.default_value(f)
	if DBSchema.table(table)["key"] == "id":
		row["id"] = int(_tables[table]["next_id"])
	if row.has("created"):
		row["created"] = Time.get_datetime_string_from_system()
	return row


## Kaydı ekler ya da günceller. Hata varsa açıklamasını döner, yoksa "".
## original_key: kaydın anahtarı değiştirildiyse eski anahtar (yeniden adlandırma)
func put(table: String, row: Dictionary, original_key: Variant = null) -> String:
	var t := DBSchema.table(table)
	if t.is_empty():
		return "Bilinmeyen tablo: " + table
	var clean := {}
	for f: Dictionary in t["fields"]:
		var name: String = f["name"]
		var res := _coerce(f, row.get(name, DBSchema.default_value(f)))
		if res.has("error"):
			return "%s: %s" % [name, res["error"]]
		clean[name] = res["value"]

	var key_field: String = t["key"]
	if key_field == "id" and int(clean["id"]) <= 0:
		clean["id"] = int(_tables[table]["next_id"])
	var key := _key_str(table, clean[key_field])
	if key == "":
		return "%s boş olamaz" % key_field
	var old_key := key if original_key == null else _key_str(table, original_key)
	var data: Dictionary = _tables[table]["rows"]
	if key != old_key and data.has(key):
		return "Bu anahtar zaten var: %s" % clean[key_field]

	for f: Dictionary in t["fields"]:
		var name: String = f["name"]
		var v = clean[name]
		if f.get("required", false) and (v == null or str(v).strip_edges() == ""):
			return "%s zorunlu" % name
		if f.get("unique", false):
			for other: String in data:
				if other != old_key and str(data[other].get(name, "")).to_lower() == str(v).to_lower():
					return "%s benzersiz olmalı, '%s' zaten kullanılıyor" % [name, v]
		if f["type"] == "ref" and v != null and not has_row(f["table"], v):
			return "%s: %s tablosunda '%s' yok" % [name, f["table"], v]

	if key != old_key:
		data.erase(old_key)
	data[key] = clean
	if key_field == "id":
		_tables[table]["next_id"] = maxi(int(_tables[table]["next_id"]), int(clean["id"]) + 1)
	save(table)
	changed.emit(table)
	return ""


func delete(table: String, key: Variant) -> String:
	var k := _key_str(table, key)
	if not _tables[table]["rows"].has(k):
		return "Kayıt yok"
	# Başka tablolar bu kayda bağlıysa silme
	for other: String in DBSchema.TABLES:
		for f: Dictionary in DBSchema.table(other)["fields"]:
			if f["type"] == "ref" and f["table"] == table:
				for r in rows(other):
					if r.get(f["name"]) != null and _key_str(table, r[f["name"]]) == k:
						return "Silinemez: %s tablosunda '%s' buna bağlı" % [other, label(other, r)]
	_tables[table]["rows"].erase(k)
	save(table)
	changed.emit(table)
	return ""


func save(table: String) -> void:
	var f := FileAccess.open(_path(table), FileAccess.WRITE)
	if f == null:
		push_error("Yazılamadı: " + _path(table))
		return
	f.store_string(_serialize(table))


## Hesap şifresi: düz metin saklanmaz, tuz + SHA-256
func set_password(account: String, password: String) -> String:
	var row := get_row("accounts", account)
	if row.is_empty():
		return "Hesap yok"
	row = row.duplicate()
	row["salt"] = Crypto.new().generate_random_bytes(8).hex_encode()
	row["password_hash"] = (row["salt"] + password).sha256_text()
	return put("accounts", row, account)


func check_password(account: String, password: String) -> bool:
	var row := get_row("accounts", account)
	return not row.is_empty() and row["password_hash"] != "" \
			and row["password_hash"] == (str(row["salt"]) + password).sha256_text()


# ------------------------------------------------------------------ İçe / dışa aktarma

## Tabloyu JSON olarak yazar (data/seed formatı)
func export_json(table: String, path: String) -> String:
	var f := FileAccess.open(path, FileAccess.WRITE)
	if f == null:
		return "Dosya açılamadı: " + path
	f.store_string(_serialize(table))
	return ""


## CSV (Excel uyumlu: UTF-8 BOM, ';' ayraç). enum alanları metin olarak yazılır.
func export_csv(table: String, path: String) -> String:
	var f := FileAccess.open(path, FileAccess.WRITE)
	if f == null:
		return "Dosya açılamadı: " + path
	f.store_buffer(PackedByteArray([0xEF, 0xBB, 0xBF]))
	var fields := _visible_fields(table)
	var header := PackedStringArray()
	for fd: Dictionary in fields:
		header.append(fd["name"])
	f.store_csv_line(header, ";")
	for r in rows(table):
		var line := PackedStringArray()
		for fd: Dictionary in fields:
			var v = r.get(fd["name"])
			if fd["type"] == "enum":
				v = fd["options"][clampi(int(v), 0, fd["options"].size() - 1)]
			line.append("" if v == null else str(v))
		f.store_csv_line(line, ";")
	return ""


## CSV ya da JSON içe aktarır. Aynı anahtarlı kayıtlar güncellenir.
## Dönen: { "added": n, "updated": n, "errors": [..] }
func import_file(table: String, path: String) -> Dictionary:
	var result := {"added": 0, "updated": 0, "errors": []}
	var incoming: Array = []
	if path.get_extension().to_lower() == "json":
		var d = JSON.parse_string(FileAccess.get_file_as_string(path))
		if d is Dictionary and d.has("rows"):
			incoming = d["rows"]
		elif d is Array:
			incoming = d
		else:
			result["errors"].append("JSON okunamadı")
			return result
	else:
		incoming = _read_csv(table, path, result["errors"])

	var key_field: String = DBSchema.table(table)["key"]
	for i in incoming.size():
		var src: Dictionary = incoming[i]
		var exists := src.has(key_field) and str(src[key_field]) != "" and has_row(table, src[key_field])
		var row := get_row(table, src[key_field]).duplicate() if exists else new_row(table)
		for k in src:
			row[k] = src[k]
		var err := put(table, row, row[key_field] if exists else null)
		if err != "":
			result["errors"].append("Satır %d: %s" % [i + 1, err])
		elif exists:
			result["updated"] += 1
		else:
			result["added"] += 1
	return result


func _read_csv(table: String, path: String, errors: Array) -> Array:
	var out: Array = []
	var f := FileAccess.open(path, FileAccess.READ)
	if f == null:
		errors.append("Dosya açılamadı")
		return out
	var first := f.get_line().trim_prefix("﻿")
	var delim := ";" if first.count(";") >= first.count(",") else ","
	f.seek(0)
	if f.get_buffer(3) != PackedByteArray([0xEF, 0xBB, 0xBF]):
		f.seek(0)
	var header := f.get_csv_line(delim)
	while not f.eof_reached():
		var line := f.get_csv_line(delim)
		if line.size() == 1 and line[0] == "":
			continue
		var row := {}
		for c in mini(header.size(), line.size()):
			var fd := DBSchema.field(table, header[c].strip_edges())
			if fd.is_empty() or fd.get("hidden", false):
				continue
			var v: Variant = line[c]
			if fd["type"] == "enum":
				var idx: int = fd["options"].find(line[c])
				v = idx if idx >= 0 else line[c]
			row[fd["name"]] = v
		out.append(row)
	return out


# ------------------------------------------------------------------ İç işler

func _path(table: String) -> String:
	return dir.path_join(table + ".json")


func _key_str(table: String, key: Variant) -> String:
	var t := DBSchema.table(table)
	if t.get("key") == "id":
		return str(int(key)) if str(key).is_valid_int() or key is int or key is float else ""
	return str(key).strip_edges().to_lower()


func _visible_fields(table: String) -> Array:
	return DBSchema.table(table)["fields"].filter(func(f: Dictionary) -> bool: return not f.get("hidden", false))


func _serialize(table: String) -> String:
	return JSON.stringify({"next_id": _tables[table]["next_id"], "rows": rows(table)}, "\t")


func _load_table(table: String) -> void:
	_tables[table] = {"next_id": 1, "rows": {}}
	var path := _path(table)
	var from_seed := false
	if not FileAccess.file_exists(path):
		path = seed_dir.path_join(table + ".json")
		from_seed = true
		if not FileAccess.file_exists(path):
			save(table)
			return
	var d = JSON.parse_string(FileAccess.get_file_as_string(path))
	if not (d is Dictionary):
		push_warning("Tablo okunamadı, boş başlatılıyor: " + path)
		return
	var key_field: String = DBSchema.table(table)["key"]
	var max_id := 0
	for raw: Dictionary in d.get("rows", []):
		var row := {}
		for f: Dictionary in DBSchema.table(table)["fields"]:
			var res := _coerce(f, raw.get(f["name"], DBSchema.default_value(f)))
			row[f["name"]] = res.get("value", DBSchema.default_value(f))
		_tables[table]["rows"][_key_str(table, row[key_field])] = row
		if key_field == "id":
			max_id = maxi(max_id, int(row["id"]))
	_tables[table]["next_id"] = maxi(int(d.get("next_id", 1)), max_id + 1)
	if from_seed:
		save(table)


## Değeri alan türüne çevirir ve sınırları kontrol eder.
func _coerce(f: Dictionary, v: Variant) -> Dictionary:
	match f["type"]:
		"int":
			if v is String:
				if v.strip_edges() == "":
					v = DBSchema.default_value(f)
				elif not v.strip_edges().is_valid_int():
					return {"error": "sayı olmalı ('%s')" % v}
			var n := int(v)
			if f.has("min") and n < f["min"]:
				return {"error": "en az %s olmalı" % f["min"]}
			if f.has("max") and n > f["max"]:
				return {"error": "en fazla %s olmalı" % f["max"]}
			return {"value": n}
		"float":
			if v is String:
				var s: String = v.strip_edges().replace(",", ".")
				if s == "":
					v = DBSchema.default_value(f)
				elif not s.is_valid_float():
					return {"error": "sayı olmalı ('%s')" % v}
				else:
					v = s
			var x := float(v)
			if f.has("min") and x < f["min"]:
				return {"error": "en az %s olmalı" % f["min"]}
			return {"value": x}
		"bool":
			if v is String:
				return {"value": v.strip_edges().to_lower() in ["1", "true", "evet", "e", "yes"]}
			return {"value": bool(v)}
		"enum":
			var opts: Array = f["options"]
			var idx := -1
			if v is String and not v.is_valid_int():
				idx = opts.find(v)
			else:
				idx = int(v)
			if idx < 0 or idx >= opts.size():
				return {"error": "geçersiz seçenek '%s'" % v}
			return {"value": idx}
		"ref":
			if v == null or str(v).strip_edges() == "":
				return {"value": null}
			if DBSchema.table(f["table"])["key"] == "id":
				if not str(v).is_valid_int() and not (v is int or v is float):
					return {"error": "kayıt numarası olmalı ('%s')" % v}
				return {"value": int(v)}
			return {"value": str(v).strip_edges()}
		_:
			return {"value": "" if v == null else str(v)}
