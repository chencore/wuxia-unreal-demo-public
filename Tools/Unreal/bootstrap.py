"""Run after compiling the Editor target: Tools/project.py setup --engine /path/to/UE_5.8.

Creates only /Game/Wuxia assets. Existing generated maps are loaded and only actors
tagged WuxiaGenerated are replaced. User-created untagged actors are preserved.
"""
import json
from pathlib import Path
import time
import unreal

ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
BASE = "/Game/Wuxia"
MAP = BASE + "/Maps/L_BambooCourtyard"
ASSET_TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
LEVELS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ASSETS = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)


def require(value, message):
    if not value:
        raise RuntimeError(message)
    return value


def create_asset(name, folder, cls, factory):
    path = BASE + "/" + folder + "/" + name
    return ASSETS.load_asset(path) or require(
        ASSET_TOOLS.create_asset(name, BASE + "/" + folder, cls, factory), "Create failed: " + path)


def material(name, color, roughness=0.75, metallic=0.0, parameter=False):
    mat = create_asset(name, "Materials", unreal.Material, unreal.MaterialFactoryNew())
    edit = unreal.MaterialEditingLibrary
    edit.delete_all_material_expressions(mat)
    expression = edit.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -300, 0)
    expression.set_editor_property("parameter_name", "Tint")
    expression.set_editor_property("default_value", unreal.LinearColor(*color[:3], 1.0))
    edit.connect_material_property(expression, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for offset, value, output in [(150, roughness, unreal.MaterialProperty.MP_ROUGHNESS),
                                  (300, metallic, unreal.MaterialProperty.MP_METALLIC)]:
        scalar = edit.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, offset)
        scalar.set_editor_property("r", value)
        edit.connect_material_property(scalar, "", output)
    edit.recompile_material(mat)
    ASSETS.save_loaded_asset(mat)
    return mat


def import_mesh(entry):
    name = entry["name"]
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(ROOT / entry["fbx"]))
    task.set_editor_property("destination_path", BASE + "/Environment")
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    options = unreal.FbxImportUI()
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    data = options.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("convert_scene", True)
    data.set_editor_property("convert_scene_unit", True)
    data.set_editor_property("import_uniform_scale", 1.0)
    data.set_editor_property("generate_lightmap_u_vs", True)
    data.set_editor_property("auto_generate_collision", True)
    data.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
    task.set_editor_property("options", options)
    # UE 5.8 may route FbxFactory through Interchange despite explicit options.
    # Select the legacy FBX path consistently for interactive and commandlet use.
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    task.set_editor_property("factory", unreal.FbxFactory())
    # Atomic FBX reimport reads the existing asset's import metadata rather than
    # the task's FbxImportUI. Persist units there before and after every import.
    path = BASE + "/Environment/" + name
    if ASSETS.does_asset_exist(path):
        existing = ASSETS.load_asset(path)
        previous = existing.get_editor_property("asset_import_data")
        if not isinstance(previous, unreal.FbxStaticMeshImportData):
            previous = unreal.FbxStaticMeshImportData(outer=existing)
            previous.scripted_add_filename(str(ROOT / entry["fbx"]), 0, "")
            existing.set_editor_property("asset_import_data", previous)
        previous.set_editor_property("convert_scene", True)
        previous.set_editor_property("convert_scene_unit", True)
        previous.set_editor_property("import_uniform_scale", 1.0)
        previous.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
    ASSET_TOOLS.import_asset_tasks([task])
    mesh = require(ASSETS.load_asset(path), "Import failed: " + name)
    persisted = mesh.get_editor_property("asset_import_data")
    persisted.set_editor_property("convert_scene", True)
    persisted.set_editor_property("convert_scene_unit", True)
    persisted.set_editor_property("import_uniform_scale", 1.0)
    persisted.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
    body = mesh.get_editor_property("body_setup")
    require(body, "Missing collision BodySetup: " + name)
    body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    # Imported FBX slots retain original names even when automatic material import is disabled.
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        slot_name = str(slot.get_editor_property("imported_material_slot_name"))
        mat = ASSETS.load_asset(BASE + "/Materials/" + slot_name)
        if mat:
            mesh.set_material(index, mat)
        else:
            raise RuntimeError("Unmapped material slot %s on %s" % (slot_name, name))
    ASSETS.save_loaded_asset(mesh)
    return mesh


