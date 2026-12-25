extends RefCounted
# Simulation units: nautical miles east/south, knots, seconds since 14:00.
const SIZE = Vector2(72,48)
const ORBIT = -3
const SEARCH_RADIUS = 1.5
const HOME = Vector2(36,24)
const REEFS = [Vector2(18,12),Vector2(54,36)]
const SHOAL = 2.2
const LIMIT = 21600
const RATES = [1,5,15,30,60]
const TYPES = ["Container","Tanker","Fisher","Yacht","Freighter","Cutter","Patrol ship","Airliner"]
const PORTS = ["Kingston","Colón","San Juan","Cartagena","Bridgetown","Miami","Curaçao","Belize City"]
const FLAGS = ["Panama","Bahamas","Jamaica","Colombia","Curaçao","USA","Barbados","Belize"]
const LOADS = ["Containers","Fuel oil","Catch","Passengers","Dry goods","Relief stores","Patrol","Passengers"]
const PREFIX = ["Coral","Silver","North","Morning","Royal","Blue","Sea","Cape","Isla","Jade","Amber","Port"]
const SUFFIX = ["Bay","Star","Skye","Runner","Lark","Wave","Dawn","Crown","Fortune","Tide","Rose","Key","Light"]
const HEADINGS = ["E","SE","S","SW","W","NW","N","NE"]
const Shipping = preload("res://living/shipping.gd")
const Map = preload("res://living/geography.gd")
var geo
# Installed by the career owner on departure and restore. Empty in standalone patrols.
var modules = []
var unit
var s: Dictionary
static func ships():
	return JSON.parse_string(FileAccess.get_file_as_string("res://living/catalogue.json"))

var rng = RandomNumberGenerator.new()
var alert = false

func _init(number=1,zone=-1,hull=0,start=HOME,goal=HOME):
	geo = Map.new(zone) if zone>=0 else null
	unit = ships()[hull]
	rng.seed = number
	s = {
		"departure":start,"destination":goal,"wing":new_scout(),"active_b":false,"deck_until":0,"bench_until":0,"scout":new_scout(), "version":1, "zone":zone, "hull":hull, "service":0, "refilled":false, "inlet":-1,
		"weather_y":rng.randi_range(12,36) if geo else 24, "number":number, "elapsed":0, "own":HOME, "speed":0.0, "set_speed":int(unit.cruise),
		"course":-PI/2, "path":[], "follow":-1, "offset":1.35, "station":0, "turn":0, "fuel":100.0,
		"contacts":[], "leads":[], "calls":[], "log":[], "result":"", "selected":0,
		"search":HOME, "leg":0, "air_heading":0.0, "ready_at":0,
		"has_helo":true, "air":HOME, "sortie":-1, "air_left":int(unit.reserve), "board":-1, "finish":0,
		"inspections":0, "errors":0, "collisions":0, "saved":0, "missed":0, "seized":0,
		"correct":0, "clear":0, "exits":0, "last_hit":-300, "guard":-1, "guard_side":1.0, "avoiding":false,
		"weather_at":rng.randi_range(4200,6600), "forecast":false, "sunset":false,
		"rate":1, "assist":"Slow", "last_event":"", "paused":false
	}
	var first = rng.randf_range(-PI,PI)
	var legal = rng.randi_range(0,2)
	for i in 3:
		var dir = Vector2.from_angle(first + i*TAU/3.0)
		var p = HOME+dir*[6.8,12.0,18.0][i]
		if not clear(HOME,p):
			p = HOME+dir*14.0
		if geo:
			while not clear(HOME,p):
				dir = dir.rotated(.37)
				p = HOME+dir*12.0
		var c = create(i,[4,2,0][(i+number)%3],p,dir.orthogonal()*rng.randf_range(4,8))
		c.lead = true
		c.illicit = i!=legal
		c.signal = "Unmatched seal" if rng.randf()<.5 else "Duplicate registry"
		c.live = true
		c.lock = 1
		s.leads.append(i)
	for i in range(3,5):
		var c = create(i,3 if i==3 else 2,HOME+Vector2(7,5) * (1 if i==3 else -1),Vector2(-2,1) if i==3 else Vector2(2,-1))
		c.call_at = (1500 if i==3 else 8400)+rng.randi_range(0,800)
		c.signal = "Medical evacuation" if i==3 else "Engine failure"
	for i in range(5,45):
		var kind = [0,1,2,3,4,0,2,4,5,6,7,0,2][(i+number)%13]
		var loc = Vector2(rng.randf_range(1,71),rng.randf_range(1,47))
		while not water(loc) or loc.distance_to(HOME)<3:
			loc = Vector2(rng.randf_range(1,71),rng.randf_range(1,47))
		var vel = Vector2.from_angle(rng.randf_range(0,TAU))*[16,13,6,10,12,19,18,225][kind]
		create(i,kind,loc,vel)
	if geo:
		s.own = start
		s.air = start
		s.scout.pos = start
		Shipping.populate(self)
		if not start.is_equal_approx(goal):
			var legs = geo.path(start,goal)
			if legs:
				s.course = start.direction_to(legs[0]).angle()
				route(goal)
				note("Outbound leg plotted. X stops, right-click to divert.")
	s.random_state = rng.state
	note("On watch. Check all three registry leads.")
	sense()

