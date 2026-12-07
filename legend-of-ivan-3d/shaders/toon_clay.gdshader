shader_type spatial;
// «Пластик/глина»: гладкий цвет из вершин, мягкий блик и подсветка по краю (rim).
render_mode diffuse_burley, specular_schlick_ggx;

uniform float roughness = 0.5;
uniform float rim = 0.35;
uniform float sway = 0.0;
uniform sampler2D albedo_tex : source_color, hint_default_white, filter_linear_mipmap;
instance uniform vec4 tint : source_color = vec4(1.0);
instance uniform float flash = 0.0;

varying vec3 col;

void vertex() {
	col = pow(COLOR.rgb, vec3(2.2));
	if (sway > 0.0) {
		vec3 w = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
		float k = sway * max(VERTEX.y - 1.0, 0.0);
		VERTEX.x += sin(TIME * 1.3 + w.x * 0.35 + w.z * 0.2) * k;
		VERTEX.z += cos(TIME * 1.1 + w.z * 0.3) * k * 0.6;
	}
}

void fragment() {
	vec3 a = col * texture(albedo_tex, UV).rgb * tint.rgb;
	ALBEDO = mix(a, vec3(1.0), flash);
	ROUGHNESS = roughness;
	SPECULAR = 0.45;
	float f = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.0);
	EMISSION = (a * 0.6 + vec3(0.22)) * f * rim + vec3(flash) * 0.9;
}
