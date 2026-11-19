#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WuxiaSupportComponents.generated.h"
class AWuxiaCharacter;

UCLASS(ClassGroup=(Wuxia), meta=(BlueprintSpawnableComponent))
class WUXIADEMO_API UWuxiaTargetingComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UWuxiaTargetingComponent();
    TWeakObjectPtr<AWuxiaCharacter> Target;
    UFUNCTION(BlueprintCallable) void Toggle();
    virtual void TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Function) override;
};

UCLASS(ClassGroup=(Wuxia), meta=(BlueprintSpawnableComponent))
class WUXIADEMO_API UWuxiaInteractionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure) AActor* Find() const;
    UFUNCTION(BlueprintCallable) void Use();
};
