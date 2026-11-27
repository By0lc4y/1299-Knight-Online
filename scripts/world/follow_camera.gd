extends Camera3D
## Oyuncuyu takip eden yörünge kamerası.
## PC: sağ fare tuşunu basılı tutup sürükle = döndür, tekerlek = yakınlaş/uzaklaş,
##     Q / E = sola / sağa döndür.

var target: Node3D
var yaw := 0.0            # radyan, Y ekseni etrafında
var pitch := deg_to_rad(38.0)
var distance := 12.0

const MIN_DISTANCE := 3.0
const MAX_DISTANCE := 30.0
const MIN_PITCH := deg_to_rad(5.0)
const MAX_PITCH := deg_to_rad(80.0)
const MOUSE_SENS := 0.006
const KEY_ROTATE_SPEED := 2.0
const SMOOTH := 12.0

var _rotating := false


func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		match event.button_index:
			MOUSE_BUTTON_RIGHT:
				_rotating = event.pressed
			MOUSE_BUTTON_WHEEL_UP:
				if event.pressed:
					distance = maxf(MIN_DISTANCE, distance * 0.9)
			MOUSE_BUTTON_WHEEL_DOWN:
				if event.pressed:
					distance = minf(MAX_DISTANCE, distance * 1.1)
	elif event is InputEventMouseMotion and _rotating:
		yaw -= event.relative.x * MOUSE_SENS
		pitch = clampf(pitch + event.relative.y * MOUSE_SENS, MIN_PITCH, MAX_PITCH)


func _process(delta: float) -> void:
	yaw += Input.get_axis("camera_right", "camera_left") * KEY_ROTATE_SPEED * delta
	if target == null:
		return
	var focus := target.global_position + Vector3(0, 1, 0)
	var dir := Vector3(sin(yaw) * cos(pitch), sin(pitch), cos(yaw) * cos(pitch))
	var goal := focus + dir * distance
	global_position = global_position.lerp(goal, clampf(SMOOTH * delta, 0.0, 1.0))
	look_at(focus, Vector3.UP)
