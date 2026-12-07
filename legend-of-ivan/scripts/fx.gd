class_name Fx
extends Sprite2D
## Plays a pixelfx sprite sheet (fx/<name>.png + .json, built by tools/fx/build.sh).

static var _cache := {}
static var _premult: CanvasItemMaterial

var info: Dictionary
var t := 0.0
var vel := Vector2.ZERO
var life := -1.0

static func sheet(fx_name: String) -> Dictionary:
	if not _cache.has(fx_name):
		var json: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://fx/%s.json" % fx_name))
		var m: Dictionary = json["meta"]["pixelfx"]
		_cache[fx_name] = {
			"tex": load("res://fx/%s.png" % fx_name), "cols": int(m["columns"]), "n": int(m["frames"]),
			"fps": float(m["fps"]), "loop": bool(m["loop"]),
			"size": Vector2(m["frameSize"][0], m["frameSize"][1]), "pivot": Vector2(m["pivot"][0], m["pivot"][1]),
		}
	return _cache[fx_name]

static func make(fx_name: String, flip := false) -> Fx:
	if _premult == null:
		_premult = CanvasItemMaterial.new()
		_premult.blend_mode = CanvasItemMaterial.BLEND_MODE_PREMULT_ALPHA
	var f := Fx.new()
	f.material = _premult  # pixelfx sheets are exported premultiplied
	f.info = sheet(fx_name)
	f.texture = f.info["tex"]
	f.hframes = f.info["cols"]
	f.vframes = ceili(f.info["n"] / float(f.info["cols"]))
	f.centered = false
	f.flip_h = flip
	var piv: Vector2 = f.info["pivot"]
	if flip:
		piv.x = f.info["size"].x - piv.x
	f.offset = -piv
	return f

func _process(delta: float) -> void:
	t += delta
	position += vel * delta
	if life >= 0.0 and t >= life:
		queue_free()
		return
	var i := int(t * info["fps"])
	if i >= info["n"]:
		if not info["loop"]:
			queue_free()
			return
		i %= info["n"]
	frame = i
