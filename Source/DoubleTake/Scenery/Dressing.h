#pragma once

#include "Scenery/Yard.h"

namespace Nadine::Art
{
    // Local +Y is the guest-facing side of counters. The supplied point is the base center.
    void Console(FYard& Y, FVector P, double Yaw, FVector Size, FMix Face, FMix Top);
    void Compass(FYard& Y, FVector P, double Radius, FMix A, FMix B);
    void Flute(FYard& Y, FVector Base, bool bFilled = true);
    void Bottle(FYard& Y, FVector Base, int32 Variety);
    void Candle(FYard& Y, FVector Base);
    void PlaceSetting(FYard& Y, FVector Base, double Turn);
    void Papers(FYard& Y, FVector Base, double Turn, int32 Count);
    void Bouquet(FYard& Y, FVector Base, FMix Blossoms);
    void Topiary(FYard& Y, FVector Base, double Scale);
    void Festoon(FYard& Y, FVector From, FVector To, double Drop, int32 Count);
    void Cushion(FYard& Y, FVector P, FVector Size, FMix Color);
    void OuterDeck(FYard& Y);
    void Saloon(FYard& Y);
    void LowerCabins(FYard& Y);
    void Flybridge(FYard& Y);
}
