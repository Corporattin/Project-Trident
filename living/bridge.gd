extends Node2D

const Sim = preload("res://living/world.gd")
const Ocean = preload("res://ocean.gd")
const WHITE = Color("ecf7ff")
const MUTED = Color("a4b5d7")
const AQUA = Color("52f7dd")
const PINK = Color("ff72bd")
const GOLD = Color("ffd18a")
const BLUE = Color("8bbfff")
const INK = Color("09112a")
const EDGE = Color("364368")
const SMALL = Rect2(20,98,852,568)
const SCALE = 852.0/72.0
const Terrain = preload("res://living/terrain.gd")
var paper = preload("res://living/chart.gd").new()
var terrain
var map_scale = 1.0
var sizing = false
var grip_offset = Vector2.ZERO

func chart_scale():
	return map_scale if world.geo else 1.0

func chart_rect():
	return Rect2(SMALL.position,SMALL.size*chart_scale())

func chart_local(point):
	return (point-SMALL.position)/chart_scale()

func grip():
	return Rect2(chart_rect().end-Vector2(24,24),Vector2(24,24))

var sheet = Control.new()
var regions = Sim.Map.regions()
var units = Sim.ships()
var zone = 0
const PREVIEW = Rect2(808,94,412,274)
var plan_map
var departure = Sim.HOME
var destination = Sim.HOME
var planned_legs = []
var plan_error = ""

func plan_sector(id,start=Sim.HOME,goal=Sim.HOME):
	zone = id
	plan_map = Sim.Map.new(id) if id>=0 else null
	departure = start
	destination = goal
	planned_legs = plan_map.path(start,goal) if plan_map and start!=goal else []
	plan_error = ""

func plot_departure(start,goal):
	if not plan_map.water(start) or not plan_map.water(goal):
		plan_error = "Land or coastal margin. Choose open water."
		return
	var legs = plan_map.path(start,goal)
	if legs.is_empty():
		plan_error = "No passage found. Choose another point."
		return
	departure = start
	destination = goal
	planned_legs = legs if start!=goal else []
	plan_error = ""

func preview_xy(point):
	return PREVIEW.position+point/Sim.SIZE*PREVIEW.size

func plan_click(point,arrival):
	var target = (point-PREVIEW.position)/PREVIEW.size*Sim.SIZE
	for port in plan_map.ports:
		if point.distance_to(preview_xy(port.site))<12 or point.distance_to(preview_xy(port.mooring))<10:
			target = port.mooring
			break
	plot_departure(departure,target) if arrival else plot_departure(target,destination)

var audio = preload("res://living/console_audio.gd").new()
var kit = 0
var include_helo = true
var previous_air = Vector2.ZERO
var previous_drones = []
var drawn_air = Vector2.ZERO
var deck_kite
var kite_cam = false
var placing = false
var other_kite
var kite_body
var props = []
var az = 0.
var tilt = .28
var zoom_k = 1.99
var tracking_kite = false
var kite_subject = -1
var kite_course = 0.
var camera_course = 0.
var camera_pan = 0.
var camera_tilt = .28
var camera_radius = 1.99
var framing = 0.
var camera_shift = .157

func create_kite():
	kite_body = ocean.load_airframe("kite")
	kite_body.reparent(ocean.view,false)
	for x in [-1,1]:
		for z in [-1,1]:
			var prop = Node3D.new()
			kite_body.add_child(prop)
			prop.position = Vector3(.347*x,(.279 if x>0 else .226)+.068,.28255*z)
			props.append(prop)
			ocean.part(prop,Vector3.ZERO,Vector3(.49,.005,.032),"18222e")
			for side in [-1,1]:
				ocean.part(prop,Vector3(.253*side,0,0),Vector3(.016,.005,.032),"ffbb46")

func drone_position(u):
	if previous_drones.is_empty(): return u.pos
	var before = previous_drones[1 if is_same(u,s.wing) else 0]
	return before.lerp(u.pos,clampf(remainder*.5,0.,1.))

func show_kite(dt,showcase,input_dt):
	var u = world.selected_uav()
	var v = s.scout if s.active_b else s.wing
	other_kite.visible = v.target!=-1 and not showcase
	if other_kite.visible:
		var offset = relative(drone_position(v))*Sim.Map.METERS
		other_kite.position = Vector3(offset.x,48 if s.active_b else 55,offset.y)
		for rotor in props:
			other_kite.get_child(rotor.get_index()).rotate_y(dt*71)
	kite_body.visible = u.target!=-1 and not showcase
	ocean.cam.near = .5
	if not kite_body.visible:
		if kite_cam: clean = false
		kite_cam = false
		kite_subject = -1
		return
	var at = drone_position(u)
	var pos = relative(at)*Sim.Map.METERS
	var subject = int(s.active_b)
	var changed = kite_subject!=subject
	kite_subject = subject
	# A whole simulation leg provides a stable tangent even at high render rates.
	var leg = Vector2.ZERO if previous_drones.is_empty() else u.pos-previous_drones[subject]
	if changed: kite_course = s.course
	if leg.length_squared()>1.e-10:
		kite_course = lerp_angle(kite_course,leg.angle(),1. if changed else 1.-exp(-dt*7.))
	kite_body.rotation.y = rendered_course-kite_course
	kite_body.rotation.z = -.07+.02*sin(scenery*3)
	kite_body.rotation.x = .045*sin(scenery*2)
	kite_body.position = Vector3(pos.x,(55 if s.active_b else 48)+.22*sin(scenery*2),pos.y)
	for i in 4: props[i].rotation.y = scenery*55*[1,-1,-1,1][i]
	if not kite_cam:
		tracking_kite = false
		return
	changed = changed or not tracking_kite
	tracking_kite = true
	ocean.cam.near = .04
	# Track in chart space so a turn by the distant parent ship cannot yaw the camera.
	var desired = -PI/2-kite_course
	var watch = 0.
	if u.target>=0 and hulls[u.target].visible and s.contacts[u.target].live:
		var hull = hulls[u.target].position
		var line = Vector2(hull.x,hull.z)-pos
		if line.length()>20.:
			desired = -PI/2-line.angle()-rendered_course-.015
			watch = 1.-smoothstep(1200.,2100.,line.length())
	if changed:
		camera_course = desired
		framing = watch
	else:
		# Limit lag in compressed time without accelerating a sudden reversal.
		var response = maxf(5.,Sim.RATES[s.rate]*.25)
		var correction = angle_difference(camera_course,desired)*(1.-exp(-dt*response))
		camera_course = wrapf(camera_course+clampf(correction,-2.4*dt,2.4*dt),-PI,PI)
		framing = lerpf(framing,watch,1.-exp(-dt*3.))
	# Manual input remains usable while the simulation is paused.
	var ease = 1. if changed else 1.-exp(-input_dt*13.)
	camera_pan = lerp_angle(camera_pan,az,ease)
	camera_tilt = lerpf(camera_tilt,tilt-.10*framing,ease)
	camera_radius = lerpf(camera_radius,zoom_k*(1.+1.55*framing),ease)
	camera_shift = lerpf(camera_shift,0. if clean or compact else .157,ease)
	var angle = rendered_course+camera_course+camera_pan
	var dir = Vector3(sin(angle)*cos(camera_tilt),sin(camera_tilt),cos(angle)*cos(camera_tilt))
	var center = kite_body.position+Vector3.UP*(.22+.07*framing*camera_radius)
	center += Vector3(cos(angle),0,-sin(angle))*camera_radius*camera_shift
	ocean.cam.position = center+dir*camera_radius
	# Avoid subtracting two nearly equal coordinates kilometres from the ship.
	ocean.cam.basis = Basis.from_euler(Vector3(-camera_tilt,angle,0.))
	ocean.water.position = Vector3(pos.x,0,pos.y)
	ocean.sky.set_shader_parameter("horizon",.5-tan(camera_tilt)/.65)
	ocean.sky.set_shader_parameter("sun_pixel",Vector2(-4,-4))

var hull = 0
var area_texture
var map_page = "brief"
var atlas = {}
var world
var wake_samples = []
var trails = {}
var ocean = Ocean.new()
var hulls = []
var started = false
var page = "home"
var chart = true
var remainder = 0.0
var prior_contacts = PackedVector2Array()
var prior_own = Sim.HOME
var drawn_own = Sim.HOME
var scenery = 0.0
var buttons = []
var pointer = Vector2(-50,-50)
var dragging = false
var note = ""
var queue_banner = null
var fade = 0.0
var slot = ProjectSettings.globalize_path("res://.blue-current.save")
var menu_seed = 1
var daylight = 1.0
var scene_sun
var log_offset = 0
var rendered_course = -PI/2
var auto_frame = true
var compact = false
var clean = false
var optics = false
var lens_id = -1
var lens_fov = 0.
var previous_heading = 0.
var sailing_speed = 0.
var track_camera = false

var last_alert = ""
var s:
	get: return world.s

func _enter_tree():
	# Apply a local preference once. Never move the window again after the player drags it.
	var window = get_window()
	if window.has_meta("display_chosen") or DisplayServer.get_name()=="headless": return
	window.set_meta("display_chosen",true)
	if not ProjectSettings.get_setting("trident/secondary_display",false): return
	if "--screen" in OS.get_cmdline_args() or "--position" in OS.get_cmdline_args(): return
	var primary = DisplayServer.get_primary_screen()
	for i in DisplayServer.get_screen_count():
		if i==primary: continue
		var available = DisplayServer.screen_get_usable_rect(i)
		window.current_screen = i
		window.position = available.position+(available.size-window.size).max(Vector2i.ZERO)/2
		break

func _ready():
	add_child(audio)
	plan_sector(zone)
	world = Sim.new(randi_range(10000,99999),zone,hull)
	menu_seed = s.number
	ocean.z_index = -2
	add_child(ocean)
	create_kite()
	deck_kite = kite_body.duplicate()
	ocean.view.add_child(deck_kite)
	other_kite = kite_body.duplicate()
	ocean.view.add_child(other_kite)
	sheet.position = SMALL.position
	sheet.size = SMALL.size
	sheet.clip_contents = true
	sheet.z_index = -1
	sheet.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(sheet)
	sheet.add_child(paper)
	sheet.hide()
	area_texture = ImageTexture.create_from_image(Image.load_from_file(Sim.Map.ROOT+"area.png"))
	for r in regions:
		atlas[r.key] = ImageTexture.create_from_image(Image.load_from_file(Sim.Map.ROOT+r.key+".png"))
	for item in ocean.view.get_children():
		if item is DirectionalLight3D:
			scene_sun = item
	build_models()
	set_process_input(true)

const Traffic = preload("res://living/traffic_models.gd")

func build_models():
	for c in s.contacts:
		var ship = Node3D.new()
		ocean.view.add_child(ship)
		hulls.append(ship)
		if c.kind==7:
			ocean.part(ship,Vector3.ZERO,Vector3(24,2.5,2.5),"e2ebfe")
			ocean.part(ship,Vector3(1,0,0),Vector3(4,.4,26),"b9d2dd")
			ocean.part(ship,Vector3(-10,2,0),Vector3(4,5,.6),"e55a55")
			continue
		Traffic.build(ocean,ship,c.kind)

var career = preload("res://living/career.gd").new()
var on_duty = false
var career_ok = false
var patrol_plan = {}
const Mods = preload("res://living/modules.gd")
var draft = []
var station_index = 0
var yard_hull = Mods.CUTTER
var yard_message = ""
var ddg_draft = []

func career_desk():
	if on_duty:
		if career.pending: return
		s.paused = true
		if not career.checkpoint(world):
			say(career.warning)
			return
		on_duty = false
		started = false
		career_ok = true
	else:
		patrol_plan = {"zone":zone,"start":departure,"goal":destination,"hull":hull,"kit":kit,"helo":include_helo}
		career_ok = career.open()
	mix_open = false
	page = "career"

func take_orders(kind):
	if page!="career" or not career_ok: return
	var sim
	if career.data.phase=="port":
		if kind<0: return
		sim = career.depart(kind)
		if not sim: return
	else:
		sim = Sim.new()
		if not sim.restore_state(career.data.watch.duplicate(true)): return
		sim.s.paused = true
	plan_sector(0,sim.s.departure,sim.s.destination)
	hull = 1
	kit = sim.s.scout.kit
	include_helo = sim.s.has_helo
	sim.modules = career.data.fit.duplicate()
	begin(sim.s.number)
	world = sim
	patrol_plan.sailed = true
	on_duty = true
	ocean.lift = 0. if s.sortie==-1 else 1.
	paper.setup(world)
	say("Career restored. Space resumes." if s.paused else "Kingston departure. Course plotted.")

