#include "Props/DTStation.h"
#include "ProceduralMeshComponent.h"
#include "Props/DTProps.h"
#include "Scenery/DeckPlan.h"
#include "DoubleTakeCharacter.h"
#include "Network/DTGameInstance.h"
#include "ProceduralMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Components/BoxComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"

ADTStation::ADTStation()
{
    bReplicates = true;
    bAlwaysRelevant = true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(8.f);
    SetMinNetUpdateFrequency(2.f);
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
    SetRootComponent(Bounds);
    Bounds->InitBoxExtent(FVector(1));
    Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Bounds->SetGenerateOverlapEvents(false);
    Bounds->SetCanEverAffectNavigation(false);
    Bounds->CanCharacterStepUpOn = ECB_No;
    Front = CreateDefaultSubobject<USceneComponent>(TEXT("Front"));
    Front->SetupAttachment(Bounds);
    Tags.Add(TEXT("DTFixture"));
}

void ADTStation::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADTStation,State);
}

void ADTStation::Initialize(int32 Index, const FDTBelonging& Stored)
{
    if (!HasAuthority()) return;
    State.Index = Index;
    State.Stock = Stored.Kind;
    Contents = Stored;
    Changed();
}

void ADTStation::BeginPlay()
{
    Super::BeginPlay();
    Sync();
}

void ADTStation::Changed()
{
    ++State.Revision;
    Sync();
    ForceNetUpdate();
}

bool ADTStation::IsContainer() const
{
    return Source.Kind == EDTStation::Cabinet || Source.Kind == EDTStation::Drawer || Source.Kind == EDTStation::Fridge;
}

bool ADTStation::IsExclusive() const
{
    return Source.Kind == EDTStation::Seat || Source.Kind == EDTStation::Game ||
        Source.Kind == EDTStation::Loose || Source.Kind == EDTStation::Door || IsContainer();
}

void ADTStation::Sync()
{
    if (!HasActorBegunPlay() && !IsActorBeginningPlay()) return;
    if (!bBuilt)
    {
        if (State.Index == -2) return;
        if (State.Index == -1)
        {
            if (State.Stock == EDTItem::None) return;
            Source = {EDTStation::Loose,GetActorLocation(),float(GetActorRotation().Yaw),DTProps::Size(State.Stock),DT::Item(State.Stock)};
        }
        else
        {
            const auto Plan = Nadine::Fixtures();
            if (!Plan.IsValidIndex(State.Index)) return;
            Source = Plan[State.Index];
        }
        if (Source.Kind == EDTStation::Door) Tags.AddUnique(TEXT("DTDoor"));
        Bounds->SetBoxExtent(Source.Size * .5 + (Source.Kind == EDTStation::Loose ? FVector(1.5,1.5,2) : FVector::ZeroVector));
        Bounds->SetCollisionObjectType(ECC_WorldDynamic);
        Bounds->SetCollisionResponseToAllChannels(ECR_Ignore);
        Bounds->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        if (!FParse::Param(FCommandLine::Get(), TEXT("nullrhi")) && GetNetMode()!=NM_DedicatedServer)
            DTProps::Construct(this, Bounds, Front, Source, State.Stock);
        Blend = State.bOpen ? 1.f : 0.f;
        bBuilt = true;
        DrawPanel();
    }
    const bool bSolid = Source.Kind == EDTStation::Door || IsContainer() || Source.Kind == EDTStation::Wardrobe ||
        (Source.Kind == EDTStation::Seat && State.Occupant < 0);
    Bounds->SetCollisionResponseToChannel(ECC_Pawn, bSolid ? ECR_Block : ECR_Ignore);
    Bounds->SetCollisionResponseToChannel(ECC_Camera, bSolid ? ECR_Block : ECR_Ignore);
    Bounds->SetCollisionEnabled(State.bTaken ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
    SetActorHiddenInGame(State.bTaken);
    if (IsContainer())
    {
        TInlineComponentArray<UProceduralMeshComponent*> All(this);
        for (auto* Component : All)
            if (Component->ComponentHasTag(TEXT("Stock"))) Component->SetVisibility(State.Stock != EDTItem::None);
    }
    if ((State.bOpen?1.f:0.f) != Blend) SetActorTickEnabled(true);
}

bool ADTStation::CanClose() const
{
    if (Source.Kind != EDTStation::Door) return true;
    // Test the whole travel envelope, not just the handle. Ignore stationary wall pockets.
    const FTransform Frame(FRotator(0,Source.Yaw,0), Source.Location);
    for (TActorIterator<ADoubleTakeCharacter> It(GetWorld()); It; ++It)
    {
        const FVector P = Frame.InverseTransformPosition(It->GetActorLocation());
        if (FMath::Abs(P.X) <= Source.Size.X*.5+33 && FMath::Abs(P.Y) <= Source.Size.Y*.5+31 &&
            FMath::Abs(P.Z) < Source.Size.Z*.5+92) return false;
    }
    return true;
}

bool ADTStation::Toggle()
{
    if (!HasAuthority() || (State.bOpen && !CanClose())) return false;
    State.bOpen = !State.bOpen;
    Changed();
    return true;
}

void ADTStation::DrawPanel()
{
    const float T = FMath::SmoothStep(0.f,1.f,Blend);
    if (Source.Kind == EDTStation::Door)
    {
        const FVector Axis = FRotationMatrix(FRotator(0,Source.Yaw,0)).GetUnitAxis(EAxis::Y);
        SetActorLocation(Source.Location + Axis * Source.Size.Y * .89 * T, false, nullptr, ETeleportType::TeleportPhysics);
    }
    else if (Source.Kind == EDTStation::Drawer)
        Front->SetRelativeLocation(FVector(43*T,0,0));
    else if (IsContainer() || Source.Kind == EDTStation::Wardrobe)
    {
        const FVector Hinge(Source.Size.X*.5,-Source.Size.Y*.48,0);
        const FRotator Turn(0,-95*T,0);
        Front->SetRelativeLocationAndRotation(Hinge-Turn.RotateVector(Hinge),Turn);
    }
    else if (Source.Kind == EDTStation::Switch)
        Front->SetRelativeRotation(FRotator(Blend*22-11,0,0));
}

void ADTStation::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (Source.Kind == EDTStation::Mirror)
    {
        if (MirrorUntil < GetWorld()->GetTimeSeconds()) SetActorTickEnabled(false);
        else DrawMirror();
        return;
    }
    if (HasAuthority() && !State.bOpen && Source.Kind == EDTStation::Door && !CanClose())
    {
        State.bOpen = true;
        Changed();
    }
    Blend = FMath::FInterpConstantTo(Blend, State.bOpen ? 1.f : 0.f, DeltaTime, 2.55f);
    DrawPanel();
    if (Blend == (State.bOpen ? 1.f : 0.f)) SetActorTickEnabled(false);
}

