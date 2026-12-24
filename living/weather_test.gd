extends "res://living/playthrough.gd"

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for j in 4: await process_frame
	p = current_scene
	p.menu_seed = 62123
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	mouse(563,389)
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	assert(s.zone==2 and s.hull==0)
	var watch = s.elapsed
	var fair = p.world.visual_range()
	key(KEY_M)
	await RenderingServer.frame_post_draw
	await process_frame
	assert(p.page=="atlas" and s.elapsed>watch)
	key(KEY_M)
	key(KEY_UP)
	key(KEY_X)
	for i in 610:
		fast()
		await process_frame
		if p.world.in_squall(s.own): break
	assert(p.world.in_squall(s.own) and p.world.visual_range()<fair)
	for i in 10:
		fast()
		await process_frame
	assert(p.ocean.wave_gain>1.45 and p.ocean.chop_gain>1.2)
	if not s.paused: key(KEY_SPACE)
	var pose = p.ocean.model.transform
	for j in 7: await RenderingServer.frame_post_draw
	assert(pose.is_equal_approx(p.ocean.model.transform))
	await snap("squall")
	key(KEY_V)
	await RenderingServer.frame_post_draw
	await snap("stormdeck")
	assert(p.ocean.rain>.9)
	for i in 90:
		fast()
		await process_frame
		if not p.world.in_squall(s.own): break
	assert(p.world.visual_range()==fair)
	print("Weather input passed")
	quit()
