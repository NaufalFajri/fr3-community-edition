// a triangle over the whole picture
void main()
{
	vec2 corner = vec2(gl_VertexIndex == 1 ? 3.0 : -1.0, gl_VertexIndex == 2 ? 3.0 : -1.0);

	out_texture[0] = vec4(corner * 0.5 + 0.5, 0.0, 1.0);
	gl_Position = vec4(corner, 0.0, 1.0);
}
