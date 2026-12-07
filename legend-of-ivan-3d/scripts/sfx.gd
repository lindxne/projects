extends Node
## Автозагрузка: звуки и музыка. Всё синтезируется на лету; свои записи можно положить в sounds/.

const RATE := 22050
var sounds := {}
var music := {}
var hits: Array = []          # свои записи удара: hit.*, hit1.*, hit2.* ... играют случайно
var players: Array[AudioStreamPlayer] = []
var music_player: AudioStreamPlayer
var current_music := ""


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	for bus in ["Music", "SFX"]:
		if AudioServer.get_bus_index(bus) < 0:
			AudioServer.add_bus()
			AudioServer.set_bus_name(AudioServer.bus_count - 1, bus)
			AudioServer.set_bus_send(AudioServer.bus_count - 1, "Master")
	for i in 10:
		var p := AudioStreamPlayer.new()
		p.bus = "SFX"
		p.volume_db = -5.0
		add_child(p)
		players.append(p)
	music_player = AudioStreamPlayer.new()
	music_player.bus = "Music"
	music_player.volume_db = -11.0
	add_child(music_player)
	apply_volume()
	if Game.smoke:
		return
	sounds["swing"] = _tone(900, 250, 0.11, "saw", 0.2)
	sounds["spin"] = _tone(300, 1100, 0.4, "saw", 0.2)
	sounds["charged"] = _seq([[1319, 0.05], [1760, 0.1]], "tri", 0.3)
	sounds["hit"] = _tone(320, 70, 0.12, "square", 0.3)
	sounds["cut"] = _tone(2400, 900, 0.07, "noise", 0.16)
	sounds["block"] = _tone(1500, 700, 0.09, "square", 0.2)
	sounds["roll"] = _tone(300, 120, 0.2, "noise", 0.18)
	sounds["lift"] = _tone(300, 600, 0.1, "tri", 0.3)
	sounds["throw"] = _tone(700, 300, 0.14, "tri", 0.3)
	sounds["smash"] = _tone(1800, 200, 0.22, "noise", 0.3)
	sounds["lunge"] = _tone(500, 900, 0.12, "saw", 0.16)
	sounds["jump"] = _tone(180, 520, 0.3, "tri", 0.35)
	sounds["hurt"] = _tone(520, 90, 0.28, "square", 0.3)
	sounds["coin"] = _seq([[988, 0.06], [1319, 0.14]], "square", 0.18)
	sounds["heart"] = _seq([[660, 0.06], [880, 0.06], [1175, 0.1]], "tri", 0.4)
	sounds["item"] = _seq([[523, 0.12], [659, 0.12], [784, 0.12], [1047, 0.5]], "square", 0.22)
	sounds["victory"] = _seq([[523, 0.14], [659, 0.14], [784, 0.14], [1047, 0.28], [784, 0.14], [1047, 0.7]], "square", 0.22)
	sounds["enemy_die"] = _tone(500, 40, 0.25, "noise", 0.3)
	sounds["shoot"] = _tone(1300, 500, 0.08, "square", 0.12)
	sounds["roar"] = _tone(140, 40, 0.9, "saw", 0.4)
	sounds["boss_die"] = _tone(400, 25, 1.6, "noise", 0.45)
	sounds["text"] = _tone(1500, 1500, 0.015, "square", 0.05)
	sounds["select"] = _tone(700, 1000, 0.06, "square", 0.18)
	sounds["gameover"] = _seq([[392, 0.2], [330, 0.2], [262, 0.2], [196, 0.6]], "square", 0.25)
	sounds["thud"] = _tone(90, 30, 0.3, "noise", 0.45)
	_build_music()
	music["title"] = music["overworld"]
	_load_custom()


func apply_volume() -> void:
	for pair in [["Music", Game.music_volume], ["SFX", Game.sfx_volume]]:
		var i := AudioServer.get_bus_index(pair[0])
		AudioServer.set_bus_volume_db(i, linear_to_db(maxf(pair[1], 0.0001)))
		AudioServer.set_bus_mute(i, pair[1] <= 0.001)


## Свои записи заменяют встроенные: sounds/<имя>.ogg|mp3|wav в res://sounds
## или в папке sounds рядом с exe. music.* — музыка мира, boss.* — босс,
## hit.* (и hit1.*, hit2.* ...) — звук удара микрофоном.
func _load_custom() -> void:
	var dirs := ["res://sounds", OS.get_executable_path().get_base_dir().path_join("sounds")]
	var names := {"music": "overworld", "title": "title", "boss": "boss"}
	for d in dirs:
		for base in names:
			var st := _find(d, base)
			if st:
				_set_loop(st)
				music[names[base]] = st
				if base == "music" and not music.has("_title_custom"):
					music["title"] = st
				if base == "title":
					music["_title_custom"] = st
		for base in ["hit", "hit1", "hit2", "hit3", "hit4", "hit5", "hit6", "hit7", "hit8", "hit9"]:
			var st := _find(d, base)
			if st:
				hits.append(st)


