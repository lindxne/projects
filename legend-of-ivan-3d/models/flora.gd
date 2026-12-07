class_name Flora
extends RefCounted
## Меши растительности для MultiMesh: деревья, кусты, трава, цветы, камни.

const LEAF := Color(0.2, 0.58, 0.22)
const LEAF_D := Color(0.07, 0.34, 0.2)
const BARK := Color(0.5, 0.33, 0.2)

static var _cache := {}


static func mesh(kind: String) -> ArrayMesh:
	if not _cache.has(kind):
		_cache[kind] = _make(kind)
	return _cache[kind]


static func _canopy(k: MeshKit, c: Vector3, r: float, top: Color, bottom: Color) -> void:
	k.ball(MeshKit.at(c), Vector3(r, r * 0.82, r), top, 6, 10, bottom)
	k.ball(MeshKit.at(c + Vector3(r * 0.55, -r * 0.25, r * 0.3)), Vector3(r, r * 0.8, r) * 0.62, top, 5, 8, bottom)
	k.ball(MeshKit.at(c + Vector3(-r * 0.5, -r * 0.3, -r * 0.35)), Vector3(r, r * 0.8, r) * 0.66, top, 5, 8, bottom)
	k.ball(MeshKit.at(c + Vector3(-r * 0.2, -r * 0.2, r * 0.6)), Vector3(r, r * 0.8, r) * 0.55, top, 5, 8, bottom)
	for i in 14:
		var a := i * 2.399
		var y := 0.75 - i * 0.085
		var d := Vector3(cos(a) * sqrt(1.0 - y * y), y * 0.82, sin(a) * sqrt(1.0 - y * y)) * r * 0.86
		k.ball(MeshKit.at(c + d), Vector3.ONE * r * 0.3, top.lightened(0.12), 3, 6, top)


const GLB := {"tree": ["tree", 1.0], "oak": ["tree", 1.6], "apple": ["tree", 0.62], "bush": ["bush", 1.3], "rock": ["rock", 1.0]}


static func glb_name(kind: String) -> String:
	return GLB[kind][0] if GLB.has(kind) and Glb.has(GLB[kind][0]) else ""


