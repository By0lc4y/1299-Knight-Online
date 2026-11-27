extends Node
## Uygulama geneli (autoload "App").
## - F11: tam ekran / pencere geçişi
## - Yerel test sunucusunu (server/local_server.gd) sahneler arasında yaşatır

var local_server: LocalServer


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
	return local_server.start() == OK


func stop_local_server() -> void:
	if local_server != null:
		local_server.stop()