func _find(dir: String, base: String) -> AudioStream:
	for ext in ["ogg", "mp3", "wav"]:
		var st := _load_stream("%s/%s.%s" % [dir, base, ext], ext)
		if st:
			return st
	return null


func _load_stream(path: String, ext: String) -> AudioStream:
	if path.begins_with("res://"):
		return load(path) as AudioStream if ResourceLoader.exists(path) else null
	if not FileAccess.file_exists(path):
		return null
	match ext:
		"ogg":
			return AudioStreamOggVorbis.load_from_file(path)
		"mp3":
			var s := AudioStreamMP3.new()
			s.data = FileAccess.get_file_as_bytes(path)
			return s
		"wav":
			return _load_wav(FileAccess.get_file_as_bytes(path))
	return null

func _set_loop(st: AudioStream) -> void:
	if st is AudioStreamOggVorbis or st is AudioStreamMP3:
		st.loop = true
	elif st is AudioStreamWAV:
		var wav := st as AudioStreamWAV
		var frame := (2 if wav.format == AudioStreamWAV.FORMAT_16_BITS else 1) * (2 if wav.stereo else 1)
		wav.loop_mode = AudioStreamWAV.LOOP_FORWARD
		wav.loop_begin = 0
		wav.loop_end = wav.data.size() / frame

## Minimal RIFF/WAVE reader: PCM 8/16/24/32-bit and 32-bit float, mono or stereo.
func _load_wav(bytes: PackedByteArray) -> AudioStreamWAV:
	if bytes.size() < 44 or bytes.slice(0, 4).get_string_from_ascii() != "RIFF":
		return null
	var pos := 12
	var fmt := 0
	var channels := 0
	var rate := 0
	var bits := 0
	var data := PackedByteArray()
	while pos + 8 <= bytes.size():
		var id := bytes.slice(pos, pos + 4).get_string_from_ascii()
		var size := bytes.decode_u32(pos + 4)
		var body := pos + 8
		if id == "fmt ":
			fmt = bytes.decode_u16(body)
			channels = bytes.decode_u16(body + 2)
			rate = bytes.decode_u32(body + 4)
			bits = bytes.decode_u16(body + 14)
			if fmt == 0xFFFE and size >= 26:
				fmt = bytes.decode_u16(body + 24)
		elif id == "data":
			data = bytes.slice(body, mini(body + size, bytes.size()))
		pos = body + size + (size & 1)
	if data.is_empty() or channels < 1 or channels > 2 or not (fmt == 1 or fmt == 3):
		return null
	var out := PackedByteArray()
	var step := bits / 8
	var n := data.size() / step
	out.resize(n * 2)
	for i in n:
		var o := i * step
		var v: int
		match bits:
			8: v = (data[o] - 128) << 8
			16: v = data.decode_s16(o)
			24: v = (data[o + 1] | (data[o + 2] << 8)) - (65536 if data[o + 2] >= 128 else 0)
			32: v = int(clampf(data.decode_float(o), -1.0, 1.0) * 32767.0) if fmt != 1 else data.decode_s32(o) >> 16
			_: return null
		out.encode_s16(i * 2, v)
	var s := AudioStreamWAV.new()
	s.format = AudioStreamWAV.FORMAT_16_BITS
	s.mix_rate = rate
	s.stereo = channels == 2
	s.data = out
	return s

func play(sound_name: String) -> void:
	if not sounds.has(sound_name):
		return
	var st: AudioStream = sounds[sound_name]
	if sound_name == "hit" and not hits.is_empty():
		st = hits.pick_random()
	var p := players[0]
	for candidate in players:
		if not candidate.playing:
			p = candidate
			break
	p.stream = st
	p.pitch_scale = 1.0 if st in hits else randf_range(0.94, 1.06)
	p.play()

func play_music(track: String) -> void:
	if track == current_music and music_player.playing:
		return
	current_music = track
	if not music.has(track):
		return
	music_player.stream = music[track]
	music_player.play()

func stop_music() -> void:
	current_music = ""
	music_player.stop()

func _wave(kind: String, phase: float) -> float:
	var f := fmod(phase, 1.0)
	match kind:
		"square":
			return 1.0 if f < 0.5 else -1.0
		"pulse":
			return 1.0 if f < 0.25 else -1.0
		"tri":
			return 4.0 * absf(f - 0.5) - 1.0
		"saw":
			return 2.0 * f - 1.0
		"noise":
			return randf() * 2.0 - 1.0
	return 0.0

