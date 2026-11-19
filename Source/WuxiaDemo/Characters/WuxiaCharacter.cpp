#include "Characters/WuxiaCharacter.h"
#include "Combat/WuxiaAttributes.h"
#include "Combat/WuxiaCombatComponent.h"
#include "Characters/WuxiaSupportComponents.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DrawDebugHelpers.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Characters/WuxiaMotionAnimInstance.h"

UStaticMeshComponent* AWuxiaCharacter::Part(const TCHAR* Name, const TCHAR* Shape, FVector Location,
    FVector Scale, USceneComponent* Parent, bool bCloth)
{
    auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
    Mesh->SetupAttachment(Parent); Mesh->SetRelativeLocation(Location); Mesh->SetRelativeScale3D(Scale);
    ConstructorHelpers::FObjectFinder<UStaticMesh> Source(Shape);
    Mesh->SetStaticMesh(Source.Object); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    VisualMeshes.Add(Mesh); if (bCloth) RobeMeshes.Add(Mesh);
    return Mesh;
}
AWuxiaCharacter::AWuxiaCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(32, 90);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    GetCharacterMovement()->MaxWalkSpeed = 390;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0,720,0);
    GetCharacterMovement()->BrakingDecelerationWalking = 2200;
    bUseControllerRotationYaw = false;
    Attributes = CreateDefaultSubobject<UWuxiaAttributes>(TEXT("Attributes"));
    Combat = CreateDefaultSubobject<UWuxiaCombatComponent>(TEXT("Combat"));
    Targeting = CreateDefaultSubobject<UWuxiaTargetingComponent>(TEXT("Targeting"));
    Interaction = CreateDefaultSubobject<UWuxiaInteractionComponent>(TEXT("Interaction"));
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent); CameraBoom->TargetArmLength = 435;
    CameraBoom->bEnableCameraLag = true; CameraBoom->CameraLagSpeed = 14; CameraBoom->CameraLagMaxDistance = 110;
    CameraBoom->SocketOffset = FVector(0,50,75); CameraBoom->bUsePawnControlRotation = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(CameraBoom); Camera->FieldOfView = 72;
    VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Placeholder"));
    VisualRoot->SetupAttachment(RootComponent);
    Part(TEXT("Robe"), TEXT("/Engine/BasicShapes/Cone.Cone"), FVector(0,0,-25), FVector(.58,.49,.85), VisualRoot, true);
    Part(TEXT("Torso"), TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0,0,28), FVector(.40,.31,.50), VisualRoot, true);
    Part(TEXT("Belt"), TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0,0,8), FVector(.43,.34,.08), VisualRoot);
    Part(TEXT("Head"), TEXT("/Engine/BasicShapes/Sphere.Sphere"), FVector(0,0,68), FVector(.29,.27,.33), VisualRoot);
    Part(TEXT("Hair"), TEXT("/Engine/BasicShapes/Sphere.Sphere"), FVector(-5,0,78), FVector(.28,.29,.20), VisualRoot, true);
    Part(TEXT("Topknot"), TEXT("/Engine/BasicShapes/Sphere.Sphere"), FVector(-6,0,91), FVector(.13,.13,.16), VisualRoot, true);
    LeftArm = CreateDefaultSubobject<USceneComponent>(TEXT("LeftShoulder"));
    LeftArm->SetupAttachment(VisualRoot); LeftArm->SetRelativeLocation(FVector(0,-27,46));
    RightArm = CreateDefaultSubobject<USceneComponent>(TEXT("RightShoulder"));
    RightArm->SetupAttachment(VisualRoot); RightArm->SetRelativeLocation(FVector(0,27,46));
    Part(TEXT("LeftSleeve"), TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0,0,-22), FVector(.21,.24,.48), LeftArm, true);
    Part(TEXT("RightSleeve"), TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0,0,-22), FVector(.21,.24,.48), RightArm, true);
    Part(TEXT("LeftHand"), TEXT("/Engine/BasicShapes/Sphere.Sphere"), FVector(0,0,-49), FVector(.15,.15,.18), LeftArm);
    Part(TEXT("RightHand"), TEXT("/Engine/BasicShapes/Sphere.Sphere"), FVector(0,0,-49), FVector(.15,.15,.18), RightArm);
    Feet.Add(Part(TEXT("LeftBoot"), TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(5,-13,-78), FVector(.25,.17,.24), VisualRoot));
    Feet.Add(Part(TEXT("RightBoot"), TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(5,13,-78), FVector(.25,.17,.24), VisualRoot));
    SwordPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SwordPivot"));
    SwordPivot->SetupAttachment(VisualRoot); SwordPivot->SetRelativeLocation(FVector(20,30,-5));
    Sword = Part(TEXT("Sword"), TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(55,0,0), FVector(1.1,.035,.07), SwordPivot);
    SwordPivot->SetRelativeRotation(FRotator(-50,0,0));
}
void AWuxiaCharacter::BeginPlay()
{
    Super::BeginPlay(); Attributes->OnDied.AddDynamic(this, &AWuxiaCharacter::HandleDeath);
    DesiredCameraDistance = CameraBoom->TargetArmLength;
    if (Team==0 && Combat->BasicSkills.IsEmpty()) {
        for (int32 I=1;I<=3;++I) {
            const FString Path=FString::Printf(TEXT("/Game/Wuxia/Data/DA_Slash%d.DA_Slash%d"),I,I);
            if (auto* Skill=LoadObject<UWuxiaSkillDefinition>(nullptr,*Path)) Combat->BasicSkills.Add(Skill);
        }
        Combat->SpecialSkill=LoadObject<UWuxiaSkillDefinition>(nullptr,TEXT("/Game/Wuxia/Data/DA_SwordWave.DA_SwordWave"));
    }
    VisualRoot->SetVisibility(bUsePlaceholderVisual, true);
    if (auto* Asset=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Wuxia/Environment/SM_JadeSword.SM_JadeSword"))) {
        Sword->SetStaticMesh(Asset); Sword->SetRelativeLocation(FVector::ZeroVector);
        Sword->SetRelativeScale3D(FVector::OneVector); Sword->SetRelativeRotation(FRotator(90,0,0)); bImportedSword=true;
    }
    Tint();
}
void AWuxiaCharacter::Tint()
{
    auto* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Wuxia/Materials/M_WuxiaTint.M_WuxiaTint"));
    if (!Material) return;
    for (UStaticMeshComponent* Mesh : VisualMeshes) {
        if (Mesh==Sword && bImportedSword) continue;
        auto* MID = UMaterialInstanceDynamic::Create(Material, this);
        FLinearColor Color = FLinearColor(.11f,.09f,.07f);
        if (RobeMeshes.Contains(Mesh)) Color = ClothColor;
        else if (Mesh->GetFName() == TEXT("Head") || Mesh->GetFName() == TEXT("LeftHand") || Mesh->GetFName() == TEXT("RightHand"))
            Color = FLinearColor(.64f,.40f,.25f);
        else if (Mesh == Sword) Color = FLinearColor(.65f,.79f,.82f);
        else if (Mesh->GetFName() == TEXT("Belt")) Color = FLinearColor(.70f,.48f,.16f);
        MID->SetVectorParameterValue(TEXT("Tint"), Color); Mesh->SetMaterial(0,MID);
    }
}
void AWuxiaCharacter::ConfigureEnemy(UWuxiaEnemyDefinition* Definition)
{
    Team = 1;
    Attributes->Reset(Definition ? Definition->Health : 60, 100);
    GetCharacterMovement()->MaxWalkSpeed = Definition ? Definition->WalkSpeed : 270;
    Combat->DamageMultiplier = Definition ? Definition->DamageMultiplier : .65f;
    ClothColor = Definition ? Definition->RobeColor : FLinearColor(.5f,.10f,.08f);
    if (Definition && Definition->Skill) { Combat->BasicSkills.Reset(); Combat->BasicSkills.Add(Definition->Skill); }
    Tint();
}
bool AWuxiaCharacter::CanMove() const { return Attributes->Rules.State == wuxia::Action::Idle; }
void AWuxiaCharacter::Restore()
{
    Attributes->Reset(); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->MaxWalkSpeed=390;
    VisualRoot->SetRelativeRotation(FRotator::ZeroRotator); SetLifeSpan(0); bWarning = false;
    HitPoseRemaining = ParryPoseRemaining = DefenseCueRemaining = 0.f;
    LastDefense = wuxia::Defense::None;
    if (auto* Motion = Cast<UWuxiaMotionAnimInstance>(GetMesh()->GetAnimInstance()))
        Motion->ResetMotion();
}
bool AWuxiaCharacter::BeginGuard(bool bTryParry)
{
    if (Team != 0 || !IsPlayerControlled() || !Attributes->Rules.BeginGuard(bTryParry)) return false;
    GetCharacterMovement()->StopMovementImmediately();
    if (GetController() && !Targeting->Target.IsValid())
        SetActorRotation(FRotator(0.f, GetController()->GetControlRotation().Yaw, 0.f));
    return true;
}

