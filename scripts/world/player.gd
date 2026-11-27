extends CharacterBody3D
## Oyuncu hareketi. PC'de WASD (kameranın baktığı yöne göre), dokunmatikte joystick.
## R = koşma / yürüme geçişi.
## Not: Hız burada sadece görsel/tahmin içindir. Gerçek hız kontrolü
## (speed hack koruması) her zaman SUNUCUDA yapılır.

const WALK_SPEED := 5.0
const RUN_SPEED := 8.0
const GRAVITY := 20.0

var joystick  # scripts/ui/virtual_joystick.gd (Control) — sadece dokunmatik cihazlarda
var camera: Camera3D  # follow_camera.gd; hareket yönü kameraya göre hesaplanır
var running := true


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("toggle_run"):
		running = not running


func _physics_process(delta: float) -> void:
	var input := Input.get_vector("move_left", "move_right", "move_forward", "move_back")
	if joystick != null and joystick.output.length() > 0.0:
		input = joystick.output

	var dir := Vector3(input.x, 0.0, input.y)
	if camera != null:
		dir = dir.rotated(Vector3.UP, camera.get("yaw"))
	var speed := RUN_SPEED if running else WALK_SPEED

	if dir.length() > 0.01:
		dir = dir.normalized() * minf(input.length(), 1.0)
		velocity.x = dir.x * speed
		velocity.z = dir.z * speed
		look_at(global_position + Vector3(dir.x, 0, dir.z), Vector3.UP)
	else:
		velocity.x = move_toward(velocity.x, 0.0, speed)
		velocity.z = move_toward(velocity.z, 0.0, speed)

	if not is_on_floor():
		velocity.y -= GRAVITY * delta
	else:
		velocity.y = 0.0

	move_and_slide()
