#if WITH_DEV_AUTOMATION_TESTS

#include "Scenery/DeckPlan.h"
#include "Scenery/DeckStructure.h"
#include "Scenery/Nadine.h"
#include "Play/DTMatch.h"
#include "Components/BoxComponent.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

namespace Nadine::Testing
{
    constexpr auto Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter;

    bool ValidStand(UWorld* W, FVector Base)
    {
        FHitResult Hit;
        if (!W->LineTraceSingleByChannel(Hit, Base+FVector(0,0,5), Base-FVector(0,0,5), ECC_Pawn)
            || Hit.bStartPenetrating || FMath::Abs(Hit.ImpactPoint.Z-Base.Z) > .51) return false;
        return !W->OverlapBlockingTestByChannel(Base+FVector(0,0,94), FQuat::Identity, ECC_Pawn,
                                                  FCollisionShape::MakeCapsule(30.f,92.f));
    }

    bool Accessible(UWorld* W, const FDTFixture& Site, const UBoxComponent* Bounds)
    {
        const FVector Target = Site.Location + FVector(0,0,FMath::Min(16., Site.Size.Z*.24));
        for (double Distance : {111.,140.,84.,171.,196.,66.})
        {
            for (int32 Offset = 0; Offset < 13; ++Offset)
            {
                // Stand in front of the device, turning at most 72 degrees either way.
                const double Degrees = Site.Yaw + ((Offset+1)/2)*(Offset%2 ? -12. : 12.);
                const FVector Forward = FRotator(0, Degrees, 0).Vector();
                FVector Ground = Site.Location + Distance*Forward;
                Ground.Z = Site.Location.Z >= 310. ? 310. : 0.;
                if (!ValidStand(W,Ground)) continue;
                const FVector Eye = Ground - 10.*Forward + FVector(0,0,168.);
                const FVector ToSite = Target-Eye;
                if (ToSite.Size() >= DT::Reach || FMath::Abs(ToSite.Rotation().Pitch) > 81.) continue;
                FHitResult Hit;
                if (W->LineTraceSingleByChannel(Hit,Eye,Target,ECC_Visibility)
                    && Hit.GetComponent() == Bounds) return true;
            }
        }
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSceneryPaths, "DoubleTake.Scenery.Access", Nadine::Testing::Flags)
bool FDTSceneryPaths::RunTest(const FString& Parameters)
{
    using E = EDTStation;
    using namespace Nadine::Testing;
    UWorld::InitializationValues Init;
    Init.CreateNavigation(false).CreateAISystem(false).CreatePhysicsScene(true)
        .AllowAudioPlayback(false).RequiresHitProxies(false).EnableTraceCollision(true)
        .ShouldSimulatePhysics(false).SetTransactional(false).CreateFXSystem(false);
    UWorld* W = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true,
                                    ERHIFeatureLevel::Num, &Init);
    if (!TestNotNull(TEXT("Physics test world"), W)) return false;
    ON_SCOPE_EXIT { W->DestroyWorld(false); };
    AActor* Host = W->SpawnActor<AActor>();
    if (!TestNotNull(TEXT("Scenery test host"), Host)) return false;
    auto* Anchor = NewObject<USceneComponent>(Host);
    Anchor->SetMobility(EComponentMobility::Static);
    Host->SetRootComponent(Anchor);
    Anchor->RegisterComponent();
    Nadine::Build(Host, -1);
    const int32 InitialCount = Host->GetComponents().Num();
    Nadine::Build(Host, -1);
    TestEqual(TEXT("A repeated initialization does not duplicate the boat"), Host->GetComponents().Num(), InitialCount);

    const auto Sites = Nadine::Fixtures();
    const auto Repeat = Nadine::Fixtures();
    TArray<UBoxComponent*> Bounds;
    TSet<E> Types;
    TSet<EDTItem> Items;
    int32 Supported = 0;
    for (int32 I = 0; I < Sites.Num(); ++I)
    {
        const auto& Site = Sites[I];
        if (!Repeat.IsValidIndex(I) || Site.Location != Repeat[I].Location || Site.Kind != Repeat[I].Kind
            || Site.Label.IsEmpty() || Site.Location.ContainsNaN() || Site.Size.GetMin() <= 0.)
        {
            AddError(FString::Printf(TEXT("Invalid or unstable fixture at index %d"), I));
            return false;
        }
        Types.Add(Site.Kind);
        if (Site.Kind == E::Loose) Items.Add(DT::FromLabel(Site.Label));
        const bool bWall = Site.Kind == E::Switch || Site.Kind == E::Mirror;
        const FVector Base = bWall ? Site.Location : Site.Location - FVector(0,0,Site.Size.Z*.5);
        const FVector Axis = bWall ? FRotator(0,Site.Yaw,0).Vector() : FVector::UpVector;
        FHitResult Hit;
        if (!W->LineTraceSingleByChannel(Hit,Base+4.*Axis,Base-(bWall ? 19. : 2.)*Axis,ECC_Visibility)
            || Hit.bStartPenetrating || (!bWall && FMath::Abs(Hit.ImpactPoint.Z-Base.Z) > .26))
        {
            AddError(FString::Printf(TEXT("Unsupported %s at %s"), *Site.Label, *Base.ToString()));
        }
        else ++Supported;
    }
    TestTrue(TEXT("All ten portable item classes represented"), Items.Num() == 10 && !Items.Contains(EDTItem::None));
    TestEqual(TEXT("All station types represented"), Types.Num(), static_cast<int32>(E::Clue)+1);