func create(id,kind,p,v):
	var index = (id*17+s.number)%156
	var a = rng.randi_range(0,7)
	var c = {"id":id, "kind":kind,"name":PREFIX[index%12]+" "+SUFFIX[int(index/12.0)],
		"flag":FLAGS[rng.randi_range(0,7)],"from":PORTS[a],"to":PORTS[(a+rng.randi_range(1,7))%8],
		"pos":p, "vel":v, "live":false, "fix":p, "seen":0, "lock":0, "known":false,
		"lead":false, "illicit":false, "call_at":0, "deadline":0, "signal":"",
		"stage":"Open", "held":false, "reacted":false, "report":"", "done":false, "bumps":0}
	s.contacts.append(c)
	return c

func stamp(when=-1):
	var seconds = s.elapsed if when<0 else when
	return "%02d:%02d"%[(14+int(seconds/3600.0))%24,int(seconds/60.0)%60]

func duration(seconds):
	return "%02dh %02dm"%[int(seconds/3600.0),int(seconds/60.0)%60]

func code(i):
	return "T%02d"%(i+1)

func note(msg,important=false):
	s.log.push_front(stamp()+"   "+msg)
	if s.log.size()>150:
		s.log.pop_back()
	if important:
		s.last_event = msg
		if s.assist!="Off":
			alert = true
			s.rate = mini(1,s.rate)
			if s.assist=="Pause":
				s.paused = true

func water(p):
	if geo: return geo.water(p)
	if p.x<0 or p.x>SIZE.x or p.y<0 or p.y>SIZE.y:
		return false
	for r in REEFS:
		if p.distance_to(r)<=SHOAL:
			return false
	return true

func clear(a,b):
	if geo: return geo.clear(a,b)
	if not water(b):
		return false
	for r in REEFS:
		if Geometry2D.get_closest_point_to_segment(r,a,b).distance_to(r)<SHOAL+.02:
			return false
	return true

func detour(a,b):
	if geo: return geo.steer(a,b)
	if clear(a,b):
		return b
	var best = a
	var cost = INF
	for r in REEFS:
		for j in 16:
			var p = r+Vector2.from_angle(j*PI/8)*3.4
			if clear(a,p) and clear(p,b) and a.distance_to(p)+p.distance_to(b)<cost:
				cost = a.distance_to(p)+p.distance_to(b)
				best = p
	if best==a:
		for r in REEFS:
			if Geometry2D.get_closest_point_to_segment(r,a,b).distance_to(r)<=SHOAL+.02:
				for j in 16:
					var p = r+Vector2.from_angle(j*PI/8)*3.4
					if clear(a,p) and p.distance_to(b)<cost:
						cost = p.distance_to(b)
						best = p
	return best

func front():
	var t = (s.elapsed-s.weather_at)/2400.0
	return Vector2(100.0*t-14,s.weather_y+sin(t*TAU)*5)

func in_squall(p):
	return weather() and (geo==null or front().distance_to(p)<17.0)

func weather():
	return s.elapsed>=s.weather_at and s.elapsed<s.weather_at+2400

func visual_range():
	return (1.25 if "eo" in modules else 1.) * (3.3 if in_squall(s.own) else 6.0) * (.72 if s.elapsed>=14400 else 1.0)

func radar():
	return 14.0 if in_squall(s.own) else 22.0

func bearing(v):
	return posmod(roundi(rad_to_deg(v.angle()))+90,360)

func event_active(c):
	return c.deadline>0 and not c.done

func port(idx):
	if not geo or s.result!="" or s.board>=0 or s.service>0:
		return "Port order unavailable"
	var where = geo.ports[idx]
	if s.own.distance_to(where.mooring)>.95:
		var message = route(where.mooring)
		if message!="Course plotted": return message
		s.inlet = idx
		note("En route to "+where.name+" anchorage.")
		return "Press P again on arrival to replenish"
	if s.refilled: return "Resupply already used"
	if not recovered(): return "Recover Kite before resupply"
	if s.sortie!=-1: return "Recover aircraft before resupply"
	stop()
	s.service = s.elapsed+720
	note(where.name+" • 12 min alongside.")
	return "Replenishing stores"

