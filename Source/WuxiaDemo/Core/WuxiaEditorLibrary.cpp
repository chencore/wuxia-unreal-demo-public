#include "Core/WuxiaEditorLibrary.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "Engine/World.h"
#if WITH_EDITOR
#include "ActorFactories/ActorFactory.h"
#include "Builders/CubeBuilder.h"
#include "NavigationSystem.h"
#endif

ANavMeshBoundsVolume* UWuxiaEditorLibrary::CreateNavigationBounds(UObject* Context)
{
#if WITH_EDITOR
    UWorld* World=Context ? Context->GetWorld() : nullptr;
    if (!World) return nullptr;
    auto* Bounds=World->SpawnActor<ANavMeshBoundsVolume>(FVector(0,0,200),FRotator::ZeroRotator);
    auto* Builder=NewObject<UCubeBuilder>(Bounds);
    Builder->X=3400; Builder->Y=3400; Builder->Z=800;
    UActorFactory::CreateBrushForVolumeActor(Bounds,Builder);
    Bounds->SetActorLabel(TEXT("Wuxia_NavigationBounds"));
    if (auto* Navigation=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World)) Navigation->OnNavigationBoundsUpdated(Bounds);
    return Bounds;
#else
    return nullptr;
#endif
}
