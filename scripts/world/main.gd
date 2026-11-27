extends Node3D
## Geçici test sahnesi: zemin, ışık, oyuncu, kamera ve dokunmatik joystick'i
## koddan kurar. Gerçek KO haritaları (formats/) okunabilir hale gelince
## bu sahne harita yükleyiciyle değiştirilecek.

const Player := preload("res://scripts/world/player.gd")
const FollowCamera := preload("res://scripts/world/follow_camera.gd")
const VirtualJoystick := preload("res://scripts/ui/virtual_joystick.gd")


func _ready() -> void:
	_build_environment()
	var player := _build_player()
	_build_camera(player)
	_build_ui(player)


func _build_environment() -> void:
	var env := WorldEnvironment.new()
	var e := Environment.new()
	e.background_mode = Environment.BG_COLOR
	e.background_color = Color(0.45, 0.6, 0.8)
	e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	e.ambient_light_color = Color(0.6, 0.6, 0.6)
	env.environment = e
	add_child(env)

	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-50, 30, 0)
	sun.shadow_enabled = true
	add_child(sun)

	# 200x200 düz zemin (Moradon yerine geçici)
	var ground := StaticBody3D.new()
	var mesh := MeshInstance3D.new()
	var plane := PlaneMesh.new()
	plane.size = Vector2(200, 200)
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.35, 0.5, 0.25)
	plane.material = mat
	mesh.mesh = plane
	ground.add_child(mesh)
	var shape := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = Vector3(200, 0.2, 200)
	shape.shape = box
	shape.position.y = -0.1
	ground.add_child(shape)
	add_child(ground)


func _build_player() -> CharacterBody3D:
	var player: CharacterBody3D = Player.new()
	player.name = "Player"
	player.position = Vector3(0, 1, 0)

	var body := MeshInstance3D.new()
	var capsule := CapsuleMesh.new()
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.7, 0.2, 0.2)
	capsule.material = mat
	body.mesh = capsule
	player.add_child(body)

	var col := CollisionShape3D.new()
	col.shape = CapsuleShape3D.new()
	player.add_child(col)

	add_child(player)
	return player


func _build_camera(target: Node3D) -> void:
	var cam: Camera3D = FollowCamera.new()
	cam.set("target", target)
	add_child(cam)
	cam.make_current()


func _build_ui(player: CharacterBody3D) -> void:
	var layer := CanvasLayer.new()
	add_child(layer)
	var stick: Control = VirtualJoystick.new()
	stick.anchor_top = 1.0
	stick.anchor_bottom = 1.0
	stick.offset_left = 40
	stick.offset_top = -260
	stick.offset_right = 260
	stick.offset_bottom = -40
	layer.add_child(stick)
	player.set("joystick", stick)
