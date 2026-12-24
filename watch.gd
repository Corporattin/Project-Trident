extends Node2D
const Traffic = preload("res://living/traffic_models.gd")
const Fleet = preload("res://fleet.gd")
@export var coastal = false
var mercy
var shore
var follow_mercy = false
var live = Fleet.new()
var review = -1
var fitting = false
var restore_view = false
var f:
	get: return live.history[review] if review>=0 else live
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
var smoke = []
var flashes = []
var kit_parts = []

var audio = preload("res://living/console_audio.gd").new()

func _ready():
	add_child(audio)
	sea.z_index = -2
	add_child(sea)
	sea.model.hide()
	if coastal:
		live = Fleet.new(1982,true)
		build_harbor()
	live.missile_launched.connect(sound_launch)
	live.impact.connect(sound_impact)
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
		Traffic.plating(unit,l,15,-2,.6,"343441")
		Traffic.plating(unit,l,15,.6,4.5,"63778a")
		Traffic.plating(unit,l,15,4.5,4.75,"354859")
		for side in [-1,1]:
			sea.part(unit,Vector3(-7,5.55,side*7.36),Vector3(l*.65,.09,.09),"b4c4c9")
			for j in 16:
				sea.part(unit,Vector3(l*(j*.043-.38),5.14,side*7.36),Vector3(.1,.82,.1),"b4c4c9")
				sea.part(unit,Vector3(j*4.6-40,3.54,side*7.5),Vector3(.68,.56,.1),"162732")
			sea.part(unit,Vector3(13,13,side*6.7),Vector3(24,.6,1.1),"687c89")
			sea.part(unit,Vector3(-9,11,side*5.5),Vector3(10,2,2.4),"384858")
			sea.part(unit,Vector3(-9,12,side*5.5),Vector3(6,1.3,2.1),"b8bdaf")
		sea.part(unit,Vector3(-8,20,0),Vector3(10.2,2.5,8.2),"273543")
		sea.part(unit,Vector3(24,15.2,0),Vector3(9,.75,13),"8197a6")
		for k in 6:
			sea.part(unit,Vector3(27.6,14,k*2-5),Vector3(.26,1.6,.18),"91a7ad")
		for h in [20,25,28]:
			sea.part(unit,Vector3(10,h,0),Vector3(.75,.5,36-h),"415563")
		sea.part(unit,Vector3(10,34,0),Vector3(.26,6,.26),"667980")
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
		# Detachable fittings at the aft station
		var gear = []
		for k in 3:
			var fitting_mesh = Node3D.new()
			unit.add_child(fitting_mesh)
			fitting_mesh.position = Vector3(-44,5,0)
			gear.append(fitting_mesh)
		for z in [-2,2]:
			sea.part(gear[0],Vector3(0,1,z),Vector3(8,3,3),"445970")
			sea.part(gear[2],Vector3(0,1,z),Vector3(2,4,1.4),"a8ac9e").rotation.x = z*.27
		sea.part(gear[1],Vector3(0,2,0),Vector3(3.5,5,3.5),"d3e3ec")
		sea.part(gear[1],Vector3(-3,3,0),Vector3(5,.63,.65),"2a3a4b")
		kit_parts.append(gear)
		var cloud = []
		for q in 9: cloud.append(ball("364053",false))
		smoke.append(cloud)
	for i in 18:
		var m = Node3D.new()
		sea.view.add_child(m)
		markers.append(m)
		var color = "ff6049" if i<9 else "ffd990"
		var main = sea.part(m,Vector3.ZERO,Vector3(7,1.4,1.4),color)
		main.material_override.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		sea.part(m,Vector3(-2,0,0),Vector3(1,1,4),color)
		for j in 4:
			var trail = sea.part(m,Vector3(-6-j*6,0,0),Vector3(6.2,.95,.95),color)
			trail.material_override.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
			trail.material_override.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
			trail.material_override.albedo_color = Color(Color(color),.84-j*.19)
	for i in 12: flashes.append(ball("ffcd62",true))

func ball(color,unlit):
	var sphere = MeshInstance3D.new()
	sphere.mesh = SphereMesh.new()
	sphere.mesh.radial_segments = 10
	sphere.mesh.rings = 5
	var mat = StandardMaterial3D.new()
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mat.albedo_color = Color(color)
	if unlit: mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	sphere.material_override = mat
	sea.view.add_child(sphere)
	return sphere

