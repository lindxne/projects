class_name Chars
extends RefCounted
## Процедурные персонажи-«чиби»: Иван, жители, слизни, гоблины, скелеты, Король Слизней, предметы.
## Все смотрят вдоль локальной +Z. Части тела — отдельные узлы, чтобы их можно было анимировать.

const SKIN := Color(1.0, 0.82, 0.68)
static var _mat: ShaderMaterial
static var _mat_gloss: ShaderMaterial


static func mat(gloss := false) -> ShaderMaterial:
	if _mat == null:
		_mat = ShaderMaterial.new()
		_mat.shader = load("res://shaders/toon_clay.gdshader")
		_mat.set_shader_parameter("roughness", 0.45)
		_mat.set_shader_parameter("rim", 0.5)
		_mat_gloss = _mat.duplicate()
		_mat_gloss.set_shader_parameter("roughness", 0.12)
		_mat_gloss.set_shader_parameter("rim", 0.9)
	return _mat_gloss if gloss else _mat


## Узел-шарнир с мешем, собранным функцией build(kit).
static func part(parent: Node3D, pname: String, pos: Vector3, build: Callable, gloss := false) -> Node3D:
	var pivot := Node3D.new()
	pivot.name = pname
	pivot.position = pos
	var k := MeshKit.new()
	build.call(k)
	var mi := MeshInstance3D.new()
	mi.mesh = k.commit()
	mi.material_override = mat(gloss)
	pivot.add_child(mi)
	parent.add_child(pivot)
	return pivot


static func set_flash(rig: Node, v: float) -> void:
	for c in rig.find_children("*", "MeshInstance3D", true, false):
		(c as MeshInstance3D).set_instance_shader_parameter("flash", v)


static func set_tint(rig: Node, c: Color) -> void:
	for m in rig.find_children("*", "MeshInstance3D", true, false):
		(m as MeshInstance3D).set_instance_shader_parameter("tint", c)


static func _eyes(k: MeshKit, y: float, z: float, dx := 0.15, r := 0.065) -> void:
	for sx in [-dx, dx]:
		k.ball(MeshKit.at(Vector3(sx, y, z)), Vector3(r, r * 1.35, r * 0.6), Color(0.08, 0.06, 0.08), 4, 6)
		k.ball(MeshKit.at(Vector3(sx + r * 0.3, y + r * 0.5, z + r * 0.45)), Vector3.ONE * r * 0.35, Color.WHITE, 3, 5)