func _to_stream(buf: PackedFloat32Array, loop := false) -> AudioStreamWAV:
	var data := PackedByteArray()
	data.resize(buf.size() * 2)
	for i in buf.size():
		data.encode_s16(i * 2, int(clampf(buf[i], -1.0, 1.0) * 32000.0))
	var s := AudioStreamWAV.new()
	s.format = AudioStreamWAV.FORMAT_16_BITS
	s.mix_rate = RATE
	s.stereo = false
	s.data = data
	if loop:
		s.loop_mode = AudioStreamWAV.LOOP_FORWARD
		s.loop_begin = 0
		s.loop_end = buf.size()
	return s

func _tone(f0: float, f1: float, dur: float, kind: String, vol: float) -> AudioStreamWAV:
	var n := int(dur * RATE)
	var buf := PackedFloat32Array()
	buf.resize(n)
	var phase := 0.0
	var noise_val := 0.0
	for i in n:
		var t := float(i) / n
		var f := lerpf(f0, f1, t)
		phase += f / RATE
		var v: float
		if kind == "noise":
			if i % maxi(1, int(RATE / maxf(f, 1.0) / 2.0)) == 0:
				noise_val = randf() * 2.0 - 1.0
			v = noise_val
		else:
			v = _wave(kind, phase)
		buf[i] = v * vol * (1.0 - t)
	return _to_stream(buf)

func _seq(notes: Array, kind: String, vol: float) -> AudioStreamWAV:
	var buf := PackedFloat32Array()
	for nd in notes:
		var f: float = nd[0]
		var dur: float = nd[1]
		var n := int(dur * RATE)
		var phase := 0.0
		for i in n:
			phase += f / RATE
			var t := float(i) / n
			buf.append(_wave(kind, phase) * vol * (1.0 - t * 0.7))
	return _to_stream(buf)

func _midi(m: int) -> float:
	return 440.0 * pow(2.0, (m - 69) / 12.0)

func _render_voice(buf: PackedFloat32Array, notes: Array, step: float, kind: String, vol: float) -> void:
	var pos := 0
	for nd in notes:
		var m: int = nd[0]
		var n := int(nd[1] * step * RATE)
		if m > 0:
			var f := _midi(m)
			var phase := 0.0
			for i in n:
				if pos + i >= buf.size():
					break
				phase += f / RATE
				var t := float(i) / n
				var env := minf(1.0, t * 40.0) * (1.0 - t * 0.6)
				buf[pos + i] += _wave(kind, phase) * vol * env
		pos += n

func _song(step: float, melody: Array, bass: Array, mel_kind := "pulse") -> AudioStreamWAV:
	var total := 0.0
	for nd in melody:
		total += nd[1]
	var buf := PackedFloat32Array()
	buf.resize(int(total * step * RATE))
	_render_voice(buf, melody, step, mel_kind, 0.16)
	_render_voice(buf, bass, step, "tri", 0.28)
	return _to_stream(buf, true)

func _bass_bar(root: int, pattern := 0) -> Array:
	var out := []
	for i in 8:
		if pattern == 0:
			out.append([root + (12 if i % 2 == 1 else 0), 1])
		else:
			out.append([root + (7 if i % 4 == 2 else 0), 1])
	return out

func _build_music() -> void:
	var mel := [
		[72, 2], [67, 2], [72, 1], [74, 1], [76, 2],
		[74, 2], [71, 2], [67, 2], [71, 2],
		[72, 2], [76, 2], [81, 2], [79, 1], [76, 1],
		[77, 2], [76, 1], [74, 1], [72, 4],
		[76, 2], [79, 2], [84, 2], [83, 1], [81, 1],
		[79, 4], [74, 2], [71, 2],
		[72, 1], [74, 1], [76, 2], [77, 2], [76, 2],
		[74, 2], [71, 2], [67, 4],
	]
	var bass := []
	for r in [48, 43, 45, 41, 48, 43, 45, 43]:
		bass.append_array(_bass_bar(r))
	music["overworld"] = _song(0.2, mel, bass)
	var dmel := [
		[69, 3], [72, 1], [71, 2], [69, 2],
		[65, 4], [64, 2], [65, 2],
		[62, 3], [65, 1], [64, 2], [62, 2],
		[64, 4], [68, 4],
		[81, 3], [84, 1], [83, 2], [81, 2],
		[77, 4], [76, 2], [77, 2],
		[74, 3], [77, 1], [76, 2], [74, 2],
		[76, 4], [0, 4],
	]
	var dbass := []
	for r in [45, 41, 38, 40, 45, 41, 38, 40]:
		dbass.append_array(_bass_bar(r - 12 + 12, 1))
	music["boss"] = _song(0.15, dmel, dbass, "saw")
