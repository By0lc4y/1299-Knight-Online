extends Control
## Veritabanı editörü. Formlar server/db/db_schema.gd'den otomatik üretilir;
## şemaya alan eklersen editörde kendiliğinden görünür.
## Kısayollar: Ctrl+S kaydet, Ctrl+N yeni kayıt, Esc geri.

const LOGIN_SCENE := "res://scenes/login.tscn"

var db: GameDB
var _table := ""
var _current: Dictionary = {}      # düzenlenen kayıt (kopya)
var _current_key: Variant = null   # kayıtlı halinin anahtarı (yeni kayıtsa null)
var _row_keys: Array = []
var _inputs := {}                  # alan adı -> Control

var _tabs: TabBar
var _search: LineEdit
var _list: ItemList
var _form: GridContainer
var _status: Label
var _password: LineEdit
var _file_dialog: FileDialog
var _path_dialog: FileDialog
var _path_target: LineEdit
var _dialog_mode := ""


func _ready() -> void:
	db = App.get_local_db().db
	_build_ui()
	_tabs.current_tab = 0
	_select_table(0)


func _unhandled_key_input(event: InputEvent) -> void:
	if not event.pressed:
		return
	if event.is_action_pressed("ui_cancel"):
		get_tree().change_scene_to_file(LOGIN_SCENE)
	elif event.keycode == KEY_S and event.ctrl_pressed:
		_save()
	elif event.keycode == KEY_N and event.ctrl_pressed:
		_new()


# ------------------------------------------------------------------ Arayüz

func _build_ui() -> void:
	var bg := ColorRect.new()
	bg.color = Color(0.09, 0.1, 0.13)
	bg.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	add_child(bg)

	var margin := MarginContainer.new()
	margin.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	for side in ["left", "right", "top", "bottom"]:
		margin.add_theme_constant_override("margin_" + side, 12)
	add_child(margin)

	var col := VBoxContainer.new()
	col.add_theme_constant_override("separation", 8)
	margin.add_child(col)

	# Üst çubuk
	var top := HBoxContainer.new()
	col.add_child(top)
	var back := Button.new()
	back.text = "← Geri"
	back.pressed.connect(func() -> void: get_tree().change_scene_to_file(LOGIN_SCENE))
	top.add_child(back)
	var title := Label.new()
	title.text = "  Veritabanı Editörü"
	title.add_theme_font_size_override("font_size", 20)
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	top.add_child(title)
	_add_button(top, "İçe aktar", func() -> void: _open_file_dialog("import"))
	_add_button(top, "Dışa aktar (CSV)", func() -> void: _open_file_dialog("export_csv"))
	_add_button(top, "Dışa aktar (JSON)", func() -> void: _open_file_dialog("export_json"))
	_add_button(top, "Klasörü aç", func() -> void: OS.shell_open(db.absolute_dir()))
	if OS.has_feature("editor"):
		_add_button(top, "Projeye kaydet (data/seed)", _save_to_seed)

	_tabs = TabBar.new()
	for t: String in DBSchema.TABLES:
		_tabs.add_tab(DBSchema.table(t)["title"])
	_tabs.tab_changed.connect(_select_table)
	col.add_child(_tabs)

	var split := HSplitContainer.new()
	split.size_flags_vertical = Control.SIZE_EXPAND_FILL
	split.split_offset = 320
	col.add_child(split)

	# Sol: arama + liste + butonlar
	var left := VBoxContainer.new()
	left.custom_minimum_size.x = 260
	split.add_child(left)
	_search = LineEdit.new()
	_search.placeholder_text = "Ara..."
	_search.clear_button_enabled = true
	_search.text_changed.connect(func(_t: String) -> void: _refresh_list())
	left.add_child(_search)
	_list = ItemList.new()
	_list.size_flags_vertical = Control.SIZE_EXPAND_FILL
	_list.item_selected.connect(func(i: int) -> void: _edit(db.get_row(_table, _row_keys[i])))
	left.add_child(_list)
	var lb := HBoxContainer.new()
	left.add_child(lb)
	_add_button(lb, "Yeni", _new)
	_add_button(lb, "Kopyala", _duplicate)
	_add_button(lb, "Sil", _delete)

	# Sağ: form
	var right := VBoxContainer.new()
	split.add_child(right)
	var scroll := ScrollContainer.new()
	scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	right.add_child(scroll)
	_form = GridContainer.new()
	_form.columns = 2
	_form.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_form.add_theme_constant_override("h_separation", 12)
	scroll.add_child(_form)
	var rb := HBoxContainer.new()
	right.add_child(rb)
	_status = Label.new()
	_status.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_status.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	rb.add_child(_status)
	var save := _add_button(rb, "Kaydet (Ctrl+S)", _save)
	save.custom_minimum_size = Vector2(160, 36)

	_file_dialog = FileDialog.new()
	_file_dialog.access = FileDialog.ACCESS_FILESYSTEM
	_file_dialog.use_native_dialog = true
	_file_dialog.file_selected.connect(_on_file_selected)
	add_child(_file_dialog)

	_path_dialog = FileDialog.new()
	_path_dialog.access = FileDialog.ACCESS_RESOURCES
	_path_dialog.file_mode = FileDialog.FILE_MODE_OPEN_FILE
	_path_dialog.file_selected.connect(func(p: String) -> void:
		if _path_target:
			_path_target.text = p)
	add_child(_path_dialog)


