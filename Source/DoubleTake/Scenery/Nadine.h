#pragma once

#include "CoreMinimal.h"

class AActor;

namespace Nadine
{
    /** The host lives at the world origin. Build the same static geometry on every peer. */
    void Build(AActor* Host, int32 Quality);
    void Update(AActor* Host, float Seconds, bool bLights, int32 Music, int32 Quality);
}
