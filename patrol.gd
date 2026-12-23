extends Node2D
const M = Color("72ead2")
const W = Color("e3f2f7")
const D = Color("91acbd")
const Y = Color("ffcc77")
var ship = Vector2(330,445)
var air = ship
var contacts = [Vector2(477,270),Vector2(680,390),Vector2(555,578)]
var names = ["Fishing vessel","Registry mismatch","Coastal freighter"]
var known = [false,false,false]
var sel = 0
var task = -1
var phase = 0
var time = 0.0
var paused = false
var model
var status = "Select a track and press L to inspect."
var actions = ["L   Launch / inspect","H   Hail vessel","I   Intercept","B   Board with USCG","R   Recover helicopter","N   New patrol"]

func _ready():
	var view = SubViewport.new()
	view.size = Vector2i(420,240)
	view.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	view.transparent_bg = true
	view.msaa_3d = Viewport.MSAA_4X
	add_child(view)
	var doc = GLTFDocument.new()
	var data = GLTFState.new()
	if doc.append_from_file("res://gravely.glb",data) == OK:
		model = doc.generate_scene(data)
		view.add_child(model)
	var cam = Camera3D.new()
	view.add_child(cam)
	cam.position = Vector3(-80,68,145)
	cam.look_at(Vector3(0,9,0))
	cam.fov = 34
	var sun = DirectionalLight3D.new()
	view.add_child(sun)
	sun.rotation_degrees = Vector3(-48,-35,0)
	sun.light_energy = 0.65
	var env = Environment.new()
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("a3bdd4")
	env.ambient_light_energy = 0.32
	cam.environment = env
	var panel = TextureRect.new()
	panel.texture = view.get_texture()
	panel.position = Vector2(852,98)
	add_child(panel)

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
		task = sel
		status = "Seahawk en route to T0%d."%(sel+1)
	elif phase == 1 and k == KEY_H:
		phase = 2
		status = "Vessel stopped. Close for inspection."
	elif phase == 2 and k == KEY_I:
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
		order(e.keycode)
	if e is InputEventMouseButton and e.pressed and e.button_index == 1:
		for i in 3:
			if e.position.distance_to(contacts[i])<45:
				order(KEY_1+i)
		if Rect2(892,612,346,58).has_point(e.position):
			order([KEY_L,KEY_H,KEY_I,KEY_B,KEY_R,KEY_N][phase])

var inspection = 0.0
func advance(dt):
	if paused or phase == 5:
		return
	time += dt
	if task in [0,1,2]:
		air = air.move_toward(contacts[task],dt*92)
		if air == contacts[task]:
			known[task] = true
			task = -1
			if sel == 1:
				phase = 1
				status = "Registry mismatch. Hail T02."
			else:
				status = "Traffic cleared. Inspect another track."
	elif task == 3:
		var goal = contacts[1]+Vector2(-45,42)
		ship = ship.move_toward(goal,dt*36)
		if ship == goal:
			task = -1
			phase = 3
			status = "On station. Boarding team ready."
	elif task == 4:
		inspection += dt
		if inspection >= 4:
			phase = 4
			task = -1
			status = "Unlisted cargo secured. Recall aircraft."
	elif task == 5:
		air = air.move_toward(ship,dt*92)
		if air == ship:
			task = -1
			phase = 5
			status = "Aircraft aboard. Patrol complete."

func _process(dt):
	advance(dt)
	if model:
		model.rotation.y = sin(time*.24)*.55
	queue_redraw()

func txt(x,y,s,size=17,c=W):
	draw_string(ThemeDB.fallback_font,Vector2(x,y),s,HORIZONTAL_ALIGNMENT_LEFT,-1,size,c)

func land(points):
	draw_colored_polygon(PackedVector2Array(points),Color("28504e"))

func _draw():
	draw_rect(Rect2(0,0,1280,800),Color("081623"))
	draw_rect(Rect2(0,90,850,630),Color("0d2b3d"))
	for i in 17:
		draw_line(Vector2(i*50,90),Vector2(i*50,720),Color("163849"))
	for i in 13:
		draw_line(Vector2(0,100+i*50),Vector2(850,100+i*50),Color("163849"))
	land([Vector2(0,90),Vector2(710,90),Vector2(573,159),Vector2(413,142),Vector2(285,174),Vector2(212,131),Vector2(0,107)])
	land([Vector2(0,455),Vector2(84,441),Vector2(182,460),Vector2(241,497),Vector2(140,491),Vector2(89,511),Vector2(0,489)])
	land([Vector2(850,185),Vector2(739,223),Vector2(803,254),Vector2(836,310),Vector2(716,295),Vector2(709,326),Vector2(850,353)])
	txt(356,126,"CUBA")
	txt(51,478,"JAMAICA")
	txt(784,321,"HAITI")
	txt(24,52,"TRIDENT    /    ISLAND PASSAGE",25,M)
	txt(560,50,"CARIBBEAN    •    2025",17)
	txt(890,50,"01    /    MARITIME INTERDICTION",18,Y)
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
	draw_colored_polygon(PackedVector2Array([ship+Vector2(-12,9),ship+Vector2(15,-12),ship+Vector2(3,11)]),M)
	txt(ship.x-67,ship.y+36,"DDG 107",16,M)
	if air != ship:
		draw_line(air-Vector2(9,0),air+Vector2(9,0),W,3)
		draw_line(air-Vector2(0,9),air+Vector2(0,9),W,3)
		txt(air.x+13,air.y+18,"MH-60R",14)
	txt(891,357,"USS Gravely",28)
	txt(891,388,"DDG 107    /    Arleigh Burke • Flight IIA",16,D)
	txt(891,424,"MH-60R    /    "+("On deck" if ship==air else "Airborne"),17,M)
	txt(891,478,"PATROL   %02d:%02d"%[int(time/60),int(time)%60],16,Y)
	txt(891,517,"Locate the unregistered cargo vessel.",17)
	txt(891,554,status,16,M)
	draw_rect(Rect2(892,612,346,58),M if task==-1 else D)
	txt(916,648,"Space to resume" if paused else ("In progress…" if task!=-1 else actions[phase]),19,Color("071723"))
	txt(28,767,"1 / 2 / 3   Select track       Click action or use its key       Space   Pause       N   Restart       F2   Southern Watch       Esc   Return",16)


