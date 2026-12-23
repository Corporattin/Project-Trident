extends RefCounted

# Local +X points forward. Dimensions in metres for the seven surface classes.
const LENGTH = [96.,88.,18.,22.,62.,42.,50.,26.]
const PAINT = ["84392e","22384c","126675","d7d9dc","913e32","dad7ce","576574"]

static func plating(parent, length, beam, low, high, color):
	var st = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var ring = [Vector2(-.5,-.38),Vector2(-.41,-.5),Vector2(.26,-.5),Vector2(.4,-.31),Vector2(.5,0),Vector2(.4,.31),Vector2(.26,.5),Vector2(-.41,.5),Vector2(-.5,.38)]
	for j in ring.size():
		var a = ring[j]
		var b = ring[(j+1)%ring.size()]
		var u = Vector3(a.x*length,high,a.y*beam)
		var v = Vector3(b.x*length,high,b.y*beam)
		var drop = Vector3.DOWN*(high-low)
		for pt in [u,v,v+drop,u,v+drop,u+drop,u,Vector3.UP*high,v]:
			st.add_vertex(pt)
	st.generate_normals()
	var skin = MeshInstance3D.new()
	skin.mesh = st.commit()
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
	var x = l*(-.33 if cargo else .04)
	var white = "bcc2c3"
	var glass = "142833"
	var deck = Vector3(x,d,0)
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
	if kind in [0,4]:
		var paint = ["176572","92442e","b48244","455770","873332","768787","263e48"]
		for bay in 4:
			for row in 4:
				for tier in (3 if kind==0 and bay!=3 else 2):
					ocean.part(ship,Vector3(l*(bay*.145-.166),d+.15+w*.16*(tier+.5),w*.19*(row-1.5)),Vector3(l*.14,w*.155,w*.18),paint[(bay*3+row*2+tier)%7])
	elif kind==1:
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
