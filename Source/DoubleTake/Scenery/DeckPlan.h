#pragma once

#include "DTTypes.h"

namespace Nadine
{
    /** Positions in world centimetres, +X bow, +Y starboard. */
    FVector Start(int32 Seat);
    FVector Waiting();
    TArray<FVector> SocialSpots();
    TArray<FDTFixture> Fixtures();
}
