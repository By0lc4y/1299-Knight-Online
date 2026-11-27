extends Control
## Giriş ekranı: sunucu adresi, hesap, şifre -> sunucu listesi -> oyuna giriş.
## PC öncelikli: Tab ile alanlar arasında geçilir, Enter giriş yapar,
## sunucu listesinde çift tık / Enter ile sunucuya girilir.
## Arayüz koddan kurulur (asset'ler hazır olunca .tscn tasarımına geçilecek).

const SETTINGS_PATH := "user://settings.cfg"
const WORLD_SCENE := "res://scenes/world.tscn"

var _host: LineEdit
var _local: CheckBox
var _account: LineEdit
var _password: LineEdit
var _login_btn: Button
var _status: Label
var _login_box: VBoxContainer
var _server_box: VBoxContainer
var _server_list: ItemList
var _enter_btn: Button


func _ready() -> void:
	_build_ui()
	_load_settings()
	Net.status_changed.connect(_set_status)
	Net.login_failed.connect(_on_failed)
	Net.game_failed.connect(_on_failed)
	Net.server_list_received.connect(_on_server_list)
	Net.game_logged_in.connect(_on_game_logged_in)
	(_password if _account.text != "" else _account).grab_focus()


func _build_ui() -> void:
	var bg := ColorRect.new()
	bg.color = Color(0.08, 0.09, 0.12)
	bg.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	add_child(bg)

	var center := CenterContainer.new()
	center.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	add_child(center)

	var panel := PanelContainer.new()
	panel.custom_minimum_size = Vector2(420, 0)
	center.add_child(panel)

	var margin := MarginContainer.new()
	for side in ["left", "right", "top", "bottom"]:
		margin.add_theme_constant_override("margin_" + side, 24)
	panel.add_child(margin)

	var root := VBoxContainer.new()
	root.add_theme_constant_override("separation", 10)
	margin.add_child(root)

	var title := Label.new()
	title.text = "Knight Online 1299"
	title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	title.add_theme_font_size_override("font_size", 28)
	root.add_child(title)

	# --- Giriş formu
	_login_box = VBoxContainer.new()
	_login_box.add_theme_constant_override("separation", 8)
	root.add_child(_login_box)

	_local = CheckBox.new()
	_local.text = "Yerel test sunucusu (test / 1234, yeni hesaplar otomatik açılır)"
	_local.button_pressed = true
	_local.toggled.connect(_on_local_toggled)
	_login_box.add_child(_local)

	_host = _add_field(_login_box, "Sunucu adresi", "127.0.0.1")
	_account = _add_field(_login_box, "Hesap", "")
	_password = _add_field(_login_box, "Şifre", "")
	_password.secret = true
	for f in [_host, _account, _password]:
		f.text_submitted.connect(func(_t: String) -> void: _on_login_pressed())

	_login_btn = Button.new()
	_login_btn.text = "Giriş"
	_login_btn.custom_minimum_size.y = 40
	_login_btn.pressed.connect(_on_login_pressed)
	_login_box.add_child(_login_btn)

	var editor := Button.new()
	editor.text = "Veritabanı Editörü"
	editor.flat = true
	editor.pressed.connect(func() -> void: get_tree().change_scene_to_file("res://scenes/db_editor.tscn"))
	_login_box.add_child(editor)

	var offline := Button.new()
	offline.text = "Çevrimdışı test (sunucusuz)"
	offline.flat = true
	offline.pressed.connect(func() -> void: get_tree().change_scene_to_file(WORLD_SCENE))
	_login_box.add_child(offline)

	# --- Sunucu listesi
	_server_box = VBoxContainer.new()
	_server_box.visible = false
	_server_box.add_theme_constant_override("separation", 8)
	root.add_child(_server_box)

	var lbl := Label.new()
	lbl.text = "Sunucu seç"
	_server_box.add_child(lbl)

	_server_list = ItemList.new()
	_server_list.custom_minimum_size = Vector2(0, 220)
	_server_list.item_activated.connect(func(_i: int) -> void: _on_enter_pressed())
	_server_box.add_child(_server_list)

	var row := HBoxContainer.new()
	_server_box.add_child(row)
	var back := Button.new()
	back.text = "Geri"
	back.pressed.connect(_show_login)
	row.add_child(back)
	_enter_btn = Button.new()
	_enter_btn.text = "Bağlan"
	_enter_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_enter_btn.pressed.connect(_on_enter_pressed)
	row.add_child(_enter_btn)

	_status = Label.new()
	_status.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_status.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_status.modulate = Color(0.8, 0.8, 0.8)
	root.add_child(_status)

	var ver := Label.new()
	ver.text = "Sürüm: " + _game_version()
	ver.modulate = Color(1, 1, 1, 0.5)
	ver.set_anchors_and_offsets_preset(Control.PRESET_BOTTOM_RIGHT)
	ver.grow_horizontal = Control.GROW_DIRECTION_BEGIN
	ver.grow_vertical = Control.GROW_DIRECTION_BEGIN
	ver.position -= Vector2(12, 8)
	add_child(ver)