func sound_launch(site):
	if review>=0: return
	var position_3d = offset(Fleet.BATTERY if site==2 else live.pos[site])
	audio.launch(site,sea.cam.to_local(position_3d) if cinema else position_3d)

func sound_impact(hit,point):
	if review>=0: return
	var local = sea.cam.to_local(offset(point)) if cinema else offset(point)
	audio.impact(hit,local)

func offset(p):
	var delta = (p-f.pos[2 if follow_mercy else active])*1.55
	return Vector3(delta.x,0,delta.y)

func build_harbor():
	mercy = Node3D.new()
	sea.view.add_child(mercy)
	Traffic.build(sea,mercy,4)
	mercy.rotation.y = PI/2
	shore = Node3D.new()
	sea.view.add_child(shore)
	sea.part(shore,Vector3(0,0,-125),Vector3(2000,9,300),"857664")
	sea.part(shore,Vector3(0,3,-145),Vector3(2000,9,300),"465948")
	sea.part(shore,Vector3(43,0,72),Vector3(18,8,128),"635e5c")
	for k in 32:
		var ridge = ball("405664",false)
		ridge.reparent(shore)
		ridge.position = Vector3(k*65-995,0,-245-54*sin(k))
		ridge.scale = Vector3(280,110+85*sin(k*.72),230)
	for site in [Fleet.BATTERY,Fleet.SITES[0],Fleet.SITES[1]]:
		var diff = (site-Fleet.BATTERY)*1.55
		var base = Vector3(diff.x,8,-15)
		sea.part(shore,base,Vector3(46,12,21),"adb2af")
		sea.part(shore,base+Vector3.UP*14,Vector3(2,28,2),"344052")
		sea.part(shore,base+Vector3.UP*28,Vector3(16,6,3),"70859b")
		for j in 4:
			sea.part(shore,base+Vector3(32+5*j,5,0),Vector3(3,14,3),"4b5961").rotation.x = .7

func sync_scene():
	if coastal:
		mercy.position = offset(f.pos[2])
		mercy.rotation.x = (3-f.hp[2])*.07
		shore.position = offset(Fleet.BATTERY)
	for i in 2:
		for k in 3: kit_parts[i][k].visible = (f.modules[i]==k+1)
		ships[i].position = offset(f.pos[i])
		ships[i].rotation.y = -f.heading[i]
		ships[i].rotation.x = (3-f.hp[i])*.055+sin(f.tick*.035)*.025
		for j in 9:
			var puff = smoke[i][j]
			puff.visible = f.hp[i]<3
			var age = fposmod(f.tick*.015+j/9.0,1)
			puff.position = ships[i].position+Vector3(-18-age*46,12+age*72,5*sin(j+age*6))
			puff.scale = Vector3.ONE*(8+age*22)
			puff.material_override.albedo_color = Color(.1,.12,.19,(1-age)*(3-f.hp[i])*.36)
	for ball_id in flashes.size():
		var flash = flashes[ball_id]
		flash.visible = ball_id<f.pulses.size()
		if not flash.visible: continue
		var fx = f.pulses[ball_id]
		var age = (f.tick-fx.t)/12.0
		flash.position = offset(fx.b)+Vector3.UP*22
		flash.scale = Vector3.ONE*(9+age*29)
		flash.material_override.albedo_color = Color(Color(fx.color),.91*(1-age))
	for m in markers:
		m.hide()
	for i in f.tracks.size():
		var m = markers[i]
		m.show()
		m.position = offset(f.tracks[i].p)+Vector3.UP*32
		m.rotation.y = -f.tracks[i].p.direction_to(f.pos[f.tracks[i].target]).angle()
	for i in f.shots.size():
		var s = f.shots[i]
		var m = markers[9+i]
		m.show()
		m.position = offset(s.p)+Vector3.UP*22
		m.rotation.y = -s.p.direction_to(s.aim).angle()
	sea.update_scene(f.tick*.05,0,false,false)

func follow_convoy():
	if not follow_mercy or not cinema:
		sea.yaw = .45
		sea.pitch = .29
		sea.distance = 340
	follow_mercy = true
	view_mode(true)

