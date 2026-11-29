"""Author grounded guard, deflect and overhead sword motion on the game rigs."""
from pathlib import Path
import math
import json

import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT/'ArtSource/Quality'
OUT = ART/'DefenseMotion'
OUT.mkdir(parents=True,exist_ok=True)
rig = bpy.data.objects['XiakeRig']
scene = bpy.context.scene
scene.render.fps = 30
bones = rig.pose.bones
rest = {bone.name:bone.bone.matrix_local.to_quaternion() for bone in bones}

def sample(name,frame):
    action = bpy.data.actions[name]
    rig.animation_data.action = action
    rig.animation_data.action_slot = action.slots[0]
    scene.frame_set(frame)
    return snapshot()

def snapshot():
    return {bone.name:(bone.location.copy(),bone.rotation_quaternion.normalized()) for bone in bones}

def apply(pose):
    for bone in bones:
        bone.rotation_mode = 'QUATERNION'
        bone.location,bone.rotation_quaternion = pose[bone.name]
    bpy.context.view_layer.update()

def blend(a,b,alpha):
    return {name:(a[name][0].lerp(b[name][0],alpha),a[name][1].slerp(b[name][1],alpha)) for name in a}

def set_world(bone,rotation):
    relative = rest[bone.name].inverted()
    if bone.parent:
        relative = relative @ rest[bone.parent.name] @ bone.parent.matrix.to_quaternion().inverted()
    bone.rotation_quaternion = (relative @ rotation).normalized()
    bpy.context.view_layer.update()

def point_bone(bone,target):
    current = (bone.bone.tail_local-bone.bone.head_local).normalized()
    release = (target-bone.head).normalized()
    set_world(bone,current.rotation_difference(release) @ rest[bone.name])

def place_arm(side,target,outward):
    top,flex,hand = (bones[side+name] for name in ('Arm','ForeArm','Hand'))
    origin = top.head.copy()
    d = Vector(target)-origin
    axis = d.normalized()
    a,b = top.bone.length,flex.bone.length
    distance = max(abs(a-b)+.005,min(d.length,(a+b)*.987))
    stretch = (a*a-b*b+distance*distance)/(2*distance)
    out = Vector(outward)
    bend = (out-axis*axis.dot(out)).normalized()
    elbow = origin + axis*stretch + bend*math.sqrt(max(0,a*a-stretch*stretch))
    point_bone(top,elbow)
    point_bone(flex,origin + axis*distance)
    return hand

grip = bpy.data.objects['SK_wrapped_grip']
blade = bpy.data.objects['SK_jian']
center = sum((v.co for v in grip.data.vertices),Vector())/len(grip.data.vertices)
tip = max((v.co for v in blade.data.vertices),key=lambda v:(v-center).length_squared)
blade_local = rest['RightHand'].inverted() @ (tip-center).normalized()

def aim_sword(hand,direction,baseline):
    neutral = hand.matrix.to_quaternion().slerp(baseline,.65)
    world_dir = neutral @ blade_local
    set_world(hand,world_dir.rotation_difference(Vector(direction).normalized()) @ neutral)

base = sample('Xiake_Motion_Idle',0)
rest_hand_world = bones['RightHand'].matrix.to_quaternion()
clips = {}
report = {}

def build(name,frames,keys,loop=False):
    action=bpy.data.actions.new(name)
    action.use_fake_user=True
    rig.animation_data.action=action
    previous={}
    for frame in range(frames+1):
        t=frame/frames
        scene.frame_set(frame)
        pose=keys[-1][1]
        for (left,a),(right,b) in zip(keys,keys[1:]):
            if t<=right:
                alpha=(t-left)/(right-left)
                # Preserve decisiveness on the attack while softening its endpoints.
                pose=blend(a,b,.55*alpha+.45*alpha*alpha*(3-2*alpha))
                break
        apply(pose)
        for bone in bones:
            if bone.name in previous:
                q=bone.rotation_quaternion.copy()
                q.make_compatible(previous[bone.name])
                bone.rotation_quaternion=q
            previous[bone.name]=bone.rotation_quaternion.copy()
            bone.keyframe_insert('rotation_quaternion',frame=frame,group=bone.name)
            if bone.name=='Hips' or bone.location.length>.00001:
                bone.keyframe_insert('location',frame=frame,group=bone.name)
    clips[name]=action
    report[name]={'frames':frames,'seconds':frames/30,'loop':loop}

def guard(x,y,z,blade_dir):
    apply(base)
    right = place_arm('Right',(x,y,z),(-1,-.11,-.64))
    aim_sword(right,blade_dir,rest_hand_world)
    left = place_arm('Left',(.18,-.23,1.23),(1,.13,-.56))
    set_world(left,rest['LeftHand'])
    return snapshot()
middle=guard(-.21,-.28,1.32,(.87,-.15,.44))
breathe=guard(-.212,-.289,1.338,(.87,-.18,.45))
deflect=guard(-.33,-.34,1.38,(.44,-.78,.39))
build('A_Xiake_Guard',38,[(0,middle),(.5,breathe),(1,middle)],True)
build('A_Xiake_Parry',16,[(0,middle),(.21,deflect),(.53,deflect),(1,middle)])

def warden(point,blade_dir,bias,upper):
    apply(base)
    if bias:
        from mathutils import Quaternion
        chest = bones['Spine']
        chest.rotation_quaternion = chest.rotation_quaternion @ Quaternion((1,0,0),bias)
        bpy.context.view_layer.update()
    hand = place_arm('Right',point,(-1,.28,-.23 if upper else -.72))
    aim_sword(hand,blade_dir,rest_hand_world)
    left = place_arm('Left',(.29,-.22,1.37 if upper else 1.12),(1,.13,-.52))
    set_world(left,rest['LeftHand'])
    return snapshot()
raised = warden((-.29,-.05,1.81),(.04,.54,.84),-.13,True)
cocked = warden((-.28,.03,1.83),(.12,.64,.76),-.19,True)
strike = warden((-.24,-.48,1.32),(.33,-.91,-.25),.13,False)
below = warden((-.14,-.40,1.13),(.38,-.75,-.54),.20,False)
build('A_Xiake_Heavy',44,[(0,base),(.25,raised),(.43,cocked),(.49,raised),
                               (.57,strike),(.63,below),(.76,below),(1,base)])

rig.animation_data.action=None
bpy.ops.object.select_all(action='DESELECT')
rig.select_set(True)
bpy.context.view_layer.objects.active=rig
bpy.ops.object.mode_set(mode='EDIT')
for bone in rig.data.edit_bones:
    bone.head*=100
    bone.tail*=100
bpy.ops.object.mode_set(mode='OBJECT')
for action in clips.values():
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    if curve.data_path.endswith('.location'):
                        for key in curve.keyframe_points:
                            key.co.y*=100
                            key.handle_left.y*=100
                            key.handle_right.y*=100
scene.unit_settings.scale_length=.01
for name,action in clips.items():
    rig.animation_data.action=action
    rig.animation_data.action_slot=action.slots[0]
    scene.frame_start,scene.frame_end=map(int,action.frame_range)
    path=OUT/(name+'.fbx')
    bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={'ARMATURE'},
                             axis_forward='-Z',axis_up='Y',apply_scale_options='FBX_SCALE_UNITS',
                             add_leaf_bones=False,use_armature_deform_only=True,armature_nodetype='NULL',
                             bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,
                             bake_anim_simplify_factor=0)
    assert path.stat().st_size>0
(OUT/'Xiake-manifest.json').write_text(json.dumps(report,indent=2))
print('DEFENSE_MOTION_READY',report,flush=True)
