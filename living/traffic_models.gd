extends RefCounted

# Local +X points forward. Dimensions in metres for the seven surface classes.
const LENGTH = [96.,88.,18.,22.,62.,42.,50.,26.]
const PAINT = ["84392e","22384c","126675","d7d9dc","913e32","dad7ce","576574"]

# Normalized stations. Narrow the keel and lift the forward sheer.
static func station(p,length,beam,height):
	var deck = length*.055
	var level = clampf(height/deck,-.6,1.)
	var fore = smoothstep(.31,.5,p.x)
	var x = p.x-fore*(1.-level)*.049+smoothstep(.4,.5,-p.x)*(1.-level)*.014
	var y = height+fore*deck*.34*maxf(0.,level)
	return Vector3(x*length,y,p.y*beam*(.86+.14*level))

static func strut(ocean,parent,start,end,diameter,color):
	var axis = end-start
	var bar = ocean.part(parent,(start+end)*.5,Vector3(axis.length(),diameter,diameter),color)
	bar.quaternion = Quaternion(Vector3.RIGHT,axis.normalized())

static func plating(parent, length, beam, low, high, color):
	var st = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var ring = [Vector2(-.5,-.38),Vector2(-.41,-.5),Vector2(.26,-.5),Vector2(.4,-.31),Vector2(.5,0),Vector2(.4,.31),Vector2(.26,.5),Vector2(-.41,.5),Vector2(-.5,.38)]
	for j in ring.size():
		var a = ring[j]
		var b = ring[(j+1)%ring.size()]
		var u = station(a,length,beam,high)
		var v = station(b,length,beam,high)
		var keel_a = station(a,length,beam,low)
		var keel_b = station(b,length,beam,low)
		for pt in [u,v,keel_b,u,keel_b,keel_a,u,Vector3.UP*high,v]:
			st.add_vertex(pt)
	st.generate_normals()
	var skin = MeshInstance3D.new()
	skin.mesh = st.commit()
	if low==.35:
		var finish = ShaderMaterial.new()
		finish.shader = preload("res://living/merchant.gdshader")
		finish.set_shader_parameter("paint",Color(color))
		finish.set_shader_parameter("length_m",length)
		finish.set_shader_parameter("freight",length>=60.)
		skin.material_override = finish
	else:
		var mat = StandardMaterial3D.new()
		mat.albedo_color = Color(color)
		mat.cull_mode = BaseMaterial3D.CULL_DISABLED
		skin.material_override = mat
	parent.add_child(skin)

