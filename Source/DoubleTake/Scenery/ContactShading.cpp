#include "Scenery/Yard.h"

namespace Nadine::Art
{
    namespace
    {
        /**
         * A temporary low-resolution occupancy field for the fixed surfaces of the boat.
         * Contact shade is baked into vertex tint before creating any of their proxies.
         * It needs neither distance fields nor a screen-space pass on the player's GPU.
         */
        class FContactField
        {
            // Border cells pad both sides of each axis for the five-tap blur.
            static constexpr int32 Width = 398;
            static constexpr int32 Height = 108;
            static constexpr int32 Depth = 56;
            static constexpr int32 Slice = Width*Height;
            static constexpr int32 Count = Slice*Depth;
            static constexpr float Spacing = 14.f;
            TArray<float> Samples;
            TArray<float> Blurred;

            static FVector3f Cell(FVector P)
            {
                return FVector3f(P)/Spacing + FVector3f(Width*.5f, Height*.5f, 5.f);
            }

            static bool Inside(const FVector3f& P)
            {
                return P.X >= 2 && P.X < Width-3 && P.Y >= 2 && P.Y < Height-3
                    && P.Z >= 2 && P.Z < Depth-3;
            }

            void Mark(const FVector3f& P, float Area)
            {
                if (!Inside(P)) return;
                const int32 X = int32(P.X), Y = int32(P.Y), Z = int32(P.Z);
                const float A = P.X-X, B = P.Y-Y, C = P.Z-Z;
                auto Pair = [&](int32 Index, float Weight)
                {
                    Samples[Index] = FMath::Min(1.f, Samples[Index] + Weight*(1.f-A));
                    Samples[Index+1] = FMath::Min(1.f, Samples[Index+1] + Weight*A);
                };
                const int32 I = X+Y*Width+Z*Slice;
                Pair(I,Area*(1.f-B)*(1.f-C));
                Pair(I+Width,Area*B*(1.f-C));
                Pair(I+Slice,Area*(1.f-B)*C);
                Pair(I+Slice+Width,Area*B*C);
            }

            void Triangle(FVector3f A, FVector3f B, FVector3f C, float Area)
            {
                // Split only the longest edge. A handrail is long and thin and
                // should cover considerably fewer samples than a broad wall.
                if (Area < .015f)
                {
                    Mark((A+B+C)/3.f, Area);
                    return;
                }
                const float AB = (A-B).SizeSquared();
                const float AC = (A-C).SizeSquared();
                const float BC = (B-C).SizeSquared();
                if (FMath::Max3(AB,AC,BC) <= 1.7f)
                {
                    Mark((A+B+C)/3.f, Area);
                    return;
                }
                if (BC >= AB && BC >= AC) Swap(A,C);
                else if (AC >= AB) Swap(C,B);
                const FVector3f M = (A+B)*.5f;
                Triangle(A, M, C, Area*.5f);
                Triangle(M, B, C, Area*.5f);
            }

            static void Filter(const float* Input, float* Output, int32 Step)
            {
                for (int32 I = Step*2; I < Count-Step*2; ++I)
                {
                    Output[I] = (Input[I-Step*2]+Input[I+Step*2]
                        +4.f*(Input[I-Step]+Input[I+Step])+6.f*Input[I])*(1.f/16.f);
                }
            }

            float Read(const FVector3f& P) const
            {
                if (!Inside(P)) return 0.f;
                const int32 X = int32(P.X), Y = int32(P.Y), Z = int32(P.Z);
                const float A = P.X-X, B = P.Y-Y, C = P.Z-Z;
                const int32 Index = X+Y*Width+Z*Slice;
                auto Layer = [&](int32 I)
                {
                    return FMath::Lerp(FMath::Lerp(Blurred[I], Blurred[I+1], A),
                          FMath::Lerp(Blurred[I+Width], Blurred[I+Width+1], A), B);
                };
                return FMath::Lerp(Layer(Index), Layer(Index+Slice), C);
            }

        public:
            void Bake(const TArray<FProcMeshSection*>& Surfaces)
            {
                Samples.SetNumZeroed(Count);
                Blurred.SetNumZeroed(Count);
                for (const auto* S : Surfaces)
                {
                    const auto& V = S->ProcVertexBuffer;
                    const auto& T = S->ProcIndexBuffer;
                    for (int32 I = 0; I+2 < T.Num(); I += 3)
                    {
                        const FVector3f A = Cell(V[T[I]].Position);
                        const FVector3f B = Cell(V[T[I+1]].Position);
                        const FVector3f C = Cell(V[T[I+2]].Position);
                        Triangle(A,B,C,((B-A)^(C-A)).Size()*.5f);
                    }
                }
                Filter(Samples.GetData(), Blurred.GetData(), 1);
                Filter(Blurred.GetData(), Samples.GetData(), Width);
                Filter(Samples.GetData(), Blurred.GetData(), Slice);
                for (auto* S : Surfaces)
                {
                    for (auto& V : S->ProcVertexBuffer)
                    {
                        const FVector3f P = Cell(V.Position);
                        const FVector3f N(V.Normal);
                        // Bias the sample out into the visible hemisphere and
                        // subtract the small contribution of the surface itself.
                        const float Influence = Read(P+N*1.75f);
                        const float Factor = 1.f-FMath::Clamp((Influence-.15f)*1.22f,0.f,.58f);
                        if (Factor < .999f)
                        {
                            V.Color = (V.Color.ReinterpretAsLinear()*Factor).ToFColor(false).WithAlpha(V.Color.A);
                        }
                    }
                }
            }
        };
    }

    void FYard::FinishDeck()
    {
        FContactField().Bake(OpaqueSections);
        OpaqueSections.Reset();
        for (auto* Zone : StaticZones) Zone->RegisterComponent();
        StaticZones.Reset();
        bDeckPass = false;
    }
}
