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
var world
var ocean = Ocean.new()
var hulls = []
var started = false
var page = "home"
var chart = true
var remainder = 0.0
var scenery = 0.0
var buttons = []
var pointer = Vector2(-50,-50)
var dragging = false
var note = ""
var fade = 0.0
var slot = ProjectSettings.globalize_path("res://.blue-current.save")
var menu_seed = 1
var daylight = 1.0
var scene_sun
var log_offset = 0
var rendered_course = -PI/2
var auto_frame = true

var last_alert = ""
var s:
	get: return world.s

func _ready():
	world = Sim.new(randi_range(10000,99999))
	menu_seed = s.number
	ocean.z_index = -2
	add_child(ocean)
	for item in ocean.view.get_children():
		if item is DirectionalLight3D:
			scene_sun = item
	build_models()
	set_process_input(true)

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
		var size = [57,52,15,18,37,35,40][c.kind]
		var tint = ["ad5848","2c4664","147888","eef2f6","c76653","eee9de","8595ab"][c.kind]
		ocean.part(ship,Vector3(0,1,0),Vector3(size,4,size*.24),tint)
		ocean.part(ship,Vector3(-size*.27,4,0),Vector3(size*.22,6,size*.2),"e8e9f1")
		ocean.part(ship,Vector3(-size*.27,7,0),Vector3(size*.2,1,size*.21),"22364e")
		ocean.part(ship,Vector3(-size*.3,9,0),Vector3(.4,4,.4),"b1bac8")
		if c.kind in [0,4]:
			for k in 4:
				ocean.part(ship,Vector3(size*(.15*k-.09),4,0),Vector3(size*.14,5,size*.21),["108893","ae6d46","ba4642","285488"][k])

func begin(number):
	world = Sim.new(number)
	started = true
	for item in hulls:
		ocean.view.remove_child(item)
		item.queue_free()
	hulls.clear()
	build_models()
	remainder = 0
	chart = true
	ocean.follow = false
	ocean.yaw = -1.29
	ocean.distance = 272
	ocean.pitch = .34
	last_alert = ""
	fade = 0.0
	page = ""
	log_offset = 0

func say(message):
	note = message
	fade = 4.5

func load_game():
	var restored = Sim.new()
	if not restored.load_slot(slot):
		say("No readable save in this slot")
		return
	begin(restored.s.number)
	world = restored
	s.paused = true
	last_alert = s.last_event
	say("Watch restored • Space to resume")

func _process(dt):
	rendered_course = lerp_angle(rendered_course,s.course,1.0-exp(-11.0*dt)) if not s.paused else s.course
	fade = maxf(0,fade-dt)
	if started and not s.paused and not s.result:
		remainder += minf(dt,.25)*Sim.RATES[s.rate]
		while remainder>=2:
			world.step()
			remainder -= 2
			if world.alert or s.result:
				world.alert = false
				remainder = 0
				break
	if started and s.result and page not in ["home","brief"]:
		page = "report"
	if s.last_event!="" and s.last_event!=last_alert:
		last_alert = s.last_event
		say(last_alert)
	if not started or not s.paused:
		scenery += dt
	render_ocean(dt)
	queue_redraw()

func relative(v):
	return (v-s.own).rotated(-rendered_course)

func render_ocean(dt):
	var showcase = not started or page in ["home","brief","restart"]
	var delta = dt if not started or not s.paused else 0.0
	ocean.sea.set_shader_parameter("underway",.85 if not started else clampf(s.speed/25,0,1))
	daylight = clampf(1.0-(s.elapsed-12600)/5400.0,.13,1.0)
	var light = daylight*(.62 if world.weather() else 1.0)
	ocean.sky.set_shader_parameter("sunlight",light)
	ocean.sky.set_shader_parameter("watch",float(s.elapsed)/Sim.LIMIT if started else -1.0)
	ocean.sea.set_shader_parameter("sunlight",light)
	scene_sun.light_energy = 1.3*light
	ocean.cam.environment.ambient_light_energy = .2+.45*light
	if auto_frame and not showcase and not ocean.follow:
		ocean.yaw = -PI/2-relative(selected().fix).angle()+.24
	ocean.update_scene(scenery,delta,s.sortie!=-1,showcase)
	var air_delta = relative(s.air)
	var helo = air_delta.normalized() * minf(air_delta.length()*185,112+23*air_delta.length())
	if s.sortie!=-1 and not showcase:
		ocean.heli.position += Vector3(helo.x,0,helo.y)*ocean.lift
		if ocean.follow:
			ocean.cam.position += Vector3(helo.x,0,helo.y)*ocean.lift
	for c in s.contacts:
		var h = hulls[c.id]
		var offset = relative(c.pos)
		var near_air = s.sortie!=-1 and s.air.distance_to(c.pos)<3 and ocean.follow
		h.visible = started and c.live and (offset.length()<world.visual_range()+3 or near_air) and c.known
		if not h.visible:
			continue
		var range3d = 112+offset.length()*23
		var pos = offset.normalized()*range3d
		h.position = Vector3(pos.x,72 if c.kind==7 else .4*sin(scenery+c.id),pos.y)
		h.rotation.y = rendered_course-c.vel.angle()
		h.rotation.x = .03*sin(scenery+c.id)

