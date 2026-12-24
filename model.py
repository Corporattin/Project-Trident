import bpy as b,math
b.ops.wm.read_factory_settings(use_empty=True)
def mat(name,rgb):
 m=b.data.materials.new(name);m.diffuse_color=(*rgb,1);m.use_nodes=True;m.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value=(*rgb,1);return m
grey=mat('Haze',(.36,.44,.5));deck=mat('Deck',(.12,.16,.19));dark=mat('Glass',(.015,.04,.06));white=mat('Line',(.85,.87,.88))
def mesh(name,v,f,m):
 d=b.data.meshes.new(name);d.from_pydata(v,[],f);o=b.data.objects.new(name,d);b.context.collection.objects.link(o);d.materials.append(m)
def block(x,y,z,l,w,h,m=grey,t=1):
 mesh('Structure',[(x+a*l*k/2,y+c*w*k/2,z+i*h) for i,k in enumerate([1,t]) for a,c in [(-1,-1),(1,-1),(1,1),(-1,1)]],[(3,2,1,0),(4,5,6,7)]+[(i,(i+1)%4,(i+1)%4+4,i+4) for i in range(4)],m)
p=[(-77,8),(-43,9),(29,9),(51,7.8),(67,4.3),(78.29,0),(67,-4.3),(51,-7.8),(29,-9),(-43,-9),(-77,-8)]
v=[(x*k,y*k,z) for z,k in [(-2,.91),(5,1)] for x,y in p]
mesh('Hull',v,[(i,i+11,(i+1)%11+11,(i+1)%11) for i in range(11)],grey)
mesh('Deck',v[11:],[tuple(reversed(range(11)))],deck)
block(-29,0,5,28,18,7,t=.94)
for s in [-1,1]:
 block(-43,s*4.3,5,1,7,5,deck)
 block(-58,s*7.4,5.04,33,.22,.05,white)
 for x in range(13,32,2):block(x,8.25*s,16.35,1.6,.42,.92,dark)
for i in range(64):
 a=i*math.pi/32
 block(-60+6*math.cos(a),6*math.sin(a),5.08,.45,.45,.05,white)
for x in [-9,7]:
 block(x,0,5,11,13,12,t=.69);block(x,0,17,8,9,1.5,dark)
# Six-sided forward deckhouse with raked corner faces.
outline=[(10,-8.9),(30,-8.9),(36,-3),(36,3),(30,8.9),(10,8.9)]
mesh("Deckhouse",[(23+(x-23)*k,y*k,z) for z,k in [(5,1),(16,.82)] for x,y in outline],
     [tuple(reversed(range(6))),tuple(range(6,12))]+[(i,(i+1)%6,(i+1)%6+6,i+6) for i in range(6)],grey)
block(23,0,16,21,16,2,t=1.05)
for i in range(-5,6):block(33.65,i*1.32,16.35,.5,1.17,.92,dark)
block(18,0,18,4,5,14,t=.14)
for z in [23,27,31]:block(18,0,z,2,36-z,.5,deck)
for x,z,n in [(44,5,4),(-26,12,8)]:
 for i in range(n):
  for j in range(8):block(x+i*1.2,j*1.2-4.2,z,1,1,.22,deck)
block(59,0,5,6,5,3,t=.65);
for x in [-9,7]:
 for s in [-1,1]:
  for z in [12,13,14,15]:block(x,s*(6.6-(z-5)*.16),z,6,.22,.42,deck)
 for u in [-2,2]:block(x+u,0,18.5,3,6,.5,dark)
for y in [-4,4]:
 block(18,y,23,.2,.2,6,deck)
 block(25,y,18,.25,.25,4,deck)
for x in [-39,-17,12,33]:
 block(x,0,12 if x<0 else 18,1.5,1.5,4 if x<0 else 2)
 b.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=1.14,location=(x,0,16 if x<0 else 20))
 b.context.object.data.materials.append(white)
for s in [-1,1]:
 for x in range(-75,-43,3):block(x,s*7.85,5,.09,.09,.8,grey)
 block(-60,s*7.85,5.8,32,.08,.08,grey)
 for x in range(-39,-23,3):block(x,s*8.98,7,.9,.24,.6,dark)
block(18,0,32,.18,.18,6,deck)
block(18,0,36,.24,5,.35,grey)
# Original visual reconstruction. Reference limits in docs/Gravely.md.
from mathutils import Vector
from math import sin, cos, tau
steel=mat("Machined steel",(.18,.235,.26))
rim=mat("Edge trim",(.52,.59,.61))
amber=mat("Safety ochre",(.98,.42,.046))
panel=mat("Array face",(.245,.30,.325))
red=mat("Rescue red",(.89,.09,.02))
def rod(start,end,r,m=steel,n=8):
 a,c=Vector(start),Vector(end)
 axis=(c-a).normalized()
 u=axis.orthogonal().normalized()*r
 v=axis.cross(u)
 verts=[p+u*cos(tau*i/n)+v*sin(tau*i/n) for p in (a,c) for i in range(n)]
 faces=[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)]
 mesh('Tube',verts,faces+[tuple(reversed(range(n))),tuple(range(n,n*2))],m)

