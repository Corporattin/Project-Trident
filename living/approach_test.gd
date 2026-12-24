extends "res://living/playthrough.gd"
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
	var c = s.contacts[0]
	c.pos = s.own+Vector2(-.46,-2.1)
	c.fix = c.pos
	c.known = true
	c.live = true
	c.reacted = true
	c.vel = Vector2(9.,2.)
	mouse(1140,423)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	assert(s.follow==0 and s.offset<1.)
	for j in 140:
		if s.elapsed>=158: break
		fast()
		await process_frame
	if not s.paused: key(KEY_SPACE)
	print(s.elapsed," speed ",s.speed," gap ",s.own.distance_to(c.pos)," course ",s.course," render ",p.rendered_course)
	await snap("closing")
	assert(p.track_camera and p.ocean.cam.is_position_in_frustum(p.hulls[0].position))
	var start_gap = s.own.distance_to(c.pos)
	key(KEY_O)
	await snap("closing-optics")
	assert(p.ocean.traffic_spray[0].visible)
	var lens = p.ocean.cam.fov
	for j in 130:
		if s.elapsed>=294: break
		fast()
		await process_frame
	if not s.paused: key(KEY_SPACE)
	print(s.elapsed," speed ",s.speed," gap ",s.own.distance_to(c.pos))
	await snap("near-optics")
	assert(is_equal_approx(lens,p.ocean.cam.fov))
	mouse(420,400,5)
	await RenderingServer.frame_post_draw
	assert(p.ocean.cam.fov>lens)
	key(KEY_O)
	await snap("alongside")
	var spot = p.ocean.cam.unproject_position(p.hulls[0].position)
	assert(Rect2(70,155,740,470).has_point(spot))
	assert(start_gap>s.own.distance_to(c.pos)*1.4)
	for j in 100:
		if s.elapsed>=440: break
		fast()
		await process_frame
		assert(p.sailing_speed>1.)
	print("Station ",s.own.distance_to(c.pos)," speed ",p.sailing_speed," heading ",s.course)
	assert(absf(s.own.distance_to(c.pos)-s.offset)<.12)
	print("Approach passed")
	quit()
