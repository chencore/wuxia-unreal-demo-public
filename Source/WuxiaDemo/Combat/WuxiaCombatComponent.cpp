#include "Combat/WuxiaCombatComponent.h"
#include "Characters/WuxiaCharacter.h"
#include "Combat/WuxiaAttributes.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

UWuxiaCombatComponent::UWuxiaCombatComponent() { PrimaryComponentTick.bCanEverTick = true; }
void UWuxiaCombatComponent::BeginPlay() { Super::BeginPlay(); Fighter = Cast<AWuxiaCharacter>(GetOwner()); }
bool UWuxiaCombatComponent::BeginBasic(int32 Index)
{
    if (!Fighter) return false;
    FWuxiaStrike Data;
    if (BasicSkills.IsValidIndex(Index) && BasicSkills[Index]) Data = BasicSkills[Index]->Strike;
    else { Data.Damage = Index == 0 ? 15 : Index == 1 ? 18 : 25; Data.Recovery += Index * .04f; }
    if (!Fighter->Attributes->Rules.BeginAttack(Data.Rules(), Index)) return false;
    bHadActiveSample = false;
    Fighter->OnAttackStarted(Index, false);
    return true;
}
bool UWuxiaCombatComponent::Attack(bool bSpecial)
{
    if (!Fighter || !Fighter->Attributes->IsAlive()) return false;
    auto& R = Fighter->Attributes->Rules;
    if (!bSpecial && R.State == wuxia::Action::Attacking) return R.QueueCombo();
    if (!bSpecial) return BeginBasic(0);
    FWuxiaStrike Data;
    if (SpecialSkill) Data = SpecialSkill->Strike;
    else { Data.Damage = 35; Data.Cost = 30; Data.Cooldown = 4; Data.Windup = .25f;
        Data.ActiveTime = .12f; Data.Recovery = .35f; Data.Range = 550; Data.bMelee = false; }
    if (!R.BeginAttack(Data.Rules(), 0)) return false;
    bHadActiveSample = false; Fighter->OnAttackStarted(0, true); return true;
}
bool UWuxiaCombatComponent::Dodge(FVector Direction)
{
    if (!Fighter || !Fighter->Attributes->Rules.Dodge()) return false;
    Direction.Z = 0;
    DodgeDirection = Direction.GetSafeNormal();
    if (DodgeDirection.IsNearlyZero()) DodgeDirection = -Fighter->GetActorForwardVector();
    Fighter->OnDodgeStarted(); return true;
}
float UWuxiaCombatComponent::AttackProgress() const
{
    if (!Fighter || Fighter->Attributes->Rules.State != wuxia::Action::Attacking) return 0;
    const auto& R = Fighter->Attributes->Rules;
    return FMath::Clamp(float((R.Elapsed - R.Current.Windup) / R.Current.ActiveTime), 0.f, 1.f);
}
void UWuxiaCombatComponent::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Function)
{
    Super::TickComponent(Delta, Type, Function);
    if (!Fighter || !Fighter->Attributes->IsAlive()) return;
    auto& R = Fighter->Attributes->Rules;
    // Substeps prevent low frame rates from skipping a short hit window.
    float Remaining = FMath::Min(Delta, .25f);
    while (Remaining > KINDA_SMALL_NUMBER) {
        const float Step = FMath::Min(Remaining, 1.f / 120.f); Remaining -= Step;
        const int32 Chain = R.Tick(Step);
        if (Chain >= 0) BeginBasic(Chain);
        if (R.Active()) TraceAttack(); else bHadActiveSample = false;
    }
    if (R.State == wuxia::Action::Dodging) {
        FVector Velocity = DodgeDirection * 920; Velocity.Z = Fighter->GetCharacterMovement()->Velocity.Z;
        Fighter->GetCharacterMovement()->Velocity = Velocity;
    }
}
void UWuxiaCombatComponent::ApplyTo(AActor* Target, const FVector& Point)
{
    if (!IsValid(Target) || Target == Fighter || !Target->Implements<UWuxiaDamageable>()) return;
    if (IWuxiaDamageable::Execute_GetWuxiaTeam(Target) == Fighter->Team) return;
    auto& R = Fighter->Attributes->Rules;
    FHitResult Wall;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WuxiaVisibility), false, Fighter);
    if (GetWorld()->LineTraceSingleByChannel(Wall, Fighter->GetActorLocation(), Point, ECC_Visibility, Params)
        && Wall.GetActor() != Target) return;
    if (!R.RegisterHit(Target->GetUniqueID())) return;
    FWuxiaHit Hit; Hit.Source = Fighter; Hit.Damage = R.Current.Damage * DamageMultiplier;
    Hit.bMelee = R.Current.Melee; Hit.bHeavy = R.Current.Heavy;
    Hit.Point = Point; Hit.Direction = (Target->GetActorLocation() - Fighter->GetActorLocation()).GetSafeNormal2D();
    if (IWuxiaDamageable::Execute_ReceiveWuxiaHit(Target, Hit) > 0) {
        Fighter->OnHitLanded(Point);
        DrawDebugSphere(GetWorld(), Point, 18, 8, FColor(230,220,144), false, .13f, 0, 2);
    }
}
void UWuxiaCombatComponent::TraceAttack()
{
    auto& R = Fighter->Attributes->Rules;
    const FVector Origin = Fighter->GetActorLocation() + FVector(0,0,5);
    const float HalfArc = R.Current.Heavy ? 50.f : 85.f;
    const float Angle = FMath::Lerp(-HalfArc, HalfArc, AttackProgress()) * ((R.Combo % 2) ? -1 : 1);
    const FVector Aim = Fighter->GetActorForwardVector().RotateAngleAxis(Angle, FVector::UpVector);
    const FVector Base = Origin + Aim * 28;
    const FVector Tip = Origin + Aim * R.Current.Range;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WuxiaSword), false, Fighter);
    if (R.Current.Melee) {
        TArray<FHitResult> Hits;
        // Current blade plus swept base/tip from the previous substep.
        GetWorld()->SweepMultiByChannel(Hits, Base, Tip, FQuat::Identity, ECC_Visibility,
            FCollisionShape::MakeSphere(22), Params);
        for (const auto& Hit : Hits) ApplyTo(Hit.GetActor(), Hit.ImpactPoint);
        if (bHadActiveSample) {
            Hits.Reset();
            GetWorld()->SweepMultiByChannel(Hits, PreviousTip, Tip, FQuat::Identity, ECC_Visibility,
                FCollisionShape::MakeSphere(24), Params);
            for (const auto& Hit : Hits) ApplyTo(Hit.GetActor(), Hit.ImpactPoint);
            Hits.Reset();
            GetWorld()->SweepMultiByChannel(Hits, PreviousBase, Base, FQuat::Identity, ECC_Visibility,
                FCollisionShape::MakeSphere(20), Params);
            for (const auto& Hit : Hits) ApplyTo(Hit.GetActor(), Hit.ImpactPoint);
        }
        if (R.Active()) DrawDebugLine(GetWorld(), Base, Tip, R.Current.Heavy ? FColor(255,132,46) : FColor(85,230,238), false, .09f, 0, 3);
    } else {
        for (TActorIterator<AActor> It(GetWorld()); It; ++It) {
            if (!It->Implements<UWuxiaDamageable>()) continue;
            const FVector To = It->GetActorLocation() - Origin;
            if (To.Size2D() <= R.Current.Range && FMath::Abs(To.Z) < 160
                && FVector::DotProduct(To.GetSafeNormal2D(), Fighter->GetActorForwardVector()) > .64f)
                ApplyTo(*It, It->GetActorLocation());
        }
        DrawDebugCone(GetWorld(), Origin, Fighter->GetActorForwardVector(), R.Current.Range,
            .65f,.04f,16,FColor(90,240,220),false,.10f,0,2);
    }
    PreviousBase = Base; PreviousTip = Tip; bHadActiveSample = true;
}
