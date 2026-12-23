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

func _process(dt):
	credit += dt*speed*20
	while credit >= 1:
		f.step()
		credit -= 1
	queue_redraw()

func _input(e):
	if e is InputEventKey and e.pressed and not e.echo:
		match e.keycode:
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
	if e is InputEventMouseButton and e.pressed:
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
	label(26,114,("LIMITED STORES" if f.rng.seed == 77 else "EXERCISE  01") + "     /     Protect both ships",16,DIM)
	label(966,126,"TASK GROUP",21)
	for i in 2:
		var p = f.pos[i]
		var c = C[i]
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
	for t in f.tracks:
		var p = t.p
		draw_line(p,p+p.direction_to(f.pos[t.target])*20,RED,2)
		draw_arc(p,8,0,TAU,4,RED,2,true)
	for s in f.shots:
		draw_line(f.pos[s.ship],s.p,Color(GOLD,0.45),2)
		draw_circle(s.p,4,GOLD)
	label(967,506,"WATCH LOG",17,DIM)
	for i in mini(6,f.logbook.size()):
		label(967,542+i*30,f.logbook[i],15,GOLD if i==0 else WHITE)
	label(26,774,"1 / 2   Select ship        Right-click   Move        F   Auto / hold        Space   Play / pause        Tab   Speed        R   Reset    H   Limited    Esc   Menu",17)
	if f.result != "" or speed==0:
		box(225,610,485,86,Color("07131f"))
		label(250,645,f.result if f.result!="" else "Paused   /   Space to begin or resume",21,C[0])
		label(250,676,("%d of 15 stopped   •   R to retry"% (f.kills[0]+f.kills[1])) if f.result!="" else "Position escorts and set fire permissions.",16)


func _unhandled_key_input(e):
	if e.is_action_pressed("ui_cancel"):
		get_tree().change_scene_to_file("res://Patrol.tscn")