func career_tick():
	career.update(world)
	if career.data.phase!="out": placing = false
	if career.pending:
		say(career.warning+" F5 retries settlement.")
		return
	if career.data.phase=="port":
		on_duty = false
		started = false
		clean = false
		page = "career"
		remainder = 0.
	elif career.changed or s.elapsed%300==0:
		if not career.checkpoint(world):
			s.paused = true
			say(career.warning)

func begin(number):
	world = Sim.new(number,zone,hull,departure,destination)
	world.fit_scout(kit,include_helo)
	ocean.equip(hull==1)
	ocean.reset_motion()
	ocean.lift = 0.0
	auto_frame = true
	wake_samples.clear()
	trails.clear()
	paper.setup(world)
	if terrain:
		ocean.view.remove_child(terrain)
		terrain.queue_free()
		terrain = null
	if world.geo:
		terrain = Terrain.new()
		terrain.generate(world.geo)
		ocean.sea.set_shader_parameter("seabed",terrain.bathymetry)
		ocean.view.add_child(terrain)
	started = true
	compact = false
	clean = false
	optics = false
	for item in hulls:
		ocean.view.remove_child(item)
		item.queue_free()
	hulls.clear()
	build_models()
	remainder = 0
	prior_contacts.clear()
	previous_drones.clear()
	queue_banner = null
	kite_subject = -1
	kite_cam = false
	chart = true
	ocean.follow = false
	ocean.yaw = -1.29
	ocean.distance = 272
	ocean.pitch = .34
	last_alert = ""
	fade = 0.0
	page = ""
	log_offset = 0

func scout_feedback(message):
	say(message)
	var u = world.selected_uav()
	if u.pending!=-1: queue_banner = u

func say(message):
	queue_banner = null
	note = message
	fade = 4.5

func load_game():
	var restored = Sim.new()
	if not restored.load_slot(slot):
		say("No readable save in this slot")
		return
	plan_sector(restored.s.zone,restored.s.departure,restored.s.destination)
	hull = restored.s.hull
	begin(restored.s.number)
	world = restored
	kit = s.scout.kit
	include_helo = s.has_helo
	ocean.lift = 0.0 if s.sortie==-1 else 1.0
	wake_samples.clear()
	trails.clear()
	paper.setup(world)
	s.paused = true
	last_alert = s.last_event
	say("Watch restored • Space to resume")

func _process(dt):
	fade = maxf(0,fade-dt)
	if started and not s.paused and not s.result:
		remainder += minf(dt,.25)*Sim.RATES[s.rate]
		while remainder>=2:
			prior_own = s.own
			previous_heading = s.course
			previous_air = s.air
			previous_drones = [s.scout.pos,s.wing.pos]
			prior_contacts.resize(s.contacts.size())
			for c in s.contacts: prior_contacts[c.id] = c.pos
			var calls = s.calls.size()
			var airborne = s.sortie!=-1
			var scout_out = s.scout.target!=-1
			var wing_out = s.wing.target!=-1
			world.step(2,on_duty and career.data.phase=="return")
			if on_duty:
				career_tick()
				if not on_duty or s.paused:
					remainder = 0.
					break
			if airborne and s.sortie==-1 and s.air_left>0: audio.event("spindown",-20.)
			if (scout_out and s.scout.target==-1 and not s.scout.lost) or (wing_out and s.wing.target==-1 and not s.wing.lost):
				audio.event("dock",-14.)
			if queue_banner!=null and queue_banner.pending==-1:
				var id = "Kite B" if is_same(queue_banner,s.wing) else "Kite A"
				if fade>0: say(id+"   /   "+world.scout_status(queue_banner))
				queue_banner = null
			if s.calls.size()>calls: audio.play("distress")
			if s.elapsed%6==0: record_stern()
			remainder -= 2
			if world.alert or s.result:
				world.alert = false
				remainder = 0
				break
	if on_duty and s.result: career_tick()
	if started and s.result and page not in ["home","brief"] and not (page=="atlas" and map_page=="brief"):
		page = "report"
	if s.last_event!="" and s.last_event!=last_alert:
		last_alert = s.last_event
		say(last_alert)
	if not started or not s.paused or page in ["home","brief"]:
		scenery += dt
	render_ocean(dt)
	sheet.scale = Vector2.ONE*chart_scale()
	sheet.visible = chart and page=="" and world.geo!=null
	if sheet.visible:
		if paper.paired: paper.fit_pair()
		paper.clock = scenery
		paper.mouse = chart_local(pointer)
		paper.queue_redraw()
	queue_redraw()

func relative(v):
	return (v-drawn_own).rotated(-rendered_course)

# Sample at simulation boundaries, including every step crossed at 60x.
func record_stern():
	var length_m = 41. if ocean.cutter else 76.
	var stern = s.own-Vector2.from_angle(s.course)*length_m/Sim.Map.METERS
	wake_samples.push_front([stern,s.elapsed,prior_own.distance_to(s.own)*1800.])
	if wake_samples.size()>16: wake_samples.pop_back()
	# Never expose the track of a ship that has not been visually acquired.
	for c in s.contacts:
		if c.kind==7 or not c.known or not c.live:
			trails.erase(c.id)
			continue
		var row = trails.get(c.id,[])
		if row and row[0][0].distance_to(c.pos)>.45: row.clear()
		var direction = c.vel.normalized()
		if direction==Vector2.ZERO and row: direction = row[0][3]
		var aft = c.pos-direction*Traffic.LENGTH[c.kind]*.48/Sim.Map.METERS
		row.push_front([aft,s.elapsed,0. if c.held else c.vel.length(),direction])
		if row.size()>8: row.pop_back()
		trails[c.id] = row

func wake_uniforms(showcase):
	var points = PackedVector4Array()
	points.resize(16)
	var count = 0
	if not showcase and wake_samples.any(func(row):return row[2]>.01):
		for sample in wake_samples:
			var local = relative(sample[0])*Sim.Map.METERS
			var age = s.elapsed-sample[1]
			if age<=0: continue
			points[count] = Vector4(local.x,local.y,age,clampf(sample[2]/22.,0.,1.))
			count+=1
	ocean.sea.set_shader_parameter("history",points)
	ocean.sea.set_shader_parameter("samples_used",count)
	ocean.sea.set_shader_parameter("patrol_wake",not showcase)

