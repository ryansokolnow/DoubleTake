#include "NadineAssetsCommandlet.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "FileHelpers.h"
#include "Play/DTYacht.h"
#include "Factories/SoundFactory.h"
#include "Sound/SoundWave.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionPanner.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, DoubleTakeTools);

namespace DTAuthor
{
    static const FString Folder(TEXT("/Game/Nadine/"));

    bool Save(UObject* Object)
    {
        if (!Object) return false;
        UPackage* Package = Object->GetOutermost();
        FAssetRegistryModule::AssetCreated(Object);
        Object->MarkPackageDirty();
        FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        Args.SaveFlags = SAVE_NoError;
        const bool bOK = UPackage::SavePackage(Package, Object, *File, Args);
        UE_LOG(LogTemp, Display, TEXT("DTAsset %s %s"), bOK ? TEXT("saved") : TEXT("FAILED"), *File);
        return bOK;
    }

    UTexture* Texture(FString File)
    {
        const FString Name = FPaths::GetBaseFilename(File);
        const bool bNormal = Name.EndsWith(TEXT("_N"));
        FImage Image;
        if (!FImageUtils::LoadImage(*File, Image)) return nullptr;
        UPackage* Package = CreatePackage(*(Folder + TEXT("Scenery/") + Name));
        Package->FullyLoad();
        UTexture* Texture = FImageUtils::CreateTexture(ETextureClass::TwoD, Image, Package, Name, RF_Public | RF_Standalone, false);
        if (!Texture) return nullptr;
        Texture->SRGB = !bNormal;
        Texture->CompressionSettings = bNormal ? TC_Normalmap : TC_Default;
        Texture->LODGroup = bNormal ? TEXTUREGROUP_WorldNormalMap : TEXTUREGROUP_World;
        Texture->PostEditChange();
        return Save(Texture) ? Texture : nullptr;
    }

    template<typename T>
    T* Node(UMaterial* M, int32 X, int32 Y)
    {
        return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(M, T::StaticClass(), X, Y));
    }

    bool Parent(const FString& Name, UTexture* Map = nullptr)
    {
        UPackage* Package = CreatePackage(*(Folder + Name));
        Package->FullyLoad();
        UMaterial* M = NewObject<UMaterial>(Package, FName(*Name), RF_Public | RF_Standalone | RF_Transactional);
        const bool bGlass = Name == TEXT("M_Glass");
        const bool bMirror = Name == TEXT("M_Mirror");
        const bool bUnlit = Name == TEXT("M_Unlit") || bMirror;
        const bool bNormal = Name == TEXT("M_Ocean");
        M->BlendMode = bGlass ? BLEND_Translucent : BLEND_Opaque;
        M->SetShadingModel(bUnlit ? MSM_Unlit : MSM_DefaultLit);
        M->TwoSided = Name != TEXT("M_Surface");
        M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
        if (bGlass) M->TranslucencyLightingMode = TLM_Surface;
        auto Scalar = [M](FName Parameter, float Default, int Y)
        {
            auto* S = Node<UMaterialExpressionScalarParameter>(M, -450, Y);
            S->ParameterName = Parameter;
            S->DefaultValue = Default;
            return S;
        };
        auto Multiply = [M](UMaterialExpression* A, UMaterialExpression* B, int X, int Y)
        {
            auto* Product = Node<UMaterialExpressionMultiply>(M, X, Y);
            Product->A.Connect(0, A);
            Product->B.Connect(0, B);
            return Product;
        };
        auto* Color = Node<UMaterialExpressionVectorParameter>(M, -1300, -120);
        Color->ParameterName = TEXT("Color");
        Color->DefaultValue = FLinearColor::White;
        UMaterialExpression* Base = Color;
        if (Name != TEXT("M_Surface") && !bMirror)
        {
            Base = Multiply(Base, Node<UMaterialExpressionVertexColor>(M, -1300, 100), -1030, -40);
        }
        auto* Input = M->GetEditorOnlyData();
        if (Map)
        {
            auto* Sample = Node<UMaterialExpressionTextureSampleParameter2D>(M, -1040, 340);
            Sample->Texture = Map;
            Sample->ParameterName = bNormal ? TEXT("Normal") : TEXT("Albedo");
            Sample->SamplerType = bNormal ? SAMPLERTYPE_Normal : (bMirror ? SAMPLERTYPE_LinearColor : SAMPLERTYPE_Color);
            if (bNormal)
            {
                auto* Flow = Node<UMaterialExpressionPanner>(M, -1340, 390);
                Flow->SpeedX = 0.026f;
                Flow->SpeedY = -0.017f;
                Flow->bFractionalPart = true;
                Sample->Coordinates.Connect(0, Flow);
                Input->Normal.Connect(0, Sample);
            }
            else Base = Multiply(Base, Sample, -700, -30);
        }
        if (!bUnlit)
        {
            Input->BaseColor.Connect(0, Base);
            Input->Metallic.Connect(0, Scalar(TEXT("Metallic"), 0, 160));
            Input->Roughness.Connect(0, Scalar(TEXT("Roughness"), .55f, 300));
        }
        Input->EmissiveColor.Connect(0, Multiply(Base, Scalar(TEXT("Glow"), bUnlit ? 1.f : 0.f, 475), -180, 425));
        if (bGlass) Input->Opacity.Connect(0, Scalar(TEXT("Opacity"), .42f, 635));
        M->PostEditChange();
        return Save(M);
    }

    bool Level()
    {
        UWorld* World = UEditorLoadingAndSavingUtils::NewBlankMap(false);
        if (!World) return false;
        World->GetWorldSettings()->bForceNoPrecomputedLighting = true;
        World->GetWorldSettings()->KillZ = -3500.f;
        FActorSpawnParameters Parameters;
        Parameters.Name = TEXT("NadineDeck");
        auto* Stage = World->SpawnActor<ADTYacht>(ADTYacht::StaticClass(), FTransform::Identity, Parameters);
        if (!Stage) return false;
        Stage->SetActorLabel(TEXT("Nadine"));
        World->EditorViews[0].CamPosition = FVector(-2360,-423,169);
        World->EditorViews[0].CamRotation = FRotator(0,15,0);
        for (int32 Slot = 0; Slot < 4; ++Slot)
        {
            const FVector Position(Slot < 2 ? -2420 : 920, (Slot % 2 ? 1 : -1) * (Slot < 2 ? 265 : 79), 96.0);
            APlayerStart* Start = World->SpawnActor<APlayerStart>(Position, FRotator(0,Slot < 2 ? 0 : 180,0));
            if (!Start) return false;
            Start->PlayerStartTag = FName(*FString::Printf(TEXT("Seat%d"), Slot));
            Start->SetActorLabel(FString::Printf(TEXT("%s %d"), Slot < 2 ? TEXT("Stern") : TEXT("Security"), 1 + Slot % 2));
        }
        return UEditorLoadingAndSavingUtils::SaveMap(World, Folder + TEXT("TheImposters"));
    }
}

