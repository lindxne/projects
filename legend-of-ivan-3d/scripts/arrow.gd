class_name Arrow
extends Node3D
## Стрела скелета-лучника.

var world: World
var dir := Vector3(0, 0, 1)
var life := 2.5


func setup(w: World, pos: Vector3, d: Vector3) -> void:
	world = w
	position = pos
	dir = d.normalized()


func _ready() -> void:
	var rig := Chars.item("arrow")
	rig.rotation.y = atan2(dir.x, dir.z)
	add_child(rig)
	add_child(Chars.blob_shadow(0.25))


func _process(dt: float) -> void:
	dt = minf(dt, 0.05)
	life -= dt
	position += dir * 13.0 * dt
	var lv := world.level
	if life <= 0.0 or (lv.is_solid(int(position.x), int(position.z)) and lv.ground_at(position.x, position.z) != Level.G_WATER):
		Fx.puff(world, position + Vector3(0, 0.8, 0), Color(0.8, 0.7, 0.5), 3, 2.0, 0.12)
		queue_free()
		return
	var p: Player = world.player
	if p and p.position.distance_to(position) < 0.65:
		p.hurt(1, position - dir)
		queue_free()
