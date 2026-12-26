#pragma once

#include "CoreMinimal.h"

class UNadineCues;

namespace Nadine::Art
{
    class FYard;
    void Horizon(FYard& Yard);
    void Lighting(FYard& Yard);
    void Animate(UNadineCues& Cues, float Seconds, bool bLights, int32 Music, int32 Quality);
}
