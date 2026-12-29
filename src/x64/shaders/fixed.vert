// Direct3D's fixed vertex pipeline: transform, one directional light, fog and texture coordinates
vec4 source(uint from, vec4 material)
{
	if (from == 1u && HAS(FLAG_HAS_DIFFUSE))
		return v_diffuse;
	if (from == 2u && HAS(FLAG_HAS_SPECULAR))
		return v_specular;
	return material;
}

// of a texture stage. The switch and the calls with constants are on purpose: see fixed.frag
vec4 coordinates(int stage, vec3 eye, vec3 normal)
{
	uint generated = st.stages[stage].z >> 16;
	uint count = st.stages[stage].w >> 16 & 7u;
	vec4 t;

	switch (st.stages[stage].z & 7u)
	{
		case 0u: t = v_texture[0]; break;
		case 1u: t = v_texture[1]; break;
		case 2u: t = v_texture[2]; break;
		case 3u: t = v_texture[3]; break;
		case 4u: t = v_texture[4]; break;
		case 5u: t = v_texture[5]; break;
		case 6u: t = v_texture[6]; break;
		default: t = v_texture[7]; break;
	}
	if (generated == 1u)
		t = vec4(normal, 1.0);
	else if (generated == 2u)
		t = vec4(eye, 1.0);
	else if (generated == 3u)
		t = vec4(reflect(normalize(eye), normal), 1.0);
	if (count != 0u && !HAS(FLAG_TRANSFORMED))
	{
		// two coordinates are (u, v, 1, 0) to the matrix, three (u, v, w, 1)
		if (generated == 0u && (st.stages[stage].w & 4u) != 0u)
			t = vec4(t.xy, 1.0, 0.0);
		t = st.texture_matrix[stage] * t;
	}
	return t;
}

void main()
{
	vec4 diffuse = HAS(FLAG_HAS_DIFFUSE) ? v_diffuse : vec4(1.0);
	vec4 specular = HAS(FLAG_HAS_SPECULAR) ? v_specular : vec4(0.0, 0.0, 0.0, 1.0);
	vec4 position;
	vec4 eye = vec4(0.0);
	vec3 normal = vec3(0.0);
	float fog = 1.0;

	if (HAS(FLAG_TRANSFORMED))
	{
		float w = v_position.w == 0.0 ? 1.0 : 1.0 / v_position.w;

		position = vec4((v_position.x - st.viewport.x) / st.viewport.z * 2.0 - 1.0, 1.0 - (v_position.y - st.viewport.y) / st.viewport.w * 2.0, v_position.z, 1.0) * w;
		fog = specular.a;
	}
	else
	{
		eye = st.view * st.world * vec4(v_position.xyz, 1.0);
		position = st.projection * eye;
		if (HAS(FLAG_HAS_NORMAL))
		{
			normal = transpose(inverse(mat3(st.view * st.world))) * v_normal.xyz;
			if (HAS(FLAG_NORMALIZE) && dot(normal, normal) > 0.0)
				normal = normalize(normal);
		}
		if (st.modes.y != 0u)
			fog = fog_factor(st.modes.y, HAS(FLAG_RANGE_FOG) ? length(eye.xyz) : eye.z);
		else if (HAS(FLAG_HAS_SPECULAR))
			fog = specular.a;
		if (HAS(FLAG_LIGHTING))
		{
			vec4 d = source(st.sources.x, st.material_diffuse);
			vec4 a = source(st.sources.y, st.material_ambient);
			vec4 s = source(st.sources.z, st.material_specular);
			vec4 e = source(st.sources.w, st.material_emissive);
			vec3 lit = e.rgb + a.rgb * st.ambient.rgb;
			vec3 shine = vec3(0.0);

			if (HAS(FLAG_LIGHT))
			{
				vec3 to_light = -normalize(mat3(st.view) * st.light_direction.xyz);
				float facing = max(dot(normal, to_light), 0.0);

				lit += a.rgb * st.light_ambient.rgb + d.rgb * st.light_diffuse.rgb * facing;
				if (HAS(FLAG_SPECULAR) && facing > 0.0)
				{
					vec3 to_eye = HAS(FLAG_LOCAL_VIEWER) ? -normalize(eye.xyz) : vec3(0.0, 0.0, -1.0);
					float highlight = max(dot(normal, normalize(to_light + to_eye)), 0.0);

					shine = s.rgb * st.light_specular.rgb * (st.values.x == 0.0 ? 1.0 : pow(highlight, st.values.x));
				}
			}
			diffuse = vec4(lit, d.a);
			specular = vec4(shine, s.a);
		}
	}

	out_texture[0] = coordinates(0, eye.xyz, normal);
	out_texture[1] = coordinates(1, eye.xyz, normal);
	out_texture[2] = coordinates(2, eye.xyz, normal);
	out_texture[3] = coordinates(3, eye.xyz, normal);
	out_texture[4] = coordinates(4, eye.xyz, normal);
	out_texture[5] = coordinates(5, eye.xyz, normal);
	out_texture[6] = coordinates(6, eye.xyz, normal);
	out_texture[7] = coordinates(7, eye.xyz, normal);
	finish(position, diffuse, specular, fog);
}