static func build(ocean,ship,kind):
	var l = LENGTH[kind]
	var w = l*.18
	var d = l*.055
	var cargo = kind in [0,1,4]
	plating(ship,l,w,-2.,.35,"392c31")
	plating(ship,l,w,.35,d,PAINT[kind])
	plating(ship,l,w,d,d+.12,"515c61")
	var x = l*(-.33 if cargo else (.17 if kind==2 else .04))
	var white = "bcc2c3"
	var glass = "142833"
	var deck = Vector3(x,d,0)
	if kind==3:
		strut(ocean,ship,deck+Vector3(.01*l,w*.58,0),deck+Vector3(-.07*l,w*.99,0),.12,white)
		ocean.part(ship,deck+Vector3(-.058*l,w*.95,0),Vector3(w*.68,.12,w*.6),"243b4b")
		ocean.part(ship,deck+Vector3(.114*l,w*.12,0),Vector3(.11*l,w*.22,w*.6),white)
		var windshield = ocean.part(ship,deck+Vector3(l*.10,w*.34,0),Vector3(l*.089,w*.12,w*.59),glass)
		windshield.rotation.z = -.55
	elif kind==2:
		for sign_z in [-1.,1.]:
			var crane = Vector3(-l*.32,d+w*.86,w*.36*sign_z)
			var tip = crane+Vector3(-l*.115,w*.53,w*.22*sign_z)
			strut(ocean,ship,crane,tip,.115,"e3a650")
			strut(ocean,ship,tip,Vector3(-l*.06,d,w*.34*sign_z),.036,"52575a")
			ocean.part(ship,deck+Vector3(-l*.34,w*.17,w*.17*sign_z),Vector3(l*.14,w*.31,w*.33),"a3633b")
		strut(ocean,ship,deck+Vector3(0,w*.69,0),deck+Vector3(-w*.3,w*1.53,0),.095,white)
		ocean.part(ship,deck+Vector3(-w*.26,w*1.39,0),Vector3(.13,.1,w*.7),white)
	if cargo:
		# Wheelhouse wings, recessed windows and a capped funnel read from abeam.
		ocean.part(ship,deck+Vector3.UP*w*.425,Vector3(l*.19,w*.04,w*.99),"485c64")
		ocean.part(ship,deck+Vector3(-l*.09,w*.635,0),Vector3(w*.19,w*.11,w*.28),"27373e")
		ocean.part(ship,deck+Vector3(0,w*.98,0),Vector3(.19,w*.29,.19),"283d48")
		for side in [-1,1]:
			ocean.part(ship,deck+Vector3(0,w*.2,side*w*.335),Vector3(l*.13,w*.044,.12),glass)
	elif kind==3:
		ocean.part(ship,deck+Vector3(-.14*l,.15*w,0),Vector3(l*.18,.31*w,.62*w),"e8e3d4")
		ocean.part(ship,deck+Vector3(-.14*l,.32*w,0),Vector3(l*.18,.085*w,.63*w),glass)
	ocean.part(ship,deck+Vector3.UP*w*.24,Vector3(l*.15,w*.48,w*.66),white)
	ocean.part(ship,deck+Vector3.UP*w*.5,Vector3(l*.16,w*.11,w*.86),glass)
	ocean.part(ship,deck+Vector3.UP*w*.57,Vector3(l*.17,w*.04,w*.9),white)
	for side in [-1,1]:
		for i in 5:
			ocean.part(ship,deck+Vector3((i-2)*l*.027,w*.34,side*w*.333),Vector3(l*.016,w*.055,.06),glass)
		for level in [.16,.26]:
			ocean.part(ship,deck+Vector3(0,w*level,w*side*.34),Vector3(l*.153,.09,.18),white)
		ocean.part(ship,Vector3(-.06*l,d+.45,side*w*.49),Vector3(.67*l,.08,.08),white)
		for k in 10:
			ocean.part(ship,Vector3((-.39+k*.073)*l,d+.22,side*w*.49),Vector3(.07,.46,.07),white)
	ocean.part(ship,deck+Vector3.UP*w*.76,Vector3(.26,w*.38,.26),white)
	ocean.part(ship,deck+Vector3.UP*w*.88,Vector3(.23,.24,w*.34),glass)
	if cargo:
		ocean.part(ship,deck+Vector3(-l*.095,w*.31,0),Vector3(w*.24,w*.62,w*.26),"b35631")
		ocean.part(ship,deck+Vector3(-l*.095,w*.62,0),Vector3(w*.25,w*.12,w*.27),glass)
		ocean.part(ship,Vector3(l*.427,d+w*.17,0),Vector3(.22,w*.34,.22),white)
	if kind==4:
		for station in [-.18,.12]:
			var base = Vector3(l*station,d,0)
			ocean.part(ship,base+Vector3.UP*w*.49,Vector3(.76,w*.98,.78),"ce9448")
			var boom = ocean.part(ship,base+Vector3(l*.09,w*.92,0),Vector3(l*.20,.54,.48),"edb757")
			boom.rotation.z = .28
			strut(ocean,ship,base+Vector3(0,w*1.27,0),base+Vector3(l*.18,w*1.075,0),.08,"36434b")
			ocean.part(ship,base+Vector3(0,w*1.1,0),Vector3(.24,w*.39,.23),"d3a157")
	if kind in [0,4]:
		var paint = ["176572","92442e","b48244","455770","873332","768787","263e48"]
		var finishes = {}
		for tint in paint:
			var finish = ShaderMaterial.new()
			finish.shader = preload("res://living/freight.gdshader")
			finish.set_shader_parameter("paint",Color(tint))
			finishes[tint] = finish
		for bay in 4:
			for row in 4:
				for tier in (3 if kind==0 and bay!=3 else 2):
					var container = ocean.part(ship,Vector3(l*(bay*.145-.166),d+.15+w*.16*(tier+.5),w*.19*(row-1.5)),Vector3(l*.14,w*.155,w*.18),paint[(bay*3+row*2+int(tier==2))%7])
					container.material_override = finishes[paint[(bay*3+row*2+int(tier==2))%7]]
	elif kind==1:
		for offset in [-.15,.17]:
			var post = Vector3(l*offset,d+2.,0.)
			ocean.part(ship,post,Vector3(.42,4.,.46),white)
			ocean.part(ship,post+Vector3.UP*2.,Vector3(1.1,.35,1.1),"d48b45")
		ocean.part(ship,Vector3(.075*l,d+2.1,0),Vector3(.65*l,.22,1.35),"bfc2b6")
		for i in 5:
			ocean.part(ship,Vector3(l*(i*.127-.16),d+.6,0),Vector3(l*.1,1.,w*.74),"733e34")
		for side in [-1,1]:
			ocean.part(ship,Vector3(l*.09,d+1.3,side*.9),Vector3(l*.62,.32,.35),white)
	elif kind==2:
		for side in [-1,1]:
			ocean.part(ship,Vector3(-l*.32,d+w*.43,w*side*.36),Vector3(.14,w*.86,.14),"bd8537")
		ocean.part(ship,Vector3(-l*.32,d+w*.86,0),Vector3(.16,.17,w*.84),"bd8537")
	elif kind>=5:
		ocean.part(ship,Vector3(l*.28,d+.6,0),Vector3(2.,1.2,1.6),"7c878b")
		ocean.part(ship,Vector3(l*.32,d+1.,0),Vector3(3.2,.16,.16),glass)
