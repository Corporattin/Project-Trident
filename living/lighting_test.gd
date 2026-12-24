extends "res://living/playthrough.gd"

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for j in 5: await process_frame
	p = current_scene
	if ProjectSettings.get_setting("trident/secondary_display",false) and DisplayServer.get_screen_count()>1:
		assert(root.current_screen!=DisplayServer.get_primary_screen())
	print("Game display ",root.current_screen," at ",root.position)
	p.menu_seed = 62123
	key(KEY_ENTER)
	await snap("lit-menu")
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	if not s.paused: key(KEY_SPACE)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	key(KEY_F4)
	await snap("lit-day")
	assert(p.clean and not p.chart)
	for i in 12: mouse(500,400,4)
	await snap("lit-close")
	for i in 6: mouse(500,400,5)
	var down = InputEventMouseButton.new()
	down.position = Vector2(500,400)
	down.button_index = 1
	down.pressed = true
	root.push_input(down,true)
	var motion = InputEventMouseMotion.new()
	motion.relative = Vector2(-325,-70)
	motion.position = down.position+motion.relative
	root.push_input(motion,true)
	down.pressed = false
	root.push_input(down,true)
	await snap("lit-horizon")
	assert(p.ocean.pitch<.1 and p.ocean.cam.environment.ambient_light_energy<.55)
	print("Lighting views passed")
	quit()