func view_mode(state):
	cinema = state
	sea.visible = state
	sea.view.render_target_update_mode = SubViewport.UPDATE_ALWAYS if state else SubViewport.UPDATE_DISABLED

func reset_run(limited,keep=false):
	var old = live
	live = Fleet.new(77 if limited else 1982,coastal)
	live.missile_launched.connect(sound_launch)
	live.impact.connect(sound_impact)
	if limited: live.base_ammo = [7,7]
	for i in 2: live.fit(i,old.modules[i] if keep else 0)
	speed = 0
	credit = 0
	review = -1

func refit():
	if fitting:
		fitting = false
		view_mode(restore_view)
	elif review<0 and (live.tick==0 or live.result!=""):
		if live.result!="": reset_run(live.rng.seed==77,true)
		restore_view = cinema
		view_mode(true)
		fitting = true
		speed = 0

func replay():
	if review>=0:
		review = -1
		speed = 0
	elif live.result!="":
		review = 0
		speed = 1
	credit = 0.0

func _process(dt):
	credit += dt*speed*20
	while credit >= 1:
		if review>=0:
			review = mini(review+1,live.history.size()-1)
			if review==live.history.size()-1: speed = 0
		elif not fitting:
			live.step()
			if live.result!="": speed = 0
		credit -= 1
		if not speed:
			credit = 0
			break
	var moving = live.pos[active]!=live.dest[active] and live.hp[active]>0
	audio.soundscape(dt,18. if moving else 0.,.85 if coastal else 0.,0.,not cinema,false,false,speed==0 or fitting or review>=0)
	if cinema: sync_scene()
	queue_redraw()

func fitting_input(e):
	if e is InputEventKey and e.pressed and not e.echo:
		if e.keycode in [KEY_L,KEY_ENTER,KEY_ESCAPE]:
			refit()
			get_viewport().set_input_as_handled()
		if e.keycode in [KEY_1,KEY_2]:
			var idx = e.keycode-KEY_1
			live.fit(idx,(live.modules[idx]+1)%4)
	if e is InputEventMouseButton and e.pressed and e.button_index==1:
		if Rect2(663,582,213,42).has_point(e.position): refit()
		for row in 2:
			for j in 4:
				if Rect2(60+j*207,259+row*168,197,95).has_point(e.position):
					live.fit(row,j)

