class_name Pickup
extends Node3D
## Монета или сердечко. Крутится, прыгает в руки, если подойти.

var world: World
var kind := "coin"
var id := ""
var rig: Node3D
var age := 0.0
var _vy := 0.0


func setup(w: World, k: String, pos: Vector3, pid: String) -> void:
	world = w
	kind = k
	id = pid
	position = Vector3(pos.x, 0, pos.z)
	if pid == "":
		_vy = 6.0
		position += Vector3(randf_range(-0.4, 0.4), 0, randf_range(-0.4, 0.4))


func _ready() -> void:
	rig = Chars.item(kind)
	add_child(rig)
	add_child(Chars.blob_shadow(0.3))


func _process(dt: float) -> void:
	dt = minf(dt, 0.05)
	age += dt
	rig.rotation.y += dt * 3.0
	if _vy != 0.0 or rig.position.y > 0.0:
		_vy -= 22.0 * dt
		rig.position.y = maxf(0.0, rig.position.y + _vy * dt)
		if rig.position.y <= 0.0:
			_vy = 0.0
	else:
		rig.position.y = 0.0
		rig.get_node("body").position.y = 0.5 + sin(age * 3.0) * 0.08
	if id == "" and age > 14.0:
		rig.visible = int(age * 8.0) % 2 == 0
		if age > 17.0:
			queue_free()
			return
	var p: Player = world.player
	if p == null or p.state == "dead" or age < 0.3:
		return
	var d := p.position - position
	d.y = 0
	if d.length() < 1.9:
		position += d.normalized() * 9.0 * dt
	if d.length() < 0.8:
		if kind == "coin":
			Game.add_coins(1)
			Sfx.play("coin")
			Fx.puff(world, position + Vector3(0, 0.6, 0), Color(1, 0.9, 0.3), 5, 2.5, 0.12)
		else:
			Game.heal(2)
			Sfx.play("heart")
			Fx.puff(world, position + Vector3(0, 0.6, 0), Color(1, 0.4, 0.5), 6, 2.5, 0.14)
		if id != "":
			Game.collected[id] = true
		queue_free()
