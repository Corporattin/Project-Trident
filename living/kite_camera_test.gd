extends "res://living/wake_test.gd"

func heading():
	var axis = p.ocean.cam.global_basis.z
	return atan2(axis.x,axis.z)-p.rendered_course

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for i in 5: await process_frame
	p = current_scene
	# Startup deltas can vary. Use a multi-frame sample to select the
	# nominal timing profile and reject runs outside either test range.
	await RenderingServer.frame_post_draw
	var start = p.scenery
	for i in 15: await RenderingServer.frame_post_draw
	var measured = 15./(p.scenery-start)
	var fps = 60 if measured>45. else 30
	print("Camera replay fps ",fps," measured ",measured)
	assert(absf(measured-fps)<fps*.05)
	var scale = 2 if fps==60 else 1
	if p.audio.muted: key(KEY_F8)
	p.menu_seed = 62123
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	mouse(360,483)
	await RenderingServer.frame_post_draw
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	key(KEY_Q)
	key(KEY_K)
	for i in 360*scale:
		if s.elapsed>=660: break
		fast()
		await process_frame
	mouse(801,732)
	assert(p.kite_cam and s.rate==1 and s.scout.target==0 and s.contacts[0].known)
	for i in 90*scale: await process_frame
	await snap("kite-watch-"+str(fps))
	var previous = heading()
	var last_step = 0.
	var peak = 0.
	var uneven = 0.
	var visible_frames = 0
	var travel = 0.
	for i in 240*scale:
		await RenderingServer.frame_post_draw
		var step = angle_difference(previous,heading())
		peak = maxf(peak,absf(step))
		travel += absf(step)
		if i: uneven = maxf(uneven,absf(step-last_step))
		last_step = step
		previous = heading()
		var ship = p.hulls[0].position
		if p.ocean.cam.is_position_in_frustum(ship) and Rect2(120,140,650,480).has_point(p.ocean.cam.unproject_position(ship)):
			visible_frames += 1
	print("Kite orbit peak / step change / travel degrees ",rad_to_deg(peak)," ",rad_to_deg(uneven)," ",rad_to_deg(travel)," visible ",visible_frames)
	assert(p.audio.beds.kite.playing and p.audio.beds.kite.volume_db>-25.)
	assert(visible_frames==240*scale and travel>.8 and peak*scale<deg_to_rad(.32) and uneven<deg_to_rad(.03))
	await snap("kite-watch-end-"+str(fps))
	key(KEY_SPACE)
	assert(s.paused)
	# Lose the sensor fix while stationary. Re-entering must use flight
	# direction even though the previous hull position remains in memory.
	s.contacts[0].live = false
	await RenderingServer.frame_post_draw
	key(KEY_K)
	key(KEY_K)
	await RenderingServer.frame_post_draw
	assert(not p.hulls[0].visible and is_zero_approx(p.framing))
	assert(absf(angle_difference(heading(),-PI/2-p.kite_course))<.001)
	s.contacts[0].live = true
	key(KEY_K)
	key(KEY_K)
	await RenderingServer.frame_post_draw
	previous = heading()
	var frozen = p.ocean.cam.global_transform
	for i in 4: await process_frame
	assert(frozen.is_equal_approx(p.ocean.cam.global_transform))
	orbit(Vector2(100,-20))
	mouse(480,400,5)
	await RenderingServer.frame_post_draw
	print("First input degrees ",rad_to_deg(absf(angle_difference(previous,heading()))))
	var first = absf(angle_difference(previous,heading()))
	assert(first>.01 and first<.5)
	for i in 16*scale: await process_frame
	assert(absf(angle_difference(previous,heading())+.8)<.01 and p.camera_radius>5.5)
	await snap("kite-input-"+str(fps))
	key(KEY_K)
	await process_frame
	key(KEY_K)
	await RenderingServer.frame_post_draw
	assert(p.kite_cam and is_zero_approx(p.camera_pan))
	fast()
	for i in 90*scale:
		await RenderingServer.frame_post_draw
		var pixel = p.ocean.cam.unproject_position(p.hulls[0].position)
		assert(Rect2(80,105,750,480).has_point(pixel))
	assert(s.rate==4 and not s.paused)
	key(KEY_G)
	mouse(801,732)
	var old = heading()
	for i in 60*scale:
		await RenderingServer.frame_post_draw
		assert(absf(angle_difference(old,heading()))<.083/scale)
		old = heading()
	assert(s.scout.target==-2)
	print("Kite camera passed")
	quit()
