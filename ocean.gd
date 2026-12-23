extends Node2D
var view = SubViewport.new()
var cam = Camera3D.new()
var model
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
	var water = MeshInstance3D.new()
	water.mesh = PlaneMesh.new()
	water.mesh.size = Vector2(3600,3600)
	water.mesh.subdivide_width = 500
	water.mesh.subdivide_depth = 500
	sea.shader = load("res://sea.gdshader")
	water.material_override = sea
	view.add_child(water)
	view.add_child(cam)
	cam.fov = 36
	cam.far = 4000
	var sun = DirectionalLight3D.new()
	view.add_child(sun)
	sun.rotation_degrees = Vector3(-32,-50,0)
	sun.light_color = Color("ffbaac")
	sun.light_energy = 1.3
	var env = Environment.new()
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("91baff")
	env.ambient_light_energy = 0.65
	cam.environment = env
	var panel = TextureRect.new()
	panel.texture = view.get_texture()
	add_child(panel)
	model.add_child(heli)
	part(heli,Vector3.ZERO,Vector3(7,2.3,2.5),"91a1af")
	part(heli,Vector3(-2.4,-1.2,0),Vector3(.55,.65,.45),"111222")
	part(heli,Vector3(0,1.23,0),Vector3(4,.56,2.1),"667588")
	part(heli,Vector3(-9,1,.25),Vector3(.16,2.8,.12),"101827").rotation.z = .55
	part(heli,Vector3(3.5,.15,0),Vector3(2,1.7,2.2),"162943")
	part(heli,Vector3(-6,.3,0),Vector3(7,.7,.7),"919aaa")
	part(heli,Vector3(-9,1.35,0),Vector3(.9,2.6,.3),"8897ac")
	part(heli,Vector3(0,1.5,0),Vector3(.4,1,.4),"172030")
	part(heli,Vector3(-7,1,0),Vector3(1,.16,4),"56617a")
	for side in [-1,1]:
		part(heli,Vector3(1,.3,side*1.26),Vector3(2.8,.84,.1),"122139")
		part(heli,Vector3(2,-1.18,side*1.16),Vector3(.55,.6,.4),"111222")
		part(heli,Vector3(-9,1.9,side*.16),Vector3(.5,.45,.08),"ff5432")
	heli.add_child(rotor)
	rotor.position.y = 2
	for i in 2:
		part(rotor,Vector3.ZERO,Vector3(15,.09,.32),"182039").rotation.y = i*PI/2

func update_scene(t,dt,flying,menu):
	sea.set_shader_parameter("clock",t)
	sky.set_shader_parameter("clock",t)
	model.rotation.x = sin(t*.94)*.018
	model.position.y = sin(t*1.2)*.18
	lift = move_toward(lift,1.0 if flying else 0.0,dt*.45)
	heli.position = Vector3(-60+lift*lift*55,6.65+lift*34,34*lift)
	rotor.rotation.y += dt*(28 if lift>0 else 0)
	var angle = yaw + course + (sin(t*.16)*.19 if menu else 0.0)
	var focus = Vector3(0,11,0)
	var radius = 211.0 if menu else distance
	if menu:
		angle = -.56 + sin(t*.16)*.19
	focus += Vector3(cos(angle),0,-sin(angle))*radius*(-.174 if menu else .132)
	var tilt = .202 if menu else pitch
	if follow and not menu:
		focus = heli.global_position + Vector3(cos(angle),0,-sin(angle))*8
		radius = 37
		tilt = maxf(.16,pitch)
	cam.position = focus+radius*Vector3(sin(angle)*cos(tilt),sin(tilt),cos(angle)*cos(tilt))
	cam.look_at(focus)
	sky.set_shader_parameter("horizon",.5-tan(tilt)/.65)




