"""Build grounded, phase-matched Xiake gaits and tailored attack/reaction clips."""
from pathlib import Path
import math
import json

import bpy
from mathutils import Quaternion, Vector

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'ArtSource/Quality/XiakeMotion'
OUT.mkdir(parents=True, exist_ok=True)
scene = bpy.context.scene
scene.render.fps = 30
rig = bpy.data.objects['XiakeRig']
bones = rig.pose.bones
rest = {b.name:b.bone.matrix_local.to_quaternion() for b in bones}
zero = Vector((0,0,0))
identity = Quaternion()
source_actions = {a.name.removeprefix('Xiake_'):a for a in bpy.data.actions if a.name.startswith('Xiake_')}

def sample(name,frame):
    action = source_actions[name]
    rig.animation_data.action = action
    rig.animation_data.action_slot = action.slots[0]
    whole = int(frame)
    scene.frame_set(whole,subframe=frame-whole)
    return {bone.name:(bone.location.copy(),bone.rotation_quaternion.normalized()) for bone in bones}

def sample_exact(name,phase):
    start,end = source_actions[name].frame_range
    return sample(name,start+(end-start)*phase)

def blend(a,b,t):
    return {name:(a[name][0].lerp(b[name][0],t),a[name][1].slerp(b[name][1],t))
            for name in a}

def stage_time(x):
    return x*x*(3-2*x)

def apply(pose):
    for b in bones:
        b.rotation_mode = 'QUATERNION'
        b.location,b.rotation_quaternion = pose[b.name]

def set_world_rotation(bone, rotation):
    name = bone.name
    basis = rest[name].inverted() @ rotation
    if bone.parent:
        basis = rest[name].inverted() @ rest[bone.parent.name] @ bone.parent.matrix.to_quaternion().inverted() @ rotation
    bone.rotation_quaternion = basis.normalized()

def align_bone(bone, toward):
    reference_direction = (bone.bone.tail_local-bone.bone.head_local).normalized()
    target_direction = (toward-bone.head).normalized()
    set_world_rotation(bone,reference_direction.rotation_difference(target_direction) @ rest[bone.name])
    bpy.context.view_layer.update()

def pose_leg(side, ankle, yaw=0):
    top,lower,foot = (bones[side+name] for name in ('UpLeg','Leg','Foot'))
    origin = top.head.copy()
    upper_length = top.bone.length
    lower_length = lower.bone.length
    axis = (ankle-origin).normalized()
    distance = min((ankle-origin).length,(upper_length+lower_length)*.998)
    reach = (upper_length**2-lower_length**2+distance**2)/(2*distance)
    out = Vector((.10 if side=='Left' else -.10,-1,0))
    bend = (out-axis*axis.dot(out)).normalized()
    knee = origin + axis*reach + bend*math.sqrt(max(0,upper_length**2-reach**2))
    align_bone(top,knee)
    align_bone(lower,origin+axis*distance)
    set_world_rotation(foot,Quaternion((0,0,1),yaw) @ rest[foot.name])
    bones[side+'ToeBase'].rotation_quaternion = identity
    bpy.context.view_layer.update()

def snapshot():
    return {b.name:(b.location.copy(),b.rotation_quaternion.copy()) for b in bones}

def small_guard(pose):
    pose['Head'] = (zero.copy(),identity.slerp(pose['Head'][1],.55))
    pose['neck'] = (zero.copy(),identity.slerp(pose['neck'][1],.58))
    return pose

