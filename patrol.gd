extends Node2D
const M = Color("42fff0")
const W = Color("e3f2f7")
const D = Color("c1c9ed")
const Y = Color("ff66be")
var ship = Vector2(330,445)
var air = ship
var contacts = [Vector2(477,270),Vector2(680,390),Vector2(555,578)]
var names = ["Fishing vessel","Cargo boat • ID conflict","Coastal freighter"]
var known = [false,false,false]
var sel = 0
var task = -1
var phase = 0
var time = 0.0
var paused = false
var model
var status = "Right-click a track or launch aircraft."
var actions = ["L   Launch / inspect","H   Hail vessel","I   Intercept","B   Board with USCG","R   Recover helicopter","N   New patrol"]

var ocean = preload("res://ocean.gd").new()
var menu = true
var chart = false
var started = false
var clock = 0.0
var drag = false
var audio = preload("res://living/console_audio.gd").new()
func _ready():
	add_child(audio)
	ocean.z_index = -2
	add_child(ocean)
	model = ocean.model
	for i in 3:
		var boat = Node3D.new()
		ocean.view.add_child(boat)
		targets.append(boat)
		ocean.part(boat,Vector3(0,1,0),Vector3(27,4,8),"bf5945")
		ocean.part(boat,Vector3(-6,5,0),Vector3(8,5,7),"edf0eb")
		ocean.part(boat,Vector3(-6,8,0),Vector3(7,1,6),"233143")
		ocean.part(boat,Vector3(6,4,0),Vector3(10,3,6),"6d8594")
func order(k):
	if k == KEY_SPACE:
		paused = not paused
	if k == KEY_N:
		get_tree().reload_current_scene()
		return
	if k == KEY_F2:
		get_tree().change_scene_to_file("res://Watch.tscn")
		return
	if paused or task != -1:
		return
	if phase == 0 and k in [KEY_1,KEY_2,KEY_3]:
		sel = k-KEY_1
	if phase == 0 and k == KEY_L:
		if not airborne: audio.event("spinup",-22.)
		airborne = true
		task = sel
		status = "Seahawk en route to T0%d."%(sel+1)
	elif phase == 1 and k == KEY_H:
		if ship.distance_to(contacts[1])<=ID_RANGE:
			route.clear()
			phase = 3
			status = "Vessel stopped. Boarding authorized."
		else:
			phase = 2
			status = "Vessel stopped. Close for inspection."
	elif phase == 2 and k == KEY_I:
		if not clear_leg(ship,contacts[1]+Vector2(-45,42)):
			notice = "Plot a clear approach first"
			return
		route.clear()
		notice = ""
		task = 3
		status = "Gravely underway."
	elif phase == 3 and k == KEY_B:
		task = 4
		status = "Coast Guard inspection underway."
	elif phase == 4 and k == KEY_R:
		task = 5
		status = "Seahawk returning to deck."

func _input(e):
	if e is InputEventKey and e.pressed and not e.echo:
		if e.keycode == KEY_F8:
			audio.toggle()
			return
		if e.keycode == KEY_F3:
			get_tree().change_scene_to_file("res://living/Blue.tscn")
			return
		if e.keycode in [KEY_ESCAPE,KEY_M]:
			menu = not menu
			started = true
		elif e.keycode == KEY_C:
			ocean.follow = not ocean.follow
			chart = false
			menu = false
			started = true
		elif e.keycode in [KEY_ENTER,KEY_V]:
			if menu:
				chart = e.keycode == KEY_ENTER
			else:
				chart = not chart
			started = true
			menu = false
		elif not menu or e.keycode in [KEY_SPACE,KEY_F2,KEY_N]:
			match e.keycode:
				KEY_X:
					route.clear()
					notice = ""
				KEY_UP: throttle = mini(3,throttle+1)
				KEY_DOWN: throttle = maxi(1,throttle-1)
				_: order(e.keycode)
	if e is InputEventMouseMotion and drag and not menu and not chart:
		ocean.yaw -= e.relative.x*.008
		ocean.pitch = clampf(ocean.pitch+e.relative.y*.004,.08,.89)
	if e is InputEventMouseButton:
		var p = e.position
		if e.button_index == 1:
			drag = e.pressed
		if not e.pressed:
			return
		if e.button_index in [4,5] and not menu and not chart:
			ocean.distance = clampf(ocean.distance+(10 if e.button_index==5 else -10),85,310)
		if e.button_index == 2 and chart and not menu and Rect2(10,100,830,610).has_point(p):
			navigate(p,e.shift_pressed)
		if e.button_index != 1:
			return
		if menu:
			if p.x>55 and p.x<418 and p.y>=341 and p.y<581:
				var i = int((p.y-341)/60)
				if i<2:
					chart = i==0
					menu = false
					started = true
				else:
					order(KEY_F2 if i==2 else KEY_N)
		elif p.y<80 and p.x>1070:
			menu = true
		elif p.y<80 and p.x>850:
			chart = not chart
		elif Rect2(892,612,346,58).has_point(p):
			order(KEY_SPACE if paused else [KEY_L,KEY_H,KEY_I,KEY_B,KEY_R,KEY_N][phase])
		elif chart:
			for i in 3:
				if p.distance_to(contacts[i])<45:
					order(KEY_1+i)
