#include "Characters/WuxiaMotionAnimInstance.h"

#include "Animation/AnimationPoseData.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"

namespace
{
const FName IdleName(TEXT("Idle"));
const FName WalkName(TEXT("Walk"));
const FName JogName(TEXT("Jog"));
const FName RunName(TEXT("Run"));

struct FClipSample
{
    const UAnimSequence* Sequence = nullptr;
    double Seconds = 0.;
    bool bLoop = false;

    void Evaluate(FPoseContext& Output) const
    {
        Output.ResetToRefPose();
        if (Sequence)
        {
            FAnimationPoseData Data(Output);
            // Game movement owns displacement. Sampling poses emits no animation notifies.
            FAnimExtractContext Context(Seconds, false);
            Context.bLooping = bLoop;
            Sequence->GetAnimationPose(Data, Context);
        }
    }
};

FClipSample Cycle(const UAnimSequence* Sequence, float Phase)
{
    const float Time = Sequence ? FMath::Frac(Phase) * Sequence->GetPlayLength() : 0.f;
    return {Sequence, Time, true};
}
}

struct FWuxiaMotionProxy : FAnimInstanceProxy
{
    explicit FWuxiaMotionProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

    virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
    {
        FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
        const auto* Motion = CastChecked<UWuxiaMotionAnimInstance>(Instance);
        const float Dt = FMath::Clamp(DeltaSeconds, 0.f, .1f);
        const bool bReset = ResetGeneration != Motion->ResetGeneration;
        if (bReset)
        {
            ResetGeneration = Motion->ResetGeneration;
            Speed = GaitPhase = IdleSeconds = 0.f;
            Action = NAME_None;
            ActionVariant = 0;
            PreviousPhase = -1.f;
        }

        // Another hit can restart the same reaction just after its first blend.
        const bool bPhaseRestarted = Motion->Phase >= 0.f && Motion->Phase + .02f < PreviousPhase;
        if (Action != Motion->Action || ActionVariant != Motion->ActionVariant || bPhaseRestarted)
        {
            ++TransitionGeneration;
            BlendElapsed = 0.f;
            ActionSeconds = 0.f;
            Action = Motion->Action;
            ActionVariant = Motion->ActionVariant;
        }
        else
        {
            BlendElapsed += Dt;
            ActionSeconds += Dt;
        }
        PreviousPhase = Motion->Phase;

        const UAnimSequence* Idle = Motion->Clips.FindRef(IdleName);
        Secondary = {};
        SecondaryWeight = 0.f;
        if (!Action.IsNone())
        {
            const UAnimSequence* Clip = Motion->Clips.FindRef(Action);
            if (!Clip) Clip = Idle;
            const double Length = Clip ? Clip->GetPlayLength() : 0.;
            const bool bLoop = Action == FName("Guard") && Length > 0.;
            const double Time = Motion->Phase >= 0.f ? Motion->Phase * Length
                : bLoop ? FMath::Fmod(double(ActionSeconds), Length) : FMath::Min(ActionSeconds, Length);
            Primary = {Clip, Time, bLoop};
            BlendDuration = Action == FName("Hit") || Action == FName("Death") ? .082f : .125f;
            return;
        }

        const UAnimSequence* Walk = Motion->Clips.FindRef(WalkName);
        const UAnimSequence* Jog = Motion->Clips.FindRef(JogName);
        const UAnimSequence* Run = Motion->Clips.FindRef(RunName);
        if (!Walk) Walk = Idle;
        if (!Run) Run = Walk;
        Speed = FMath::FInterpTo(Speed, Motion->Speed, Dt, 13.f);
        const float Slow = 180.f;
        const float Fast = Jog ? 580.f : 410.f;
        const float Middle = 390.f;
        auto Span = [this](float A, float B)
        {
            return FMath::Clamp((Speed - A) / (B - A), 0.f, 1.f);
        };
        auto Distance = [](const UAnimSequence* Clip, float Velocity)
        {
            return Clip ? FMath::Max(1.f, Velocity * Clip->GetPlayLength()) : 175.f;
        };
        const float WalkStride = Distance(Walk, Slow);
        const float RunStride = Distance(Run, Fast);
        const float JogStride = Jog ? Distance(Jog, Middle) : RunStride;
        float Stride = WalkStride;
        IdleSeconds = Idle && Idle->GetPlayLength()>0.f ? FMath::Fmod(IdleSeconds+Dt,Idle->GetPlayLength()) : 0.f;
        if (Speed < Slow)
        {
            Primary = {Idle, IdleSeconds, true};
            Secondary.Sequence = Walk;
            SecondaryWeight = FMath::SmoothStep(12.f,Slow,Speed);
        }
        else if (!Jog || Speed < Middle)
        {
            Primary.Sequence = Walk;
            Secondary.Sequence = Jog ? Jog : Run;
            SecondaryWeight = Span(Slow,Jog ? Middle : Fast);
            Stride = FMath::Lerp(WalkStride,JogStride,SecondaryWeight);
        }
        else
        {
            Primary.Sequence = Jog;
            Secondary.Sequence = Run;
            SecondaryWeight = Span(Middle,Fast);
            Stride = FMath::Lerp(JogStride,RunStride,SecondaryWeight);
        }

        if (Speed > 12.f)
            GaitPhase = FMath::Frac(GaitPhase + Speed / Stride * Dt);
        else if (Speed < 3.f)
            GaitPhase = 0.f;
        // The Xiake clips use matching left/right contact points. Older rigs use
        // the nearest measured contact as their cycle origin.
        const float WalkOffset = Jog ? 0.f : .23f;
        const float RunOffset = Jog ? 0.f : .20f;
        auto StartPhase = [&](const UAnimSequence* Clip)
        {
            return GaitPhase + (Clip == Walk ? WalkOffset : Clip == Run ? RunOffset : 0.f);
        };
        if (Speed >= Slow) Primary = Cycle(Primary.Sequence, StartPhase(Primary.Sequence));
        Secondary = Cycle(Secondary.Sequence, StartPhase(Secondary.Sequence));
        BlendDuration = .18f;
    }

