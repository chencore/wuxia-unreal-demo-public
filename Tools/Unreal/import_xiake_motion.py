"""Import the revised motion clips against the existing Xiake skeleton."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
source = root/'ArtSource/Quality/XiakeMotion'
target = '/Game/Wuxia/Quality/Xiake'
manifest = json.loads((source/'motion-export.json').read_text())
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mesh = assets.load_asset(target+'/SK_Xiake')
skeleton = mesh.get_editor_property('skeleton')
assert skeleton
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
report = {}
defense_source = root/'ArtSource/Quality/DefenseMotion'
defense = json.loads((defense_source/'Xiake-manifest.json').read_text())
for filename, entry in defense.items():
    manifest[filename.removeprefix('A_Xiake_')] = entry
for key,entry in manifest.items():
    name = 'A_Xiake_'+key
    options = unreal.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.import_as_skeletal = True
    options.import_mesh = False
    options.import_animations = True
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
    options.skeleton = skeleton
    anim = options.get_editor_property('anim_sequence_import_data')
    anim.convert_scene = True
    anim.convert_scene_unit = True
    anim.import_uniform_scale = 1.0

    task = unreal.AssetImportTask()
    task.filename = str((defense_source if name in defense else source)/(name+'.fbx'))
    task.destination_path = target
    task.destination_name = name
    task.replace_existing = True
    task.replace_existing_settings = True
    task.automated = True
    task.save = True
    task.factory = unreal.FbxFactory()
    task.options = options
    tools.import_asset_tasks([task])
    sequence = assets.load_asset(target+'/'+name)
    assert sequence and task.imported_object_paths,name
    seconds = sequence.get_play_length()
    assert abs(seconds-entry['seconds'])<.038,(name,seconds,entry['seconds'])
    assert sequence.get_editor_property('skeleton') == skeleton,name
    sequence.set_editor_property('enable_root_motion',False)
    assert assets.save_loaded_asset(sequence,only_if_is_dirty=False)
    report[key] = {'seconds':seconds,'asset':sequence.get_path_name()}
(root/'Docs/xiake-motion-import.json').write_text(json.dumps(report,indent=2))
unreal.log('XIAKE_MOTION_IMPORT_OK '+str(len(report)))
unreal.SystemLibrary.quit_editor()