var route = []
var heading = -0.68
var throttle = 2
var notice = ""
func clear_leg(a,b):
	for poly in COAST:
		if Geometry2D.is_point_in_polygon(b,poly):
			return false
		for i in poly.size():
			if Geometry2D.segment_intersects_segment(a,b,poly[i],poly[i-1]) != null:
				return false
	return true

func navigate(p,append):
	if phase >= 3 or task==3:
		notice = "Station locked for boarding"
		return
	var origin = route.back() if append and route else ship
	if not clear_leg(origin,p):
		notice = "Land ahead  /  choose another leg"
		return
	notice = ""
	if not append:
		route.clear()
	for i in 3:
		if p.distance_to(contacts[i])<22:
			if phase==0 and task==-1:
				sel = i
			if not append:
				ocean.yaw = -1.32
				ocean.pitch = .34
				ocean.distance = 265
				ocean.follow = false
			p = contacts[i].move_toward(origin,45)
			if not clear_leg(origin,p):
				return
			break
	route.append(p)

const ID_RANGE = 75.0
var airborne = false
var targets = []
func identify(i):
	if known[i]:
		return
	known[i] = true
	if i == 1:
		sel = i
		phase = 1
		if task in [0,1,2]:
			task = -1
		route.clear()
		status = "T02 identified. Hail to investigate."
	elif phase == 0:
		status = "T0%d civilian cleared. Continue patrol."%(i+1)

var inspection = 0.0
func advance(dt):
	if paused or phase == 5:
		return
	time += dt
	if route and task != 3:
		var deck = not airborne
		heading = ship.direction_to(route[0]).angle()
		ship = ship.move_toward(route[0],dt*throttle*12)
		if deck:
			air = ship
		if ship == route[0]:
			route.pop_front()
	for i in 3:
		if ship.distance_to(contacts[i]) <= ID_RANGE and clear_leg(ship,contacts[i]):
			identify(i)
	if task in [0,1,2]:
		air = air.move_toward(contacts[task],dt*92)
		if air == contacts[task]:
			var index = task
			task = -1
			identify(index)
	elif task == 3:
		var goal = contacts[1]+Vector2(-45,42)
		heading = ship.direction_to(goal).angle()
		ship = ship.move_toward(goal,dt*36)
		if not airborne:
			air = ship
		if ship == goal:
			task = -1
			phase = 3
			status = "On station. Boarding team ready."
	elif task == 4:
		inspection += dt
		if inspection >= 4:
			phase = 4 if airborne else 5
			task = -1
			status = "Cargo seized. Recall aircraft." if airborne else "Cargo seized. Patrol complete."
	elif task == 5:
		air = air.move_toward(ship,dt*92)
		if air == ship:
			task = -1
			phase = 5
			audio.event("spindown",-20.)
			airborne = false
			status = "Cargo seized. Aircraft recovered."

func _process(dt):
	if started:
		advance(dt)
	if not paused:
		clock += dt
	for i in 3:
		var rel = (contacts[i]-ship).rotated(-heading)*2.4
		targets[i].position = Vector3(rel.x,0,rel.y)
		targets[i].visible = not menu and rel.length()<750
	ocean.course = 0.0
	ocean.sea.set_shader_parameter("underway",1.0 if not started or route or task==3 else 0.0)
	audio.soundscape(dt,15. if not started or route or task==3 else 0.,.65,0.,chart,false,false,paused,menu)
	ocean.update_scene(clock,0 if paused else dt,airborne,menu)
	queue_redraw()
func txt(x,y,s,size=17,c=W):
	draw_string(ThemeDB.fallback_font,Vector2(x,y),s,HORIZONTAL_ALIGNMENT_LEFT,-1,size,c)

func land(points):
	draw_colored_polygon(PackedVector2Array(points),Color("29526a"))