func render_ocean(dt):
	var showcase = not started or page in ["home","brief","restart"]
	var delta = dt if showcase or not s.paused else 0.0
	var fraction = clampf(remainder*.5,0.,1.)
	# Render course and translation on the same clock. A turn in place
	# must not throw a cruising wake while the helm is still slowing.
	drawn_own = s.own if prior_contacts.is_empty() else prior_own.lerp(s.own,fraction)
	rendered_course = s.course if prior_contacts.is_empty() else lerp_angle(previous_heading,s.course,fraction)
	sailing_speed = s.speed if prior_contacts.is_empty() else prior_own.distance_to(s.own)*1800.
	ocean.wave_angle = 0. if showcase else rendered_course
	ocean.wave_origin = Vector2(scenery*9.,0.) if showcase else (drawn_own-Sim.HOME)*Sim.Map.METERS
	wake_uniforms(showcase)
	ocean.sea.set_shader_parameter("underway",.85 if showcase else clampf(sailing_speed/25,0,1))
	daylight = 1.0 if showcase else clampf(1.0-(s.elapsed-12600)/5400.0,.13,1.0)
	drawn_air = s.air if prior_contacts.is_empty() else previous_air.lerp(s.air,fraction)
	paper.drawn_air = drawn_air
	paper.drawn_drones = [drone_position(s.scout),drone_position(s.wing)]
	var observer = drawn_air if ocean.follow and s.sortie!=-1 else s.own
	if kite_cam: observer = drone_position(world.selected_uav())
	var storm = world.in_squall(observer) and not showcase
	ocean.rain = move_toward(ocean.rain,1.0 if storm else 0.0,dt*.9)
	var protection = 0.
	if world.geo and not showcase:
		var port = world.geo.ports[world.geo.nearest_port(drawn_own)]
		protection = 1.-smoothstep(.6,4.,drawn_own.distance_to(port.mooring))
	ocean.conditions(protection,1. if world.in_squall(s.own) and not showcase else 0.,delta,showcase)
	var light = daylight*(1.0-.32*ocean.rain)
	if terrain:
		terrain.visible = started and not showcase
		terrain.locate(drawn_own,rendered_course,light,ocean.rain)
	var nautical = world.geo!=null and not showcase
	ocean.sea.set_shader_parameter("mapped",nautical)
	ocean.sea.set_shader_parameter("origin_nm",drawn_own)
	ocean.sea.set_shader_parameter("east",Vector2.from_angle(rendered_course))
	var sun_alt = .27 if showcase else .58*daylight
	var sun_az = -.9-float(s.elapsed)/Sim.LIMIT*1.1-rendered_course
	var sun_dir = Vector3(cos(sun_az)*cos(sun_alt),sin(sun_alt),sin(sun_az)*cos(sun_alt))
	scene_sun.look_at(-sun_dir,Vector3.UP)
	# Warm grazing light at dusk, diffuse steel-blue fill in squalls.
	var warm = 1.0 if showcase else 1.0-daylight
	scene_sun.light_color = Color("fff3dd").lerp(Color("ff995d"),warm).lerp(Color("c1d4ec"),ocean.rain)
	ocean.sea.set_shader_parameter("to_sun",sun_dir)
	ocean.sea.set_shader_parameter("mist",Color("ff997d") if showcase else Color("f49b73").lerp(Color("bddbe9"),daylight).lerp(Color("8197ae"),ocean.rain))
	ocean.sky.set_shader_parameter("bearing",rendered_course-ocean.cam.rotation.y)
	ocean.sky.set_shader_parameter("sunlight",light)
	ocean.sky.set_shader_parameter("watch",float(s.elapsed)/Sim.LIMIT if not showcase else -1.0)
	ocean.sea.set_shader_parameter("sunlight",light)
	scene_sun.light_energy = (.81+.18*warm)*sqrt(daylight)*(1.-.81*ocean.rain)
	var env = ocean.cam.environment
	env.ambient_light_color = Color("a0c1e3").lerp(Color("8685d2"),warm).lerp(Color("9eb5ce"),ocean.rain)
	env.ambient_light_energy = .21+.25*daylight+.16*ocean.rain
	track_camera = auto_frame and not showcase and not ocean.follow and not kite_cam and s.follow==s.selected and selected().live and selected().known
	if auto_frame and not showcase and not ocean.follow:
		var track_pos = selected().fix
		if track_camera and prior_contacts.size() and prior_contacts[s.selected].distance_to(track_pos)<1.:
			track_pos = prior_contacts[s.selected].lerp(track_pos,fraction)
		var desired = -PI/2-relative(track_pos).angle()+(-.24 if track_camera else .24)
		ocean.yaw = desired
		if track_camera: ocean.pitch = .154
	var yaw_step = 0. if showcase or prior_contacts.is_empty() else angle_difference(previous_heading,s.course)
	var rudder = clampf(yaw_step/(world.unit.turn*2.),-1.,1.)
	ocean.turn_demand = -rudder*deg_to_rad(5. if ocean.cutter else 4.)*smoothstep(0.,world.unit.limit*.74,sailing_speed)
	var embarked = include_helo if page=="brief" else s.has_helo
	ocean.heli.visible = embarked
	ocean.update_scene(scenery,delta,s.sortie!=-1 and not showcase,showcase)
	deck_kite.visible = not embarked and (showcase or [s.scout,s.wing].any(func(u): return u.kit and u.target==-1 and not u.lost))
	if deck_kite.visible:
		deck_kite.global_transform = ocean.model.global_transform*Transform3D(Basis.IDENTITY,Vector3(-30,5.12,0) if ocean.cutter else Vector3(-60,6.88,0))
	if track_camera:
		# Move the destroyer into the lower third. Leave clear sky for the track label.
		ocean.cam.position += ocean.cam.basis.y*.085*ocean.distance*(.60 if ocean.cutter else 1.)
	if page=="brief":
		# The preview stays in the opening between the area chart and unit card.
		var a = -.62 + .15*sin(scenery*.16)
		var t = .285
		var radius = 424.0 if not ocean.cutter else 226.0
		var dir = Vector3(sin(a)*cos(t),sin(t),cos(a)*cos(t))
		var right = Vector3(cos(a),0,-sin(a))
		var center = Vector3(0,6,0)-right*.30*radius+dir.cross(right)*.13*radius
		ocean.cam.position = center+dir*radius
		ocean.cam.look_at(center)
		ocean.sky.set_shader_parameter("horizon",.5-tan(t)/.65)
	var air_delta = relative(drawn_air)
	var helo = air_delta*Sim.Map.METERS
	if chart and chart_scale()<1. and not showcase and not ocean.follow:
		# Put the ship below the inset while preserving orbit and zoom.
		var radius_m = ocean.distance*(.6 if ocean.cutter else 1.)
		ocean.cam.position += (ocean.cam.basis.y*.037-ocean.cam.basis.x*.045)*radius_m
	ocean.water.position = Vector3.ZERO
	ocean.cam.fov = 36
	ocean.sky.set_shader_parameter("sun_pixel",ocean.cam.unproject_position(ocean.cam.global_position+sun_dir*1000)/Vector2(1280,800) if ocean.cam.global_basis.z.dot(sun_dir)<0 else Vector2(-4,-4))
	if (s.sortie!=-1 or (ocean.lift>0. and drawn_air.distance_to(drawn_own)<.09)) and not showcase:
		ocean.heli.rotation.y = lerp_angle(ocean.heli.rotation.y,rendered_course-s.air_heading,1.0-exp(-6.0*delta))
		var diff = Vector3(helo.x,0,helo.y)*ocean.lift
		ocean.heli.global_position += diff
		if ocean.follow:
			ocean.cam.position += diff
			ocean.water.position = diff
	else:
		ocean.heli.rotation.y = 0
	var nearby = []
	for c in s.contacts:
		var h = hulls[c.id]
		var at = c.pos
		if prior_contacts.size() and prior_contacts[c.id].distance_to(at)<1.:
			at = prior_contacts[c.id].lerp(at,fraction)
		var offset = relative(at)
		var near_air = (kite_cam and drone_position(world.selected_uav()).distance_to(c.pos)<3) or s.sortie!=-1 and drawn_air.distance_to(c.pos)<3 and ocean.follow
		h.visible = not showcase and c.live and (offset.length()<world.visual_range()+3 or near_air) and c.known
		if not h.visible:
			trails.erase(c.id)
			ocean.poses.erase(h)
			continue
		var pos = offset*Sim.Map.METERS
		if c.vel.length_squared()>.001: h.set_meta("bearing",c.vel.angle())
		h.rotation.y = rendered_course-h.get_meta("bearing",0.)
		if c.kind==7:
			h.position = Vector3(pos.x,72,pos.y)
			continue
		var axis = Vector2.from_angle(-h.rotation.y)
		var length_m = Traffic.LENGTH[c.kind]
		var bow = axis*length_m*.42
		var side = axis.orthogonal()*length_m*.085
		var front = wave(pos+bow)
		var back = wave(pos-bow)
		h.position = Vector3(pos.x,0,pos.y)
		var heave = .5*wave(pos)+.25*(front+back)
		var roll = atan2(wave(pos-side)-wave(pos+side),side.length()*2.)
		var pitch_target = atan2(front-back,bow.length()*2.)
		ocean.ride(h,Vector3(heave,roll,pitch_target),length_m,delta)
		nearby.append([0. if c.id==s.selected else observer.distance_to(at),Vector4(pos.x,pos.y,axis.x,axis.y),Vector2(length_m,0. if c.held else c.vel.length()),c.id])
	nearby.sort_custom(func(a,b):return a[0]<b[0])
	var frames = PackedVector4Array()
	var sizes = PackedVector2Array()
	var streams = PackedVector4Array()
	streams.resize(48)
	frames.resize(6)
	sizes.resize(6)
	for j in mini(6,nearby.size()):
		frames[j] = nearby[j][1]
		sizes[j] = nearby[j][2]
		var used = 0
		for sample in trails.get(nearby[j][3],[]):
			var age = s.elapsed-sample[1]
			if age<=0 or age>=48: continue
			var local = relative(sample[0])*Sim.Map.METERS
			streams[j*8+used] = Vector4(local.x,local.y,age,clampf(sample[2]/14.,0.,1.))
			used+=1
	ocean.sea.set_shader_parameter("streams",streams)
	ocean.sea.set_shader_parameter("nearby",mini(6,nearby.size()))
	ocean.sea.set_shader_parameter("vessels",frames)
	ocean.sea.set_shader_parameter("dimensions",sizes)

	show_kite(delta,showcase,dt)
	var scope = optics and not chart and not showcase and not ocean.follow and hulls[s.selected].visible
	if not scope: lens_id = -1
	ocean.sea.set_shader_parameter("optical",scope)
	if scope:
		var length_m = Traffic.LENGTH[selected().kind]
		var aim = hulls[s.selected].position+Vector3.UP*length_m*.08
		ocean.cam.position = Vector3(30,25,0)
		if aim.distance_to(ocean.cam.position)>30:
			# Keep fine mesh spacing under the observed hull. A fixed lens
			# allows its angular size to grow naturally during an approach.
			ocean.water.position = Vector3(aim.x,0.,aim.z)
			ocean.cam.near = clampf(aim.distance_to(ocean.cam.position)*.05,.5,150.)
			var distance = aim.distance_to(ocean.cam.position)
			var minimum = rad_to_deg(2*atan(length_m*.56/distance))
			if lens_id!=s.selected:
				lens_id = s.selected
				lens_fov = clampf(minimum*1.68,.055,35.)
			ocean.cam.fov = clampf(maxf(minimum,lens_fov),.055,45.)
			ocean.cam.look_at(aim)
			ocean.cam.look_at(aim+ocean.cam.basis.x*distance*tan(deg_to_rad(ocean.cam.fov*.5))*.49)
			ocean.sky.set_shader_parameter("horizon",.5+ocean.cam.basis.z.y/(-2*tan(deg_to_rad(ocean.cam.fov)*.5)))
			ocean.sky.set_shader_parameter("sun_pixel",Vector2(-4,-4))

	ocean.passing_spray(frames,sizes,scenery,light,scope)
	var speed = 21. if showcase else sailing_speed
	ocean.bow_spray(scenery,speed,light)
	var exterior = showcase or ((not chart or chart_scale()<1.) and not (kite_cam or ocean.follow or optics))
	var deck_point = Vector3(-30,5.12,0) if ocean.cutter else Vector3(-60,6.88,0)
	var bow_point = Vector3(36 if ocean.cutter else 65,3,0)
	audio.perspective(dt,ocean.cam,ocean.heli,[kite_body,other_kite],
		ocean.model.to_global(deck_point),ocean.model.to_global(bow_point),chart and chart_scale()>=1.)
	audio.soundscape(dt,speed,protection,ocean.rain,chart and chart_scale()>=1.,kite_cam or ocean.follow,kite_cam,s.paused and not showcase,showcase)
	var title = preview_track if mix_open and page=="home" else "sundown"
	audio.score(dt,title if showcase else "" if s.result else "nightwatch",s.paused and not showcase)
	audio.water(dt,ocean.bow_impact,speed,exterior,s.paused and not showcase)
	var range_m = ocean.cam.global_position.distance_to(ocean.heli.global_position)
	audio.helicopter(dt,ocean.lift if embarked and not showcase else 0.,range_m,chart,s.paused)

func wave(point):
	return ocean.swell(point.x,point.y,scenery)

func motion_line():
	var c = selected()
	var velocity = Vector2.ZERO if c.held else c.vel
	var approach = s.own.direction_to(c.pos).dot(Vector2.from_angle(rendered_course)*sailing_speed-velocity)
	var trend = "Steady range" if absf(approach)<.15 else ("Closing" if approach>0 else "Opening")+" %.1f kn"%absf(approach)
	return "%.1f kn   /   "%velocity.length()+trend

func selected():
	return s.contacts[s.selected]

func pick(i):
	audio.play("select")
	s.selected = i
	if world.geo and chart and not chart_rect().has_point(xy(selected().fix)):
		paper.focus = selected().fix
		paper.clamp_view()
	if not chart:
		frame_target()

func frame_target():
	auto_frame = true
	var angle = relative(selected().fix).angle()
	ocean.yaw = -PI/2-angle+.22
	ocean.pitch = .34
	ocean.distance = 272
	ocean.follow = false

var mix_open = false
var preview_track = "sundown"

func act(action):
	if page=="yard":
		yard_action(action)
		return
	if action=="yard" and page=="career" and career_ok and career.data.phase=="port":
		draft = career.data.fit.duplicate()
		ddg_draft = Mods.DDG_FIT.duplicate()
		yard_hull = Mods.CUTTER
		station_index = 0
		yard_message = ""
		page = "yard"
		return
	if action=="career":
		career_desk()
		return
	if action=="leave_desk":
		if not patrol_plan.is_empty() and patrol_plan.get("sailed",false):
			plan_sector(patrol_plan.zone,patrol_plan.start,patrol_plan.goal)
			hull = patrol_plan.hull
			kit = patrol_plan.kit
			include_helo = patrol_plan.helo
			begin(menu_seed)
			started = false
		page = "home"
		return
	if action in ["shakedown","patrol_order","resume_career"]:
		take_orders(["shakedown","patrol_order"].find(action))
		return
	if on_duty:
		if career.pending and action!="load":
			if action=="save": career_tick()
			else: say("F5 retries settlement. F9 reloads the last checkpoint.")
			return
		if action=="menu":
			career_desk()
			return
		if action=="save":
			say("Career saved" if career.checkpoint(world) else career.warning)
			return
		if action=="load":
			var candidate = career.get_script().new()
			candidate.path = career.path
			if candidate.open() and candidate.data.phase!="port":
				career = candidate
				page = "career"
				take_orders(-1)
			else: say("No valid watch to restore.")
			return
		if action=="port": action = "report"
		if action=="replot":
			s.set_speed = int(world.unit.cruise)
			say(world.route(s.departure if career.data.phase=="return" else s.destination))
			return
		if action=="confirm":
			page = ""
			placing = false
			say(career.inbound(world,"Early return"))
			if not career.checkpoint(world):
				s.paused = true
				say(career.warning)
			return
		if (career.data.phase=="return" or not career.data.kind) and action in ["air","scout","patrol","rotate","shadow","close","hail","inspect","release","seize","assist","port"]:
			say("No active cases on this leg.")
			return
	if action.begins_with("listen/"):
		preview_track = action.get_slice("/",1)
		audio.sources[preview_track].stop()
		audio.score_cue = ""
		return
	if action=="mixer":
		mix_open = not mix_open
		preview_track = "sundown"
		audio.play("selector")
		return
	if action=="defaults":
		for group in audio.GROUPS: audio.set_level(group,100)
		audio.save_mix()
		audio.play("accept")
		return
	if action.begins_with("level/"):
		var fields = action.split("/")
		var amount = int(fields[2])
		if fields[2].begins_with("+") or fields[2].begins_with("-"):
			amount += audio.levels[fields[1]]
		audio.set_level(fields[1],amount)
		audio.save_mix()
		audio.play("detent")
		return
	if action=="mute":
		audio.toggle()
		say("Effects muted" if audio.muted else "Effects on")
		return
	if action in ["chart","cam","kite_view","pause","mix_air","resize_map","menu","compact","map"]:
		audio.play("relay" if action=="mix_air" else "selector")
	elif action in ["start","go","shuffle","stop","faster","slower","station","switch_uav"] or action.begins_with("kit") or action.begins_with("ship") or action.begins_with("zone") or action.begins_with("rate"):
		audio.play("relay" if action.begins_with("kit") else "detent" if action.begins_with("rate") or action in ["faster","slower"] else "key")
	if action!="patrol": placing = false
	if action=="mix_air" and kit:
		include_helo = not include_helo
		return
	if started and not s.has_helo:
		action = {"cam":"kite_view","air":"scout","recall":"recover"}.get(action,action)
	if action in ["chart","cam","menu"]:
		kite_cam = false
		clean = false
		optics = false
	var i = s.selected
	match action:
		"start": page = "brief"
		"go": begin(menu_seed)
		"offshore": plan_sector(zone)
		"kite_view":
			if world.selected_uav().target==-1:
				say("Launch Kite with Q first")
				return
			kite_cam = not kite_cam
			tracking_kite = false
			if kite_cam:
				az = 0.
				tilt = .28
				zoom_k = 1.99
			chart = false
			optics = false
			ocean.follow = false
			clean = false
		"select_a","select_b":
			s.active_b = action=="select_b"
			kite_subject = -1
		"switch_uav":
			if s.wing.kit:
				s.active_b = not s.active_b
				kite_subject = -1
		"patrol":
			if not world.selected_uav().kit: return
			placing = not placing
			chart = true
			kite_cam = false
			clean = false
		"rotate":
			var u = world.selected_uav()
			if u.target==Sim.ORBIT or u.pending==Sim.ORBIT or u.repeat_area:
				u.repeat_area = not u.repeat_area
				say("Auto relaunch after battery swap" if u.repeat_area else "Single patrol")
			else: say("Assign a patrol area first")
		"scout":
			scout_feedback(world.scout_order(i))
			audio.play("accept" if world.dispatch_accepted else "reject")
		"recover": say(world.scout_order(-2))
		"shuffle": menu_seed = randi_range(10000,99999)
		"continue": page = ""
		"restart":
			plan_sector(maxi(s.zone,0))
			hull = s.hull
			kit = s.scout.kit
			include_helo = s.has_helo
			menu_seed = randi_range(10000,99999)
			page = "brief"
		"retry":
			hull = s.hull
			kit = s.scout.kit
			include_helo = s.has_helo
			plan_sector(s.zone,s.departure,s.destination)
			begin(s.number)
		"map":
			map_page = page
			page = "atlas"
		"backmap": page = map_page
		"port":
			if world.geo:
				say(world.port(world.geo.nearest_port(s.own)))
		"resize_map":
			if world.geo:
				chart = true
				kite_cam = false
				clean = false
				optics = false
				ocean.follow = false
				map_scale = .5 if map_scale==1. else 1.
		"reset": paper.reset()
		"pair":
			if chart and world.geo:
				if paper.paired: paper.reset()
				else:
					paper.paired = true
					paper.fit_pair()
		"priority":
			if chart and world.geo: paper.priority = not paper.priority
		"plot":
			act("chart")
			paper.paired = true
			paper.fit_pair()
		"compact":
			if not chart and not clean: compact = not compact
		"help": page = "orders"
		"menu":
			ocean.equip(s.hull==1)
			page = "home"
		"report": page = "stand"
		"confirm": world.end_watch()
		"legacy": get_tree().change_scene_to_file("res://Patrol.tscn")
		"harbor": get_tree().change_scene_to_file("res://Harbor.tscn")
		"watch": get_tree().change_scene_to_file("res://Watch.tscn")
		"log":
			log_offset = 0
			page = "log"
		"up": log_offset = maxi(0,log_offset-10)
		"down": log_offset = mini(maxi(0,s.log.size()-10),log_offset+10)
		"save": say("Watch saved • F9 to restore" if world.save_slot(slot) else "Save failed • check folder access")
		"load": load_game()
		"assist_mode":
			s.assist = {"Slow":"Pause","Pause":"Off","Off":"Slow"}[s.assist]
		"chart":
			chart = not chart
			if not chart:
				frame_target()
		"cam":
			chart = false
			ocean.follow = not ocean.follow
		"pause": s.paused = not s.paused
		"faster": s.set_speed = mini(int(world.unit.limit),s.set_speed+2)
		"slower": s.set_speed = maxi(4,s.set_speed-2)
		"stop":
			world.stop()
			say("All stop")
		"station":
			s.station = (s.station+1)%4
			say("Shadow station • "+["Nearest","Astern","Port","Starboard"][s.station])
		"shadow":
			say(world.follow(i))
			frame_target()
		"close":
			say(world.follow(i,true))
			frame_target()
		"hail": say(world.hail(i))
		"air":
			var starting = s.sortie==-1
			say(world.launch(i))
			if starting and s.sortie!=-1: audio.event("spinup",-22.)
			audio.play("accept" if world.dispatch_accepted else "reject")
		"recall": say(world.recall())
		"inspect": say(world.board(i))
		"seize": say(world.resolve(i,true))
		"release": say(world.resolve(i,false))
		"assist": say(world.assist(i))
		_:
			if action.begins_with("sail"):
				plot_departure(plan_map.ports[int(action.substr(4))].mooring,destination)
			if action.begins_with("kit"):
				var next_kit = int(action.substr(3))
				if next_kit==0 or kit==0: include_helo = next_kit==0
				kit = next_kit
			if action.begins_with("ship"):
				hull = int(action.substr(4))
				if hull==1: kit = mini(kit,1)
				ocean.equip(hull==1)
			if action.begins_with("zone"):
				plan_sector(int(action.substr(4)))
			if action.begins_with("pick"):
				pick(int(action.substr(4)))
				if not chart: compact = false
			if action.begins_with("rate"):
				s.rate = int(action.substr(4))
				s.paused = false