var route_accepted = false

func route(p,append=false):
	route_accepted = false
	if s.service>0: return "Replenishing stores at anchor"
	if s.board>=0 or s.result!="":
		return "Finish boarding before moving"
	if not water(p):
		return "Unsafe point • choose open water"
	if geo and geo.path(s.path.back() if append and s.path else s.own,p).is_empty():
		return "No safe passage • choose open water"
	s.inlet = -1
	if not append:
		s.path.clear()
	s.follow = -1
	s.path.append(p)
	route_accepted = true
	return "Course plotted"

func stop():
	s.inlet = -1
	s.follow = -1
	s.path.clear()
	s.speed = 0.0
	s.turn = 0
	s.guard = -1
	s.avoiding = false

func follow(i,close_in=false):
	var c = s.contacts[i]
	if s.service>0: return "Replenishing stores at anchor"
	if s.board>=0 or s.result!="":
		return "Boarding in progress"
	if c.kind==7 or c.lock==0:
		return "Select a surface track"
	s.path.clear()
	s.inlet = -1
	s.follow = i
	s.offset = .88 if close_in else 1.65
	return ("Closing on " if close_in else "Shadowing ")+code(i)

func target():
	if s.follow>=0:
		var c = s.contacts[s.follow]
		var goal = c.fix.move_toward(s.own,s.offset)
		if c.live and not c.held and s.station!=0 and s.offset>1.5:
			var angle = [0.0,PI,-PI/2,PI/2][s.station]
			var place = c.fix+c.vel.normalized().rotated(angle)*s.offset
			if water(place): goal = place
		return goal if water(goal) else c.fix
	return s.path[0] if s.path else s.own

# Leave room for crossing traffic while under a follow order. Hold one side
# until clear so a moving vessel cannot flip the order each simulation tick.
func traffic_guard(point):
	if s.follow<0 or point.distance_to(s.own)<.08:
		s.guard = -1
		return point
	var forward = s.own.direction_to(point)
	var lateral = forward.orthogonal()
	if s.guard>=0:
		var d = s.contacts[s.guard].pos-s.own
		if d.length()>1.4 or d.dot(forward)<-.06 or absf(d.dot(lateral))>.56:
			s.guard = -1
	if s.guard<0:
		for c in s.contacts:
			if c.kind==7 or c.id==s.follow:
				continue
			var d = c.pos-s.own
			if d.length_squared()>1.0 or d.dot(forward)<0 or absf(d.dot(lateral))>.38:
				continue
			s.guard = c.id
			s.guard_side = -1.0 if d.dot(lateral)>0 else 1.0
			break
	if s.guard>=0:
		var flank = s.contacts[s.guard].pos+lateral*s.guard_side*.72
		if clear(s.own,flank):
			return flank
	return point

func helm(seconds):
	if s.board>=0 or s.service>0:
		return
	var dest = target()
	# Blend into the leader's velocity before reaching station. A radial
	# waypoint alone stalls on crossing tracks as the bearing swings around.
	var match_speed = -1.
	if s.follow>=0:
		var lead = s.contacts[s.follow]
		var error = dest-s.own
		if lead.live and not lead.held and lead.vel.length()>1. and error.length()<.56:
			if s.station==0 or s.offset<1.5:
				var line = lead.fix-s.own
				error = line.normalized()*(line.length()-s.offset)
			var blend = 1.-smoothstep(.24,.56,error.length())
			var velocity = error*30.+lead.vel*blend
			var ahead = s.own+velocity.normalized()*.24
			if blend>0. and velocity.length()>.1 and clear(s.own,ahead):
				dest = ahead
				match_speed = lerpf(s.set_speed,velocity.length(),blend)
	var point = detour(s.own,dest)
	s.avoiding = point!=dest
	point = traffic_guard(point)
	var gap = s.own.distance_to(point)
	var desired = s.set_speed
	if gap<.055 and s.avoiding and geo and gap<.001:
		stop()
		note("No clear route. Replot in open water.",true)
		return
	if gap<(.014 if s.avoiding else .055):
		desired = 0.0
		if s.path and not s.avoiding:
			s.path.pop_front()
			if not s.path:
				if s.inlet>=0:
					note("At anchorage." if s.refilled else "At anchorage. P to replenish.",true)
				else:
					note("Waypoint reached. Holding position.")
		if s.follow>=0 and not s.contacts[s.follow].live:
			stop()
			note("Last known position reached. Track lost.",true)
	var change = 0.0
	if gap>.001:
		change = wrapf((point-s.own).angle()-s.course,-PI,PI)
		s.course += clampf(change,-unit.turn*seconds,unit.turn*seconds)
	s.turn = signf(change) if absf(change)>.03 else 0
	if s.follow>=0 and gap>.055 and s.guard<0 and not s.avoiding:
		var leader = s.contacts[s.follow]
		var steady = 0.0 if leader.held or not leader.live else leader.vel.length()
		desired = minf(desired,match_speed if match_speed>=0. else steady+maxf(3.0,gap*22.0))
	if s.guard>=0:
		desired = minf(desired,14)
	if absf(change)>.42:
		desired = minf(desired,5)
	s.speed = move_toward(s.speed,desired,seconds*.14)
	var next = s.own+Vector2.from_angle(s.course)*minf(gap,s.speed*seconds/3600.0)
	if gap>(.014 if s.avoiding else .055) and absf(change)<1.35:
		if clear(s.own,next):
			s.own = next
		elif geo:
			s.speed = 0.0
			s.course = (point-s.own).angle()
	s.fuel = maxf(0,s.fuel-(.8 if "fuel" in modules else 1.)*(1.25+pow(s.speed/30.0,2)*17.5)*seconds/3600.0)

