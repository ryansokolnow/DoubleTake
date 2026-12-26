#include "DoubleTakePlayerController.h"
#include "DoubleTakeCameraManager.h"
#include "DoubleTakeGameMode.h"
#include "DoubleTakeCharacter.h"
#include "DoubleTake.h"
#include "Props/DTStation.h"
#include "Network/DTGameInstance.h"
#include "Audio/DTAudio.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "UnrealClient.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

ADoubleTakePlayerController::ADoubleTakePlayerController()
{
    PlayerCameraManagerClass = ADoubleTakeCameraManager::StaticClass();
    bAutoManageActiveCameraTarget = true;
    bShouldPerformFullTickWhenPaused = true;
}

void ADoubleTakePlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ADoubleTakePlayerController, Pocket, COND_OwnerOnly);
}

void ADoubleTakePlayerController::ServerLobby_Implementation(EDTLobby Request, int32 Arg)
{
    if (auto* GM = GetWorld()->GetAuthGameMode<ADoubleTakeGameMode>()) GM->Lobby(this,Request,Arg);
}

void ADoubleTakePlayerController::ServerAct_Implementation(EDTAction Action, AActor* Target, int32 Param,
    int32 Revision, int32 Round, FVector_NetQuantizeNormal Direction)
{
    if (auto* GM = GetWorld()->GetAuthGameMode<ADoubleTakeGameMode>()) GM->Action(this,Action,Target,Param,Revision,Round,Direction);
}

void ADoubleTakePlayerController::ServerPosture_Implementation(uint8 Value, int8 Tilt, bool bZoom)
{
    if (ADoubleTakeCharacter* PawnBody = Body(); PawnBody && Playing())
    {
        PawnBody->SetPace(Value <= 2 && PawnBody->CanMove() ? Value : 0);
        PawnBody->Lean = FMath::Clamp<int8>(Tilt,-1,1);
        PawnBody->bExamining = bZoom;
    }
}

void ADoubleTakePlayerController::ClientMessageDT_Implementation(const FString& Line, EDTNoise Sound, float Seconds)
{
    Toast = Line;
    ToastUntil = Now()+Seconds;
    DT::PlayUi(GetWorld(),Sound, .6f);
    UE_LOG(LogDoubleTake, Verbose, TEXT("Feedback: %s"), *Line);
}

void ADoubleTakePlayerController::ClientNearby_Implementation(const FString& Line)
{
    Heard = Line;
    HeardUntil = Now()+3.3f;
}

void ADoubleTakePlayerController::ClientGuide_Implementation(FVector_NetQuantize100 Location, int32 Round)
{
    if (HasAuthority() || !Body() || !Match() || Round != Match()->Score.Round || !Pocket.bEscorted) return;
    Body()->SetActorLocation(Location,false,nullptr,ETeleportType::TeleportPhysics);
}

void ADoubleTakePlayerController::ClientRecord_Implementation()
{
    if (!IsLocalController() || !GetWorld()->GetGameViewport() || FParse::Param(FCommandLine::Get(),TEXT("nullrhi"))) return;
    if (FScreenshotRequest::IsScreenshotRequested()) return;
    FScreenshotRequest::RequestScreenshot(TEXT("DoubleTake_Nadine"),false,true);
    Shutter = Now()+.18f;
    bShotPending = true;
    UE_LOG(LogDoubleTake,Display,TEXT("DT PHOTO request %s"),*FScreenshotRequest::GetFilename());
}

void ADoubleTakePlayerController::ClientReflect_Implementation(ADTStation* Mirror)
{
    if (IsValid(Mirror)) Mirror->InspectMirror(14.f);
}

void ADoubleTakePlayerController::ClientOpenedManifest_Implementation()
{
    if (Playing()) Navigate(EDTPage::GuestBook);
}

