extends SceneTree
## Yerel test sunucusunu istemciden bağımsız çalıştırır:
##   godot --headless -s res://server/run_local_server.gd
## Durdurmak için Ctrl+C.

func _initialize() -> void:
	var server := LocalServer.new()
	root.add_child(server)
	if server.start() != OK:
		printerr("Portlar açılamadı (15100 / 15001 kullanımda olabilir)")
		quit(1)
		return
	print("Veritabanı: ", ProjectSettings.globalize_path(server.db.path))
	print("Hazır. Test hesabı: test / 1234 (yeni hesap adları ilk girişte otomatik oluşturulur)")
