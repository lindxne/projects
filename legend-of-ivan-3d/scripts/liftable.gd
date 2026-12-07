class_name Liftable
extends Node3D
## Горшок или камень: можно поднять (E), бросить (J или E), разбить микрофоном.

var world: World
var kind := "pot"
var id := ""
var state := "ground"
var rig: Node3D
var _dir := Vector3.ZERO
var _t := 0.0
var _from := Vector3.ZERO
var _cell := Vector2i.ZERO


func setup(w: World, k: String, pos: Vector3, lid: String) -> void:
	world = w
	kind = k
	id = lid
	position = pos
	_cell = Vector2i(int(pos.x), int(pos.z))


func _ready() -> void:
	rig = Chars.item(kind)
	add_child(rig)
	world.liftables.append(self)
	world.level.set_solid(_cell.x, _cell.y, true)


func _exit_tree() -> void:
	world.liftables.erase(self)
	if state == "ground":
		world.level.set_solid(_cell.x, _cell.y, false)


func lift() -> void:
	state = "carried"
	world.level.set_solid(_cell.x, _cell.y, false)


func drop() -> void:
	if state == "carried":
		position.y = 0
		_break()


func throw(dir: Vector3) -> void:
	state = "thrown"
	_dir = dir
	_t = 0.0
	_from = position


func smash() -> void:
	world.level.set_solid(_cell.x, _cell.y, false)
	_break()


func _process(dt: float) -> void:
	if state != "thrown":
		return
	dt = minf(dt, 0.05)
	_t += dt
	var k := _t / 0.5
	position = _from + _dir * 8.0 * k
	position.y = 1.75 * (1.0 - k * k) + 0.3
	rig.rotation.x += dt * 10.0
	for e in world.enemies.duplicate():
		if is_instance_valid(e) and e.hp > 0 and Vector2(e.position.x - position.x, e.position.z - position.z).length() < e.radius + 0.6:
			e.hurt(3, _dir)
			Sfx.play("hit")
			Game.shake(0.3)
			_break()
			return
	if k >= 1.0 or world.level.is_solid(int(position.x), int(position.z)):
		_break()


func _break() -> void:
	if state == "broken":
		return
	state = "broken"
	if id != "":
		world.dead[id] = true
	Sfx.play("smash")
	var col := Color(0.82, 0.48, 0.3) if kind == "pot" else Color(0.7, 0.7, 0.74)
	Fx.puff(world, Vector3(position.x, 0.3, position.z), col, 9, 4.0, 0.22)
	if kind == "pot" and randf() < 0.5:
		world.spawn_pickup("coin" if randf() < 0.8 else "heart", Vector3(position.x, 0, position.z))
	queue_free()
