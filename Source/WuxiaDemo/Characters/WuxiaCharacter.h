#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Combat/WuxiaData.h"
#include "WuxiaCharacter.generated.h"

class UWuxiaAttributes;
class UWuxiaCombatComponent;
class UWuxiaTargetingComponent;
class UWuxiaInteractionComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class USkeletalMesh;
class UAnimSequence;

UCLASS(Blueprintable)
class WUXIADEMO_API AWuxiaCharacter : public ACharacter, public IWuxiaDamageable
{
    GENERATED_BODY()
public:
    AWuxiaCharacter();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UWuxiaAttributes> Attributes;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UWuxiaCombatComponent> Combat;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UWuxiaTargetingComponent> Targeting;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UWuxiaInteractionComponent> Interaction;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Team = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUsePlaceholderVisual = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") TSoftObjectPtr<USkeletalMesh> HeroMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") TMap<FName,TSoftObjectPtr<UAnimSequence>> HeroClips;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation") bool bUseDetailedEnemyVisual = false;
    UPROPERTY(BlueprintReadOnly) bool bWarning = false;
    UFUNCTION(BlueprintCallable) void ConfigureEnemy(UWuxiaEnemyDefinition* Definition);
    UFUNCTION(BlueprintCallable) void Restore();
    UFUNCTION(BlueprintCallable, Category="Camera") void AdjustCameraZoom(float WheelDelta);
    UFUNCTION(BlueprintPure) bool CanMove() const;
    UFUNCTION(BlueprintCallable, Category="Combat") bool BeginGuard(bool bTryParry = true);
    UFUNCTION(BlueprintCallable, Category="Combat") void EndGuard();
    UFUNCTION(BlueprintPure, Category="Combat") float HeavyWindupProgress() const;
    UFUNCTION(BlueprintPure, Category="Combat") FString DefenseCue() const;
    UFUNCTION(BlueprintImplementableEvent) void OnAttackStarted(int32 Combo, bool bSpecial);
    UFUNCTION(BlueprintImplementableEvent) void OnDodgeStarted();
    UFUNCTION(BlueprintImplementableEvent) void OnHitLanded(FVector Point);
    UFUNCTION(BlueprintImplementableEvent) void OnHitReceived(const FWuxiaHit& Hit);
    virtual float ReceiveWuxiaHit_Implementation(const FWuxiaHit& Hit) override;
    virtual int32 GetWuxiaTeam_Implementation() const override { return Team; }
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    virtual void FellOutOfWorld(const UDamageType& DamageType) override;
    UFUNCTION() void HandleDeath(AActor* Actor);
private:
    UPROPERTY() TObjectPtr<USceneComponent> VisualRoot;
    UPROPERTY() TObjectPtr<USceneComponent> LeftArm;
    UPROPERTY() TObjectPtr<USceneComponent> RightArm;
    UPROPERTY() TObjectPtr<USceneComponent> SwordPivot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Sword;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> RobeMeshes;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> VisualMeshes;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Feet;
    float WalkCycle = 0, HitFlash = 0, HitPoseRemaining = 0;
    float DesiredCameraDistance = 435.f;
    float DefenseCueRemaining = 0.f, ParryPoseRemaining = 0.f;
    wuxia::Defense LastDefense = wuxia::Defense::None;
    FLinearColor ClothColor = FLinearColor(.025f,.22f,.23f);
    bool bImportedSword = false;
    bool bDetailedVisualAttempted = false;
    UPROPERTY() TMap<FName,TObjectPtr<UAnimSequence>> LoadedHeroClips;
    void UpdateDetailedVisual();
    UStaticMeshComponent* Part(const TCHAR* Name, const TCHAR* Shape, FVector Location,
        FVector Scale, USceneComponent* Parent, bool bCloth = false);
    void Tint();
};
