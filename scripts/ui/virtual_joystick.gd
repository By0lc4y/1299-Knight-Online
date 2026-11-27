extends Control
## Ekranın sol altındaki dokunmatik joystick.
## `output` -1..1 aralığında bir Vector2 verir (x: sağ/sol, y: ileri/geri).

var output := Vector2.ZERO
var _touch_index := -1
var _knob := Vector2.ZERO

const RADIUS := 90.0
const KNOB_RADIUS := 38.0


func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP


func _center() -> Vector2:
	return size * 0.5


func _gui_input(event: InputEvent) -> void:
	if event is InputEventScreenTouch:
		if event.pressed and _touch_index == -1:
			_touch_index = event.index
			_update(event.position)
		elif not event.pressed and event.index == _touch_index:
			_touch_index = -1
			_knob = Vector2.ZERO
			output = Vector2.ZERO
			queue_redraw()
	elif event is InputEventScreenDrag and event.index == _touch_index:
		_update(event.position)


func _update(pos: Vector2) -> void:
	var v := (pos - _center()).limit_length(RADIUS)
	_knob = v
	output = v / RADIUS
	queue_redraw()


func _draw() -> void:
	var c := _center()
	draw_circle(c, RADIUS, Color(1, 1, 1, 0.15))
	draw_arc(c, RADIUS, 0, TAU, 48, Color(1, 1, 1, 0.5), 3.0)
	draw_circle(c + _knob, KNOB_RADIUS, Color(1, 1, 1, 0.55))