def grounded_gait(kind,phase,duration,velocity,stance,lift,hip_height,pose_weight,source,phase_shift=0):
    shifted = (phase+phase_shift)%1
    authored = small_guard(sample_exact(source,shifted))
    pose = blend(guard_body,authored,pose_weight)
    # The rib cage counters the pelvis; breathing continues between steps.
    swing = math.sin(math.tau*(phase-.075))
    breath = math.sin(math.tau*phase)
    for name,axis,angle in [
        ('Spine01',(0,0,1),-.064*swing if velocity else .011*breath),
        ('Spine',(1,0,0),.017*breath if velocity else .026*breath),
        ('LeftShoulder',(0,0,1),-.035*swing if velocity else .013*breath),
        ('RightShoulder',(0,0,1),-.023*swing if velocity else -.009*breath),
        ('neck',(1,0,0),-.012*breath),
    ]:
        loc,rot=pose[name]
        pose[name]=(loc,rot @ Quaternion(rest[name].inverted() @ Vector(axis), angle))
    apply(pose)
    step = duration*velocity*stance
    targets = {}
    for side,sign,cycle in [('Left',1,phase),('Right',-1,(phase+.5)%1)]:
        ankle = bones[side+'Foot'].bone.head_local.copy()
        ankle.x = sign*(.164 if velocity==0 else .132 if velocity<2 else .125)
        if velocity==0:
            ankle.y += -.047 if sign>0 else .037
        elif cycle<stance:
            ankle.y = -.5*step+step*cycle/stance
        else:
            swing=(cycle-stance)/(1-stance)
            ankle.y = .5*step-step*stage_time(swing)
            ankle.z += lift*(math.sin(math.pi*swing)**1.3)
        targets[side] = ankle

    hips = bones['Hips']
    hips.rotation_quaternion = rest['Hips'].inverted() @ (
        Quaternion((0,0,1), math.sin(math.tau*phase)*(.065 if velocity else .017)) @
        Quaternion((0,1,0), math.cos(math.tau*phase)*(.020 if velocity else .007)) @ rest['Hips'])
    hips.location = zero
    bpy.context.view_layer.update()
    x = (math.sin(math.tau*phase)*.019) if velocity else math.sin(math.tau*phase)*.006
    z = hip_height + (.014 if velocity else .005)*math.cos(math.tau*(phase*2-.12))
    for side,ankle in targets.items():
        thigh = bones[side+'UpLeg']
        hip_delta = thigh.head - hips.head
        hip_xy = Vector((x+hip_delta.x,hip_delta.y,0))
        delta = Vector((ankle.x,ankle.y,0))-hip_xy
        stretch = (thigh.bone.length+bones[side+'Leg'].bone.length)*.982
        maxz = ankle.z + math.sqrt(max(.035,stretch**2-delta.length_squared))-hip_delta.z
        z = min(z,maxz)
    center=Vector((x,hips.bone.head_local.y,z))
    hips.location = rest['Hips'].inverted() @ (center-hips.bone.head_local)
    bpy.context.view_layer.update()
    for side,ankle in targets.items():
        pose_leg(side,ankle,.043 if side=='Left' else -.043)
        cycle=(phase+(0 if side=='Left' else .5))%1
        if velocity and cycle>stance:
            t=(cycle-stance)/(1-stance)
            roll=.22*math.sin(math.tau*t)*math.sin(math.pi*t)
            foot=bones[side+'Foot']
            set_world_rotation(foot,Quaternion((1,0,0),roll) @ foot.matrix.to_quaternion())
    return snapshot()

def sword_phrase(keys, phase, direction):
    pose = interpolate(keys, phase)
    # The shoulders initiate the cut, the elbow follows and the wrist settles last.
    for bone, lag in [('RightForeArm', .025), ('RightHand', .045)]:
        delayed = interpolate(keys, max(0, phase - lag * math.sin(math.pi * phase)))
        pose[bone] = delayed[bone]
    envelope = math.sin(math.pi * phase)**2
    twist = direction * envelope * math.sin(math.tau * (phase - .34))
    for bone, angle in [('Spine', .11), ('Spine01', .15), ('Head', -.07)]:
        if bone in pose:
            loc, rot = pose[bone]
            axis = rest[bone].inverted() @ Vector((0,0,1))
            pose[bone] = (loc, rot @ Quaternion(axis, angle * twist))
    return pose

def interpolate(keys,t):
    for (a,p),(b,q) in zip(keys,keys[1:]):
        if t<=b:
            weight=(t-a)/(b-a)
            return blend(p,q,.82*weight+.18*stage_time(weight))
    return keys[-1][1]

# Capture the old upper-body motion before creating new actions.
guard_body = small_guard(sample('Idle',1))
stand = grounded_gait('Idle',0,1.6,0,1,0,.925,.10,'Idle')
source_attacks={f:small_guard(sample('Attack',f)) for f in (0,2,4,6,8,10,12,14,16,18)}
def attack_pose(frame,weight=1):
    return blend(stand,source_attacks[frame],weight)

attacks = {
    'Attack': [
        (0,stand),(.12,attack_pose(2,.54)),(.26,attack_pose(4,.91)),
        (.39,attack_pose(6,.97)),(.51,attack_pose(8)),(.59,attack_pose(10,.88)),
        (.74,attack_pose(10,.53)),(1,stand)],
    'Attack2': [
        (0,attack_pose(10,.27)),(.24,attack_pose(10,.81)),(.38,attack_pose(8)),
        (.52,attack_pose(6,.99)),(.59,attack_pose(4,.88)),(.76,attack_pose(2,.40)),(1,stand)],
    'Attack3': [
        (0,stand),(.24,attack_pose(16,.82)),(.38,attack_pose(14,.70)),
        (.48,attack_pose(18,.96)),(.57,attack_pose(8,.94)),(.69,attack_pose(10,.66)),(1,stand)],
}

