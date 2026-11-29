"""Refine the editable Xiake and export its skinned mesh in centimeters."""

import math
from pathlib import Path

import bpy
import bmesh
from mathutils import Vector

scene = bpy.context.scene
rig = bpy.data.objects["XiakeRig"]
source = Path(bpy.data.filepath)
output = source.parent / "XiakeExports" / "SK_Xiake_Refined.fbx"


def focus(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def refine_surface(name, strength, displacement_limit):
    obj = bpy.data.objects[name]
    focus(obj)
    # Compare identical subdivided topology to the linear surface. Keep open
    # borders fixed so the eyelids, eyeballs and neckline still meet.
    modifier = obj.modifiers.new("Portrait curvature", "SUBSURF")
    bpy.ops.object.modifier_move_to_index(modifier=modifier.name, index=0)
    skin = next(m for m in obj.modifiers if m.type == "ARMATURE")
    skin.show_viewport = False
    modifier.levels = 1
    modifier.subdivision_type = "SIMPLE"
    dg = bpy.context.evaluated_depsgraph_get()
    simple = [v.co.copy() for v in obj.evaluated_get(dg).data.vertices]
    modifier.subdivision_type = "CATMULL_CLARK"
    bpy.ops.object.modifier_apply(modifier=modifier.name)
    mesh = obj.data
    assert len(simple) == len(mesh.vertices)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    boundary = {v.index for v in bm.verts if v.is_boundary}
    bm.free()
    for v, base in zip(mesh.vertices, simple):
        delta = v.co - base
        scale = min(strength, displacement_limit / max(1e-9, delta.length))
        v.co = base if v.index in boundary else base + scale * delta
    for face in mesh.polygons:
        face.use_smooth = True
    bpy.ops.object.vertex_group_limit_total(group_select_mode="ALL", limit=4)
    bpy.ops.object.vertex_group_normalize_all(lock_active=False)
    skin.show_viewport = True
    mesh.update()


def add_hairpin():
    # One closed shaft and a five-lobed finial, modelled through the topknot.
    anchor = Vector((0, 0.078, 1.868))
    axis = Vector((1, -0.12, 0.19)).normalized()
    vertical = Vector((0, 0, 1))
    tangent = axis.cross(vertical).normalized()
    normal = axis.cross(tangent)
    rings = [
        (-0.084, 0.001, 0),
        (-0.073, 0.003, 0),
        (0.046, 0.0034, 0),
        (0.05, 0.006, 0),
        (0.054, 0.006, 0),
        (0.056, 0.0038, 0),
        (0.069, 0.0039, 0),
        (0.074, 0.007, 0),
        (0.078, 0.011, 0.0018),
        (0.083, 0.014, 0.0035),
        (0.088, 0.013, 0.0035),
        (0.091, 0.009, 0.0018),
        (0.093, 0.006, 0),
        (0.096, 0.005, 0),
        (0.098, 0.0015, 0),
    ]
    verts = []
    faces = []
    segments = 40
    for d, r, petal in rings:
        for i in range(segments):
            a = math.tau * i / segments
            radius = r + petal * math.cos(5 * a)
            verts.append(
                anchor
                + axis * d
                + radius * (math.cos(a) * tangent + math.sin(a) * normal)
            )
    for j in range(len(rings) - 1):
        for i in range(segments):
            k = (i + 1) % segments
            faces.append(
                (
                    j * segments + i,
                    j * segments + k,
                    (j + 1) * segments + k,
                    (j + 1) * segments + i,
                )
            )
    faces.extend(
        [
            tuple(reversed(range(segments))),
            tuple(range(len(verts) - segments, len(verts))),
        ]
    )
    mesh = bpy.data.meshes.new("Plum hairpin")
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    pin = bpy.data.objects.new("SK_PlumHairpin", mesh)
    scene.collection.objects.link(pin)
    mesh.materials.append(bpy.data.objects["SK_guard"].data.materials[0])
    mesh.materials.append(bpy.data.objects["SK_jian"].data.materials[0])
    for f in mesh.polygons:
        f.use_smooth = len(f.vertices) == 4
        f.material_index = int(f.index // segments >= 12 and f.index != len(faces) - 2)
    focus(pin)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(island_margin=0.025)
    bpy.ops.object.mode_set(mode="OBJECT")
    pin.parent = rig
    group = pin.vertex_groups.new(name="Head")
    group.add(list(range(len(verts))), 1, "REPLACE")
    pin.modifiers.new("Head binding", "ARMATURE").object = rig


if not rig.get("portrait_refined"):
    refine_surface("lian", 0.84, 0.0028)
    refine_surface("bozi", 0.67, 0.002)
    refine_surface("yanjing", 0.45, 0.0007)
    refine_surface("shou", 0.62, 0.0018)
    add_hairpin()
    rig["portrait_refined"] = True
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(source), compress=True)

# Convert a transient copy of the scene to the existing Unreal skeleton scale.
rig.animation_data.action = None
for bone in rig.pose.bones:
    bone.matrix_basis.identity()
meshes = [obj for obj in scene.objects if obj.type == "MESH" and obj.parent == rig]
for obj in meshes:
    for v in obj.data.vertices:
        v.co *= 100
focus(rig)
bpy.ops.object.mode_set(mode="EDIT")
for bone in rig.data.edit_bones:
    bone.head *= 100
    bone.tail *= 100
bpy.ops.object.mode_set(mode="OBJECT")
scene.unit_settings.scale_length = 0.01
focus(bpy.data.objects["lian"])
for obj in meshes:
    obj.select_set(True)
bpy.ops.object.join()
bpy.context.object.name = "SK_Xiake"
# The FBX writer requires triangles or quads to export UV tangents.
joined = bpy.context.object.data
bm = bmesh.new()
bm.from_mesh(joined)
bmesh.ops.triangulate(bm, faces=[face for face in bm.faces if len(face.verts) > 4])
bm.to_mesh(joined)
bm.free()
rig.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.export_scene.fbx(
    filepath=str(output),
    use_selection=True,
    object_types={"ARMATURE", "MESH"},
    axis_forward="-Z",
    axis_up="Y",
    apply_scale_options="FBX_SCALE_UNITS",
    add_leaf_bones=False,
    use_armature_deform_only=True,
    armature_nodetype="NULL",
    mesh_smooth_type="FACE",
    use_tspace=True,
    bake_anim=False,
)
print("PORTRAIT_MESH_READY", output)
