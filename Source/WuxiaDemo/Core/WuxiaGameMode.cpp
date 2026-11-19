#include "Core/WuxiaGameMode.h"
#include "Core/WuxiaPlayerController.h"
#include "Characters/WuxiaCharacter.h"
#include "Trial/WuxiaTrialDirector.h"
#include "UI/WuxiaHUD.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/StaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/BoxComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

AWuxiaGameMode::AWuxiaGameMode()
{
    DefaultPawnClass=AWuxiaCharacter::StaticClass(); PlayerControllerClass=AWuxiaPlayerController::StaticClass();
    HUDClass=AWuxiaHUD::StaticClass();
}
void AWuxiaGameMode::BeginPlay()
{
    Super::BeginPlay();
    bool HasEnvironment=false;
    for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag(TEXT("WuxiaEnvironment"))) { HasEnvironment=true; break; }
    if (!HasEnvironment) CreateFallbackCourtyard();
    const bool HasBounds = !!TActorIterator<AWuxiaArenaBounds>(GetWorld());
    if (!HasBounds) GetWorld()->SpawnActor<AWuxiaArenaBounds>();
    if (!AWuxiaTrialDirector::Find(GetWorld())) GetWorld()->SpawnActor<AWuxiaTrialDirector>(FVector(0,900,0),FRotator::ZeroRotator);
    const bool HasDummy = !!TActorIterator<AWuxiaTrainingDummy>(GetWorld());
    if (!HasDummy) GetWorld()->SpawnActor<AWuxiaTrainingDummy>(FVector(400,450,0),FRotator::ZeroRotator);
    if (auto* Hero=Cast<AWuxiaCharacter>(UGameplayStatics::GetPlayerPawn(this,0))) {
        if (Hero->GetActorLocation().Z<80) Hero->SetActorLocation(FVector(0,-650,105));
    }
}

AWuxiaArenaBounds::AWuxiaArenaBounds()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    const TCHAR* Names[]={TEXT("North"),TEXT("South"),TEXT("East"),TEXT("West")};
    for (int32 I=0;I<4;++I) {
        auto* Box=CreateDefaultSubobject<UBoxComponent>(Names[I]); Box->SetupAttachment(RootComponent);
        const bool Horizontal=I<2;
        Box->SetRelativeLocation(Horizontal ? FVector(0,I==0?1570:-1570,250) : FVector(I==2?1570:-1570,0,250));
        Box->SetBoxExtent(Horizontal ? FVector(1600,15,350) : FVector(15,1600,350));
        Box->SetCollisionProfileName(TEXT("BlockAll")); Box->SetHiddenInGame(true);
        Box->SetCanEverAffectNavigation(false);
    }
}
void AWuxiaGameMode::CreateFallbackCourtyard()
{
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto Box=[&](FVector Location,FVector Scale) {
        auto* Actor=GetWorld()->SpawnActor<AStaticMeshActor>(Location,FRotator::ZeroRotator);
        Actor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
        Actor->GetStaticMeshComponent()->SetStaticMesh(Cube);
        Actor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
        Actor->SetActorScale3D(Scale);
    };
    Box(FVector(0,0,-30),FVector(32,32,.6));
    Box(FVector(-1600,0,150),FVector(.3,32,3)); Box(FVector(1600,0,150),FVector(.3,32,3));
    Box(FVector(0,-1600,150),FVector(32,.3,3)); Box(FVector(0,1600,150),FVector(32,.3,3));
    auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,1000),FRotator(-45,-40,0));
    Sun->GetLightComponent()->SetIntensity(4);
    auto* Sky=GetWorld()->SpawnActor<ASkyLight>();
    Sky->GetLightComponent()->SetIntensity(1.5f);
    UE_LOG(LogTemp,Warning,TEXT("Primitive fallback active. Run Tools/Unreal/bootstrap.py for the Blender courtyard and navigation."));
}