    virtual bool Evaluate(FPoseContext& Output) override
    {
        Primary.Evaluate(Output);
        if (Secondary.Sequence && SecondaryWeight > KINDA_SMALL_NUMBER)
        {
            FPoseContext Other(Output);
            Secondary.Evaluate(Other);
            FAnimationPoseData Data(Output);
            const FAnimationPoseData OtherData(Other);
            FAnimationRuntime::BlendTwoPosesTogetherInPlace(Data, OtherData, 1.f - SecondaryWeight);
        }

        const int32 Count = Output.Pose.GetNumBones();
        if (CachedResetGeneration != ResetGeneration || LastPose.Num() != Count)
        {
            LastPose.Reset();
            OutgoingPose.Reset();
            CachedResetGeneration = ResetGeneration;
            CachedTransitionGeneration = TransitionGeneration;
        }
        if (CachedTransitionGeneration != TransitionGeneration)
        {
            OutgoingPose = LastPose;
            CachedTransitionGeneration = TransitionGeneration;
        }
        const float Weight = FMath::SmoothStep(0.f,BlendDuration,BlendElapsed);
        if (OutgoingPose.Num() == Count && Weight < 1.f)
        {
            for (FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
            {
                const FTransform Target = Output.Pose[Index];
                Output.Pose[Index].Blend(OutgoingPose[Index.GetInt()], Target, Weight);
            }
        }
        LastPose.SetNumUninitialized(Count);
        for (FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
            LastPose[Index.GetInt()] = Output.Pose[Index];
        return true;
    }

private:
    FClipSample Primary, Secondary;
    float Speed = 0.f, GaitPhase = 0.f, IdleSeconds = 0.f, SecondaryWeight = 0.f;
    float PreviousPhase = -1.f, ActionSeconds = 0.f;
    float BlendElapsed = 1.f, BlendDuration = .15f;
    FName Action;
    int32 ActionVariant = 0;
    uint32 ResetGeneration = 0, TransitionGeneration = 0;
    uint32 CachedResetGeneration = 0, CachedTransitionGeneration = 0;
    TArray<FTransform> LastPose, OutgoingPose;
};

void UWuxiaMotionAnimInstance::Configure(const TMap<FName, TObjectPtr<UAnimSequence>>& InClips)
{
    Clips = InClips;
    ResetMotion();
}

void UWuxiaMotionAnimInstance::SetMotion(float InSpeed, FName InAction, float InPhase, int32 InActionVariant)
{
    Speed = InSpeed;
    Action = InAction;
    Phase = InPhase;
    ActionVariant = InActionVariant;
}

void UWuxiaMotionAnimInstance::ResetMotion()
{
    SetMotion(0.f, NAME_None, -1.f);
    ++ResetGeneration;
}

FAnimInstanceProxy* UWuxiaMotionAnimInstance::CreateAnimInstanceProxy()
{
    return new FWuxiaMotionProxy(this);
}

void UWuxiaMotionAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
    delete static_cast<FWuxiaMotionProxy*>(InProxy);
}