FVector ADTStation::Approach(float Distance) const
{
    return FVector(Source.Location.X, Source.Location.Y, Source.Location.Z >= 310 ? 310 : 0)
        + FRotator(0,Source.Yaw,0).Vector() * Distance;
}

FVector ADTStation::Aim() const
{
    return GetActorLocation() + FVector(0,0,FMath::Min(16.,Source.Size.Z*.24));
}

void ADTStation::InspectMirror(float Duration)
{
    if (Source.Kind != EDTStation::Mirror) return;
    MirrorUntil = GetWorld()->GetTimeSeconds() + Duration;
    SetActorTickEnabled(true);
}

void ADTStation::DrawMirror()
{
    const double Now = GetWorld()->GetTimeSeconds();
    const auto* GI = GetGameInstance<UDTGameInstance>();
    if (Now < NextReflection || !GI || GI->Options.Quality < 1 || !Pane) return;
    auto* PC = GetWorld()->GetFirstPlayerController();
    if (!PC || !PC->PlayerCameraManager) return;
    const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
    const FVector Plane = GetActorLocation() + GetActorForwardVector()*3;
    if (FVector::DistSquared(Eye, Plane) > 270*270) { SetActorTickEnabled(false); return; }
    if (!Capture)
    {
        Reflection = NewObject<UTextureRenderTarget2D>(this);
        Reflection->InitCustomFormat(384, 384, PF_FloatRGBA, true);
        Capture = NewObject<USceneCaptureComponent2D>(this);
        Capture->bCaptureEveryFrame = false;
        Capture->bCaptureOnMovement = false;
        Capture->CaptureSource = SCS_SceneColorHDR;
        Capture->TextureTarget = Reflection;
        Capture->ShowFlags.SetDynamicShadows(false);
        Capture->ShowFlags.SetMotionBlur(false);
        Capture->ShowFlags.SetScreenSpaceReflections(false);
        Capture->MaxViewDistanceOverride = 2400;
        Capture->RegisterComponent();
        Capture->HideActorComponents(this);
        auto* MI = Pane->CreateDynamicMaterialInstance(0);
        if (MI) MI->SetTextureParameterValue(TEXT("Albedo"), Reflection);
    }
    const FVector Forward = GetActorForwardVector();
    const float D = FVector::DotProduct(Eye-Plane, Forward);
    if (D < 15.f) return;
    const FVector Reflected = Eye - Forward*(D*2);
    // Capture from a point just in front of the glass. Avoid seeing the bulkhead behind it.
    Capture->SetWorldLocationAndRotation(Plane + Forward*5, (Plane-Reflected).Rotation());
    Capture->FOVAngle = FMath::Clamp(float(FMath::RadiansToDegrees(2.*FMath::Atan(62./D))),32.f,94.f);
    Capture->CaptureScene();
    NextReflection = Now + (GI->Options.Quality >= 2 ? .083 : .15);
}

