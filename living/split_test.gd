extends "res://living/playthrough.gd"

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for j in 5: await process_frame
	p = current_scene
	p.menu_seed = 62123
	key(KEY_ENTER)
	await snap("lit-menu")
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	if not s.paused: key(KEY_SPACE)
	await RenderingServer.frame_post_draw
	mouse(1170,120)
	await snap("split")
	assert(p.map_scale==.5 and p.chart)
	var target = p.xy(s.contacts[1].fix)
	mouse(target.x,target.y)
	assert(s.selected==1)
	# The old point is now a merchant hit target on this seed.
	var point = s.own+Vector2(14,10)
	var dest = p.xy(point)
	mouse(dest.x,dest.y,2)
	assert(s.path and s.path[0].distance_to(point)<.01)
	var distance = p.ocean.distance
	mouse(dest.x,dest.y,4)
	assert(p.paper.magnification>1 and p.ocean.distance==distance)
	mouse(668,461,4)
	assert(p.ocean.distance<distance)
	drag(Vector2(433,370),Vector2(540,440))
	await snap("resized")
	assert(p.map_scale>.59 and p.map_scale<.66)
	var yaw = p.ocean.yaw
	drag(Vector2(712,449),Vector2(530,400))
	assert(p.ocean.yaw!=yaw)
	await snap("split-orbit")
	key(KEY_MINUS)
	assert(p.map_scale==1.)
	print("Split map passed")
	quit()

func drag(start,end):
	var down = InputEventMouseButton.new()
	down.position = start
	down.button_index = 1
	down.pressed = true
	root.push_input(down,true)
	var motion = InputEventMouseMotion.new()
	motion.relative = end-start
	motion.position = end
	root.push_input(motion,true)
	down.pressed = false
	down.position = end
	root.push_input(down,true)
