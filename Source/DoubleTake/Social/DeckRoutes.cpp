#include "Social/DeckRoutes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "DoubleTake.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Scenery/DeckPlan.h"
#include "Scenery/DeckStructure.h"

namespace DTWalk
{
    namespace Detail
    {
        static FPoint GridPoint(FVector P) { return {P.X, P.Y, P.Z}; }
        static FVector WorldPoint(FPoint P) { return FVector(P.X, P.Y, P.Z); }

        // Use the same collision filter as the capsule. Other people affect
        // personal space, never the permanent connectivity of the deck.
        static const FCollisionResponseParams& Response()
        {
            static const FCollisionResponseParams Filter = []()
            {
                FCollisionResponseParams R;
                R.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);
                return R;
            }();
            return Filter;
        }

        static const FCollisionQueryParams& Query()
        {
            static const FCollisionQueryParams Params(SCENE_QUERY_STAT(DTDeckRoute), false);
            return Params;
        }
    }

    bool FDeckRoutes::Floor(FVector& FloorPoint, double Depth) const
    {
        UWorld* W = World.Get();
        if (!W) return false;
        FHitResult Hit;
        if (!W->LineTraceSingleByChannel(Hit, FloorPoint + FVector(0, 0, 20), FloorPoint - FVector(0, 0, Depth), ECC_Pawn,
                                         Detail::Query(), Detail::Response())) return false;
        if (Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.735) return false;
        FloorPoint.Z = Hit.ImpactPoint.Z;
        return true;
    }

    bool FDeckRoutes::Clear(FVector A, FVector B) const
    {
        UWorld* W = World.Get();
        if (!W) return false;
        // 30 x 92 is the live pawn. Lift the bottom 8 cm to clear the tangent
        // at the foot of a stair, retaining its full 184 cm of headroom.
        static const FCollisionShape Body = FCollisionShape::MakeCapsule(30.75f, 88.f);
        const FVector Lift(0, 0, 96);
        if (A.Equals(B, 0.01))
        {
            return !W->OverlapBlockingTestByChannel(A + Lift, FQuat::Identity, ECC_Pawn, Body,
                                                    Detail::Query(), Detail::Response());
        }
        return !W->SweepTestByChannel(A + Lift, B + Lift, FQuat::Identity, ECC_Pawn, Body,
                                      Detail::Query(), Detail::Response());
    }

    bool FDeckRoutes::Height(int32 X, int32 Y, int32 Level, double& Z) const
    {
        // Narrow casts around each expected deck avoid furniture, spars and the
        // roof of the bridge. The actual collision trace supplies final height.
        bool bOnStair = false;
        double Expected = Level == 0 ? 0.0 : 310.0;
        for (const auto& Stair : Nadine::Structure::Stairs)
        {
            const double Run = (X - Stair.Foot.X) * Stair.Direction;
            if (Run < 0 || Run > 520 || FMath::Abs(Y - Stair.Foot.Y) > 69.) continue;
            if (Level != 0) return false;
            Expected = Stair.Foot.Z + Run * 310.0 / 520.0;
            bOnStair = true;
            break;
        }
        if (Level == 1 && (X < -930 || X > 1230 || FMath::Abs(Y) > 455)) return false;
        FVector P(X, Y, Expected);
        if (!Floor(P) || FMath::Abs(P.Z - Expected) > (bOnStair ? 8.0 : 4.0) || !Clear(P, P)) return false;
        Z = P.Z;
        return true;
    }

    void FDeckRoutes::Build(UWorld* InWorld)
    {
        World = InWorld;
        Probes.Reset();
        Tracks.Reset();
        Neighbors.Reset();
        const double Began = FPlatformTime::Seconds();
        Grid.Build([this](int X, int Y, int L, double& Z) { return Height(X, Y, L, Z); },
                   [this](FPoint A, FPoint B) { return Clear(Detail::WorldPoint(A), Detail::WorldPoint(B)); });
        for (const auto& Fixture : Nadine::Fixtures())
        {
            using E = EDTStation;
            if (Fixture.Kind != E::Door && Fixture.Kind != E::Cabinet && Fixture.Kind != E::Fridge &&
                Fixture.Kind != E::Drawer && Fixture.Kind != E::Wardrobe) continue;
            const FVector Feet = Fixture.Location - FVector(0, 0, Fixture.Size.Z * 0.5);
            const FVector Axis = FRotator(0, Fixture.Yaw, 0).Vector();
            const bool bDoor = Fixture.Kind == E::Door;
            const FVector A = Feet + Axis * (Fixture.Size.X * 0.5 + 43.);
            const FVector B = bDoor ? Feet - Axis * 48. : A;
            Probes.Add(FProbe{A, B, Clear(A, B)});
        }
        UE_LOG(LogDoubleTake, Display, TEXT("Social deck: %d standing points, %d regions, %.1f ms"),
               Grid.Available(), Grid.Groups(), (FPlatformTime::Seconds() - Began) * 1000.);
    }

    void FDeckRoutes::RefreshFixtures()
    {
        // Only the local grid patch changes when a passage opens or closes.
        // Every physical movement remains sweep-checked between these polls.
        for (FProbe& Probe : Probes)
        {
            const bool bNowClear = Clear(Probe.A, Probe.B);
            if (bNowClear == Probe.bClear) continue;
            Probe.bClear = bNowClear;
            Grid.Refresh(Detail::GridPoint((Probe.A + Probe.B) * 0.5), 178.,
                         [this](int X, int Y, int L, double& Z) { return Height(X, Y, L, Z); },
                         [this](FPoint A, FPoint B) { return Clear(Detail::WorldPoint(A), Detail::WorldPoint(B)); });
        }
    }

    void FDeckRoutes::Reset()
    {
        Tracks.Reset();
        Neighbors.Reset();
        RefreshFixtures();
    }

    void FDeckRoutes::Observe(const TArray<FDTSocialView>& All)
    {
        RefreshFixtures();
        Neighbors.Reset(All.Num());
        for (const auto& Person : All) Neighbors.Add(FBody{Person.Id, Person.Feet});
    }

    bool FDeckRoutes::Reachable(FVector From, FVector To) const
    {
        return Grid.Connected(Grid.Nearest(Detail::GridPoint(From)), Grid.Nearest(Detail::GridPoint(To)));
    }

    bool FDeckRoutes::StandAt(FVector& Feet) const
    {
        if (Feet.ContainsNaN()) return false;
        FVector Candidate = Feet;
        if (Floor(Candidate) && Clear(Candidate, Candidate))
        {
            const int Cell = Grid.Nearest(Detail::GridPoint(Candidate), 54.);
            if (Cell != FGrid::Missing && Clear(Candidate, Detail::WorldPoint(Grid.Point(Cell))))
            {
                Feet = Candidate;
                return true;
            }
        }
        const int Nearest = Grid.Nearest(Detail::GridPoint(Feet), 91.);
        if (Nearest == FGrid::Missing) return false;
        Feet = Detail::WorldPoint(Grid.Point(Nearest));
        return true;
    }

    bool FDeckRoutes::Sight(FVector From, FVector To) const
    {
        UWorld* W = World.Get();
        const FVector Eye(0, 0, 144);
        return W && !W->LineTraceTestByChannel(From + Eye, To + Eye, ECC_Visibility,
                                                Detail::Query(), Detail::Response());
    }

    FVector FDeckRoutes::Steer(int32 Id, FVector Start, FVector Step) const
    {
        // Head-on walkers both pass on their own right. In a narrow corridor a
        // failed sidestep falls back to the path rather than deadlocking a team.
        const FVector Dir = Step.GetSafeNormal2D();
        const FVector Right(-Dir.Y, Dir.X, 0);
        double Strongest = 0.0;
        for (const auto& Body : Neighbors)
        {
            if (Body.Id == Id) continue;
            const FVector D = Body.Feet - Start;
            if (FMath::Abs(D.Z) > 70. || D.SizeSquared2D() > 150. * 150.) continue;
            const double Along = FVector::DotProduct(D, Dir), Side = FVector::DotProduct(D, Right);
            if (Along < 1. || Along > 130. || FMath::Abs(Side) > 72.) continue;
            const double Weight = FMath::Min(1., (130. - Along) / 75.) * (1. - FMath::Abs(Side) / 72.);
            if (Weight > FMath::Abs(Strongest)) Strongest = (Side > 8. ? -Weight : Weight);
        }
        if (FMath::Abs(Strongest) < 0.05) return Step;
        const FVector Alternative = (Dir + Right * (Strongest * 1.15)).GetSafeNormal() * Step.Size();
        if (Grid.Supported(Detail::GridPoint(Start), Detail::GridPoint(Start + Alternative)) &&
            Clear(Start, Start + Alternative)) return Alternative;
        return Step;
    }

    FVector FDeckRoutes::Advance(int32 Id, FVector Feet, FVector Goal, float Speed, float Dt)
    {
        if (!World.IsValid() || Feet.ContainsNaN() || Goal.ContainsNaN() ||
            !FMath::IsFinite(Dt) || !FMath::IsFinite(Speed) || Dt <= 0 || Speed <= 0) return Feet;
        const double Budget = FMath::Min(double(Dt), 0.25) * FMath::Min(double(Speed), 900.);
        const double ToGoal = FVector::DistSquared(Feet, Goal);
        if (ToGoal <= 1.) return Feet;

        auto Visible = [this, Feet](FVector Target)
        {
            return Grid.Supported(Detail::GridPoint(Feet), Detail::GridPoint(Target)) && Clear(Feet, Target);
        };

        FTrack& Track = Tracks.FindOrAdd(Id);
        const FPoint Here = Detail::GridPoint(Feet);
        if (!Grid.Supported(Here, Here))
        {
            // A departing player can leave the substitute in mid-jump, or on
            // top of a low table. The bot movement mode has no gravity. Descend
            // onto a clear floor, stepping off the furniture first if needed.
            // No teleporting through a ceiling or closed cabin door.
            FVector Landing = Feet;
            if (Floor(Landing, 164.) && Feet.Z - Landing.Z > 12. && Clear(Feet, Landing))
            {
                Track.Revision = -1;
                return Feet + (Landing - Feet).GetClampedToMaxSize(Budget);
            }
            const int Near = Grid.Nearest(Here, 252., 0, 155.);
            if (Near >= 0 && Grid.Point(Near).Z < Feet.Z - 22.)
            {
                FVector Edge = Detail::WorldPoint(Grid.Point(Near));
                Edge.Z = Feet.Z;
                if (Clear(Feet, Edge))
                {
                    Track.Revision = -1;
                    return Feet + (Edge - Feet).GetClampedToMaxSize(Budget);
                }
            }
        }
        FVector Next = Goal;
        // Nearby targets are very often moving people. A direct pursuit should
        // update every tick without allocating an A* search for every footstep.
        if (ToGoal < 208. * 208. && Visible(Goal))
        {
            Track.Revision = -1;
        }
        else
        {
            const bool bReplan = Track.Revision != Grid.Revision() ||
                FVector::DistSquared(Track.Requested, Goal) > 56. * 56. ||
                FVector::DistSquared(Track.Last, Feet) > 75. * 75.;
            if (bReplan)
            {
                const int Start = Grid.Nearest(Detail::GridPoint(Feet), 112.);
                const int End = Grid.Nearest(Detail::GridPoint(Goal), 171., Grid.Region(Start));
                Grid.Route(Start, End, Track.Path);
                Track.Requested = Goal;
                Track.Revision = Grid.Revision();
                Track.Index = 0;
                Track.Last = Feet;
            }
            const int32 Length = static_cast<int32>(Track.Path.size());
            auto Point = [this, &Track](int32 I) { return Detail::WorldPoint(Grid.Point(Track.Path[I])); };
            while (Track.Index < Length && FVector::DistSquared(Feet, Point(Track.Index)) < 3. * 3.)
                ++Track.Index;
            if (Track.Index >= Length) return Feet;
            // Keep an unobstructed lookahead and avoid repeated 45-degree turns.
            // Being very near a wall can put a pawn between navigable grid cells,
            // so joining the first cell only requires a clear capsule sweep.
            const int32 Last = FMath::Min(Length - 1, Track.Index + 7);
            for (int32 I = Last; I > Track.Index; --I)
            {
                const FVector P = Point(I);
                if (FVector::DistSquared(P, Feet) < 245. * 245. && Visible(P))
                {
                    Track.Index = I;
                    break;
                }
            }
            Next = Point(Track.Index);
            if (!Clear(Feet, Next))
            {
                Track.Revision = -1;
                return Feet;
            }
        }

        FVector Step = (Next - Feet).GetClampedToMaxSize(Budget);
        if (ToGoal > 102. * 102. && FMath::Abs(Step.Z) < 0.2) Step = Steer(Id, Feet, Step);
        FVector P = Feet + Step;
        if (!Floor(P) || !Clear(Feet, P))
        {
            Track.Revision = -1;
            return Feet;
        }
        Track.Last = Feet + (P - Feet).GetClampedToMaxSize(Budget);
        return Track.Last;
    }
}