UNadineAssetsCommandlet::UNadineAssetsCommandlet()
{
    IsClient = IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

int32 UNadineAssetsCommandlet::Main(const FString& Params)
{
    using namespace DTAuthor;
    bool bOK = true;
    if (Params.Contains(TEXT("-Level"))) bOK &= Level();
    if (Params.Contains(TEXT("-Audio")))
    {
        const FString Directory = FPaths::ProjectDir() / TEXT("Tools/Sound/Generated");
        TArray<FString> Files;
        IFileManager::Get().FindFiles(Files, *(Directory / TEXT("*.wav")), true, false);
        for (const FString& File : Files)
        {
            const FString Name = FPaths::GetBaseFilename(File);
            UPackage* Package = CreatePackage(*(Folder + TEXT("Audio/") + Name));
            Package->FullyLoad();
            auto* Factory = NewObject<USoundFactory>();
            Factory->SuppressImportDialogs();
            Factory->bAutoCreateCue = false;
            bool bCanceled = false;
            auto* Wave = Cast<USoundWave>(Factory->ImportObject(USoundWave::StaticClass(), Package, FName(*Name), RF_Public|RF_Standalone, Directory / File, TEXT(""), bCanceled));
            if (!Wave || bCanceled) { bOK = false; continue; }
            Wave->bLooping = Name.StartsWith(TEXT("Loop_"));
            Wave->PostEditChange();
            bOK &= Save(Wave);
        }
        bOK &= !Files.IsEmpty();
    }
    if (Params.Contains(TEXT("-Parents")))
    {
        for (const TCHAR* Name : { TEXT("M_Surface"), TEXT("M_Vertex"), TEXT("M_Unlit"), TEXT("M_Glass") })
            bOK &= Parent(Name);
    }
    if (Params.Contains(TEXT("-Textures")))
    {
        const FString Dir = FPaths::ProjectDir() / TEXT("Tools/Scenery/Textures");
        TArray<FString> Files;
        IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*.png")), true, false);
        for (const FString& File : Files)
        {
            UTexture* Map = Texture(Dir / File);
            bOK &= Map != nullptr;
            if (Map && File == TEXT("T_Teak.png")) bOK &= Parent(TEXT("M_Teak"), Map);
            if (Map && File == TEXT("T_Ocean_N.png")) bOK &= Parent(TEXT("M_Ocean"), Map);
        }
        bOK &= !Files.IsEmpty();
        FImage Neutral(4, 4, ERawImageFormat::BGRA8, EGammaSpace::Linear);
        for (FColor& Pixel : Neutral.AsBGRA8()) Pixel = FColor(72, 84, 93);
        UPackage* Package = CreatePackage(TEXT("/Game/Nadine/Scenery/T_Mirror"));
        Package->FullyLoad();
        UTexture* Mirror = FImageUtils::CreateTexture(ETextureClass::TwoD, Neutral, Package, TEXT("T_Mirror"), RF_Public | RF_Standalone, false);
        if (!Mirror) return 1;
        Mirror->SRGB = false;
        Mirror->PostEditChange();
        bOK &= Save(Mirror);
        bOK &= Parent(TEXT("M_Mirror"), Mirror);
    }
    UE_LOG(LogTemp, Display, TEXT("DT asset authoring %s"), bOK ? TEXT("OK") : TEXT("FAILED"));
    return bOK ? 0 : 1;
}
