class_name CameraRig
extends Camera3D
## Камера сверху-сзади: наклон ~52°, узкий угол обзора, плавно едет за целью, не вращается.

const PITCH := 52.0
const DIST := 17.0

var target: Node3D
var focus := Vector3.ZERO
var look_ahead := Vector3.ZERO
var shake := 0.0
var zoom := 1.0
var _zoom := 1.0


func _init() -> void:
	fov = 37.0
	near = 1.0
	far = 400.0
	rotation_degrees = Vector3(-PITCH, 0, 0)
	process_mode = Node.PROCESS_MODE_ALWAYS


func snap() -> void:
	if target:
		focus = target.position
	look_ahead = Vector3.ZERO
	_zoom = zoom
	_place(0.0)


func add_shake(v: float) -> void:
	shake = maxf(shake, v)


func _process(dt: float) -> void:
	if target and is_instance_valid(target):
		var want: Vector3 = target.position
		if "facing" in target:
			look_ahead = look_ahead.lerp(target.facing * 1.6, 1.0 - exp(-dt * 2.0))
		focus = focus.lerp(want + look_ahead, 1.0 - exp(-dt * 7.0))
	_zoom = lerpf(_zoom, zoom, 1.0 - exp(-dt * 3.0))
	_place(dt)


func _place(dt: float) -> void:
	var back := Vector3(0, sin(deg_to_rad(PITCH)), cos(deg_to_rad(PITCH))) * DIST * _zoom
	var off := Vector3.ZERO
	if shake > 0.001:
		off = Vector3(randf_range(-1, 1), randf_range(-1, 1), 0) * shake
		shake = maxf(0.0, shake - dt * 1.6) * exp(-dt * 6.0)
	position = focus + Vector3(0, 0.8, 0) + back + off