FString ADTStation::Hint(bool bGuard, bool bArmed) const
{
    switch (Source.Kind)
    {
        case EDTStation::GuestPass: return bGuard ? TEXT("Inspect arrivals") : TEXT("Hold to borrow a guest pass");
        case EDTStation::CrewPass: return bGuard ? TEXT("Read shift list") : TEXT("Hold to join the crew");
        case EDTStation::VIP: return bGuard ? TEXT("Check admissions") : TEXT("Hold to sign in at the bow");
        case EDTStation::Bar: return TEXT("Order champagne");
        case EDTStation::Kitchen: return TEXT("Order canapes");
        case EDTStation::Loose: return TEXT("Pick up ") + DT::Item(State.Stock).ToLower();
        case EDTStation::Seat: return State.Occupant < 0 ? TEXT("Sit down") : TEXT("Seat occupied");
        case EDTStation::Door:
        case EDTStation::Cabinet:
        case EDTStation::Drawer:
        case EDTStation::Fridge:
            return FString(State.bOpen ? TEXT("Close ") : TEXT("Open ")) + Source.Label.ToLower();
        case EDTStation::Switch: return TEXT("Toggle party lights");
        case EDTStation::Music: return TEXT("Change the record");
        case EDTStation::Wardrobe: return bGuard ? TEXT("Inspect wardrobe") : TEXT("Change outfit");
        case EDTStation::Game: return TEXT("Play higher or lower");
        case EDTStation::Service: return bArmed ? TEXT("Serve this table") : TEXT("Read the table order");
        case EDTStation::Manifest: return bGuard ? TEXT("Review manifest") : TEXT("Study the manifest");
        case EDTStation::Intercom: return TEXT("Make an announcement");
        case EDTStation::Helm: return TEXT("Sound the ship's horn");
        case EDTStation::Mirror: return TEXT("Check your reflection");
        case EDTStation::Clue: return TEXT("Read ") + Source.Label.ToLower();
        default: return Source.Label;
    }
}

bool DTInteraction::Clear(UWorld* World, FVector A, FVector B, const AActor* Ignore, const AActor* Other)
{
    if (!World) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DTVisibility),false,Ignore);
    if (Other) Q.AddIgnoredActor(Other);
    return !World->LineTraceTestByChannel(A,B,ECC_Camera,Q);
}

DTInteraction::FTarget DTInteraction::Trace(ADoubleTakeCharacter* Body, FVector Eye, FVector Aim)
{
    FTarget Target;
    if (!IsValid(Body)) return Target;
    UWorld* World = Body->GetWorld();
    const FVector End = Eye + Aim.GetSafeNormal()*DT::Reach;
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DTAim),false,Body);
    World->LineTraceSingleByChannel(Hit, Eye, End, ECC_Visibility,Q);
    Target.Point = Hit.bBlockingHit ? Hit.ImpactPoint : End;
    auto Interactive = [](const FHitResult& H)
    {
        return Cast<ADTStation>(H.GetActor()) != nullptr || Cast<ADoubleTakeCharacter>(H.GetActor()) != nullptr;
    };
    if (Interactive(Hit)) Target.Hit = Hit.GetActor();
    else
    {
        Target.bFlat = Hit.bBlockingHit && Hit.ImpactNormal.Z > .85f;
        // Small objects at counter height receive aim assistance, never through walls.
        FHitResult Soft;
        if (World->SweepSingleByChannel(Soft,Eye,End,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(9),Q)
            && Interactive(Soft) && Clear(World,Eye,Soft.ImpactPoint,Body,Soft.GetActor()))
        {
            Target.Hit = Soft.GetActor();
            Target.Point = Soft.ImpactPoint;
        }
    }
    return Target;
}

bool DTInteraction::Valid(ADoubleTakeCharacter* Body, AActor* Target, FVector Aim, float Extra)
{
    if (!IsValid(Body) || !IsValid(Target) || Target == Body || Target->IsHidden()) return false;
    UWorld* World = Body->GetWorld();
    const FVector Eye = Body->GetPawnViewLocation();
    const FVector Right = FRotationMatrix(FRotator(0,Aim.Rotation().Yaw,0)).GetUnitAxis(EAxis::Y);
    FVector Origin = Eye + Right*Body->Lean*30;
    if (!Clear(World,Eye,Origin,Body,nullptr)) Origin = Eye;
    if (Trace(Body,Origin,Aim).Hit.Get() == Target) return true;
    // The server only compensates for bounded hand sway and network drift.
    const FVector Ray = Aim.GetSafeNormal();
    const FVector Point = Origin + Ray * FMath::Clamp(double(FVector::DotProduct(Target->GetActorLocation()-Origin,Ray)), 0., double(DT::Reach+Extra));
    const auto* Primitive = Cast<UPrimitiveComponent>(Target->GetRootComponent());
    FVector Closest = Target->GetActorLocation();
    if (Primitive && Primitive->GetClosestPointOnCollision(Point,Closest) < 0) return false;
    if (FVector::Dist(Origin,Closest) > DT::Reach + Extra || FVector::Dist(Closest,Point) > 18 + Extra) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DTVerify),false,Body);
    Q.AddIgnoredActor(Target);
    return !World->LineTraceTestByChannel(Origin,Closest,ECC_Visibility,Q);
}