func _input(e):
	if e is InputEventKey and e.pressed and not e.echo:
		var k = e.keycode
		if page=="yard":
			if k==KEY_ESCAPE: yard_action("cancel")
			return
		if page=="career":
			if k==KEY_R: act("yard")
			if k==KEY_ESCAPE: act("leave_desk")
			if k==KEY_F8: act("mute")
			if k==KEY_ENTER: take_orders(0 if career.data.phase=="port" else -1)
			return
		if page=="home" and k==KEY_F10 and not started:
			career_desk()
			return
		if on_duty and page=="" and k==KEY_ESCAPE and not clean and not placing:
			career_desk()
			return
		if page=="home" and (k==KEY_F7 or (mix_open and k==KEY_ESCAPE)):
			act("mixer")
			return
		if k==KEY_F8:
			act("mute")
			return
		if page=="" and k in [KEY_F4,KEY_O]:
			chart = false
			if k==KEY_F4: clean = not clean
			else:
				ocean.follow = false
				kite_cam = false
				optics = not optics
				clean = false
			return
		if k==KEY_F9:
			act("load")
			return
		if started and not s.result:
			if k==KEY_F5:
				act("save")
				return
			if k==KEY_SPACE:
				act("pause")
				return
		if k==KEY_M and page in ["","brief","atlas"]:
			act("backmap" if page=="atlas" else "map")
			return
		if k==KEY_ESCAPE:
			if placing:
				placing = false
				return
			if clean:
				clean = false
				return
			if page=="atlas":
				page = map_page
				return
			if page=="brief":
				act("menu")
				return
			if page=="report":
				page = "home"
				return
			if page=="home" and started:
				page = ""
			elif page!="" and started and page!="brief":
				page = ""
			else:
				page = "home"
			return
		if page!="":
			if k==KEY_ENTER:
				if page=="atlas":
					act("backmap")
					return
				if page=="home":
					act("continue" if started else "start")
				elif page=="brief":
					act("go")
			if page=="home":
				if k==KEY_F1: act("legacy")
				if k==KEY_F2: act("watch")
				if k==KEY_F6: act("harbor")
			return
		var keys = {KEY_MINUS:"resize_map",KEY_N:"switch_uav",KEY_T:"patrol",KEY_Y:"rotate",KEY_K:"kite_view",KEY_Q:"scout",KEY_G:"recover",KEY_Z:"pair",KEY_D:"priority",KEY_I:"compact",KEY_M:"map",KEY_P:"port",KEY_HOME:"reset",KEY_V:"chart",KEY_F:"shadow",KEY_U:"station",KEY_H:"hail",KEY_A:"assist",KEY_B:"inspect",KEY_X:"stop",
			KEY_L:"air",KEY_R:"recall",KEY_C:"cam",KEY_UP:"faster",KEY_DOWN:"slower",
			KEY_1:"pick0",KEY_2:"pick1",KEY_3:"pick2",KEY_J:"log",KEY_F1:"help"}
		if keys.has(k):
			act(keys[k])
		if k==KEY_TAB:
			act("rate"+str((s.rate+1)%5))
	if e is InputEventMouseMotion:
		pointer = e.position
		if sizing and chart and page=="":
			var ratio = (pointer+grip_offset-SMALL.position).dot(SMALL.size)/SMALL.size.length_squared()
			map_scale = clampf(ratio,.42,1.)
			if map_scale>.975: map_scale = 1.
			return
		if paper.drag and chart and page=="":
			paper.pan(e.relative/chart_scale())
		if dragging and page=="" and (not chart or chart_scale()<1.):
			if kite_cam:
				az -= e.relative.x*.008
				tilt = clampf(tilt+e.relative.y*.005,-.4,1.4)
				return
			auto_frame = false
			ocean.yaw -= e.relative.x*.008
			ocean.pitch = clampf(ocean.pitch+e.relative.y*.004,.09,1.25)
	if e is InputEventMouseButton:
		var p = e.position
		pointer = p
		if not e.pressed:
			sizing = false
			dragging = false
			paper.drag = false
			return
		if page=="brief" and plan_map and PREVIEW.has_point(p) and e.button_index in [1,2]:
			plan_click(p,e.button_index==2)
			return
		if e.button_index==1:
			for b in buttons:
				if b[0].has_point(p) and b[2]==page:
					act(b[1])
					return
		if page!="" or (clean and chart):
			return
		if chart and world.geo and chart_rect().has_point(p):
			if grip().has_point(p) and e.button_index==1:
				sizing = true
				grip_offset = chart_rect().end-p
				return
			if chart_local(p).y<31: return
		if not chart or (chart_scale()<1. and not chart_rect().has_point(p)):
			if chart and (p.x>=888 or p.y<85 or p.y>678): return
			if e.button_index in [4,5]:
				if optics and lens_id>=0:
					lens_fov = clampf(ocean.cam.fov*(1.16 if e.button_index==5 else .86),.055,45.)
					return
				if kite_cam:
					zoom_k = clampf(zoom_k*(1.16 if e.button_index==5 else .86),.92,10.)
					return
				ocean.distance = clampf(ocean.distance+(14 if e.button_index==5 else -14),88,620)
			dragging = e.button_index==1
			return
		if not chart_rect().has_point(p):
			return
		if placing and e.button_index==1:
			placing = false
			var center = paper.inverse(chart_local(p)) if world.geo else (p-SMALL.position)/SCALE
			scout_feedback(world.scout_order(Sim.ORBIT,center))
			return
		if world.geo:
			var local = chart_local(p)
			if e.button_index==2 and e.ctrl_pressed:
				if on_duty and (career.data.phase=="return" or not career.data.kind): return
				if s.has_helo:
					var starting = s.sortie==-1
					say(world.search_area(paper.inverse(local)))
					if starting and s.sortie!=-1: audio.event("spinup",-22.)
				else: scout_feedback(world.scout_order(Sim.ORBIT,paper.inverse(local)))
				return
			if e.button_index in [4,5]:
				paper.zoom(local,1 if e.button_index==4 else -1)
				return
			for idx in world.geo.ports.size():
				var loc = world.geo.ports[idx]
				if xy(loc.site).distance_to(p)<12*chart_scale() or xy(loc.mooring).distance_to(p)<12*chart_scale():
					if e.button_index==2:
						if on_duty: act("report")
						else: say(world.port(idx))
					else:
						say(loc.name+"  •  Right-click for port services")
					return
			if e.button_index==1 or e.button_index==3: paper.drag = true
		var closest = -1
		var dist = maxf(8.,14.*chart_scale())
		for c in s.contacts:
			if (paper.included(c) if world.geo else c.lock>0):
				var d = xy(c.fix).distance_to(p)
				if d<dist:
					closest = c.id
					dist = d
		if closest>=0 and not e.shift_pressed:
			pick(closest)
			if e.button_index==2:
				act("shadow")
		elif e.button_index==2:
			var waypoint = paper.inverse(chart_local(p)) if world.geo else (p-SMALL.position)/SCALE
			say(world.route(waypoint,e.shift_pressed))
			audio.play("accept" if world.route_accepted else "reject")


func box(x,y,w,h,col):
	draw_rect(Rect2(x,y,w,h),col)

func label(x,y,t,size=16,col=WHITE,width=-1):
	draw_string(ThemeDB.fallback_font,Vector2(x,y),str(t),HORIZONTAL_ALIGNMENT_LEFT,width,size,col)

func insignia(x,y,tint):
	var p = Vector2(x,y)
	for side in [-1,1]:
		draw_polyline(PackedVector2Array([p+Vector2(0,9),p+Vector2(side*13,1),p+Vector2(side*13,-12),p+Vector2(side*8,-7)]),tint,3,true)
	draw_line(p+Vector2(0,-15),p+Vector2(0,17),tint,3,true)
	draw_colored_polygon(PackedVector2Array([p+Vector2(-5,-9),p+Vector2(0,-19),p+Vector2(5,-9)]),tint)

func meter(x,y,w,value,tint):
	box(x,y,w,4,Color("29455b"))
	box(x,y,w*clampf(value,0,1),4,tint)

func panel(x,y,w,h):
	box(x+4,y+5,w,h,Color("03081a44"))
	box(x,y,w,h,Color("071328ee"))
	draw_rect(Rect2(x,y,w,h),Color("436584"),false,1)
	box(x,y,w,2,Color("337088"))
	box(x,y,54,2,AQUA)
	for i in 3:
		box(x+w-12-i*6,y+6,2,5,Color("5a829d"))