func selected():
	return s.contacts[s.selected]

func pick(i):
	s.selected = i
	if not chart:
		frame_target()

func frame_target():
	auto_frame = true
	var angle = relative(selected().fix).angle()
	ocean.yaw = -PI/2-angle+.22
	ocean.pitch = .34
	ocean.distance = 272
	ocean.follow = false

func act(action):
	var i = s.selected
	match action:
		"start": page = "brief"
		"go": begin(menu_seed)
		"shuffle": menu_seed = randi_range(10000,99999)
		"continue": page = ""
		"restart":
			menu_seed = randi_range(10000,99999)
			page = "brief"
		"retry": begin(s.number)
		"help": page = "orders"
		"menu": page = "home"
		"report": page = "stand"
		"confirm": world.end_watch()
		"legacy": get_tree().change_scene_to_file("res://Patrol.tscn")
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
		"faster": s.set_speed = mini(30,s.set_speed+2)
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
		"air": say(world.launch(i))
		"recall": say(world.recall())
		"inspect": say(world.board(i))
		"seize": say(world.resolve(i,true))
		"release": say(world.resolve(i,false))
		"assist": say(world.assist(i))
		_:
			if action.begins_with("pick"):
				pick(int(action.substr(4)))
			if action.begins_with("rate"):
				s.rate = int(action.substr(4))
				s.paused = false

func _input(e):
	if e is InputEventKey and e.pressed and not e.echo:
		var k = e.keycode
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
		if k==KEY_ESCAPE:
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
				if page=="home":
					act("continue" if started else "start")
				elif page=="brief":
					act("go")
			if page=="home":
				if k==KEY_F1: act("legacy")
				if k==KEY_F2: act("watch")
			return
		var keys = {KEY_V:"chart",KEY_F:"shadow",KEY_U:"station",KEY_H:"hail",KEY_A:"assist",KEY_B:"inspect",KEY_X:"stop",
			KEY_L:"air",KEY_R:"recall",KEY_C:"cam",KEY_UP:"faster",KEY_DOWN:"slower",
			KEY_1:"pick0",KEY_2:"pick1",KEY_3:"pick2",KEY_J:"log",KEY_F1:"help"}
		if keys.has(k):
			act(keys[k])
		if k==KEY_TAB:
			act("rate"+str((s.rate+1)%5))
	if e is InputEventMouseMotion:
		pointer = e.position
		if dragging and page=="" and not chart:
			auto_frame = false
			ocean.yaw -= e.relative.x*.008
			ocean.pitch = clampf(ocean.pitch+e.relative.y*.004,.09,1.25)
	if e is InputEventMouseButton:
		var p = e.position
		pointer = p
		if not e.pressed:
			dragging = false
			return
		if e.button_index==1:
			for b in buttons:
				if b[0].has_point(p) and b[2]==page:
					act(b[1])
					return
		if page!="":
			return
		if not chart:
			if e.button_index in [4,5]:
				ocean.distance = clampf(ocean.distance+(14 if e.button_index==5 else -14),88,620)
			dragging = e.button_index==1
			return
		if not SMALL.has_point(p):
			return
		var closest = -1
		var dist = 14.0
		for c in s.contacts:
			if c.lock>0:
				var d = xy(c.fix).distance_to(p)
				if d<dist:
					closest = c.id
					dist = d
		if closest>=0 and not e.shift_pressed:
			pick(closest)
			if e.button_index==2:
				act("shadow")
		elif e.button_index==2:
			say(world.route((p-SMALL.position)/SCALE,e.shift_pressed))


