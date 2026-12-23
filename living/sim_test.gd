extends SceneTree
const Sim = preload("res://living/world.gd")
func _initialize():
	for n in [101,235,721,487,922,120,333,404]:
		var w = Sim.new(n)
		var s = w.s
		assert(s.contacts.size()>=30)
		assert(w.board(0).begins_with("Hail"))
		assert(w.resolve(0,true).begins_with("Inspect"))
		assert(w.route(Vector2(18,12)).begins_with("Unsafe"))
		assert(w.route(Vector2(1,2))=="Course plotted")
		for i in 100:
			w.step()
		var dest = s.contacts[0]
		w.follow(0,true)
		for j in 2400:
			w.step()
			if s.own.distance_to(dest.pos)<1.5 and dest.known:
				break
		assert(dest.known and s.own.distance_to(dest.pos)<1.5)
		w.hail(0)
		w.board(0)
		assert(s.board==0)
		var path = ProjectSettings.globalize_path("res://.verify-slot")
		assert(w.save_slot(path))
		assert(w.save_slot(path))
		var other = Sim.new(7)
		assert(other.load_slot(path))
		DirAccess.remove_absolute(path)
		for j in 121:
			w.step()
			other.step()
		assert(s==other.s)
		assert(dest.stage=="Evidence")
		w.resolve(0,dest.report.begins_with("Undeclared"))
		assert(s.correct==1)
		print("Seed ",n," first case ",w.stamp()," collisions ",s.collisions)
	var idle = Sim.new(522)
	for j in 10800:
		idle.step()
	assert(idle.s.result=="Watch expired" and idle.s.missed==2)
	assert(idle.s.exits>0)
	print("Simulation passed")
	quit()

