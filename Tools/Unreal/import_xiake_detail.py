"""Update the playable mesh in place, retaining its wardrobe and skeleton."""

from pathlib import Path
import unreal

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
folder = "/Game/Wuxia/MarketPolish/Characters"
name = "SK_Xiake_Polished"
library = unreal.EditorAssetLibrary
mesh = library.load_asset(folder + "/" + name)
skeleton = mesh.get_editor_property("skeleton")
physics = mesh.get_editor_property("physics_asset")
materials = {
    str(
        slot.get_editor_property("imported_material_slot_name")
    ): slot.material_interface
    for slot in mesh.get_editor_property("materials")
}
assert materials and all(materials.values()), materials

unreal.SystemLibrary.execute_console_command(
    None, "Interchange.FeatureFlags.Import.FBX 0"
)
options = unreal.FbxImportUI()
options.automated_import_should_detect_type = False
options.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
options.import_as_skeletal = True
options.import_mesh = True
options.import_animations = False
options.create_physics_asset = False
options.import_materials = False
options.import_textures = False
options.skeleton = skeleton
data = options.skeletal_mesh_import_data
data.convert_scene = True
data.convert_scene_unit = True
data.normal_import_method = (
    unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS
)

task = unreal.AssetImportTask()
task.filename = str(root / "ArtSource/Quality/XiakeExports/SK_Xiake_Refined.fbx")
task.destination_path = folder
task.destination_name = name
task.automated = True
task.replace_existing = True
task.replace_existing_settings = True
task.factory = unreal.FbxFactory()
task.options = options
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
assert mesh.get_path_name() in task.imported_object_paths, task.imported_object_paths
mesh = library.load_asset(folder + "/" + name)
assert mesh.get_editor_property("skeleton") == skeleton
slots = list(mesh.get_editor_property("materials"))
assert {
    str(slot.get_editor_property("imported_material_slot_name")) for slot in slots
} == set(materials), slots
for slot in slots:
    slot.material_interface = materials[
        str(slot.get_editor_property("imported_material_slot_name"))
    ]
mesh.set_editor_property("materials", slots)
mesh.set_editor_property("physics_asset", physics)
assert library.save_loaded_asset(mesh, only_if_is_dirty=False)
unreal.log("XIAKE_DETAIL_IMPORTED " + str(len(slots)))
