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
var drawn_air = Vector2.ZERO
var drawn_drones = []
var mouse = Vector2(-1,-1)
var reserved = []
var captions = []
var drag = false
var paired = false
var priority = false
var port = 0
var route_key = []
var route_points = []
var clock = 0.0
var s:
	get: return world.s

func setup(w):
	world = w
	map = world.geo
	priority = false
	reset()
	route_key = []
	if map:
		texture = ImageTexture.create_from_image(Image.load_from_file(map.ROOT+map.region.key+".png"))
		port = map.nearest_port(s.own)

func included(c):
	return c.lock>0 and (not priority or c.id==s.selected or c.id==s.follow or c.id==s.sortie or c.id==s.scout.target or c.id==s.wing.target or world.event_active(c) or (c.lead and not c.done))

func fit_pair():
	var track = s.contacts[s.selected].fix
	var span = (track-s.own).abs()
	magnification = clampf(minf(60.0/maxf(span.x,.1),36.0/maxf(span.y,.1)),1.,7.53)
	focus = (track+s.own)*.5
	clamp_view()

func reset():
	paired = false
	magnification = 1
	focus = Vector2(36,24)
	drag = false

func clamp_view():
	var half = Vector2(36,24)/magnification
	focus = focus.clamp(half,Vector2(72,48)-half)

func zoom(cursor,steps):
	paired = false
	var a = inverse(cursor)
	magnification = clampf(magnification*pow(1.4,steps),1.0,7.53)
	focus += a-inverse(cursor)
	clamp_view()

func pan(amount):
	paired = false
	focus -= amount/(NM*magnification)
	clamp_view()

func xy(p):
	return (p-focus)*NM*magnification+BOX*.5

func inverse(p):
	return (p-BOX*.5)/(NM*magnification)+focus

func text_at(p,t,col=White,font=13):
	draw_string(ThemeDB.fallback_font,p,t,HORIZONTAL_ALIGNMENT_LEFT,-1,font,col)

func tag_size():
	return maxi(13,roundi(12./get_parent().scale.x))

func tag(p,t,col,mark=false):
	var w = ThemeDB.fallback_font.get_string_size(t,HORIZONTAL_ALIGNMENT_LEFT,-1,tag_size()).x+12
	for offset in [Vector2(11,-27),Vector2(14,7),Vector2(-w-13,-29),Vector2(-w-12,8),Vector2(-w*.5,-44)]:
		var r = Rect2(p+offset,Vector2(w,tag_size()+7))
		if not Rect2(Vector2(3,3),BOX-Vector2(6,6)).encloses(r): continue
		if reserved.any(func(used):return used.intersects(r)): continue
		reserved.append(r)
		captions.append([r,t,col,mark])
		return