def guard(a,c,height=.88):
 a,c=Vector(a),Vector(c)
 count=math.ceil((c-a).length/2.65)
 for i in range(count+1):
  pt=a.lerp(c,i/count)
  rod(pt,pt+Vector((0,0,height)),.047,rim,5)
 for z in [height*.48,height]:
  up=Vector((0,0,z))
  rod(a+up,c+up,.033,rim,5)

# Hull, foredeck fittings, bridge wings and hangar doors.
rod((59,0,5),(59,0,5.54),3.18,steel,24)
rod((60,0,7.1),(68,0,7.9),.23,steel)
rod((68,0,7.9),(70,0,8.1),.16,dark)
for side in (-1,1):
 for (x,y),(xx,yy) in zip(p[:5],p[1:6]):
  guard((x,y*side,5),(xx,yy*side,5))
  rod((x,y*side,4.86),(xx,yy*side,4.86),.115,steel)
  rod((x*.943,y*side*.943,.57),(xx*.943,yy*side*.943,.57),.28,dark)
 for x,y in [(66,2),(54,6),(41,6),(-71,6)]:
  block(x,side*y,5,.95,.63,.12,steel)
  for dx in [-.29,.29]:rod((x+dx,side*y,5),(x+dx,side*y,5.48),.145,dark)
 for i in range(16):
  block(-43.55,side*4.3,5.16+i*.287,.12,6.56,.22,steel)
 block(-43.4,side*4.3,10.1,.56,7,.26,rim)
 for x in [-42,-36,-30,-25,-17]:
  block(x,side*8.83,8.7,1.85,.29,.94,steel)
  for z in [8.92,9.18,9.44]:block(x,side*9, z,1.72,.1,.075,dark)
 guard((-42,side*8.26,12),(-16,side*8.26,12))
 block(23,side*8,15.77,22,1.45,.25,steel)
 guard((12,side*8.57,16),(34,side*8.57,16))
 block(23,side*8.16,17.94,22,.76,.17,rim)
 # Chamfered radar panels and surrounding lip.
 normal=Vector((.69,.7*side,.18)).normalized()
 center=Vector((31.96,5.33*side,11.4))
 for rad,offset,m in [(2.92,.19,steel),(2.67,.24,panel)]:
  rod(center-normal*.32,center+normal*offset,rad,m,8)
 for x,y,z in [(-21,8.91,8.45)]:
  for rad,offset,m in [(2.74,.07,steel),(2.52,.14,panel)]:
   rod((x,y*side,z),(x,(y+offset)*side,z),rad,m,8)
 for x in [-9,7]:
  for dx in [-3.8,3.8]:
   rod((x+dx,side*5.78,5),(x+dx,side*4.54,16.8),.16,rim)
  for y in [1.65,3.4]:
   rod((x,side*y,18.45),(x,side*y,19.64),.83,steel,12)
   rod((x,side*y,19.64),(x,side*y,19.69),.69,dark,12)
 # Bridge wing supports and foredeck access.
 for x in [29,32,33.5]:
  rod((x,side*7.98,15.81),(min(x,30),side*6.1,13.2),.112,steel)
 for x in [38,40]:
  block(x,side*4,5,1.45,1.12,.72,steel)
  block(x,side*4,5.72,1.52,1.17,.1,rim)
 # Boat cradle, inflatable collar and console.
 block(-1,side*7,5,8,2,.6,steel)
 for y in [6.25,7.85]:rod((-4.7,side*y,6),(2.6,side*y,6),.34,dark)
 block(-1,side*7,5.6,7,1.5,.4,grey)
 block(-1,side*7,6,1.1,1.1,1.15,amber)
 for z in [23,27,31]:
  span=(36-z)*.5
  rod((18,0,z-3),(18,side*span,z),.105)
  rod((18,side*span,z),(18,side*span,z+2.35),.061,dark)
  guard((17,side*span,z+.5),(19,side*span,z+.5),.64)
 for y in [1.6,3.2,5]:
  rod((28,side*y,18),(28,side*y,22+y*.52),.065,steel)
 for x in [-40,-32,-26,14,27]:
  rod((x,side*8.55,6.6),(x,side*8.95,6.6),.38,red,12)
  rod((x,side*8.95,6.6),(x,side*9,6.6),.23,grey,12)
for z in [7.3,10.5,13.7]:
 block(36-(z-5)*.213,0,z,.23,3.6,.25,steel)
for z in [20,24,28,32]:
 block(18,0,z,3.1,4.2,.24,steel)
for x in [12,34]:
 guard((x,-8,18),(x,8,18))
for y in [-6,6]:
 block(-59,y,5.04,26,.14,.04,amber)
for x in range(-74,-44,3):block(x,0,5.04,1.55,.17,.04,white)
# Batch by material to keep runtime node and draw counts small.
b.ops.object.select_all(action='SELECT')
b.context.view_layer.objects.active=b.context.scene.objects[0]
b.ops.object.join()
ship=b.context.object
ship.name='Gravely'
assert abs(ship.dimensions.x-155.29)<.35 and abs(ship.dimensions.y-18)<.35
print("Gravely bounds", ship.dimensions[:],len(ship.data.polygons))
b.ops.export_scene.gltf(filepath=b.path.abspath('//gravely.glb') if b.data.filepath else __import__('os').path.abspath('gravely.glb'),export_format='GLB')
