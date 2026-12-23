extends RefCounted
# Local equidistant cylindrical projection about each patrol origin. East / south in nm.
const ROOT = "res://living/maps/"
const DIM = Vector2(72,48)
const CELLS = 576*384
const DEPTH = ["0–200 m","200–1,000 m","1,000–2,000 m","2,000+ m","Land","Coastal margin"]
var region
var center
var x_scale
var grid
const METERS = 1852.0
var depths = PackedFloat32Array()
var ras
var ports = []
var cache = []
var cached_end = Vector2.INF

static func regions():
	return JSON.parse_string(FileAccess.get_file_as_string(ROOT+"regions.json"))

func _init(id):
	region = regions()[id]
	center = Vector2(region.origin[0],region.origin[1])
	x_scale = 60.0*cos(deg_to_rad(center.y))
	ras = FileAccess.get_file_as_bytes(ROOT+region.key+".bin")
	assert(ras.size()==CELLS*2)
	for port in region.ports:
		var site = project(Vector2(port[1],port[2]))
		var anchorage = site
		# Exercise rendezvous in open water near the real point, not a surveyed berth.
		var found = false
		for j in range(2,32):
			for k in 24:
				anchorage = site+site.direction_to(DIM*.5).rotated(k*TAU/24)*j*.35
				if water(anchorage) and ras[CELLS+index(anchorage)]>=6 and clear(anchorage,DIM*.5):
					found = true
					break
			if found: break
		assert(found)
		ports.append({"name":port[0],"site":site,"mooring":anchorage})

func project(ll):
	return (ll-center)*Vector2(x_scale,-60)+DIM*.5

func lonlat(p):
	return (p-DIM*.5)/Vector2(x_scale,-60)+center

func position_text(p):
	var ll = lonlat(p)
	return "%.3f° N   %.3f° W"%[ll.y,-ll.x]

func index(p):
	return clampi(int(p.y*8),0,383)*576+clampi(int(p.x*8),0,575)

func water(p):
	return p.x>=0 and p.y>=0 and p.x<=72 and p.y<=48 and ras[index(p)]<4

func clear(a,b):
	if not water(b) or not water(a): return false
	var span = a.distance_to(b)
	if span<.02: return true
	var step = a.direction_to(b)
	var distance = 0.0
	while distance<span:
		var delta = ras[CELLS+index(a+distance*step)]
		if delta==0: return false
		distance += maxf(.04,(delta-1)*.125)
	return true

func build_grid():
	grid = AStarGrid2D.new()
	grid.region = Rect2i(0,0,288,192)
	grid.cell_size = Vector2(.25,.25)
	grid.offset = Vector2(.125,.125)
	grid.diagonal_mode = AStarGrid2D.DIAGONAL_MODE_ONLY_IF_NO_OBSTACLES
	grid.update()
	for y in 192:
		for x in 288:
			var idx = (y*2+1)*576+x*2+1
			if ras[CELLS+idx]<2:
				grid.set_point_solid(Vector2i(x,y))

func nearest(p):
	var origin = Vector2i(p*4)
	for r in 6:
		for x in range(-r,r+1):
			for y in range(-r,r+1):
				var v = origin+Vector2i(x,y)
				if grid.is_in_boundsv(v) and not grid.is_point_solid(v) and clear(p,grid.get_point_position(v)):
					return v
	return Vector2i(-1,-1)

func path(a,b):
	if clear(a,b): return [b]
	if grid==null: build_grid()
	var x = nearest(a)
	var y = nearest(b)
	if x.x<0 or y.x<0: return []
	var raw = grid.get_point_path(x,y)
	if raw.is_empty(): return []
	raw.append(b)
	var out = []
	var start = a
	var i = 0
	while i<raw.size():
		var end = raw.size()-1
		while end>=i and not clear(start,raw[end]):
			end -= 1
		if end<i: return []
		start = raw[end]
		out.append(start)
		i = end+1
	return out

func steer(a,b):
	if a==b or clear(a,b):
		cache.clear()
		return b
	if cached_end.distance_to(b)>.5 or cache.is_empty() or not clear(a,cache[0]):
		cache = path(a,b)
		cached_end = b
	while cache.size()>1 and clear(a,cache[1]):
		cache.pop_front()
	if cache.is_empty(): return a
	if cache[0].distance_to(a)<.06 and cache.size()>1:
		if clear(a,cache[1]): cache.pop_front()
	return cache[0]

func nearest_port(p):
	var closest = 0
	for i in ports.size():
		if ports[i].mooring.distance_to(p)<ports[closest].mooring.distance_to(p):
			closest = i
	return closest

# Simulated relief constrained to the existing Natural Earth depth bands.
# The coarse shore-clearance raster gives the inner shelf a sloping profile.
func make_depths():
	if not depths.is_empty(): return
	depths.resize(CELLS)
	var floor_m = [0.0,200.0,1000.0,2000.0]
	var thickness = [200.0,800.0,1000.0,1800.0]
	for i in CELLS:
		var band = ras[i]
		if band>=4: continue
		var shore_nm = (ras[CELLS+i]+.5)*.125
		var f = 1.0-exp(-shore_nm*shore_nm*.036)
		depths[i] = floor_m[band]+thickness[band]*f

func depth_at(point):
	if not water(point): return 0.0
	make_depths()
	var v = (point*8.0-Vector2(.5,.5)).clamp(Vector2.ZERO,Vector2(575,383))
	var i = int(v.x)+576*int(v.y)
	var j = i+576 if v.y<383 else i
	var right = 1 if v.x<575 else 0
	return lerpf(lerpf(depths[i],depths[i+right],fposmod(v.x,1.0)),
		lerpf(depths[j],depths[j+right],fposmod(v.x,1.0)),fposmod(v.y,1.0))

func depth_texture():
	make_depths()
	return ImageTexture.create_from_image(Image.create_from_data(576,384,false,Image.FORMAT_RF,depths.to_byte_array()))
