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
	spectrum = Image.load_from_file("res://living/spectrum.png")
	if spectrum and spectrum.get_size()==Vector2i(1176,784):
		sea.set_shader_parameter("spectrum",ImageTexture.create_from_image(spectrum))
		sea.set_shader_parameter("spectral",true)
	else:
		spectrum = null
	water.custom_aabb = AABB(Vector3(-26100,-9,-26100),Vector3(52200,18,52200))
	water.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	water.material_override = sea
	view.add_child(water)
	make_spray()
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
	# The transparent viewport has already multiplied edge coverage into its color.
	var composite = CanvasItemMaterial.new()
	composite.blend_mode = CanvasItemMaterial.BLEND_MODE_PREMULT_ALPHA
	panel.material = composite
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

var traffic_spray = []
var spray = MultiMeshInstance3D.new()
var mist_material = ShaderMaterial.new()

func make_spray():
	var batch = MultiMesh.new()
	batch.transform_format = MultiMesh.TRANSFORM_3D
	batch.mesh = QuadMesh.new()
	batch.instance_count = 180
	for j in batch.instance_count:
		batch.set_instance_transform(j,Transform3D.IDENTITY)
	spray.multimesh = batch
	spray.custom_aabb = AABB(Vector3(-32,-5,-24),Vector3(42,16,48))
	spray.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	mist_material.shader = load("res://living/spray.gdshader")
	# Blend after the translucent sea.
	mist_material.render_priority = 1
	spray.material_override = mist_material
	spray.visible = false
	view.add_child(spray)
	for i in 6:
		var plume = spray.duplicate()
		plume.material_override = mist_material.duplicate()
		view.add_child(plume)
		traffic_spray.append(plume)

func passing_spray(frames,sizes,t,light,scope):
	for i in traffic_spray.size():
		var plume = traffic_spray[i]
		var entry = frames[i]
		var center = Vector2(entry.x,entry.y)
		var length_m = sizes[i].x
		var speed = sizes[i].y
		plume.visible = speed>2. and (i==0 if scope else center.length()<1200.)
		if not plume.visible: continue
		var axis = Vector2(entry.z,entry.w)
		var nose = center+axis*length_m*.46
		var height = swell(nose.x,nose.y,t)
		plume.position = Vector3(nose.x,height+.12, nose.y)
		plume.rotation.y = -axis.angle()
		var mat = plume.material_override
		mat.set_shader_parameter("clock",t+float(i)*1.71)
		mat.set_shader_parameter("scale_m",clampf(length_m/126.,.21,1.))
		mat.set_shader_parameter("intensity",smoothstep(2.,14.,speed)*(.92+.16*rain))
		mat.set_shader_parameter("light",.2+.8*light)

var bow_impact = 0.
func bow_spray(t,speed,light):
	var ratio = .54 if cutter else 1.
	var bow = 73.*ratio
	var height = swell(bow,0,t)
	var impact = clampf(height-model.position.y-model.rotation.z*bow,-1.,1.)
	bow_impact = impact
	var force = smoothstep(3.,24.,speed)*(.75+.24*impact+.21*rain)
	spray.visible = force>.01 and cam.position.length()<850.
	if not spray.visible: return
	spray.position = Vector3(bow,height+.15,0)
	mist_material.set_shader_parameter("clock",t)
	mist_material.set_shader_parameter("scale_m",ratio)
	mist_material.set_shader_parameter("intensity",force)
	mist_material.set_shader_parameter("light",.2+.8*light)

var wind = preload("res://living/wind_sea.gd").new()
var spectrum: Image

# Frame tiles have wrapped one-texel borders. Match hardware linear filtering.
func tile_height(grid:Vector2,frame:int):
	var cell = Vector2i(grid)+Vector2i(frame%12*98+1,floori(frame/12.)*98+1)
	var f = grid-grid.floor()
	var a = lerpf(spectrum.get_pixelv(cell).r,spectrum.get_pixelv(cell+Vector2i.RIGHT).r,f.x)
	cell.y+=1
	var b = lerpf(spectrum.get_pixelv(cell).r,spectrum.get_pixelv(cell+Vector2i.RIGHT).r,f.x)
	return (lerpf(a,b,f.y)-.5)*5.

