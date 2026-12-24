extends "res://living/playthrough.gd"

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for j in 5: await process_frame
	p = current_scene
	p.menu_seed = 62123
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	var point = p.xy(s.own+Vector2(0,-4))
	mouse(point.x,point.y,2)
	await advance(175)
	assert(s.speed>15 and p.wake_samples.size()==16)
	key(KEY_MINUS)
	await snap("wash")
	point = p.xy(s.own+Vector2(-6,-2))
	mouse(point.x,point.y,2)
	await advance(42)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	key(KEY_F4)
	for i in 11: mouse(480,400,5)
	orbit(Vector2(-182,96))
	await snap("turn")
	print("Heel ",rad_to_deg(p.ocean.helm_heel))
	assert(p.ocean.helm_heel>.003) # Port turn, starboard rail down.
	var history = p.ocean.sea.get_shader_parameter("history")
	assert(abs(history[14].y)>60)
	var stopped_at = s.elapsed
	await process_frame
	assert(s.elapsed==stopped_at)
	key(KEY_F4)
	key(KEY_X)
	await advance(110)
	assert(s.speed==0 and p.wake_samples.all(func(row):return row[2]==0))
	await snap("wash-stop")
	assert(absf(p.ocean.helm_heel)<.003)
	key(KEY_F4)
	orbit(Vector2(p.ocean.yaw/.008,(.14-p.ocean.pitch)/.004))
	for i in 14: mouse(510,404,4)
	await snap("pennant")
	orbit(Vector2(PI/.008,0))
	await snap("port")
	await change_to_cutter()
	print("Wake replay passed")
	quit()

func advance(seconds):
	var until = s.elapsed+seconds
	for j in 45:
		if s.elapsed>=until: break
		fast()
		await process_frame
	if not s.paused: key(KEY_SPACE)
	await RenderingServer.frame_post_draw

func orbit(amount):
	var down = InputEventMouseButton.new()
	down.position = Vector2(500,400)
	down.button_index = 1
	down.pressed = true
	root.push_input(down,true)
	var motion = InputEventMouseMotion.new()
	motion.relative = amount
	motion.position = down.position+amount
	root.push_input(motion,true)
	down.pressed = false
	root.push_input(down,true)

func change_to_cutter():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for i in 5: await process_frame
	p = current_scene
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	mouse(450,226)
	await RenderingServer.frame_post_draw
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	assert(s.hull==1 and p.wake_samples.is_empty())
	if not s.paused: key(KEY_SPACE)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	key(KEY_F4)
	for i in 4: mouse(500,360,4)
	orbit(Vector2(p.ocean.yaw/.008,(.12-p.ocean.pitch)/.004))
	await snap("thetis-finish")
	orbit(Vector2(PI/.008,0))
	await snap("thetis-reverse")