func box(x,y,w,h,col):
	draw_rect(Rect2(x,y,w,h),col)

func label(x,y,t,size=16,col=WHITE,width=-1):
	draw_string(ThemeDB.fallback_font,Vector2(x,y),str(t),HORIZONTAL_ALIGNMENT_LEFT,width,size,col)

func panel(x,y,w,h):
	box(x,y,w,h,Color("090e24ed"))
	draw_rect(Rect2(x,y,w,h),EDGE,false,1)
	box(x,y,46,2,AQUA)

func btn(x,y,w,title,action,mode=0,h=36):
	var r = Rect2(x,y,w,h)
	var hot = r.has_point(pointer)
	var col = [Color("1a2543"),AQUA,Color("563052"),Color("164352")][mode]
	draw_rect(r,col.lightened(.16) if hot else col)
	draw_rect(r,AQUA if hot else [EDGE,AQUA,PINK,Color("268a93")][mode],false,1)
	draw_string(ThemeDB.fallback_font,Vector2(x+2,y+h/2+5),title,HORIZONTAL_ALIGNMENT_CENTER,w-4,15,INK if mode==1 else WHITE)
	buttons.append([r,action,page])

func xy(p):
	return SMALL.position+p*SCALE

func _draw():
	buttons.clear()
	if page=="home":
		home()
	elif page=="brief":
		brief()
	elif page=="report":
		report()
	elif page in ["orders","log","stand"]:
		overlay()
	else:
		if chart:
			draw_chart()
		else:
			deck_tags()
		hud()
	if fade>0 and page in ["","home"]:
		box(25,607,540,46,Color("0a102bf8"))
		box(25,607,4,46,GOLD)
		label(42,636,note,16,GOLD,505)

func home():
	box(0,0,1280,800,Color("090a1c20"))
	box(32,38,438,724,Color("080b24df"))
	draw_rect(Rect2(32,38,438,724),Color("86c4e278"),false,1)
	box(32,38,86,3,AQUA)
	label(64,89,"T    /    01        NAVAL COMMAND",16,AQUA)
	label(64,178,"TRIDENT",77,PINK)
	label(61,174,"TRIDENT",77,WHITE)
	for i in 5:
		box(66+i*13,196,332-i*13,3,PINK.lerp(AQUA,i*.25))
	label(65,274,"LIVING CARIBBEAN",25)
	label(66,305,"USS GRAVELY     /     DDG 107     +     MH-60R",15,MUTED)
	btn(65,338,371,"Resume watch     /     Enter" if started else "Operation Blue Current     /     Enter","continue" if started else "start",1,50)
	if started:
		btn(65,400,178,"Save   F5","save")
		btn(254,400,182,"Restore   F9","load")
		btn(65,446,371,"New patrol","restart")
	else:
		btn(65,400,371,"Restore saved patrol     /     F9","load")
		label(66,469,"TRAINING EXERCISES",14,PINK)
	btn(65,498,371,"Island Passage     /     F1","legacy")
	btn(65,544,371,"Southern Watch     /     F2","watch")
	if started:
		label(65,688,world.stamp()+("   PAUSED" if s.paused else "   LIVE   •   Space pauses"),17,AQUA)
		label(65,721,"Switching exercises discards unsaved orders.",15,MUTED)
	else:
		label(65,688,"01    /    ALPHA",15,PINK)
		label(65,721,"A six-hour watch in a simulated Caribbean sector.",15,MUTED)
	box(909,698,371,76,Color("070a20ce"))
	label(935,731,"SOUTH OF JAMAICA",19)
	label(935,758,"CARIBBEAN SEA     /     EXERCISE AREA",14,AQUA)

