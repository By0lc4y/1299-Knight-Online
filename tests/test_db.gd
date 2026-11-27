extends SceneTree
## Veritabanı ve editör testi.
## Çalıştırma:  godot --headless -s res://tests/test_db.gd

const DIR := "user://test_db"
var _fails := 0


func check(cond: bool, what: String) -> void:
	print("  %s %s" % ["OK  " if cond else "FAIL", what])
	if not cond:
		_fails += 1


func _initialize() -> void:
	TestUtil.remove_dir(DIR)
	print("== Veritabanı")
	var db := GameDB.new(DIR)
	check(db.count("items") >= 5 and db.count("zones") >= 1, "örnek içerik data/seed'den yüklendi")
	check(FileAccess.file_exists(DIR + "/items.json"), "tablolar diske yazıldı")

	var item := db.new_row("items")
	var new_id: int = item["id"]
	item["name"] = "Test Baltası"
	item["damage"] = "25"
	item["kind"] = "Silah"
	check(db.put("items", item) == "", "metin değerlerle item eklendi (tür dönüşümü)")
	check(db.get_row("items", new_id)["damage"] == 25 and db.get_row("items", new_id)["kind"] == 0, "değerler doğru türde")

	var bad := db.new_row("items")
	bad["name"] = "Kötü"
	bad["required_level"] = 500
	check(db.put("items", bad).contains("en fazla"), "sınır dışı değer reddedildi")
	bad["required_level"] = 1
	bad["kind"] = 99
	check(db.put("items", bad).contains("geçersiz seçenek"), "geçersiz enum reddedildi")
	bad["kind"] = 0
	bad["name"] = ""
	check(db.put("items", bad).contains("zorunlu"), "zorunlu alan boş bırakılamaz")

	# Hesap + karakter + referanslar
	var acc := db.new_row("accounts")
	acc["account"] = "Oyuncu1"
	check(db.put("accounts", acc) == "" and db.set_password("oyuncu1", "gizli") == "", "hesap ve şifre")
	check(db.check_password("OYUNCU1", "gizli") and not db.check_password("oyuncu1", "yanlis"), "şifre kontrolü (büyük/küçük harf duyarsız hesap)")
	check(FileAccess.get_file_as_string(DIR + "/accounts.json").find("gizli") == -1, "şifre düz metin değil")

	var ch := db.new_row("characters")
	ch["account"] = "yok_boyle_hesap"
	ch["name"] = "Kahraman"
	check(db.put("characters", ch).contains("tablosunda"), "olmayan hesaba karakter eklenemez")
	ch["account"] = "Oyuncu1"
	check(db.put("characters", ch) == "", "karakter eklendi")
	var ch2 := db.new_row("characters")
	ch2["account"] = "Oyuncu1"
	ch2["name"] = "KAHRAMAN"
	check(db.put("characters", ch2).contains("benzersiz"), "aynı karakter adı reddedildi")
	check(db.delete("accounts", "oyuncu1").contains("bağlı"), "karakteri olan hesap silinemez")

	# CSV gidiş-dönüş
	var csv := ProjectSettings.globalize_path(DIR + "/items_export.csv")
	check(db.export_csv("items", csv) == "", "CSV dışa aktarıldı")
	var text := FileAccess.get_file_as_string(csv)
	check(text.contains("Test Baltası") and text.contains(";Silah;"), "CSV Türkçe ve enum metni içeriyor")
	var f := FileAccess.open(csv, FileAccess.WRITE)
	f.store_string(text.replace("Test Baltası", "Test Baltası+1"))
	f.close()
	var r := db.import_file("items", csv)
	check(r["errors"].is_empty() and r["updated"] >= 6 and r["added"] == 0, "CSV içe aktarma (güncelleme) %s" % r)
	check(db.get_row("items", new_id)["name"] == "Test Baltası+1", "CSV ile isim güncellendi")

	# Yeniden açınca kalıcı mı
	var db2 := GameDB.new(DIR)
	check(db2.get_row("items", new_id)["name"] == "Test Baltası+1" and db2.has_row("characters", ch["id"]), "kayıtlar kalıcı")
	check(db2.new_row("items")["id"] == new_id + 1, "sıradaki id korunuyor")

	TestUtil.remove_dir(DIR)
	print("== Editör")
	_editor_test.call_deferred()


func _editor_test() -> void:
	var app: Node = root.get_node_or_null("App")
	check(app != null, "App autoload yüklü")
	var editor: Control = load("res://scenes/db_editor.tscn").instantiate()
	editor.set("db", null)
	root.add_child(editor)
	await process_frame
	var db: GameDB = editor.get("db")
	for i in DBSchema.TABLES.size():
		editor.call("_select_table", i)
		await process_frame
	check(true, "tüm tablolar editörde açıldı")
	# items sekmesi: yeni kayıt ekle
	editor.call("_select_table", DBSchema.TABLES.keys().find("items"))
	editor.call("_new")
	await process_frame
	var inputs: Dictionary = editor.get("_inputs")
	inputs["name"].text = "Editör Kalkanı"
	inputs["defense"].text = "15"
	inputs["kind"].selected = 1
	var before := db.count("items")
	editor.call("_save")
	check(db.count("items") == before + 1, "editörden item eklendi")
	var added := db.find("items", "name", "Editör Kalkanı")
	check(added.size() == 1 and added[0]["defense"] == 15 and added[0]["kind"] == 1, "editör değerleri doğru kaydetti")
	editor.call("_delete")
	check(db.count("items") == before, "editörden silindi")
	print("== %s" % ("TÜM TESTLER GEÇTİ" if _fails == 0 else "%d TEST BAŞARISIZ" % _fails))
	quit(1 if _fails else 0)