clips={}
checks={}
def bake(name,frames,pose_at,looped=False):
    poses = []
    for i in range(frames+1):
        if i==frames and looped:
            poses.append(poses[0])
        else:
            poses.append(pose_at(i/frames))
    action=bpy.data.actions.new('Xiake_Motion_'+name)
    action.use_fake_user=True
    rig.animation_data.action=action
    previous={}
    for frame,pose in enumerate(poses):
        scene.frame_set(frame)
        for b in bones:
            loc,rot=pose[b.name]
            rot=rot.copy()
            if b.name in previous:
                rot.make_compatible(previous[b.name])
            previous[b.name]=rot.copy()
            b.rotation_quaternion = rot
            # Analytic leg IK uses the original bone offsets and only hips translate.
            b.location = loc
            b.keyframe_insert('rotation_quaternion',frame=frame,group=b.name)
            if b.name=='Hips' or loc.length>.00001:
                b.keyframe_insert('location',frame=frame,group=b.name)
    clips[name]=action
    checks[name]={'frames':frames,'seconds':frames/30.0,'loop':looped}

gaits=[
    ('Idle',48,0.0,1.0,0.0,.925,.40,'Idle',0.0),
    ('Walk',34,1.80,.60,.115,.915,.48,'Walk',.21),
    ('Jog',23,3.90,.43,.210,.895,.54,'Run',.16),
    ('Run',19,5.80,.37,.285,.87,.68,'Run',.16),
]
for name,frames,vel,contact,lift,height,weight,source,shift in gaits:
    samples=[]
    def gait_at(t):
        pose=grounded_gait(name,t,frames/30.0,vel,contact,lift,height,weight,source,shift)
        samples.append([round(bones[side+'Foot'].head.z,5) for side in ('Left','Right')])
        return pose
    bake(name,frames,gait_at,True)
    feet = [[value for i,zs in enumerate(samples) if (i/frames+side*.5)%1<contact for value in [zs[side]]]
            for side in (0,1)]
    checks[name]['stance_ankle_variation_cm']=[round(100*(max(track)-min(track)),3) for track in feet]
    assert max(checks[name]['stance_ankle_variation_cm'])<.25, checks[name]

for name,keys in attacks.items():
    bake(name,24,lambda t:sword_phrase(keys,t,-1 if name=="Attack2" else 1))

def with_guard_edges(name,t,enter,leave):
    sampled = small_guard(sample_exact(name,t))
    weight = stage_time(min(1,t/enter))*stage_time(min(1,(1-t)/leave))
    return blend(stand,sampled,weight)
bake('Cast',28,lambda t:with_guard_edges('Cast',t,.13,.28))
bake('Dodge',20,lambda t:with_guard_edges('Dodge',t,.16,.25))
bake('Hit',16,lambda t:with_guard_edges('Hit',t,.14,.20))
bake('Death',66,lambda t:blend(stand,sample_exact('Death',t),stage_time(min(1,t/.16))))

# Keep a Blender review file with all actions, in original meter units.
rig.animation_data.action=clips['Idle']
rig.animation_data.action_slot=clips['Idle'].slots[0]
scene.frame_set(0)
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'XiakeMotion.blend'))

# Animation-only FBXs keep the established skeleton, units and root name.
bpy.ops.object.select_all(action='DESELECT')
rig.select_set(True)
bpy.context.view_layer.objects.active=rig
rig.animation_data.action=None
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
    out=OUT/('A_Xiake_'+name+'.fbx')
    bpy.ops.export_scene.fbx(filepath=str(out),use_selection=True,object_types={'ARMATURE'},
                             axis_forward='-Z',axis_up='Y',apply_scale_options='FBX_SCALE_UNITS',
                             add_leaf_bones=False,use_armature_deform_only=True,armature_nodetype='NULL',
                             bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,
                             bake_anim_simplify_factor=0)
    assert out.stat().st_size>0
(OUT/'motion-export.json').write_text(json.dumps(checks,indent=2))
print('XIAKE_MOTION_EXPORT_OK',json.dumps(checks),flush=True)
