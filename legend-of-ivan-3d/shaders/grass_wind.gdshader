shader_type spatial;
// Трава, цветы, камыши: колышутся от ветра, темнее у корня.
render_mode cull_disabled, diffuse_burley, specular_disabled;

uniform float height = 0.6;
uniform float amp = 0.12;

varying vec3 col;

void vertex() {
	vec3 w = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float t = clamp(VERTEX.y / height, 0.0, 1.0);
	float ph = w.x * 0.9 + w.z * 0.7;
	VERTEX.x += (sin(TIME * 2.1 + ph) + sin(TIME * 0.7 + ph * 0.3) * 0.6) * amp * t * t;
	VERTEX.z += cos(TIME * 1.7 + ph * 1.3) * amp * 0.6 * t * t;
	NORMAL = vec3(0.0, 1.0, 0.0);
	col = pow(COLOR.rgb, vec3(2.2)) * mix(0.62, 1.12, t);
}

void fragment() {
	ALBEDO = col;
	ROUGHNESS = 0.8;
}
