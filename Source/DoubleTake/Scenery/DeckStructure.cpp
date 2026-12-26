#include "Scenery/DeckStructure.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Actor.h"

namespace Nadine::Structure
{
    TArray<FWall> Bulkheads()
    {
        using E = FWall::EFace;
        TArray<FWall> List;
        auto Across = [&List](double X, double A, double B, E Kind, double Base = 0., double Head = 286., double Thick = 18.)
        {
            List.Add(FWall{{X, (A+B)*0.5, (Base+Head)*0.5}, {Thick, B-A, Head-Base}, Kind});
        };
        auto Along = [&List](double Y, double A, double B, E Kind, double Base = 0., double Head = 286., double Thick = 16.)
        {
            List.Add(FWall{{(A+B)*0.5, Y, (Base+Head)*0.5}, {B-A, Thick, Head-Base}, Kind});
        };

        // Center companionway and the two cross-deck escape routes always stay open.
        for (double X : {-930., 1230.})
        {
            Across(X, -427., -121., E::Panel);
            Across(X, 121., 427., E::Panel);
            Across(X, -121., 121., E::Transit, 235.);
        }
        for (double Y : {-420., 420.})
        {
            Along(Y, -921., -120., E::Window);
            Along(Y, -120., 18., E::Transit, 225.);
            Along(Y, 18., 122., E::Panel);
            Along(Y, 122., 1221., E::Window);
        }
        Across(122., -412., -122., E::Panel);
        Across(122., 122., 412., E::Panel);
        Across(488., 138., 412., E::Panel);
        Across(855., 138., 412., E::Panel);

        Along(-130., 131., 184., E::Panel);
        Along(-130., 184., 352., E::Transit, 219.);
        Along(-130., 352., 930., E::Panel);
        Along(-130., 930., 1100., E::Transit, 219.);
        Along(-130., 1100., 1221., E::Panel);

        // Sliding doors open into deep wall pockets on their right in world space.
        Along(130., 131., 172., E::Panel);
        Along(130., 172., 298., E::Transit, 224.);
        Along(130., 298., 539., E::Panel);
        Along(130., 539., 665., E::Transit, 224.);
        Along(130., 665., 969., E::Panel);
        Along(130., 969., 1100., E::Transit, 224.);
        Along(130., 1100., 1221., E::Panel);

        Across(318., -232., -98., E::Bridge, 310., 566., 12.);
        Across(318., 98., 232., E::Bridge, 310., 566., 12.);
        Across(318., -98., 98., E::Transit, 535., 566., 12.);
        Across(1026., -232., 232., E::Bridge, 310., 566., 12.);
        for (double Y : {-226., 226.})
        {
            Along(Y, 324., 1020., E::Bridge, 310., 566., 12.);
        }
        return List;
    }