func brief():
	panel(64,70,725,662)
	label(102,118,"OPERATIONS ORDER    /    PATROL %05d"%menu_seed,16,AQUA)
	label(100,181,"Blue Current",50)
	label(102,218,"14:00 – 20:00    •    72 × 48 nautical miles    •    USS Gravely",18,MUTED)
	var lines = [
		["01    Investigate three registry alerts","Right-click a gold track to follow. Hail after positive ID.","Board stopped vessels inside 1.5 nm. Read the inspection."],
		["02    Decide on the evidence","Seize undeclared cargo without a permit. Release vessels","with valid papers. Two wrong rulings end your command."],
		["03    Respond to distress calls","Send the Seahawk or your ship. Assist within 1.7 nm before","the call expires. Recover your aircraft before standing down."]]
	for i in 3:
		var y = 277+i*104
		label(102,y,lines[i][0],19,GOLD)
		label(102,y+29,lines[i][1],17)
		label(102,y+52,lines[i][2],17)
	label(102,598,"Tab   Time scale     Space   Pause     F1   Orders     F5   Save",16,AQUA)
	btn(102,632,298,"Begin watch    /    Enter","go",1,52)
	btn(413,632,184,"Change seed","shuffle",0,52)
	btn(610,632,128,"Back","menu",0,52)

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
		var a = xy(s.air)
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
	var obj = hulls[s.selected]
	if obj.visible and ocean.cam.is_position_in_frustum(obj.global_position):
		var spot = ocean.cam.unproject_position(obj.global_position)
		if spot.x>70 and spot.x<799 and spot.y>155 and spot.y<640:
			var title = world.code(s.selected)+"  •  "+selected().name
			var left = clampf(spot.x-93,28,663)
			draw_line(spot-Vector2(0,12),spot-Vector2(0,36),GOLD,1.5)
			box(left,spot.y-61,200,25,Color("07122ee6"))
			label(left+8,spot.y-43,title,14,GOLD,186)
	elif not ocean.follow:
		box(26,100,376,37,Color("08112ade"))
		label(38,125,"Selected track outside visual contact",16,MUTED)

func hud():
	box(0,0,1280,85,Color("090e24f4"))
	label(22,35,"TRIDENT",23,PINK)
	label(22,62,"BLUE CURRENT",14,AQUA)
	label(202,36,world.stamp()+"  /  20:00",22)
	label(202,62,("SQUALL" if world.weather() else ("DUSK" if s.sunset else "FAIR"))+"   •   ID %.1f NM"%world.visual_range(),14,MUTED)
	btn(428,23,117,"V   "+("Deck" if chart else "Chart"),"chart",3)
	btn(556,23,112,"C   Helo","cam")
	btn(680,23,109,"J   Log","log")
	btn(800,23,114,"F1   Orders","help")
	btn(925,23,140,"Stand down","report")
	btn(1076,23,180,"Esc   Command","menu")
	panel(888,98,372,568)
	label(906,129,"INVESTIGATIONS",15,AQUA)
	label(1135,129,"%d / 3 closed"%closed(),15,MUTED)
	for n in 3:
		var lead = s.contacts[n]
		btn(905+n*114,144,106,world.code(n)+("  ✓" if lead.done else ("  ID" if lead.known else "  ?")),"pick"+str(n),3 if n==s.selected else 0)
	var active = []
	for id in s.calls:
		if world.event_active(s.contacts[id]): active.append(id)
	if active:
		for j in active.size():
			var i = active[j]
			btn(905+170*j,192,165,"SOS  "+world.code(i)+"   "+world.stamp(s.contacts[i].deadline),"pick"+str(i),2,32)
	else:
		label(906,214,"Rescues   %d / 2     •     Missed   %d"%[s.saved,s.missed],15,MUTED)
	box(905,235,337,1,EDGE)
	contact_panel()
	box(0,679,1280,121,Color("090e24f7"))
	label(21,706,"SHIP   %03d°    %.1f kn"%[world.bearing(Vector2.from_angle(s.course)),s.speed],16,AQUA)
	btn(21,719,40,"−","slower")
	label(74,743,"%02d kn"%s.set_speed,17)
	btn(141,719,40,"+","faster")
	btn(191,719,79,"X   Stop","stop")
	var mode = "Station"
	if s.follow>=0:
		mode = "Follow "+world.code(s.follow)
	elif s.path:
		mode = "Route  %d"%s.path.size()
	if s.avoiding: mode = "Avoiding reef"
	if s.guard>=0: mode = "Giving way"
	var eta = s.own.distance_to(world.target())*60.0/s.set_speed
	label(295,706,mode,16)
	label(295,743,"ETA  %d min"%ceili(eta) if s.follow>=0 or s.path else "Holding",16,MUTED)
	label(454,706,"FUEL   %d%%"%roundi(s.fuel),16)
	label(454,743,"Air   %d min"%int(s.air_left/60.0),15,MUTED)
	label(605,706,"CLOCK    /    "+("PAUSED" if s.paused else "RUNNING"),15,AQUA)
	btn(605,719,98,"Resume" if s.paused else "Pause","pause",2 if s.paused else 0)
	for j in 5:
		btn(710+j*62,719,56,str(Sim.RATES[j])+"×","rate"+str(j),1 if s.rate==j else 0)
	btn(1032,719,211,"On alert   /   "+s.assist,"assist_mode")
	label(1035,706,"F5  Save    •    F9  Load",15,MUTED)
	label(22,784,("Right-click   Course / follow      Shift   Append      1–3   Select lead      Tab   Time scale      Space   Pause" if chart else "Drag   Orbit      Wheel   Zoom      V   Chart      C   Flight camera      Tab   Clock      Space   Pause"),15,MUTED)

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
		label(906,326,"Visual ID at %.1f nm or send helicopter"%world.visual_range(),15,MUTED)
		label(906,350,"No confirmed registry",15,MUTED)
	var text = c.report
	if text=="":
		text = "Hail for manifest" if c.known else "Shadow to establish identity"
	if world.event_active(c): text = c.signal+"   /   Aid at 1.7 nm"
	if s.board>=0: text = "Boarding "+world.code(s.board)+" • %d s remaining"%(s.finish-s.elapsed)
	if c.kind==7: text = "Civil aviation • monitor only"
	if c.done and c.stage=="Missed": text = "Assistance window closed"
	label(906,386,text,16,GOLD,333)
	if s.follow==i and s.offset>1.5:
		btn(905,406,163,"U   "+["Nearest","Astern","Port","Starboard"][s.station],"station",3)
	else:
		btn(905,406,163,"F   Shadow","shadow")
	btn(1078,406,163,"Close to 0.9 nm","close")
	btn(905,452,163,"L   Send helo","air")
	btn(1078,452,163,"R   Recall","recall")
	if world.event_active(c):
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
	label(906,575,"SEAHAWK    /    "+("ON DECK" if s.sortie==-1 else ("RETURNING" if s.sortie==-2 else "TRACK "+world.code(s.sortie))),15,BLUE)
	if c.live:
		label(906,607,"TRACK   %03d°   /   %.1f kn"%[world.bearing(c.vel),0.0 if c.held else c.vel.length()],14,PINK)
	else:
		label(906,607,"LAST REPORT",13,PINK)
	label(906,638,s.log[0],14,WHITE,333)