## Человечек. o: skin, hair, style (short|long|bald|bun|cap|scarf), top, bottom, shoes, beard, skirt, hood, ears.
static func human(o := {}) -> Node3D:
	var rig := Node3D.new()
	var skin: Color = o.get("skin", SKIN)
	var hair: Color = o.get("hair", Color(0.42, 0.26, 0.14))
	var top: Color = o.get("top", Color(0.2, 0.4, 0.85))
	var bottom: Color = o.get("bottom", Color(0.25, 0.35, 0.6))
	var shoes: Color = o.get("shoes", Color.WHITE)
	var style: String = o.get("style", "short")
	var thin: float = o.get("thin", 1.0)
	for s in [["leg_l", 0.14], ["leg_r", -0.14]]:
		part(rig, s[0], Vector3(s[1], 0.42, 0), func(k: MeshKit):
			k.box(MeshKit.at(Vector3(0, -0.17, 0)), Vector3(0.2 * thin, 0.36, 0.22 * thin), bottom, 0.07)
			k.box(MeshKit.at(Vector3(0, -0.35, 0.05)), Vector3(0.23, 0.15, 0.36), shoes, 0.06))
	part(rig, "body", Vector3(0, 0.4, 0), func(k: MeshKit):
		if o.get("skirt", false):
			k.cyl(MeshKit.at(Vector3(0, -0.2, 0)), 0.42, 0.26, 0.42, bottom, 10, true)
		k.box(MeshKit.at(Vector3(0, 0.27, 0)), Vector3(0.58 * thin, 0.56, 0.4 * thin), top, 0.16)
		if o.get("hood", false):
			k.ball(MeshKit.at(Vector3(0, 0.5, -0.2)), Vector3(0.27, 0.2, 0.17), top.darkened(0.12), 4, 8)
			k.box(MeshKit.at(Vector3(0, 0.16, 0.2)), Vector3(0.34, 0.16, 0.06), top.darkened(0.12), 0.03)
			for sx in [-0.06, 0.06]:
				k.cyl(MeshKit.at(Vector3(sx, 0.3, 0.21)), 0.015, 0.015, 0.2, Color.WHITE, 4, false)
		if o.get("apron", false):
			k.box(MeshKit.at(Vector3(0, 0.2, 0.2)), Vector3(0.4, 0.5, 0.05), Color.WHITE, 0.02))
	for s in [["arm_l", 0.36], ["arm_r", -0.36]]:
		part(rig, s[0], Vector3(s[1] * thin, 0.9, 0), func(k: MeshKit):
			k.box(MeshKit.at(Vector3(0, -0.17, 0)), Vector3(0.17, 0.4, 0.19), top, 0.07)
			k.ball(MeshKit.at(Vector3(0, -0.4, 0)), Vector3.ONE * 0.105, skin, 4, 7))
	part(rig, "head", Vector3(0, 1.0, 0), func(k: MeshKit):
		k.ball(MeshKit.at(Vector3(0, 0.34, 0)), Vector3(0.4, 0.37, 0.38), skin, 8, 12)
		_eyes(k, 0.33, 0.35)
		if o.get("blush", true):
			for sx in [-0.25, 0.25]:
				k.ball(MeshKit.at(Vector3(sx, 0.22, 0.3)), Vector3(0.07, 0.04, 0.03), Color(1.0, 0.6, 0.55), 3, 6)
		if o.get("ears", false):
			for sx in [-1.0, 1.0]:
				k.cyl(Transform3D(Basis(Vector3.FORWARD, sx * 1.2), Vector3(sx * 0.36, 0.36, 0)), 0.1, 0.0, 0.3, skin, 5)
		else:
			for sx in [-0.39, 0.39]:
				k.ball(MeshKit.at(Vector3(sx, 0.32, 0)), Vector3(0.06, 0.09, 0.07), skin, 3, 6)
		match style:
			"short":
				k.ball(MeshKit.at(Vector3(0, 0.44, -0.04)), Vector3(0.43, 0.32, 0.41), hair, 6, 12)
				k.ball(MeshKit.at(Vector3(0.1, 0.58, 0.26)), Vector3(0.26, 0.11, 0.16), hair, 4, 8)
				k.ball(MeshKit.at(Vector3(-0.16, 0.56, 0.24)), Vector3(0.2, 0.1, 0.16), hair, 4, 8)
			"long":
				k.ball(MeshKit.at(Vector3(0, 0.42, -0.05)), Vector3(0.44, 0.34, 0.42), hair, 6, 12)
				k.box(MeshKit.at(Vector3(0, 0.12, -0.24)), Vector3(0.7, 0.6, 0.22), hair, 0.1)
				k.ball(MeshKit.at(Vector3(0, 0.58, 0.25)), Vector3(0.3, 0.1, 0.15), hair, 4, 8)
			"bun":
				k.ball(MeshKit.at(Vector3(0, 0.44, -0.05)), Vector3(0.43, 0.32, 0.41), hair, 6, 12)
				k.ball(MeshKit.at(Vector3(0, 0.78, -0.1)), Vector3.ONE * 0.16, hair, 4, 8)
			"cap":
				k.ball(MeshKit.at(Vector3(0, 0.46, -0.03)), Vector3(0.43, 0.3, 0.41), o.get("hat", Color(0.8, 0.2, 0.2)), 6, 12)
				k.box(MeshKit.at(Vector3(0, 0.5, 0.38)), Vector3(0.44, 0.05, 0.3), o.get("hat", Color(0.8, 0.2, 0.2)), 0.02)
			"scarf":
				var hc: Color = o.get("hat", Color(0.85, 0.3, 0.35))
				k.ball(MeshKit.at(Vector3(0, 0.4, -0.05)), Vector3(0.45, 0.38, 0.43), hc, 6, 12)
				k.ball(MeshKit.at(Vector3(0, 0.02, 0.26)), Vector3(0.12, 0.09, 0.08), hc, 3, 6)
			"bald":
				k.ball(MeshKit.at(Vector3(0, 0.36, -0.12)), Vector3(0.41, 0.26, 0.32), hair, 5, 10)
		if o.get("beard", false):
			k.ball(MeshKit.at(Vector3(0, 0.1, 0.24)), Vector3(0.27, 0.27, 0.16), o.get("beard_col", Color(0.95, 0.95, 0.95)), 5, 9)
			k.ball(MeshKit.at(Vector3(0, 0.22, 0.36)), Vector3(0.2, 0.05, 0.05), o.get("beard_col", Color(0.95, 0.95, 0.95)), 3, 6))
	return rig