func btn(x,y,w,title,action,mode=0,h=36):
	var r = Rect2(x,y,w,h)
	var hot = r.has_point(pointer)
	var tint = [Color("3b516d"),AQUA,PINK,Color("45d8cf")][mode]
	var col = [Color("12243bee"),Color("56f1d1"),Color("562440"),Color("103b49")][mode]
	var ink = INK if mode==1 else WHITE
	draw_rect(r,col.lightened(.13) if hot else col)
	draw_rect(r,WHITE if hot else tint,false,1)
	if mode==3 or mode==2: box(x,y,3,h,tint)
	var parts = title.split("   ",false,1)
	var font = ThemeDB.fallback_font
	var cap = parts.size()==2 and parts[0].length()<=3 and h>=32 and w>=95
	if cap and font.get_string_size(parts[1],HORIZONTAL_ALIGNMENT_LEFT,-1,15).x+54<=w:
		var cw = 24 if parts[0].length()==1 else 34
		box(x+9,y+h*.5-11,cw,22,Color("03172938") if mode==1 else Color("071528a8"))
		draw_string(font,Vector2(x+9,y+h*.5+5),parts[0],HORIZONTAL_ALIGNMENT_CENTER,cw,13,INK if mode==1 else AQUA)
		label(x+cw+18,y+h*.5+5,parts[1],15,ink)
	else:
		draw_string(font,Vector2(x+2,y+h*.5+5),title,HORIZONTAL_ALIGNMENT_CENTER,w-4,15,ink)
	buttons.append([r,action,page])

func xy(p):
	return SMALL.position+(paper.xy(p)*chart_scale() if world.geo else p*SCALE)

func _draw():
	buttons.clear()
	if clean and page=="": return
	if page=="yard":
		draw_yard()
	elif page=="career":
		draw_career()
	elif page=="home":
		home()
	elif page=="brief":
		brief()
	elif page=="atlas":
		theater()
	elif page=="report":
		report()
	elif page in ["orders","log","stand"]:
		overlay()
	else:
		if chart:
			if not world.geo: draw_chart()
		else:
			deck_tags()
		hud()
	if fade>0 and page=="" and (not s.scout.kit or (on_duty and (not career.data.kind or career.data.phase=="return"))):
		box(0,762,1280,38,Color("0c192f"))
		box(21,772,4,17,GOLD)
		label(39,786,"SIGNAL",14,GOLD)
		label(121,786,note,16,WHITE,1022)
		label(1162,786,"J   Log",15,AQUA)
	elif fade>0 and page=="home":
		box(496,42,540,46,Color("0a102bf8"))
		box(496,42,4,46,GOLD)
		label(513,71,note,16,GOLD,505)

func mix_panel():
	panel(594,130,620,603)
	box(594,130,620,3,AQUA)
	label(626,176,"AUDIO MIX",24,WHITE)
	label(858,174,"MUTED   /   F8" if audio.muted else "LIVE",15,PINK if audio.muted else AQUA)
	btn(1082,148,100,"Close","mixer")
	for i in audio.GROUPS.size():
		var group = audio.GROUPS[i]
		var value = audio.levels[group]
		var y = 208+i*48
		var tone = PINK if not value else AQUA
		label(626,y+22,group,17,WHITE)
		btn(772,y,34,"–","level/"+group+"/-10",0,32)
		for j in 10:
			var rect = Rect2(818+j*25,y,25,32)
			box(rect.position.x,y+7,21,18,WHITE if rect.has_point(pointer) else tone if j*10<value else EDGE)
			buttons.append([rect,"level/"+group+"/"+str((j+1)*10),page])
		btn(1076,y,34,"+","level/"+group+"/+10",0,32)
		label(1129,y+22,str(value)+"%",15,tone)
	for i in audio.MUSIC.size():
		var track = audio.MUSIC[i]
		btn(626+i*189,674,178,["Sundown","Night Watch","Late Light"][i],"listen/"+track,1 if track==preview_track else 0)
	label(626,634,"Saved automatically across exercises",15,MUTED)
	btn(1034,610,148,"Reset levels","defaults")

func home():
	box(0,0,1280,800,Color("090a1c20"))
	panel(32,38,438,724)
	draw_rect(Rect2(32,38,438,724),Color("86c4e278"),false,1)
	box(32,38,86,3,AQUA)
	insignia(81,84,AQUA)
	label(113,90,"NAVAL COMMAND",15,AQUA)
	btn(292,65,144,"F8  Muted" if audio.muted else "F8  Sound on","mute",0,34)
	btn(65,634,371,"F7   Audio mix","mixer",3,32)
	if mix_open: mix_panel()
	label(64,178,"TRIDENT",77,PINK)
	label(61,174,"TRIDENT",77,WHITE)
	for i in 5:
		box(66+i*13,196,332-i*13,3,PINK.lerp(AQUA,i*.25))
	label(65,273,"CARIBBEAN PATROL",24)
	label(66,305,world.unit.name.to_upper()+"    /    "+world.unit.hull+"    +    "+(world.unit.aircraft if s.has_helo else "KITE"),15,MUTED)
	btn(65,338,371,"Resume watch     /     Enter" if started else "Operation Blue Current     /     Enter","continue" if started else "start",1,50)
	if started:
		btn(65,400,178,"Save   F5","save")
		btn(254,400,182,"Restore   F9","load")
		btn(65,446,371,"New patrol","restart")
	else:
		btn(65,400,371,"Restore saved patrol     /     F9","load")
		btn(65,446,371,"F10   Career     /     Kingston","career",3,40)
	btn(65,498,371,"F1   Island Passage      /      Interdiction","legacy")
	btn(65,544,371,"F2   Southern Watch    /      Fleet defense","watch")
	btn(65,590,371,"F6   Harbor Shield        /      Convoy escort","harbor")
	if started:
		label(65,688,world.stamp()+("   PAUSED" if s.paused else "   LIVE   •   Space pauses"),17,AQUA)
		label(65,721,"Switching exercises discards unsaved orders.",15,MUTED)
	else:
		label(65,688,"BLUE CURRENT    /    14:00 – 20:00",15,PINK)
		label(65,721,"Investigate three leads and answer two SOS calls.",14,MUTED)
	if mix_open: return
	panel(909,698,371,76)
	label(935,731,world.geo.region.name.to_upper() if world.geo else "TRAINING SECTOR",19)
	label(935,758,world.unit.name+"    /    "+(world.unit.aircraft if s.has_helo else "KITE"),14,AQUA)

func brief():
	panel(34,38,714,720)
	var vessel = units[hull]
	label(72,87,"OPERATIONS ORDER    /    PATROL %05d"%menu_seed,15,AQUA)
	label(69,148,"Blue Current",49)
	label(72,183,"14:00 – 20:00     /     Select a ship and patrol sector",17,MUTED)
	for i in 2:
		btn(72+316*i,206,305,units[i].name,"ship"+str(i),1 if hull==i else 0,42)
	label(72,278,vessel.hull+"    /    "+vessel["class"]+"    /    "+vessel.date,16,WHITE)
	label(72,305,(vessel.aircraft if include_helo else "KITE UAV")+"  •  "+(vessel.flight if include_helo else "Drone flight")+"     /     "+vessel.team+"     /     %d kn max"%int(vessel.limit),15,MUTED)
	label(72,352,"PATROL SECTOR     /     72 × 48 NM",15,AQUA)
	for i in 3:
		btn(72+i*211,370,202,["Kingston","North coast","Port Antonio"][i],"zone"+str(i),1 if i==zone else 0,40)
	label(72,445,"AIR DETACHMENT    /    "+(vessel.aircraft+" INCLUDED" if include_helo else "DRONES ONLY"),15,AQUA)
	var cap = 3 if hull==0 else 2
	label(553,445,"BAY   %d / %d"%[mini(kit+1,3) if kit else 0,cap],15,GOLD)
	for n in 3:
		if n==2 and hull==1:
			box(494,460,202,44,Color("111a2b"))
			label(513,488,"Extended   /   No room",15,MUTED)
		else:
			btn(72+n*211,460,202,["Helicopter only","Kite   +   1 spare","Kite   +   2 spares"][n],"kit"+str(n),1 if kit==n else 0,44)
	for j in 3:
		var x = 72+j*148
		var locked = j>=cap
		var plane = (j==0 and kit>0) or (j==2 and kit==3)
		var full = kit>0 and (j<2 or kit>=2)
		var color = AQUA if full else MUTED
		box(x,516,139,65,Color("10283a"))
		draw_rect(Rect2(x,516,139,65),color,false,1)
		if not locked:
			buttons.append([Rect2(x,516,139,65),["kit0" if kit else "kit1","kit1","kit2" if kit==3 else "kit3"][j],page])
		var center = Vector2(x+69,537)
		if plane:
			for dx in [-1,1]:
				for dy in [-1,1]:
					var tip = center+Vector2(dx*14,dy*8)
					draw_line(center,tip,color,2)
					draw_arc(tip,6,0,TAU,16,color,1.5,true)
		elif full:
			for bar in 4: box(x+52+bar*9,529,7,16,GOLD)
		else: draw_line(center-Vector2(12,0),center+Vector2(12,0),color,2)
		label(x+14,573,["01   Kite A","02   Spare","03   Kite B" if plane else "03   Spare"][j] if full else ("03   Blocked" if locked else "0%d   Empty"%(j+1)),14,color)
	# One shared pad. Preview the departure order for the fitted complement.
	var pad = Vector2(545,548)
	draw_arc(pad,22,0,TAU,42,AQUA,1.5,true)
	label(538,555,"H" if include_helo else "K",19,WHITE)
	if kit:
		btn(574,524,120,"Remove helo" if include_helo else "Add helo","mix_air",3 if include_helo else 0,42)
	else:
		label(579,553,"Helo only",14,AQUA)
	label(72,605,"Click bay 03 to swap Kite B and a spare pack.   /   45 min per pack" if cap==3 else "Cutter limit   /   One Kite and one spare pack. Bay 03 unavailable.",15,GOLD)
	btn(72,631,318,"Begin watch    /    Enter","go",1,54)
	btn(402,631,169,"New seed","shuffle",0,54)
	btn(582,631,110,"Back","menu",0,54)
	label(72,724,"Simulated ship performance   •   One-time resupply available",14,MUTED)
	if zone>=0:
		var r = regions[zone]
		panel(786,40,457,370)
		label(808,77,r.name.to_upper(),17,AQUA)
		if PREVIEW.has_point(pointer):
			var cell = plan_map.index((pointer-PREVIEW.position)/PREVIEW.size*Sim.SIZE)
			label(1084,77,Sim.Map.DEPTH[plan_map.ras[cell]],14,GOLD)
		draw_texture_rect(atlas[r.key],PREVIEW,false)
		var prev = departure
		var distance_nm = 0.
		for leg in planned_legs:
			draw_dashed_line(preview_xy(prev),preview_xy(leg),AQUA,2.,5.)
			distance_nm+=prev.distance_to(leg)
			prev = leg
		for port in plan_map.ports:
			var dot = preview_xy(port.site)
			draw_circle(dot,4,GOLD)
			var off = -94 if dot.x>1120 else 10
			label(dot.x+off,clampf(dot.y-6,112,358),port.name,13,WHITE)
		var center = preview_xy(departure)
		draw_circle(center,8,INK)
		draw_arc(center,9,0,TAU,32,AQUA,1.8,true)
		draw_colored_polygon(PackedVector2Array([center+Vector2(-4,4),center-Vector2(0,6),center+Vector2(4,4)]),AQUA)
		if planned_legs:
			draw_arc(preview_xy(destination),7,0,TAU,24,PINK,2,true)
		label(808,395,"Click start   /   Right-click end",14,WHITE)
		panel(786,612,457,146)
		label(804,638,"DEPARTURE",14,AQUA)
		label(940,638,plan_map.position_text(departure),14,WHITE)
		var options = plan_map.ports.size()+1
		var w = 424./options
		btn(804,649,w-5,"On station","offshore",1 if departure==Sim.HOME else 0,35)
		for idx in plan_map.ports.size():
			var port = plan_map.ports[idx]
			btn(804+(idx+1)*w,649,w-5,port.name,"sail"+str(idx),1 if departure==port.mooring else 0,35)
		var summary = "%.1f nm   /   ~%d min at %d kn"%[distance_nm,ceili(60*distance_nm/vessel.cruise),vessel.cruise] if planned_legs else "Hold position   /   No route plotted"
		label(804,710,plan_error if plan_error else summary,15,PINK if plan_error else GOLD)
		label(804,738,"Simulated traffic   /   2023 port activity   /   No live AIS",14,MUTED)
		btn(1038,375,181,"M   Theater map","map",3,28)
