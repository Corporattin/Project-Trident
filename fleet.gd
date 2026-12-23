extends RefCounted

const SHIPS = ["Glasgow","Brilliant"]
const SYSTEMS = ["Sea Dart","Sea Wolf"]
const RANGE = [245,121]
var pos = [Vector2(430,360),Vector2(520,445)]
var dest = pos.duplicate()
var ammo = [9,8]
var enabled = [true,true]
var reload = [0,0]
var kills = [0,0]
var tracks = []
var shots = []
var logbook = ["Defend both ships through three raids."]
var hp = [3,3]
var tick = 0
var wave = 0
var result = ""
var rng = RandomNumberGenerator.new()

func _init(seed_value=1982):
	rng.seed = seed_value
	spawn()

func spawn():
	wave += 1
	logbook.push_front("Raid %d   /   Tracks acquired" % wave)
	for i in range(3+wave):
		var a = [0.0,3.14,0.0][wave-1] + (i-2)*0.15
		if wave == 3 and i%2:
			a += PI
		tracks.append({"p":Vector2(470,410)+Vector2.from_angle(a)*420,"target":i%2,"busy":false})

func step():
	if result != "":
		return
	tick += 1
	for j in 2:
		pos[j] = pos[j].move_toward(dest[j],0.9)
		reload[j] = maxi(0,reload[j]-1)
	for t in tracks.duplicate():
		t.p = t.p.move_toward(pos[t.target],1.6)
		if t.p.distance_to(pos[t.target]) < 10:
			hp[t.target] -= 1
			logbook.push_front(SHIPS[t.target]+"   /   Hit")
			tracks.erase(t)
			if hp[t.target] <= 0:
				result = "Ship lost"
				return
	for s in shots.duplicate():
		var t = s.track
		s.p = s.p.move_toward(t.p,9)
		if not tracks.has(t):
			shots.erase(s)
		elif s.p.distance_to(t.p)<1:
			shots.erase(s)
			t.busy = false
			if rng.randf() < [0.71,0.84][s.ship]:
				kills[s.ship] += 1
				tracks.erase(t)
				logbook.push_front(SYSTEMS[s.ship]+"   /   Intercept")
			else:
				logbook.push_front(SYSTEMS[s.ship]+"   /   Miss")
	for j in 2:
		if not enabled[j] or reload[j] or not ammo[j]:
			continue
		var closest = RANGE[j]
		var pick = null
		for t in tracks:
			var d = pos[j].distance_to(t.p)
			if not t.busy and d <= closest:
				pick = t
				closest = d
		if pick != null:
			pick.busy = true
			shots.append({"p":pos[j],"track":pick,"ship":j})
			ammo[j] -= 1
			reload[j] = [36,16][j]
	if tracks.is_empty():
		if wave == 3:
			result = "Watch complete"
		else:
			spawn()