    // Recreate the same blocking envelopes as ADTStation, with no project game mode,
    // network, render resources or movement code required by this geometry test.
    for (const auto& Site : Sites)
    {
        UBoxComponent* B = NewObject<UBoxComponent>(Host);
        B->SetupAttachment(Anchor);
        B->InitBoxExtent(Site.Size*.5 + (Site.Kind == E::Loose ? FVector(1.5,1.5,2.) : FVector::ZeroVector));
        B->SetRelativeLocationAndRotation(Site.Location, FRotator(0,Site.Yaw,0));
        B->SetCanEverAffectNavigation(false);
        B->SetGenerateOverlapEvents(false);
        B->SetCollisionObjectType(ECC_WorldDynamic);
        B->SetCollisionResponseToAllChannels(ECR_Ignore);
        B->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        if (Site.Kind == E::Door || Site.Kind == E::Seat || Site.Kind == E::Wardrobe
            || Site.Kind == E::Cabinet || Site.Kind == E::Drawer || Site.Kind == E::Fridge)
        {
            B->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        }
        B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        B->RegisterComponent();
        Bounds.Add(B);
    }

    for (int32 I=0; I<4; ++I)
    {
        TestTrue(FString::Printf(TEXT("Player %d has head and foot clearance"), I), ValidStand(W,Nadine::Start(I)));
    }
    TestTrue(TEXT("Holding area clearance"), ValidStand(W,Nadine::Waiting()));
    for (double Lane : {-545.,0.,545.})
    {
        FHitResult Hit;
        if (W->SweepSingleByChannel(Hit,{-2380.,Lane,94.},{1740.,Lane,94.},
            FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(30.f,92.f)))
        {
            AddError(FString::Printf(TEXT("Longitudinal route %.1f blocked at %s by %s"),
                Lane,*Hit.ImpactPoint.ToString(),*GetNameSafe(Hit.GetComponent())));
        }
    }
    for (const auto& Stair : Nadine::Structure::Stairs)
    {
        TestTrue(TEXT("Approach to stair has full headroom"),
            ValidStand(W,Stair.Foot-FVector(59.*Stair.Direction,0,0)));
        TestTrue(TEXT("Top landing has full headroom"),
            ValidStand(W,Stair.Top()+FVector(59.*Stair.Direction,0,0)));
        for (int32 Step=1; Step<18; ++Step)
        {
            const FVector Expected = FMath::Lerp(Stair.Foot,Stair.Top(),Step/18.);
            FHitResult Hit;
            if (!W->LineTraceSingleByChannel(Hit,Expected+FVector(0,0,13.),Expected-FVector(0,0,13.),ECC_Pawn)
                || (Hit.ImpactPoint-Expected).Size()>.21 || Hit.ImpactNormal.Z < .75)
            {
                AddError(FString::Printf(TEXT("Walkable ramp mismatch at %s"),*Expected.ToString()));
                break;
            }
        }
    }

    int32 Views = 0;
    for (int32 State=0; State<2; ++State)
    {
        if (State == 1)
        {
            for (int32 I=0; I<Sites.Num(); ++I)
            {
                const auto& Site = Sites[I];
                if (Site.Kind != E::Door) continue;
                const FVector Slide = FRotationMatrix(FRotator(0,Site.Yaw,0)).GetUnitAxis(EAxis::Y);
                Bounds[I]->SetRelativeLocation(Site.Location+Slide*Site.Size.Y*.89);
            }
        }
        for (int32 I=0; I<Sites.Num(); ++I)
        {
            auto Site = Sites[I];
            if (State == 1 && Site.Kind == E::Door)
            {
                // The exposed latch must remain visible on the edge of the pocket.
                const FVector Slide = FRotationMatrix(FRotator(0,Site.Yaw,0)).GetUnitAxis(EAxis::Y);
                Site.Location += Slide*Site.Size.Y*.445;
            }
            if (!Accessible(W,Site,Bounds[I]))
            {
                AddError(FString::Printf(TEXT("No standing eye-line to station %d (%s), door state %d"),
                                          I,*Site.Label,State));
            }
            else ++Views;
        }
    }
    AddInfo(FString::Printf(TEXT("%d/%d fixtures supported, %d/%d direct eye-lines; 3 full lanes, 2 ramps."),
                             Supported,Sites.Num(),Views,2*Sites.Num()));
    return true;
}

#endif