func theater():
	panel(20,20,1240,760)
	label(45,63,"CARIBBEAN THEATER",25,WHITE)
	label(421,60,"CHART INDEX     /     JAMAICA",15,AQUA)
	btn(1051,36,182,"M   Return","backmap",3)
	var bounds = Rect2(45,93,896,584)
	draw_texture_rect(area_texture,bounds,false)
	for n in range(1,9):
		box(45+n*97.4,93,1,584,Color("c8eaff19"))
	for n in range(1,6):
		box(45,93+n*97.33,896,1,Color("c8eaff19"))
	for item in [["MEXICO",-100,21],["FLORIDA",-83.9,28.5],["CUBA",-80.9,22.1],["GULF OF MEXICO",-93,25.5],["ATLANTIC OCEAN",-67,27],["CARIBBEAN SEA",-78.5,14.5],["PANAMA",-82.4,8.4],["VENEZUELA",-68,7],["COLOMBIA",-76,6.5],["PUERTO RICO",-67.5,18.9],["HAITI",-73.5,19.5]]:
		label(45+(item[1]+101)*896/46,93+(34-item[2])*584/30,item[0],13,Color("cfebf3"))
	var chosen = zone if map_page=="brief" else s.zone
	for i in 3:
		var r = regions[i]
		var center = Vector2(45+(r.origin[0]+101)*896/46,93+(34-r.origin[1])*584/30)
		var mark = Rect2(center-Vector2(12.3,7.8),Vector2(24.6,15.6))
		draw_rect(mark,AQUA if chosen==i else Color("85adaeba"),false,2)
		if chosen==i:
			draw_circle(center,3,AQUA)
		if map_page=="brief":
			buttons.append([mark,"zone"+str(i),page])
		var top = 126+122*i
		if map_page=="brief":
			btn(967,top,265,r.name,"zone"+str(i),1 if chosen==i else 0)
		else:
			label(971,top+24,r.name,18,AQUA if chosen==i else MUTED)
		label(974,top+65,"%.2f° N    %.2f° W"%[r.origin[1],-r.origin[0]],15,WHITE)
		label(974,top+90,"  •  ".join(r.ports.map(func(loc):return loc[0])),14,MUTED)
	label(969,537,"DEPTH BANDS",14,AQUA)
	for i in 4:
		box(970,557+30*i,35,17,Color(["184d63","123954","0e2b49","0a1e39"][i]))
		label(1021,572+30*i,Sim.Map.DEPTH[i],15)
	label(46,716,"Made with Natural Earth    /    Generalized depth bands    /    Gameplay only",16,MUTED)
	label(46,748,"Choose a region before departure." if map_page=="brief" else "Watch remains live unless paused. Change region on a new assignment.",16,AQUA)

func draw_chart():
	box(20,98,852,568,Color("0a1b34fa"))
	for i in 13:
		var x = 20+i*71
		draw_line(Vector2(x,98),Vector2(x,666),Color("193451"))
		if i%2==0 and i<9:
			label(x+5,118,str(i*6),12,MUTED)
	for j in 9:
		var y = 98+j*71
		draw_line(Vector2(20,y),Vector2(872,y),Color("193451"))
		if j>0 and j<8:
			label(24,y+15,str(j*6),12,MUTED)
	label(640,120,"N ↑      /      GRID   6 NM",13,MUTED)
	for r in Sim.REEFS:
		var q = xy(r)
		draw_circle(q,Sim.SHOAL*SCALE,Color("244957"))
		draw_arc(q,Sim.SHOAL*SCALE,0,TAU,36,Color("75a19b"),1.5,true)
		for j in 3:
			draw_circle(q+Vector2.from_angle(2.09*j)*8,9,Color("3d7676"))
		label(q.x-19,q.y+43,"REEF",12,MUTED)
	var ship = xy(s.own)
	var vr = world.visual_range()*SCALE
	draw_circle(ship,vr,Color("42e0db12"))
	draw_arc(ship,vr,0,TAU,96,Color("52f7dd9a"),1.5,true)
	var last = ship
	if s.follow>=0:
		draw_dashed_line(ship,xy(s.contacts[s.follow].fix),AQUA,1.7,6)
	for j in s.path.size():
		var next = xy(s.path[j])
		draw_dashed_line(last,next,AQUA,1.5,6)
		draw_circle(next,5,AQUA,false,2)
		label(next.x+8,next.y,str(j+1),13,AQUA)
		last = next
	if s.avoiding:
		draw_line(ship,xy(world.detour(s.own,world.target())),PINK,2)
	for c in s.contacts:
		if c.lock>0 and c.id!=s.selected:
			symbol(c)
	if selected().lock>0:
		symbol(selected())
	if s.sortie!=-1:
		var a = xy(drawn_air)
		draw_line(a-Vector2(9,0),a+Vector2(9,0),WHITE,3)
		draw_line(a-Vector2(0,9),a+Vector2(0,9),WHITE,3)
		label(a.x+12,a.y-5,"R 01",13)
	var nose = Vector2.from_angle(s.course)*13
	draw_colored_polygon(PackedVector2Array([ship+nose,ship-nose*.76+nose.orthogonal()*.52,ship-nose*.5,ship-nose*.76-nose.orthogonal()*.52]),AQUA)
	label(clampf(ship.x-57,28,770),clampf(ship.y+31,124,658),"DDG 107",14,AQUA)
	draw_rect(SMALL,EDGE,false,1)

func symbol(c):
	var pt = xy(c.fix)
	var chosen = c.id==s.selected
	var color = BLUE if c.known else MUTED
	if c.lead: color = GOLD
	if c.done: color = AQUA if c.stage!="Missed" else MUTED
	if world.event_active(c): color = PINK
	if not c.live: color = Color("828aa6")
	if chosen:
		draw_arc(pt,16,0,TAU,32,WHITE,1.8,true)
	if c.live and not c.held:
		draw_line(pt,pt+c.vel.normalized()*17,color,1.3,true)
	if c.kind==7:
		draw_arc(pt,6,PI,TAU,14,color,2)
	elif c.known:
		draw_rect(Rect2(pt-Vector2(4,4),Vector2(8,8)),color)
	else:
		draw_arc(pt,7,0,TAU,4,color,1.7,true)
	if chosen or c.lead or world.event_active(c) or pt.distance_to(pointer)<15:
		var x = clampf(pt.x+10,22,793)
		var y = clampf(pt.y-12,121,654)
		var title = world.code(c.id)
		if world.event_active(c): title+=" SOS"
		if not c.live: title+=" ?"
		box(x-3,y-14,67 if title.length()>5 else 47,18,Color("071024d4"))
		label(x,y,title,14,color)

func deck_tags():
	if ocean.rain>.01:
		for n in 310:
			var u = fposmod(n*.56378-scenery*.41,1.0)
			var v = fposmod(n*.22883+scenery*(1.48+.09*(n%5)),1.0)
			var a = Vector2(u*1280,v*800)
			draw_line(a,a+Vector2(-9,25),Color(.7,.86,1,.19*ocean.rain),1.0,true)
	if kite_cam:
		box(26,100,357,37,Color("08112ade"))
		label(38,125,"KITE    /    "+world.scout_status()+"     K   Ship",16,AQUA)
		return
	if optics and not ocean.follow and hulls[s.selected].visible:
		box(26,100,350,62,Color("08112ade"))
		label(38,149,motion_line(),15,WHITE)
		label(38,125,"OPTICS    /    "+world.code(s.selected)+"     O   Return",16,AQUA)
		return
	elif ocean.follow:
		box(26,100,415,37,Color("08112ade"))
		label(38,125,world.unit.aircraft+"   /   "+world.flight_status()+"   /   %d min"%int(s.air_left/60.0),16,AQUA)
	var obj = hulls[s.selected]
	if obj.visible and ocean.cam.is_position_in_frustum(obj.global_position):
		var spot = ocean.cam.unproject_position(obj.global_position)
		if spot.x>70 and spot.x<799 and spot.y>155 and spot.y<640:
			var title = world.code(s.selected)+"  •  "+selected().name
			var left = clampf(spot.x-93,28,663)
			draw_line(spot-Vector2(0,12),spot-Vector2(0,36),GOLD,1.5)
			box(left,spot.y-81,206,45,Color("07122ee6"))
			label(left+8,spot.y-43,motion_line(),13,WHITE)
			label(left+8,spot.y-63,title,14,GOLD,186)
	elif not ocean.follow:
		box(26,100,376,37,Color("08112ade"))
		label(38,125,"Track outside camera view   /   O   Optics" if obj.visible else "Selected track outside visual contact",16,MUTED)

func deck_plot():
	var track = selected()
	var delta_nm = track.fix-s.own
	var span = maxf(3.,ceilf(delta_nm.length()*1.17))
	var scale_px = 69./span
	var center = Vector2(1166,362)
	var rect = Rect2(1072,248,188,226)
	panel(1072,248,188,226)
	label(1086,271,"N UP",13,MUTED)
	label(1190,271,"%d NM"%int(span),13,MUTED)
	for k in [35,70]:
		draw_arc(center,k,0,TAU,72,Color("356573"),1.3,true)
	for n in 12:
		var vec = Vector2.from_angle(n*PI/6)
		draw_line(center+vec*70,center+vec*(63 if n%3==0 else 67),MUTED,1.3)
	for c in s.contacts:
		if c.id==s.selected or not c.lock or s.own.distance_to(c.fix)>span: continue
		draw_circle(center+(c.fix-s.own)*scale_px,2.3,PINK if world.event_active(c) else MUTED)
	var mark = center+delta_nm*scale_px
	var tint = PINK if world.event_active(track) else (GOLD if track.live else MUTED)
	if delta_nm.length()>.01: draw_dashed_line(center,mark,tint,1.2,4)
	draw_arc(mark,7,0,TAU,4,tint,2,true)
	var forward = Vector2.from_angle(s.course)*9
	draw_colored_polygon(PackedVector2Array([center+forward,center-forward*.7+forward.orthogonal()*.59,center-forward*.7-forward.orthogonal()*.59]),AQUA)
	label(1085,454,"%s   %03d°   %.1f nm"%[world.code(track.id),world.bearing(delta_nm),delta_nm.length()],15,tint)
	if rect.has_point(pointer): draw_rect(rect,AQUA,false,2)
	buttons.append([rect,"plot",page])

