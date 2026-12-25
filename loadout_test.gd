extends SceneTree
const Fleet = preload("res://fleet.gd")
func _initialize():
	var victories = 0
	var total = 0
	var supplied = [0,0,0,0]
	for seed_id in [77,1982]:
		for a in 4:
			for b in 4:
				var run = Fleet.new(seed_id)
				if seed_id==77: run.base_ammo = [7,7]
				run.fit(0,a)
				run.fit(1,b)
				var stores = run.ammo.duplicate()
				run.step()
				run.fit(0,(a+1)%4)
				assert(run.modules==[a,b] and stores==run.ammo)
				for i in 1400:
					run.step()
					if run.result: break
				assert(run.result!="")
				assert(run.history.size()==run.tick+1)
				assert(run.history[0].ammo==stores and run.history[-1].damage==run.damage)
				for i in 2:
					assert(run.ammo[i]>=0 and run.aux[i]>=0)
					assert(run.kills[i]-run.aux_kills[i]<=stores[i]-run.ammo[i])
					supplied[run.modules[i]] += run.aux_kills[i]
				if run.result=="Watch complete":
					victories+=1
					assert(run.kills[0]+run.kills[1]+run.damage[0].hits+run.damage[1].hits==15)
				total+=1
				print(seed_id," ",run.modules," stopped ",run.kills," hits ",run.damage.map(func(d):return d.hits))
	assert(total==32 and supplied[2]>0 and supplied[3]>0)
	var together = Fleet.new()
	together.set_link(true)
	var space = together.dest[1]-together.dest[0]
	for station in [Vector2(0,0),Vector2(680,880),Vector2(10,350)]:
		together.move(1,station)
		assert(together.dest[1]-together.dest[0]==space)
		for point in together.dest: assert(Rect2(100,155,721,511).has_point(point))
	print("Loadout matrix passed  ",victories," of ",total," survived. Auxiliary stops ",supplied)
	quit()
