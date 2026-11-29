"""Drive guard input against the actual second-wave Rain Market enemy."""
import json
import time
from pathlib import Path
import unreal

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert levels.load_level('/Game/Wuxia/MarketPolish/Maps/L_RainMarket')
levels.editor_request_begin_play()
boot = time.monotonic()
stage = 'start'
checks = {}
report = {'scope':'Actual Rain Market PIE duel using the mapped Guard action and real sweeps','checks':checks}

def check(name, outcome):
    checks[name] = bool(outcome)
    assert outcome, name

def finish(error=None):
    report['pass'] = not error and all(checks.values())
    if error:
        report['error'] = repr(error)
    (root/'Docs/market-defense-validation.json').write_text(json.dumps(report,indent=2))
    unreal.log('WUXIA_DEFENSE_PLAY '+json.dumps(report))
    unreal.unregister_slate_post_tick_callback(handle)
    levels.editor_request_end_play()
    unreal.SystemLibrary.quit_editor()

def hold_guard():
    inputs.inject_input_vector_for_action(guard_action,unreal.Vector(1,0,0),[],[])

def attrs(actor):
    return actor.get_component_by_class(unreal.WuxiaAttributes)

def hand_relative(actor):
    mesh = actor.get_component_by_class(unreal.SkeletalMeshComponent)
    return mesh.get_socket_location('RightHand')-actor.get_actor_location()

def tick(delta):
    global stage, inputs, guard_action, captain, stage_time, health_before_parry, captain_health, hand_idle, captain_hand_z
    try:
        world = editor.get_game_world()
        hero = unreal.GameplayStatics.get_player_pawn(world,0) if world else None
        if not hero:
            if time.monotonic()-boot>45:
                finish(RuntimeError('PIE did not spawn a hero'))
            return
        now = unreal.GameplayStatics.get_time_seconds(world)
        if now>35:
            finish(RuntimeError('Combat test timed out at '+stage))
            return
        director=unreal.GameplayStatics.get_actor_of_class(world,unreal.WuxiaTrialDirector)
        pc=unreal.GameplayStatics.get_player_controller(world,0)
        if stage=='start':
            if now<1:
                return
            guard_action=unreal.find_object(pc,'Guard',unreal.InputAction)
            inputs=next((s for s in unreal.ObjectIterator(unreal.EnhancedInputLocalPlayerSubsystem)
                         if s.query_keys_mapped_to_action(guard_action)),None)
            check('right_mouse_is_mapped_to_guard',inputs and any(
                str(key.get_editor_property('key_name'))=='RightMouseButton'
                for key in inputs.query_keys_mapped_to_action(guard_action)))
            director.start_trial()
            fighters=[a for a in unreal.GameplayStatics.get_all_actors_of_class(world,unreal.WuxiaCharacter) if a!=hero and attrs(a).is_alive()]
            check('first_wave_contains_two_wardens',len(fighters)==2)
            for a in fighters:
                attrs(a).damage(10000)
            fighters=[a for a in unreal.GameplayStatics.get_all_actors_of_class(world,unreal.WuxiaCharacter) if a!=hero and attrs(a).is_alive()]
            check('second_wave_is_configured_captain',len(fighters)==1 and abs(attrs(fighters[0]).health()-148)<.1)
            captain=fighters[0]
            loc=captain.get_actor_location()
            hero.set_actor_location(loc-unreal.Vector(0,145,0),False,True)
            pc.set_control_rotation(unreal.Rotator(pitch=-15,yaw=90,roll=0))
            hero.set_actor_rotation(unreal.Rotator(pitch=0,yaw=90,roll=0),True)
            hand_idle=hand_relative(hero)
            captain_hand_z=0.0
            stage='first_charge'
            return

        progress=captain.heavy_windup_progress()
        if stage=='first_charge':
            if progress<0:
                return
            check('captain_telegraphs_before_damage',progress<.25 and attrs(hero).health()==100)
            hold_guard()
            stage='block'
            return

        if stage=='block':
            hold_guard()
            if progress>.25:
                captain_hand_z=max(captain_hand_z,hand_relative(captain).z)
            hp=attrs(hero).health()
            if hp>=99.99:
                return
            report['guard_chip_damage']=round(100-hp,2)
            report['captain_raised_hand_cm_above_capsule_center']=round(captain_hand_z,2)
            check('captain_visibly_raises_weapon',captain_hand_z>68)
            check('guard_animates_held_sword',(hand_relative(hero)-hand_idle).length()>18)
            check('heavy_guard_reduces_health_damage',abs(100-hp-14.28)<.3)
            check('heavy_guard_costs_energy',abs(attrs(hero).energy()-76)<.25)
            check('guard_feedback_is_visible',hero.defense_cue()=='已格挡')
            stage='second_charge'
            return

        if stage=='second_charge':
            if progress<.90:
                return
            health_before_parry=attrs(hero).health()
            captain_health=attrs(captain).health()
            hold_guard()
            stage='parry'
            return

        if stage=='parry':
            hold_guard()
            if '左键反击' not in hero.defense_cue():
                if attrs(hero).health()<health_before_parry-.01:
                    finish(AssertionError('Late guard failed to parry'))
                return
            check('timed_deflection_prevents_damage',attrs(hero).health()==health_before_parry)
            check('deflection_interrupts_captain',not captain.can_move() and captain.heavy_windup_progress()<0)
            combat=hero.get_component_by_class(unreal.WuxiaCombatComponent)
            check('counter_starts_from_guard',combat.attack(False))
            stage='counter'
            stage_time=now
            return

        if stage in ('counter','stagger','held_guard'):
            hold_guard()
        if stage=='counter' and now-stage_time>.40:
            damage=captain_health-attrs(captain).health()
            report['counter_damage']=round(damage,2)
            check('counter_bonus_applies_to_real_hit',abs(damage-20.25)<.25)
            stage='stagger'
            return

        if stage=='stagger' and now-stage_time>.73:
            check('captain_stays_open_after_deflection',not captain.can_move())
            stage='held_guard'
            return

        if stage=='held_guard' and now-stage_time>.92:
            check('held_guard_resumes_after_counter_recovery',hero.defense_cue()=='架势已立')
            stage='release'
            stage_time=now
            return

        if stage=='release' and now-stage_time>.14:
            check('releasing_guard_restores_movement',hero.can_move())
            director.restart()
            check('restart_clears_guard_and_counter',attrs(hero).health()==100 and hero.can_move() and not hero.defense_cue())
            finish()
    except Exception as error:
        finish(error)

handle=unreal.register_slate_post_tick_callback(tick)
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
