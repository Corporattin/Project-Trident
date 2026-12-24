extends "res://living/playthrough.gd"
func run():
	p = load("res://living/Blue.tscn").instantiate()
	root.add_child(p)
	p.menu_seed = 62123
	p.slot = ProjectSettings.globalize_path("res://.verify-slot-depart")
	for j in 5: await process_frame
	mouse(176,363)
	await RenderingServer.frame_post_draw
	mouse(1110,665)
	await snap("departure")
	assert(p.departure==p.plan_map.ports[0].mooring and p.planned_legs)
	var land = p.preview_xy(Vector2(12,9))
	mouse(land.x,land.y)
	assert(p.plan_error!="")
	mouse(895,665)
	mouse(370,390)
	await RenderingServer.frame_post_draw
	mouse(1150,666)
	assert(p.departure==p.plan_map.ports[1].mooring)
	await snap("sailing-north")
	mouse(170,390)
	await RenderingServer.frame_post_draw
	var start = p.preview_xy(Vector2(28,30))
	var goal = p.preview_xy(Vector2(38,24))
	mouse(start.x,start.y)
	mouse(goal.x,goal.y,2)
	assert(p.departure.distance_to(Vector2(28,30))<.1 and p.destination.distance_to(Vector2(38,24))<.1)
	mouse(895,665)
	mouse(1110,665)
	mouse(219,657)
	await RenderingServer.frame_post_draw
	if not s.paused: key(KEY_SPACE)
	assert(s.own.distance_to(s.departure)<.01 and s.path)
	assert(p.ocean.wave_gain<.45)
	var linked = s.contacts.filter(func(c):return c.has("lane"))
	assert(linked.size()==14)
	var loc = linked[0].pos
	for j in 16:
		fast()
		await process_frame
	if not s.paused: key(KEY_SPACE)
	assert(s.own.distance_to(s.departure)>.1 and linked[0].pos!=loc)
	key(KEY_F5)
	key(KEY_F9)
	assert(s.paused and s.departure!=p.world.HOME and s.contacts[linked[0].id].pos==linked[0].pos)
	DirAccess.remove_absolute(p.slot)
	await snap("outbound")
	for j in 710:
		if not s.path: break
		fast()
		await process_frame
	assert(s.own.distance_to(p.world.HOME)<.1 and s.collisions==0)
	assert(p.ocean.shelter<.01)
	print("Departure replay passed")
	quit()