func traffic(seconds):
	for c in s.contacts:
		if c.call_at>0 and s.elapsed>=c.call_at:
			c.call_at = 0
			c.deadline = s.elapsed+3900
			c.held = true
			c.done = false
			c.stage = "SOS"
			c.report = ""
			c.known = true
			s.calls.append(c.id)
			note("SOS "+code(c.id)+" • "+c.signal+" by "+stamp(c.deadline),true)
		if event_active(c) and s.elapsed>=c.deadline:
			c.stage = "Missed"
			c.done = true
			s.missed += 1
			note(code(c.id)+" assistance window closed.",true)
		if not c.held and c.has("lane"):
			Shipping.advance(c,seconds,self)
		elif not c.held:
			if c.kind!=7 and c.pos.distance_to(s.own)<.5 and c.vel.dot(s.own-c.pos)>0:
				c.vel = s.own.direction_to(c.pos).rotated(.6)*c.vel.length()
			if c.lead and not c.reacted and c.pos.distance_to(s.own)<5:
				c.reacted = true
				c.vel = c.vel.rotated(PI/4)*.76
			var next = c.pos+c.vel*seconds/3600.0
			if c.lead or c.call_at>0:
				if next.x<6 or next.x>66:
					c.vel.x *= -1
				if next.y<5 or next.y>43:
					c.vel.y *= -1
				next = c.pos+c.vel*seconds/3600.0
			if geo and c.kind!=7 and not water(next) and not Rect2(Vector2.ZERO,SIZE).has_point(next):
				if not water(Vector2(fposmod(next.x,72),fposmod(next.y,48))):
					c.vel = -c.vel
					next = c.pos
			if next.x<0 or next.x>72 or next.y<0 or next.y>48:
				# Hand off through traffic to a fresh inbound contact.
				s.exits += 1
				c.name = PREFIX[(s.exits+c.id)%12]+" "+str(100+s.exits)
				c.from = c.to
				c.to = PORTS[(c.id+s.exits)%8]
				c.known = false
				c.lock = 0
				c.live = false
				c.seen = 0
				c.report = ""
				c.stage = "Open"
				c.done = false
				if s.follow==c.id:
					stop()
					note("Tracked vessel left the sector.",true)
				for u in [s.scout,s.wing]:
					if u.target==c.id: u.target = -2
					if u.pending==c.id: u.pending = -1
				if s.sortie==c.id:
					s.sortie = -2
				next = Vector2(fposmod(next.x,72),fposmod(next.y,48))
			if not water(next) and c.kind!=7:
				c.vel = -c.vel
			else:
				c.pos = next
		if c.kind!=7 and c.pos.distance_to(s.own)<.16 and s.speed>1 and s.elapsed-s.last_hit>120:

			s.last_hit = s.elapsed
			s.collisions += 1
			stop()
			note("Collision with "+code(c.id)+". Engines stopped.",true)
	s.random_state = rng.state

static func new_scout():
	return {"area":HOME,"repeat_area":false,"pending":-1,"kit":0,"pos":HOME,"target":-1,"charge":0,"packs":0,"ready":0,"lost":false,"flights":0}

func selected_uav():
	return s.wing if s.active_b else s.scout

func recovered():
	for u in [s.scout,s.wing]:
		if u.target!=-1 or u.pending!=-1 or u.repeat_area: return false
	return true

