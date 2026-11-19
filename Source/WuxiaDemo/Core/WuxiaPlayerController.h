#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "WuxiaPlayerController.generated.h"
class UInputAction;
class UInputMappingContext;

UCLASS()
class WUXIADEMO_API AWuxiaPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void SetupInputComponent() override;
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    UFUNCTION(BlueprintCallable) void PauseToggle();
    UFUNCTION(BlueprintCallable) void RestartTrial();
private:
    UPROPERTY() TObjectPtr<UInputMappingContext> Mapping;
    UPROPERTY() TArray<TObjectPtr<UInputAction>> Actions;
    bool bGuardHeld = false;
    bool GameplayAllowed() const;
    UInputAction* Axis(FName Name,FKey Positive,FKey Negative=FKey());
    UInputAction* Button(FName Name,FKey Key,bool bWhenPaused=false);
    void MoveForward(const FInputActionValue& Value);
    void MoveRight(const FInputActionValue& Value);
    void LookYaw(const FInputActionValue& Value);
    void LookPitch(const FInputActionValue& Value);
    void ZoomCamera(const FInputActionValue& Value);
    void Attack();
    void Special();
    void Dodge();
    void StartGuard();
    void ReleaseGuard();
    void Lock();
    void Interact();
    void DrinkTea();
    void Sprint();
    void EndSprint();
};
