extends Camera3D
## Oyuncuyu arkadan/yukarıdan takip eden basit kamera.

var target: Node3D
var offset := Vector3(0, 9, 11)
var smooth := 8.0


func _process(delta: float) -> void:
	if target == null:
		return
	var goal := target.global_position + offset
	global_position = global_position.lerp(goal, clamp(smooth * delta, 0.0, 1.0))
	look_at(target.global_position + Vector3(0, 1, 0), Vector3.UP)