func hud():
	box(0,0,1280,85,Color("061125f5"))
	box(0,84,1280,1,Color("38708a"))
	insignia(38,42,AQUA)
	box(183,19,1,48,EDGE)
	meter(203,72,190,s.elapsed/float(Sim.LIMIT),PINK)
	label(65,39,"TRIDENT",23,PINK)
	label(66,61,"CAREER" if on_duty else "BLUE CURRENT",14,AQUA)
	label(202,36,world.stamp()+("  /  RTB" if on_duty and career.data.phase=="return" else "  /  20:00"),22)
	label(202,62,("SQUALL" if world.in_squall(s.own) else ("DUSK" if s.sunset else ("PORT" if ocean.shelter>.55 else "FAIR")))+"   •   ID %.1f NM"%world.visual_range(),14,MUTED)
	btn(428,23,117,"V   "+("Deck" if chart else "Chart"),"chart",3)
	btn(556,23,112,"C   Helo" if s.has_helo else "C   Kite","cam")
	btn(680,23,109,"J   Log","log")
	btn(800,23,114,"F1   Orders","help")
	btn(925,23,140,"Return to port" if on_duty else "Stand down","report")
	if on_duty:
		var returning = career.data.phase=="return"
		var goal = s.departure if returning else s.destination
		var title = "KINGSTON" if returning else "CHECKPOINT" if not career.data.kind else "PATROL AREA"
		label(430,76,"%s   /   %.2f NM      •      %d CP      •      F5  Save"%[title,s.own.distance_to(goal),career.data.points],14,AQUA)
	btn(1076,23,180,"Esc   Command","menu")
	if chart and world.geo:
		draw_rect(chart_rect(),EDGE,false,1)
		var handle = grip()
		draw_rect(handle,AQUA if handle.has_point(pointer) or sizing else Color("17405b"))
		for length in [6,12,18]:
			var tip = handle.end-Vector2(3,3)
			draw_line(tip-Vector2(length,0),tip-Vector2(0,length),INK if sizing or handle.has_point(pointer) else WHITE,1.5,true)
	if chart and world.geo and map_scale==1.:
		btn(404,100,133,"Z   Paired" if paper.paired else "Z   Fit pair","pair",3 if paper.paired else 0,27)
		btn(542,100,146,"D   Priority" if paper.priority else "D   All traffic","priority",3 if paper.priority else 0,27)
		btn(693,100,107,"Home   Reset","reset",0,27)
		btn(805,100,64,"M   Map","map",0,27)
	var expanded = chart or not compact
	panel(888,98,372,568 if expanded else 139)
	var transit = on_duty and (career.data.kind==0 or career.data.phase=="return")
	if transit:
		label(906,129,"SAILING ORDERS",15,AQUA)
	else:
		label(906,129,"CASE DESK",15,AQUA)
		label(1006,129,"%d / 3 closed"%closed(),14,MUTED)
	if not chart:
		btn(1113,107,128,"I   Fold" if expanded else "I   Expand","compact",3,27)
	elif world.geo:
		btn(1113,107,128,"–   Split map" if map_scale==1. else "–   Full map","resize_map",3,27)
	else:
		for n in 3: box(1146+32*n,120,27,5,AQUA if s.contacts[n].done else EDGE)
	if transit:
		var inbound = career.data.phase=="return"
		var target = s.departure if inbound else s.destination
		label(906,172,"Return to Kingston" if inbound else "Kingston shakedown",24)
		label(906,211,"%.2f NM   /   %s"%[s.own.distance_to(target),"Mooring" if inbound else "Checkpoint"],19,GOLD)
		if expanded:
			box(905,235,337,1,EDGE)
			label(906,277,career.data.reason if inbound else "Follow the plotted course.",19)
			label(906,316,"Recover aircraft before arrival." if inbound else "The cutter turns home on arrival.",16,MUTED)
			label(906,350,"Points settle at the mooring." if inbound else "Watch traffic and adjust speed.",16,MUTED)
			btn(906,389,335,"Replot course","replot",1,43)
			btn(906,446,335,"R   Recall helicopter" if s.has_helo else "G   Recall Kite","recall",3,39)
			label(906,531,("MH-65    /    "+("On deck" if s.sortie==-1 else "Airborne")) if s.has_helo else "KITE    /    "+world.scout_status(),17,AQUA)
			label(906,579,"Use 60x for a faster crossing.",16)
			label(906,618,"Esc saves and opens Career.",16,MUTED)
	else:
		for n in 3:
			var lead = s.contacts[n]
			btn(905+n*114,144,106,world.code(n)+("  ✓" if lead.done else ("  ID" if lead.known else "  ?")),"pick"+str(n),3 if n==s.selected else 0)
		var active = []
		for id in s.calls:
			if world.event_active(s.contacts[id]): active.append(id)
		if active:
			for j in active.size():
				var i = active[j]
				var left = maxi(0,s.contacts[i].deadline-s.elapsed)
				btn(905+170*j,192,165,"SOS  %s   %02d:%02d"%[world.code(i),int(left/60.0),left%60],"pick"+str(i),2,32)
		else:
			label(906,214,"Rescues   %d / 2     •     Missed   %d"%[s.saved,s.missed],15,MUTED)
		if expanded:
			box(905,235,337,1,EDGE)
			contact_panel()
		elif world.geo:
			deck_plot()
	box(0,679,1280,121,Color("061125f5"))
	box(0,679,1280,1,Color("38708a"))
	for x in [281,439,586,1024]: box(x,694,1,61,EDGE)
	meter(454,715,113,s.fuel/100.,GOLD if s.fuel<20 else AQUA)
	meter(454,751,113,s.air_left/float(world.unit.reserve) if s.has_helo else world.selected_uav().charge/2700.,BLUE)
	label(21,706,"SHIP   %03d°    %.1f kn"%[world.bearing(Vector2.from_angle(s.course)),sailing_speed],16,AQUA)
	btn(21,719,40,"−","slower")
	label(74,743,"%02d kn"%s.set_speed,17)
	btn(141,719,40,"+","faster")
	btn(191,719,79,"X   Stop","stop")
	var mode = "Station"
	if s.follow>=0:
		mode = "Follow "+world.code(s.follow)
	elif s.path:
		mode = "Route  %d"%s.path.size()
	if s.avoiding: mode = "Diverting"
	if s.inlet>=0: mode = "Port approach" if s.path else ("At anchor" if s.refilled else "P   Replenish")
	if s.service>0: mode = "Service %d s"%(s.service-s.elapsed)
	if s.guard>=0: mode = "Giving way"
	var eta = s.own.distance_to(world.target())*60.0/s.set_speed
	label(295,706,mode,16)
	label(295,743,"ETA  %d min"%ceili(eta) if s.follow>=0 or s.path else "Holding",16,MUTED)
	label(454,706,"FUEL   %d%%"%roundi(s.fuel),16)
	label(454,743,"Air   %d min"%int(s.air_left/60.0) if s.has_helo else "Kite   %d min"%int(world.selected_uav().charge/60.),15,MUTED)
	label(605,706,"CLOCK    /    "+("PAUSED" if s.paused else "RUNNING"),15,AQUA)
	btn(605,719,98,"Resume" if s.paused else "Pause","pause",2 if s.paused else 0)
	for j in 5:
		btn(710+j*62,719,56,str(Sim.RATES[j])+"×","rate"+str(j),1 if s.rate==j else 0)
	btn(1032,719,211,"On alert   /   "+s.assist,"assist_mode")
	label(1035,706,"F5  Save    •    F9  Load",15,MUTED)
	label(22,784,("Drag map corner to resize     Right-click   Course / follow     Shift   Append     Tab   Clock     Space   Pause" if chart else "Drag   Orbit     Wheel   Zoom     O   Optics     I   Fold panel     F4   Hide HUD     V   Chart     C   Helo     Tab   Clock     Space   Pause"),15,MUTED)

	if s.scout.kit and not transit:
		var u = world.selected_uav()
		box(0,760,1280,40,Color("0b2036"))
		btn(12,764,159,"A   "+world.scout_status(s.scout),"select_a",3 if not s.active_b else 0,32)
		if s.wing.kit: btn(177,764,159,"N   B  "+world.scout_status(s.wing),"select_b",3 if s.active_b else 0,32)
		label(344,778,"%d min"%ceili(u.charge/60.),13,AQUA)
		label(344,794,"%d spare"%s.scout.packs,13,GOLD)
		btn(445,764,120,"Q   Retask" if u.target>=0 else "Q   Scout","scout",3,32)
		btn(575,764,124,"G   Return","recover",0,32)
		btn(707,764,110,"K   Ship" if kite_cam else "K   View","kite_view",3 if kite_cam else 0,32)
		btn(827,764,115,"T   Area","patrol",1 if placing else 0,32)
		btn(952,764,143,"Y   Auto" if u.repeat_area else "Y   Single","rotate",1 if u.repeat_area else 0,32)
		label(1109,785,"PAD   %ds"%(s.deck_until-s.elapsed) if s.deck_until>s.elapsed else ("PAD   RECOVERY" if s.sortie==-2 else ("PAD   CHECK" if s.ready_at>s.elapsed else "PAD   CLEAR")),14,MUTED)
		if placing or fade>0:
			box(22,573,650,31,Color("08192af2"))
			label(34,595,"Click sea for a 1.25 nm patrol orbit    /    Esc cancels" if placing else note,15,GOLD,620)

func closed():
	return s.leads.filter(func(i): return s.contacts[i].done).size()

func contact_panel():
	var c = selected()
	var i = c.id
	var dist = c.fix.distance_to(s.own)
	var identity = c.name if c.known else (Sim.TYPES[c.kind]+" ?" if c.lock==2 else "Unidentified")
	label(906,268,world.code(i)+"    "+identity,21,WHITE,332)
	var reading = "%03d°   /   %.1f nm"%[world.bearing(c.fix-s.own),dist]
	label(906,296,reading+"   /   "+("LIVE" if c.live else "Last fix "+world.stamp(c.seen)),15,AQUA if c.live else GOLD)
	if c.known:
		label(906,326,Sim.TYPES[c.kind]+"   •   "+c.flag+"   •   "+Sim.LOADS[c.kind],15,MUTED,336)
		label(906,350,c.from+"   →   "+c.to,15,WHITE,335)
	else:
		label(906,326,"Visual ID at %.1f nm or send aircraft"%world.visual_range(),15,MUTED)
		label(906,350,"No confirmed registry",15,MUTED)
	var text = c.report
	if text=="":
		text = "Hail for manifest" if c.known else "Shadow to establish identity"
	if world.event_active(c): text = c.signal+"   /   Ship aid %.1f nm"%world.rescue_range()
	if s.service>0: text = "At anchor • refilling stores"
	if s.board>=0: text = "Boarding "+world.code(s.board)+" • %d s remaining"%(s.finish-s.elapsed)
	if c.kind==7: text = "Civil aviation • monitor only"
	if c.done and c.stage=="Missed": text = "Assistance window closed"
	box(905,362,337,34,Color("362e30"))
	box(905,362,3,34,GOLD)
	label(916,385,text,15,GOLD,322)
	if s.board>=0: meter(905,395,337,1.0-(s.finish-s.elapsed)/float(world.inspection_time()),GOLD)
	if s.follow==i and s.offset>1.5:
		btn(905,406,163,"U   "+["Nearest","Astern","Port","Starboard"][s.station],"station",3)
	else:
		if not c.known and not c.done and not world.event_active(c) and c.kind!=7:
			btn(905,406,163,"Z   Full sector" if chart and paper.paired else ("Z   Fit pair" if chart and world.geo else "V   Switch view"),"pair" if chart and world.geo else "chart")
		else:
			btn(905,406,163,"F   Shadow","shadow")
	btn(1078,406,163,"Close to 0.9 nm","close")
	btn(905,452,163,("L   Retask" if s.sortie>=0 or s.sortie==Sim.ORBIT else "L   Send helo") if s.has_helo else "L   Send Kite","air")
	btn(1078,452,163,"R   Recall","recall")
	if s.board==i:
		label(906,526,"Inspection in progress",17,AQUA)
	elif world.event_active(c):
		btn(905,498,336,"A   Assist","assist",1,42)
	elif c.stage=="Evidence":
		btn(905,498,163,"Seize cargo","seize",2,42)
		btn(1078,498,163,"Release","release",3,42)
	elif c.stage=="Held":
		btn(905,498,336,"B   "+("Board" if dist<=1.5 else "Approach for boarding"),"inspect",1,42)
	elif not c.done and c.kind!=7:
		btn(905,498,336,"H   Hail" if c.known else "F   Follow for ID","hail" if c.known else "shadow",1,42)
	else:
		label(906,526,c.stage if c.done else "No action required",17,AQUA)
	box(905,554,337,1,EDGE)
	label(906,580,world.unit.call.to_upper()+"    /    "+world.flight_status() if s.has_helo else "KITE    /    "+world.scout_status(),15,BLUE)
	if c.live:
		label(906,607,"TRACK   %03d°   /   %.1f kn"%[world.bearing(c.vel),0.0 if c.held else c.vel.length()],14,PINK)
	else:
		label(906,607,"LAST REPORT",13,PINK)
	draw_multiline_string(ThemeDB.fallback_font,Vector2(906,632),s.log[0],HORIZONTAL_ALIGNMENT_LEFT,333,14,2,WHITE)
	if s.service>0:
		box(903,403,341,141,Color("09112afa"))
		label(922,442,"PORT SERVICE",19,AQUA)
		label(922,473,"Fuel and aircraft stores",16,WHITE)
		var progress = 1.0-(s.service-s.elapsed)/720.0
		box(923,489,296,6,EDGE)
		box(923,489,296*progress,6,AQUA)
		label(922,526,"Ready at "+world.stamp(s.service)+"   /   Advance the clock",15,GOLD)
		buttons = buttons.filter(func(b):return b[0].position.y<403 or b[0].position.y>544)


