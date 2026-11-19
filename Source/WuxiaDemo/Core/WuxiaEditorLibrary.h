#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WuxiaEditorLibrary.generated.h"

class ANavMeshBoundsVolume;
UCLASS()
class WUXIADEMO_API UWuxiaEditorLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    // Editor-only implementation, callable by the bootstrap Python script.
    UFUNCTION(BlueprintCallable, Category="Wuxia|Setup")
    static ANavMeshBoundsVolume* CreateNavigationBounds(UObject* Context);
};
