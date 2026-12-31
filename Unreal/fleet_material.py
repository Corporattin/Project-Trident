# Separate material keeps existing voyage checkpoints and close models compatible.
import unreal as u
lib=u.MaterialEditingLibrary
path='/Game/M_TridentFleet'
m=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_TridentFleet','/Game',u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('used_with_instanced_static_meshes', True)
params={'Color':lib.create_material_expression(m,u.MaterialExpressionVertexColor,-1200,-230)}
for i,name in enumerate(['Haze','Loss']):
    v=lib.create_material_expression(m,u.MaterialExpressionVectorParameter,-1200,i*220)
    v.set_editor_property('parameter_name',name)
    params[name]=v
params['DepthCm']=lib.create_material_expression(m,u.MaterialExpressionPixelDepth,-1200,680)
for i,(prop,expr) in enumerate([(u.MaterialProperty.MP_BASE_COLOR,'Color*transmission'),(u.MaterialProperty.MP_EMISSIVE_COLOR,'Haze*(1-transmission)')]):
    custom=lib.create_material_expression(m,u.MaterialExpressionCustom,-500,340*i)
    custom.set_editor_property('code','float transmission=exp(-.01*DepthCm*Loss.x); return '+expr+';')
    inputs=[]
    for name in params:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',name)
        inputs.append(pin)
    custom.set_editor_property('inputs',inputs)
    for name,value in params.items():
        assert lib.connect_material_expressions(value,'',custom,name)
    assert lib.connect_material_property(custom,'',prop)
lib.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
