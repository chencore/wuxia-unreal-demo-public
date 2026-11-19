#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/WuxiaData.h"
#include "WuxiaMarketErrand.generated.h"

class AWuxiaCharacter;
class AWuxiaTeaBundle;

UENUM(BlueprintType)
enum class EMarketErrandStage : uint8
{
    Available,
    Looking,
    Returning,
    Complete
};

UCLASS()
class WUXIADEMO_API AWuxiaMarketErrand : public AActor, public IWuxiaInteractable
{
    GENERATED_BODY()
public:
    AWuxiaMarketErrand();

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Errand") TObjectPtr<AWuxiaTeaBundle> Bundle;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Errand") EMarketErrandStage Stage = EMarketErrandStage::Available;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Errand") bool bHasTea = false;

    static AWuxiaMarketErrand* Find(UWorld* World);
    virtual FText InteractionText_Implementation() const override;
    virtual void Interact_Implementation(AActor* User) override;
    void CollectBundle(AActor* User);

    UFUNCTION(BlueprintCallable, Category="Errand") float DrinkTea(AWuxiaCharacter* Hero);
    FString Objective() const;
    const AActor* Waypoint() const;
    UFUNCTION(BlueprintPure, Category="Errand") FString Dialogue() const;
    const FString& DialogueSpeaker() const { return Speaker; }
    bool HasConversation() const;
    bool DismissConversation();

private:
    FString Speaker, Line;
    bool bConversation = false;
    double DialogueUntil = 0;
    void Speak(const TCHAR* Name, const TCHAR* Text, bool bIsConversation = true);
};

UCLASS()
class WUXIADEMO_API AWuxiaTeaBundle : public AActor, public IWuxiaInteractable
{
    GENERATED_BODY()
public:
    AWuxiaTeaBundle();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Parcel;
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly) TObjectPtr<AWuxiaMarketErrand> Errand;

    virtual FText InteractionText_Implementation() const override;
    virtual void Interact_Implementation(AActor* User) override;
};