void AWuxiaCharacter::EndGuard()
{
    Attributes->Rules.EndGuard();
}

float AWuxiaCharacter::HeavyWindupProgress() const
{
    const auto& Rules = Attributes->Rules;
    if (Rules.State != wuxia::Action::Attacking || !Rules.Current.Heavy || Rules.Elapsed >= Rules.Current.Windup)
        return -1.f;
    return float(Rules.Elapsed / Rules.Current.Windup);
}

FString AWuxiaCharacter::DefenseCue() const
{
    if (!Attributes->IsAlive()) return {};
    const auto& Rules = Attributes->Rules;
    if (Rules.CounterTime > 0) return TEXT("弹反得手 · 左键反击");
    if (DefenseCueRemaining > 0.f) {
        if (LastDefense == wuxia::Defense::Block) return TEXT("已格挡");
        if (LastDefense == wuxia::Defense::GuardBreak) return TEXT("架势已破");
        if (LastDefense == wuxia::Defense::Parry) return TEXT("弹反得手");
    }
    return Rules.State == wuxia::Action::Guarding ? TEXT("架势已立") : FString();
}

float AWuxiaCharacter::ReceiveWuxiaHit_Implementation(const FWuxiaHit& Hit)
{
    auto* Attacker = Cast<AWuxiaCharacter>(Hit.Source);
    const FVector ToSource = Attacker ? Attacker->GetActorLocation() - GetActorLocation() : -Hit.Direction;
    const bool bFrontal = FVector::DotProduct(ToSource.GetSafeNormal2D(), GetActorForwardVector()) >= .45f;
    const auto Outcome = Attributes->Rules.Defend(Hit.Damage, bFrontal, Hit.bMelee, Hit.bHeavy);
    if (Outcome.Result != wuxia::Defense::None) {
        LastDefense = Outcome.Result;
        DefenseCueRemaining = .78f;
    }
    if (Outcome.Result == wuxia::Defense::Parry) {
        ParryPoseRemaining = .30f;
        if (Attacker && Attacker->Team != Team && Attacker->Attributes->Rules.State == wuxia::Action::Attacking) {
            Attacker->Attributes->Rules.Stagger(.85);
            Attacker->GetCharacterMovement()->StopMovementImmediately();
            Attacker->bWarning = false;
        }
        DrawDebugSphere(GetWorld(), Hit.Point, 28, 12, FColor(249,211,106), false, .23f, 0, 3);
        return 0.f;
    }
    const float Taken = Attributes->Damage(float(Outcome.Damage));
    if (Taken > 0.f) {
        OnHitReceived(Hit);
        if (Outcome.Result != wuxia::Defense::Block) {
            HitFlash = .16f;
            HitPoseRemaining = .32f;
            if (Attributes->IsAlive()) LaunchCharacter(Hit.Direction * 100, false, false);
        }
    }
    return Taken;
}
void AWuxiaCharacter::HandleDeath(AActor*)
{
    bWarning = false; GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    VisualRoot->SetRelativeRotation(FRotator(0,0,80));
    if (Team != 0) SetLifeSpan(2.5f);
}
void AWuxiaCharacter::FellOutOfWorld(const UDamageType&)
{
    // Keep the possessed pawn alive as an object so the defeat UI can restart it.
    Attributes->Damage(Attributes->Health());
}
void AWuxiaCharacter::AdjustCameraZoom(float WheelDelta)
{
    if (!FMath::IsFinite(WheelDelta) || FMath::IsNearlyZero(WheelDelta)) return;
    DesiredCameraDistance = FMath::Clamp(DesiredCameraDistance - 68.f * WheelDelta, 235.f, 760.f);
}

