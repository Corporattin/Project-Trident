extends "res://living/playthrough.gd"
func wait_draw():
	for i in 3: await RenderingServer.frame_post_draw
func search(pnt):
	for state in [true,false]:
		var click = InputEventMouseButton.new()
		click.position = pnt
		click.button_index = 2
		click.ctrl_pressed = true
		click.pressed = state
		root.push_input(click,true)
func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	await wait_draw()
	p = current_scene
	p.slot = ProjectSettings.globalize_path("res://.playthrough-save-geo")
	p.menu_seed = 45108
	key(KEY_ENTER)
	await wait_draw()
	mouse(450,225)
	await wait_draw()
	key(KEY_M)
	await wait_draw()
	await snap("theater")
	mouse(1072,264)
	await wait_draw()
	assert(p.zone==1 and p.hull==1)
	key(KEY_M)
	await wait_draw()
	await snap("coastbrief")
	key(KEY_ENTER)
	await wait_draw()
	assert(s.zone==1 and s.hull==1 and p.ocean.cutter)
	key(KEY_SPACE)
	await snap("north")
	var own = s.own
	mouse(400,431,4)
	mouse(400,431,4)
	assert(p.paper.magnification>1.9)
	var down = InputEventMouseButton.new()
	down.position = Vector2(400,431)
	down.pressed = true
	down.button_index = 3
	root.push_input(down,true)
	var prior = p.paper.focus
	var move = InputEventMouseMotion.new()
	move.position = Vector2(529,340)
	move.relative = Vector2(129,-91)
	root.push_input(move,true)
	down.pressed = false
	root.push_input(down,true)
	assert(prior!=p.paper.focus and not p.paper.drag)
	await wait_draw()
	await snap("zoom")
	key(KEY_HOME)
	await wait_draw()
	assert(p.paper.magnification==1 and s.own==own)
	mouse(400,628,2)
	assert(s.path.is_empty())
	key(KEY_P)
	assert(s.path.size()>0)
	key(KEY_V)
	await wait_draw()
	await snap("cutter")
	for frame in 650:
		if not s.path: break
		fast()
		await process_frame
	assert(s.path.is_empty() and s.inlet>=0)
	key(KEY_P)
	assert(s.service>s.elapsed)
	key(KEY_F5)
	await process_frame
	key(KEY_F9)
	assert(s.hull==1 and s.zone==1 and s.paused and s.service>s.elapsed)
	DirAccess.remove_absolute(p.slot)
	key(KEY_V)
	key(KEY_F)
	await wait_draw()
	await snap("mooring")
	while not s.refilled:
		fast()
		await process_frame
	assert(s.fuel>99)
	key(KEY_V)
	await wait_draw()
	search(p.xy(Vector2(32,47)))
	assert(s.sortie==-1)
	var center = s.own+Vector2(0,-8)
	search(p.xy(center))
	assert(s.sortie==p.world.ORBIT and s.path.is_empty())
	var leg = s.leg
	for i in 80:
		if s.leg!=leg: break
		fast()
		await process_frame
	print("Orbit check ",s.air," ",p.world.air_target()," leg ",s.leg, " sortie ",s.sortie," ",s.elapsed," ",s.paused," ",s.rate)
	assert(s.leg!=leg)
	key(KEY_SPACE)
	await wait_draw()
	await snap("search")
	key(KEY_F5)
	key(KEY_F9)
	assert(s.paused and s.sortie==p.world.ORBIT and s.search.distance_to(center)<.001)
	DirAccess.remove_absolute(p.slot)
	key(KEY_SPACE)
	key(KEY_C)
	await wait_draw()
	await snap("dolphin")
	key(KEY_L)
	assert(s.sortie==s.selected)
	key(KEY_R)
	for i in 90:
		if s.sortie==-1: break
		fast()
		await process_frame
	assert(s.sortie==-1 and s.ready_at>s.elapsed)
	key(KEY_L)
	assert(s.sortie==-1)
	while s.ready_at>s.elapsed:
		fast()
		await process_frame
	key(KEY_L)
	assert(s.sortie==s.selected)
	key(KEY_R)
	print("Coastal input passed")
	quit()
