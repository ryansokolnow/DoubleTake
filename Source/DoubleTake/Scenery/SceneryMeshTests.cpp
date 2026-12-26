#if WITH_DEV_AUTOMATION_TESTS

#include "Scenery/Nadine.h"
#include "Scenery/NadineCues.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "ProceduralMeshComponent.h"

// Inspect generated CPU buffers as well as assets. This also runs on a headless
// development client and cannot replace looking at the Metal-rendered frames.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTSceneryMeshTest, "DoubleTake.Scenery.Meshes",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FDTSceneryMeshTest::RunTest(const FString& Parameters)
{
    UWorld::InitializationValues Init;
    Init.CreateNavigation(false).CreateAISystem(false).CreatePhysicsScene(true)
        .AllowAudioPlayback(false).RequiresHitProxies(false).EnableTraceCollision(true)
        .ShouldSimulatePhysics(false).SetTransactional(false).CreateFXSystem(false);
    for (int32 Tier : {0,3})
    {
        UWorld* W = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true,
                                        ERHIFeatureLevel::Num, &Init);
        if (!TestNotNull(TEXT("Scenery mesh world"), W)) return false;
        ON_SCOPE_EXIT { W->DestroyWorld(false); };
        AActor* Host = W->SpawnActor<AActor>();
        if (!TestNotNull(TEXT("Scenery mesh host"), Host)) return false;
        auto* Anchor = NewObject<USceneComponent>(Host);
        Anchor->SetMobility(EComponentMobility::Static);
        Host->SetRootComponent(Anchor);
        Anchor->RegisterComponent();
        if (Host->GetNetMode() == NM_DedicatedServer)
        {
            AddInfo(TEXT("Dedicated server deliberately omits the visual deck."));
            return true;
        }
        Nadine::Build(Host, Tier);
        UNadineCues* Cues = Host->FindComponentByClass<UNadineCues>();
        if (!Cues || !Cues->Sun || !Cues->Bulbs || !Cues->MusicPanel || !Cues->Swell
            || !Cues->SwellPositions.Num() || !Cues->Lamps.Num()
            || Cues->Lamps.Num() != Cues->MinimumQuality.Num()
            || Cues->SwellPositions.Num() != Cues->SwellNormal.Num()
            || Cues->Moorings.Num() != 4 || Cues->Boats.Num() != Cues->Moorings.Num())
        {
            AddError(TEXT("Incomplete lighting, music, ocean or boat bindings"));
            return false;
        }

        int32 Sections = 0;
        int32 Triangles = 0;
        int32 Vertices = 0;
        TSet<FName> Maps;
        TSet<UMaterialInstanceDynamic*> Materials;
        TInlineComponentArray<UProceduralMeshComponent*> Zones(Host);
        for (auto* Zone : Zones)
        {
            if (Zone->GetCollisionEnabled() != ECollisionEnabled::NoCollision || !Zone->GetNumSections())
            {
                AddError(FString::Printf(TEXT("Empty or collidable visual zone %s"),*Zone->GetName()));
                return false;
            }
            for (int32 I = 0; I < Zone->GetNumSections(); ++I)
            {
                const auto* S = Zone->GetProcMeshSection(I);
                auto* M = Cast<UMaterialInstanceDynamic>(Zone->GetMaterial(I));
                if (!M || !S || !S->SectionLocalBox.IsValid || S->bEnableCollision
                    || !S->ProcIndexBuffer.Num() || S->ProcIndexBuffer.Num()%3 != 0)
                {
                    AddError(FString::Printf(TEXT("Invalid section or material %s / %d"),*Zone->GetName(),I));
                    return false;
                }
                if (!Materials.Contains(M))
                {
                    Materials.Add(M);
                    for (FName Parameter : {FName(TEXT("Normal")),FName(TEXT("Albedo"))})
                    {
                        if (UTexture* Texture = M->K2_GetTextureParameterValue(Parameter))
                        {
                            Maps.Add(Texture->GetFName());
                        }
                    }
                }
                for (uint32 Index : S->ProcIndexBuffer)
                {
                    if (Index >= static_cast<uint32>(S->ProcVertexBuffer.Num()))
                    {
                        AddError(FString::Printf(TEXT("Invalid index %u in %s / %d"),Index,*Zone->GetName(),I));
                        return false;
                    }
                }
                for (const auto& V : S->ProcVertexBuffer)
                {
                    if (V.Position.ContainsNaN() || V.UV0.ContainsNaN() || !V.Normal.IsNormalized()
                        || !V.Tangent.TangentX.IsNormalized()
                        || FMath::Abs(V.Normal | V.Tangent.TangentX) > .0005)
                    {
                        AddError(FString::Printf(TEXT("Invalid vertex in %s / %d at %s"),
                                                 *Zone->GetName(),I,*V.Position.ToString()));
                        return false;
                    }
                }
                ++Sections;
                Vertices += S->ProcVertexBuffer.Num();
                Triangles += S->ProcIndexBuffer.Num()/3;
            }
        }
        for (const TCHAR* Name : {TEXT("T_Teak"), TEXT("T_Canvas"), TEXT("T_Marble"), TEXT("T_Ocean_N")})
        {
            TestTrue(FString::Printf(TEXT("Present in the generated material instances: %s"),Name),
                     Maps.Contains(FName(Name)));
        }

        const int32 Center = Cues->SwellPositions.Num()/2;
        const FVector Origin = Cues->SwellPositions[Center];
        Nadine::Update(Host,1.5f,false,0,Tier);
        TestTrue(TEXT("Animated sea displaced at center"), (Cues->SwellPositions[Center]-Origin).Size()>.05);
        TestTrue(TEXT("Anchored sloop responds to swell"), !Cues->Boats[0]->GetRelativeLocation().Equals(Cues->Moorings[0]));
        TestTrue(TEXT("Decorative bulbs dim with switch"), Cues->Bulbs->K2_GetScalarParameterValue(TEXT("Glow")) < .1f);
        for (const auto& Lamp : Cues->Lamps)
        {
            TestFalse(TEXT("Fixtures switch off during blackout"), Lamp->IsVisible());
        }
        Nadine::Update(Host,1.8f,true,1,Tier);
        TestTrue(TEXT("Decorative bulbs relight"), Cues->Bulbs->K2_GetScalarParameterValue(TEXT("Glow")) > 1.f);
        TestTrue(TEXT("Music display responds to track"), Cues->MusicPanel->K2_GetScalarParameterValue(TEXT("Glow")) > .1f);
        int32 Lit = 0;
        for (int32 I = 0; I < Cues->Lamps.Num(); ++I)
        {
            TestEqual(TEXT("Lamp tier follows selected quality"), Cues->Lamps[I]->IsVisible(),
                      Tier >= Cues->MinimumQuality[I]);
            Lit += Cues->Lamps[I]->IsVisible() ? 1 : 0;
        }
        AddInfo(FString::Printf(TEXT("Tier %d: %d zones, %d sections, %d vertices, %d triangles, "
                                     "%d materials, %d maps, %d lamps"),
                                Tier,Zones.Num(),Sections,Vertices,Triangles,Materials.Num(),Maps.Num(),Lit));
    }
    return true;
}
#endif
