shader_type canvas_item;
// Post pass over the overworld: drifting dithered cloud shadows, a little extra colour and a vignette.

uniform sampler2D screen_tex : hint_screen_texture, filter_nearest;
uniform vec2 cam_pos;
uniform vec2 view = vec2(320.0, 180.0);

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float noise(vec2 p) {
	vec2 i = floor(p), f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}
float fbm(vec2 p) {
	float v = 0.0, a = 0.5;
	for (int k = 0; k < 4; k++) { v += a * noise(p); p *= 2.03; a *= 0.5; }
	return v;
}
const float BAYER[16] = float[](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.);

void fragment() {
	vec3 c = texture(screen_tex, SCREEN_UV).rgb;
	vec2 px = floor(SCREEN_UV * view);
	vec2 wp = px + floor(cam_pos - view * 0.5);
	float n = fbm(wp / 120.0 + vec2(TIME * 0.03, TIME * 0.011));
	float th = (BAYER[int(mod(px.x, 4.0)) + int(mod(px.y, 4.0)) * 4] + 0.5) / 16.0;
	float shade = step(0.57, n + (th - 0.5) * 0.04);
	c = mix(c, c * vec3(0.72, 0.78, 0.92), shade * 0.85);
	float l = dot(c, vec3(0.299, 0.587, 0.114));
	c = mix(vec3(l), c, 1.18);
	c = (c - 0.5) * 1.06 + 0.5;
	vec2 uv = (px + 0.5) / view;
	c *= 1.0 + 0.07 * (1.0 - uv.y) * (1.0 - uv.x);
	float d = length((uv - 0.5) * vec2(1.0, 0.72)) * 1.3;
	c *= mix(1.0, 0.72, smoothstep(0.42, 0.95, d));
	COLOR = vec4(c, 1.0);
}
