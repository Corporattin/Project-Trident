extends RefCounted
# Port Authority of Jamaica, 2023 facility totals. See docs/Navigation.md.
const CALLS = {"Kingston":2594,"Montego Bay":364,"Ocho Rios":163,"Port Antonio":10}

static func visits(map):
	var total = 0
	for port in map.ports: total += CALLS[port.name]
	return total

static func populate(world):
	var map = world.geo
	var total = visits(map)
	# Compress annual volume to a playable number of port-linked tracks.
	var budget = ceili(14.*sqrt(total/2594.))
	var random = RandomNumberGenerator.new()
	random.seed = world.s.number*17+world.s.zone
	var assigned = 0
	for c in world.s.contacts:
		if assigned>=budget: break
		if c.id<5 or c.kind not in [0,1,4]: continue
		var ticket = (assigned+.5)*total/budget
		var port = map.ports[0]
		for candidate in map.ports:
			ticket-=CALLS[candidate.name]
			if ticket<=0:
				port = candidate
				break
		var axis = port.mooring.direction_to(world.HOME)
		for attempt in 32:
			var heading = axis.rotated(random.randf_range(-.94,.94))
			var inner = port.mooring+heading*random.randf_range(1.25,2.5)
			var outer = inner+heading*random.randf_range(21.,49.)
			if not map.clear(port.mooring,inner) or not map.clear(inner,outer): continue
			if map.ras[map.index(outer)]==0: continue
			var spot = inner.lerp(outer,random.randf_range(.08,.96))
			if spot.distance_to(world.s.own)<3 or spot.distance_to(world.HOME)<3: continue
			var inbound = assigned%2==0
			c.lane = {"end":inner if inbound else outer,"start":outer if inbound else inner,
				"speed":random.randf_range(10.,17.),"wait":0,"port":port.name}
			c.pos = spot
			c.fix = spot
			c.from = map.region.water if inbound else port.name
			c.to = port.name if inbound else map.region.water
			steer(c)
			assigned+=1
			break
	return assigned

static func steer(c):
	var lane = c.lane
	var port_end = lane.end if c.to==lane.port else lane.start
	var speed = lerpf(5.,lane.speed,smoothstep(0.,6.,c.pos.distance_to(port_end)))
	c.vel = c.pos.direction_to(lane.end)*speed

static func advance(c,seconds,world):
	var lane = c.lane
	if lane.wait>0:
		lane.wait-=seconds
		if lane.wait>0: return
		var origin = c.from
		c.from = c.to
		c.to = origin
		var prev = lane.start
		lane.start = lane.end
		lane.end = prev
	steer(c)
	var gap = world.s.own-c.pos
	if gap.length()<1.2:
		# Keep simulated merchant traffic clear of the player's approach.
		var relative = c.vel-Vector2.from_angle(world.s.course)*world.s.speed
		var t = clampf(gap.dot(relative)/maxf(.01,relative.length_squared()),0.,.04)
		if (gap-relative*t).length()<.52:
			var lateral = relative.normalized().orthogonal()
			if lateral.dot(gap)>0: lateral = -lateral
			var give_way = lateral*c.vel.length()
			var candidate = c.pos+give_way*seconds/3600.
			if world.geo.clear(candidate,lane.end):
				c.vel = give_way
				c.pos = candidate
			return
	c.pos = c.pos.move_toward(lane.end,c.vel.length()*seconds/3600.)
	if c.pos==lane.end:
		c.vel = Vector2.ZERO
		lane.wait = 900 if c.to==lane.port else 180