func fit_scout(kit,include_helo=true):
	if s.elapsed or kit not in [0,1,2,3] or (kit>=2 and s.hull==1): return false
	s.has_helo = kit==0 or include_helo
	s.scout = new_scout()
	s.scout.kit = kit
	s.scout.charge = 2700
	s.scout.packs = 1 if kit==3 else kit
	s.wing = new_scout()
	s.active_b = false
	if kit==3:
		s.wing.kit = 1
		s.wing.pos = s.own
		s.wing.charge = 2700
	s.scout.pos = s.own
	return true

func scout_status(u=null):
	if u==null: u = selected_uav()
	if u.pending!=-1: return "QUEUED"
	if u.target==ORBIT: return "PATROL"
	if u.lost: return "LOST"
	if u.target==-2: return "RETURN"
	if u.target>=0:
		return ("WATCH " if u.pos.distance_to(s.contacts[u.target].fix)<1 else "TO ")+code(u.target)
	if u.ready>s.elapsed: return "SWAP %ds"%(u.ready-s.elapsed)
	if u.charge<600: return "LOW"
	return "READY"

var dispatch_accepted = false

func scout_order(i,area=HOME,u=null):
	dispatch_accepted = false
	if u==null: u = selected_uav()
	if not u.kit or u.lost: return "No scout available"
	if i==-2:
		u.repeat_area = false
		u.pending = -1
		if u.target==-1: return "Kite standing down"
		u.target = -2
		return "Kite returning to ship"
	if s.service>0 or u.ready>s.elapsed or u.target==-2: return "Kite unavailable during service or return"
	var goal = area
	if i==ORBIT:
		if not water(area) or not Rect2(2,2,68,44).has_point(area): return "Pick water 2 nm inside chart"
	else:
		var c = s.contacts[i]
		if not c.lock or c.kind==7: return "Select a surface track"
		goal = c.fix
	if u.charge<420+ceil((u.pos.distance_to(goal)+goal.distance_to(s.own))*40): return "Outside Kite return reserve"
	if i!=ORBIT: u.repeat_area = false
	u.area = area
	if u.target==-1:
		if s.deck_until>s.elapsed or s.sortie==-2 or s.ready_at>s.elapsed or [s.scout,s.wing].any(func(v):return v.target==-2 and v.pos.distance_to(s.own)<.6):
			u.pending = i
			dispatch_accepted = true
			return "Launch queued • G cancels"
		u.flights+=1
		s.deck_until = s.elapsed+12
	u.pending = -1
	u.target = i
	dispatch_accepted = true
	return "Patrol started" if i==ORBIT else "Kite assigned to "+code(i)

func fly_scout(seconds,u):
	if not u.kit or u.lost: return
	if u.target==-1:
		u.pos = s.own
		if u.ready and s.elapsed>=u.ready:
			u.ready = 0
			u.charge = 2700
			note("Kite battery fitted. Ready.")
			if u.repeat_area: u.pending = ORBIT
		if u.pending!=-1 and not u.ready:
			var job = u.pending
			u.pending = -1
			var msg = scout_order(job,u.area,u)
			if u.pending==-1:
				if u.target==-1: u.repeat_area = false
				note(msg)
		return
	u.charge = maxi(0,u.charge-seconds)
	if u.target!=-2 and (u.charge<=240+u.pos.distance_to(s.own)*55 or (u.target>=0 and not s.contacts[u.target].lock)):
		u.target = -2
		note("Kite returning automatically.",true)
	var aim = s.own
	if u.target==ORBIT:
		aim = u.area+Vector2.from_angle(s.elapsed*.014)*1.25
	elif u.target>=0:
		aim = s.contacts[u.target].fix+Vector2.from_angle(s.elapsed*.025)*.32
	u.pos = u.pos.move_toward(aim,seconds/40.0)
	if u.target==-2 and u.pos==s.own and s.deck_until<=s.elapsed and not (s.sortie==-2 and s.air.distance_to(s.own)<.5):
		u.target = -1
		s.deck_until = s.elapsed+12
		var reserved = not u.repeat_area and (s.scout.repeat_area or s.wing.repeat_area)
		if s.scout.packs>0 and not reserved:
			s.scout.packs-=1
			u.ready = maxi(s.elapsed,s.bench_until)+180
			s.bench_until = u.ready
			note("Kite aboard. Battery service queued.")
		else:
			u.repeat_area = false
			note("Spare reserved for auto patrol." if reserved and s.scout.packs else "No spare packs. Remaining charge retained.")
	elif u.charge==0:
		u.lost = true
		u.target = -1
		u.repeat_area = false
		note("Kite lost. Battery exhausted.",true)

