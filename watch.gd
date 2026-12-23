extends Node2D
const Fleet = preload("res://fleet.gd")
var f = Fleet.new()
var active = 0
var speed = 0
var credit = 0.0
const WHITE = Color("e4f1ef")
const DIM = Color("87a8b7")
const C = [Color("42fff0"), Color("b5a0ff")]
const RED = Color("ff876e")
const GOLD = Color("ff75c8")

var sea = preload("res://ocean.gd").new()
var cinema = false
var ships = []
var markers = []
var heading = [-PI/2,-PI/2]

func _ready():
	sea.z_index = -2
	add_child(sea)
	sea.model.hide()
	sea.visible = false
	sea.view.render_target_update_mode = SubViewport.UPDATE_DISABLED
	sea.distance = 400
	sea.yaw = -2.48
	sea.pitch = .59
	sea.sea.set_shader_parameter("underway",0.0)
	for i in 2:
		var unit = Node3D.new()
		sea.view.add_child(unit)
		ships.append(unit)
		var l = 122 if i==0 else 111
		sea.part(unit,Vector3(-6,1,0),Vector3(l,7,14),"71849a")
		for j in 10:
			sea.part(unit,Vector3(l*.5-5+j*1.6,1,0),Vector3(1.7,7,14-j*1.35),"71849a")
		sea.part(unit,Vector3(14,9,0),Vector3(26,10,13),"adbcc9")
		sea.part(unit,Vector3(24,14,0),Vector3(7,1.5,12),"182739")
		sea.part(unit,Vector3(-27,8,0),Vector3(21,8,13),"93a6bc")
		sea.part(unit,Vector3(-8,12,0),Vector3(10,17,8),"657387")
		sea.part(unit,Vector3(10,23,0),Vector3(2,20,2),"8894a3")
		sea.part(unit,Vector3(10,30,0),Vector3(2,3,10),"384759")
		sea.part(unit,Vector3(41,6,0),Vector3(6,4,5),"b3c5d4")
		if i==0:
			sea.part(unit,Vector3(48,7,0),Vector3(10,.6,.6),"667580")
		else:
			sea.part(unit,Vector3(-26,14,0),Vector3(5,4,7),"546075")
	for i in 18:
		markers.append(sea.part(sea.view,Vector3.ZERO,Vector3.ONE,"ff6952" if i<9 else "ffe891"))

func offset(p):
	var delta = (p-f.pos[active])*1.55
	return Vector3(delta.x,0,delta.y)

func sync_scene():
	for i in 2:
		if f.pos[i] != f.dest[i]:
			heading[i] = f.pos[i].direction_to(f.dest[i]).angle()
		ships[i].position = offset(f.pos[i])
		ships[i].rotation.y = -heading[i]
	for m in markers:
		m.hide()
	for i in f.tracks.size():
		var m = markers[i]
		m.show()
		m.position = offset(f.tracks[i].p)+Vector3.UP*32
		m.scale = Vector3(8,3,5)
	for i in f.shots.size():
		var s = f.shots[i]
		var m = markers[9+i]
		m.show()
		m.position = offset(s.p)+Vector3.UP*22
		m.scale = Vector3(4,2,2)
	sea.update_scene(f.tick*.05,0,false,false)

func _process(dt):
	credit += dt*speed*20
	while credit >= 1:
		f.step()
		credit -= 1
	if cinema:
		sync_scene()
	queue_redraw()

func _input(e):
	if e is InputEventKey and e.pressed and not e.echo:
		match e.keycode:
			KEY_F3: get_tree().change_scene_to_file("res://living/Blue.tscn")
			KEY_V:
				cinema = not cinema
				sea.visible = cinema
				sea.view.render_target_update_mode = SubViewport.UPDATE_ALWAYS if cinema else SubViewport.UPDATE_DISABLED
			KEY_SPACE: speed = 1 if speed == 0 else 0
			KEY_1: active = 0
			KEY_2: active = 1
			KEY_F: f.enabled[active] = not f.enabled[active]
			KEY_H:
				f = Fleet.new(77)
				f.ammo = [7,7]
				speed = 0
				credit = 0
			KEY_R:
				f = Fleet.new()
				speed = 0
				credit = 0
			KEY_TAB: speed = 2 if speed == 1 else 1
	if cinema and e is InputEventMouseMotion and e.button_mask & MOUSE_BUTTON_MASK_LEFT:
		sea.yaw -= e.relative.x*.008
		sea.pitch = clampf(sea.pitch+e.relative.y*.004,.09,1.3)
	if e is InputEventMouseButton and e.pressed:
		if cinema and e.button_index in [4,5]:
			sea.distance = clampf(sea.distance+(20 if e.button_index==5 else -20),120,800)
			return
		if cinema and e.position.x<935 and e.position.y>78:
			return
		var p = e.position
		if p.y < 78 and p.x > 945:
			speed = [0,1,2][clampi(int((p.x-945)/110),0,2)]
		elif p.x > 935 and p.y > 155 and p.y < 465:
			active = int((p.y-155)/155)
			if p.x > 1160:
				f.enabled[active] = not f.enabled[active]
		elif p.x < 935 and p.y > 80 and p.y < 732:
			if e.button_index == MOUSE_BUTTON_RIGHT:
				f.dest[active] = p.clamp(Vector2(100,155),Vector2(820,665))
			elif e.button_index == MOUSE_BUTTON_LEFT:
				active = 0 if p.distance_to(f.pos[0]) < p.distance_to(f.pos[1]) else 1

