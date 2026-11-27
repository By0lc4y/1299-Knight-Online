extends Control
## 1299 Knight Online Launcher
## 1) Patch sunucusundan manifest.json'u alır
## 2) Oyun klasöründeki dosyaları SHA-256 ile karşılaştırır, değişenleri indirir
## 3) İndirileni doğrular, yerine koyar, version.json'u günceller
## 4) "Başlat" ile oyunu (Knight1299.exe) açar ve kendini kapatır
##
## manifest.json:
##   { "version": 12, "game_exe": "Knight1299.exe", "notice": "...",
##     "files": [ { "path": "Knight1299.pck", "sha256": "...", "size": 123 }, ... ] }
##
## Ayarlar (exe'nin yanındaki launcher.cfg):
##   [patch]
##   url="https://.../"        ; manifest.json ve dosyaların bulunduğu adres
## Komut satırı (test için, `--` sonrası):
##   --install-dir=KLASÖR  --patch-url=ADRES  --check-only (güncelle ve çık)

const DEFAULT_PATCH_URL := ""  # Patch adresi belirlenince buraya yazılacak
const DEFAULT_GAME_EXE := "Knight1299.exe"
const LOCAL_MANIFEST := "version.json"

var install_dir := ""
var patch_url := DEFAULT_PATCH_URL
var check_only := false

var _remote: Dictionary = {}
var _queue: Array[Dictionary] = []
var _total_bytes := 0
var _done_bytes := 0
var _current: Dictionary = {}
var _retries := 0
var _http: HTTPRequest

var _status: Label
var _notice: Label
var _version: Label
var _bar: ProgressBar
var _start_btn: Button
var _retry_btn: Button


func _ready() -> void:
	_build_ui()
	_load_config()
	_http = HTTPRequest.new()
	_http.use_threads = true
	_http.timeout = 30.0
	add_child(_http)
	_check_updates()


# ------------------------------------------------------------------ Ayarlar

func _load_config() -> void:
	install_dir = OS.get_executable_path().get_base_dir()
	if OS.has_feature("editor"):
		install_dir = ProjectSettings.globalize_path("user://game")
	var cfg := ConfigFile.new()
	if cfg.load(install_dir.path_join("launcher.cfg")) == OK:
		patch_url = cfg.get_value("patch", "url", patch_url)
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--install-dir="):
			install_dir = arg.trim_prefix("--install-dir=")
		elif arg.begins_with("--patch-url="):
			patch_url = arg.trim_prefix("--patch-url=")
		elif arg == "--check-only":
			check_only = true
	if patch_url != "" and not patch_url.ends_with("/"):
		patch_url += "/"
	DirAccess.make_dir_recursive_absolute(install_dir)
	var local := _local_manifest()
	_version.text = "Yüklü sürüm: %s" % (str(int(local["version"])) if local.has("version") else "yok")


func _local_manifest() -> Dictionary:
	var path := install_dir.path_join(LOCAL_MANIFEST)
	if not FileAccess.file_exists(path):
		return {}
	var d = JSON.parse_string(FileAccess.get_file_as_string(path))
	return d if d is Dictionary else {}


func _game_exe() -> String:
	var local := _local_manifest()
	return install_dir.path_join(local.get("game_exe", DEFAULT_GAME_EXE))


# ------------------------------------------------------------------ Güncelleme

func _check_updates() -> void:
	_retry_btn.visible = false
	_start_btn.disabled = true
	_bar.value = 0
	if patch_url == "":
		_finish_offline("Patch adresi ayarlanmamış (launcher.cfg)")
		return
	_set_status("Güncellemeler kontrol ediliyor...")
	_http.download_file = ""
	if _http.request_completed.is_connected(_on_file_done):
		_http.request_completed.disconnect(_on_file_done)
	_http.request_completed.connect(_on_manifest_done, CONNECT_ONE_SHOT)
	var err := _http.request(patch_url + "manifest.json?t=%d" % Time.get_unix_time_from_system())
	if err != OK:
		_finish_offline("Patch sunucusuna istek gönderilemedi")


func _on_manifest_done(result: int, code: int, _headers: PackedStringArray, body: PackedByteArray) -> void:
	if result != HTTPRequest.RESULT_SUCCESS or code != 200:
		_finish_offline("Patch sunucusuna ulaşılamadı (%s)" % (str(code) if code else "bağlantı yok"))
		return
	var d = JSON.parse_string(body.get_string_from_utf8())
	if not (d is Dictionary) or not d.has("files"):
		_finish_offline("Manifest okunamadı")
		return
	_remote = d
	_notice.text = str(_remote.get("notice", ""))

	_queue.clear()
	_total_bytes = 0
	_done_bytes = 0
	_set_status("Dosyalar kontrol ediliyor...")
	for f: Dictionary in _remote["files"]:
		var rel := str(f.get("path", ""))
		if not _safe_path(rel):
			push_warning("Geçersiz dosya yolu manifest'te: " + rel)
			continue
		var local_path := install_dir.path_join(rel)
		if FileAccess.file_exists(local_path) \
				and FileAccess.get_sha256(local_path) == str(f.get("sha256", "")).to_lower():
			continue
		_queue.append(f)
		_total_bytes += int(f.get("size", 0))

	if _queue.is_empty():
		_on_all_done()
	else:
		_set_status("%d dosya indirilecek (%s)" % [_queue.size(), _fmt_size(_total_bytes)])
		_download_next()


## Manifest'teki yolların oyun klasörünün dışına çıkmasını engeller.
func _safe_path(rel: String) -> bool:
	return rel != "" and not rel.is_absolute_path() and not rel.begins_with("/") \
			and not rel.contains("..") and not rel.contains(":") and not rel.contains("\\")