func plot(c):
	var p = xy(c.fix)
	if not Rect2(Vector2(-18,-18),BOX+Vector2(36,36)).has_point(p): return
	var col = Color("9ccdea") if c.known else Grey
	if c.lead: col = Gold
	if c.done: col = Aqua if c.stage!="Missed" else Grey
	if world.event_active(c): col = Pink
	if not c.live: col = Color("99a2b7")
	if not c.lead and not world.event_active(c) and c.id!=s.selected and p.distance_to(mouse)>14:
		col.a = .56
	if c.id==s.selected:
		for j in 4:
			var corner = Vector2(19,19).rotated(j*PI/2)
			var x = Vector2(signf(corner.x)*8,0)
			var y = Vector2(0,signf(corner.y)*8)
			draw_polyline(PackedVector2Array([p+corner-x,p+corner,p+corner-y]),col,2,true)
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
	captions.clear()
	reserved = [Rect2(0,0,852,34),Rect2(0,529,852,39)]
	draw_texture_rect(texture,Rect2(xy(Vector2.ZERO),BOX*magnification),false)
	var spacing = 6.0 if magnification<2 else (3.0 if magnification<4 else 1.0)
	for k in range(0,73,int(spacing)):
		var p = xy(Vector2(k,k))
		var grid = Color("a5d7f016")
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
	reserved.append(Rect2(ship-Vector2(10,10),Vector2(20,20)))
	for item in s.contacts:
		if included(item) and (item.id==s.selected or world.event_active(item)):
			reserved.append(Rect2(xy(item.fix)-Vector2(9,9),Vector2(18,18)))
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
	if c.lock>0:
		if s.follow!=c.id and c.fix.distance_to(s.own)>.1:
			draw_dashed_line(ship,xy(c.fix),Color("ffcf7255"),1.2,4)
		plot(c)
	if s.sortie!=-1:
		var a = xy(drawn_air)
		if s.sortie==world.ORBIT:
			var center = xy(s.search)
			draw_circle(center,world.SEARCH_RADIUS*NM*magnification,Color("92baff2a"))
			draw_arc(center,world.SEARCH_RADIUS*NM*magnification,0,TAU,60,White,1.4,true)
			tag(center,"SEARCH",White)
		draw_dashed_line(a,xy(world.air_target()),Color("ecf7ff92"),1.25,5)
		draw_line(a-Vector2(9,0),a+Vector2(9,0),White,3)
		draw_line(a-Vector2(0,9),a+Vector2(0,9),White,3)
		tag(a,world.unit.aircraft,White)
	for u in [s.scout,s.wing]:
		if not u.kit: continue
		var lime = Color("baff79") if u==s.scout else Color("ffba70")
		if u.target==world.ORBIT or u.pending==world.ORBIT:
			draw_arc(xy(u.area),1.25*NM*magnification,0,TAU,64,lime,1.6,true)
		if u.target==-1: continue
		var drone = xy(u.pos if drawn_drones.is_empty() else drawn_drones[1 if is_same(u,s.wing) else 0])
		var dest = xy(u.area) if u.target==world.ORBIT else (ship if u.target==-2 else xy(s.contacts[u.target].fix))
		if drone.distance_to(dest)>1: draw_dashed_line(drone,dest,Color(lime,.6),1.5,5)
		draw_circle(drone,7,Ink)
		draw_arc(drone,7,0,TAU,6,lime,2,true)
		draw_circle(drone,2,lime)
		tag(drone,"KITE A" if u==s.scout else "KITE B",lime,true)
	tag(ship,world.unit.hull,Aqua,true)
	for other in s.contacts:
		if included(other) and other.id!=s.selected:
			plot(other)
	var nose = Vector2.from_angle(s.course)*14
	draw_colored_polygon(PackedVector2Array([ship+nose,ship-nose*.76+nose.orthogonal()*.52,ship-nose*.5,ship-nose*.76-nose.orthogonal()*.52]),Aqua)
	for caption in captions:
		var rect = caption[0]
		draw_rect(rect,Ink)
		if caption[3]: draw_rect(Rect2(rect.position,Vector2(2,rect.size.y)),caption[2])
		text_at(rect.position+Vector2(6,tag_size()+2),caption[1],caption[2],tag_size())
	draw_rect(Rect2(0,0,852,31),Color("050f22ce"))
	text_at(Vector2(13,24),map.region.name.to_upper(),White,mini(22,tag_size()+1))
	text_at(Vector2(250 if tag_size()==13 else 400,23),"N UP    /    %.1fx"%magnification,Aqua,mini(22,tag_size()))
	var inside = Rect2(Vector2.ZERO,BOX).has_point(mouse)
	var pos = inverse(mouse) if inside else s.own
	draw_rect(Rect2(0,534,852,34),Color("050f22e8"))
	if tag_size()>16:
		text_at(Vector2(12,558),map.position_text(pos),White,21)
		text_at(Vector2(390,558),map.DEPTH[map.ras[map.index(pos)]],Aqua,20)
		text_at(Vector2(660,558),"%.1fx"%magnification,White,20)
		return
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
