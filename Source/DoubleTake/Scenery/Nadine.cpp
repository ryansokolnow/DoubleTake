#include "Scenery/Nadine.h"
#include "Scenery/Architecture.h"
#include "Scenery/Dressing.h"
#include "Scenery/DeckStructure.h"
#include "Scenery/Mediterranean.h"
#include "Scenery/NadineCues.h"
#include "Scenery/Yard.h"
#include "GameFramework/Actor.h"

namespace Nadine
{
    void Build(AActor* Host, int32 Quality)
    {
        if (!IsValid(Host) || !Host->GetRootComponent() || Host->FindComponentByClass<UNadineCues>()) return;
        UNadineCues* Cues = NewObject<UNadineCues>(Host, TEXT("NadineCues"));
        Cues->RegisterComponent();
        Structure::Collision(Host);
        if (Quality < 0 || Host->GetNetMode() == NM_DedicatedServer) return;
        Art::FYard Yard(Host, Cues, FMath::Clamp(Quality, 0, 3));
        Art::Horizon(Yard);
        Yard.BeginDeck();
        Art::Architecture(Yard);
        Art::OuterDeck(Yard);
        Art::Saloon(Yard);
        Art::LowerCabins(Yard);
        Art::Flybridge(Yard);
        Yard.FinishDeck();
        Art::Lighting(Yard);
        UE_LOG(LogTemp, Display, TEXT("Nadine: %d mesh sections, %d triangles, largest zone %d, tier %d"),
            Yard.BatchCount, Yard.TriangleCount, Yard.MaxZoneTriangles, Yard.Quality);
    }

    void Update(AActor* Host, float Seconds, bool bLights, int32 Music, int32 Quality)
    {
        if (!IsValid(Host) || Quality < 0) return;
        if (UNadineCues* Cues = Host->FindComponentByClass<UNadineCues>(); Cues && Cues->Sun)
        {
            Art::Animate(*Cues, Seconds, bLights, Music, Quality);
        }
    }
}