static func ivan() -> Node3D:
	var rig := human({"hair": Color(0.45, 0.27, 0.14), "top": Color(0.16, 0.38, 0.86), "bottom": Color(0.27, 0.4, 0.66), "shoes": Color.WHITE, "hood": true})
	# микрофон: длинный, как меч
	var mic := part(rig, "mic", Vector3(-0.42, 0.55, 0.1), func(k: MeshKit):
		var along := Basis(Vector3.RIGHT, PI * 0.5)
		k.cyl(Transform3D(along, Vector3(0, 0, -0.1)), 0.05, 0.065, 0.85, Color(0.16, 0.16, 0.2), 8)
		k.cyl(Transform3D(along, Vector3(0, 0, 0.72)), 0.09, 0.09, 0.07, Color(0.75, 0.75, 0.8), 8)
		k.ball(MeshKit.at(Vector3(0, 0, 0.95)), Vector3(0.2, 0.2, 0.22), Color(0.82, 0.84, 0.9), 6, 10, Color(0.55, 0.57, 0.65)), true)
	mic.visible = false
	# щит: крышка от кастрюли
	var sh := part(rig, "shield", Vector3(0, 0.75, -0.3), func(k: MeshKit):
		var face := Basis(Vector3.RIGHT, PI * 0.5)
		k.cyl(Transform3D(face, Vector3(0, 0, 0)), 0.44, 0.4, 0.07, Color(0.75, 0.78, 0.85), 14, true, Color(0.9, 0.92, 0.96))
		k.ball(MeshKit.at(Vector3(0, 0, 0.11)), Vector3(0.09, 0.09, 0.07), Color(0.2, 0.2, 0.22), 4, 7), true)
	sh.visible = false
	return rig


static func villager(look: int, name := "") -> Node3D:
	var tops := [Color(0.9, 0.3, 0.3), Color(0.95, 0.75, 0.2), Color(0.3, 0.7, 0.45), Color(0.6, 0.4, 0.8), Color(0.95, 0.55, 0.3), Color(0.3, 0.65, 0.85), Color(0.95, 0.95, 0.95), Color(0.9, 0.45, 0.65)]
	var hairs := [Color(0.25, 0.16, 0.1), Color(0.6, 0.4, 0.2), Color(0.9, 0.75, 0.35), Color(0.75, 0.75, 0.78), Color(0.55, 0.2, 0.12), Color(0.1, 0.1, 0.12)]
	var bottoms := [Color(0.3, 0.3, 0.38), Color(0.25, 0.35, 0.6), Color(0.45, 0.32, 0.22), Color(0.6, 0.2, 0.3), Color(0.2, 0.45, 0.4)]
	var female := name.ends_with("ша") or name.ends_with("ца") or name.begins_with("Баб") or name.begins_with("Тётка") or name.begins_with("Девушка") or name.begins_with("Официантка") or name.begins_with("Дежурная")
	var old := name.begins_with("Баб") or name.begins_with("Дед") or name.begins_with("Батюшка")
	var o := {"top": tops[look % tops.size()], "hair": hairs[(look >> 3) % hairs.size()], "bottom": bottoms[(look >> 6) % bottoms.size()],
		"shoes": Color(0.3, 0.22, 0.2) if (look >> 9) % 2 else Color(0.95, 0.95, 0.95)}
	if female:
		o.style = "scarf" if old else ["long", "bun", "long"][(look >> 10) % 3]
		o.skirt = true
		o.hat = tops[(look >> 12) % tops.size()]
		if name.contains("Официантка") or name.contains("Продавщица") or name.contains("Аптекарша"):
			o.apron = true
	else:
		o.style = ["short", "cap", "bald", "short"][(look >> 10) % 4]
		o.hat = tops[(look >> 12) % tops.size()]
		if old:
			o.beard = true
			o.hair = Color(0.85, 0.85, 0.87)
	if name == "Батюшка":
		o.top = Color(0.12, 0.12, 0.14)
		o.bottom = Color(0.12, 0.12, 0.14)
		o.skirt = true
		o.style = "bald"
		o.beard_col = Color(0.3, 0.25, 0.2)
	if name == "Фельдшер":
		o.top = Color.WHITE
	return human(o)


