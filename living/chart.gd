extends Node2D
# Child of a clipped Control. All input and drawing share a single projection.
const Aqua = Color("5affdc")
const Pink = Color("ff6eae")
const Gold = Color("ffd480")
const Grey = Color("a8c1da")
const White = Color("eff9ff")
const Ink = Color("081329de")
const NM = 852.0/72
const BOX = Vector2(852,568)
var focus = Vector2(36,24)
var magnification = 1.0
var texture
var map
var world
var mouse = Vector2(-1,-1)
var reserved = []
var drag = false
var port = 0
var route_key = []
var route_points = []
var clock = 0.0
var s:
	get: return world.s

func setup(w):
	world = w
	map = world.geo
	reset()
	route_key = []
	if map:
		texture = ImageTexture.create_from_image(Image.load_from_file(map.ROOT+map.region.key+".png"))
		port = map.nearest_port(s.own)

func reset():
	magnification = 1
	focus = Vector2(36,24)
	drag = false

func clamp_view():
	var half = Vector2(36,24)/magnification
	focus = focus.clamp(half,Vector2(72,48)-half)

func zoom(cursor,steps):
	var a = inverse(cursor)
	magnification = clampf(magnification*pow(1.4,steps),1.0,7.53)
	focus += a-inverse(cursor)
	clamp_view()

func pan(amount):
	focus -= amount/(NM*magnification)
	clamp_view()

func xy(p):
	return (p-focus)*NM*magnification+BOX*.5

func inverse(p):
	return (p-BOX*.5)/(NM*magnification)+focus

func text_at(p,t,col=White,font=13):
	draw_string(ThemeDB.fallback_font,p,t,HORIZONTAL_ALIGNMENT_LEFT,-1,font,col)

func tag(p,t,col,mark=false):
	var w = ThemeDB.fallback_font.get_string_size(t,HORIZONTAL_ALIGNMENT_LEFT,-1,13).x+12
	for offset in [Vector2(11,-27),Vector2(14,7),Vector2(-w-13,-29),Vector2(-w-12,8),Vector2(-w*.5,-44)]:
		var r = Rect2(p+offset,Vector2(w,20))
		if not Rect2(Vector2(3,3),BOX-Vector2(6,6)).encloses(r): continue
		if reserved.any(func(used):return used.intersects(r)): continue
		reserved.append(r)
		draw_rect(r,Ink)
		if mark: draw_rect(Rect2(r.position,Vector2(2,20)),col)
		text_at(r.position+Vector2(6,15),t,col)
		return

func plot(c):
	var p = xy(c.fix)
	if not Rect2(Vector2(-18,-18),BOX+Vector2(36,36)).has_point(p): return
	var col = Color("9ccdea") if c.known else Grey
	if c.lead: col = Gold
	if c.done: col = Aqua if c.stage!="Missed" else Grey
	if world.event_active(c): col = Pink
	if not c.live: col = Color("99a2b7")
	if c.id==s.selected:
		draw_circle(p,16,Color(col,.13))
		draw_arc(p,16,0,TAU,32,White,1.5,true)
		for i in 4:
			var v = Vector2.from_angle(i*PI*.5)
			draw_line(p+v*15,p+v*21,White,1.5,true)
	if c.live and not c.held:
		draw_line(p,p+c.vel.normalized()*16,Color(col,.84),1.25,true)
	if c.kind==7:
		var v = c.vel.normalized()
		draw_line(p-v*6,p+v*7,col,1.7,true)
		draw_line(p-v.orthogonal()*6,p+v.orthogonal()*6,col,1.7,true)
	elif c.known:
		draw_rect(Rect2(p-Vector2(4,4),Vector2(8,8)),col)
	else:
		draw_polyline(PackedVector2Array([p+Vector2(-6,0),p+Vector2(0,-6),p+Vector2(6,0),p+Vector2(0,6),p+Vector2(-6,0)]),col,1.6,true)
	if c.id==s.selected or c.lead or world.event_active(c) or p.distance_to(mouse)<13:
		var title = world.code(c.id)
		if not c.live: title+=" ?"
		if world.event_active(c): title+=" SOS"
		if c.known and (c.id==s.selected or magnification>1.3): title+="  "+c.name
		tag(p,title,col,c.id==s.selected)

func draw_path():
	var waypoints = [world.target()] if s.follow>=0 else s.path
	if not waypoints: return
	var last = xy(s.own)
	var key = [s.own.snapped(Vector2(.2,.2)),waypoints.duplicate()]
	if route_key!=key:
		route_key = key
		route_points = []
		var a = s.own
		for dest in waypoints:
			for point in map.path(a,dest):
				route_points.append(point)
			a = dest
	for point in route_points:
		var end = xy(point)
		draw_dashed_line(last,end,Aqua,1.6,6)
		draw_circle(end,3,Aqua)
		last = end
	if s.follow<0:
		for i in s.path.size():
			draw_circle(xy(s.path[i]),6,Aqua,false,2)
			tag(xy(s.path[i]),"WP %d"%(i+1),Aqua)

