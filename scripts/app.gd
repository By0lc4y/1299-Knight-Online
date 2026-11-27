extends Node
## Uygulama geneli (autoload "App").
## - F11: tam ekran / pencere geçişi
## - Yerel veritabanı ve test sunucusunu (server/local_server.gd) sahneler arasında yaşatır

var local_server: LocalServer
var _local_db: LocalDB


## Yerel sunucu ve veritabanı editörünün ortak kullandığı veritabanı
func get_local_db() -> LocalDB:
	if _local_db == null:
		_local_db = LocalDB.new()
	return _local_db


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("toggle_fullscreen"):
		var w := get_window()
		w.mode = Window.MODE_WINDOWED if w.mode == Window.MODE_FULLSCREEN else Window.MODE_FULLSCREEN


## Yerel sunucuyu başlatır (zaten açıksa dokunmaz). Başarılıysa true.
func start_local_server() -> bool:
	if local_server != null and local_server.is_running():
		return true
	if local_server == null:
		local_server = LocalServer.new()
		local_server.name = "LocalServer"
		add_child(local_server)
	return local_server.start(get_local_db()) == OK


func stop_local_server() -> void:
	if local_server != null:
		local_server.stop()
