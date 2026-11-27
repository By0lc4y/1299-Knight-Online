extends SceneTree
## Giriş ekranını gerçek akışla sürer: yerel sunucu -> test/1234 -> sunucu seç -> dünya sahnesi.
## Çalıştırma:  godot --headless -s res://tests/test_login_ui.gd

var _t := 0.0
var _stage := 0


func _initialize() -> void:
	change_scene_to_file("res://scenes/login.tscn")


func _process(delta: float) -> bool:
	_t += delta
	var scene := current_scene
	if _stage == 0 and scene != null and scene.name == "Login":
		scene.get("_local").button_pressed = true
		scene.get("_account").text = "test"
		scene.get("_password").text = "1234"
		scene.call("_on_login_pressed")
		_stage = 1
	elif _stage == 1 and scene.get("_server_box").visible:
		print("  OK   sunucu listesi ekranda: ", scene.get("_server_list").get_item_text(0))
		scene.call("_on_enter_pressed")
		_stage = 2
	elif _stage == 2 and scene != null and scene.name == "World":
		print("  OK   oyuna girildi, dünya sahnesi açık (ırk %d)" % root.get_node("Net").nation)
		quit(0)
		return true
	if _t > 8.0:
		print("  FAIL zaman aşımı, aşama ", _stage, " durum: ", current_scene.get("_status").text if current_scene and current_scene.name == "Login" else "")
		quit(1)
		return true
	return false
