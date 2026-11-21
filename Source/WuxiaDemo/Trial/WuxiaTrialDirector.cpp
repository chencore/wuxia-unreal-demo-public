#include "Trial/WuxiaTrialDirector.h"
#include "Characters/WuxiaCharacter.h"
#include "Characters/WuxiaSupportComponents.h"
#include "Combat/WuxiaAttributes.h"
#include "Combat/WuxiaCombatComponent.h"
#include "AI/WuxiaAIController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

AWuxiaTrialDirector::AWuxiaTrialDirector()
{
    auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stele")); RootComponent=Mesh;
    ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Mesh->SetStaticMesh(Cube.Object); Mesh->SetRelativeScale3D(FVector(.7,.4,1.6));
    Mesh->SetCollisionProfileName(TEXT("BlockAll")); EnemyClass=AWuxiaCharacter::StaticClass();
}
void AWuxiaTrialDirector::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Mesh=Cast<UStaticMeshComponent>(RootComponent)) {
        if (auto* Asset=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Wuxia/Environment/SM_AncientStele.SM_AncientStele"))) {
            Mesh->SetStaticMesh(Asset); SetActorScale3D(FVector::OneVector);
        }
    }
    if (!Encounter) Encounter=LoadObject<UWuxiaEncounterDefinition>(nullptr,TEXT("/Game/Wuxia/Data/DA_Courtyard.DA_Courtyard"));
    if (auto* Hero=Cast<AWuxiaCharacter>(UGameplayStatics::GetPlayerPawn(this,0)))
        Hero->Attributes->OnDied.AddUniqueDynamic(this,&AWuxiaTrialDirector::PlayerDied);
}
AWuxiaTrialDirector* AWuxiaTrialDirector::Find(UWorld* World)
{
    TActorIterator<AWuxiaTrialDirector> It(World);
    if (It) return *It;
    return nullptr;
}
void AWuxiaTrialDirector::ClearEnemies()
{
    bResetting=true; Alive.Reset();
    for (AWuxiaCharacter* Enemy:SpawnedEnemies) if (IsValid(Enemy)) {
        Enemy->Attributes->OnDied.RemoveDynamic(this,&AWuxiaTrialDirector::EnemyDied);
        if (auto* AI=Enemy->GetController()) AI->Destroy();
        Enemy->Destroy();
    }
    SpawnedEnemies.Reset(); bResetting=false;
}
void AWuxiaTrialDirector::StartTrial()
{
    if (State.Phase==wuxia::TrialPhase::Running) return;
    auto* Hero=Cast<AWuxiaCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Hero || !Hero->Attributes->IsAlive()) return;
    ClearEnemies(); Hero->Restore(); Hero->Targeting->Target.Reset();
    if (auto* PC=Cast<APlayerController>(Hero->GetController())) {
        PC->bShowMouseCursor=false; PC->SetInputMode(FInputModeGameOnly());
    }
    const int32 Waves=Encounter && !Encounter->Waves.IsEmpty() ? Encounter->Waves.Num() : 2;
    if (State.Start(Waves, GetWorld()->GetTimeSeconds())) SpawnWave();
}
void AWuxiaTrialDirector::Restart()
{
    ClearEnemies(); State.Reset();
    if (auto* Hero=Cast<AWuxiaCharacter>(UGameplayStatics::GetPlayerPawn(this,0))) {
        Hero->Restore(); Hero->Targeting->Target.Reset(); Hero->SetActorLocation(FVector(0,-650,105),false,nullptr,ETeleportType::TeleportPhysics);
        Hero->SetActorRotation(FRotator(0,90,0));
        if (auto* PC=Cast<APlayerController>(Hero->GetController())) {
            PC->SetPause(false); PC->bShowMouseCursor=false; PC->SetInputMode(FInputModeGameOnly());
            PC->SetControlRotation(FRotator(-15,90,0));
        }
    }
}
void AWuxiaTrialDirector::SpawnWave()
{
    FWuxiaWave Wave;
    if (Encounter && Encounter->Waves.IsValidIndex(State.Wave)) Wave=Encounter->Waves[State.Wave];
    else {
        Wave.Count=State.Wave==0?2:1;
        Wave.Enemy=LoadObject<UWuxiaEnemyDefinition>(nullptr,State.Wave==0
            ? TEXT("/Game/Wuxia/Data/DA_Bandit.DA_Bandit") : TEXT("/Game/Wuxia/Data/DA_Elite.DA_Elite"));
    }
    const int32 Expected = FMath::Clamp(Wave.Count,1,12);
    int32 Count=0;
    for (int32 I=0; I<Expected; ++I) {
        const float Angle=I*2.39996f;
        const FVector Location(FMath::Cos(Angle)*360,100+FMath::Sin(Angle)*360,105);
        FActorSpawnParameters P; P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
        auto* Enemy=GetWorld()->SpawnActor<AWuxiaCharacter>(EnemyClass,Location,FRotator(0,-90,0),P);
        if (!Enemy) continue;
        Enemy->ConfigureEnemy(Wave.Enemy);
        if (!Wave.Enemy && State.Wave>0) { Enemy->Attributes->Reset(150,100); Enemy->Combat->DamageMultiplier=1.25f; }
        auto* AI=GetWorld()->SpawnActor<AWuxiaAIController>();
        if (!AI) { Enemy->Destroy(); continue; }
        AI->Definition=Wave.Enemy; AI->Possess(Enemy);
        Enemy->Attributes->OnDied.AddDynamic(this,&AWuxiaTrialDirector::EnemyDied);
        SpawnedEnemies.Add(Enemy); Alive.Add(Enemy); ++Count;
    }
    State.Spawned(Count, Expected, GetWorld()->GetTimeSeconds());
    if (State.Phase==wuxia::TrialPhase::Error) {
        if (auto* PC=UGameplayStatics::GetPlayerController(this,0)) {
            PC->bShowMouseCursor=true; PC->SetInputMode(FInputModeGameAndUI());
        }
    }
}
void AWuxiaTrialDirector::EnemyDied(AActor* Enemy)
{
    if (bResetting || !Alive.Contains(Enemy)) return;
    Alive.Remove(Enemy);
    if (State.EnemyDown(State.Generation, GetWorld()->GetTimeSeconds()) && State.Phase==wuxia::TrialPhase::Running) SpawnWave();
    if (State.Phase==wuxia::TrialPhase::Won) {
        if (auto* PC=UGameplayStatics::GetPlayerController(this,0)) { PC->bShowMouseCursor=true; PC->SetInputMode(FInputModeGameAndUI()); }
    }
}
void AWuxiaTrialDirector::PlayerDied(AActor*)
{
    State.Fail(GetWorld()->GetTimeSeconds());
    if (auto* PC=UGameplayStatics::GetPlayerController(this,0)) { PC->bShowMouseCursor=true; PC->SetInputMode(FInputModeGameAndUI()); }
}
FText AWuxiaTrialDirector::InteractionText_Implementation() const
{
    return FText::FromString(State.Phase==wuxia::TrialPhase::Running ? TEXT("试剑进行中") : TEXT("E  开启试剑"));
}
void AWuxiaTrialDirector::Interact_Implementation(AActor*) { StartTrial(); }
double AWuxiaTrialDirector::GetElapsedSeconds() const
{
    return State.ElapsedSeconds(GetWorld()->GetTimeSeconds());
}
FString AWuxiaTrialDirector::Objective() const
{
    switch (State.Phase) {
    case wuxia::TrialPhase::Ready: return TEXT("到北侧石碑旁按 E 开启试剑");
    case wuxia::TrialPhase::Running: return FString::Printf(TEXT("第 %d / %d 阵 · 尚余 %d 名对手"),State.Wave+1,State.WaveCount,State.Remaining);
    case wuxia::TrialPhase::Won: return TEXT("诸阵皆破，试剑告捷");
    case wuxia::TrialPhase::Lost: return TEXT("胜败寻常，可再赴试剑");
    default: return TEXT("试剑未成，可回起点重开");
    }
}
AWuxiaTrainingDummy::AWuxiaTrainingDummy()
{
    auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dummy")); RootComponent=Mesh;
    ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Mesh->SetStaticMesh(Cylinder.Object); Mesh->SetRelativeScale3D(FVector(.4,.4,1.6)); Mesh->SetCollisionProfileName(TEXT("BlockAll"));
}
void AWuxiaTrainingDummy::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Asset=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Wuxia/Environment/SM_TrainingDummy.SM_TrainingDummy"))) {
        CastChecked<UStaticMeshComponent>(RootComponent)->SetStaticMesh(Asset); SetActorScale3D(FVector::OneVector);
    }
}
float AWuxiaTrainingDummy::ReceiveWuxiaHit_Implementation(const FWuxiaHit& Hit)
{
    const float Damage=FMath::Max(0.f,Hit.Damage); TotalDamage+=Damage; return Damage;
}