static func _make(kind: String) -> ArrayMesh:
	if glb_name(kind) != "":
		return Glb.mesh(GLB[kind][0], GLB[kind][1])
	var k := MeshKit.new()
	var o := MeshKit.at(Vector3.ZERO)
	match kind:
		"tree":
			k.cyl(o, 0.34, 0.26, 1.7, BARK.darkened(0.15), 8, false, BARK)
			_canopy(k, Vector3(0, 3.0, 0), 1.75, LEAF, LEAF_D)
		"oak":
			k.cyl(o, 0.6, 0.42, 2.4, BARK.darkened(0.2), 9, false, BARK)
			_canopy(k, Vector3(0, 4.6, 0), 2.9, Color(0.2, 0.55, 0.2), Color(0.06, 0.3, 0.17))
		"pine":
			k.cyl(o, 0.3, 0.2, 1.4, BARK.darkened(0.2), 7, false, BARK)
			var c0 := Color(0.12, 0.42, 0.26)
			var c1 := Color(0.24, 0.6, 0.34)
			k.cyl(MeshKit.at(Vector3(0, 1.0, 0)), 1.7, 0.5, 1.7, c0, 9, true, c1)
			k.cyl(MeshKit.at(Vector3(0, 2.3, 0)), 1.35, 0.35, 1.6, c0, 9, true, c1)
			k.cyl(MeshKit.at(Vector3(0, 3.5, 0)), 0.95, 0.02, 1.7, c0, 9, true, c1)
		"birch":
			k.cyl(o, 0.2, 0.14, 3.4, Color(0.95, 0.95, 0.9), 7, false)
			for i in 5:
				k.box(MeshKit.at(Vector3(0, 0.5 + i * 0.6, 0), i * 1.9), Vector3(0.36, 0.09, 0.2), Color(0.2, 0.2, 0.2))
			var c := Color(0.56, 0.84, 0.3)
			k.ball(MeshKit.at(Vector3(0, 4.3, 0)), Vector3(1.25, 1.7, 1.25), c, 6, 9, Color(0.3, 0.6, 0.25))
			k.ball(MeshKit.at(Vector3(0.6, 3.5, 0.3)), Vector3(0.85, 1.0, 0.85), c, 5, 8, Color(0.3, 0.6, 0.25))
			k.ball(MeshKit.at(Vector3(-0.6, 3.7, -0.3)), Vector3(0.8, 1.0, 0.8), c, 5, 8, Color(0.3, 0.6, 0.25))
		"apple":
			k.cyl(o, 0.2, 0.15, 1.2, BARK, 7, false)
			_canopy(k, Vector3(0, 2.1, 0), 1.25, Color(0.42, 0.78, 0.28), Color(0.22, 0.55, 0.24))
			for i in 9:
				var a := i * 2.4
				var y := 1.7 + (i % 3) * 0.4
				k.ball(MeshKit.at(Vector3(cos(a) * 1.15, y, sin(a) * 1.15)), Vector3.ONE * 0.16, Color(0.92, 0.16, 0.14), 4, 6)
		"bush":
			k.ball(MeshKit.at(Vector3(0, 0.5, 0)), Vector3(0.62, 0.58, 0.62), LEAF, 5, 9, LEAF_D)
			k.ball(MeshKit.at(Vector3(0.38, 0.36, 0.15)), Vector3.ONE * 0.4, LEAF, 4, 8, LEAF_D)
			k.ball(MeshKit.at(Vector3(-0.35, 0.34, -0.2)), Vector3.ONE * 0.42, LEAF, 4, 8, LEAF_D)
		"berry":
			k.ball(MeshKit.at(Vector3(0, 0.5, 0)), Vector3(0.62, 0.58, 0.62), Color(0.3, 0.62, 0.3), 5, 9, LEAF_D)
			for i in 8:
				var a := i * 2.4
				k.ball(MeshKit.at(Vector3(cos(a) * 0.55, 0.45 + (i % 3) * 0.18, sin(a) * 0.55)), Vector3.ONE * 0.1, Color(0.85, 0.12, 0.3), 3, 6)
		"tall":
			# пучок травы: широкие листья веером
			for i in 11:
				var a := i * 2.399
				var r := 0.05 + 0.1 * (i % 3)
				var base := Vector3(cos(a) * r, 0, sin(a) * r)
				var lean := Vector3(cos(a), 0, sin(a)) * (0.14 + 0.05 * (i % 4))
				var hgt := 0.8 + 0.16 * (i % 3)
				var side := Vector3(-sin(a), 0, cos(a)) * 0.11
				var c := Color(0.05, 0.42, 0.2).lerp(Color(0.2, 0.66, 0.22), (i % 4) / 3.0)
				var mid := base + lean * 0.45 + Vector3(0, hgt * 0.55, 0)
				var tip := base + lean + Vector3(0, hgt, 0)
				k.quad(base - side, base + side, mid + side * 0.8, mid - side * 0.8, c, lean + Vector3(0, 0.3, 0))
				k.tri(mid - side * 0.8, mid + side * 0.8, tip, c, lean + Vector3(0, 0.3, 0))
		"reed":
			for i in 6:
				var a := i * 2.399
				var p := Vector3(cos(a), 0, sin(a)) * 0.22
				k.cyl(MeshKit.at(p), 0.025, 0.02, 1.25 + 0.1 * (i % 3), Color(0.45, 0.66, 0.3), 4, false)
				if i % 2 == 0:
					k.cyl(MeshKit.at(p + Vector3(0, 1.05, 0)), 0.055, 0.055, 0.3, Color(0.42, 0.26, 0.14), 5)
		"flower0", "flower1", "flower2", "flower3":
			var pal := [Color(0.95, 0.25, 0.25), Color(1.0, 0.85, 0.2), Color(1, 1, 1), Color(0.95, 0.5, 0.85)]
			var c: Color = pal[int(kind.right(1))]
			for i in 3:
				var a := i * 2.1 + 0.4
				var p := Vector3(cos(a), 0, sin(a)) * 0.2
				var hgt := 0.3 + 0.08 * i
				k.cyl(MeshKit.at(p), 0.02, 0.02, hgt, Color(0.25, 0.6, 0.22), 4, false)
				k.ball(MeshKit.at(p + Vector3(0, hgt, 0)), Vector3(0.11, 0.07, 0.11), c, 4, 7)
				k.ball(MeshKit.at(p + Vector3(0, hgt + 0.04, 0)), Vector3.ONE * 0.045, Color(1, 0.8, 0.1), 3, 5)
		"sunflower":
			k.cyl(o, 0.04, 0.035, 1.5, Color(0.3, 0.6, 0.2), 5, false)
			k.ball(MeshKit.at(Vector3(0.14, 0.7, 0)), Vector3(0.2, 0.03, 0.11), LEAF, 3, 6)
			k.ball(MeshKit.at(Vector3(-0.14, 1.0, 0)), Vector3(0.2, 0.03, 0.11), LEAF, 3, 6)
			k.ball(MeshKit.at(Vector3(0, 1.55, 0.04)), Vector3(0.3, 0.3, 0.06), Color(1.0, 0.82, 0.1), 4, 10)
			k.ball(MeshKit.at(Vector3(0, 1.55, 0.09)), Vector3(0.15, 0.15, 0.05), Color(0.4, 0.24, 0.1), 3, 8)
		"rock":
			k.ball(MeshKit.at(Vector3(0, 0.26, 0)), Vector3(0.55, 0.4, 0.46), Color(0.72, 0.72, 0.74), 4, 7, Color(0.5, 0.5, 0.55))
			k.ball(MeshKit.at(Vector3(0.4, 0.16, 0.2)), Vector3(0.28, 0.2, 0.25), Color(0.66, 0.66, 0.7), 3, 6, Color(0.5, 0.5, 0.55))
		"stump":
			k.cyl(o, 0.42, 0.36, 0.45, BARK.darkened(0.1), 9, true, Color(0.85, 0.7, 0.45))
	return k.commit()
