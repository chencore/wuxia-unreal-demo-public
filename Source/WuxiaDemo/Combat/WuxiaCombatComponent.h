#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/WuxiaData.h"
#include "WuxiaCombatComponent.generated.h"

class AWuxiaCharacter;
UCLASS(ClassGroup=(Wuxia), meta=(BlueprintSpawnableComponent))
class WUXIADEMO_API UWuxiaCombatComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UWuxiaCombatComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UWuxiaSkillDefinition>> BasicSkills;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UWuxiaSkillDefinition> SpecialSkill;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float DamageMultiplier = 1;
    UFUNCTION(BlueprintCallable) bool Attack(bool bSpecial = false);
    UFUNCTION(BlueprintCallable) bool Dodge(FVector Direction);
    UFUNCTION(BlueprintPure) float AttackProgress() const;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Function) override;
    virtual void BeginPlay() override;
private:
    UPROPERTY() TObjectPtr<AWuxiaCharacter> Fighter;
    FVector DodgeDirection = FVector::ZeroVector;
    FVector PreviousBase = FVector::ZeroVector, PreviousTip = FVector::ZeroVector;
    bool bHadActiveSample = false;
    bool BeginBasic(int32 Index);
    void TraceAttack();
    void ApplyTo(AActor* Target, const FVector& Point);
};
