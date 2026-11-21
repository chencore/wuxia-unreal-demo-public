#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_set>

// This engine-independent code is also used by the actual Unreal combat component.
namespace wuxia {
enum class Action { Idle, Attacking, Dodging, Dead, Guarding, Staggered };
enum class Defense { None, Block, Parry, GuardBreak };
struct DefenseOutcome {
    Defense Result;
    double Damage;
};
struct Skill {
    double Damage = 15, Cost = 0, Cooldown = 0;
    double Windup = .16, ActiveTime = .18, Recovery = .24;
    double Range = 165, BufferOpen = .30;
    bool Melee = true, Heavy = false;
    double Duration() const { return Windup + ActiveTime + Recovery; }
    bool Valid() const {
        return std::isfinite(Damage) && Damage >= 0 && std::isfinite(Cost) && Cost >= 0
            && std::isfinite(Cooldown) && Cooldown >= 0 && std::isfinite(Windup) && Windup >= 0
            && std::isfinite(ActiveTime) && ActiveTime > 0 && std::isfinite(Recovery) && Recovery >= 0
            && std::isfinite(Range) && Range > 0 && std::isfinite(BufferOpen) && BufferOpen >= 0;
    }
};
struct Fighter {
    Action State = Action::Idle;
    double MaxHealth = 100, Health = 100, MaxEnergy = 100, Energy = 100;
    double Elapsed = 0, SpecialCooldown = 0, DodgeCooldown = 0, SinceSpend = 0;
    double ParryCooldown = 0, CounterTime = 0, StaggerDuration = 0;
    int Combo = 0;
    Skill Current;
    bool Buffered = false, ParryArmed = false;
    std::unordered_set<std::uint32_t> Hits;

