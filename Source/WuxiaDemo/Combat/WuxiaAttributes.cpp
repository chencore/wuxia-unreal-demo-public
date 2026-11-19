#include "Combat/WuxiaAttributes.h"

void UWuxiaAttributes::Reset(float HP, float MP) { Rules.Reset(HP, MP); }
float UWuxiaAttributes::Damage(float Amount)
{
    const bool WasAlive = IsAlive();
    const float Taken = Rules.Damage(Amount);
    if (Taken > 0) OnDamaged.Broadcast(Taken);
    if (WasAlive && !IsAlive()) OnDied.Broadcast(GetOwner());
    return Taken;
}

float UWuxiaAttributes::Heal(float Amount)
{
    if (!IsAlive() || !FMath::IsFinite(Amount) || Amount <= 0.f) return 0.f;
    const double Restored = FMath::Min(double(Amount), Rules.MaxHealth - Rules.Health);
    Rules.Health += Restored;
    return float(Restored);
}