func _draw():
	if not map: return
	reserved = [Rect2(0,0,852,34),Rect2(0,529,852,39)]
	draw_texture_rect(texture,Rect2(xy(Vector2.ZERO),BOX*magnification),false)
	var spacing = 6.0 if magnification<2 else (3.0 if magnification<4 else 1.0)
	for k in range(0,73,int(spacing)):
		var p = xy(Vector2(k,k))
		var grid = Color("a5d7f022")
		draw_line(Vector2(p.x,0),Vector2(p.x,568),grid)
		draw_line(Vector2(0,p.y),Vector2(852,p.y),grid)
	if world.weather():
		var f = xy(world.front())
		var radius = 17*NM*magnification
		draw_circle(f,radius,Color("a670dd20"))
		for n in 6:
			draw_arc(f,radius*(.75+.05*n),0,TAU,100,Color("c090ff23"),1.5,true)
		for n in 125:
			var t = Vector2(fposmod(n*.517+clock*.025,1),fposmod(n*.349+clock*.31,1))*2-Vector2.ONE
			if t.length()<.94:
				draw_line(f+t*radius,f+t*radius+Vector2(3,6),Color("b3d4ff7f"),1,true)
		tag(f,"SQUALL   /   E",Pink)
	var ship = xy(s.own)
	var r = world.visual_range()*NM*magnification
	draw_circle(ship,r,Color("42e0db0b"))
	draw_arc(ship,r,0,TAU,120,Color("52f7dd88"),1.25,true)
	draw_path()
	for i in map.ports.size():
		var h = map.ports[i]
		var p = xy(h.site)
		var pilot = xy(h.mooring)
		var col = Color("c8ffdd")
		draw_dashed_line(p,pilot,Color(col,.45),1.3,3)
		draw_rect(Rect2(p-Vector2(4,4),Vector2(8,8)),col)
		draw_circle(pilot,8,Ink)
		draw_arc(pilot,8,0,TAU,24,col,1.5,true)
		draw_line(pilot-Vector2(4,0),pilot+Vector2(4,0),col,1.3)
		draw_line(pilot-Vector2(0,4),pilot+Vector2(0,4),col,1.3)
		tag(p,h.name.to_upper(),col)
	var c = s.contacts[s.selected]
	if c.lock>0: plot(c)
	if s.sortie!=-1:
		var a = xy(s.air)
		if s.sortie==world.ORBIT:
			var center = xy(s.search)
			draw_circle(center,world.SEARCH_RADIUS*NM*magnification,Color("92baff2a"))
			draw_arc(center,world.SEARCH_RADIUS*NM*magnification,0,TAU,60,White,1.4,true)
			tag(center,"SEARCH",White)
		draw_dashed_line(a,xy(world.air_target()),Color("ecf7ff92"),1.25,5)
		draw_line(a-Vector2(9,0),a+Vector2(9,0),White,3)
		draw_line(a-Vector2(0,9),a+Vector2(0,9),White,3)
		tag(a,world.unit.aircraft,White)
	tag(ship,world.unit.hull,Aqua,true)
	for other in s.contacts:
		if other.lock>0 and other.id!=s.selected:
			plot(other)
	var nose = Vector2.from_angle(s.course)*14
	draw_colored_polygon(PackedVector2Array([ship+nose,ship-nose*.76+nose.orthogonal()*.52,ship-nose*.5,ship-nose*.76-nose.orthogonal()*.52]),Aqua)
	draw_rect(Rect2(0,0,852,31),Color("050f22ce"))
	text_at(Vector2(13,21),map.region.name.to_upper(),White,14)
	text_at(Vector2(267,21),"N ↑     /     %.1f×"%magnification,Aqua,14)
	text_at(Vector2(435,21),"Scroll zoom     Drag pan     Home reset     M region     P port",Grey,13)
	var inside = Rect2(Vector2.ZERO,BOX).has_point(mouse)
	var pos = inverse(mouse) if inside else s.own
	draw_rect(Rect2(0,534,852,34),Color("050f22e8"))
	text_at(Vector2(12,556),("CURSOR    " if inside else "SHIP    ")+map.position_text(pos),White,14)
	text_at(Vector2(350,556),map.DEPTH[map.ras[map.index(pos)]],Aqua,14)
	var scale = spacing*NM*magnification
	draw_line(Vector2(829-scale,549),Vector2(829,549),White,2)
	for x in [829-scale,829]:
		draw_line(Vector2(x,544),Vector2(x,554),White,1.5)
	text_at(Vector2(774-scale,555),"%d nm"%int(spacing),White)
	if inside:
		text_at(Vector2(495,556),"%03d°   %.1f nm"%[world.bearing(pos-s.own),pos.distance_to(s.own)],Grey)
	draw_rect(Rect2(Vector2.ZERO,BOX),Color("6082a0"),false,1)
