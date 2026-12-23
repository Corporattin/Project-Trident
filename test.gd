extends SceneTree
func _initialize():
	for mask in 4:
		var f = preload("res://fleet.gd").new()
		f.enabled = [bool(mask&1),bool(mask&2)]
		for i in 2000:
			f.step()
			if f.result != "":
				break
		print(mask," ",f.result," ",f.hp," ",f.kills," ",f.ammo)
		if (mask == 3 and f.kills != [9,6]) or (mask < 3 and f.result != "Ship lost") or f.result == "" or f.ammo.min()<0:
			quit(1)
			return
	quit()