func _add_button(parent: Control, text: String, cb: Callable) -> Button:
	var b := Button.new()
	b.text = text
	b.pressed.connect(cb)
	parent.add_child(b)
	return b


func _set_status(text: String, error := false) -> void:
	_status.text = text
	_status.modulate = Color(1, 0.5, 0.45) if error else Color(0.6, 1, 0.6)


# ------------------------------------------------------------------ Tablo / liste

func _select_table(index: int) -> void:
	_table = DBSchema.TABLES.keys()[index]
	_search.text = ""
	_refresh_list()
	var all := db.rows(_table)
	if all.is_empty():
		_new()
	else:
		_edit(all[0])
		_list.select(0)
	_set_status("%s: %d kayıt" % [DBSchema.table(_table)["title"], all.size()])


func _refresh_list() -> void:
	_list.clear()
	_row_keys.clear()
	var key_field: String = DBSchema.table(_table)["key"]
	var q := _search.text.strip_edges().to_lower()
	for r in db.rows(_table):
		var text := db.label(_table, r)
		if q != "" and not text.to_lower().contains(q):
			continue
		_list.add_item(text)
		_row_keys.append(r[key_field])
		if _current_key != null and str(r[key_field]).to_lower() == str(_current_key).to_lower():
			_list.select(_list.item_count - 1)


# ------------------------------------------------------------------ Form

func _edit(row: Dictionary, is_new := false) -> void:
	_current = row.duplicate()
	_current_key = null if is_new else row[DBSchema.table(_table)["key"]]
	for c in _form.get_children():
		c.queue_free()
	_inputs.clear()
	_password = null

	for f: Dictionary in DBSchema.table(_table)["fields"]:
		if f.get("hidden", false):
			continue
		var lbl := Label.new()
		lbl.text = f["name"] + (" *" if f.get("required", false) else "")
		lbl.tooltip_text = f.get("hint", "")
		lbl.mouse_filter = Control.MOUSE_FILTER_PASS
		_form.add_child(lbl)
		var input := _make_input(f, _current.get(f["name"]))
		input.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		input.tooltip_text = f.get("hint", "")
		_form.add_child(input)

	if _table == "accounts":
		var lbl := Label.new()
		lbl.text = "yeni şifre" + (" *" if is_new else "")
		_form.add_child(lbl)
		_password = LineEdit.new()
		_password.secret = true
		_password.placeholder_text = "Boş bırakılırsa değişmez" if not is_new else "Zorunlu"
		_password.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		_form.add_child(_password)


func _make_input(f: Dictionary, value: Variant) -> Control:
	var readonly: bool = f.get("readonly", false)
	var c: Control
	match f["type"]:
		"bool":
			var cb := CheckBox.new()
			cb.button_pressed = bool(value)
			cb.disabled = readonly
			c = cb
		"enum":
			var ob := OptionButton.new()
			for o: String in f["options"]:
				ob.add_item(o)
			ob.selected = clampi(int(value), 0, f["options"].size() - 1)
			ob.disabled = readonly
			c = ob
		"ref":
			var ob := OptionButton.new()
			var target: String = f["table"]
			var tkey: String = DBSchema.table(target)["key"]
			ob.add_item("(yok)")
			ob.set_item_metadata(0, null)
			for r in db.rows(target):
				ob.add_item(db.label(target, r))
				ob.set_item_metadata(ob.item_count - 1, r[tkey])
				if value != null and str(r[tkey]).to_lower() == str(value).to_lower():
					ob.selected = ob.item_count - 1
			ob.disabled = readonly
			c = ob
		"text":
			var te := TextEdit.new()
			te.text = str(value)
			te.custom_minimum_size.y = 80
			te.editable = not readonly
			te.wrap_mode = TextEdit.LINE_WRAPPING_BOUNDARY
			c = te
		"path":
			var row := HBoxContainer.new()
			var le := LineEdit.new()
			le.text = str(value)
			le.size_flags_horizontal = Control.SIZE_EXPAND_FILL
			le.editable = not readonly
			row.add_child(le)
			var b := Button.new()
			b.text = "..."
			b.pressed.connect(func() -> void:
				_path_target = le
				_path_dialog.popup_centered_ratio(0.7))
			row.add_child(b)
			row.set_meta("line", le)
			c = row
		_:
			var le := LineEdit.new()
			le.text = "" if value == null else str(value)
			le.editable = not readonly
			c = le
	_inputs[f["name"]] = c
	return c


