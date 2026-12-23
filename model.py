import bpy as b,math
b.ops.wm.read_factory_settings(use_empty=True)
def mat(name,rgb):
 m=b.data.materials.new(name);m.diffuse_color=(*rgb,1);m.use_nodes=True;m.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value=(*rgb,1);return m
grey=mat('Haze',(.36,.44,.5));deck=mat('Deck',(.12,.16,.19));dark=mat('Glass',(.015,.04,.06));white=mat('Line',(.85,.87,.88))
def mesh(name,v,f,m):
 d=b.data.meshes.new(name);d.from_pydata(v,[],f);o=b.data.objects.new(name,d);b.context.collection.objects.link(o);d.materials.append(m)
def block(x,y,z,l,w,h,m=grey,t=1):
 mesh('Structure',[(x+a*l*k/2,y+c*w*k/2,z+i*h) for i,k in enumerate([1,t]) for a,c in [(-1,-1),(1,-1),(1,1),(-1,1)]],[(3,2,1,0),(4,5,6,7)]+[(i,(i+1)%4,(i+1)%4+4,i+4) for i in range(4)],m)
p=[(-77,8),(-43,10),(29,10),(51,8),(67,5),(78,0),(67,-5),(51,-8),(29,-10),(-43,-10),(-77,-8)]
v=[(x*k,y*k,z) for z,k in [(-2,.92),(5,1)] for x,y in p]
mesh('Hull',v,[(i,i+11,(i+1)%11+11,(i+1)%11) for i in range(11)],grey)
mesh('Deck',v[11:],[tuple(reversed(range(11)))],deck)
block(-29,0,5,28,18,7,t=.94)
for s in [-1,1]:
 block(-43,s*4.3,5,1,7,5,deck)
 block(-58,s*7.4,5.04,33,.22,.05,white)
 for x in range(13,32,2):block(x,8*s,16,1.6,.4,1,dark)
for i in range(64):
 a=i*math.pi/32
 block(-60+6*math.cos(a),6*math.sin(a),5.08,.45,.45,.05,white)
for x in [-9,7]:
 block(x,0,5,11,13,12,t=.69);block(x,0,17,8,9,1.5,dark)
block(23,0,5,26,19,11,t=.82);block(23,0,16,21,16,2,t=1.05)
block(33.6,0,16,.5,14,1,dark)
block(18,0,18,5,6,15,t=.14)
for z in [23,27,31]:block(18,0,z,2,36-z,.5,deck)
for x,z,n in [(44,5,4),(-26,12,8)]:
 for i in range(n):
  for j in range(8):block(x+i*1.2,j*1.2-4.2,z,1,1,.22,deck)
block(59,0,5,6,5,3,t=.65);block(65,0,7,10,.44,.44,deck)
for x in [-9,7]:
 for s in [-1,1]:
  for z in [12,13,14,15]:block(x,s*(6.6-(z-5)*.16),z,6,.22,.42,deck)
 for u in [-2,2]:block(x+u,0,18.5,3,6,.5,dark)
for y in [-4,4]:
 block(18,y,23,.2,.2,6,deck)
 block(25,y,18,.25,.25,4,deck)
for x in [-39,-17,12,33]:
 block(x,0,12 if x<0 else 18,1.5,1.5,4 if x<0 else 2)
 b.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=1.45,location=(x,0,16 if x<0 else 20))
 b.context.object.data.materials.append(white)
for s in [-1,1]:
 for x in range(-75,-43,3):block(x,s*7.85,5,.09,.09,.8,grey)
 block(-60,s*7.85,5.8,32,.08,.08,grey)
 for x in range(-39,-15,3):block(x,s*8.98,7,.9,.24,.6,dark)
block(18,0,33,.18,.18,6,deck)
block(18,0,36,.24,5,.35,grey)
b.ops.export_scene.gltf(filepath=b.path.abspath('//gravely.glb') if b.data.filepath else __import__('os').path.abspath('gravely.glb'),export_format='GLB')