func overlay():
	panel(96,62,900,672)
	if page=="stand":
		label(142,150,"Stand down?",42)
		label(142,216,"%d of 3 cases closed. %d people assisted."%[closed(),s.saved],22)
		label(142,268,"This ends the current watch. Unfinished objectives will cost points.",18,MUTED)
		btn(142,338,255,"End and score watch","confirm",2,46)
	elif page=="log":
		label(142,130,"Radio log",34)
		for i in mini(10,s.log.size()-log_offset):
			label(144,191+i*41,s.log[log_offset+i],18,AQUA if i==0 else WHITE)
		btn(144,642,144,"Newer","up")
		btn(302,642,144,"Older","down")
	else:
		label(142,132,"Standing orders",36)
		var rows = [
			"Select a gold lead with 1, 2 or 3. F follows it. X orders an emergency stop.",
			"Right-click open water to move. Shift adds legs. U cycles shadow position.",
			"Grey ? marks a last fix. Blue is identified. The green ring shows visual range.",
			"L sends the Seahawk to identify or help. R recalls it. Monitor flight time.",
			"H requests papers after ID. B closes to board. Press B again inside 1.5 nm.",
			"Seize unpermitted cargo only. Release a valid permit. Check the log with J.",
			"Click a pink SOS. Bring ship or aircraft inside 1.7 nm. Press A to assist.",
			"Close three cases, resolve two calls and recover your aircraft before 20:00.",
			"Two wrong rulings, three collisions or empty tanks end the watch.",
			"Space pauses. F5 saves one slot. F9 restores paused. Esc opens Command."]
		for i in rows.size():
			label(143,192+i*41,rows[i],17,WHITE if i%2==0 else MUTED)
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