func _input(e):
	if e is InputEventKey and e.pressed and not e.echo and e.keycode==KEY_F8:
		audio.toggle()
		return
	if e is InputEventKey and e.pressed and e.keycode==KEY_F3:
		get_tree().change_scene_to_file("res://living/Blue.tscn")
		return
	if fitting:
		fitting_input(e)
		return
	var playing = review<0 and live.result==""
	if e is InputEventKey and e.pressed and not e.echo:
		match e.keycode:
			KEY_V: view_mode(not cinema)
			KEY_SPACE:
				if review==live.history.size()-1 and review>=0: review = 0
				speed = 1 if speed == 0 else 0
			KEY_1: active = 0; follow_mercy = false
			KEY_2: active = 1; follow_mercy = false
			KEY_M:
				if coastal:
					follow_convoy()
			KEY_G:
				if coastal and playing: live.shore_auto = not live.shore_auto
			KEY_F:
				if playing: live.enabled[active] = not live.enabled[active]
			KEY_H: reset_run(live.rng.seed!=77)
			KEY_R: reset_run(live.rng.seed==77,true)
			KEY_L: refit()
			KEY_B:
				if playing: live.set_link(not live.formation)
			KEY_J: replay()
			KEY_LEFT, KEY_RIGHT:
				if review>=0:
					review = clampi(review+(-20 if e.keycode==KEY_LEFT else 20),0,live.history.size()-1)
					speed = 0
			KEY_TAB: speed = 2 if speed == 1 else 1
	if cinema and e is InputEventMouseMotion and e.button_mask & MOUSE_BUTTON_MASK_LEFT:
		sea.yaw -= e.relative.x*.008
		sea.pitch = clampf(sea.pitch+e.relative.y*.004,.09,1.3)
	if e is InputEventMouseButton and e.pressed:
		if cinema and e.button_index in [4,5]:
			sea.distance = clampf(sea.distance+(20 if e.button_index==5 else -20),120,800)
			return
		if e.button_index not in [1,2]: return
		var p = e.position
		if coastal and e.button_index==1 and Rect2(950,462,313,86).has_point(p):
			if p.y<505:
				follow_convoy()
			elif playing: live.shore_auto = not live.shore_auto
			return
		if review>=0 and Rect2(37,658,860,52).has_point(p):
			review = roundi(clampf((p.x-50)/834.0,0,1)*(live.history.size()-1))
			speed = 0
			return
		if Rect2(739,90,173,42).has_point(p) and (live.result!="" or live.tick==0):
			if live.result!="": replay()
			else: refit()
			return
		if Rect2(538,90,191,42).has_point(p) and review<0:
			if live.result!="": refit()
			else: live.set_link(not live.formation)
			return
		if cinema and p.x<935 and p.y>78: return
		if p.y < 78 and p.x > 945:
			speed = [0,1,2][clampi(int((p.x-945)/110),0,2)]
		elif p.x > 935 and p.y > 155 and p.y < 465:
			follow_mercy = false
			active = int((p.y-155)/155)
			if p.x > 1160 and playing:
				live.enabled[active] = not live.enabled[active]
		elif p.x < 935 and p.y > 80 and p.y < 732:
			if e.button_index == MOUSE_BUTTON_RIGHT and playing:
				live.move(active,p)
			elif e.button_index == MOUSE_BUTTON_LEFT:
				follow_mercy = false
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
		label(30,118,"FOLLOW   /   "+("Mercy" if follow_mercy else "HMS "+Fleet.SHIPS[active])+"    •    Drag to orbit",16)
	else:
		box(0,0,1280,800,Color("090922"))
		box(0,80,935,652,Color("101332"))
		for i in 19:
			box(20+i*50,80,1,652,Color("20254a"))
		for i in 13:
			box(0,105+i*50,935,1,Color("20254a"))
	label(30,49,"TRIDENT",27,C[0])
	label(195,47,"HARBOR SHIELD    /    RELIEF CONVOY" if coastal else "SOUTHERN WATCH    /    SOUTH ATLANTIC    •    1982",16)
	label(745,47,"T+ %03ds    RAID  %d/3" % [int(f.tick/20.0),f.wave],16,GOLD)
	for i in 3:
		box(948+110*i,18,100,44,C[0] if speed==i else Color("162e3d"))
		label(968+110*i,46,["PAUSE","   1×","   2×"][i],16,Color("071925") if speed==i else WHITE)
	if not cinema: label(26,114,("LIMITED" if live.rng.seed==77 else "COASTAL")+"   /   Escort Mercy to the pier" if coastal else ("LIMITED STORES" if live.rng.seed == 77 else "EXERCISE  01") + "     /     Protect both ships",16,DIM)
	label(966,126,"TASK GROUP" if review<0 else "REPLAY   /   READ ONLY",20)
	if review<0 and not fitting:
		action_button(538,90,191,"L   Refit" if live.result else ("B   Linked" if f.formation else "B   Link orders"),f.formation)
	if not fitting and (live.result or live.tick==0):
		action_button(739,90,173,("J   Exit replay" if review>=0 else "J   Replay") if live.result else "L   Loadouts",true)
	if coastal and not cinema: harbor_chart()
	if f.formation and not cinema: draw_dashed_line(f.pos[0],f.pos[1],Color("6fbaf799"),1.4,5)
	for fx in f.pulses:
		if cinema: break
		var a = (f.tick-fx.t)/12.0
		var col = Color(Color(fx.color),1.0-a)
		draw_line(fx.a,fx.b,col,2.25)
		draw_arc(fx.b,6+32*a,0,TAU,40,col,2,true)
	for i in 2:
		var p = f.pos[i]
		var c = C[i]
		if not cinema:
			if f.enabled[i] and f.ammo[i]:
				draw_circle(p,Fleet.RANGE[i],Color(c,0.045))
				draw_arc(p,Fleet.RANGE[i],0,TAU,160,Color(c,0.55),1.4,true)
			if f.enabled[i] and f.aux[i]:
				draw_arc(p,Fleet.AUX_RANGE[f.modules[i]],0,TAU,96,Color("ffc663"),1.35,true)
			if p != f.dest[i]:
				draw_dashed_line(p,f.dest[i],c,2)
				draw_circle(f.dest[i],5,c)
			var nose = Vector2.from_angle(f.heading[i])*15
			var side = nose.orthogonal()*.42
			draw_colored_polygon(PackedVector2Array([p+nose,p+nose*.2+side,p-nose*.8+side,p-nose*.8-side,p+nose*.2-side]),c)
			if i==active:
				draw_arc(p,21,0,TAU,48,WHITE,1.5,true)
			label(p.x+25,p.y+5,Fleet.SHIPS[i],16,c)
		var y = 155+i*155
		box(952,y,310,141,Color("162f40") if i==active else Color("102330"))
		box(952,y,3,141,c)
		label(970,y+32,"%d   HMS %s"%[i+1,Fleet.SHIPS[i]],19,c)
		label(1174,y+32,"AUTO" if f.enabled[i] else "HOLD",15,C[0] if f.enabled[i] else GOLD)
		var layer = ["Area","Local"][i]+"   /   "+Fleet.FITS[f.modules[i]]
		if f.modules[i]>=2: layer+=" × %d"%f.aux[i]
		label(970,y+62,layer,15,DIM)
		label(970,y+92,"%s    × %d     •     %d stopped"%[Fleet.SYSTEMS[i],f.ammo[i],f.kills[i]])
		for h in 3:
			box(970+h*92,y+112,86,6,c if f.hp[i]>h else RED)
	for t in ([] if cinema else f.tracks):
		var p = t.p
		draw_line(p,p+p.direction_to(f.pos[t.target])*20,RED,2)
		draw_arc(p,8,0,TAU,4,RED,2,true)
	for s in ([] if cinema else f.shots):
		draw_line(Fleet.BATTERY if s.ship==2 else f.pos[s.ship],s.p,Color(GOLD,0.45),2)
		draw_circle(s.p,4,GOLD)
	var ly = 584 if coastal else 506
	if coastal:
		box(952,464,310,84,Color("142841"))
		box(952,464,3,84,Color("ffda91"))
		label(969,492,"M   Mercy     /     Hull %d of 3"%f.hp[2],16,Color("ffda91"))
		label(969,529,"G   Shore   %s     x %d    /    %d stops"%["AUTO" if f.shore_auto else "HOLD",f.shore_stock,f.shore_stops],15,C[0] if f.shore_auto else GOLD)
	label(967,ly,"WATCH LOG",17,DIM)
	label(1104,ly,"%d / 15 stopped"%(f.kills[0]+f.kills[1]+f.shore_stops),15)
	for i in mini(5 if coastal else 6,f.logbook.size()):
		label(967,ly+36+i*30,f.logbook[i],15,GOLD if i==0 else WHITE)
	if review>=0:
		box(26,608,884,110,Color("090e24f4"))
		label(50,645,"REPLAY     /     %04.1f s"%[review/20.0],18,C[0])
		label(341,645,"Click to seek     •     Left / Right   1 second     •     J   Exit",16)
		box(50,681,834,4,Color("283959"))
		var length = 834.0*review/(live.history.size()-1)
		box(50,681,length,4,C[0])
		draw_circle(Vector2(50+length,683),7,C[0])
	elif f.result!="":
		box(143,506,637,219,Color("070f24f9"))
		box(143,506,637,3,C[0] if f.result in ["Watch complete","Harbor secure"] else RED)
		label(171,552,f.result,29,C[0] if f.result in ["Watch complete","Harbor secure"] else RED)
		for i in 2:
			label(171,591+30*i,"%s    /    Missiles  %d    •    Auxiliary  %d    •    Hits taken  %d"%[Fleet.SHIPS[i],f.kills[i]-f.aux_kills[i],f.aux_kills[i],3-f.hp[i]],16)
		if coastal: label(171,653,"Mercy    /    Hull %d of 3       Shore battery    /    %d stopped"%[f.hp[2],f.shore_stops],16,C[0])
		label(171,697,"J   Review engagement      L   Refit      R   Repeat with same kits",16,GOLD)
	elif speed==0 and not fitting:
		box(157,610,622,86,Color("07131fec"))
		label(181,645,"Paused   /   Space to begin or resume",21,C[0])
		label(181,676,"G   Shore battery    /    M   Follow Mercy    /    L   Loadouts" if coastal else "L   Fit equipment before departure     •     B   Link escort orders" if not f.tick else "Right-click to move    •    F toggles defence on the selected ship",16)
	label(26,774,"V   Chart / 3D      1 / 2   Select      F   Auto      B   Link      Space   Pause      Tab   Speed      R   Retry      H   Stores      F3   Main",16)
	if fitting: equipment()

