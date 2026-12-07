shader_type spatial;
// Земля всей карты одним полотном: мягкие цвета угодий, чёткие края дорог и воды по картам расстояний,
// «шахматка» на траве как на игрушечном поле, рябь и пена на воде.
render_mode diffuse_burley, specular_schlick_ggx;

uniform sampler2D land : source_color, filter_linear, repeat_disable;
uniform sampler2D road : source_color, filter_linear, repeat_disable;
uniform sampler2D mask : filter_linear, repeat_disable;
uniform vec2 map_size = vec2(2491.0, 2211.0);
uniform vec4 shallow : source_color = vec4(0.42, 0.88, 0.86, 1.0);
uniform vec4 deep : source_color = vec4(0.10, 0.55, 0.80, 1.0);
uniform vec4 bank : source_color = vec4(0.80, 0.68, 0.42, 1.0);

varying vec3 wpos;

float ripple(vec2 p, float t) {
	float a = sin(p.x * 1.7 + t * 1.3) + sin(p.y * 2.1 - t * 1.1) + sin((p.x + p.y) * 1.3 + t * 0.9);
	float b = sin(p.x * 3.9 - t * 1.9 + sin(p.y * 2.3)) + sin(p.y * 4.3 + t * 1.6 + sin(p.x * 1.9));
	return a * 0.2 + b * 0.15;
}

float hash21(vec2 p) {
	p = fract(p * vec2(123.34, 456.21));
	p += dot(p, p + 45.32);
	return fract(p.x * p.y);
}

float vnoise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash21(i), hash21(i + vec2(1.0, 0.0)), f.x), mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), f.x), f.y);
}

void vertex() {
	wpos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	vec2 uv = wpos.xz / map_size;
	vec3 m = texture(mask, uv).rgb;
	vec3 c = texture(land, uv).rgb;
	float grassy = smoothstep(0.42, 0.58, m.r);
	// пятна светлой и тёмной травы с чёткой кромкой и мелкие «травинки»
	float blot = vnoise(wpos.xz * 0.28) * 0.65 + vnoise(wpos.xz * 0.9 + 17.0) * 0.35;
	c = mix(c, c * vec3(0.5, 0.74, 0.6), grassy);
	c *= 1.0 + (smoothstep(0.50, 0.53, blot) - 0.5) * 0.34 * grassy;
	float blade = vnoise(wpos.xz * vec2(9.0, 3.5)) * vnoise(wpos.xz * vec2(4.0, 11.0) + 5.0);
	c *= 1.0 + (blade - 0.25) * 0.3 * grassy;
	// поля: борозды
	c *= 1.0 - (1.0 - grassy) * 0.05 * sin(wpos.x * 3.0 + wpos.z * 1.2);
	float rough = 0.85;
	float spec = 0.2;
	// дороги и тропинки
	float rd = (m.b - 0.502) * 255.0 / 24.0;
	float ra = smoothstep(-0.05, 0.05, rd);
	vec3 rc = texture(road, uv).rgb;
	rc = mix(rc, vec3(0.86, 0.5, 0.2), (1.0 - smoothstep(0.0, 0.45, rd)) * 0.75);
	c = mix(c * (1.0 - 0.3 * smoothstep(-0.3, 0.0, rd)), rc, ra);
	// вода
	float wd = (m.g - 0.502) * 255.0 / 24.0;
	c = mix(c, bank.rgb, smoothstep(-0.7, -0.15, wd) * (1.0 - ra));
	float wa = smoothstep(-0.04, 0.04, wd);
	if (wa > 0.0) {
		float r = ripple(wpos.xz, TIME);
		vec3 w = mix(shallow.rgb, deep.rgb, clamp(wd / 3.0, 0.0, 1.0));
		w += vec3(smoothstep(0.42, 0.5, r) * 0.3);
		float edge = wd - 0.22 - 0.1 * sin(TIME * 1.6 + wpos.x * 1.9 + wpos.z * 1.4);
		float foam = 1.0 - smoothstep(0.0, 0.16, edge);
		foam += (1.0 - smoothstep(0.0, 0.09, abs(edge - 0.45))) * 0.6;
		w = mix(w, vec3(1.0), clamp(foam, 0.0, 1.0));
		c = mix(c, w, wa);
		rough = mix(rough, 0.1, wa);
		spec = mix(spec, 0.7, wa);
	}
	ALBEDO = c;
	ROUGHNESS = rough;
	SPECULAR = spec;
}
