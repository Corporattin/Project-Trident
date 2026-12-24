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
	# Stage visible broadside traffic at a known range, then use player controls.
	var c = s.contacts[0]
	c.pos = s.own+Vector2(-.06,.03)
	c.fix = c.pos
	c.live = true
	c.known = true
	c.reacted = true
	c.vel = Vector2(0,-12)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	for j in 16: mouse(420,370,5)
	orbit(Vector2((p.ocean.yaw)/.008,(.88-p.ocean.pitch)/.004))
	await snap("crossing")
	assert(p.motion_line().contains("Closing") and p.ocean.sea.get_shader_parameter("nearby")>0)
	assert(p.scene_sun.global_basis.z.dot(p.ocean.sea.get_shader_parameter("to_sun"))>.999)
	var old = p.hulls[0].position
	key(KEY_SPACE)
	for i in 6: await process_frame
	assert(p.hulls[0].position.distance_to(old)>1.)
	while p.remainder>.7: await process_frame
	var tick = s.elapsed
	var start = p.hulls[0].position
	await process_frame
	assert(tick==s.elapsed and p.hulls[0].position.distance_to(start)>.1)
	key(KEY_SPACE)
	await snap("pass")
	c.held = true
	await snap("anchored")
	assert(p.motion_line().contains("Steady") and p.ocean.sea.get_shader_parameter("dimensions")[0].y==0)
	c.pos = s.own+Vector2(-.25,.15)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	var dest = p.xy(s.own+Vector2(14,10))
	mouse(dest.x,dest.y,2)
	await advance(140)
	key(KEY_1)
	assert(s.speed>12 and p.motion_line().contains("Opening"))
	key(KEY_V)
	await snap("passing")
	print("Relative motion passed")
	quit()
