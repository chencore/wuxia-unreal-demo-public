#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "WuxiaAIController.generated.h"
class UWuxiaEnemyDefinition;

UCLASS()
class WUXIADEMO_API AWuxiaAIController : public AAIController
{
    GENERATED_BODY()
public:
    AWuxiaAIController();
    UPROPERTY() TObjectPtr<UWuxiaEnemyDefinition> Definition;
    virtual void Tick(float Delta) override;
private:
    float NextAttack = 0, WarningRemaining = -1;
};
