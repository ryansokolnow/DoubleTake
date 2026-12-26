#include "Scenery/Mediterranean.h"
#include "Scenery/Yard.h"
#include "Scenery/NadineCues.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Nadine::Art
{
    namespace
    {
        using namespace Ink;
        constexpr double SeaLevel = -246.;
        const FRotator TowardsSun(10.8, -40.5, 0.);

        // The upper hemisphere and its sun disk are captured once by the skylight.
        // A non-uniform latitude distribution resolves a narrow apricot band near the horizon.
        void Sundown(FYard& Y)
        {
            const int32 Segments = Y.Quality < 2 ? 272 : 380;
            const int32 Rows = Y.Quality < 2 ? 44 : 62;
            const FVector ToSun = TowardsSun.Vector();
            FProcMeshSection& Sky = Y.Part(ECoat::Sky);
            for (int32 Row = 0; Row <= Rows; ++Row)
            {
                const double T = double(Row)/Rows;
                const double Elevation = -.062 + (HALF_PI+.062)*FMath::Pow(T, 1.75);
                const double S = FMath::Sin(Elevation);
                const double C = FMath::Cos(Elevation);
                for (int32 K = 0; K < Segments; ++K)
                {
                    const double A = 2.*PI*K/Segments;
                    const FVector V(C*FMath::Cos(A), C*FMath::Sin(A), S);
                    const float Height = FMath::Clamp(float(S), 0.f, 1.f);
                    const float Alignment = FMath::Max(0.f, float(V|ToSun));
                    const float Haze = FMath::Exp(-Height * 6.6f);
                    const FLinearColor Blue = FMath::Lerp(FLinearColor(.17f,.29f,.453f), FLinearColor(.052f,.126f,.257f), Height);
                    const FLinearColor Sunset = FMath::Lerp(FLinearColor(.51f,.398f,.405f), FLinearColor(.98f,.412f,.125f), Alignment*Alignment);
                    FLinearColor SkyTint = FMath::Lerp(Blue, Sunset, Haze);
                    SkyTint += FLinearColor(.445f,.199f,.048f) * FMath::Pow(Alignment, 8.f);
                    SkyTint += FLinearColor(.586f,.349f,.126f) * FMath::Pow(Alignment, 112.f);
                    // Low-contrast cirrus. Keep the noise band below the angular
                    // sampling frequency even when the camera is zoomed in.
                    const FVector NoiseP(V.X*3.15, V.Y*2.72, V.Z*12.42);
                    const float Clouds = FMath::PerlinNoise3D(NoiseP)
                        + .27f*FMath::PerlinNoise3D(NoiseP*1.96)
                        + .15f*FMath::PerlinNoise3D(NoiseP*2.91);
                    const float Veil = FMath::SmoothStep(-.24f,.79f,Clouds)*(1.f-Haze)*(.49f-Height*.31f);
                    SkyTint = FMath::Lerp(SkyTint, FLinearColor(.87f,.55f,.459f), Veil);
                    SkyTint.A = 1.f;
                    Y.Vert(Sky, V*381000., -V, {0,0}, SkyTint.ToFColor(false));
                    if (Row)
                    {
                        const uint32 A0 = (Row-1)*Segments+K;
                        const uint32 B0 = (Row-1)*Segments+((K+1)%Segments);
                        Y.Tri(Sky, A0, B0+Segments, B0);
                        if (Row < Rows) Y.Tri(Sky, A0, A0+Segments, B0+Segments);
                    }
                }
            }
            Y.At(ToSun*332000., FRotator(TowardsSun.Pitch-90., TowardsSun.Yaw, 0), [&]
            {
                Y.Ring({}, 3700., 0., FMix(0xFFCD83, ECoat::Sun), 56);
            });
            Y.Flush(TEXT("NadineSky"), false);
        }

        void Water(FYard& Y)
        {
            FProcMeshSection& WaterSurface = Y.Part(ECoat::Water);
            const int32 N = 42 + 8*Y.Quality;
            auto Span = [N](int32 K)
            {
                const double S = double(K)*2./N-1.;
                return S*(3170.+17400.*FMath::Pow(FMath::Abs(S), 2.));
            };
            for (int32 I = 0; I <= N; ++I)
            {
                for (int32 J = 0; J <= N; ++J)
                {
                    const FVector P(Span(J), Span(I), SeaLevel);
                    const double Depth = FMath::Min(P.Size2D()/13100., 1.);
                    const FLinearColor Color = FMath::Lerp(FLinearColor(.014f,.126f,.157f), FLinearColor(.035f,.095f,.136f), float(Depth));
                    const uint32 K = Y.Vert(WaterSurface, P, FVector::UpVector, {P.X/1190.,P.Y/1190.}, Color.ToFColor(false));
                    Y.Cues->SwellPositions.Add(P);
                    Y.Cues->SwellNormal.Add(FVector::UpVector);
                    if (I && J)
                    {
                        Y.Tri(WaterSurface, K-N-2, K-N-1, K);
                        Y.Tri(WaterSurface, K-N-2, K, K-1);
                    }
                }
            }
            Y.Cues->Swell = Y.Flush(TEXT("NadineRoadstead"), false, true);
            // Continue to the horizon without extending the animated vertex buffer.
            for (double A : {0.,90.,180.,270.})
            {
                Y.Yaw({}, A, [&]
                {
                    const double Start = Span(N)-90.;
                    const double End = 296000.;
                    FProcMeshSection& S = Y.Part(ECoat::Water);
                    const double H = SeaLevel-2.;
                    const FColor BlueSea = FLinearColor(.036f,.099f,.136f).ToFColor(false);
                    const FColor Haze = FLinearColor(.175f,.217f,.244f).ToFColor(false);
                    const uint32 K = Y.Vert(S,{Start,-Start,H}, FVector::UpVector, {0,0}, BlueSea);
                    Y.Vert(S,{End,-End,H}, FVector::UpVector,{101.,-98.},Haze);
                    Y.Vert(S,{End,End,H}, FVector::UpVector,{101.,112.},Haze);
                    Y.Vert(S,{Start,Start,H}, FVector::UpVector,{0,14.},BlueSea);
                    Y.Tri(S,K,K+1,K+2);
                    Y.Tri(S,K,K+2,K+3);
                });
            }
            Y.Flush(TEXT("NadineOffshore"), false);
        }

        void Villa(FYard& Y, FVector Base, int32 I)
        {
            const double L = Y.Random.FRandRange(335,735);
            const double D = Y.Random.FRandRange(205,328);
            const double H = Y.Random.FRandRange(324,788);
            const FMix Stucco[] = {FMix(0xDEAC77), FMix(0xFBF2D7), FMix(0xE3BFA0), FMix(0xEADBC2)};
            const FMix Roof = FMix(I%2 ? 0x924A2F : 0xB76C47);
            Y.Yaw(Base, Y.Random.FRandRange(-18,14), [&]
            {
                // Plastered gable ends and two slopes of terracotta.
                Y.Block({0,0,H*.5-381.}, {L,D*2.,H+762.}, Stucco[I%4]);
                for (double Side : {-1.,1.})
                {
                    const FVector A(-L*.54, D*Side*1.11, H);
                    const FVector B(L*.54, D*Side*1.11, H);
                    const FVector C(L*.54,0,H+D*.45);
                    const FVector E(-L*.54,0,H+D*.45);
                    if (Side < 0.) Y.Panel(A,B,C,E,Roof);
                    else Y.Panel(E,C,B,A,Roof);
                    const double X = L*.5*Side;
                    Y.Panel({X,-D,H},{X,D,H},{X,0,H+D*.45},{X,0,H+D*.45},Stucco[I%4]);
                    Y.Face({Side*L*.26,-D-1.,H-158.}, {54.,0,0}, {0,0,83.}, I%7 == 0 ? Glow : Midnight);
                }
                if (I%4 == 1)
                {
                    Y.Ovoid({L*.71,-31,H*.47}, {97,89,H*1.06}, 0x344B3B, 7);
                }
            });
        }

        void Coast(FYard& Y, FVector Center, double Width, double Height, double Seed, bool bVillage)
        {
            Center.Z = SeaLevel;
            Y.Yaw(Center, Center.Rotation().Yaw-90., [&]
            {
                constexpr int32 Steps = 122;
                constexpr int32 Rows = 16;
                TArray<FVector> Points;
                Points.SetNumUninitialized((Rows+1)*(Steps+1));
                auto Terrain = [&Points](int32 J, int32 I) -> FVector&
                {
                    return Points[J*(Steps+1)+I];
                };
                for (int32 J = 0; J <= Rows; ++J)
                {
                    for (int32 I = 0; I <= Steps; ++I)
                    {
                        const double U = double(I)/Steps;
                        const double V = double(J)/Rows;
                        const FVector2D P(U*9.+Seed, V*2.5+Seed);
                        const double Shape = .86 + .43*FMath::PerlinNoise2D(P) + .19*FMath::PerlinNoise2D(P*1.87)
                                                   + .10*FMath::PerlinNoise2D(P*5.18);
                        const double Z = Height * Shape * FMath::Sin(V*PI) * FMath::Sin(U*PI);
                        Terrain(J,I) = {Width*(U-.5)+Y.Random.FRandRange(-90,90),
                                        Width*(.35*V - .08 + .034*FMath::Sin(U*18.+Seed)),
                                        Z-(J == 0 || I == 0 || I == Steps ? 220. : 28.)};
                    }
                }
                auto& Hills = Y.Part(ECoat::Enamel);
                for (int32 J = 0; J <= Rows; ++J)
                {
                    for (int32 I = 0; I <= Steps; ++I)
                    {
                        const FVector P = Terrain(J,I);
                        const FVector X = Terrain(J,FMath::Min(Steps,I+1))-Terrain(J,FMath::Max(0,I-1));
                        const FVector V = Terrain(FMath::Min(Rows,J+1),I)-Terrain(FMath::Max(0,J-1),I);
                        const FVector N = (X^V).GetSafeNormal();
                        const float Brush = FMath::PerlinNoise2D({I*.31+Seed,J*.27+Seed});
                        const float Cliff = FMath::SmoothStep(.08f,.42f,1.f-float(N.Z)+Brush*.17f);
                        const float Shore = FMath::Clamp(1.f-float(P.Z/900.),0.f,1.f);
                        FLinearColor Green(.061f,.114f,.064f);
                        const FLinearColor Rock(.292f,.185f,.126f);
                        FLinearColor Tint = FMath::Lerp(Green,Rock,FMath::Max(Cliff,Shore));
                        if (!bVillage) Tint = FMath::Lerp(FLinearColor(.064f,.072f,.098f),Tint,.31f);
                        Tint = Tint*(.9f+.28f*Brush);
                        const uint32 K = Y.Vert(Hills,P,N,{0,0},Tint.ToFColor(false).WithAlpha(255),X);
                        if (I && J)
                        {
                            Y.Tri(Hills,K-Steps-2,K-Steps-1,K);
                            Y.Tri(Hills,K-Steps-2,K,K-1);
                        }
                    }
                }
                if (!bVillage) return;
                for (int32 I = 9; I < Steps-9; ++I)
                {
                    if (I%7 == 0 || (I>36 && I<63) || (I>99 && I<108)) continue;
                    Villa(Y,Terrain(1,I),I);
                    if (I%5 < 2) Villa(Y,Terrain(2,I),I+2);
                    if (I%7 == 3) Villa(Y,Terrain(3,I),I+1);
                }
                const FVector Beacon = Terrain(2,25);
                Y.Lathe(Beacon, {{257,-780},{190,1210},{263,1220},{263,1315},{191,1325},{186,1580},{0,1580}}, Ivory);
                Y.Lathe(Beacon, {{149,1580},{143,1805},{0,1810}}, Glow);
                Y.Lathe(Beacon, {{171,1810},{0,2057}}, 0xAB4E3B);
            });
        }

        void Sloop(FYard& Y, int32 Id, FVector Mooring, double Turn, FMix Canvas)
        {
            const FMix Hull = Id % 2 ? Ivory : Midnight;
            Y.Yaw({}, Turn, [&]
            {
                FVector PrevUpper, PrevLower;
                for (double Side : {-1.,1.})
                {
                    for (int32 I = 0; I <= 18; ++I)
                    {
                        const double T = double(I)/18.;
                        const double X = -689.+1400.*T;
                        const double W = 202.*FMath::Sin(.77 + 2.37*T);
                        const FVector Upper(X, W*Side, 94.+54.*T*T*T);
                        const FVector Lower(X*.94, W*.83*Side, -61.);
                        if (I)
                        {
                            Y.Panel(PrevUpper, Upper, Lower, PrevLower, Hull);
                            Y.Tube(PrevUpper, Upper, 4., Ivory, 6);
                            Y.Panel({PrevUpper.X,0,PrevUpper.Z}, PrevUpper, Upper, {Upper.X,0,Upper.Z}, Ivory);
                        }
                        PrevUpper = Upper;
                        PrevLower = Lower;
                    }
                }
                Y.Block({-117,0,153}, {524,257,108}, Ivory);
                Y.Block({-112,0,196}, {460,261,46}, Midnight);
                Y.Tube({26,0,165}, {26,0,1950}, 9., Steel);
                Y.Tube({24,0,1883},{668,0,141},2.,Steel,5);
                Y.Tube({26,0,1840},{-660,0,117},2.,Steel,5);
                Y.Panel({11,0,332},{9,0,1820},{-196,-105,1331},{-601,0,345},Canvas);
                Y.Panel({85,0,348},{395,-63,293},{619,0,204},{72,0,1618},Linen);
                Y.Tube({24,0,335},{-622,0,345},7.,Steel);
                Y.Ovoid({26,0,1953},{11,11,11},Glow,6);
            });
            const FString Name = FString::Printf(TEXT("NadineSloop%d"), Id);
            UProceduralMeshComponent* Boat = Y.Flush(*Name, false, true);
            Mooring.Z = SeaLevel;
            Boat->SetRelativeLocation(Mooring);
            Y.Cues->Boats.Add(Boat);
            Y.Cues->Moorings.Add(Mooring);
        }

        void Lamp(FYard& Y, FVector Location, FColor Color, float Candela, float Radius, int32 MinimumTier)
        {
            UPointLightComponent* L = NewObject<UPointLightComponent>(Y.Host);
            L->SetupAttachment(Y.Host->GetRootComponent());
            L->SetMobility(EComponentMobility::Movable);
            L->SetRelativeLocation(Location);
            L->SetIntensityUnits(ELightUnits::Candelas);
            L->SetIntensity(Candela);
            L->SetLightColor(FLinearColor::FromSRGBColor(Color));
            L->SetAttenuationRadius(Radius);
            L->SetSourceRadius(23.f);
            L->SetCastShadows(false);
            L->SetVisibility(Y.Quality >= MinimumTier);
            L->RegisterComponent();
            Y.Cues->Lamps.Add(L);
            Y.Cues->MinimumQuality.Add(MinimumTier);
        }
    }

    void Horizon(FYard& Y)
    {
        Sundown(Y);
        Water(Y);
        Coast(Y, {-30500., 38200., 0}, 73600., 5370., 9.14, true);
        Coast(Y, {35060., 52900., 0}, 91100., 8870., 2.7, false);
        Coast(Y, {24010., 41700., 0}, 40700., 2420., 3.6, true);
        Coast(Y, {-16000.,-63700., 0}, 68300., 4850., 6.4, false);
        Coast(Y, {-68000.,-12750., 0}, 82700., 6810., 7.14, false);
        Y.Flush(TEXT("NadineCoast"), false);
        Sloop(Y, 0, {7860., -4930., 0}, 51., Ivory);
        Sloop(Y, 1, {-3300., 8120., 0}, -19., FMix(0xAD573A));
        Sloop(Y, 2, {16410., 2110., 0}, 112., FMix(0xF5E1BD));
        Sloop(Y, 3, {-12360.,-7700., 0}, -29., FMix(0xD4E9E3));
    }

    void Lighting(FYard& Y)
    {
        UDirectionalLightComponent* Sun = NewObject<UDirectionalLightComponent>(Y.Host, TEXT("NadineSunlight"));
        Sun->SetupAttachment(Y.Host->GetRootComponent());
        Sun->SetMobility(EComponentMobility::Movable);
        Sun->SetRelativeRotation((-TowardsSun.Vector()).Rotation());
        Sun->SetLightColor(FLinearColor::FromSRGBColor(FColor(255,207,157)));
        Sun->SetLightSourceAngle(1.06f);
        Sun->SetIntensity(8.6f);
        Sun->SetAtmosphereSunLight(false);
        Sun->SetCastShadows(true);
        Sun->SetShadowBias(.36f);
        Sun->SetCascadeDistributionExponent(1.65f);
        Sun->SetDynamicShadowDistanceMovableLight(4050.f);
        Sun->SetDynamicShadowCascades(3);
        Sun->RegisterComponent();
        Y.Cues->Sun = Sun;

        USkyLightComponent* Fill = NewObject<USkyLightComponent>(Y.Host, TEXT("NadineAmbient"));
        Fill->SetupAttachment(Y.Host->GetRootComponent());
        Fill->SetMobility(EComponentMobility::Movable);
        Fill->SetRelativeLocation({0., 0., 928.});
        Fill->SkyDistanceThreshold = 4500.f;
        Fill->CubemapResolution = Y.Quality < 2 ? 64 : 128;
        Fill->bRealTimeCapture = false;
        Fill->bLowerHemisphereIsBlack = true;
        Fill->LowerHemisphereColor = FLinearColor(.29f,.315f,.322f);
        Fill->bCaptureEmissiveOnly = true;
        Fill->SetIntensity(1.0f);
        Fill->SetCastShadows(false);
        Fill->RegisterComponent();

        UExponentialHeightFogComponent* Haze = NewObject<UExponentialHeightFogComponent>(Y.Host, TEXT("NadineHaze"));
        Haze->SetupAttachment(Y.Host->GetRootComponent());
        Haze->SetMobility(EComponentMobility::Movable);
        Haze->SetRelativeLocation({0.,0.,-156.});
        Haze->SetVolumetricFog(false);
        Haze->SetFogDensity(.014f);
        Haze->SetFogHeightFalloff(.065f);
        Haze->SetFogMaxOpacity(.52f);
        Haze->SetStartDistance(2090.f);
        Haze->SetFogCutoffDistance(315000.f);
        Haze->SetFogInscatteringColor(FLinearColor(.572f,.499f,.475f));
        Haze->RegisterComponent();

        // Radius-limited, non-shadowed practicals. Avoid a point light per decorative bulb.
        Lamp(Y, {-1470.,-293.,198.}, {255,178,85}, 5.1f, 353, 0);
        Lamp(Y, {-1580.,217.,169.}, {255,96,92}, 3.7f, 351, 0);
        Lamp(Y, {-426.,-210.,236.}, {255,187,107}, 5.9f, 400, 0);
        Lamp(Y, {-439.,246.,220.}, {255,199,141}, 5.2f, 422, 0);
        Lamp(Y, {599.,-254.,243.}, {255,233,213}, 5.6f, 379, 0);
        Lamp(Y, {515.,10.,220.}, {255,183,108}, 3.5f, 378, 1);
        Lamp(Y, {801.,10.,521.}, {135,213,227}, 3.9f, 331, 1);
        Lamp(Y, {223.,286.,208.}, {255,156,75}, 2.9f, 223, 1);
        Lamp(Y, {601.,286.,208.}, {255,156,75}, 2.9f, 223, 1);
        Lamp(Y, {-2205.,-285.,196.}, {255,192,126}, 2.75f, 243, 2);
        Lamp(Y, {-2205.,285.,196.}, {255,192,126}, 2.75f, 243, 2);
        Lamp(Y, {1730.,0.,195.}, {255,191,142}, 3.9f, 325, 2);
    }

    void Animate(UNadineCues& Cues, float Seconds, bool bLights, int32 Music, int32 Quality)
    {
        const int32 Tier = FMath::Clamp(Quality, 0, 3);
        if (Cues.LastQuality != Tier && Cues.Sun)
        {
            Cues.Sun->SetDynamicShadowCascades(FMath::Min(4,Tier+2));
            Cues.Sun->SetDynamicShadowDistanceMovableLight(3080.f+750.f*Tier);
        }
        if (Cues.LastQuality != Tier || Cues.LastSwitch != int32(bLights))
        {
            if (Cues.Bulbs) Cues.Bulbs->SetScalarParameterValue(TEXT("Glow"), bLights ? 6.f : .042f);
            for (int32 I=0; I<Cues.Lamps.Num(); ++I)
            {
                Cues.Lamps[I]->SetVisibility(bLights && Tier >= Cues.MinimumQuality[I]);
            }
            Cues.LastSwitch = int32(bLights);
            Cues.LastQuality = Tier;
        }
        if (Cues.MusicPanel)
        {
            if (Cues.LastTrack != Music)
            {
                const FLinearColor Tone = Music == 1 ? FLinearColor(.94f,.245f,.081f) : FLinearColor(.064f,.81f,.679f);
                Cues.MusicPanel->SetVectorParameterValue(TEXT("Color"), Tone);
                Cues.LastTrack = Music;
            }
            const float Beat = bLights && Music > 0 ? 1.35f+.83f*FMath::Sin(Seconds*(Music == 1 ? 6.07f : 5.2f)) : .054f;
            if (!FMath::IsNearlyEqual(Cues.LastBeat, Beat, .015f))
            {
                Cues.MusicPanel->SetScalarParameterValue(TEXT("Glow"), Beat);
                Cues.LastBeat = Beat;
            }
        }
        for (int32 I = 0; I < Cues.Boats.Num(); ++I)
        {
            const double T = Seconds*.87 + I*3.1;
            Cues.Boats[I]->SetRelativeLocationAndRotation(Cues.Moorings[I]+FVector(0,0,11.*FMath::Sin(T)),
                FRotator(.61*FMath::Cos(T*.68),2.7*FMath::Sin(T*.13),1.86*FMath::Sin(T*.93)));
        }
        if (!Cues.Swell || (Seconds >= Cues.LastSwell && Seconds-Cues.LastSwell < (Tier == 0 ? .094f : .044f))) return;
        Cues.LastSwell = Seconds;
        for (int32 I = 0; I < Cues.SwellPositions.Num(); ++I)
        {
            FVector& P = Cues.SwellPositions[I];
            const double T0 = P.X*.0042 + P.Y*.0031 - Seconds*1.07;
            const double T1 = P.X*.0079 - P.Y*.0065 + Seconds*1.62;
            const double T2 = P.Y*.018 + P.X*.0082 - Seconds*2.41;
            const double Fade = FMath::Clamp((19100.-P.Size2D())/4500., 0., 1.);
            P.Z = SeaLevel + Fade*(13.1*FMath::Sin(T0)+6.4*FMath::Sin(T1)+3.6*FMath::Sin(T2));
            const double A=13.1*FMath::Cos(T0), B=6.4*FMath::Cos(T1), C=3.6*FMath::Cos(T2);
            Cues.SwellNormal[I] = FVector(-Fade*(.0042*A+.0079*B+.0082*C),
                                          -Fade*(.0031*A-.0065*B+.018*C),1.).GetSafeNormal();
        }
        Cues.Swell->UpdateMeshSection(0,Cues.SwellPositions,Cues.SwellNormal,{},{},{});
    }
}
