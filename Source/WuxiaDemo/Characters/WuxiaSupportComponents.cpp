#include "Characters/WuxiaSupportComponents.h"
#include "Characters/WuxiaCharacter.h"
#include "Combat/WuxiaAttributes.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"

UWuxiaTargetingComponent::UWuxiaTargetingComponent() { PrimaryComponentTick.bCanEverTick=true; }
void UWuxiaTargetingComponent::Toggle()
{
    if (Target.IsValid()) { Target.Reset(); return; }
    const auto* Owner = Cast<AWuxiaCharacter>(GetOwner()); if (!Owner) return;
    float Best = 1000;
    for (TActorIterator<AWuxiaCharacter> It(GetWorld()); It; ++It) {
        if (It->Team==Owner->Team || !It->Attributes->IsAlive()) continue;
        FVector To=It->GetActorLocation()-Owner->GetActorLocation();
        if (To.Size2D()>=Best || FVector::DotProduct(To.GetSafeNormal2D(),Owner->GetActorForwardVector())<.1f) continue;
        FHitResult Wall; FCollisionQueryParams Params(SCENE_QUERY_STAT(WuxiaLock),false,Owner);
        if (GetWorld()->LineTraceSingleByChannel(Wall,Owner->GetActorLocation(),It->GetActorLocation(),ECC_Visibility,Params)
            && Wall.GetActor()!=*It) continue;
        Best=To.Size2D(); Target=*It;
    }
}
void UWuxiaTargetingComponent::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Function)
{
    Super::TickComponent(Delta,Type,Function);
    const auto* Owner=Cast<AWuxiaCharacter>(GetOwner());
    if (!Target.IsValid()) return;
    if (!Owner || !Owner->Attributes->IsAlive() || !Target->Attributes->IsAlive()
        || FVector::DistSquared(Owner->GetActorLocation(),Target->GetActorLocation())>FMath::Square(1200.f)) { Target.Reset(); return; }
    DrawDebugCircle(GetWorld(),Target->GetActorLocation()-FVector(0,0,85),48,24,FColor(225,210,135),false,0,0,2,FVector::ForwardVector,FVector::RightVector,false);
}
AActor* UWuxiaInteractionComponent::Find() const
{
    AActor* Best=nullptr; float Distance=220;
    for (TActorIterator<AActor> It(GetWorld()); It; ++It) {
        if (!It->Implements<UWuxiaInteractable>() ||
            IWuxiaInteractable::Execute_InteractionText(*It).IsEmpty()) continue;
        float D=FVector::Dist2D(GetOwner()->GetActorLocation(),It->GetActorLocation());
        if (D<Distance) { Distance=D; Best=*It; }
    }
    return Best;
}
void UWuxiaInteractionComponent::Use()
{
    const auto* Character=Cast<AWuxiaCharacter>(GetOwner());
    if (!Character || !Character->Attributes->IsAlive()) return;
    if (auto* Object=Find()) IWuxiaInteractable::Execute_Interact(Object,GetOwner());
}