func sense():
	var air_id = 1.2 if geo and in_squall(s.air) else 2.0
	for c in s.contacts:
		var d = s.own.distance_to(c.pos)
		var da = s.air.distance_to(c.pos) if s.sortie!=-1 else INF
		# Port reports give coarse leads. Only local sensors give a live track.
		var du = s.scout.pos.distance_to(c.pos) if s.scout.target!=-1 else INF
		var db = s.wing.pos.distance_to(c.pos) if s.wing.target!=-1 else INF
		var scout_id = db < (.8 if geo and in_squall(s.wing.pos) else 1.6) or du < (.8 if geo and in_squall(s.scout.pos) else 1.6)
		var contact = db<5 or du<5 or d<=radar() or da<13 or event_active(c) or c.kind==7 or (not c.lead and c.id%3!=0)
		if contact:
			c.live = true
			c.seen = s.elapsed
			c.fix = c.pos
			c.lock = 2 if d<radar()*.6 or da<7 else 1
		else:
			if c.live and c.id==s.follow:
				note(code(c.id)+" lost. Proceeding to last fix.",true)
			c.live = false
			if c.lead and s.elapsed-c.seen>=600:
				c.fix = c.pos.snapped(Vector2(2,2))
				if not water(c.fix):
					c.fix = c.pos
				c.seen = s.elapsed
				c.lock = 1
			elif not c.lead and s.elapsed-c.seen>=480:
				c.lock = 0
		if not c.known and c.kind!=7 and ((d<=visual_range() and clear(s.own,c.pos)) or da<air_id or scout_id):
			c.known = true
			if c.lead:
				note(("Kite • " if scout_id else "")+code(c.id)+" • "+c.name+" identified. Hail for papers.",true)
			elif c.id==s.follow or c.id==s.selected:
				note(code(c.id)+" • "+c.name+" identified.")
		if c.kind==7:
			c.known = true

func flight_status():
	if s.sortie==-1:
		if s.service>0: return "SECURED"
		if s.air_left<1200: return "NEEDS FUEL"
		if s.ready_at>s.elapsed: return "DECK CHECK   %ds"%(s.ready_at-s.elapsed)
		return "ON DECK"
	if s.sortie==-2: return "RETURNING"
	if s.sortie==ORBIT: return "AREA SEARCH"
	return "TRACK "+code(s.sortie)

func air_target():
	if s.sortie==ORBIT:
		return s.search+Vector2.from_angle(s.leg*TAU/12)*SEARCH_RADIUS
	if s.sortie<0: return s.own
	return s.contacts[s.sortie].fix

func flight_block():
	if not s.has_helo: return "No helicopter embarked"
	if s.sortie==-1 and s.deck_until>s.elapsed: return "Deck busy • wait for clearance"
	if s.result!="" or s.service>0: return "Flight deck secured"
	if s.sortie==-2: return "Recovering aircraft"
	if s.air_left<1200: return "Low fuel • replenish at a port"
	if s.ready_at>s.elapsed: return "Postflight inspection • %d s remaining"%(s.ready_at-s.elapsed)
	return ""

func search_area(p):
	var blocked = flight_block()
	if blocked!="": return blocked
	if not water(p) or not Rect2(1.5,1.5,69,45).has_point(p):
		return "Select water at least 1.5 nm inside the sector"
	if s.air_left<600+(s.air.distance_to(p)+p.distance_to(s.own)+3)*42:
		return "Search beyond remaining flight time"
	if s.sortie==-1: s.deck_until = s.elapsed+12
	s.sortie = ORBIT
	s.search = p
	s.leg = posmod(roundi((s.air-p).angle()*12/TAU),12)
	note(unit.call+" searching a 1.5 nm orbit.")
	return "Area search • R to recover"

func aircraft(seconds):
	if s.sortie==-1:
		s.air = s.own
		return
	s.air_left = maxi(0,s.air_left-seconds)
	if s.sortie!=-2 and s.air_left < 600+s.air.distance_to(s.own)*42:
		s.sortie = -2
		note(unit.call+" returning on fuel reserve.",true)
	var dest = air_target()
	if s.air.distance_to(dest)>.001:
		s.air_heading = (dest-s.air).angle()
	s.air = s.air.move_toward(dest,112.0*seconds/3600)
	if s.sortie==ORBIT and s.air==dest:
		s.leg = (s.leg+1)%12
	if s.sortie==-2 and s.air==s.own and s.deck_until<=s.elapsed:
		s.deck_until = s.elapsed+12
		s.sortie = -1
		if geo:
			s.ready_at = maxi(s.bench_until,s.elapsed)+240
			s.bench_until = s.ready_at
			note("Aircraft recovered. Four-minute check scheduled.")
		else:
			note("Aircraft recovered.")
	if s.air_left<=0 and s.sortie!=-1:
		s.sortie = -1
		s.air = s.own
		s.errors += 1
		note("Aircraft diverted. No further sorties.",true)

