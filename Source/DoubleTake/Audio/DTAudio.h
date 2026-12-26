#pragma once
#include "Play/DTMatch.h"

namespace DT
{
    void PlaySoundAt(UWorld* World, EDTNoise Kind, FVector Position, float Gain = 1.f);
    void PlayUi(UWorld* World, EDTNoise Kind, float Gain = 1.f);
}