void AWuxiaCharacter::Tick(float Delta)
{
    Super::Tick(Delta);
    if (IsPlayerControlled())
        CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, DesiredCameraDistance, Delta, 12.f);
    UpdateDetailedVisual();
    if (!Attributes->IsAlive()) return;
    HitFlash = FMath::Max(0.f, HitFlash - Delta);
    HitPoseRemaining = FMath::Max(0.f, HitPoseRemaining - Delta);
    ParryPoseRemaining = FMath::Max(0.f, ParryPoseRemaining - Delta);
    DefenseCueRemaining = FMath::Max(0.f, DefenseCueRemaining - Delta);
    const auto& R = Attributes->Rules;
    WalkCycle += Delta * FMath::Clamp(GetVelocity().Size2D() / 40.f,0.f,13.f);
    const float Stride = GetVelocity().Size2D() > 20 ? FMath::Sin(WalkCycle) : 0;
    for (int32 I=0; I<Feet.Num(); ++I)
        Feet[I]->SetRelativeLocation(FVector(5+Stride*10*(I==0?1:-1), I==0?-13:13, -78+FMath::Max(0.f,Stride*(I==0?1:-1))*5));
    LeftArm->SetRelativeRotation(FRotator(Stride*20,0,-8));
    RightArm->SetRelativeRotation(FRotator(-Stride*20,0,8));
    if (R.State == wuxia::Action::Attacking) {
        const float Angle = FMath::Lerp(-85.f,85.f,Combat->AttackProgress()) * (R.Combo % 2 ? -1 : 1);
        SwordPivot->SetRelativeLocation(FVector(28,0,5)); SwordPivot->SetRelativeRotation(FRotator(0,Angle,0));
        RightArm->SetRelativeRotation(FRotator(-75,Angle*.4f,10));
    } else { SwordPivot->SetRelativeLocation(FVector(20,30,-5)); SwordPivot->SetRelativeRotation(FRotator(-50,0,0)); }
    if (IsLocallyControlled() && Targeting->Target.IsValid()) {
        GetCharacterMovement()->bOrientRotationToMovement = false;
        FRotator Facing = (Targeting->Target->GetActorLocation()-GetActorLocation()).Rotation(); Facing.Pitch=Facing.Roll=0;
        SetActorRotation(FMath::RInterpTo(GetActorRotation(),Facing,Delta,10));
    } else {
        GetCharacterMovement()->bOrientRotationToMovement = R.State == wuxia::Action::Idle;
        if (R.State == wuxia::Action::Guarding && IsLocallyControlled() && GetController()) {
            const FRotator Facing(0, GetController()->GetControlRotation().Yaw, 0);
            SetActorRotation(FMath::RInterpTo(GetActorRotation(),Facing,Delta,18));
        }
    }
    if (bWarning) {
        DrawDebugCircle(GetWorld(),GetActorLocation()-FVector(0,0,85),100,32,FColor(255,110,55),false,0,0,4,FVector::ForwardVector,FVector::RightVector,false);
        DrawDebugDirectionalArrow(GetWorld(),GetActorLocation(),GetActorLocation()+GetActorForwardVector()*180,40,FColor::Orange,false,0,0,4);
    }
    if (const float Charge = HeavyWindupProgress(); Charge >= 0.f) {
        const FVector Origin = GetActorLocation() - FVector(0,0,87);
        const FColor Amber = Charge > .72f ? FColor(255,118,48) : FColor(250,170,66);
        const FVector Facing = GetActorForwardVector();
        const float Range = float(R.Current.Range);
        FVector Edge = Origin + Facing.RotateAngleAxis(-50.f,FVector::UpVector) * Range;
        DrawDebugLine(GetWorld(),Origin,Edge,Amber,false,0,0,2);
        for (int32 Step=1; Step<=12; ++Step) {
            const FVector Next = Origin + Facing.RotateAngleAxis(-50.f+100.f*Step/12.f,FVector::UpVector) * Range;
            DrawDebugLine(GetWorld(),Edge,Next,Amber,false,0,0,2);
            Edge = Next;
        }
        DrawDebugLine(GetWorld(),Edge,Origin,Amber,false,0,0,2);
    }
    if (HitFlash>0) DrawDebugSphere(GetWorld(),GetActorLocation(),40,12,FColor::White,false,0,0,1);
}

