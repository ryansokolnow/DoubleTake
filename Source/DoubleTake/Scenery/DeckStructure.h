#pragma once

#include "CoreMinimal.h"

class AActor;

namespace Nadine::Structure
{
    // First half of the hull outline, from aft to the stem. Port mirrors starboard.
    inline const FVector2D Stations[] = {
        {-2700, 480}, {-2682, 558}, {-2628, 629}, {-2540, 666}, {-2420, 677},
        {-2080, 680}, {1010, 680}, {1470, 670}, {1710, 648}, {1900, 608},
        {2080, 551}, {2240, 492}, {2380, 408}, {2500, 316}, {2600, 221},
        {2670, 106}, {2700, 0}
    };

    struct FStair
    {
        FVector Foot;
        double Direction;

        FVector Top() const { return Foot + FVector(Direction * 520., 0., 310.); }
    };
    inline const FStair Stairs[] = {{{-1450, 345, 0}, 1}, {{1750, -345, 0}, -1}};

    struct FWall
    {
        FVector Center;
        FVector Size;
        enum class EFace { Panel, Window, Transit, Bridge } Face;
    };
    TArray<FWall> Bulkheads();
    void Collision(AActor* Host);
}
