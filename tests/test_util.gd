class_name TestUtil
extends RefCounted
## Testler için yardımcılar.


static func remove_dir(path: String) -> void:
	var abs := ProjectSettings.globalize_path(path)
	var d := DirAccess.open(abs)
	if d == null:
		return
	for f in d.get_files():
		d.remove(f)
	for sub in d.get_directories():
		remove_dir(path.path_join(sub))
	DirAccess.remove_absolute(abs)
