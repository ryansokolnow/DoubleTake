#include "Scenery/Yard.h"
#include "Scenery/NadineCues.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace Nadine::Art
{
    namespace
    {
        FVector2D Density(ECoat Coat)
        {
            if (Coat == ECoat::Wood) return {326., 83.};
            if (Coat == ECoat::Stone) return {171., 171.};
            if (Coat == ECoat::Fabric) return {29., 29.};
            return {100., 100.};
        }
    }

    UMaterialInstanceDynamic* FYard::Material(ECoat Surface)
    {
        UMaterialInstanceDynamic*& Cached = Materials[static_cast<int32>(Surface)];
        if (Cached) return Cached;

        const TCHAR* ParentPath = TEXT("/Game/Nadine/M_Vertex.M_Vertex");
        const TCHAR* TexturePath = nullptr;
        float Roughness = .31f;
        float Metal = 0.f;
        float LightPower = 0.f;
        if (Surface == ECoat::Wood || Surface == ECoat::Fabric || Surface == ECoat::Stone)
        {
            ParentPath = TEXT("/Game/Nadine/M_Teak.M_Teak");
            TexturePath = TEXT("/Game/Nadine/Scenery/T_Teak.T_Teak");
            Roughness = .39f;
            if (Surface == ECoat::Fabric)
            {
                TexturePath = TEXT("/Game/Nadine/Scenery/T_Canvas.T_Canvas");
                Roughness = .81f;
            }
            if (Surface == ECoat::Stone)
            {
                TexturePath = TEXT("/Game/Nadine/Scenery/T_Marble.T_Marble");
                Roughness = .2f;
            }
        }
        if (Surface == ECoat::Glass)
        {
            ParentPath = TEXT("/Game/Nadine/M_Glass.M_Glass");
            Roughness = .12f;
            Metal = .13f;
        }
        if (Surface == ECoat::Water)
        {
            ParentPath = TEXT("/Game/Nadine/M_Ocean.M_Ocean");
            TexturePath = TEXT("/Game/Nadine/Scenery/T_Ocean_N.T_Ocean_N");
            Roughness = .18f;
            Metal = .09f;
        }
        if (Surface == ECoat::Brushed) { Metal = .86f; Roughness = .185f; }
        if (Surface == ECoat::Velvet) Roughness = .78f;
        if (Surface == ECoat::Light || Surface == ECoat::Bulb || Surface == ECoat::Music
            || Surface == ECoat::Sky || Surface == ECoat::Sun)
        {
            ParentPath = TEXT("/Game/Nadine/M_Unlit.M_Unlit");
            LightPower = 3.6f;
            if (Surface == ECoat::Bulb) LightPower = 6.f;
            if (Surface == ECoat::Sky) LightPower = 3.25f;
            if (Surface == ECoat::Sun) LightPower = 24.f;
        }

        UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, ParentPath);
        if (!Parent)
        {
            UE_LOG(LogTemp, Error, TEXT("Nadine material missing: %s"), ParentPath);
            return nullptr;
        }
        Cached = UMaterialInstanceDynamic::Create(Parent, Host);
        Cached->SetScalarParameterValue(TEXT("Metallic"), Metal);
        Cached->SetScalarParameterValue(TEXT("Roughness"), Roughness);
        Cached->SetScalarParameterValue(TEXT("Glow"), LightPower);
        if (Surface == ECoat::Glass) Cached->SetScalarParameterValue(TEXT("Opacity"), .35f);
        if (TexturePath)
        {
            if (UTexture2D* Source = LoadObject<UTexture2D>(nullptr, TexturePath))
            {
                Cached->SetTextureParameterValue(Surface == ECoat::Water ? TEXT("Normal") : TEXT("Albedo"), Source);
            }
        }
        if (Surface == ECoat::Bulb) Cues->Bulbs = Cached;
        if (Surface == ECoat::Music) Cues->MusicPanel = Cached;
        return Cached;
    }

    uint32 FYard::Vert(FProcMeshSection& Section, FVector P, FVector N, FVector2D UV, FColor Tint, FVector Tangent)
    {
        const int32 I = Section.ProcVertexBuffer.AddDefaulted();
        FProcMeshVertex& V = Section.ProcVertexBuffer[I];
        V.Position = Frame.TransformPosition(P);
        V.Normal = Frame.TransformVectorNoScale(N);
        Tangent -= (Tangent | N) * N;
        if (!Tangent.Normalize()) Tangent = (FVector::RightVector ^ N).GetSafeNormal();
        V.Tangent = FProcMeshTangent(Frame.TransformVectorNoScale(Tangent), false);
        V.UV0 = UV;
        V.Color = Tint;
        Section.SectionLocalBox += V.Position;
        return static_cast<uint32>(I);
    }

    void FYard::Tri(FProcMeshSection& Section, uint32 A, uint32 B, uint32 C)
    {
        Section.ProcIndexBuffer.Add(A);
        Section.ProcIndexBuffer.Add(C);
        Section.ProcIndexBuffer.Add(B);
    }

    void FYard::Panel(FVector A, FVector B, FVector C, FVector D, FMix Paint, FVector2D UVStart)
    {
        // A cut plank at the stem or a triangular sail can collapse one of the
        // quad edges. Derive the normal from the surviving area in that case.
        const FVector N0 = (B-A)^(C-A);
        const FVector N1 = (C-A)^(D-A);
        const FVector N = (N0+N1).GetSafeNormal();
        if (N.IsNearlyZero()) return;
        const FVector U = (B-A).IsNearlyZero() ? C-D : B-A;
        const FVector V = (D-A).IsNearlyZero() ? C-B : D-A;
        const FVector2D Scale = Density(Paint.Coat);
        FProcMeshSection& S = Part(Paint.Coat);
        const double Length = U.Size(), Width = V.Size();
        const FVector2D X(Length/Scale.X, 0);
        const FVector2D Y(0, Width/Scale.Y);

        // Soft contact shading on long strips needs samples between the endpoints.
        // Preserve continuous wood grain and treat only rectangular deck surfaces.
        if (bDeckPass && Paint.Coat < ECoat::Glass && FMath::Min(Length,Width) > 5.
            && FMath::Max(Length,Width) > 52. && (B+D-A-C).IsNearlyZero(.001))
        {
            const double Spacing = Quality < 2 ? 28. : 20.;
            const int32 Along = FMath::Clamp(FMath::RoundToInt(Length/Spacing),1,64);
            const int32 Across = FMath::Clamp(FMath::RoundToInt(Width/Spacing),1,64);
            for (int32 J = 0; J <= Across; ++J)
            {
                const double YRatio = double(J)/Across;
                for (int32 K = 0; K <= Along; ++K)
                {
                    const double XRatio = double(K)/Along;
                    const uint32 Index = Vert(S,A+U*XRatio+V*YRatio,N,UVStart+X*XRatio+Y*YRatio,Paint.Linear,U);
                    if (K && J)
                    {
                        Tri(S,Index-Along-2,Index-Along-1,Index);
                        Tri(S,Index-Along-2,Index,Index-1);
                    }
                }
            }
            return;
        }
        const uint32 I = Vert(S, A, N, UVStart, Paint.Linear, U);
        Vert(S, B, N, UVStart+X, Paint.Linear, U);
        Vert(S, C, N, UVStart+X+Y, Paint.Linear, U);
        Vert(S, D, N, UVStart+Y, Paint.Linear, U);
        if (!N0.IsNearlyZero()) Tri(S, I, I+1, I+2);
        if (!N1.IsNearlyZero()) Tri(S, I, I+2, I+3);
    }

    void FYard::Face(FVector Center, FVector U, FVector V, FMix Paint)
    {
        Panel(Center-U-V, Center+U-V, Center+U+V, Center-U+V, Paint);
    }

    void FYard::Block(FVector P, FVector Size, FMix Paint)
    {
        const FVector X(Size.X*0.5,0,0), Y(0,Size.Y*0.5,0), Z(0,0,Size.Z*0.5);
        Face(P+X, Y, Z, Paint);
        Face(P-X, -Y, Z, Paint);
        Face(P+Y, -X, Z, Paint);
        Face(P-Y, X, Z, Paint);
        Face(P+Z, X, Y, Paint);
        Face(P-Z, X, -Y, Paint);
    }

    void FYard::Soft(FVector P, FVector Size, FMix Paint, double Radius, double Edge)
    {
        const FVector Half = Size*0.5;
        Radius = FMath::Min(Radius, FMath::Min(Half.X, Half.Y)*.998);
        Edge = FMath::Min3(Edge, Radius*.92, Half.Z*.96);
        const int32 Quarter = Radius >= 6 ? 4 : 2;
        const int32 Count = (Quarter+1)*4;
        FProcMeshSection& S = Part(Paint.Coat);
        const FVector2D Scale = Density(Paint.Coat);
        // Rounded extrusion with rolled edges. The sides and top have separate UV islands.
        uint32 First = S.ProcVertexBuffer.Num();
        for (int32 Row = 0; Row < 4; ++Row)
        {
            const bool bFlat = Row == 0 || Row == 3;
            const double Sign = Row < 2 ? -1. : 1.;
            double Distance = 0.;
            FVector Last = P;
            for (int32 J = 0; J <= Count; ++J)
            {
                const int32 K = J % Count;
                const int32 Q = K / (Quarter+1);
                const double A = (Q + double(K%(Quarter+1))/Quarter) * HALF_PI;
                const FVector N(FMath::Cos(A), FMath::Sin(A), 0);
                const FVector Pivot((Q == 0 || Q == 3 ? 1. : -1.) * (Half.X-Radius),
                                    (Q < 2 ? 1. : -1.) * (Half.Y-Radius),
                                    Sign * (Half.Z - (bFlat ? 0. : Edge)));
                const FVector Local = Pivot + N*(Radius-(bFlat ? Edge : 0.));
                if (J > 0) Distance += FVector::Distance(Local, Last);
                Last = Local;
                const FVector2D UV = bFlat ? FVector2D(Local.X/Scale.X, Local.Y/Scale.Y)
                                           : FVector2D(Distance/Scale.X, Local.Z/Scale.Y);
                Vert(S, P+Local, bFlat ? FVector(0,0,Sign) : N, UV, Paint.Linear);
                if (J && Row)
                {
                    const uint32 C = S.ProcVertexBuffer.Num()-1;
                    const uint32 B = C-Count-1;
                    Tri(S, B-1, B, C);
                    Tri(S, B-1, C, C-1);
                }
            }
        }
        const uint32 End = First + 3*(Count+1);
        const bool bGrid = bDeckPass && Paint.Coat < ECoat::Glass
                           && FMath::Max(Size.X,Size.Y) > 98. && FMath::Min(Size.X,Size.Y) > 23.;
        for (int32 K = 1; K+1 < Count; ++K)
        {
            Tri(S, First, First+K+1, First+K);
            if (!bGrid) Tri(S, End, End+K, End+K+1);
        }
        if (!bGrid) return;

        // Give tables and upholstery a continuous central surface between the four
        // curved corners. A triangle fan alone cannot hold a shadow under a glass.
        const double RX = Half.X-Radius, RY = Half.Y-Radius;
        const double W = Half.X-Edge, H = Half.Y-Edge;
        const FVector Surface = P+FVector(0,0,Half.Z);
        auto Top = [&](double L, double R, double D, double U)
        {
            Panel(Surface+FVector(L,D,0), Surface+FVector(R,D,0), Surface+FVector(R,U,0),
                  Surface+FVector(L,U,0),Paint,{L/Scale.X,D/Scale.Y});
        };
        Top(-RX,RX,-H,H);
        Top(-W,-RX,-RY,RY);
        Top(RX,W,-RY,RY);
        for (int32 Q = 0; Q < 4; ++Q)
        {
            const double X = (Q == 0 || Q == 3 ? 1. : -1.)*RX;
            const double Y = (Q < 2 ? 1. : -1.)*RY;
            const uint32 Center = Vert(S,Surface+FVector(X,Y,0),FVector::UpVector,{X/Scale.X,Y/Scale.Y},Paint.Linear);
            const uint32 Start = End+(Quarter+1)*Q;
            for (int32 K = 0; K < Quarter; ++K) Tri(S,Center,Start+K,Start+K+1);
        }
    }

    void FYard::Tube(FVector A, FVector B, double Radius, FMix Paint, int32 N, bool bClose)
    {
        const FVector Axis = (B-A).GetSafeNormal();
        if (Axis.IsNearlyZero()) return;
        const FVector U = ((FMath::Abs(Axis.Z) < .9 ? FVector::UpVector : FVector::ForwardVector)^Axis).GetSafeNormal();
        const FVector V = Axis^U;
        FProcMeshSection& S = Part(Paint.Coat);
        const FVector2D Scale = Density(Paint.Coat);
        const double Length = (B-A).Size()/Scale.X;
        const uint32 Start = S.ProcVertexBuffer.Num();
        for (int32 I = 0; I < N; ++I)
        {
            const double T = (2.*PI*I)/N;
            const FVector Normal = U*FMath::Cos(T) + V*FMath::Sin(T);
            const FVector R = Normal*Radius;
            Vert(S, A+R, Normal, {0,Radius*T/Scale.Y}, Paint.Linear, Axis);
            Vert(S, B+R, Normal, {Length,Radius*T/Scale.Y}, Paint.Linear, Axis);
        }
        for (int32 I = 0; I < N; ++I)
        {
            const uint32 J = Start+2*I;
            const uint32 K = Start+2*((I+1)%N);
            Tri(S, J, K, K+1);
            Tri(S, J, K+1, J+1);
        }
        if (!bClose) return;
        // Split normals at the rim so flat lids and end caps catch a single highlight.
        for (int32 End = 0; End < 2; ++End)
        {
            const uint32 First = S.ProcVertexBuffer.Num();
            for (int32 I = 0; I < N; ++I)
            {
                const double T = 2.*PI*I/N;
                const double X = Radius*FMath::Cos(T);
                const double Y = Radius*FMath::Sin(T);
                Vert(S,(End ? B : A) + U*X+V*Y, End ? Axis : -Axis, {X/Scale.X,Y/Scale.Y},Paint.Linear,U);
                if (I >= 2)
                {
                    if (End) Tri(S,First,First+I-1,First+I);
                    else Tri(S,First,First+I,First+I-1);
                }
            }
        }
    }

    void FYard::Lathe(FVector P, std::initializer_list<FVector2D> Profile, FMix Paint, int32 N)
    {
        FProcMeshSection& S = Part(Paint.Coat);
        const FVector2D* Points = Profile.begin();
        const int32 Count = static_cast<int32>(Profile.size());
        const FVector2D Scale = Density(Paint.Coat);
        const uint32 Start = S.ProcVertexBuffer.Num();
        for (int32 K = 0; K < Count; ++K)
        {
            const FVector2D D = (Points[FMath::Min(K+1,Count-1)] - Points[FMath::Max(0,K-1)]).GetSafeNormal();
            for (int32 I = 0; I < N; ++I)
            {
                const double T = 2.*PI*I/N;
                const FVector U(FMath::Cos(T), FMath::Sin(T), 0);
                const FVector Normal = U*D.Y - FVector(0,0,D.X);
                Vert(S, P + U*Points[K].X + FVector(0,0,Points[K].Y), Normal,
                     {T*Points[K].X/Scale.X,Points[K].Y/Scale.Y}, Paint.Linear);
                if (K)
                {
                    const uint32 A = Start+(K-1)*N+I;
                    const uint32 B = Start+(K-1)*N+((I+1)%N);
                    if (Points[K-1].X > 0.) Tri(S,A,B,B+N);
                    if (Points[K].X > 0.) Tri(S,A,B+N,A+N);
                }
            }
        }
    }

    void FYard::Ovoid(FVector P, FVector Radius, FMix Paint, int32 N)
    {
        FProcMeshSection& S = Part(Paint.Coat);
        const uint32 Start = S.ProcVertexBuffer.Num();
        const int32 Rows = FMath::Max(4,N/2);
        for (int32 J = 0; J <= Rows; ++J)
        {
            const double Elevation = PI*(double(J)/Rows-.5);
            for (int32 I = 0; I < N; ++I)
            {
                const double T = 2.*PI*I/N;
                const FVector U(FMath::Cos(T)*FMath::Cos(Elevation), FMath::Sin(T)*FMath::Cos(Elevation), FMath::Sin(Elevation));
                Vert(S, P+U*Radius, (U/Radius).GetSafeNormal(), {double(I)/N,double(J)/Rows}, Paint.Linear);
                if (J)
                {
                    const uint32 A = Start+(J-1)*N+I;
                    const uint32 B = Start+(J-1)*N+((I+1)%N);
                    if (J > 1) Tri(S,A,B,B+N);
                    if (J < Rows) Tri(S,A,B+N,A+N);
                }
            }
        }
    }

    void FYard::Ring(FVector P, double Outer, double Inner, FMix Paint, int32 N)
    {
        FProcMeshSection& S = Part(Paint.Coat);
        const uint32 Start = S.ProcVertexBuffer.Num();
        for (int32 I = 0; I < N; ++I)
        {
            const double T = 2.*PI*I/N;
            const FVector U(FMath::Cos(T), FMath::Sin(T), 0);
            Vert(S, P+U*Inner, FVector::UpVector, {0,T}, Paint.Linear);
            Vert(S, P+U*Outer, FVector::UpVector, {1,T}, Paint.Linear);
            const uint32 A = Start+2*I;
            const uint32 B = Start+2*((I+1)%N);
            Tri(S,A,A+1,B+1);
            if (Inner > 0.) Tri(S,A,B+1,B);
        }
    }

    void FYard::Plaque(FVector P, double YawAngle, double Height, double Width, const TCHAR* Text, FColor Tint)
    {
        UTextRenderComponent* Sign = NewObject<UTextRenderComponent>(Host);
        Sign->SetupAttachment(Host->GetRootComponent());
        Sign->SetMobility(Host->GetRootComponent()->GetMobility());
        Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Sign->SetCanEverAffectNavigation(false);
        Sign->SetCastShadow(false);
        Sign->SetRelativeLocationAndRotation(Frame.TransformPosition(P), Frame.TransformRotation(FRotator(0,YawAngle,0).Quaternion()));
        Sign->SetHorizontalAlignment(EHTA_Center);
        Sign->SetVerticalAlignment(EVRTA_TextCenter);
        Sign->SetTextRenderColor(Tint);
        Sign->SetWorldSize(Height);
        Sign->SetText(FText::FromString(Text));
        Sign->RegisterComponent();
        const double Actual = Sign->GetTextLocalSize().Y;
        if (Actual > Width) Sign->SetXScale(Width/Actual);
    }

    void FYard::Nameplate(FVector P, double YawAngle, double Width, double Height, const TCHAR* Text)
    {
        Yaw(P, YawAngle, [&]
        {
            Block({0,0,0}, {3.,Width,Height}, Ink::Bronze);
            Block({1.7,0,0}, {1.2,Width-1.9,Height-1.9}, Ink::Midnight);
            Plaque({2.6,0,0}, 0, Height*.82, Width*.86, Text);
            for (double Y : {-0.45, 0.45})
            {
                Ovoid({2.4, Y*Width, 0}, {.55, .74, .74}, Ink::Gilt, 6);
            }
        });
    }

    UProceduralMeshComponent* FYard::Flush(const TCHAR* Zone, bool bCast, bool bMoves)
    {
        UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(Host, FName(Zone));
        Mesh->SetupAttachment(Host->GetRootComponent());
        Mesh->SetMobility(bMoves ? EComponentMobility::Movable : Host->GetRootComponent()->GetMobility());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(bCast);
        Mesh->bUseComplexAsSimpleCollision = false;
        int32 Count = 0;
        int32 Opaque = 0;
        int32 ZoneTriangles = 0;
        for (int32 I = 0; I < Types; ++I)
        {
            auto& S = Sections[I];
            if (S.ProcIndexBuffer.Num() > 0)
            {
                if (I < static_cast<int32>(ECoat::Glass)) ++Opaque;
                Mesh->SetMaterial(Count, Material(static_cast<ECoat>(I)));
                Mesh->SetProcMeshSection(Count++, S);
                ZoneTriangles += S.ProcIndexBuffer.Num()/3;
            }
            S.Reset();
        }
        if (bDeckPass && !bMoves)
        {
            // Static sections remain CPU-only until all contacting surfaces exist.
            StaticZones.Add(Mesh);
            for (int32 I=0; I<Opaque; ++I) OpaqueSections.Add(Mesh->GetProcMeshSection(I));
        }
        else Mesh->RegisterComponent();
        TriangleCount += ZoneTriangles;
        MaxZoneTriangles = FMath::Max(MaxZoneTriangles, ZoneTriangles);
        BatchCount += Count;
        return Mesh;
    }
}
