shader_type spatial;
render_mode unshaded, blend_mix, depth_draw_never, shadows_disabled;

uniform float alpha = 0.38;

void fragment() {
	float d = length(UV - 0.5) * 2.0;
	ALBEDO = vec3(0.05, 0.08, 0.12);
	ALPHA = (1.0 - smoothstep(0.35, 1.0, d)) * alpha;
}
