"""Measure the playable Rain Market hero's evaluated poses and action transitions."""
import json
import statistics
import time
from pathlib import Path
import unreal

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert levels.load_level('/Game/Wuxia/MarketPolish/Maps/L_RainMarket')
levels.editor_request_begin_play()
boot = time.monotonic()
checks = {}
report = {'scope':'Actual PIE bone trajectories, locomotion, combo, dodge, hit and reset','checks':checks}
stage = 'warmup'
begin = 0.0
walk_samples = []
stop_samples = []
idle_samples = []
attack_samples = []
queue_flags = []
last_time = -1.0

def check(name,value):
    checks[name]=bool(value)
    assert value,name

def finish(error=None):
    report['pass']=not error and all(checks.values())
    if error:
        report['error']=repr(error)
    (root/'Docs/xiake-motion-play.json').write_text(json.dumps(report,indent=2))
    unreal.log('XIAKE_MOTION_PLAY '+json.dumps(report))
    unreal.unregister_slate_post_tick_callback(handle)
    levels.editor_request_end_play()
    unreal.SystemLibrary.quit_editor()

def flat(v):
    return unreal.Vector(v.x,v.y,0)

def offset(mesh,name,pawn):
    return mesh.get_socket_location(name)-pawn.get_actor_location()

def advance(name,now):
    global stage,begin
    stage=name
    begin=now

