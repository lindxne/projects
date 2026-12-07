class_name Glb
extends RefCounted
## Готовые модели из models/glb/*.glb: меш (с запечённым масштабом) и текстура цвета.

const DIR := "res://models/glb/"

static var _src := {}
static var _meshes := {}


static func has(name: String) -> bool:
	return _load(name) != null


static func texture(name: String) -> Texture2D:
	var s = _load(name)
	return s.tex if s != null else null


static func mesh(name: String, scale := 1.0) -> ArrayMesh:
	var key := "%s@%s" % [name, scale]
	if not _meshes.has(key):
		var s = _load(name)
		var arr: Array = s.arrays.duplicate()
		var v: PackedVector3Array = arr[Mesh.ARRAY_VERTEX]
		var m: Transform3D = s.xf.scaled(Vector3.ONE * scale)
		for i in v.size():
			v[i] = m * v[i]
		arr[Mesh.ARRAY_VERTEX] = v
		arr[Mesh.ARRAY_TANGENT] = null
		var am := ArrayMesh.new()
		am.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arr)
		_meshes[key] = am
	return _meshes[key]


static func _load(name: String):
	if _src.has(name):
		return _src[name]
	_src[name] = null
	var path := DIR + name + ".model"
	if not FileAccess.file_exists(path):
		return null
	var doc := GLTFDocument.new()
	var st := GLTFState.new()
	if doc.append_from_buffer(FileAccess.get_file_as_bytes(path), "", st) != OK:
		return null
	var scene := doc.generate_scene(st)
	var mis := scene.find_children("*", "MeshInstance3D", true, false)
	if not mis.is_empty():
		var mi: MeshInstance3D = mis[0]
		var xf := mi.transform
		var p := mi.get_parent()
		while p != null and p != scene:
			xf = (p as Node3D).transform * xf
			p = p.get_parent()
		var tex: Texture2D = null
		var mat := mi.mesh.surface_get_material(0) as BaseMaterial3D
		if mat != null:
			tex = mat.albedo_texture
		_src[name] = {"arrays": mi.mesh.surface_get_arrays(0), "xf": xf, "tex": tex}
	scene.free()
	return _src[name]
