extends Node2D
var view = SubViewport.new()
var cam = Camera3D.new()
var model
var water = MeshInstance3D.new()
var sea = ShaderMaterial.new()
var sky = ShaderMaterial.new()
var course = 0.0
var yaw = -0.56
var pitch = 0.22
var distance = 232.0
var follow = false
var heli = Node3D.new()
var rotor = Node3D.new()
var lift = 0.0
var cutter = false
var rain = 0.0
var ddg
var wmec
var seahawk
var dolphin
func equip(is_cutter):
	if is_cutter==cutter: return
	cutter = is_cutter
	if not wmec:
		var doc = GLTFDocument.new()
		var data = GLTFState.new()
		if doc.append_from_file("res://thetis.glb",data)!=OK: return
		wmec = doc.generate_scene(data)
		view.add_child(wmec)
		finish_ship(wmec)
	ddg.visible = not cutter
	wmec.visible = cutter
	model = wmec if cutter else ddg
	heli.reparent(model,false)
	heli.scale = Vector3.ONE*(.92 if cutter else 1.0)
	seahawk.visible = not cutter
	dolphin.visible = cutter
	rotor.scale = Vector3.ONE*(.81 if cutter else 1.0)
	sea.set_shader_parameter("size_ratio",.54 if cutter else 1.0)


func finish_ship(ship):
	for piece in ship.find_children("*","MeshInstance3D",true,false):
		for i in piece.mesh.get_surface_count():
			var base = piece.mesh.surface_get_material(i)
			if not base or base.resource_name not in ["Haze","White enamel","Bridge glazing","Smoked glass"]: continue
			var finish = ShaderMaterial.new()
			finish.shader = preload("res://marine_finish.gdshader")
			finish.set_shader_parameter("glazing",base.resource_name in ["Bridge glazing","Smoked glass"])
			finish.set_shader_parameter("paint",base.albedo_color.darkened(.1) if base.resource_name=="White enamel" else base.albedo_color)
			piece.set_surface_override_material(i,finish)

func part(parent,pos,size,col):
	var piece = MeshInstance3D.new()
	piece.mesh = BoxMesh.new()
	piece.mesh.size = size
	var mat = StandardMaterial3D.new()
	mat.albedo_color = Color(col)
	piece.material_override = mat
	piece.position = pos
	parent.add_child(piece)
	return piece

func _ready():
	var bg = ColorRect.new()
	bg.size = Vector2(1280,800)
	sky.shader = load("res://sky.gdshader")
	bg.material = sky
	add_child(bg)
	view.size = Vector2i(1280,800)
	view.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	view.transparent_bg = true
	view.msaa_3d = Viewport.MSAA_2X
	add_child(view)
	var doc = GLTFDocument.new()
	var data = GLTFState.new()
	if doc.append_from_file("res://gravely.glb",data) == OK:
		model = doc.generate_scene(data)
		view.add_child(model)
		ddg = model
		finish_ship(ddg)
	water.mesh = PlaneMesh.new()
	water.mesh.size = Vector2(1800,1800)
	water.mesh.subdivide_width = 500
	water.mesh.subdivide_depth = 500
	sea.shader = load("res://sea.gdshader")
	water.custom_aabb = AABB(Vector3(-26100,-6,-26100),Vector3(52200,12,52200))
	water.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	water.material_override = sea
	view.add_child(water)
	view.add_child(cam)
	cam.fov = 36
	cam.near = .5
	cam.far = 36000
	var sun = DirectionalLight3D.new()
	view.add_child(sun)
	sun.rotation_degrees = Vector3(-32,-50,0)
	sun.light_color = Color("fff2d9")
	sun.shadow_enabled = true
	sun.directional_shadow_max_distance = 840
	sun.directional_shadow_split_1 = .075
	sun.directional_shadow_split_2 = .31
	sun.directional_shadow_split_3 = .56
	sun.directional_shadow_blend_splits = true
	sun.shadow_normal_bias = .85
	sun.shadow_bias = .12
	sun.light_energy = .81
	var env = Environment.new()
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("a0c1e3")
	env.ambient_light_energy = 0.46
	cam.environment = env
	var panel = TextureRect.new()
	panel.texture = view.get_texture()
	add_child(panel)
	model.add_child(heli)
	seahawk = load_airframe("seahawk")
	dolphin = load_airframe("dolphin")
	dolphin.hide()
	heli.add_child(rotor)
	rotor.position.y = 2.06
	for i in 4:
		var blade = Node3D.new()
		rotor.add_child(blade)
		blade.rotation.y = i*PI/2
		part(blade,Vector3(3.87,0,0),Vector3(7.72,.059,.358),"19273a")
		part(blade,Vector3(7.86,0,0),Vector3(.28,.065,.36),"ffbc4c")