def tick(delta):
    global last_time, origin, dodge_origin, hit_hand, cast_hand, repeat_hit_origin
    try:
        world = editor.get_game_world()
        if not world:
            if time.monotonic()-boot>45:
                finish(RuntimeError('PIE failed to start'))
            return
        pawn=unreal.GameplayStatics.get_player_pawn(world,0)
        if not pawn:
            if time.monotonic()-boot>45:
                finish(RuntimeError('No possessed character'))
            return
        now=unreal.GameplayStatics.get_time_seconds(world)
        if now<=last_time:
            return
        dt=now-last_time
        last_time=now
        elapsed=now-begin
        mesh=pawn.get_component_by_class(unreal.SkeletalMeshComponent)
        combat=pawn.get_component_by_class(unreal.WuxiaCombatComponent)
        attrs=pawn.get_component_by_class(unreal.WuxiaAttributes)
        move=pawn.get_component_by_class(unreal.CharacterMovementComponent)
        loc=pawn.get_actor_location()
        hand=offset(mesh,'RightHand',pawn)
        if stage=='warmup':
            if now<1.0:
                return
            animator=mesh.get_anim_instance()
            check('native_pose_blending_active',animator and animator.get_class().get_name()=='WuxiaMotionAnimInstance')
            check('hero_polished_mesh_retained',mesh.get_editor_property('skeletal_mesh_asset').get_name()=='SK_Xiake_Polished')
            advance('idle',now)
            return
        if stage=='idle':
            idle_samples.append([offset(mesh,b,pawn).z for b in ('LeftFoot','RightFoot')])
            if elapsed<.70:
                return
            variation = [round(max(track)-min(track),3) for track in zip(*idle_samples)]
            report['idle_ankle_vertical_travel_cm']=variation
            check('idle_feet_remain_planted',max(variation)<1.0)
            origin=loc
            advance('jog',now)
            return
        if stage=='jog':
            walking=[mesh.get_socket_location(b) for b in ('LeftFoot','RightFoot')]
            if elapsed>.5:
                walk_samples.append((walking,loc,dt))
            if elapsed<1.35:
                pawn.add_movement_input(unreal.Vector(0,1,0),1,False)
                return
            check('character_moves_at_normal_speed',loc.y-origin.y>325)
            slip=[]
            foot_ground=[statistics.median([p[i] for p in idle_samples]) for i in (0,1)]
            for (a,old,_),(b,new,step) in zip(walk_samples,walk_samples[1:]):
                if not .004<step<.040:
                    continue
                for i in (0,1):
                    if max(abs(a[i].z-old.z-foot_ground[i]),abs(b[i].z-new.z-foot_ground[i]))<1.5:
                        slip.append(flat(b[i]-a[i]).length())
            check('stance_foot_travel_measured',len(slip)>5)
            slip_median=statistics.median(slip)
            report['jog_stance_median_slip_cm_per_frame']=round(slip_median,3)
            report['jog_stance_sample_count']=len(slip)
            check('jog_foot_stability',slip_median<2.6)
            move.set_editor_property('max_walk_speed',580.0)
            advance('sprint',now)
            return
        if stage=='sprint':
            if elapsed<.64:
                pawn.add_movement_input(unreal.Vector(0,1,0),1,False)
                return
            check('sprint_reaches_running_speed',flat(pawn.get_velocity()).length()>495)
            stop_samples.append((hand,dt))
            advance('brake',now)
            return
        if stage=='brake':
            stop_samples.append((hand,dt))
            if elapsed<.64:
                return
            jumps=[(b-a).length() for (a,_),(b,d) in zip(stop_samples,stop_samples[1:]) if d<.041]
            report['stop_largest_hand_step_cm']=round(max(jumps),2)
            check('run_stop_does_not_snap_pose',max(jumps)<27.0 and flat(pawn.get_velocity()).length()<4)
            move.set_editor_property('max_walk_speed',390.0)
            check('first_slash_starts',combat.attack(False))
            advance('combo',now)
            return
        if stage=='combo':
            attack_samples.append((elapsed,hand))
            next_queue=(.355,.955)
            if len(queue_flags)<2 and elapsed>=next_queue[len(queue_flags)]:
                queue_flags.append(combat.attack(False))
            if elapsed<2.04:
                return
            check('both_combo_inputs_accepted',all(queue_flags) and len(queue_flags)==2)
            hand_ranges=[]
            for start,stop in [(0,.59),(.59,1.20),(1.20,1.86)]:
                xs=[h for t,h in attack_samples if start<t<stop]
                hand_ranges.append(max((p-xs[0]).length() for p in xs))
            report['combo_hand_arcs_cm']=[round(d,1) for d in hand_ranges]
            check('all_three_slashes_move_the_sword_hand',min(hand_ranges)>29.0)
            cast_hand=hand
            check('special_cast_starts',combat.attack(True))
            advance('cast',now)
            return
        if stage=='cast':
            if .29<=elapsed<.37 and 'cast_animates' not in checks:
                check('cast_animates',(hand-cast_hand).length()>8.0)
            if elapsed<.87:
                return
            check('cast_pose_was_sampled','cast_animates' in checks)
            energy=attrs.energy()
            dodge_origin=loc
            check('dodge_accepted',combat.dodge(unreal.Vector(0,-1,0)))
            check('dodge_energy_charged',attrs.energy()<=energy-19)
            advance('dodge',now)
            return
        if stage=='dodge':
            if elapsed<.72:
                return
            check('dodge_moves_character',(flat(loc-dodge_origin)).length()>100)
            hit=unreal.WuxiaHit()
            hit.damage=8
            hit.direction=unreal.Vector(0,-1,0)
            hit.point=loc
            hit_hand=hand
            check('hit_reaction_triggered',pawn.receive_wuxia_hit(hit)>0)
            advance('hit',now)
            return
        if stage=='hit':
            if elapsed<.105:
                return
            check('actual_hit_reaction_moves_pose',(hand-hit_hand).length()>2.0)
            hit=unreal.WuxiaHit()
            hit.damage=5
            hit.point=loc
            hit.direction=unreal.Vector(0,-1,0)
            repeat_hit_origin=hand
            check('second_hit_during_reaction_is_applied',pawn.receive_wuxia_hit(hit)>0)
            advance('repeat_hit',now)
            return
        if stage=='repeat_hit':
            if elapsed<.045:
                travel=(hand-repeat_hit_origin).length()
                report['repeat_hit_first_frames_hand_step_cm']=round(travel,2)
                check('repeat_hit_does_not_snap_pose',travel<6.5)
                return
            if elapsed<.18:
                return
            check('repeat_hit_pose_was_sampled','repeat_hit_does_not_snap_pose' in checks)
            attrs.damage(10000.0)
            check('death_state_applied',not attrs.is_alive())
            advance('death',now)
            return
        if stage=='death':
            if elapsed<.85:
                return
            check('death_animates_body',offset(mesh,'Head',pawn).z<50.0)
            director=unreal.GameplayStatics.get_actor_of_class(world,unreal.WuxiaTrialDirector)
            director.restart()
            advance('reset',now)
            return
        if elapsed<.35:
            return
        check('reset_returns_to_standing_pose',attrs.is_alive() and offset(mesh,'Head',pawn).z>58.0)
        finish()
    except Exception as error:
        finish(error)

handle=unreal.register_slate_post_tick_callback(tick)
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
