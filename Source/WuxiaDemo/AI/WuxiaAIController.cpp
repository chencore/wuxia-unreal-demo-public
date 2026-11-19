#include "AI/WuxiaAIController.h"
#include "Characters/WuxiaCharacter.h"
#include "Combat/WuxiaAttributes.h"
#include "Combat/WuxiaCombatComponent.h"
#include "Trial/WuxiaTrialDirector.h"
#include "Kismet/GameplayStatics.h"

AWuxiaAIController::AWuxiaAIController() { PrimaryActorTick.bCanEverTick=true; PrimaryActorTick.TickInterval=.08f; }
void AWuxiaAIController::Tick(float Delta)
{
    Super::Tick(Delta);
    auto* Self=Cast<AWuxiaCharacter>(GetPawn());
    auto* Hero=Cast<AWuxiaCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* Trial=AWuxiaTrialDirector::Find(GetWorld());
    if (!Self || !Hero || !Self->Attributes->IsAlive() || !Hero->Attributes->IsAlive()
        || !Trial || Trial->State.Phase!=wuxia::TrialPhase::Running) {
        StopMovement(); if (Self) Self->bWarning=false; return;
    }
    const FVector To=Hero->GetActorLocation()-Self->GetActorLocation();
    const float Range=Definition && Definition->Skill ? Definition->Skill->Strike.Range : 165;
    if (!Self->CanMove()) {
        StopMovement();
        Self->bWarning=false;
        WarningRemaining=-1;
        return;
    }
    NextAttack=FMath::Max(0.f,NextAttack-Delta);
    if (WarningRemaining>=0) {
        StopMovement(); WarningRemaining-=Delta;
        if (WarningRemaining<=0) {
            Self->bWarning=false; WarningRemaining=-1;
            Self->Combat->Attack(); NextAttack=Definition ? Definition->AttackInterval : 1.9f;
        }
        return; // commit facing during the telegraph; player can dodge away
    }
    if (To.Size2D()>1400) { StopMovement(); return; }
    if (To.Size2D()>Range*.85f || !LineOfSightTo(Hero)) {
        MoveToActor(Hero,Range*.55f,true,true,false,nullptr,true); return;
    }
    StopMovement();
    FRotator Facing=To.Rotation(); Facing.Pitch=Facing.Roll=0; Self->SetActorRotation(Facing);
    if (NextAttack>0) return;
    if (Definition && Definition->Skill && Definition->Skill->Strike.bHeavy) {
        // The heavy animation's long windup is its warning; commit before the cut.
        if (Self->Combat->Attack()) NextAttack=Definition->AttackInterval;
    } else {
        Self->bWarning=true;
        WarningRemaining=Definition ? Definition->WarningTime : .65f;
    }
}
