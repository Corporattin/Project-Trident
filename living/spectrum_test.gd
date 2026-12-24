extends "res://living/wake_test.gd"

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for i in 5: await process_frame
	p = current_scene
	p.menu_seed = 62123
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	if not s.paused: key(KEY_SPACE)
	var ocean = p.ocean
	assert(ocean.spectrum and ocean.sea.get_shader_parameter("spectral"))
	for q in [Vector2(-.000001,-.000001),Vector2(-384,384),Vector2(5.3,-88.4)]:
		for t in [0.,2.81,23.999]:
			var h = ocean.spectral_height(q,t)
			assert(absf(h-ocean.spectral_height(q+Vector2(384,384),t+24))<.001)
	# Controlled passage visible off the port side. Leave real steering and time controls enabled.
	var c = s.contacts[0]
	c.pos = s.own+Vector2(-.055,-.012)
	c.fix = c.pos
	c.live = true
	c.known = true
	c.reacted = true
	c.vel = Vector2(0,-6)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	orbit(Vector2(p.ocean.yaw/.008,(1.12-p.ocean.pitch)/.004))
	for j in 24: mouse(425,358,5)
	await advance(20)
	c.vel = Vector2(-4,-6)
	await advance(14)
	assert(p.trails[0].size()>=4)
	c.held = true
	await advance(8)
	var stream = ocean.sea.get_shader_parameter("streams")
	assert(stream[0].w==0 and stream[3].w>0 and not ocean.spray.visible)
	assert(ocean.cam.is_position_in_frustum(p.hulls[0].position))
	await snap("dispersing")
	await advance(54)
	assert(p.trails[0].all(func(row):return row[2]==0))
	c.pos = s.own+Vector2(-.5,-.5)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	var dest = p.xy(s.own+Vector2(14,10))
	mouse(dest.x,dest.y,2)
	await advance(180)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	mouse(425,358,4)
	orbit(Vector2((p.ocean.yaw-.79)/.008,(.18-p.ocean.pitch)/.004))
	assert(ocean.spray.visible)
	key(KEY_F4)
	await snap("bow-spray")
	assert(ocean.cam.is_position_in_frustum(ocean.spray.position))
	var position = ocean.spray.position
	await process_frame
	assert(position==ocean.spray.position)
	key(KEY_F4)
	key(KEY_X)
	await advance(100)
	assert(not ocean.spray.visible)
	print("Sea passage passed")
	quit()
