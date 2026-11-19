#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/CombatRules.h"
#include "WuxiaAttributes.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWuxiaDeath, AActor*, Actor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWuxiaDamage, float, Amount);

UCLASS(ClassGroup=(Wuxia), meta=(BlueprintSpawnableComponent))
class WUXIADEMO_API UWuxiaAttributes : public UActorComponent
{
    GENERATED_BODY()
public:
    wuxia::Fighter Rules;
    UPROPERTY(BlueprintAssignable) FWuxiaDeath OnDied;
    UPROPERTY(BlueprintAssignable) FWuxiaDamage OnDamaged;
    UFUNCTION(BlueprintPure) float Health() const { return Rules.Health; }
    UFUNCTION(BlueprintPure) float Energy() const { return Rules.Energy; }
    UFUNCTION(BlueprintPure) float HealthFraction() const { return Rules.Health / Rules.MaxHealth; }
    UFUNCTION(BlueprintPure) bool IsAlive() const { return Rules.State != wuxia::Action::Dead; }
    UFUNCTION(BlueprintCallable) void Reset(float MaxHP = 100, float MaxEnergy = 100);
    UFUNCTION(BlueprintCallable) float Damage(float Amount);
    UFUNCTION(BlueprintCallable) float Heal(float Amount);
};
