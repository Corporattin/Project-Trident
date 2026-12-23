"""Shared low-poly geometry for Blender background exports."""
import bpy as b, math, os
from mathutils import Vector
def mat(name,code):
    m=b.data.materials.new(name)
    m.diffuse_color=(*[(int(code[k:k+2],16)/255)**2.2 for k in (0,2,4)],1)
    m.use_nodes=True
    m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=m.diffuse_color
    return m
white=mat('White enamel','e5ebed')
metal=mat('Light grey','acbecb')
blue=mat('Blue','163e7b')
red=mat('Vermilion','ef3e22')
black=mat('Funnel','18252e')
glaze=mat('Smoked glass','143548')
deck=mat('Flight grey','425463')
gold=mat('Safety','f9bc38')
def mesh(name,v,f,m):
    data=b.data.meshes.new(name);data.from_pydata(v,[],f)
    obj=b.data.objects.new(name,data)
    b.context.collection.objects.link(obj); data.materials.append(m)
    return obj
def cube(x,y,z,l,w,h,m=white,t=1):
    return mesh('Deckhouse',[(x+a*l*k/2,y+c*w*k/2,z+i*h) for i,k in enumerate([1,t]) for a,c in [(-1,-1),(1,-1),(1,1),(-1,1)]],[(3,2,1,0),(4,5,6,7)]+[(i,(i+1)%4,4+(i+1)%4,i+4) for i in range(4)],m)
def beam(a,b1,r,m=white):
    d=Vector(b1)-Vector(a)
    b.ops.mesh.primitive_cylinder_add(vertices=8,radius=r,depth=d.length,location=Vector(a)+d*.5)
    o=b.context.object; o.rotation_euler=d.to_track_quat('Z','Y').to_euler()
    o.data.materials.append(m)
def globe(x,y,z,r,m):
    b.ops.mesh.primitive_uv_sphere_add(segments=14,ring_count=9,radius=r,location=(x,y,z))
    b.context.object.data.materials.append(m)

def export(file):
    # Merge details by material for lower draw counts.
    for m in list(b.data.materials):
        group=[o for o in b.context.scene.objects if o.type=='MESH' and o.active_material==m]
        if not group: continue
        b.ops.object.select_all(action='DESELECT')
        for ob in group: ob.select_set(True)
        b.context.view_layer.objects.active=group[0]
        if len(group)>1: b.ops.object.join()
    b.ops.export_scene.gltf(filepath=os.path.abspath(file),export_format='GLB')
