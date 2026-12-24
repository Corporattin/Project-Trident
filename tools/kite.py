"""Original Kite visual study. Reference dimensions in docs/Kite.md."""
import sys, os
sys.path.insert(0,os.path.dirname(__file__))
from model_parts import *
b.ops.object.select_all(action='SELECT')
b.ops.object.delete(use_global=False)
carbon=mat('Carbon','242e37')
alloy=mat('Anodized','526376')
cyan=mat('Service blue','39dfed')
glass=mat('Lens','075675')
for m in [alloy,glass,metal]:
    node=m.node_tree.nodes['Principled BSDF']
    node.inputs['Metallic'].default_value=.64
    node.inputs['Roughness'].default_value=.18 if m==glass else .35

def case(x,y,z,l,w,h,m,r=.003):
    o=cube(x,y,z,l,w,h,m)
    mod=o.modifiers.new('Edge','BEVEL')
    mod.width=r
    mod.segments=3
    b.context.view_layer.update()
    data=b.data.meshes.new_from_object(o.evaluated_get(b.context.evaluated_depsgraph_get()))
    o.modifiers.clear()
    o.data=data
def rod(a,z,r,m):
    d=Vector(z)-Vector(a)
    b.ops.mesh.primitive_cylinder_add(vertices=24,radius=r,depth=d.length,location=Vector(a)+d*.5)
    o=b.context.object
    o.rotation_euler=d.to_track_quat('Z','Y').to_euler()
    o.data.materials.append(m)
# Top cap, fasteners and ventilation grille.
for s in [-1,1]:
    for i in range(6):
        case(-.085+i*.017,s*.056,.371,.011,.022,.002,black,.0006)
    for x in [-.116,.118]:
        rod((x,s*.054,.369),(x,s*.054,.374),.004,metal)
case(0,0,.211,.31,.171,.151,alloy,.028)
case(0,0,.258,.32,.178,.016,carbon)
case(.005,0,.345,.28,.155,.026,deck,.011)
case(.01,0,.368,.17,.076,.008,metal)
rod((0,0,.37),(0,0,.396),.027,carbon)
rod((0,0,.396),(0,0,.404),.026,white)
for side in [-1,1]:
    y=side*.089
    case(-.07,y,.272,.145,.012,.076,carbon)
    case(-.07,y,.28,.127,.016,.061,deck)
    case(-.096,y,.314,.045,.019,.008,gold)
    case(.08,y,.29,.106,.01,.052,carbon)
    for k in range(8):
        case(.046+k*.01,y,.294,.004,.014,.037,alloy,.001)
    for x in [-.13,.013,.131]:
        rod((x,y,.25),(x,y*1.1,.25),.003,metal)
    rod((.148,side*.047,.316),(.169,side*.047,.316),.023,black)
    rod((.169,side*.047,.316),(.172,side*.047,.316),.016,glass)
    rod((-.186,side*.19,.009),(.186,side*.19,.009),.009,carbon)
    for sign in [-1,1]:
        x=sign*.347
        yy=side*.28255
        a=Vector((sign*.084,side*.067,.24))
        end=Vector((x,yy,.279 if sign>0 else .226))
        rod(a,end,.015,carbon)
        for t,m,r,w in [(.05,deck,.024,.17),(.22,black,.021,.05),(.27,gold,.019,.018),(.79,alloy,.018,.11),(.91,black,.021,.05)]:
            rod(a.lerp(end,t),a.lerp(end,t+w),r,m)
        z=end.z
        for h,d,r,m in [(-.055,.042,.045,carbon),(-.013,.009,.044,cyan if sign>0 else red),(-.004,.048,.046,deck),(.044,.008,.04,metal),(.052,.014,.025,black)]:
            rod((x,yy,z+h),(x,yy,z+h+d),r,m)
        rod((x+sign*.03,yy,z),(sign*.398,yy,z-.095),.007,black)
        rod((sign*.056,side*.063,.218),(sign*.124,side*.19,.012),.011,carbon)
        rod((sign*.112,side*.19,.011),(sign*.154,side*.19,.011),.012,deck)
        case(sign*.125,side*.19,.02,.017,.02,.016,metal)
rod((.09,0,.21),(.09,0,.137),.022,black)
case(.09,0,.141,.071,.123,.025,alloy)
case(.093,0,.059,.092,.102,.078,carbon,.014)
for y,r in [(-.021,.023),(.024,.014)]:
    for x,m,scale in [(.137,metal,1.1),(.143,black,1),(.149,glass,.8)]:
        rod((x,y,.098),(x+.006,y,.098),r*scale,m)
    globe(.156,y,.101,.004,cyan)
export('kite.glb')
