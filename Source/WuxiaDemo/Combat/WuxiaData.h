#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UObject/Interface.h"
#include "Combat/CombatRules.h"
#include "WuxiaData.generated.h"

USTRUCT(BlueprintType)
struct FWuxiaStrike
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Damage = 15;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Cost = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Cooldown = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Windup = .16f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float ActiveTime = .18f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Recovery = .24f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Range = 165;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float BufferOpen = .30f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bMelee = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bHeavy = false;
    wuxia::Skill Rules() const {
        return {Damage, Cost, Cooldown, Windup, ActiveTime, Recovery, Range, BufferOpen, bMelee, bHeavy};
    }
};

UCLASS(BlueprintType)
class WUXIADEMO_API UWuxiaSkillDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FWuxiaStrike Strike;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor TrailColor = FLinearColor(.2f, .9f, 1.f);
};

UCLASS(BlueprintType)
class WUXIADEMO_API UWuxiaEnemyDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float Health = 60;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float WalkSpeed = 270;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float AttackInterval = 1.9f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float WarningTime = .65f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) float DamageMultiplier = .65f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor RobeColor = FLinearColor(.48f,.1f,.08f);
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TObjectPtr<UWuxiaSkillDefinition> Skill;
};

USTRUCT(BlueprintType)
struct FWuxiaWave
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UWuxiaEnemyDefinition> Enemy;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="1", ClampMax="12")) int32 Count = 2;
};

UCLASS(BlueprintType)
class WUXIADEMO_API UWuxiaEncounterDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FWuxiaWave> Waves;
};

USTRUCT(BlueprintType)
struct FWuxiaHit
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadWrite) TObjectPtr<AActor> Source;
    UPROPERTY(BlueprintReadWrite) float Damage = 0;
    UPROPERTY(BlueprintReadWrite) FVector Point = FVector::ZeroVector;
    UPROPERTY(BlueprintReadWrite) FVector Direction = FVector::ZeroVector;
    UPROPERTY(BlueprintReadWrite) bool bMelee = true;
    UPROPERTY(BlueprintReadWrite) bool bHeavy = false;
};

UINTERFACE(BlueprintType)
class WUXIADEMO_API UWuxiaDamageable : public UInterface { GENERATED_BODY() };
class WUXIADEMO_API IWuxiaDamageable
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable) float ReceiveWuxiaHit(const FWuxiaHit& Hit);
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable) int32 GetWuxiaTeam() const;
};

UINTERFACE(BlueprintType)
class WUXIADEMO_API UWuxiaInteractable : public UInterface { GENERATED_BODY() };
class WUXIADEMO_API IWuxiaInteractable
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable) FText InteractionText() const;
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable) void Interact(AActor* User);
};