func launch(i):
	dispatch_accepted = false
	var blocked = flight_block()
	if blocked!="": return blocked
	var c = s.contacts[i]
	if c.lock==0 or c.kind==7:
		return "Select a surface contact"
	if s.sortie==-1: s.deck_until = s.elapsed+12
	s.sortie = i
	dispatch_accepted = true
	note(unit.call+" assigned to "+code(i)+".")
	return "Aircraft tracking "+code(i)

func recall():
	if s.sortie==-1:
		return "Aircraft already aboard"
	s.sortie = -2
	return "Aircraft returning"

func hail(i):
	var c = s.contacts[i]
	if event_active(c):
		return "Send help with the Assist order"
	if not c.known or not c.live or c.kind==7:
		return "Obtain a positive surface ID first"
	if c.done or c.stage!="Open":
		return "Radio check already logged"
	if c.lead:
		c.held = true
		c.stage = "Held"
		c.report = c.signal+" • inspect cargo"
		note(code(i)+" stopped. "+c.signal+".",true)
		return "Approach to within 1.5 nm"
	c.report = "Manifest matches • released"
	c.done = true
	c.stage = "Cleared"
	s.clear += 1
	note(c.name+" cleared to continue.")
	return c.report

func inspection_time():
	return 180 if "tools" in modules else 240

func board(i):
	if s.service>0: return "Undergoing replenishment"
	var c = s.contacts[i]
	if s.board>=0:
		return "Team already deployed"
	if c.stage!="Held":
		return "Hail and obtain a discrepancy first"
	if c.pos.distance_to(s.own)>1.5 or not clear(s.own,c.pos):
		follow(i,true)
		return "Closing • press B again within 1.5 nm"
	stop()
	s.board = i
	s.finish = s.elapsed+inspection_time()
	s.inspections += 1
	note("Team aboard "+c.name+". %d minutes to inspect."%int(inspection_time()/60))
	return "Inspecting • advance the clock"

func resolve(i,seize):
	var c = s.contacts[i]
	if c.stage!="Evidence":
		return "Inspect before making a ruling"
	c.done = true
	c.stage = "Seized" if seize else "Released"
	c.held = seize
	if seize==c.illicit:
		s.correct += 1
		if seize:
			s.seized += 1
		c.report = "Ruling upheld • "+c.stage
	else:
		s.errors += 1
		c.report = "Review failed • "+c.stage
	note(code(i)+" • "+c.report,true)
	evaluate_watch()
	return c.report

func rescue_range():
	return 2.4 if "boat" in modules else 1.7

func assist(i):
	var c = s.contacts[i]
	if not event_active(c):
		return "No active distress call here"
	if (c.pos.distance_to(s.own)>rescue_range() or not clear(s.own,c.pos)) and (s.sortie==-1 or s.air.distance_to(c.pos)>1.7):
		follow(i,true)
		return "Close to %.1f nm, then press A"%rescue_range()
	c.done = true
	c.stage = "Assisted"
	c.held = false
	c.report = "All safe • assistance complete"
	s.saved += 1
	if s.follow==i:
		stop()
	note(c.name+" assisted.",true)
	evaluate_watch()
	return "Rescue complete"

func score():
	var pts = [roundi(35*s.correct/3.0),maxi(0,20-10*s.collisions),mini(15,5*s.inspections),
		clampi(roundi(s.fuel/6.0),0,10),5*s.saved,maxi(0,10-5*s.errors)]
	return pts

func end_watch(reason="Stood down"):
	if s.result!="":
		return
	s.result = reason
	s.paused = true
	note("End of watch • "+reason)

func step(seconds=2,returning=false):
	if s.paused or s.result!="":
		return
	s.elapsed += seconds
	if s.service>0 and s.elapsed>=s.service:
		s.refilled = true
		if not s.scout.lost:
			s.scout.charge = 2700
			s.scout.ready = 0
		s.scout.packs = 1 if s.scout.kit==3 else s.scout.kit
		s.wing.charge = 2700
		s.wing.ready = 0
		s.bench_until = 0
		s.service = 0
		s.fuel = 100.0
		s.air_left = int(unit.reserve)
		note("Resupply complete. Ready to depart.",true)
	traffic(seconds)
	helm(seconds)
	aircraft(seconds)
	fly_scout(seconds,s.scout)
	fly_scout(seconds,s.wing)
	sense()
	if weather() and not s.forecast:
		s.forecast = true
		note("Squall crossing • monitor visibility.",true)
	if s.elapsed>=14400 and not s.sunset:
		s.sunset = true
		note("Dusk • shorter visual range.",true)
	if s.board>=0 and s.elapsed>=s.finish:
		var c = s.contacts[s.board]
		c.stage = "Evidence"
		c.report = "Undeclared crates • no permit" if c.illicit else "Permit matches • seal replaced"
		s.board = -1
		note(code(c.id)+" • "+c.report,true)
	if returning:
		if s.fuel<=0: end_watch("Fuel exhausted")
		elif s.collisions>=3: end_watch("Relieved of command")
	else: evaluate_watch()