func spectral_height(q,t):
	if not spectrum: return 0.
	# Small negative coordinates can round to exactly 96 on float32.
	var grid = (q*.25).posmod(96.).posmod(96.)
	var frame = fposmod(t*4.,96.)
	var i = floori(frame)
	return lerpf(tile_height(grid,i),tile_height(grid,(i+1)%96),frame-i)

# Shared visual sea state. Weather at the camera only controls sky and light.
var shelter = 0.
var roughness_factor = 0.
var wave_gain = 1.
var chop_gain = 1.
var poses = {}
var previewing = false

var helm_heel = 0.
var turn_demand = 0.

func reset_motion():
	helm_heel = 0.
	turn_demand = 0.
	poses.clear()
	shelter = 0.
	roughness_factor = 0.

func conditions(protection,storm,dt,preview):
	if previewing!=preview:
		previewing = preview
		reset_motion()
	var blend = 1. if poses.is_empty() else 1.-exp(-dt*.72)
	shelter = lerpf(shelter,protection,blend)
	roughness_factor = lerpf(roughness_factor,storm,blend)
	wave_gain = (1.-.63*shelter)*(1.+.75*roughness_factor)
	chop_gain = (1.-.47*shelter)*(1.+.35*roughness_factor)
	sea.set_shader_parameter("wave_gain",wave_gain)
	sea.set_shader_parameter("chop_gain",chop_gain)

# Closed-form critically damped spring. Target and state are heave, roll, pitch.
func ride(node,target:Vector3,length_m:float,dt:float):
	var state = poses.get(node,[target,Vector3.ZERO])
	var frequency = lerpf(8.0,3.8,smoothstep(15.,155.,length_m))
	var step = clampf(dt,0.,.25)
	var error = state[0]-target
	var impulse = state[1]+error*frequency
	var decay = exp(-frequency*step)
	var pose = target+(error+impulse*step)*decay
	var velocity = (state[1]-impulse*frequency*step)*decay
	if step==0.: pose = state[0]
	poses[node] = [pose,velocity]
	node.position.y = pose.x
	node.rotation.x = pose.y
	node.rotation.z = pose.z

var wave_origin = Vector2.ZERO
var wave_angle = 0.
func update_scene(t,dt,flying,menu):
	wind.update(t,roughness_factor,sea)
	sea.set_shader_parameter("wave_origin",wave_origin)
	sea.set_shader_parameter("wave_axis",Vector2.from_angle(wave_angle))
	sea.set_shader_parameter("clock",t)
	sky.set_shader_parameter("clock",t)
	sea.set_shader_parameter("rain",rain)
	sky.set_shader_parameter("rain",rain)
	var half_length = 35.0 if cutter else 68.0
	var beam = 5.0 if cutter else 9.0
	var response = .92 if cutter else .76
	var bow = swell(half_length,0,t)
	var stern = swell(-half_length,0,t)
	var roll = atan2(swell(0,-beam,t)-swell(0,beam,t),2*beam)
	var pitch_target = atan2(bow-stern,2*half_length)
	var heave = swell(0,0,t)*.5+.25*(bow+stern)
	ride(model,Vector3(heave,roll,pitch_target)*response,half_length*2.2,dt)
	# Starboard turn raises the starboard rail. Damping lets the hull settle after helm amidships.
	helm_heel = lerpf(helm_heel,turn_demand,1.-exp(-dt*1.75))
	model.rotation.x += helm_heel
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
		radius = 41
		tilt = maxf(.16,pitch)
	cam.position = focus+radius*Vector3(sin(angle)*cos(tilt),sin(tilt),cos(angle)*cos(tilt))
	cam.look_at(focus)
	sky.set_shader_parameter("horizon",.5-tan(tilt)/.65)

# Same phases as sea.gdshader. Coordinates are in metres east and south.
func swell(x,z,t):
	var q = wave_origin+Vector2(x,z).rotated(wave_angle)
	var long_wave = q.dot(Vector2(.032,.018))+t*.63
	return wave_gain*(wind.height(q)+chop_gain*spectral_height(q,t)+.69*sin(long_wave)-.1*cos(2.*long_wave)
		+.66*sin(q.dot(Vector2(.014,-.021))+t*.5)
		+.35*sin(q.dot(Vector2(-.022,.083))-t*.94)
		+.13*sin(q.dot(Vector2(.146,-.087))+t*1.29))