static func oldman() -> Node3D:
	return human({"style": "bald", "hair": Color(0.92, 0.92, 0.94), "beard": true, "top": Color(0.62, 0.3, 0.25), "bottom": Color(0.36, 0.3, 0.26), "shoes": Color(0.25, 0.2, 0.18)})


static func goblin() -> Node3D:
	var g := Color(0.5, 0.76, 0.3)
	var rig := human({"skin": g, "style": "none", "ears": true, "top": Color(0.55, 0.38, 0.22), "bottom": g, "shoes": Color(0.4, 0.28, 0.18), "blush": false})
	part(rig, "weapon", Vector3(-0.4, 0.6, 0.1), func(k: MeshKit):
		var along := Basis(Vector3.RIGHT, PI * 0.5)
		k.cyl(Transform3D(along, Vector3(0, 0, -0.5)), 0.035, 0.035, 1.9, Color(0.55, 0.38, 0.22), 6)
		k.cyl(Transform3D(along, Vector3(0, 0, 1.4)), 0.1, 0.0, 0.4, Color(0.85, 0.87, 0.92), 6))
	return rig


static func skeleton() -> Node3D:
	var b := Color(0.94, 0.93, 0.86)
	var rig := human({"skin": b, "style": "none", "top": b.darkened(0.08), "bottom": b.darkened(0.12), "shoes": b, "thin": 0.72, "blush": false})
	part(rig, "weapon", Vector3(-0.42, 0.7, 0.3), func(k: MeshKit):
		for i in 7:
			var a := (i - 3) * 0.33
			k.box(Transform3D(Basis(Vector3.RIGHT, -a), Vector3(0, sin(a) * 0.62, 0.3 * cos(a) - 0.2)), Vector3(0.06, 0.24, 0.06), Color(0.55, 0.36, 0.2), 0.02)
		k.box(MeshKit.at(Vector3(0, 0, -0.03)), Vector3(0.015, 1.06, 0.015), Color.WHITE))
	return rig


static func slime(col := Color(0.36, 0.82, 0.36), king := false) -> Node3D:
	var rig := Node3D.new()
	part(rig, "body", Vector3.ZERO, func(k: MeshKit):
		k.ball(MeshKit.at(Vector3(0, 0.36, 0)), Vector3(0.55, 0.42, 0.55), col.lightened(0.12), 8, 14, col.darkened(0.25))
		k.ball(MeshKit.at(Vector3(-0.18, 0.6, 0.12)), Vector3(0.14, 0.07, 0.1), Color(1, 1, 1), 3, 6)
		_eyes(k, 0.4, 0.47, 0.17, 0.085)
		if king:
			var gold := Color(1.0, 0.82, 0.2)
			k.cyl(MeshKit.at(Vector3(0, 0.7, 0)), 0.27, 0.3, 0.14, gold, 10, true)
			for i in 5:
				var a := TAU * i / 5.0
				k.cyl(MeshKit.at(Vector3(cos(a) * 0.25, 0.82, sin(a) * 0.25)), 0.07, 0.0, 0.2, gold, 5)
				k.ball(MeshKit.at(Vector3(cos(a) * 0.25, 1.03, sin(a) * 0.25)), Vector3.ONE * 0.04, Color(0.9, 0.2, 0.25), 3, 5)
			# сердитые брови
			for sx in [-1.0, 1.0]:
				k.box(Transform3D(Basis(Vector3.BACK, sx * 0.5), Vector3(sx * 0.17, 0.54, 0.46)), Vector3(0.2, 0.05, 0.05), Color(0.1, 0.25, 0.1)), true)
	return rig


