extends SceneTree
const Sim = preload("res://living/world.gd")
func _initialize():
	var failures = 0
	for seed_id in [62123,12535,30210,98012,33140,11111,32199,55555,22345,12470,87800,65637]:
		var w = Sim.new(seed_id, seed_id%3,(seed_id/3)%2)
		var s = w.s
		s.set_speed = int(w.unit.limit)
		for cycle in 10800:
			w.step()
			if s.result: break
			assert(w.water(s.own))
			for k in s.calls:
				var call = s.contacts[k]
				if not w.event_active(call): continue
				if s.sortie==-1:
					w.launch(k)
				elif s.sortie==k and s.air.distance_to(call.fix)<=1.65:
					w.assist(k)
					w.recall()
			for id in s.leads:
				var c = s.contacts[id]
				if c.done: continue
				if c.stage=="Evidence":
					w.resolve(id,c.report.begins_with("Undeclared"))
				elif c.stage=="Held" and s.board==-1:
					if s.own.distance_to(c.fix)<=1.5:
						w.board(id)
					elif s.follow!=id or s.offset>1.5:
						w.follow(id,true)
				elif c.stage=="Open":
					if c.known and c.live:
						w.hail(id)
					elif s.follow!=id:
						w.follow(id)
				break
		print(seed_id," ",s.result," ",w.stamp()," hits ",s.collisions," cases ",s.correct," rescues ",s.saved)
		if s.correct<3 or s.saved<2 or s.collisions>0:
			failures += 1
			print("Position ",s.own," target ",w.target()," speed ",s.speed," selected ",s.follow," fuel ",s.fuel," log ",s.log.slice(0,4))
	assert(failures==0)
	print("Geographic sweep passed")
	quit()
