#pragma once

#include "CoreMinimal.h"
#include "DTTypes.h"
#include "Social/DeckWalk.h"

class UWorld;

namespace DTWalk
{
    /** Game-thread bridge between the route graph and the actual server scene. */
    class FDeckRoutes
    {
    public:
        void Build(UWorld* InWorld);
        void Reset();
        void Observe(const TArray<FDTSocialView>& All);
        bool Reachable(FVector From, FVector To) const;
        bool StandAt(FVector& Feet) const;
        bool Sight(FVector From, FVector To) const;
        FVector Advance(int32 Id, FVector Feet, FVector Goal, float Speed, float Dt);

    private:
        struct FTrack
        {
            std::vector<int> Path;
            int32 Index = 0;
            int32 Revision = -1;
            FVector Requested = FVector::ZeroVector;
            FVector Last = FVector::ZeroVector;
        };

        struct FBody
        {
            int32 Id;
            FVector Feet;
        };

        struct FProbe
        {
            FVector A, B;
            bool bClear;
        };

        bool Height(int32 X, int32 Y, int32 Level, double& Z) const;
        bool Floor(FVector& FloorPoint, double Depth = 20.) const;
        bool Clear(FVector A, FVector B) const;
        FVector Steer(int32 Id, FVector Start, FVector Step) const;
        void RefreshFixtures();

        FGrid Grid;
        TWeakObjectPtr<UWorld> World;
        TMap<int32, FTrack> Tracks;
        TArray<FProbe> Probes;
        TArray<FBody> Neighbors;
    };
}
