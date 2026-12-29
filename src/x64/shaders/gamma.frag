// the brightness curve of the game's set_gamma_ramp, which a graphics card applies to a full screen
void main()
{
	out_pixel = vec4(pow(texture(flat_textures[0], in_texture[0].xy).rgb, vec3(1.0 / 1.2222222)), 1.0);
}
