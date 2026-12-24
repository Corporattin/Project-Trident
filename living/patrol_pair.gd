extends "res://living/playthrough.gd"

func run():
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for i in 5: await process_frame
	p = current_scene
	p.menu_seed = 62123
	p.slot = ProjectSettings.globalize_path("res://.verify-slot-pair")
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	mouse(566,481)
	await RenderingServer.frame_post_draw
	mouse(435,544)
	assert(p.kit==3)
	await snap("pair-fit")
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	if not s.paused: key(KEY_SPACE)
	var point = p.xy(s.own+Vector2(0,4))
	key(KEY_T)
	mouse(point.x,point.y)
	assert(s.scout.target==-3)
	assert(not s.has_helo and not p.ocean.heli.visible)
	assert(p.world.flight_block()!="" and s.sortie==-1)
	key(KEY_Y)
	key(KEY_N)
	key(KEY_Q)
	assert(s.scout.repeat_area and s.wing.pending==0)
	key(KEY_G)
	assert(s.wing.pending==-1)
	key(KEY_Q)
	fast()
	for j in 6: await process_frame
	assert(s.wing.target==0)
	assert(p.queue_banner==null and p.note.begins_with("Kite B") and not p.note.contains("queued"))
	await snap("pair")
	if not s.paused: key(KEY_SPACE)
	key(KEY_K)
	await RenderingServer.frame_post_draw
	assert(p.kite_cam and p.kite_subject==1 and p.other_kite.visible)
	var b = p.kite_body.position
	key(KEY_N)
	await RenderingServer.frame_post_draw
	assert(p.kite_subject==0 and p.ocean.cam.position.distance_to(p.kite_body.position)<12.)
	assert(p.other_kite.position.distance_to(b)<.3)
	key(KEY_N)
	await snap("pair-transfer")
	assert(p.kite_subject==1 and p.kite_body.position.distance_to(b)<.3)
	key(KEY_V)
	await RenderingServer.frame_post_draw
	assert(p.chart and not p.kite_cam)
	key(KEY_F5)
	key(KEY_N)
	assert(not s.active_b)
	key(KEY_F9)
	assert(not s.has_helo and s.active_b and s.wing.target==0 and s.scout.repeat_area)
	DirAccess.remove_absolute(p.slot)
	for j in 350:
		if s.scout.flights==2: break
		fast()
		await process_frame
	assert(s.scout.flights==2 and s.scout.packs==0)
	key(KEY_N)
	key(KEY_G)
	assert(not s.scout.repeat_area and s.scout.target==-2)
	for j in 60:
		if s.scout.target==-1 and s.wing.target==-1: break
		fast()
		await process_frame
	assert(p.world.recovered() and not s.scout.lost and not s.wing.lost)
	print("Pair patrol passed")
	quit()
