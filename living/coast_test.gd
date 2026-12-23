extends SceneTree
const Sim = preload("res://living/world.gd")
func _initialize():
	for zone in 3:
		var w = Sim.new(62123,zone,zone%2)
		var s = w.s
		var map = w.geo
		assert(map.water(s.own))
		assert(map.depth_at(s.own)>0)
		for edge in [Vector2(72,48),Vector2(30,48),Vector2(72,0),Vector2.ZERO]:
			assert(map.depth_at(edge)>=0)
		for c in s.contacts: assert(map.water(c.pos))
		for p in map.ports:
			print(p," ",map.position_text(p.site))
			assert(map.water(p.mooring))
			assert(map.project(map.lonlat(p.site)).distance_to(p.site)<.001)
		var shore = [Vector2(12,9),Vector2(32,47),Vector2(10,47)][zone]
		assert(not map.water(shore))
		assert(w.route(shore).begins_with("Unsafe"))
		w.port(0)
		for i in 4800:
			w.step()
			if i%20==0:
				assert(map.water(s.own))
				for c in s.contacts:
					assert(c.kind==7 or map.water(c.pos))
			if not s.path: break
		print(s.own," ",s.log[0])
		assert(s.own.distance_to(map.ports[0].mooring)<.1)
		assert(w.port(0)=="Replenishing stores")
		assert(w.launch(0)=="Flight deck secured")
		for i in 361: w.step()
		assert(s.refilled and s.fuel>99)
		var path = ProjectSettings.globalize_path("res://.verify-slot-geo")
		assert(w.save_slot(path))
		var restored = Sim.new()
		assert(restored.load_slot(path))
		DirAccess.remove_absolute(path)
		assert(restored.s==s and restored.geo.region.key==map.region.key)
	var run = Sim.new(73214,0,0)
	var cape = Vector2(3,14)
	print("Cape test ",cape," water ",run.water(cape)," direct ",run.clear(run.s.own,cape)," route ",run.geo.path(run.s.own,cape))
	assert(run.water(cape) and not run.clear(run.s.own,cape))
	assert(run.route(cape)=="Course plotted")
	for j in 5100:
		run.step()
		assert(run.water(run.s.own))
		if run.s.path.is_empty(): break
	print("Position ",run.s.own,"   order ",run.s.log[0])
	assert(run.s.own.distance_to(cape)<.06)
	print("Coast checks passed")
	quit()
