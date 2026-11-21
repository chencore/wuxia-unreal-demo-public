#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/WuxiaData.h"
#include "WuxiaTrialDirector.generated.h"
class AWuxiaCharacter;

UCLASS(Blueprintable)
class WUXIADEMO_API AWuxiaTrialDirector : public AActor, public IWuxiaInteractable
{
    GENERATED_BODY()
public:
    AWuxiaTrialDirector();
    wuxia::Trial State;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Presentation") FString LocationTitle=TEXT("BAMBOO COURTYARD");
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UWuxiaEncounterDefinition> Encounter;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSubclassOf<AWuxiaCharacter> EnemyClass;
    UFUNCTION(BlueprintCallable) void StartTrial();
    UFUNCTION(BlueprintCallable) void Restart();
    UFUNCTION() void EnemyDied(AActor* Enemy);
    UFUNCTION() void PlayerDied(AActor* Player);
    virtual FText InteractionText_Implementation() const override;
    virtual void Interact_Implementation(AActor* User) override;
    virtual void BeginPlay() override;
    static AWuxiaTrialDirector* Find(UWorld* World);
    FString Objective() const;
    UFUNCTION(BlueprintPure, Category="Trial") double GetElapsedSeconds() const;
    UFUNCTION(BlueprintPure, Category="Trial") int32 GetDefeatedCount() const { return State.Defeated; }
private:
    UPROPERTY() TArray<TObjectPtr<AWuxiaCharacter>> SpawnedEnemies;
    TSet<TWeakObjectPtr<AActor>> Alive;
    bool bResetting=false;
    void SpawnWave();
    void ClearEnemies();
};

UCLASS()
class WUXIADEMO_API AWuxiaTrainingDummy : public AActor, public IWuxiaDamageable
{
    GENERATED_BODY()
public:
    AWuxiaTrainingDummy();
    virtual void BeginPlay() override;
    virtual float ReceiveWuxiaHit_Implementation(const FWuxiaHit& Hit) override;
    virtual int32 GetWuxiaTeam_Implementation() const override { return 2; }
    UPROPERTY(BlueprintReadOnly) float TotalDamage=0;
};