func _download_next() -> void:
	if _queue.is_empty():
		_on_all_done()
		return
	_current = _queue[0]
	var rel := str(_current["path"])
	var target := install_dir.path_join(rel)
	DirAccess.make_dir_recursive_absolute(target.get_base_dir())
	_set_status("İndiriliyor: %s" % rel)
	_http.download_file = target + ".part"
	if not _http.request_completed.is_connected(_on_file_done):
		_http.request_completed.connect(_on_file_done)
	var err := _http.request(patch_url + rel.uri_encode().replace("%2F", "/"))
	if err != OK:
		_fail("İndirme başlatılamadı: " + rel)


func _on_file_done(result: int, code: int, _headers: PackedStringArray, _body: PackedByteArray) -> void:
	var rel := str(_current["path"])
	var target := install_dir.path_join(rel)
	var part := target + ".part"
	if result != HTTPRequest.RESULT_SUCCESS or code != 200:
		DirAccess.remove_absolute(part)
		_fail("İndirilemedi: %s (%s)" % [rel, code])
		return
	if FileAccess.get_sha256(part) != str(_current["sha256"]).to_lower():
		DirAccess.remove_absolute(part)
		_retries += 1
		if _retries <= 2:
			_download_next()  # yarıda kalan / o sırada değişen dosya: tekrar dene
		else:
			_fail("Dosya doğrulanamadı: " + rel)
		return
	_retries = 0
	if FileAccess.file_exists(target):
		DirAccess.remove_absolute(target)
	if DirAccess.rename_absolute(part, target) != OK:
		_fail("Dosya yazılamadı (oyun açık olabilir): " + rel)
		return
	_done_bytes += int(_current.get("size", 0))
	_queue.pop_front()
	_download_next()


func _on_all_done() -> void:
	if _http.request_completed.is_connected(_on_file_done):
		_http.request_completed.disconnect(_on_file_done)
	var f := FileAccess.open(install_dir.path_join(LOCAL_MANIFEST), FileAccess.WRITE)
	if f:
		f.store_string(JSON.stringify(_remote, "\t"))
		f.close()
	_bar.value = 100
	_version.text = "Yüklü sürüm: %d" % int(_remote.get("version", 0))
	_set_status("Oyun güncel")
	_ready_to_start()


func _finish_offline(message: String) -> void:
	_set_status(message, true)
	_retry_btn.visible = patch_url != ""
	if FileAccess.file_exists(_game_exe()):
		_set_status(message + " — mevcut sürümle başlatabilirsin", true)
		_ready_to_start()
	elif check_only:
		get_tree().quit(1)


func _fail(message: String) -> void:
	_queue.clear()
	_set_status(message, true)
	_retry_btn.visible = true
	if check_only:
		get_tree().quit(1)


func _ready_to_start() -> void:
	if check_only:
		get_tree().quit(0)
		return
	_start_btn.disabled = false
	_start_btn.grab_focus()


func _on_start_pressed() -> void:
	var exe := _game_exe()
	if not FileAccess.file_exists(exe):
		_set_status("Oyun dosyası bulunamadı: " + exe.get_file(), true)
		return
	var pid := OS.create_process(exe, [])
	if pid <= 0:
		_set_status("Oyun başlatılamadı", true)
		return
	get_tree().quit()


func _process(_delta: float) -> void:
	if _queue.is_empty() or _total_bytes <= 0:
		return
	var now := _done_bytes + maxi(_http.get_downloaded_bytes(), 0)
	_bar.value = clampf(100.0 * now / _total_bytes, 0.0, 100.0)


# ------------------------------------------------------------------ Arayüz

func _build_ui() -> void:
	var bg := ColorRect.new()
	bg.color = Color(0.07, 0.08, 0.11)
	bg.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	add_child(bg)

	var margin := MarginContainer.new()
	margin.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	for side in ["left", "right", "top", "bottom"]:
		margin.add_theme_constant_override("margin_" + side, 28)
	add_child(margin)

	var col := VBoxContainer.new()
	col.add_theme_constant_override("separation", 12)
	margin.add_child(col)

	var title := Label.new()
	title.text = "Knight Online 1299"
	title.add_theme_font_size_override("font_size", 34)
	col.add_child(title)

	_notice = Label.new()
	_notice.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_notice.size_flags_vertical = Control.SIZE_EXPAND_FILL
	_notice.modulate = Color(0.85, 0.85, 0.85)
	col.add_child(_notice)

	_status = Label.new()
	col.add_child(_status)

	_bar = ProgressBar.new()
	_bar.custom_minimum_size.y = 22
	col.add_child(_bar)

	var row := HBoxContainer.new()
	row.add_theme_constant_override("separation", 10)
	col.add_child(row)
	_version = Label.new()
	_version.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_version.modulate = Color(0.6, 0.6, 0.6)
	row.add_child(_version)
	_retry_btn = Button.new()
	_retry_btn.text = "Tekrar dene"
	_retry_btn.visible = false
	_retry_btn.pressed.connect(_check_updates)
	row.add_child(_retry_btn)
	_start_btn = Button.new()
	_start_btn.text = "BAŞLAT"
	_start_btn.custom_minimum_size = Vector2(160, 44)
	_start_btn.disabled = true
	_start_btn.pressed.connect(_on_start_pressed)
	row.add_child(_start_btn)


func _set_status(text: String, error := false) -> void:
	_status.text = text
	_status.modulate = Color(1, 0.5, 0.45) if error else Color(1, 1, 1)
	if check_only:
		print("[launcher] ", text)


static func _fmt_size(bytes: int) -> String:
	if bytes >= 1048576:
		return "%.1f MB" % (bytes / 1048576.0)
	return "%d KB" % ceili(bytes / 1024.0)
