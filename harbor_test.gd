extends SceneTree
const Fleet = preload("res://fleet.gd")

func _initialize():
	for mode in 4:
		var run = Fleet.new(1982,true)
		run.shore_auto = mode%2==0
		if mode>=2: run.enabled = [false,false]
		for i in 1300:
			run.step()
			if run.result: break
		print(mode," ",run.result," ",run.tick," ",run.damage.map(func(d):return d.hits)," ",run.kills," battery ",run.shore_stops," stock ",run.shore_stock)
		assert(run.result!="")
		assert(run.history[0].pos[2]==Vector2(474,566))
		assert(run.history[-1].shore_stops==run.shore_stops)
		if not run.shore_auto: assert(run.shore_stock==7)
		if mode==0:
			assert(run.result=="Harbor secure" and run.pos[2]==Fleet.PIER)
			assert(run.shore_stops>0 and run.kills[0]+run.kills[1]>0)
		if mode==3: assert(run.result=="Relief ship lost")
	for seed_id in [1982,77]:
		for auto in [true,false]:
			var wins = 0
			for a in 4:
				for b in 4:
					var run = Fleet.new(seed_id,true)
					run.shore_auto = auto
					if seed_id==77: run.base_ammo = [7,7]
					run.fit(0,a)
					run.fit(1,b)
					for i in 1300:
						run.step()
						if run.result: break
					assert(run.result!="")
					assert(run.shore_stock>=0 and run.shore_stops<=7-run.shore_stock)
					if not auto: assert(run.shore_stock==7)
					if run.result=="Harbor secure":
						wins += 1
						assert(run.pos[2]==Fleet.PIER and run.tracks.is_empty())
						assert(run.kills[0]+run.kills[1]+run.shore_stops+run.damage[0].hits+run.damage[1].hits+run.damage[2].hits==15)
			print("Harbor ",seed_id," battery ",auto," secured ",wins,"/16")
	var moved_wins = 0
	for y in [220,250,280,310,340,370,400]:
		var run = Fleet.new(77,true)
		run.base_ammo = [7,7]
		run.fit(0,0)
		run.fit(1,0)
		run.move(1,Vector2(560,y))
		for i in 1200:
			run.step()
			if run.result: break
		if run.result=="Harbor secure": moved_wins += 1
		print(y," ",run.result," ",run.damage.map(func(d):return d.hits)," ",run.kills," ",run.shore_stops)
	assert(moved_wins>0)
	print("Harbor sweep passed")
	quit()
