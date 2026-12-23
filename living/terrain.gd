extends MeshInstance3D
# Shoreline and distance-to-coast drive the silhouette. Relief is decorative.
const SCALE = 1852.0
var bathymetry

func generate(map):
	bathymetry = map.depth_texture()
	var vertices = PackedVector3Array()
	var colors = PackedColorArray()
	var indices = PackedInt32Array()
	var noise = FastNoiseLite.new()
	noise.frequency = .042
	noise.fractal_octaves = 4
	var dist = PackedInt32Array()
	dist.resize(289*193)
	for y in 193:
		for x in 289:
			var i = x+289*y
			if map.ras[map.index(Vector2(x,y)*.25)]==4:
				dist[i]=1+mini(dist[i-1] if x else 90,dist[i-289] if y else 90)
	for y in range(192,-1,-1):
		for x in range(288,-1,-1):
			var i = x+289*y
			dist[i] = mini(dist[i],1+mini(dist[i+1] if x<288 else 90,dist[i+289] if y<192 else 90))
	for y in 193:
		for x in 289:
			var i = x+289*y
			var d = dist[i]
			var mountain = absf(noise.get_noise_2d(x,y))
			var h = -maxf(1.2,map.depth_at(Vector2(x,y)*.25)) if d==0 else 3.0+pow(mini(22,d),.95)*(6.5+20.5*mountain)
			vertices.append(Vector3(x*SCALE*.25,h,y*SCALE*.25))
			colors.append(Color("bca384") if d<2 else Color("32655c").lerp(Color("615386"),minf(h/69,1.0)))
			if x<288 and y<192 and (d or h > -110 or dist[i+1] or dist[i+289] or dist[i+290]):
				indices.append_array(PackedInt32Array([i,i+1,i+289,i+1,i+290,i+289]))
	var verts = []
	verts.resize(Mesh.ARRAY_MAX)
	verts[Mesh.ARRAY_VERTEX]=vertices
	verts[Mesh.ARRAY_COLOR]=colors
	verts[Mesh.ARRAY_INDEX]=indices
	var obj = ArrayMesh.new()
	obj.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,verts)
	mesh = obj
	var mat = ShaderMaterial.new()
	mat.shader = load("res://living/shore.gdshader")
	material_override = mat

func locate(pos,course,light,rain):
	rotation.y = course
	position = -(basis*Vector3(pos.x*SCALE,0,pos.y*SCALE))
	material_override.set_shader_parameter("storm",rain)
	material_override.set_shader_parameter("light_level",light)
