#pragma once
#include "Play/DTMatch.h"

class UProceduralMeshComponent;
class USceneComponent;

namespace DTProps
{
    /** Models use an item-specific grip origin so the same mesh can be held, given or placed. */
    UProceduralMeshComponent* Held(AActor* Owner, EDTItem Item);
    void Construct(AActor* Owner, USceneComponent* Parent, USceneComponent* Panel, const FDTFixture& Source, EDTItem Stock);
    FVector Size(EDTItem Kind);
    FVector BaseOffset(EDTItem Kind);
}