func load_airframe(id):
	var gltf = GLTFDocument.new()
	var state = GLTFState.new()
	var status = gltf.append_from_file("res://"+id+".glb",state)
	assert(status==OK)
	var body = gltf.generate_scene(state)
	heli.add_child(body)
	return body

var wave_origin = Vector2.ZERO
var wave_angle = 0.
func update_scene(t,dt,flying,menu):
	sea.set_shader_parameter("wave_origin",wave_origin)
	sea.set_shader_parameter("wave_axis",Vector2.from_angle(wave_angle))
	sea.set_shader_parameter("clock",t)
	sky.set_shader_parameter("clock",t)
	sea.set_shader_parameter("rain",rain)
	sky.set_shader_parameter("rain",rain)
	var half_length = 35.0 if cutter else 68.0
	var beam = 5.0 if cutter else 9.0
	var response = .92 if cutter else .76
	model.rotation.x = response*atan2(swell(0,-beam,t)-swell(0,beam,t),2*beam)
	model.rotation.z = response*atan2(swell(half_length,0,t)-swell(-half_length,0,t),2*half_length)
	model.position.y = response*(swell(0,0,t)*.5+.25*(swell(-half_length,0,t)+swell(half_length,0,t)))
	lift = move_toward(lift,1.0 if flying else 0.0,dt*.45)
	heli.position = Vector3(-60+lift*lift*55,6.65+lift*34,34*lift)
	if cutter:
		heli.position = Vector3(-30+lift*lift*30,4.9+lift*22,25*lift)
	rotor.rotation.y += dt*(28 if lift>0 else 0)
	var angle = yaw + course + (sin(t*.16)*.19 if menu else 0.0)
	var focus = Vector3(0,11,0)
	var radius = 211.0 if menu else distance
	if menu:
		angle = -.56 + sin(t*.16)*.19
	focus += Vector3(cos(angle),0,-sin(angle))*radius*(-.174 if menu else .132)
	var tilt = .202 if menu else pitch
	if cutter:
		radius *= .60
		focus *= .6
	if follow and not menu:
		focus = heli.global_position + Vector3(cos(angle),0,-sin(angle))*8
		radius = 34
		tilt = maxf(.16,pitch)
	cam.position = focus+radius*Vector3(sin(angle)*cos(tilt),sin(tilt),cos(angle)*cos(tilt))
	cam.look_at(focus)
	sky.set_shader_parameter("horizon",.5-tan(tilt)/.65)

# Same phases as sea.gdshader. Coordinates are in metres east and south.
func swell(x,z,t):
	var q = wave_origin+Vector2(x,z).rotated(wave_angle)
	var long_wave = q.dot(Vector2(.032,.018))+t*.63
	return (1.+rain*.86)*(1.12*sin(long_wave)-.13*cos(2.*long_wave)
		+.66*sin(q.dot(Vector2(.014,-.021))+t*.5)
		+.52*sin(q.dot(Vector2(-.022,.083))-t*.94)
		+.21*sin(q.dot(Vector2(.146,-.087))+t*1.29))