func overlay():
	panel(96,62,900,672)
	if page=="stand":
		label(142,150,"Return to Kingston?" if on_duty else "Stand down?",42)
		label(142,216,"Return before the checkpoint earns no points." if on_duty and not career.data.kind and career.data.phase=="out" else "%d of 3 cases closed. %d people assisted."%[closed(),s.saved],22)
		label(142,268,"Close orders, recall aircraft and plot a course home. No progress earns zero." if on_duty else "This ends the current watch. Unfinished objectives will cost points.",18,MUTED)
		btn(142,338,255,"Plot return" if on_duty else "End and score watch","confirm",2,46)
	elif page=="log":
		label(142,130,"Radio log",34)
		for i in mini(10,s.log.size()-log_offset):
			label(144,191+i*41,s.log[log_offset+i],18,AQUA if i==0 else WHITE)
		btn(144,642,144,"Newer","up")
		btn(302,642,144,"Older","down")
	else:
		label(142,132,"Standing orders",36)
		label(143,608,"Z   Fit ship and track     D   Priority traffic     I   Fold deck panel     O   Optics",16,AQUA)
		var rows = [
			"Select a gold lead with 1, 2 or 3. F follows it. X orders an emergency stop.",
			"Right-click open water to move. Shift adds legs. U cycles shadow position.",
			"Grey ? marks a last fix. Blue is identified. The green ring shows visual range.",
			"L sends air to a track. Ctrl + right-click water to search. R recalls for deck checks.",
			"H requests papers after ID. B closes to board. Press B again inside 1.5 nm.",
			"Seize unpermitted cargo only. Release a valid permit. Check the log with J.",
			"Click a pink SOS. Bring ship or aircraft inside 1.7 nm. Press A to assist.",
			"Close three cases, resolve two calls and recover your aircraft before 20:00.",
			"P plots to port. Press P on arrival with air aboard for one 12-minute resupply.",
			"Kite    Q track    T area + click    Y repeat    N switch    K view    G recall / cancel",
			"Space pauses. F5 saves one slot. F9 restores paused. Esc opens Command."]
		if on_duty:
			rows[8] = "P opens return orders. Recover aircraft to settle at Kingston."
			rows[9] = "Esc saves to the career desk. F5 saves this watch. F9 restores it paused."
			rows[10] = "Space pauses. Use the clock buttons to accelerate the voyage."
			if not s.has_helo:
				rows[3] = "Q sends Kite. T plots a search. G recalls it. K follows its camera."
				rows[6] = "Kite cannot rescue. Bring the ship within %.1f nm and press A."%world.rescue_range()
			elif "boat" in world.modules:
				rows[6] = "Assist with A inside 2.4 nm by ship or 1.7 nm by helicopter."
			if not career.data.kind or career.data.phase=="return":
				rows = ["Follow the plotted course. Replot course restores it after a diversion.",
					"Shakedown turns home automatically at the checkpoint. Patrol cases are closed.",
					"Use R to recall the helo or G for Kite."] + rows.slice(8)
		for i in rows.size():
			label(143,184+i*38,rows[i],17,WHITE if i%2==0 else MUTED)
	label(488,667,"PAUSED" if s.paused else "LIVE    •    Space pauses",15,GOLD)
	btn(730,635,213,"Esc   Return","continue",1,50)

func report():
	panel(86,47,1016,704)
	label(130,100,"AFTER ACTION     /     %05d     /     %s"%[s.number,world.stamp()],16,AQUA)
	var result = "Watch incomplete"
	if s.correct==3 and s.saved==2 and s.sortie==-1 and s.collisions==0:
		result = "Mission accomplished"
	elif s.result in ["Relieved of command","Fuel exhausted"]:
		result = s.result
	elif s.correct>=2:
		result = "Partial success"
	label(127,161,result,44)
	label(130,203,s.result+"   •   %d seizures   •   %d assisted   •   %d missed"%[s.seized,s.saved,s.missed],18,MUTED)
	var pts = world.score()
	var cats = ["Cases resolved","Safety","Inspections","Fuel reserve","Emergency response","Judgment"]
	var maxes = [35,20,15,10,10,10]
	for i in 6:
		var y = 271+i*51
		label(131,y,cats[i],17)
		box(335,y-11,140,7,EDGE)
		box(335,y-11,140.0*pts[i]/maxes[i],7,AQUA)
		label(494,y,"%d / %d"%[pts[i],maxes[i]],16,MUTED)
	label(625,268,"CASE REVIEW",15,PINK)
	for i in 3:
		var c = s.contacts[i]
		label(625,307+i*61,world.code(i)+"    "+c.name+"   /   "+c.stage,17)
		label(625,330+i*61,"Unpermitted cargo" if c.illicit else "Valid replacement seal",15,MUTED)
	label(625,510,"Fuel %.0f%%    •    %d collisions"%[s.fuel,s.collisions],16,MUTED)
	label(130,605,"%d / 100"%pts.reduce(func(a,b): return a+b,0),39,GOLD)
	btn(131,652,260,"New assignment","restart",1,50)
	btn(410,652,225,"Replay this seed","retry",0,50)
	btn(653,652,205,"Restore F9","load",0,50)
	btn(875,652,180,"Command","menu",0,50)


func draw_career():
	var d = career.data
	panel(44,44,660,710)
	box(44,44,660,3,AQUA)
	label(79,95,"CAREER     /     CARIBBEAN     •     WMEC 910",16,AQUA)
	label(78,154,"Kingston",50,WHITE)
	label(79,192,"USCGC Thetis     /     "+Mods.ITEMS[d.fit[0]][0]+"     /     Boarding team",18,MUTED)
	label(79,238,"%03d   COMMAND POINTS"%d.points,21,GOLD)
	label(421,238,"%02d   WATCHES"%d.ledger.size(),18,AQUA)
	box(80,263,582,1,EDGE)
	if career_ok and d.phase=="port":
		label(79,310,"ORDERS    /    14:00 - 20:00    /    Offshore mooring",16,PINK)
		btn(80,337,580,"Kingston shakedown      /      40 CP","shakedown",1,52)
		label(80,420,"Reach the plotted checkpoint 2 NM offshore. Return automatically.",16)
		label(80,448,"30 checkpoint    +    5 safe conduct    +    5 recovery",15,MUTED)
		btn(80,486,580,"Blue Current patrol      /      100 CP","patrol_order",3,52)
		label(80,570,"Resolve three leads and two distress calls. Return by sea.",16)
		label(80,598,"55 cases    +    20 rescues    +    15 safety    +    10 recovery",15,MUTED)
	elif career_ok:
		label(80,319,"WATCH %02d     /     %s"%[d.mission,career.TITLES[d.kind]],24)
		label(80,374,"%s      •      %.1f NM to base      •      %d%% fuel"%["Returning" if d.phase=="return" else "Underway",d.watch.own.distance_to(d.watch.departure),d.watch.fuel],18,AQUA)
		btn(80,443,580,"Resume watch     /     Enter","resume_career",1,50)
		label(80,537,"F5 saves this career. F9 restores the latest checkpoint.",16,MUTED)
	if career.warning: label(80,644,career.warning,17,GOLD)
	btn(80,676,209,"Esc   Main menu","leave_desk")
	if career_ok and d.phase=="port":
		btn(310,676,175,"R   Refit ship","yard",3,38)
	label(505,701,"Service  "+world.duration(d.time),14,MUTED)
	if not d.ledger: return
	var entry = d.ledger.back()
	panel(754,140,468,484)
	label(790,186,"LAST WATCH     /     %02d"%entry.id,16,AQUA)
	label(790,230,career.TITLES[entry.kind],26)
	label(790,267,entry.reason,18,GOLD)
	label(790,297,("Returned" if entry.safe else "Assisted return")+"   /   %d%% fuel   /   "%entry.fuel+world.duration(entry.elapsed),16,MUTED)
	for i in 4:
		label(790,350+40*i,["Primary objective","Rescue","Safe conduct","Recovery"][i],18)
		label(1110,350+40*i,"+%d"%entry.earned[i],18,AQUA)
	box(790,501,383,1,EDGE)
	label(790,548,"AWARDED     +%d CP"%entry.award,24,GOLD)
	label(790,586,"Refueled   /   "+("1 h service" if entry.safe else "6 h assistance"),16,MUTED)

func yard_action(action):
	yard_message = ""
	if action=="cancel":
		page = "career"
	elif action=="preview":
		yard_hull = Mods.DDG if yard_hull==Mods.CUTTER else Mods.CUTTER
		station_index = 0
	elif action.begins_with("station/"):
		station_index = int(action.get_slice("/",1))
	elif action.begins_with("part/"):
		var id = action.get_slice("/",1)
		if Mods.compatible(yard_hull,station_index,id):
			if yard_hull==Mods.DDG: ddg_draft[station_index] = id
			else: draft[station_index] = id
	elif action=="install" and yard_hull==Mods.CUTTER:
		if career.refit(draft):
			yard_message = "Fit saved. Stored modules can be reinstalled free."
			audio.play("accept")
		else:
			yard_message = career.warning
			audio.play("reject")
	elif action=="reset_fit":
		if yard_hull==Mods.DDG: ddg_draft = Mods.DDG_FIT.duplicate()
		else: draft = career.data.fit.duplicate()

func yard_profile(hull):
	var outline = PackedVector2Array([Vector2(91,289),Vector2(153,249),Vector2(234,236),
		Vector2(621,236),Vector2(664,251),Vector2(664,327),Vector2(621,342),
		Vector2(234,342),Vector2(153,329),Vector2(91,289)])
	draw_colored_polygon(outline,Color("103448"))
	draw_polyline(outline,Color("5ab6be"),2,true)
	draw_dashed_line(Vector2(74,289),Vector2(688,289),MUTED,1.,7.)
	for y in [254,315]:
		box(282,y,178,8,EDGE)
	for x in [480,510,540,570,600]:
		box(x,248,3,82,EDGE)
	for i in hull.slots.size():
		var slot = hull.slots[i]
		var x = 91+slot[3]*573
		var r = 16+slot[1]*4
		btn(x-r,289-r,r*2,"%02d"%(i+1),"station/"+str(i),1 if i==station_index else 3,r*2)
		label(x-5,369,Mods.SIZE[slot[1]],14,AQUA if i==station_index else MUTED)

func draw_yard():
	var d = career.data
	var hull = Mods.HULLS[yard_hull]
	var preview = yard_hull==Mods.DDG
	var fit = ddg_draft if preview else draft
	var used = Mods.power(fit)
	var price = 0 if preview else Mods.cost(fit,d.owned)
	var issue = Mods.check(draft,d.owned,d.points)
	var slot = hull.slots[station_index]
	panel(40,36,1200,726)
	box(40,36,1200,3,AQUA)
	label(76,82,"KINGSTON    /    SHIPYARD",16,AQUA)
	label(75,135,hull.name+"   /   "+yard_hull,37)
	label(76,175,"LAYOUT PREVIEW    /    Hull unavailable" if preview else "REFIT    /    Select a station to compare modules",16,GOLD if preview else MUTED)
	btn(485,75,196,"Back to Thetis" if preview else "Preview Gravely","preview",3,41)
	box(713,71,1,621,EDGE)
	label(748,86,"STATION  %02d     /     SIZE  %s"%[station_index+1,Mods.SIZE[slot[1]]],16,AQUA)
	label(748,133,slot[0],32)
	label(749,168,("Preview   /   " if preview else "Fitted   /   ")+Mods.ITEMS[fit[station_index] if preview else d.fit[station_index]][0],16,MUTED)
	yard_profile(hull)
	for i in hull.slots.size():
		var st = hull.slots[i]
		var x = 76+int(i/4)*315
		var y = 399+(i%4)*54
		btn(x,y,299,"%02d   %s  [%s]  /  %s"%[i+1,st[0],Mods.SIZE[st[1]],Mods.ITEMS[fit[i]][0]],"station/"+str(i),1 if i==station_index else 3 if not preview and fit[i]!=d.fit[i] else 0,43)
	var row = 0
	for id in Mods.ITEMS:
		var item = Mods.ITEMS[id]
		if item[1]!=slot[2]: continue
		var y = 197+row*91
		var locked = not Mods.compatible(yard_hull,station_index,id)
		var tag = "Too large" if locked else "Preview" if preview else "Owned" if id in d.owned else "%d CP"%item[4]
		var caption = "%s   /   %s     ·     %d power     ·     %s"%[item[0],Mods.SIZE[item[2]],item[3],tag]
		if locked:
			box(749,y,452,40,Color("112439"))
			label(762,y+26,caption,15,AQUA if id==fit[station_index] else MUTED)
		else:
			btn(749,y,452,caption,"part/"+id,1 if fit[station_index]==id else 0,40)
		label(751,y+65,item[5],15,MUTED if locked else WHITE)
		row += 1
	box(75,622,606,1,EDGE)
	label(76,657,"POWER    %d / %d"%[used,hull.power],17,PINK if used>hull.power else AQUA)
	for i in hull.power:
		box(249+i*26,642,21,16,(PINK if used>hull.power else AQUA) if i<used else EDGE)
	btn(76,693,172,"Esc   Back","cancel",0,42)
	if preview:
		btn(750,693,216,"Reset preview","reset_fit",0,42)
		label(749,614,"Over power limit by %d."%(used-hull.power) if used>hull.power else "Test fit only. Changes are temporary.",17,PINK if used>hull.power else GOLD)
		label(749,653,"Weapon stations await fleet integration.",16,MUTED)
		return
	if "kite" in draft:
		label(749,566,"Kite aboard. Rescues require the ship.",16,GOLD)
	else:
		label(749,566,"MH-65 aboard. Air rescue available.",16,AQUA)
	label(749,603,"Balance   %d CP       /       Cost   %d CP       /       Left   %d"%[d.points,price,d.points-price],17,GOLD if price>d.points else WHITE)
	label(749,653,yard_message if yard_message else issue if issue else "Changes apply together. Removed modules stay in store.",15,PINK if issue or (career.warning and yard_message) else AQUA)
	btn(750,693,133,"Undo draft","reset_fit",0,42)
	if draft!=d.fit and not issue:
		btn(894,693,308,"Install modules    /    %d CP"%price,"install",1,42)
	else:
		label(953,720,"Check draft" if issue else "Fit installed",17,MUTED)