func _read_form() -> Dictionary:
	var row := _current.duplicate()
	for name: String in _inputs:
		var c: Control = _inputs[name]
		if c is CheckBox:
			row[name] = c.button_pressed
		elif c is OptionButton:
			var f := DBSchema.field(_table, name)
			row[name] = c.get_item_metadata(c.selected) if f["type"] == "ref" else c.selected
		elif c is TextEdit:
			row[name] = c.text
		elif c.has_meta("line"):
			row[name] = c.get_meta("line").text
		elif c is LineEdit:
			row[name] = c.text
	return row


# ------------------------------------------------------------------ İşlemler

func _new() -> void:
	_list.deselect_all()
	_edit(db.new_row(_table), true)
	_set_status("Yeni kayıt — doldurup Kaydet'e bas")


func _duplicate() -> void:
	if _current.is_empty():
		return
	var row := _read_form()
	var key_field: String = DBSchema.table(_table)["key"]
	if key_field == "id":
		row["id"] = db.new_row(_table)["id"]
	else:
		row[key_field] = str(row[key_field]) + "_kopya"
	var lbl: String = DBSchema.table(_table)["label"]
	if lbl != key_field:
		row[lbl] = str(row[lbl]) + " (kopya)"
	_list.deselect_all()
	_edit(row, true)
	_set_status("Kopya oluşturuldu — Kaydet'e basınca eklenecek")


func _save() -> void:
	var row := _read_form()
	var is_new := _current_key == null
	if _table == "accounts" and is_new and (_password == null or _password.text == ""):
		_set_status("Yeni hesap için şifre gerekli", true)
		return
	var err := db.put(_table, row, _current_key)
	if err == "" and _password != null and _password.text != "":
		err = db.set_password(row["account"], _password.text)
	if err != "":
		_set_status(err, true)
		return
	_current_key = row[DBSchema.table(_table)["key"]]
	_edit(db.get_row(_table, _current_key))
	_refresh_list()
	_set_status("Kaydedildi" if not is_new else "Eklendi")


func _delete() -> void:
	if _current_key == null:
		_new()
		return
	var err := db.delete(_table, _current_key)
	if err != "":
		_set_status(err, true)
		return
	_current_key = null
	_refresh_list()
	_new()
	_set_status("Silindi")


func _open_file_dialog(mode: String) -> void:
	_dialog_mode = mode
	_file_dialog.clear_filters()
	if mode == "import":
		_file_dialog.file_mode = FileDialog.FILE_MODE_OPEN_FILE
		_file_dialog.add_filter("*.csv, *.json", "CSV / JSON")
		_file_dialog.title = "%s tablosuna içe aktar" % DBSchema.table(_table)["title"]
	else:
		_file_dialog.file_mode = FileDialog.FILE_MODE_SAVE_FILE
		var ext := "csv" if mode == "export_csv" else "json"
		_file_dialog.add_filter("*." + ext)
		_file_dialog.current_file = "%s.%s" % [_table, ext]
		_file_dialog.title = "%s tablosunu dışa aktar" % DBSchema.table(_table)["title"]
	_file_dialog.popup_centered_ratio(0.7)


func _on_file_selected(path: String) -> void:
	match _dialog_mode:
		"import":
			var r := db.import_file(_table, path)
			_refresh_list()
			var msg := "%d eklendi, %d güncellendi" % [r["added"], r["updated"]]
			if not r["errors"].is_empty():
				msg += ", %d hata: %s" % [r["errors"].size(), "; ".join(r["errors"].slice(0, 3))]
			_set_status(msg, not r["errors"].is_empty())
		"export_csv":
			var err := db.export_csv(_table, path)
			_set_status(err if err != "" else "Dışa aktarıldı: " + path, err != "")
		"export_json":
			var err := db.export_json(_table, path)
			_set_status(err if err != "" else "Dışa aktarıldı: " + path, err != "")


## Sadece Godot editöründen çalışırken: içerik tablolarını repodaki data/seed'e yazar.
## Böylece takımdaki herkes aynı içeriği git üzerinden alır.
func _save_to_seed() -> void:
	var saved := PackedStringArray()
	for t: String in DBSchema.CONTENT_TABLES:
		if db.export_json(t, GameDB.SEED_DIR.path_join(t + ".json")) == "":
			saved.append(t)
	_set_status("data/seed güncellendi: " + ", ".join(saved) + " — commit etmeyi unutma")