    void Reset(double hp = 100, double energy = 100) {
        *this = Fighter{};
        MaxHealth = Health = std::max(1.0, hp);
        MaxEnergy = Energy = std::max(0.0, energy);
    }
    bool BeginAttack(const Skill& skill, int combo) {
        const bool Counter = CounterTime > 0 && skill.Melee;
        if ((State != Action::Idle && !(State == Action::Guarding && Counter)) ||
            !skill.Valid() || Energy < skill.Cost || (!skill.Melee && SpecialCooldown > 0))
            return false;
        Current = skill;
        if (Counter) {
            Current.Damage *= 1.35;
            CounterTime = 0;
        }
        ParryArmed = false; Combo = std::clamp(combo, 0, 2);
        Energy -= skill.Cost; SinceSpend = 0;
        if (!skill.Melee) SpecialCooldown = skill.Cooldown;
        Elapsed = 0; Buffered = false; Hits.clear(); State = Action::Attacking;
        return true;
    }
    bool Active() const {
        return State == Action::Attacking && Elapsed >= Current.Windup
            && Elapsed < Current.Windup + Current.ActiveTime;
    }
    bool RegisterHit(std::uint32_t target) { return Active() && Hits.insert(target).second; }
    bool QueueCombo() {
        if (State != Action::Attacking || !Current.Melee || Buffered
            || Elapsed < Current.BufferOpen || Elapsed >= Current.Duration()) return false;
        Buffered = true; return true;
    }
    bool Dodge() {
        if (State != Action::Idle || Energy < 20 || DodgeCooldown > 0) return false;
        Energy -= 20; SinceSpend = 0; DodgeCooldown = .7; Elapsed = 0;
        Buffered = false; State = Action::Dodging; return true;
    }
    bool BeginGuard(bool tryParry = true) {
        if (State != Action::Idle || Energy <= 0) return false;
        State = Action::Guarding;
        Elapsed = 0;
        ParryArmed = tryParry && ParryCooldown <= 0;
        if (ParryArmed) ParryCooldown = .50;
        return true;
    }
    void EndGuard() {
        if (State == Action::Guarding) State = Action::Idle;
        ParryArmed = false;
    }
    void Stagger(double duration) {
        if (State == Action::Dead || !std::isfinite(duration) || duration <= 0) return;
        State = Action::Staggered;
        StaggerDuration = duration;
        Elapsed = 0;
        Buffered = ParryArmed = false;
        CounterTime = 0;
        Hits.clear();
    }
    DefenseOutcome Defend(double amount, bool frontal, bool melee, bool heavy = false) {
        if (State != Action::Guarding || !frontal || !melee ||
            !std::isfinite(amount) || amount <= 0) return {Defense::None,amount};
        if (ParryArmed && Elapsed < .18) {
            ParryArmed = false;
            CounterTime = .95;
            return {Defense::Parry,0};
        }
        const double cost = heavy ? 24.0 : 12.0;
        SinceSpend = 0;
        if (Energy < cost) {
            Energy = 0;
            Stagger(.52);
            return {Defense::GuardBreak,amount};
        }
        Energy -= cost;
        return {Defense::Block,amount * (heavy ? .40 : .25)};
    }
    bool Invulnerable() const { return State == Action::Dodging && Elapsed >= .08 && Elapsed < .30; }
    double Damage(double amount) {
        if (State == Action::Dead || Invulnerable() || !std::isfinite(amount) || amount <= 0) return 0;
        const double taken = std::min(Health, amount); Health -= taken;
        if (Health <= 0) { State = Action::Dead; Buffered = false; Hits.clear(); }
        return taken;
    }
    int Tick(double dt) {
        if (!std::isfinite(dt) || dt <= 0 || State == Action::Dead) return -1;
        SpecialCooldown = std::max(0.0, SpecialCooldown - dt);
        DodgeCooldown = std::max(0.0, DodgeCooldown - dt);
        ParryCooldown = std::max(0.0, ParryCooldown - dt);
        CounterTime = std::max(0.0, CounterTime - dt);
        const double regenTime = std::max(0.0, SinceSpend + dt - 1) - std::max(0.0, SinceSpend - 1);
        SinceSpend += dt; Energy = std::min(MaxEnergy, Energy + regenTime * 15);
        Elapsed += dt;
        if (State == Action::Attacking && Elapsed >= Current.Duration()) {
            const int next = Buffered && Current.Melee ? (Combo + 1) % 3 : -1;
            Buffered = false; State = Action::Idle; Hits.clear(); return next;
        }
        if (State == Action::Dodging && Elapsed >= .45) State = Action::Idle;
        if (State == Action::Staggered && Elapsed >= StaggerDuration) State = Action::Idle;
        return -1;
    }
};
enum class TrialPhase { Ready, Running, Won, Lost, Error };
struct Trial {
    TrialPhase Phase = TrialPhase::Ready;
    std::uint32_t Generation = 0;
    int Wave = 0, Remaining = 0, WaveCount = 0, Defeated = 0;

    bool AcceptsGameplay() const { return Phase == TrialPhase::Ready || Phase == TrialPhase::Running; }

    void Reset() {
        Phase = TrialPhase::Ready;
        Wave = Remaining = WaveCount = Defeated = 0;
        StartedAt = FinishedAfter = 0;
    }

    bool Start(int waves, double now) {
        if (Phase == TrialPhase::Running || waves <= 0) return false;
        Reset();
        ++Generation;
        WaveCount = waves;
        StartedAt = now;
        Phase = TrialPhase::Running;
        return true;
    }

    double ElapsedSeconds(double now) const {
        return Phase == TrialPhase::Running ? std::max(0.0, now - StartedAt) : FinishedAfter;
    }

    void Spawned(int count, int expected, double now) {
        if (Phase != TrialPhase::Running) return;
        Remaining = count;
        if (count <= 0 || count != expected) Finish(TrialPhase::Error, now);
    }

    bool EnemyDown(std::uint32_t generation, double now) {
        if (generation != Generation || Phase != TrialPhase::Running || Remaining <= 0) return false;
        ++Defeated;
        if (--Remaining > 0) return false;
        if (++Wave >= WaveCount) Finish(TrialPhase::Won, now);
        return true;
    }

    void Fail(double now) {
        if (Phase == TrialPhase::Running) Finish(TrialPhase::Lost, now);
        else if (Phase == TrialPhase::Ready) Phase = TrialPhase::Lost;
    }

private:
    double StartedAt = 0;
    double FinishedAfter = 0;

    void Finish(TrialPhase phase, double now) {
        FinishedAfter = ElapsedSeconds(now);
        Phase = phase;
    }
};
}