ADoubleTakeCharacter* ADoubleTakePlayerController::Body() const { return Cast<ADoubleTakeCharacter>(GetPawn()); }
ADTMatch* ADoubleTakePlayerController::Match() const { return GetWorld() ? GetWorld()->GetGameState<ADTMatch>() : nullptr; }
UDTGameInstance* ADoubleTakePlayerController::LocalGame() const { return GetGameInstance<UDTGameInstance>(); }
float ADoubleTakePlayerController::Now() const { const auto* GS=Match(); return GS ? GS->Now() : 0.f; }
bool ADoubleTakePlayerController::Playing() const { auto* GS=Match(); return GS && GS->Score.Phase == EDTPhase::Playing; }

bool ADoubleTakePlayerController::InWorld() const
{
    auto* GS = Match();
    return GS && (GS->Score.Phase != EDTPhase::Lobby || bScreenGrab);
}

void ADoubleTakePlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    if (auto* GI=LocalGame())
    {
        GI->BeginLocalPlay();
        Address = GI->Address;
        if (!GI->LastError.IsEmpty()) { Toast=GI->LastError; ToastUntil=Now()+8; }
    }
    bLocalLobby = GetNetMode()!=NM_Standalone || FParse::Param(FCommandLine::Get(),TEXT("DTPlay"));
    Navigate(bLocalLobby ? EDTPage::Lobby : EDTPage::Main);
    UE_LOG(LogDoubleTake,Display,TEXT("DT local controller net=%d enhanced=%d"),int32(GetNetMode()),Bindings.Num());
}

void ADoubleTakePlayerController::PawnLeavingGame()
{
    // APlayerController's default destroys the possessed pawn. Replace control, never the body.
    if (Body())
    {
        if (auto* GM=GetWorld()->GetAuthGameMode<ADoubleTakeGameMode>(); GM && GM->Party)
        {
            UnPossess();
            return;
        }
    }
    Super::PawnLeavingGame();
}

void ADoubleTakePlayerController::EndPlay(EEndPlayReason::Type Reason)
{
    if (IsLocalController() && GetLocalPlayer() && Actions)
    {
        if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
            Sub->RemoveMappingContext(Actions);
    }
    Super::EndPlay(Reason);
}

void ADoubleTakePlayerController::UpdatePage()
{
    auto* GS = Match();
    if (!GS || Pocket.Slot < 0) return;
    if (LastPhase == int32(GS->Score.Phase) && OldRound == GS->Score.Round) return;
    const int32 Prev = LastPhase;
    LastPhase = int32(GS->Score.Phase);
    OldRound = GS->Score.Round;
    if (GS->Score.Phase == EDTPhase::Lobby)
    {
        if (Prev >= 0 || bLocalLobby) Navigate(EDTPage::Lobby);
    }
    else if (GS->Score.Phase == EDTPhase::Results) Navigate(EDTPage::Result);
    else Navigate(EDTPage::Game);
    UE_LOG(LogDoubleTake,Display,TEXT("DT VIEW slot=%d phase=%d round=%d time=%d manifest=%d"), Pocket.Slot,LastPhase,OldRound,GS->Remaining(),Pocket.Manifest.Num());
}

void ADoubleTakePlayerController::PostProcessInput(const float DeltaTime, const bool bGamePaused)
{
    Super::PostProcessInput(DeltaTime,bGamePaused);
    // Submit stick deltas before the controller consumes and clears RotationInput.
    if (IsLocalController() && !bGamePaused && Page==EDTPage::Game && Playing()) Move(DeltaTime);
}

void ADoubleTakePlayerController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!IsLocalController() || !GetWorld()) return;
    UpdatePage();
    if (bShotPending && !FScreenshotRequest::IsScreenshotRequested()) bShotPending = false;
    if (auto* GI = LocalGame(); GI && FPlatformTime::Seconds() - LastDiscovery > .15)
    {
        LastDiscovery = FPlatformTime::Seconds();
        int32 People = 0;
        if (const auto* GS = Match()) for (int32 I=0; I<4; ++I) People += !!(GS->Score.Occupied & (1<<I));
        GI->CheckSessions(Page == EDTPage::Join, People);
    }
    if (Playing() && Page == EDTPage::Game)
    {
        UpdateAim();
    }
    if (Page != EDTPage::Game && bShowMouseCursor)
    {
        float X=0,Y=0;
        if (GetMousePosition(X,Y) && (FVector2D(X,Y)-Pointer).SizeSquared() > 2.)
        {
            Pointer = FVector2D(X,Y);
            Hover = ClickAreas.IndexOfByPredicate([this](const FBox2D& Box){return Box.IsInside(Pointer);});
            if (Hover >= 0) Cursor(Hover);
        }
    }