func harbor_chart():
	var sand = Color("ffda91")
	var edge = PackedVector2Array()
	for j in 94:
		edge.append(Vector2(j*10,190+5*sin(j*.28)+3*cos(j*.7)))
	var land = edge.duplicate()
	land.append_array(PackedVector2Array([Vector2(930,138),Vector2(0,138)]))
	draw_colored_polygon(land,Color("203f49"))
	draw_polyline(edge,Color("568c86"),2,true)
	for site in Fleet.SITES:
		draw_arc(site,10,0,TAU,4,RED,2,true)
		label(site.x+55 if site.x<400 else site.x-110,site.y-6,"LAUNCH",13,RED)
	if f.shore_auto and f.shore_stock:
		draw_arc(Fleet.BATTERY,Fleet.COVER,0,PI,96,Color("80ffafab"),2,true)
	box(467,155,14,14,C[0] if f.shore_auto else DIM)
	label(495,168,"SHORE   /   "+("AUTO" if f.shore_auto else "HOLD"),14,C[0])
	box(489,186,8,46,DIM)
	var pm = f.pos[2]
	if pm!=Fleet.PIER: draw_dashed_line(pm,Fleet.PIER,Color(sand,.65),1.5,7)
	draw_colored_polygon(PackedVector2Array([pm+Vector2(0,-14),pm+Vector2(7,-6),pm+Vector2(7,12),pm+Vector2(-7,12),pm+Vector2(-7,-6)]),sand)
	label(pm.x+28,pm.y+5,"Mercy",16,sand)