static func item(kind: String) -> Node3D:
	var rig := Node3D.new()
	match kind:
		"coin":
			part(rig, "body", Vector3(0, 0.5, 0), func(k: MeshKit):
				var face := Basis(Vector3.RIGHT, PI * 0.5)
				k.cyl(Transform3D(face, Vector3(0, 0, -0.04)), 0.26, 0.26, 0.08, Color(1.0, 0.8, 0.15), 12, true, Color(1.0, 0.88, 0.3))
				k.cyl(Transform3D(face, Vector3(0, 0, -0.05)), 0.17, 0.17, 0.1, Color(1.0, 0.92, 0.45), 10), true)
		"heart":
			part(rig, "body", Vector3(0, 0.5, 0), func(k: MeshKit):
				var red := Color(0.95, 0.16, 0.22)
				k.ball(MeshKit.at(Vector3(-0.13, 0.08, 0)), Vector3(0.18, 0.18, 0.12), red, 5, 8)
				k.ball(MeshKit.at(Vector3(0.13, 0.08, 0)), Vector3(0.18, 0.18, 0.12), red, 5, 8)
				k.cyl(Transform3D(Basis(Vector3.RIGHT, PI) * Basis.from_scale(Vector3(1, 1, 0.42)), Vector3(0, 0.06, 0)), 0.29, 0.0, 0.36, red, 8)
				k.ball(MeshKit.at(Vector3(-0.17, 0.15, 0.1)), Vector3(0.05, 0.04, 0.03), Color.WHITE, 3, 5), true)
		"pot":
			part(rig, "body", Vector3.ZERO, func(k: MeshKit):
				var c := Color(0.82, 0.48, 0.3)
				k.ball(MeshKit.at(Vector3(0, 0.34, 0)), Vector3(0.4, 0.36, 0.4), c, 6, 10, c.darkened(0.2))
				k.cyl(MeshKit.at(Vector3(0, 0.6, 0)), 0.24, 0.3, 0.16, c.lightened(0.1), 10, true, Color(0.25, 0.14, 0.1)))
		"rock":
			part(rig, "body", Vector3.ZERO, func(k: MeshKit):
				k.ball(MeshKit.at(Vector3(0, 0.33, 0)), Vector3(0.46, 0.36, 0.42), Color(0.74, 0.74, 0.78), 5, 8, Color(0.5, 0.5, 0.56)))
		"arrow":
			part(rig, "body", Vector3(0, 0.8, 0), func(k: MeshKit):
				var along := Basis(Vector3.RIGHT, PI * 0.5)
				k.cyl(Transform3D(along, Vector3(0, 0, -0.45)), 0.03, 0.03, 0.9, Color(0.6, 0.42, 0.25), 5)
				k.cyl(Transform3D(along, Vector3(0, 0, 0.45)), 0.08, 0.0, 0.22, Color(0.85, 0.87, 0.92), 5)
				k.box(MeshKit.at(Vector3(0, 0, -0.4)), Vector3(0.16, 0.02, 0.2), Color(0.9, 0.3, 0.3)))
	return rig


static func blob_shadow(r: float) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var q := QuadMesh.new()
	q.size = Vector2(r * 2, r * 2)
	q.orientation = PlaneMesh.FACE_Y
	mi.mesh = q
	var m := ShaderMaterial.new()
	m.shader = load("res://shaders/blob_shadow.gdshader")
	mi.material_override = m
	mi.position.y = 0.03
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return mi
