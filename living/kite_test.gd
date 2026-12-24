extends "res://living/playthrough.gd"

func check_compatibility():
	var sim = preload("res://living/world.gd").new(62123,0,1)
	assert(not sim.fit_scout(2))
	assert(sim.fit_scout(1))
	var file = ProjectSettings.globalize_path("res://.verify-slot-kite-old")
	sim.s.erase("scout")
	assert(sim.save_slot(file))
	var loaded = preload("res://living/world.gd").new()
	assert(loaded.load_slot(file) and loaded.s.scout.kit==0)
	assert(loaded.fit_scout(1))
	loaded.scout_order(0)
	assert(loaded.s.scout.target==0)
	loaded.step()
	assert(loaded.save_slot(file))
	var restored = preload("res://living/world.gd").new()
	assert(restored.load_slot(file) and restored.s.scout==loaded.s.scout)
	DirAccess.remove_absolute(file)

func run():
	check_compatibility()
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	for i in 5: await process_frame
	p = current_scene
	p.menu_seed = 62123
	p.slot = ProjectSettings.globalize_path("res://.verify-slot-kite")
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	mouse(566,481)
	assert(p.kit==2)
	mouse(456,224)
	assert(p.kit==1)
	await snap("kite-cutter")
	mouse(171,224)
	await RenderingServer.frame_post_draw
	mouse(566,481)
	await RenderingServer.frame_post_draw
	mouse(626,542)
	assert(p.include_helo)
	await snap("kite-fit")
	key(KEY_ENTER)
	await RenderingServer.frame_post_draw
	assert(s.scout.packs==2 and s.scout.target==-1)
	mouse(501,779)
	assert(s.scout.target==0)
	for j in 180:
		if s.contacts[0].known: break
		fast()
		await process_frame
	assert(s.contacts[0].known and s.sortie==-1 and s.own.distance_to(s.contacts[0].pos)>p.world.visual_range())
	await snap("kite-id")
	key(KEY_SPACE) if not s.paused else null
	key(KEY_K)
	await snap("kite-view")
	assert(p.kite_cam and p.kite_body.visible)
	mouse(480,400,4)
	assert(p.zoom_k<1.99)
	key(KEY_F4)
	await snap("kite-close")
	key(KEY_F4)
	key(KEY_V)
	assert(not p.kite_cam and p.chart)
	key(KEY_SPACE)
	key(KEY_G)
	for j in 120:
		if s.scout.target==-1: break
		fast()
		await process_frame
	assert(s.scout.ready>s.elapsed and s.scout.packs==1)
	key(KEY_F5)
	key(KEY_F9)
	assert(s.paused and s.scout.packs==1)
	DirAccess.remove_absolute(p.slot)
	key(KEY_Q)
	assert(s.scout.target==-1)
	for j in 50:
		if not s.scout.ready: break
		fast()
		await process_frame
	key(KEY_Q)
	assert(s.scout.flights==2)
	for j in 250:
		if s.calls.size(): break
		fast()
		await process_frame
	assert(s.calls.size()>0)
	var id = s.calls[0]
	await RenderingServer.frame_post_draw
	mouse(966,208)
	key(KEY_L)
	assert(s.sortie==id and s.scout.target==0)
	await snap("kite-rescue")
	for j in 180:
		if s.air.distance_to(s.contacts[id].fix)<1.65: break
		fast()
		await process_frame
	key(KEY_A)
	key(KEY_R)
	assert(s.saved==1 and s.scout.target==0)
	for j in 450:
		if s.scout.target==-1 and s.sortie==-1 and not s.scout.ready: break
		fast()
		await process_frame
	assert(s.scout.target==-1 and not s.scout.lost and s.scout.charge==2700 and s.scout.packs==0 and s.sortie==-1)
	print("Kite patrol passed")
	quit()
