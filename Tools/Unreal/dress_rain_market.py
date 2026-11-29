"""Bind the supplied Xiake and its motion set to the two Rain Market characters."""
import unreal
from pathlib import Path

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
base = '/Game/Wuxia/MarketPolish'
xiake = '/Game/Wuxia/Quality/Xiake'
assets = unreal.EditorAssetLibrary
edit = unreal.MaterialEditingLibrary

def load(path):
    obj = assets.load_asset(path)
    assert obj, path
    return obj

def copy_asset(source, target):
    return load(target) if assets.does_asset_exist(target) else assets.duplicate_asset(source,target)

def wardrobe(role):
    name = 'T_Brocade'+role
    task = unreal.AssetImportTask()
    task.filename = str(root/'ArtSource/Quality/XiakeWardrobe'/(name+'.png'))
    task.destination_path = base+'/Textures'
    task.automated = task.replace_existing = task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = load(task.destination_path+'/'+name)
    original = base+'/Materials/M_Polished_shangyi'
    mat = copy_asset(original,base+'/Materials/M_Brocade'+role)
    queue = [edit.get_material_property_input_node(mat,unreal.MaterialProperty.MP_BASE_COLOR)]
    replaced = False
    while queue:
        node = queue.pop()
        if isinstance(node,unreal.MaterialExpressionTextureSample):
            node.texture = texture
            replaced = True
        else:
            queue.extend(edit.get_inputs_for_material_expression(mat,node))
    assert replaced
    edit.recompile_material(mat)
    assets.save_loaded_asset(mat,False)
    return mat

clips = {key:load(xiake+'/A_Xiake_'+key) for key in ('Idle','Walk','Jog','Run','Attack','Attack2','Attack3','Guard','Parry','Dodge','Hit','Cast','Death')}
for role in ('Hero','Warden'):
    source = base+'/Characters/SK_Xiake_Polished'
    mesh = load(source) if role=='Hero' else copy_asset(source,base+'/Characters/SK_MarketWarden')
    mat = wardrobe(role)
    slots = list(mesh.get_editor_property('materials'))
    shirt = next(slot for slot in slots if 'shangyi' in str(slot.get_editor_property('imported_material_slot_name')))
    shirt.set_editor_property('material_interface',mat)
    mesh.set_editor_property('materials',slots)
    assets.save_loaded_asset(mesh,False)
    path = base+'/Blueprints/BP_RainMarket'+role
    bp = load(path)
    defaults = unreal.get_default_object(bp.generated_class())
    defaults.set_editor_property('hero_mesh',mesh)
    bindings = dict(clips)
    if role=='Warden':
        defaults.set_editor_property('use_detailed_enemy_visual',True)
        bindings['Heavy'] = load(xiake+'/A_Xiake_Heavy')
    defaults.set_editor_property('hero_clips',bindings)
    assert assets.save_loaded_asset(bp,False)
unreal.log('RAIN_WARDROBE_OK')
