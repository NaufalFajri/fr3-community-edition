// Direct3D's texture stages
vec4 current, temporary, texel;

vec4 argument(uint a)
{
	vec4 v;

	switch (a & 15u)
	{
		case 0u: v = vertex_colour(0); break;
		case 1u: v = current; break;
		case 2u: v = texel; break;
		case 3u: v = st.texture_factor; break;
		case 4u: v = vertex_colour(1); break;
		case 5u: v = temporary; break;
		default: v = vec4(1.0); break;
	}
	if ((a & 16u) != 0u)
		v = 1.0 - v;
	if ((a & 32u) != 0u)
		v = v.aaaa;
	return v;
}

vec4 combine(uint packed_op)
{
	uint op = packed_op & 255u;
	vec4 a = argument(packed_op >> 8 & 255u);
	vec4 b = argument(packed_op >> 16 & 255u);
	vec4 c = argument(packed_op >> 24);

	switch (op)
	{
		case 2u: return a;
		case 3u: return b;
		case 4u: return a * b;
		case 5u: return a * b * 2.0;
		case 6u: return a * b * 4.0;
		case 7u: return a + b;
		case 8u: return a + b - 0.5;
		case 9u: return (a + b - 0.5) * 2.0;
		case 10u: return a - b;
		case 11u: return a + b - a * b;
		case 12u: return mix(b, a, vertex_colour(0).a);
		case 13u: return mix(b, a, texel.a);
		case 14u: return mix(b, a, st.texture_factor.a);
		case 15u: return a + b * (1.0 - texel.a);
		case 16u: return mix(b, a, current.a);
		case 18u: return vec4(a.rgb + a.a * b.rgb, a.a);
		case 19u: return vec4(a.rgb * b.rgb + a.a, a.a);
		case 20u: return vec4((1.0 - a.a) * b.rgb + a.rgb, a.a);
		case 21u: return vec4((1.0 - a.rgb) * b.rgb + a.a, a.a);
		case 24u: return vec4(clamp(4.0 * dot(a.rgb - 0.5, b.rgb - 0.5), 0.0, 1.0));
		case 25u: return c + a * b;
		case 26u: return mix(b, a, c);
	}
	return current;
}

// false after the last stage
bool run_stage(int i, vec4 t)
{
	uvec4 stage = st.stages[i];
	vec4 result;

	if ((stage.x & 255u) <= 1u)
		return false;
	if ((stage.w & 256u) != 0u)
	{
		uint count = stage.w >> 16 & 7u;

		t /= count == 3u ? t.z : count == 2u ? t.y : t.w;
	}
	if ((stage.w & 1u) == 0u)
		texel = vec4(0.0, 0.0, 0.0, 1.0);
	else if ((stage.w & 2u) != 0u)
		texel = texture(cube_textures[i], t.xyz);
	else
		texel = texture(flat_textures[i], t.xy);
	result = combine(stage.x);
	if ((stage.x & 255u) != 24u)
		result.a = (stage.y & 255u) <= 1u ? current.a : combine(stage.y).a;
	result = clamp(result, 0.0, 1.0);
	if ((stage.w & 512u) != 0u)
		temporary = result;
	else
		current = result;
	return true;
}

void main()
{
	current = vertex_colour(0);
	temporary = vec4(0.0);

	// no loop: in one, NVIDIA's driver 610.88 reads 0 from in_texture[i]
	if (run_stage(0, in_texture[0]) && run_stage(1, in_texture[1]) && run_stage(2, in_texture[2]) && run_stage(3, in_texture[3])
			&& run_stage(4, in_texture[4]) && run_stage(5, in_texture[5]) && run_stage(6, in_texture[6]))
		run_stage(7, in_texture[7]);

	if (HAS(FLAG_SPECULAR))
		current.rgb += vertex_colour(1).rgb;
	finish(current);
}
