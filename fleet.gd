extends RefCounted

const SHIPS = ["Glasgow","Brilliant"]
const SYSTEMS = ["Sea Dart","Sea Wolf"]
const RANGE = [245,121]
# Fictional alternatives for the exercise. Zero preserves the original scenario.
const FITS = ["Standard","Magazine","Point gun","Decoys"]
const AUX_RANGE = [0,0,67,35]
var modules = [0,0]
var aux = [0,0]
var aux_kills = [0,0]
var lockout = [0,0]
var base_ammo = [9,8]
var pulses = []
var formation = false
var heading = [-PI/2,-PI/2]
var history = []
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

func fit(i,j):
	if tick!=0: return
	modules[i] = j
	ammo[i] = base_ammo[i]+[0,3,-2,-1][j]
	aux[i] = [0,0,4,3][j]

func set_link(on):
	formation = on
	if on:
		logbook.push_front("Formation linked")
	else:
		logbook.push_front("Independent navigation")

func move(i,point):
	var lo = Vector2(100,155)
	var hi = Vector2(820,665)
	if not formation:
		dest[i] = point.clamp(lo,hi)
		return
	var delta = point-dest[i]
	delta = delta.clamp(lo-dest[0].min(dest[1]),hi-dest[0].max(dest[1]))
	dest[0] += delta
	dest[1] += delta

func pulse(a,b,col):
	pulses.append({"a":a,"b":b,"t":tick,"color":col})

func record():
	# A small read-only view of this tick. Objects in the live simulation keep moving.
	var frame = {"tick":tick, "wave":wave, "result":result, "formation":formation,
		"tracks":[], "shots":[], "pulses":pulses.duplicate(), "logbook":logbook.slice(0,6)}
	for k in ["pos","dest","heading","ammo","enabled","kills","hp","modules","aux","aux_kills","reload","lockout"]:
		frame[k] = get(k).duplicate()
	for track in tracks: frame.tracks.append({"p":track.p,"target":track.target})
	for shot in shots: frame.shots.append({"p":shot.p,"ship":shot.ship,"aim":shot.aim})
	history.append(frame)

func close_defence():
	for i in 2:
		lockout[i] = maxi(0,lockout[i]-1)
		if not enabled[i] or lockout[i]>0 or aux[i]==0: continue
		var local = modules[i]==2
		var nearest = float(AUX_RANGE[modules[i]])
		var pick = null
		for t in tracks:
			if not local and t.target!=i: continue
			var d = pos[i].distance_to(t.p)
			if d<nearest and (not t.busy or d<24):
				nearest = d
				pick = t
		if pick==null: continue
		aux[i] -= 1
		lockout[i] = 22 if local else 16
		var success = rng.randf() < (.75 if local else .82)
		pulse(pos[i],pick.p,"ffdf91" if local else "bdacff")
		logbook.push_front(SHIPS[i]+"  /  "+FITS[modules[i]]+(" stopped" if success else " failed"))
		if success:
			tracks.erase(pick)
			kills[i] += 1
			aux_kills[i] += 1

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
	if tick==0: record()
	advance()
	record()

func advance():
	tick += 1
	pulses = pulses.filter(func(fx):return tick-fx.t<12)
	for j in 2:
		if pos[j]!=dest[j]: heading[j] = pos[j].direction_to(dest[j]).angle()
		pos[j] = pos[j].move_toward(dest[j],.9)
		reload[j] = maxi(0,reload[j]-1)
	for t in tracks.duplicate():
		t.p = t.p.move_toward(pos[t.target],1.6)
		if t.p.distance_to(pos[t.target]) < 10:
			hp[t.target] -= 1
			pulse(t.p,pos[t.target],"ff725a")
			logbook.push_front(SHIPS[t.target]+"   /   Hit")
			tracks.erase(t)
			if hp[t.target] <= 0:
				result = "Ship lost"
				return
	for s in shots.duplicate():
		var t = s.track
		s.aim = t.p
		s.p = s.p.move_toward(t.p,9)
		if not tracks.has(t):
			shots.erase(s)
		elif s.p.distance_to(t.p)<1:
			shots.erase(s)
			t.busy = false
			if rng.randf() < [0.71,0.84][s.ship]:
				kills[s.ship] += 1
				pulse(s.p,s.p,"4affdf")
				tracks.erase(t)
				logbook.push_front(SYSTEMS[s.ship]+"   /   Intercept")
			else:
				logbook.push_front(SYSTEMS[s.ship]+"   /   Miss")
	close_defence()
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
			shots.append({"p":pos[j],"track":pick,"ship":j,"aim":pick.p})
			ammo[j] -= 1
			reload[j] = [36,16][j]+(10 if modules[j]==1 else 0)
	if tracks.is_empty():
		if wave == 3:
			result = "Watch complete"
		else:
			spawn()