func evaluate_watch():
	if s.fuel<=0:
		end_watch("Fuel exhausted")
	elif s.collisions>=3 or s.errors>=2:
		end_watch("Relieved of command")
	elif s.elapsed>=LIMIT:
		end_watch("Watch expired")
	elif s.correct+s.errors>=3 and s.leads.all(func(id): return s.contacts[id].done) and s.saved+s.missed>=2 and s.sortie==-1 and recovered():
		end_watch("All cases closed")

func save_slot(path):
	var file = FileAccess.open(path+".tmp",FileAccess.WRITE)
	if file==null:
		return false
	file.store_var(s,false)
	file.flush()
	var success = file.get_error()==OK
	file.close()
	if not success:
		return false
	return DirAccess.rename_absolute(path+".tmp",path)==OK

func load_slot(path):
	var file = FileAccess.open(path,FileAccess.READ)
	if not file:
		return false
	var data = file.get_var(false)
	file.close()
	return restore_state(data)

func restore_state(data):
	if not data is Dictionary or data.get("version",0)!=1 or not data.get("contacts") is Array or data.contacts.size()!=45:
		return false
	if not data.has("zone"):
		data.merge({"zone":-1,"hull":0,"service":0,"inlet":-1,"refilled":false,"weather_y":24})
	data.merge({"has_helo":true})
	if not data.has_helo is bool: return false
	data.merge({"departure":HOME,"destination":HOME})
	data.merge({"scout":new_scout(),"wing":new_scout(),"active_b":false,"deck_until":0,"bench_until":0})
	for u in [data.scout,data.wing]:
		if not u is Dictionary: return false
		u.merge({"area":HOME,"repeat_area":false,"pending":-1})
		var defaults = new_scout()
		for k in defaults:
			if typeof(u.get(k))!=typeof(defaults[k]): return false
		if u.target<ORBIT or u.target>=45 or u.pending<ORBIT or u.pending>=45 or u.pending==-2: return false
		if u.kit<0 or u.kit>3 or (u.kit>=2 and data.hull==1): return false
		if (u.target!=-1 or u.pending!=-1) and (not u.kit or u.lost): return false
		if u.packs<0 or u.packs>u.kit or u.charge<0 or u.charge>2700 or not u.pos.is_finite() or not u.area.is_finite(): return false
	if not data.has_helo and (not data.scout.kit or data.get("sortie")!=-1): return false
	if data.wing.kit!=(1 if data.scout.kit==3 else 0) or (data.active_b and not data.wing.kit): return false
	data.merge({"search":HOME, "leg":0, "ready_at":0, "air_heading":0.0})
	if data.get("zone") not in [-1,0,1,2] or data.get("hull") not in [0,1]: return false
	for k in s:
		if not data.has(k) or (typeof(data[k])!=typeof(s[k]) and not (typeof(data[k]) in [TYPE_FLOAT,TYPE_INT] and typeof(s[k]) in [TYPE_FLOAT,TYPE_INT])):
			return false
	if data.sortie<ORBIT or data.sortie>=45: return false
	if data.selected<0 or data.selected>=45 or data.rate<0 or data.rate>=RATES.size() or data.station<0 or data.station>3:
		return false
	var restored_map = Map.new(data.zone) if data.zone>=0 else null
	if restored_map:
		if not data.departure.is_finite() or not data.destination.is_finite(): return false
		if not restored_map.water(data.departure) or not restored_map.water(data.destination): return false
	for i in data.contacts.size():
		if not data.contacts[i] is Dictionary or data.contacts[i].get("id")!=i:
			return false
		if data.contacts[i].has("lane"):
			var l = data.contacts[i].lane
			if not restored_map or not l is Dictionary: return false
			if not l.get("start") is Vector2 or not l.get("end") is Vector2: return false
			if not l.start.is_finite() or not l.end.is_finite() or not restored_map.clear(l.start,l.end): return false
			if not l.get("speed") is float or not l.get("wait") is int or not l.get("port") is String: return false
			if not is_finite(l.speed) or l.speed<10 or l.speed>17 or l.wait>900 or not Shipping.CALLS.has(l.port): return false
		for key in s.contacts[i]:
			if key!="lane" and not data.contacts[i].has(key):
				return false
	s = data
	geo = restored_map
	unit = ships()[s.hull]
	rng.state = s.random_state
	alert = false
	return true