func label(x,y,s,size=16,col=WHITE):
	draw_string(ThemeDB.fallback_font,Vector2(x,y),s,HORIZONTAL_ALIGNMENT_LEFT,-1,size,col)

func box(x,y,w,h,col):
	draw_rect(Rect2(x,y,w,h),col)

func _draw():
	if cinema:
		box(0,0,1280,80,Color("090922df"))
		box(935,80,345,720,Color("090922da"))
		box(0,732,935,68,Color("090922df"))
		label(30,121,"FOLLOW   /   HMS "+Fleet.SHIPS[active]+"      •      Drag to orbit    /    Scroll to zoom",17)
	else:
		box(0,0,1280,800,Color("090922"))
		box(0,80,935,652,Color("101332"))
		for i in 19:
			box(20+i*50,80,1,652,Color("20254a"))
		for i in 13:
			box(0,105+i*50,935,1,Color("20254a"))
	label(30,49,"TRIDENT",27,C[0])
	label(195,47,"SOUTHERN WATCH    /    SOUTH ATLANTIC    •    1982",16)
	label(745,47,"T+ %03ds    RAID  %d/3" % [int(f.tick/20.0),f.wave],16,GOLD)
	for i in 3:
		box(948+110*i,18,100,44,C[0] if speed==i else Color("162e3d"))
		label(968+110*i,46,["PAUSE","   1×","   2×"][i],16,Color("071925") if speed==i else WHITE)
	if not cinema: label(26,114,("LIMITED STORES" if f.rng.seed == 77 else "EXERCISE  01") + "     /     Protect both ships",16,DIM)
	label(966,126,"TASK GROUP",21)
	for i in 2:
		var p = f.pos[i]
		var c = C[i]
		if not cinema:
			if f.enabled[i] and f.ammo[i]:
				draw_circle(p,Fleet.RANGE[i],Color(c,0.045))
				draw_arc(p,Fleet.RANGE[i],0,TAU,160,Color(c,0.55),1.4,true)
			if p != f.dest[i]:
				draw_dashed_line(p,f.dest[i],c,2)
				draw_circle(f.dest[i],5,c)
			draw_colored_polygon(PackedVector2Array([p+Vector2(0,-15),p+Vector2(7,-3),p+Vector2(6,12),p+Vector2(-6,12),p+Vector2(-7,-3)]),c)
			if i==active:
				draw_arc(p,21,0,TAU,48,WHITE,1.5,true)
			label(p.x+25,p.y+5,Fleet.SHIPS[i],16,c)
		var y = 155+i*155
		box(952,y,310,141,Color("162f40") if i==active else Color("102330"))
		box(952,y,3,141,c)
		label(970,y+32,"%d   HMS %s"%[i+1,Fleet.SHIPS[i]],19,c)
		label(1174,y+32,"AUTO" if f.enabled[i] else "HOLD",15,C[0] if f.enabled[i] else GOLD)
		label(970,y+62,["Type 42    /    Area defence","Type 22    /    Local defence"][i],15,DIM)
		label(970,y+92,"%s    × %d     •     %d stopped"%[Fleet.SYSTEMS[i],f.ammo[i],f.kills[i]])
		for h in 3:
			box(970+h*92,y+112,86,6,c if f.hp[i]>h else RED)
	for t in ([] if cinema else f.tracks):
		var p = t.p
		draw_line(p,p+p.direction_to(f.pos[t.target])*20,RED,2)
		draw_arc(p,8,0,TAU,4,RED,2,true)
	for s in ([] if cinema else f.shots):
		draw_line(f.pos[s.ship],s.p,Color(GOLD,0.45),2)
		draw_circle(s.p,4,GOLD)
	label(967,506,"WATCH LOG",17,DIM)
	for i in mini(6,f.logbook.size()):
		label(967,542+i*30,f.logbook[i],15,GOLD if i==0 else WHITE)
	label(26,774,"V   Chart / 3D      1 / 2   Ship      Right-click   Chart move      F   Auto      Space   Pause      Tab   Speed      R   Reset      H   Limited      F3   Main",16)
	if f.result != "" or speed==0:
		box(225,610,485,86,Color("07131f"))
		label(250,645,f.result if f.result!="" else "Paused   /   Space to begin or resume",21,C[0])
		label(250,676,("%d of 15 stopped   •   R to retry"% (f.kills[0]+f.kills[1])) if f.result!="" else "Position escorts and set fire permissions.",16)


func _unhandled_key_input(e):
	if e.is_action_pressed("ui_cancel"):
		get_tree().change_scene_to_file("res://Patrol.tscn")





