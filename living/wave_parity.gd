extends SceneTree
# Diagnostic only. Evaluate the production height expression on the GPU, before
# mesh interpolation. Encode into two linear bytes for Compatibility readback.
func _initialize():
	call_deferred("check")

func check():
	var ocean = preload("res://ocean.gd").new()
	root.add_child(ocean)
	var probe = SubViewport.new()
	probe.size = Vector2i(16,16)
	probe.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	root.add_child(probe)
	var panel = ColorRect.new()
	panel.size = Vector2(16,16)
	probe.add_child(panel)
	var mat = ShaderMaterial.new()
	var code = ocean.sea.shader.code
	var shader = Shader.new()
	shader.code = "shader_type canvas_item;\n"+code.substr(code.find("uniform float clock;")).split("uniform float size_ratio")[0].replace("varying vec3 wind_wave;","")+"""
void fragment(){
 vec3 wind_wave;
 vec2 q=ocean_point((floor(UV*16.)-8.)*31.75);
 """+code.substr(code.find("vec3 phase=phases(q);")).split("VERTEX.y+=")[0]+"""
 float value=clamp((h+10.)/20.,0.,1.)*255.;
 COLOR=vec4(floor(value)/255.,fract(value),0.,1.);
}
"""
	mat.shader = shader
	panel.material = mat
	var squared = 0.
	var peak = 0.
	var count = 0
	for t in [0.,2.803,23.999,24.001,482.22]:
		ocean.wave_origin = Vector2(-50000.,32000.) if t>24. else Vector2.ZERO
		ocean.wave_angle = .815
		ocean.conditions(0.,1. if t>20. else 0.,1.,false)
		ocean.update_scene(t,0.,false,false)
		for key in ["spectrum","spectral","wind_a","wind_b","wind_mix","wave_origin","wave_axis","clock","wave_gain","chop_gain"]:
			mat.set_shader_parameter(key,ocean.sea.get_shader_parameter(key))
		await RenderingServer.frame_post_draw
		await RenderingServer.frame_post_draw
		var pixels = probe.get_texture().get_image()
		for x in 16:
			for z in 16:
				var sample = pixels.get_pixel(x,z)
				var gpu = (sample.r+sample.g/255.)*20.-10.
				var error = absf(gpu-ocean.swell((x-8)*31.75,(z-8)*31.75,t))
				peak = maxf(peak,error)
				squared+=error*error
				count+=1
	var rms = sqrt(squared/count)
	print("Wave samples ",count," RMS ",rms," peak ",peak)
	assert(rms<.03 and peak<.08)
	print("Wave parity passed")
	quit()