const COAST = [
[Vector2(0,90),Vector2(710,90),Vector2(573,159),Vector2(413,142),Vector2(285,174),Vector2(212,131),Vector2(0,107)],
[Vector2(0,455),Vector2(84,441),Vector2(182,460),Vector2(241,497),Vector2(140,491),Vector2(89,511),Vector2(0,489)],
[Vector2(850,185),Vector2(739,223),Vector2(803,254),Vector2(836,310),Vector2(716,295),Vector2(709,326),Vector2(850,353)]
]
func draw_chart():
	pass
	draw_rect(Rect2(0,90,850,630),Color("071331e8"))
	for i in 17:
		draw_line(Vector2(i*50,90),Vector2(i*50,720),Color("203156"))
	for i in 13:
		draw_line(Vector2(0,100+i*50),Vector2(850,100+i*50),Color("203156"))
	for poly in COAST:
		land(poly)
	txt(356,126,"CUBA")
	txt(51,478,"JAMAICA")
	txt(784,321,"HAITI")



	txt(26,690,"CARIBBEAN SEA     /     Schematic chart",15,D)
	for i in 3:
		var p = contacts[i]
		var c = Y if i == sel else D
		draw_arc(p,11,0,TAU,4,c,2,true)
		if i == sel:
			draw_arc(p,23,0,TAU,64,c,1,true)
		txt(p.x-60,p.y-34,"T0%d   "%(i+1)+(names[i] if known[i] else "Unknown"),16,c)
	if task >= 0 and task < 3:
		draw_dashed_line(air,contacts[sel],Y)
	if task == 3:
		draw_dashed_line(ship,contacts[1],M)
	if task == 4:
		draw_circle(ship.lerp(contacts[1],inspection/4),5,W)
	draw_arc(ship,ID_RANGE,0,TAU,96,Color(M,.65),1.5,true)
	var prev = ship
	for i in route.size():
		draw_dashed_line(prev,route[i],M,2)
		draw_circle(route[i],6,M,false,2)
		txt(route[i].x+9,route[i].y-6,str(i+1),14,M)
		prev = route[i]
	var nose = Vector2.from_angle(heading)*15
	draw_colored_polygon(PackedVector2Array([ship+nose,ship-nose*.7+nose.orthogonal()*.5,ship-nose*.7-nose.orthogonal()*.5]),M)
	txt(ship.x-67,ship.y+36,"DDG 107",16,M)
	if air != ship:
		draw_line(air-Vector2(9,0),air+Vector2(9,0),W,3)
		draw_line(air-Vector2(0,9),air+Vector2(0,9),W,3)
		txt(air.x+13,air.y+18,"MH-60R",14)
	
func glass(rect):
	draw_rect(rect,Color("090823cc"))
	draw_rect(rect,Color("6cddff77"),false,1.5)
	draw_rect(Rect2(rect.position,Vector2(70,3)),M)

func _draw():
	var state = "PAUSED" if paused else "LIVE"
	if menu:
		glass(Rect2(32,75,412,644))
		txt(62,127,"T  /  03      NAVAL COMMAND",16,M)
		txt(61,218,"TRIDENT",73,Y)
		txt(58,214,"TRIDENT",73,W)
		for i in 5:
			draw_rect(Rect2(64+i*12,236,277-i*12,3),Y.lerp(M,i*.25))
		txt(64,302,"CARIBBEAN   //   ISLAND PASSAGE",17,W)
		var items = ["Tactical chart","Deck camera","Southern Watch","Restart patrol"]
		for i in 4:
			var r = Rect2(55,341+i*60,363,54)
			var hot = r.has_point(get_global_mouse_position())
			draw_rect(r,Color("1f829ca6") if hot else Color("34245888"))
			txt(70,376+i*60,["ENTER","V","F2","N"][i],15,M)
			txt(153,376+i*60,items[i],20)
		txt(63,631,state+"   /   "+("USS GRAVELY" if not started else "PATROL    %03d s"%int(time)),17,Y)
		txt(63,669,status,15,D)
		txt(63,701,"F3    Living Caribbean",15,M)
		draw_rect(Rect2(863,713,417,87),Color("08072199"))
		txt(883,749,"DDG 107    /    USS GRAVELY",21,W)
		txt(883,775,"FLIGHT IIA     +     MH-60R",14,M)
		return
	glass(Rect2(16,15,1248,60))
	txt(39,53,"TRIDENT    /    ISLAND PASSAGE",22,M)
	txt(490,52,state+"     •     2025    /    CARIBBEAN",16,Y)
	txt(885,52,"V    "+("DECK VIEW" if chart else "CHART"),16)
	txt(1100,52,"ESC   MENU",16)
	if chart:
		draw_chart()
	glass(Rect2(867,319,396,386))
	txt(891,357,"USS Gravely",28)
	txt(891,388,"DDG 107    /    Arleigh Burke • Flight IIA",16,D)
	txt(891,454,"TRACK  0%d    /    "%(sel+1)+(names[sel] if known[sel] else "Unknown"),15,Y)
	txt(891,424,"MH-60R    /    "+("On deck" if ship==air else "Airborne"),17,M)
	txt(891,478,"PATROL   %02d:%02d"%[int(time/60),int(time)%60],16,Y)
	txt(891,517,"Resolve the registry mismatch.",17)
	txt(891,554,status,16,M)
	txt(891,589,"Range %.1f nm    /    ID inside 7.5 nm"%(ship.distance_to(contacts[sel])/10.0),16,D)
	draw_rect(Rect2(892,612,346,58),M if task==-1 else D)
	txt(916,648,"Space to resume" if paused else ("In progress…" if task!=-1 else actions[phase]),19,Color("071723"))
	draw_rect(Rect2(0,732,1280,68),Color("08071bc9"))
	txt(28,757,"Right-click   Course     Shift + right-click   Append     X   Stop     Up / Down   Speed     1–3   Track     C   Helo   Space   Pause   F3   Main",16)
	txt(28,784,notice if notice else "HDG %03d°     /     %s     /     %d waypoints"%[posmod(roundi(rad_to_deg(heading))+90,360),"Intercept" if task==3 else (["Slow","Cruise","Full"][throttle-1] if route else "Stopped"),route.size()],15,M)