void AWuxiaCharacter::UpdateDetailedVisual()
{
    if (Team==0 ? !IsPlayerControlled() : !bUseDetailedEnemyVisual) return;
    if (!bDetailedVisualAttempted) {
        bDetailedVisualAttempted=true;
        if (USkeletalMesh* Asset=HeroMesh.LoadSynchronous()) {
            for (const auto& Pair : HeroClips) {
                if (UAnimSequence* Clip=Pair.Value.LoadSynchronous()) LoadedHeroClips.Add(Pair.Key,Clip);
            }
            if (!LoadedHeroClips.Contains(TEXT("Idle"))) return;
            GetMesh()->SetSkeletalMesh(Asset);
            GetMesh()->SetRelativeLocation(FVector(0,0,-90));
            GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
            GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            GetMesh()->SetCanEverAffectNavigation(false);
            GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
            GetMesh()->SetAnimInstanceClass(UWuxiaMotionAnimInstance::StaticClass());
            auto* Motion = Cast<UWuxiaMotionAnimInstance>(GetMesh()->GetAnimInstance());
            if (!Motion) return;
            Motion->Configure(LoadedHeroClips);
            GetMesh()->SetVisibility(true);
            bUsePlaceholderVisual=false;
            VisualRoot->SetVisibility(false,true);
        }
    }
    auto* Motion = Cast<UWuxiaMotionAnimInstance>(GetMesh()->GetAnimInstance());
    if (!Motion) return;

    const auto& Rules = Attributes->Rules;
    FName Action = NAME_None;
    float Phase = -1.f;
    int32 Variant = 0;
    if (!Attributes->IsAlive())
    {
        Action = TEXT("Death");
    }
    else if (Rules.State == wuxia::Action::Attacking)
    {
        Variant = Rules.Combo;
        if (Rules.Current.Heavy && LoadedHeroClips.Contains(TEXT("Heavy")))
            Action = TEXT("Heavy");
        else if (!Rules.Current.Melee)
            Action = TEXT("Cast");
        else if (Variant == 1 && LoadedHeroClips.Contains(TEXT("Attack2")))
            Action = TEXT("Attack2");
        else if (Variant == 2 && LoadedHeroClips.Contains(TEXT("Attack3")))
            Action = TEXT("Attack3");
        else
            Action = TEXT("Attack");
        Phase = FMath::Clamp(float(Rules.Elapsed / Rules.Current.Duration()), 0.f, 1.f);
    }
    else if (Rules.State == wuxia::Action::Dodging)
    {
        Action = TEXT("Dodge");
        Phase = FMath::Clamp(float(Rules.Elapsed / .45), 0.f, 1.f);
    }
    else if (Rules.State == wuxia::Action::Staggered)
    {
        Action = TEXT("Hit");
        Phase = FMath::Clamp(float(Rules.Elapsed / Rules.StaggerDuration), 0.f, 1.f);
    }
    else if (ParryPoseRemaining > 0.f && LoadedHeroClips.Contains(TEXT("Parry")))
    {
        Action = TEXT("Parry");
        Phase = 1.f - ParryPoseRemaining / .30f;
    }
    else if (HitPoseRemaining > 0.f)
    {
        Action = TEXT("Hit");
        Phase = 1.f - HitPoseRemaining / .32f;
    }
    else if (Rules.State == wuxia::Action::Guarding && LoadedHeroClips.Contains(TEXT("Guard")))
    {
        Action = TEXT("Guard");
    }
    Motion->SetMotion(GetVelocity().Size2D(), Action, Phase, Variant);
}