    void Collision(AActor* Host)
    {
        int32 Index = 0;
        auto Box = [Host, &Index](const FVector& Center, const FVector& Size,
                                  const FRotator& Rotation = FRotator::ZeroRotator, bool bRailGuard = false)
        {
            // A fixed order and network-addressable names keep movement bases consistent,
            // including when clients choose a different visual preset from the server.
            FName Name(*FString::Printf(TEXT("NadineCollision_%03d"), Index++));
            UBoxComponent* B = NewObject<UBoxComponent>(Host, Name);
            if (Host->GetRootComponent()->Mobility == EComponentMobility::Static)
            {
                B->SetupAttachment(Host->GetRootComponent());
            }
            B->SetMobility(EComponentMobility::Static);
            B->SetNetAddressable();
            B->SetCanEverAffectNavigation(false);
            B->SetGenerateOverlapEvents(false);
            B->SetHiddenInGame(true);
            B->InitBoxExtent(Size * 0.5);
            B->SetRelativeLocationAndRotation(Center, Rotation);
            B->SetCollisionProfileName(TEXT("BlockAll"));
            B->SetCollisionObjectType(ECC_WorldStatic);
            if (bRailGuard)
            {
                B->SetCollisionResponseToAllChannels(ECR_Ignore);
                B->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
                B->CanCharacterStepUpOn = ECB_No;
            }
            B->RegisterComponent();
        };
        auto Rect = [&Box](double X, double Y, double Width, double Depth, double Height, double Feet = 0.)
        {
            Box({X, Y, Feet + Height * 0.5}, {Width, Depth, Height});
        };

        // The main running surface is continuous. Tapered end stations are behind rails.
        Rect(-260., 0., 4310., 1360., 31., -31.);
        Rect(150., 0., 2160., 910., 24., 286.);
        Rect(672., 0., 772., 503., 22., 566.);

        auto Barrier = [&Box](FVector A, FVector B, double Sill)
        {
            const FVector D = B-A;
            const FVector Mid = (A+B)*0.5;
            const FRotator R = D.Rotation();
            Box(Mid + FVector(0., 0., Sill*0.5), {D.Size()+1., 8., Sill}, R);
            Box(Mid + FVector(0., 0., 99.), {D.Size()+4., 8., 198.}, R, true);
        };
        for (int32 I = 1; I < UE_ARRAY_COUNT(Stations); ++I)
        {
            const FVector2D& A = Stations[I-1];
            const FVector2D& B = Stations[I];
            if (B.X <= -2420. || A.X >= 1900.)
            {
                // Progressively shorten the outboard edge as the bow narrows.
                Rect((A.X+B.X)*0.5, 0., B.X-A.X, 2.*FMath::Max(A.Y, B.Y), 31., -31.);
            }
            for (double Side : {-1., 1.})
            {
                Barrier({A.X, A.Y * Side, 0}, {B.X, B.Y * Side, 0}, 36.);
            }
        }
        // Overlap by a few centimetres to prevent seams by the transom and first bow station.
        Rect(-2417., 0., 8., 1350., 31., -31.);
        Rect(1897., 0., 8., 1220., 31., -31.);
        Barrier({-2700, -480, 0}, {-2700, 480, 0}, 36.);

        for (const FStair& Stair : Stairs)
        {
            const FVector Bottom = Stair.Foot;
            const FVector Top = Stair.Top();
            const FRotator Angle = (Top-Bottom).Rotation();
            const FVector Mid = (Top+Bottom)*0.5;
            Box(Mid - Angle.RotateVector({0,0,7}), {(Top-Bottom).Size(), 136., 14.}, Angle);
            for (double Side : {-69., 69.})
            {
                Box({Mid.X, Mid.Y+Side, 206.}, {520., 6., 412.}, FRotator::ZeroRotator, true);
                // Four overlapping supports approximate the stair solid from the side.
                for (int32 J = 0; J < 4; ++J)
                {
                    Rect(Bottom.X+Stair.Direction*(65.+130.*J), Mid.Y+Side, 130., 5., 38.75+77.5*J);
                }
            }
        }
        Barrier({-930,-455,310}, {1230,-455,310}, 12.);
        Barrier({-930,455,310}, {1230,455,310}, 12.);
        Barrier({-930,-455,310}, {-930,276,310}, 12.);
        Barrier({-930,414,310}, {-930,455,310}, 12.);
        Barrier({1230,455,310}, {1230,-276,310}, 12.);
        Barrier({1230,-414,310}, {1230,-455,310}, 12.);

        for (const FWall& Wall : Bulkheads()) Box(Wall.Center, Wall.Size);

        // Furniture collision is intentionally simpler than the build-up of trim and glass.
        Rect(-2642., 0., 89., 362., 77.);
        for (double Y : {-285., 285.}) Rect(-2110., Y, 90., 220., 102.);
        Rect(-1490., -240., 510., 68., 109.);
        Rect(-1490., -432., 518., 65., 222.);
        Rect(-1775., 266., 84., 245., 100.);
        Rect(-1080., 171., 114., 112., 85.);
        Rect(-882., -263., 77., 230., 103.);
        Rect(-448., -365., 513., 91., 84.);
        Rect(-448., -182., 216., 81., 54.);
        Rect(-457., 251., 366., 132., 77.);
        Rect(-457., 349., 351., 57., 86.);
        Rect(-690., 251., 55., 61., 86.);
        Rect(-224., 251., 55., 61., 86.);
        Rect(477., -377., 689., 70., 94.);
        for (double X : {380., 747.}) Rect(X, 313., 149., 196., 57.);
        Rect(969., 379., 180., 66., 94.);
        Rect(1143., 313., 128., 194., 214.);
        Rect(911., 251., 73., 48., 48.);
        Rect(2516., 0., 97., 97., 52.);
        Rect(2437., 344., 49., 49., 156.);
        Rect(1490., 260., 167., 133., 102.);
        Rect(1845., 0., 90., 220., 102.);
        for (double Side : {-1.,1.}) Rect(91., Side*184., 182., 80., 36., 310.);
        Rect(951., 0., 99., 393., 98., 310.);
        UE_LOG(LogTemp, Display, TEXT("Nadine: %d static collision volumes, main deck 0, flybridge 310"), Index);
    }
}
