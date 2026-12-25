extends RefCounted

signal missile_launched(site)
signal impact(hit,point)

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
# Immutable visual samples survive missile removal and replay seeks.
var traces = []
func trace(kind,point,height):
	traces.append({"kind":kind,"p":point,"y":height,"t":tick})

func ignition(site):
	trace("launch",BATTERY if site==2 else pos[site],14 if site==2 else 9)
	missile_launched.emit(site)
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
const DC = preload("res://damage.gd")
var damage = [DC.fresh(),DC.fresh()]
var tick = 0
var wave = 0
var result = ""
var rng = RandomNumberGenerator.new()

# Fictional chart coordinates only. The relief ship follows its own route.
const PIER = Vector2(474,220)
const BATTERY = Vector2(474,162)
const SITES = [Vector2(60,180),Vector2(871,180)]
const COVER = 263
var harbor = false
var shore_auto = true
var shore_stock = 7
var shore_stops = 0
var shore_wait = 0

func _init(seed_value=1982,coastal=false):
	harbor = coastal
	if harbor:
		pos.append(Vector2(474,566))
		damage.append(DC.fresh())
		logbook = ["Escort Mercy to the pier."]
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
	var lo = Vector2(100,211 if harbor else 155)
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
		"traces":traces.duplicate(), "tracks":[], "shots":[], "pulses":pulses.duplicate(), "logbook":logbook.slice(0,6)}
	for key in ["shore_auto","shore_stock","shore_stops","shore_wait"]:
		frame[key] = get(key)
	for k in ["pos","dest","heading","ammo","enabled","kills","modules","aux","aux_kills","reload","lockout"]:
		frame[k] = get(k).duplicate()
	frame.damage = damage.duplicate(true)
	for track in tracks: frame.tracks.append({"p":track.p,"kind":track.kind,"target":track.target})
	for shot in shots: frame.shots.append({"p":shot.p,"ship":shot.ship,"aim":shot.aim})
	history.append(frame)

func close_defence():
	for i in 2:
		lockout[i] = maxi(0,lockout[i]-1)
		if not DC.output(damage[i],7) or not enabled[i] or lockout[i]>0 or aux[i]==0: continue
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
		var success = rng.randf() < (.75 if local else .82)*DC.output(damage[i],7)
		pulse(pos[i],pick.p,"ffdf91" if local else "bdacff")
		logbook.push_front(SHIPS[i]+"  /  "+FITS[modules[i]]+(" stopped" if success else " failed"))
		if success:
			trace("burst",pick.p,32)
			impact.emit(false,pick.p)
			tracks.erase(pick)
			kills[i] += 1
			aux_kills[i] += 1

func spawn():
	wave += 1
	logbook.push_front("Raid %d   /   Tracks acquired" % wave)
	for i in range(3+wave):
		if harbor:
			var site = i%2 if wave==3 else wave-1
			var start = SITES[site]+Vector2((i-2)*13,abs(i-2)*-8)
			tracks.append({"kind":(wave+i)%2,"p":start,"target":site if i==1 else 2,"busy":false})
			continue
		var a = [0.0,3.14,0.0][wave-1] + (i-2)*0.15
		if wave == 3 and i%2:
			a += PI
		tracks.append({"kind":(wave+i)%2,"p":Vector2(470,410)+Vector2.from_angle(a)*420,"target":i%2,"busy":false})

func step():
	if result != "":
		return
	if tick==0: record()
	advance()
	record()

func battery_step():
	shore_wait = maxi(0,shore_wait-1)
	if not shore_auto or shore_wait or not shore_stock: return
	var best = INF
	var pick = null
	for t in tracks:
		if t.busy or BATTERY.distance_to(t.p)>COVER: continue
		var d = t.p.distance_to(pos[t.target])
		if d<best:
			best = d
			pick = t
	if pick!=null:
		pick.busy = true
		shots.append({"p":BATTERY,"track":pick,"ship":2,"aim":pick.p})
		shore_stock -= 1
		ignition(2)
		shore_wait = 33

func advance():
	tick += 1
	traces = traces.filter(func(sample):return tick-sample.t<32)
	var foundering = false
	for i in damage.size():
		DC.advance(damage[i])
		if damage[i].sink>=80:
			result = "Relief ship lost" if i==2 else "Ship lost"
			return
		if damage[i].sink: foundering = true
	if harbor: pos[2] = pos[2].move_toward(PIER,.44*DC.drive(damage[2]))
	pulses = pulses.filter(func(fx):return tick-fx.t<12)
	for j in 2:
		if pos[j]!=dest[j]: heading[j] = pos[j].direction_to(dest[j]).angle()
		pos[j] = pos[j].move_toward(dest[j],.9*DC.drive(damage[j]))
		reload[j] = maxi(0,reload[j]-1)
	for t in tracks.duplicate():
		if tick%2==0: trace("inbound",t.p,32)
		t.p = t.p.move_toward(pos[t.target],1.6)
		if t.p.distance_to(pos[t.target]) < 10:
			trace("hit",t.p,9)
			impact.emit(true,t.p)
			var course = heading[t.target] if t.target<2 else -PI/2
			var d = damage[t.target]
			if d.sink:
				tracks.erase(t)
				continue
			DC.strike(d,pos[t.target].direction_to(t.p).angle()-course,t.kind)
			if d.sink: foundering = true
			pulse(t.p,pos[t.target],"ff725a")
			logbook.push_front(("Mercy" if t.target==2 else SHIPS[t.target])+" / "+DC.ZONES[d.zone]+" / "+DC.TYPES[t.kind])
			tracks.erase(t)
	for s in shots.duplicate():
		var t = s.track
		trace("exhaust",s.p,22)
		s.aim = t.p
		s.p = s.p.move_toward(t.p,9)
		if not tracks.has(t):
			shots.erase(s)
		elif s.p.distance_to(t.p)<1:
			shots.erase(s)
			t.busy = false
			var system = "Shore battery" if s.ship==2 else SYSTEMS[s.ship]
			if rng.randf() < [0.71,0.84,0.79][s.ship]:
				if s.ship==2: shore_stops += 1
				else: kills[s.ship] += 1
				trace("burst",s.p,28)
				impact.emit(false,s.p)
				pulse(s.p,s.p,"4affdf")
				tracks.erase(t)
				logbook.push_front(system+"   /   Intercept")
			else:
				logbook.push_front(system+"   /   Miss")
	close_defence()
	if harbor: battery_step()
	for j in 2:
		var service = DC.launcher(damage[j])
		if not service or not enabled[j] or reload[j] or not ammo[j]:
			continue
		var closest = RANGE[j]*DC.radar(damage[j])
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
			ignition(j)
			reload[j] = ceili(([36,16][j]+(10 if modules[j]==1 else 0))/service)
	if foundering: return
	if tracks.is_empty():
		if wave == 3:
			if harbor and pos[2]!=PIER:
				if logbook[0]!="Channel clear. Mercy inbound.":
					logbook.push_front("Channel clear. Mercy inbound.")
				return
			result = "Harbor secure" if harbor else "Watch complete"
		else:
			spawn()
