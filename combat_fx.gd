extends MultiMeshInstance3D
# One camera-facing batch. All motion is reconstructed from the selected tick.
const LIMIT = 1536
var used = 0
var fires = 0
var bursts = 0
var trails = 0

func _init():
	multimesh = MultiMesh.new()
	multimesh.transform_format = MultiMesh.TRANSFORM_3D
	multimesh.use_colors = true
	multimesh.mesh = QuadMesh.new()
	multimesh.instance_count = LIMIT
	multimesh.visible_instance_count = 0
	cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	custom_aabb = AABB(Vector3(-2200,-400,-2200),Vector3(4400,1200,4400))
	var shader = Shader.new()
	shader.code = """
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, shadows_disabled;
varying vec4 tint;
void vertex(){
	tint = COLOR;
	vec4 center = MODELVIEW_MATRIX[3];
	center.xy += VERTEX.xy * vec2(length(MODEL_MATRIX[0].xyz),length(MODEL_MATRIX[1].xyz));
	POSITION = PROJECTION_MATRIX * center;
}
void fragment(){
	vec2 p = UV*2.0-1.0;
	float r = length(p);
	float edge = r + 0.065*sin(p.x*12.0+p.y*4.0)*sin(p.y*10.0);
	ALBEDO = tint.rgb;
	ALPHA = tint.a * (1.0-smoothstep(0.15,1.0,edge));
}
"""
	material_override = ShaderMaterial.new()
	material_override.shader = shader

func puff(at,width,height,color,opacity):
	if used>=LIMIT or opacity<=.001: return
	multimesh.set_instance_transform(used,Transform3D(Basis.from_scale(Vector3(width,height,1)),at))
	multimesh.set_instance_color(used,Color(color,opacity))
	used += 1

func flame(at,size,phase):
	puff(at,size*3,size*3,Color("ff5117"),.26)
	for i in 5:
		var a = phase+i*2.37
		var tip = at+Vector3(sin(a)*.32,.4+.19*cos(a*3),cos(a)*.24)*size
		puff(tip,size*.8,size*(1.2+.6*sin(a)),Color("ff6414"),.89)
	puff(at+Vector3.UP*size*.23,size,size*1.3,Color("fff1a4"),.98)

func damage(at,hits,tick):
	fires += 1
	var size = 5.+hits*2.
	for i in 23:
		var age = fposmod(tick*.009+i/23.,1.)
		var drift = Vector3(-age*54+sin(i*9.)*age*11,age*88,age*12+cos(i*7.)*age*9)
		var w = size+age*39.
		puff(at+drift,w,w*1.25,Color("252630").lerp(Color("686679"),age),(.65+.1*hits)*(1.-age))
	flame(at,size,tick*.27)
	if hits>1: flame(at+Vector3(5,0,3),size*.7,tick*.41)

func transient(sample,tick,at):
	var elapsed = tick-sample.t
	var a = elapsed/32.
	var drift = Vector3(-8,12,3)*a
	match sample.kind:
		"inbound","exhaust":
			trails += 1
			var friendly = sample.kind=="exhaust"
			var width = (25. if friendly else 7.)+a*13.
			puff(at+drift,width,width,Color("fff5dd") if friendly else Color("aca9a5"),(.49 if friendly else .48)*(1.-a))
		"launch":
			for j in 10:
				var r = Vector3(sin(j*4.),j*.3,cos(j*4.))
				var w = 9.+a*20.
				puff(at+drift+r*(3.+a*11.),w,w,Color("e6d7bd"),.6*(1.-a))
			if elapsed<6: flame(at,10.-elapsed,elapsed)
		"burst","hit":
			bursts += 1
			var hit = sample.kind=="hit"
			var radius = (46. if hit else 31.)*sqrt(a+.02)
			for j in 13:
				var dir = Vector3(sin(j*2.4),sin(j*7.2),cos(j*2.4))
				var pos = at+dir*radius*.45+drift
				puff(pos,radius,radius,Color("433d41") if hit else Color("aaa59f"),.52*(1.-a))
				var spark = at+dir*radius-Vector3.UP*27.*a*a
				puff(spark,3.,4.,Color("ffcf73"),1.-a*1.4)
			puff(at,radius*3.,radius*3.,Color("ff6414"),1.-a*1.8)
			puff(at,radius*1.6,radius*1.6,Color("fff5b9"),1.-a*3.)
			if hit:
				for j in 7:
					var h = 34.*sin(a*PI)
					var spray = at+Vector3((j-3)*a*12,h*.45-8,sin(j)*10.)
					puff(spray,8.,h+1.,Color("d5eef8"),.82*(1.-a))

func render(frame,origin,units):
	used = 0
	fires = 0
	bursts = 0
	trails = 0
	for i in frame.damage.size():
		var d = frame.damage[i]
		for z in 4:
			if d.skin[z]>=100. and d.fire[z]<=0.: continue
			var x = [39.,13.,-10.,-38.][z]
			var h = [7.,16.,19.,10.][z] if i<2 else 10.
			var at = units[i].to_global(Vector3(x,h,3.*d.side))
			if at.y<0.: continue
			puff(at,18.,10.,Color("241c1a"),.91)
			if d.fire[z]>0.: damage(at,clampi(ceili(d.fire[z]/25.),1,3),frame.tick)
	for sample in frame.traces:
		var delta = (sample.p-origin)*1.55
		transient(sample,frame.tick,Vector3(delta.x,sample.y,delta.y))
	multimesh.visible_instance_count = used
