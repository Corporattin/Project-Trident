extends SceneTree
const DC = preload("res://damage.gd")

func _initialize():
	var blast = DC.fresh()
	var deep = DC.fresh()
	DC.strike(blast,0.,0)
	DC.strike(deep,0.,1)
	assert(blast.fire[0]>deep.fire[0] and deep.leak[0]>blast.leak[0])
	assert(DC.launcher(blast)==0. and DC.radar(blast)==1.)
	var flooded = deep.duplicate(true)
	deep.mode = 1
	flooded.mode = 2
	for i in 55:
		DC.advance(deep)
		DC.advance(flooded)
	assert(deep.fire[0]<flooded.fire[0] and flooded.water[0]<deep.water[0])
	var disabled = DC.fresh()
	DC.strike(disabled,1.25,0)
	assert(DC.radar(disabled)==0.)
	DC.strike(disabled,1.9,1)
	assert(DC.drive(disabled)<.5)
	var repair = DC.fresh()
	repair.hits = 1
	repair.parts[0] = 12.
	repair.parts[1] = 0.
	for i in 300: DC.advance(repair)
	assert(repair.parts[0]==70. and repair.parts[1]==0.)
	var spread = DC.fresh()
	spread.hits = 1
	spread.fire[1] = 99.
	DC.advance(spread)
	assert(spread.fire[0]>0. and spread.fire[2]>0.)
	spread.water = [100.,85.,0.,0.]
	DC.advance(spread)
	assert(spread.sink==1 and DC.drive(spread)==0.)
	for i in 79: DC.advance(spread)
	assert(spread.sink==80)
	print("Damage checks passed")
	for mask in 4:
		var f = preload("res://fleet.gd").new()
		f.enabled = [bool(mask&1),bool(mask&2)]
		for i in 2000:
			f.step()
			if f.result != "":
				break
		print(mask," ",f.result," ",f.damage.map(func(d):return d.hits)," ",f.kills," ",f.ammo)
		if (mask == 3 and f.kills != [9,6]) or (mask < 3 and f.result != "Ship lost") or f.result == "" or f.ammo.min()<0:
			quit(1)
			return
	quit()
