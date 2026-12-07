class_name Fx
extends RefCounted
## Эффекты: искры, листья, кольца ударной волны, дуга удара, пыль.

static var _ball: SphereMesh
static var _ring: ArrayMesh
static var _arc: ArrayMesh


static func _unshaded(col: Color, alpha := false) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.albedo_color = col
	m.cull_mode = BaseMaterial3D.CULL_DISABLED
	if alpha:
		m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	return m


static func _ok(world: Node) -> bool:
	return is_instance_valid(world) and world.is_inside_tree() and not world.headless


## Разлетающиеся шарики.
static func puff(world: Node, pos: Vector3, col: Color, n := 8, speed := 3.0, size := 0.16, up := 2.5) -> void:
	if not _ok(world):
		return
	if _ball == null:
		_ball = SphereMesh.new()
		_ball.radius = 0.5
		_ball.height = 1.0
		_ball.radial_segments = 8
		_ball.rings = 4
	var mat := _unshaded(col)
	for i in n:
		var mi := MeshInstance3D.new()
		mi.mesh = _ball
		mi.material_override = mat
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		mi.position = pos
		mi.scale = Vector3.ONE * size * randf_range(0.6, 1.3)
		world.add_child(mi)
		var a := randf() * TAU
		var d := Vector3(cos(a), 0, sin(a)) * speed * randf_range(0.3, 0.6)
		var t := mi.create_tween().set_parallel()
		var dur := randf_range(0.3, 0.55)
		t.tween_property(mi, "position", pos + d + Vector3(0, randf_range(0.2, 1.0) * up * 0.3, 0), dur).set_ease(Tween.EASE_OUT).set_trans(Tween.TRANS_QUAD)
		t.tween_property(mi, "scale", Vector3.ONE * 0.01, dur).set_ease(Tween.EASE_IN)
		t.chain().tween_callback(mi.queue_free)


static func leaves(world: Node, pos: Vector3, col: Color) -> void:
	puff(world, pos, col, 6, 3.5, 0.2, 4.0)
	puff(world, pos, col.lightened(0.3), 3, 2.5, 0.14, 4.0)


static func hit(world: Node, pos: Vector3) -> void:
	puff(world, pos, Color(1, 1, 0.7), 7, 5.0, 0.2, 2.0)
	ring(world, pos + Vector3(0, 0.4, 0), 1.3, Color(1, 1, 1, 0.9), 0.18, 0.2)


static func dust(world: Node, pos: Vector3) -> void:
	puff(world, pos + Vector3(0, 0.1, 0), Color(0.93, 0.88, 0.74), 3, 1.6, 0.2, 1.0)


## Плоское кольцо, расширяющееся до радиуса r.
static func ring(world: Node, pos: Vector3, r: float, col: Color, dur := 0.5, width := 0.5) -> void:
	if not _ok(world):
		return
	if _ring == null:
		var k := MeshKit.new()
		for i in 32:
			var a0 := TAU * i / 32.0
			var a1 := TAU * (i + 1) / 32.0
			k.quad(Vector3(cos(a0), 0, sin(a0)) * 0.8, Vector3(cos(a1), 0, sin(a1)) * 0.8, Vector3(cos(a1), 0, sin(a1)), Vector3(cos(a0), 0, sin(a0)), Color.WHITE, Vector3.UP)
		_ring = k.commit()
	var mi := MeshInstance3D.new()
	mi.mesh = _ring
	var mat := _unshaded(col, true)
	mi.material_override = mat
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	mi.position = Vector3(pos.x, maxf(pos.y, 0.08), pos.z)
	mi.scale = Vector3.ONE * 0.2
	world.add_child(mi)
	var t := mi.create_tween().set_parallel()
	t.tween_property(mi, "scale", Vector3(r, 1, r), dur).set_ease(Tween.EASE_OUT).set_trans(Tween.TRANS_QUAD)
	t.tween_property(mat, "albedo_color:a", 0.0, dur).set_ease(Tween.EASE_IN)
	t.chain().tween_callback(mi.queue_free)


## Светящаяся дуга взмаха вокруг parent: от угла a0 до a1 (вокруг Y), радиус r.
static func slash(world: Node, parent: Node3D, a0: float, a1: float, r: float, col := Color(1, 1, 0.85, 0.85)) -> void:
	if not _ok(world):
		return
	var k := MeshKit.new()
	var n := maxi(4, int(absf(a1 - a0) / 0.2))
	for i in n:
		var t0 := float(i) / n
		var t1 := float(i + 1) / n
		var b0 := lerpf(a0, a1, t0)
		var b1 := lerpf(a0, a1, t1)
		var w0 := r * (0.55 + 0.4 * (1.0 - t0))
		var w1 := r * (0.55 + 0.4 * (1.0 - t1))
		k.quad(Vector3(sin(b0), 0, cos(b0)) * w0, Vector3(sin(b1), 0, cos(b1)) * w1, Vector3(sin(b1), 0, cos(b1)) * r, Vector3(sin(b0), 0, cos(b0)) * r, Color.WHITE, Vector3.UP)
	var mi := MeshInstance3D.new()
	mi.mesh = k.commit()
	var mat := _unshaded(col, true)
	mi.material_override = mat
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	mi.position.y = 0.75
	parent.add_child(mi)
	var t := mi.create_tween()
	t.tween_property(mat, "albedo_color:a", 0.0, 0.22)
	t.tween_callback(mi.queue_free)
