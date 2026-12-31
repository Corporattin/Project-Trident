"""Run with UE 5.7 PythonScript commandlet. Build the unlit sea shader from source."""
import unreal as u
from pathlib import Path
lib=u.MaterialEditingLibrary
path='/Game/M_TridentSea'
m=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_TridentSea','/Game',u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('two_sided',True)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
node=lib.create_material_expression(m,u.MaterialExpressionCustom,-450,0)
node.set_editor_property('code',(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Sea.hlsl').read_text())
inputs=[]
for name in ['XY','Slope','State','Motion','Observer','Weather','Origin','LightDir','SeaFrame','SeaMotion','Climate','Airflow','Civil','CivilSize']:
    param=u.CustomInput()
    param.set_editor_property('input_name',name)
    inputs.append(param)
node.set_editor_property('inputs',inputs)
for i,name in enumerate(['XY','Slope','State','Motion']):
    uv=lib.create_material_expression(m,u.MaterialExpressionTextureCoordinate,-900,i*200)
    uv.set_editor_property('coordinate_index',i)
    assert lib.connect_material_expressions(uv,'',node,name)
for i,name in enumerate(['Observer','Weather','Origin','LightDir','SeaFrame','SeaMotion','Climate','Airflow','Civil','CivilSize']):
    v=lib.create_material_expression(m,u.MaterialExpressionVectorParameter,-1200,i*220)
    v.set_editor_property('parameter_name',name)
    assert lib.connect_material_expressions(v,'',node,name)
assert lib.connect_material_property(node,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
u.log('SEA MATERIAL BUILT')

# Lit merchant. Match the sea shader's extinction, including its horizon tint.
path='/Game/M_TridentHull'
m=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_TridentHull','/Game',u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
params={}
for i,name in enumerate(['Color','Haze','Loss']):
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
