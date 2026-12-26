#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

class UNadineCues;
class UMaterialInstanceDynamic;

namespace Nadine::Art
{
    enum class ECoat : uint8
    {
        Enamel, Brushed, Velvet, Wood, Fabric, Stone, Glass, Light, Bulb, Music, Sky, Sun, Water, Count
    };

    struct FMix
    {
        FColor Linear;
        ECoat Coat;

        // Hex swatches are authored in sRGB. UE passes the physical vertex bytes in linear space.
        FMix(uint32 RGB, ECoat Surface = ECoat::Enamel)
            : Linear(FLinearColor::FromSRGBColor(FColor((RGB >> 16) & 255, (RGB >> 8) & 255, RGB & 255)).ToFColor(false))
            , Coat(Surface)
        {
        }
        FMix(FColor Tint, ECoat Surface) : Linear(Tint), Coat(Surface) {}
        FMix Shade(float Factor) const { return FMix((Linear.ReinterpretAsLinear()*Factor).ToFColor(false).WithAlpha(255), Coat); }
    };

    namespace Ink
    {
        inline const FMix Ivory(0xF9F2E6), Porcelain(0xFFF9EE), Vanilla(0xE7DCCB), Midnight(0x122A39), Petrol(0x19565C);
        inline const FMix Steel(0xDFE5E8, ECoat::Brushed), Bronze(0xE6B267, ECoat::Brushed), Gilt(0xFFE09B, ECoat::Brushed);
        inline const FMix Leather(0xC97441, ECoat::Velvet), Coal(0x171E23, ECoat::Velvet), Rubber(0x23272F, ECoat::Velvet);
        inline const FMix Oak(0xEDA66A, ECoat::Wood), Walnut(0x854427, ECoat::Wood), Rosewood(0x673421, ECoat::Wood);
        inline const FMix Twill(0xFFF5D8, ECoat::Fabric), Coral(0xF47C59, ECoat::Fabric), Linen(0xFFFDF4, ECoat::Fabric);
        inline const FMix Marine(0x20656C, ECoat::Fabric), Blue(0x24405A, ECoat::Fabric), Slate(0x223F46, ECoat::Stone);
        inline const FMix Vein(0xFFF7E4, ECoat::Stone), Crystal(0x98B8BB, ECoat::Glass), Glazing(0x2A5664, ECoat::Glass);
        inline const FMix Glow(0xFFE097, ECoat::Light), Amber(0xFFBC69, ECoat::Bulb), Track(0xFDF3C8, ECoat::Music);
    }

    /** Geometry batches are split by area for frustum culling, never one component per detail. */
    class FYard
    {
        static constexpr int32 Types = static_cast<int32>(ECoat::Count);
        FProcMeshSection Sections[Types];
        UMaterialInstanceDynamic* Materials[Types] = {};
        UMaterialInstanceDynamic* Material(ECoat Surface);
        TArray<UProceduralMeshComponent*> StaticZones;
        TArray<FProcMeshSection*> OpaqueSections;
        bool bDeckPass = false;

    public:
        AActor* Host;
        UNadineCues* Cues;
        int32 Quality;
        int32 TriangleCount = 0;
        int32 BatchCount = 0;
        int32 MaxZoneTriangles = 0;
        FRandomStream Random{61994};
        FTransform Frame = FTransform::Identity;

        FYard(AActor* Owner, UNadineCues* Controls, int32 Tier)
            : Host(Owner), Cues(Controls), Quality(Tier) {}

        void BeginDeck() { bDeckPass = true; }
        void FinishDeck();

        // Geometry helpers use conventional right-handed cross products, with winding converted
        // once in Tri() to UE's clockwise front faces.
        FProcMeshSection& Part(ECoat Type) { return Sections[static_cast<int32>(Type)]; }
        uint32 Vert(FProcMeshSection& Part, FVector P, FVector N, FVector2D UV, FColor Tint,
                    FVector Tangent = FVector::ForwardVector);
        void Tri(FProcMeshSection& Part, uint32 A, uint32 B, uint32 C);
        void Panel(FVector A, FVector B, FVector C, FVector D, FMix Paint,
                   FVector2D UVStart = FVector2D::ZeroVector);
        void Face(FVector Center, FVector U, FVector V, FMix Paint);
        void Block(FVector P, FVector Size, FMix Paint);
        void Soft(FVector P, FVector Size, FMix Paint, double Radius, double Edge = 1.);
        void Tube(FVector A, FVector B, double Radius, FMix Paint, int32 N = 8, bool bClose = false);
        void Lathe(FVector P, std::initializer_list<FVector2D> Profile, FMix Paint, int32 N = 14);
        void Ovoid(FVector P, FVector Radius, FMix Paint, int32 N = 12);
        void Ring(FVector P, double Outer, double Inner, FMix Paint, int32 N = 32);
        void Plaque(FVector P, double Yaw, double Height, double Width, const TCHAR* Text,
                    FColor Tint = FColor(255, 230, 179));
        void Nameplate(FVector P, double Yaw, double Width, double Height, const TCHAR* Text);
        UProceduralMeshComponent* Flush(const TCHAR* Zone, bool bCast = true, bool bMoves = false);
        template <class T>
        void At(FVector P, FRotator R, T&& Fn)
        {
            const FTransform Previous = Frame;
            Frame = FTransform(R, P)*Previous;
            Fn();
            Frame = Previous;
        }
        template <class T>
        void Yaw(FVector P, double Degrees, T&& Fn) { At(P, FRotator(0, Degrees, 0), Forward<T>(Fn)); }
    };
}