def data_asset(name, cls, **values):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    asset = create_asset(name, "Data", cls, factory)
    for key, value in values.items():
        asset.set_editor_property(key, value)
    ASSETS.save_loaded_asset(asset)
    return asset


def skill(name, damage, **values):
    strike = unreal.WuxiaStrike()
    strike.set_editor_property("damage", damage)
    for key, value in values.items():
        strike.set_editor_property(key, value)
    return data_asset(name, unreal.WuxiaSkillDefinition, display_name=name, strike=strike)


def blueprint(name, parent):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    bp = create_asset(name, "Blueprints", unreal.Blueprint, factory)
    return require(unreal.load_class(None, BASE + "/Blueprints/" + name + "." + name + "_C"), "Blueprint class failed: " + name)


def spawn(cls, name, location, rotation=(0, 0, 0)):
    actor = require(ACTORS.spawn_actor_from_class(cls, unreal.Vector(*location), unreal.Rotator(pitch=rotation[0], yaw=rotation[1], roll=rotation[2])), "Spawn failed: " + name)
    actor.set_actor_label(name)
    actor.set_editor_property("tags", ["WuxiaGenerated"])
    return actor


def main():
    manifest = json.loads((ROOT / "Content/Data/courtyard.json").read_text())
    for folder in ["Environment", "Materials", "Maps", "Data", "Blueprints"]:
        ASSETS.make_directory(BASE + "/" + folder)
    palette = manifest.get("materials", {})
    require(palette, "Missing material palette in courtyard.json")
    for name, spec in palette.items():
        color = spec.get("base_color", spec.get("color", [0.4, 0.4, 0.4])) if isinstance(spec, dict) else spec
        material(name, color, spec.get("roughness", .75) if isinstance(spec, dict) else .75,
                 spec.get("metallic", 0) if isinstance(spec, dict) else 0)
    material("M_WuxiaTint", [.03, .25, .24], .7, parameter=True)
    meshes = {entry["name"]: import_mesh(entry) for entry in manifest["assets"]}

    slashes = [skill("DA_Slash1", 15), skill("DA_Slash2", 18), skill("DA_Slash3", 25, recovery=.32)]
    skill("DA_SwordWave", 35, cost=30, cooldown=4, windup=.25, active_time=.12, recovery=.35, range=550, melee=False)
    # A second skill demonstrates content extension without changing combat code.
    heavy = skill("DA_HeavySlash", 24, windup=.35, active_time=.22, recovery=.5, range=190)
    normal = data_asset("DA_Bandit", unreal.WuxiaEnemyDefinition, skill=slashes[0], health=60,
                        walk_speed=270, damage_multiplier=.65, attack_interval=1.9, warning_time=.65,
                        robe_color=unreal.LinearColor(.48,.10,.08,1))
    elite = data_asset("DA_Elite", unreal.WuxiaEnemyDefinition, skill=heavy, health=150,
                       walk_speed=245, damage_multiplier=1.0, attack_interval=2.3, warning_time=.9,
                       robe_color=unreal.LinearColor(.28,.21,.10,1))
    waves = []
    for enemy, count in [(normal, 2), (elite, 1)]:
        wave = unreal.WuxiaWave()
        wave.set_editor_property("enemy", enemy)
        wave.set_editor_property("count", count)
        waves.append(wave)
    encounter = data_asset("DA_Courtyard", unreal.WuxiaEncounterDefinition, waves=waves)
    hero_class = blueprint("BP_WuxiaHero", unreal.WuxiaCharacter)
    enemy_class = blueprint("BP_WuxiaEnemy", unreal.WuxiaCharacter)
    game_class = blueprint("BP_WuxiaGameMode", unreal.WuxiaGameMode)
    game_default = unreal.get_default_object(game_class)
    game_default.set_editor_property("default_pawn_class", hero_class)
    ASSETS.save_asset(BASE + "/Blueprints/BP_WuxiaGameMode")

    if ASSETS.does_asset_exist(MAP):
        require(LEVELS.load_level(MAP), "Could not load generated map")
    else:
        require(LEVELS.new_level(MAP), "Could not create generated map")
    for actor in ACTORS.get_all_level_actors():
        if actor.actor_has_tag("WuxiaGenerated"):
            ACTORS.destroy_actor(actor)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", game_class)
    by_name = {entry["name"]: entry for entry in manifest["assets"]}
    for index, placement in enumerate(manifest["placements"]):
        name = placement["asset"]
        actor = spawn(unreal.StaticMeshActor, "%s_%03d" % (name, index), placement["location"], placement["rotation"])
        actor.set_editor_property("tags", ["WuxiaGenerated", "WuxiaEnvironment"])
        actor.set_actor_scale3d(unreal.Vector(*placement["scale"]))
        component = actor.static_mesh_component
        component.set_mobility(unreal.ComponentMobility.STATIC)
        component.set_static_mesh(meshes[name])
        collision = by_name[name]["collision"]
        component.set_collision_profile_name("BlockAll" if collision else "NoCollision")
        component.set_editor_property("can_ever_affect_navigation", collision)
    spawn(unreal.PlayerStart, "Wuxia_PlayerStart", [0,-650,105], [0,90,0])
    spawn(unreal.WuxiaArenaBounds, "Wuxia_ArenaBounds", [0,0,0])
    stele = spawn(unreal.WuxiaTrialDirector, "Wuxia_TrialStele", [0,900,0])
    stele.set_editor_property("encounter", encounter)
    stele.set_editor_property("enemy_class", enemy_class)
    dummy = spawn(unreal.WuxiaTrainingDummy, "Wuxia_TrainingDummy", [400,450,0])
    # Editor-visible gameplay meshes; BeginPlay retains these same imported meshes.
    for actor, name in [(stele,"SM_AncientStele"), (dummy,"SM_TrainingDummy")]:
        if name in meshes:
            actor.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(meshes[name])
            actor.set_actor_scale3d(unreal.Vector(1,1,1))
    sun = spawn(unreal.DirectionalLight, "Wuxia_Sun", [0,0,1500], [-42,-35,0])
    sun.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun.light_component.set_intensity(4.0)
    sun.light_component.set_light_color(unreal.LinearColor(1.0,.86,.66,1))
    sky = spawn(unreal.SkyLight, "Wuxia_SkyLight", [0,0,600])
    sky.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky.light_component.set_intensity(1.3)
    # A visible sky also supplies the skylight capture.
    spawn(unreal.SkyAtmosphere, "Wuxia_Atmosphere", [0,0,0])
    fog = spawn(unreal.ExponentialHeightFog, "Wuxia_Fog", [0,0,-150])
    fog.get_component_by_class(unreal.ExponentialHeightFogComponent).set_editor_property("fog_density", .008)
    nav = require(unreal.WuxiaEditorLibrary.create_navigation_bounds(world), "Navigation bounds creation failed")
    nav.set_editor_property("tags", ["WuxiaGenerated"])
    save_after_navigation(world, len(meshes), len(manifest["placements"]))


def save_after_navigation(world, mesh_count, placement_count):
    # A newly loaded editor world can lock navigation until the editor has ticked.
    next_step = time.monotonic() + 3
    navigation_requested = False

    def tick(_delta):
        nonlocal next_step, navigation_requested
        if time.monotonic() < next_step:
            return
        if not navigation_requested:
            unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")
            navigation_requested = True
            next_step = time.monotonic() + 3
            return

        unreal.unregister_slate_post_tick_callback(handle)
        require(LEVELS.save_current_level(), "Map save failed")
        ASSETS.save_directory(BASE, only_if_is_dirty=False, recursive=True)
        report = {"engine": unreal.SystemLibrary.get_engine_version(), "map": MAP,
                  "meshes": mesh_count, "placements": placement_count}
        report_path = ROOT / "Docs/unreal-setup-report.json"
        report_path.parent.mkdir(parents=True, exist_ok=True)
        report_path.write_text(json.dumps(report, indent=2))
        unreal.log("WUXIA_SETUP_OK " + json.dumps(report))

    handle = unreal.register_slate_post_tick_callback(tick)
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)


if __name__ == "__main__":
    main()