## CI derlemesinde res://version.txt yazılır; editörde "geliştirme" görünür.
static func _game_version() -> String:
	if FileAccess.file_exists("res://version.txt"):
		return FileAccess.get_file_as_string("res://version.txt").strip_edges()
	return "geliştirme"


func _add_field(parent: Control, caption: String, value: String) -> LineEdit:
	var l := Label.new()
	l.text = caption
	parent.add_child(l)
	var e := LineEdit.new()
	e.text = value
	e.custom_minimum_size.y = 34
	parent.add_child(e)
	return e


func _set_status(text: String, error := false) -> void:
	_status.text = text
	_status.modulate = Color(1, 0.45, 0.4) if error else Color(0.8, 0.8, 0.8)


func _set_busy(busy: bool) -> void:
	_login_btn.disabled = busy
	_enter_btn.disabled = busy


func _show_login() -> void:
	Net.logout()
	_server_box.visible = false
	_login_box.visible = true
	_set_busy(false)
	_set_status("")
	_password.grab_focus()


func _on_login_pressed() -> void:
	if _login_btn.disabled:
		return
	if _host.text.strip_edges() == "" or _account.text.strip_edges() == "" or _password.text == "":
		_set_status("Sunucu, hesap ve şifre gerekli", true)
		return
	_save_settings()
	if _local.button_pressed:
		if not App.start_local_server():
			_set_status("Yerel sunucu açılamadı (15100 / 15001 portları kullanımda olabilir)", true)
			return
	_set_busy(true)
	Net.login(_host.text.strip_edges(), _account.text.strip_edges(), _password.text)


func _on_local_toggled(on: bool) -> void:
	if on:
		_host.text = "127.0.0.1"
	_host.editable = not on


func _on_server_list(servers: Array) -> void:
	_set_busy(false)
	_password.clear()
	_login_box.visible = false
	_server_box.visible = true
	_server_list.clear()
	for s: Dictionary in servers:
		_server_list.add_item("%s   (%d oyuncu)" % [s["name"], s["users"]])
	if servers.size() > 0:
		_server_list.select(0)
		_server_list.grab_focus()
	else:
		_set_status("Sunucu listesi boş", true)


func _on_enter_pressed() -> void:
	var sel := _server_list.get_selected_items()
	if sel.is_empty() or _enter_btn.disabled:
		return
	_set_busy(true)
	Net.enter_server(sel[0])


func _on_failed(message: String) -> void:
	_set_busy(false)
	_set_status(message, true)


func _on_game_logged_in(_nation: int) -> void:
	# Karakter seçimi (yol haritası adım 3) gelene kadar test dünyasına geçiyoruz.
	get_tree().change_scene_to_file(WORLD_SCENE)


func _load_settings() -> void:
	var cfg := ConfigFile.new()
	if cfg.load(SETTINGS_PATH) == OK:
		_host.text = cfg.get_value("login", "host", _host.text)
		_account.text = cfg.get_value("login", "account", "")
		_local.button_pressed = cfg.get_value("login", "local_server", true)
	else:
		_account.text = "test"
	_on_local_toggled(_local.button_pressed)


func _save_settings() -> void:
	# Şifre bilerek kaydedilmez.
	var cfg := ConfigFile.new()
	cfg.set_value("login", "host", _host.text.strip_edges())
	cfg.set_value("login", "account", _account.text.strip_edges())
	cfg.set_value("login", "local_server", _local.button_pressed)
	cfg.save(SETTINGS_PATH)
