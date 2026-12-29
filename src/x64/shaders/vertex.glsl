layout(location = 0) in vec4 v_position;
layout(location = 1) in vec4 v_weights;
layout(location = 2) in vec4 v_indices;
layout(location = 3) in vec4 v_normal;
layout(location = 5) in vec4 v_diffuse;
layout(location = 6) in vec4 v_specular;
layout(location = 7) in vec4 v_texture[8];
layout(location = 15) in vec4 v_tangent;
layout(location = 0) out vec4 out_colour[2];
layout(location = 2) flat out vec4 out_flat_colour[2];
layout(location = 4) out vec4 out_texture[8];
layout(location = 12) out float out_fog;

// Direct3D 9 has its pixel centres at whole coordinates, Vulkan at .5
void finish(vec4 position, vec4 diffuse, vec4 specular, float fog)
{
	position.xy += vec2(position.w, -position.w) / st.viewport.zw;
	gl_Position = position;
	gl_PointSize = max(st.values.y, 1.0);
	out_colour[0] = out_flat_colour[0] = clamp(diffuse, 0.0, 1.0);
	out_colour[1] = out_flat_colour[1] = clamp(specular, 0.0, 1.0);
	out_fog = clamp(fog, 0.0, 1.0);
}
