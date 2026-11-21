#include "Combat/CombatRules.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace wuxia;
static void advance(Fighter& f, double duration) { f.Tick(duration); }

int main()
{
    const Skill slash{15, 0, 0, .16, .18, .24, 165, .30, true};
    const Skill wave{35, 30, 4, .25, .12, .35, 550, .40, false};
    {
        Fighter f;
        assert(f.BeginAttack(slash, 0));
        assert(!f.Active());
        advance(f, .17);
        assert(f.Active());
        assert(f.RegisterHit(101));
        assert(!f.RegisterHit(101));
        assert(f.RegisterHit(102));
        advance(f, .5);
        assert(f.State == Action::Idle);
        assert(f.BeginAttack(slash, 0));
        advance(f, .17);
        assert(f.RegisterHit(101));
    }
    {
        Fighter f;
        f.Energy = 10;
        assert(!f.BeginAttack(wave, 0));
        assert(f.Energy == 10 && f.SpecialCooldown == 0);
        f.Energy = 100;
        assert(f.BeginAttack(wave, 0));
        assert(f.Energy == 70 && f.SpecialCooldown == 4);
        assert(!f.BeginAttack(wave, 0));
        assert(f.Energy == 70);
        advance(f, .8);
        assert(!f.BeginAttack(wave, 0));
        advance(f, 4);
        assert(f.Energy <= f.MaxEnergy && f.Energy >= 0);
        assert(f.BeginAttack(wave, 0));
    }
    {
        Fighter f;
        assert(f.Dodge());
        f.Damage(10);
        assert(f.Health == 90); // startup is vulnerable
        advance(f, .09);
        f.Damage(1000);
        assert(f.Health == 90);
        advance(f, .23);
        f.Damage(10);
        assert(f.Health == 80);
        advance(f, .15);
        assert(f.State == Action::Idle);
        assert(!f.Dodge()); // cooldown still active
        advance(f, .3);
        assert(f.Dodge());
    }
    {
        Fighter f;
        assert(f.BeginAttack(slash, 0));
        assert(!f.QueueCombo());
        advance(f, .32);
        assert(f.QueueCombo());
        assert(!f.QueueCombo());
        assert(f.Tick(.3) == 1);
        assert(f.Tick(.3) == -1); // consume exactly once
        assert(f.BeginAttack(slash, 1));
        advance(f, .32);
        assert(f.QueueCombo());
        f.Damage(1000);
        assert(f.State == Action::Dead);
        assert(f.Tick(1) == -1);
        assert(!f.BeginAttack(slash, 0) && !f.Dodge());
        f.Reset(120, 80);
        assert(f.Health == 120 && f.Energy == 80 && f.State == Action::Idle);
        assert(!f.QueueCombo());
    }
    {
        Fighter f;
        f.Damage(-50);
        assert(f.Health == 100);
        f.Tick(-10);
        assert(f.Health == 100);
        f.Damage(500);
        assert(f.Health == 0);
        advance(f, 10);
        assert(f.Health == 0);
        Skill invalid = slash; invalid.Windup = -1;
        f.Reset();
        assert(!f.BeginAttack(invalid, 0));
    }
    {
        Fighter defender;
        assert(defender.BeginGuard());
        auto parry = defender.Defend(24, true, true);
        assert(parry.Result == Defense::Parry && parry.Damage == 0);
        assert(defender.CounterTime > 0 && defender.Energy == 100);
        auto block = defender.Defend(24, true, true);
        assert(block.Result == Defense::Block && block.Damage == 6 && defender.Energy == 88);
        assert(defender.Defend(24, false, true).Result == Defense::None);
        assert(defender.Defend(24, true, false).Result == Defense::None);
        assert(defender.BeginAttack(slash, 0)); // counter can flow directly from guard
        assert(defender.Current.Damage == slash.Damage * 1.35 && defender.CounterTime == 0);
    }
    {
        Fighter defender;
        assert(defender.BeginGuard());
        advance(defender, .21);
        assert(defender.Defend(30, true, true, true).Result == Defense::Block);
        assert(defender.Energy == 76);
        defender.EndGuard();
        assert(defender.BeginGuard());
        assert(defender.Defend(24, true, true).Result == Defense::Block); // no tap spam
        defender.Energy = 5;
        auto broken = defender.Defend(30, true, true, true);
        assert(broken.Result == Defense::GuardBreak && broken.Damage == 30);
        assert(defender.State == Action::Staggered && defender.Energy == 0);
        assert(!defender.BeginGuard() && !defender.BeginAttack(slash, 0));
        advance(defender, .6);
        assert(defender.State == Action::Idle);
    }
    {
        Fighter defender;
        assert(defender.BeginGuard(false)); // continuing a hold is not a fresh parry
        assert(defender.Defend(20, true, true).Result == Defense::Block);
        defender.EndGuard();
        assert(defender.BeginGuard());
        assert(defender.Defend(20, true, true).Result == Defense::Parry);
    }
    {
        Fighter attacker;
        assert(attacker.BeginAttack(slash, 0));
        advance(attacker, .34);
        assert(attacker.QueueCombo());
        attacker.Stagger(.85);
        assert(!attacker.Active() && !attacker.Buffered && !attacker.Dodge());
        assert(attacker.Tick(.86) == -1 && attacker.State == Action::Idle);
        assert(attacker.BeginAttack(slash, 0));
    }
    {
        Trial t;
        assert(t.AcceptsGameplay());
        assert(t.ElapsedSeconds(9) == 0 && t.Defeated == 0);
        assert(t.Start(2, 10));
        const auto generation = t.Generation;
        assert(!t.Start(2, 11));
        t.Spawned(2, 2, 11);
        assert(!t.EnemyDown(generation - 1, 12));
        assert(t.Defeated == 0);
        assert(!t.EnemyDown(generation, 12));
        assert(t.Remaining == 1 && t.Defeated == 1);
        assert(t.EnemyDown(generation, 14));
        assert(t.Wave == 1 && t.Phase == TrialPhase::Running);
        t.Spawned(1, 1, 14);
        assert(t.ElapsedSeconds(16) == 6 && t.Defeated == 2);
        assert(t.EnemyDown(generation, 21));
        assert(t.Phase == TrialPhase::Won && t.Defeated == 3);
        assert(t.ElapsedSeconds(90) == 11);
        assert(!t.AcceptsGameplay());
        t.Reset();
        assert(t.Phase == TrialPhase::Ready && t.ElapsedSeconds(99) == 0 && t.Defeated == 0);
        assert(t.Start(2, 100));
        assert(!t.EnemyDown(generation, 101));
        t.Fail(102);
        assert(t.Phase == TrialPhase::Lost && t.ElapsedSeconds(120) == 2);
        assert(!t.AcceptsGameplay());
        assert(t.Start(2, 125));
        t.Spawned(1, 2, 126);
        assert(t.Phase == TrialPhase::Error && t.ElapsedSeconds(130) == 1);
        assert(!t.AcceptsGameplay());
    }
    std::cout << "PASS: combat windows, hit deduplication, energy/cooldowns, dodge, guard/parry, counter, combo, death/reset, trial generations and results\n";
}
