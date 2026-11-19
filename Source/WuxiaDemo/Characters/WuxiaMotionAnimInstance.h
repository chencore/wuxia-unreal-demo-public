#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "WuxiaMotionAnimInstance.generated.h"

class UAnimSequence;
struct FWuxiaMotionProxy;

/** Native animator for the imported demo characters. Gameplay supplies action timing. */
UCLASS(Transient)
class WUXIADEMO_API UWuxiaMotionAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    void Configure(const TMap<FName, TObjectPtr<UAnimSequence>>& InClips);
    void SetMotion(float InSpeed, FName InAction, float InPhase, int32 InActionVariant = 0);
    void ResetMotion();

protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
    friend struct FWuxiaMotionProxy;

    UPROPERTY(Transient) TMap<FName, TObjectPtr<UAnimSequence>> Clips;
    FName Action;
    float Speed = 0.f;
    float Phase = -1.f;
    int32 ActionVariant = 0;
    uint32 ResetGeneration = 0;
};
