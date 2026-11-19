#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WuxiaGameMode.generated.h"

UCLASS()
class WUXIADEMO_API AWuxiaGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AWuxiaGameMode();
    virtual void BeginPlay() override;
private:
    void CreateFallbackCourtyard();
};

UCLASS()
class WUXIADEMO_API AWuxiaArenaBounds : public AActor
{
    GENERATED_BODY()
public:
    AWuxiaArenaBounds();
};