#if !UE_BUILD_SHIPPING
    FrameTest(Dt);
#endif
}

void ADoubleTakePlayerController::Submit(EDTAction Action, int32 Param, AActor* Override)
{
    if (!Playing() || !Body()) return;
    AActor* Target = Override;
    if (!Target && Page == EDTPage::Game)
    {
        UpdateAim();
        Target = Targeted.Get();
    }
    const auto* S = Cast<ADTStation>(Target);
    const auto* P = Cast<ADoubleTakeCharacter>(Target);
    const int32 Revision = S ? S->State.Revision : P ? P->PartyId : -1;
    const FVector Ray = PlayerCameraManager ? PlayerCameraManager->GetCameraRotation().Vector() : GetControlRotation().Vector();
    ServerAct(Action,Target,Param,Revision,Match()->Score.Round,Ray);
}

void ADoubleTakePlayerController::UpdateAim()
{
    Prompt.Reset();
    AltPrompt.Reset();
    Targeted.Reset();
    if (!Body() || !PlayerCameraManager) return;
    if (Pocket.bSeated)
    {
        Prompt = TEXT("Stand up");
        return;
    }
    if (Pocket.bEscorted) return;
    const FVector Eye = PlayerCameraManager->GetCameraLocation();
    const FVector Aim = PlayerCameraManager->GetCameraRotation().Vector();
    const auto Hit = DTInteraction::Trace(Body(),Eye,Aim);
    Targeted = Hit.Hit;
    const bool bHand = Pocket.InHand() != EDTItem::None;
    if (auto* Site = Cast<ADTStation>(Targeted.Get()))
    {
        Prompt = Site->Hint(Pocket.Guard(),bHand);
        switch (Site->Source.Kind)
        {
            case EDTStation::Door: AltPrompt=TEXT("Knock"); break;
            case EDTStation::Wardrobe: AltPrompt=TEXT("Change into guest attire"); break;
            case EDTStation::Kitchen:
            case EDTStation::Bar: AltPrompt=TEXT("Collect tray"); break;
            case EDTStation::Music: AltPrompt=TEXT("Stop music"); break;
            case EDTStation::Intercom: AltPrompt=TEXT("Call for a toast"); break;
            case EDTStation::Helm: AltPrompt=TEXT("Signal the crew"); break;
            case EDTStation::Drawer:
            case EDTStation::Fridge:
            case EDTStation::Cabinet:
                if (Site->State.bOpen && Site->State.Stock != EDTItem::None) AltPrompt = TEXT("Take ") + DT::Item(Site->State.Stock).ToLower();
                break;
            default: break;
        }
    }
    else if (auto* Person = Cast<ADoubleTakeCharacter>(Targeted.Get()))
    {
        if (Person->bRestrained)
        {
            Prompt = Pocket.Guard() ? TEXT("Check escort") : TEXT("Hold to intervene");
        }
        else if (Pocket.Guard())
        {
            Prompt = TEXT("Request invitation");
            AltPrompt = bFocus ? TEXT("Hold to escort") : TEXT("Question");
        }
        else
        {
            Prompt = TEXT("Start a conversation");
            AltPrompt = bHand ? TEXT("Offer ") + DT::Item(Pocket.InHand()).ToLower() : TEXT("Ask about the party");
        }
    }
    else if (bHand)
    {
        Prompt = Pocket.InHand() == EDTItem::Camera ? TEXT("Take photo") : TEXT("Use ") + DT::Item(Pocket.InHand()).ToLower();
        if (Hit.bFlat) AltPrompt = TEXT("Place here");
    }
    if (bFocus && Pocket.InHand() == EDTItem::Camera) Prompt=TEXT("Take photo");
}