func action_button(x,y,w,title,bright):
	var tint = Color("1e4756") if bright else Color("18203a")
	if Rect2(x,y,w,42).has_point(get_local_mouse_position()): tint=tint.lightened(.16)
	box(x,y,w,42,tint)
	draw_rect(Rect2(x,y,w,42),C[0] if bright else DIM,false,1)
	label(x+16,y+26,title,16)

func equipment():
	box(0,0,1280,800,Color("03081658"))
	box(32,106,881,568,Color("090e24f3"))
	box(32,106,96,3,C[0])
	label(60,155,"Escort loadouts",31)
	label(60,192,"Choose a package for each escort. Both defend automatically while set to AUTO.",16,DIM)
	for row in 2:
		var y = 259+row*168
		label(60,y-17,"%d    HMS %s     /     %s  ×  %d"%[row+1,Fleet.SHIPS[row],Fleet.SYSTEMS[row],live.ammo[row]],17,C[row])
		for j in 4:
			var x = 60+j*207
			var selected = live.modules[row]==j
			var hot = Rect2(x,y,197,95).has_point(get_local_mouse_position())
			var fill = Color("184658") if selected else Color("131e38")
			box(x,y,197,95,fill.lightened(.09) if hot else fill)
			draw_rect(Rect2(x,y,197,95),C[row] if selected else Color("334260"),false,1.6)
			label(x+13,y+30,Fleet.FITS[j],18,C[row] if selected else WHITE)
			label(x+13,y+56,["Original magazine","+3 missiles","4 gun bursts","3 decoys"][j],15)
			label(x+13,y+78,["Normal reload","Slower reload","Costs 2 missiles","Costs 1 missile"][j],14,DIM)
	label(60,556,"The point gun covers nearby ships. Decoys protect their own ship at the last moment.",16,WHITE)
	label(60,598,"Fictional exercise packages    /    Locked at departure",15,GOLD)
	label(60,631,"1 / 2   Cycle kits     •     Enter   Confirm",15,DIM)
	action_button(663,582,213,"Confirm loadouts",true)
func _unhandled_key_input(e):
	if e.is_action_pressed("ui_cancel"):
		get_tree().change_scene_to_file("res://Patrol.tscn")
