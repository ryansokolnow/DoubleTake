#include "DoubleTakeGameMode.h"
#include "DoubleTake.h"
#include "DoubleTakePlayerController.h"
#include "Play/DTParty.h"
#include "Play/DTYacht.h"
#include "UI/DTHUD.h"
#include "Network/DTGameInstance.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/GameSession.h"
#include "Testing/DTValidation.h"

ADoubleTakeGameMode::ADoubleTakeGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    DefaultPawnClass = nullptr;
    PlayerControllerClass = ADoubleTakePlayerController::StaticClass();
    GameStateClass = ADTMatch::StaticClass();
    HUDClass = ADTHUD::StaticClass();
    bUseSeamlessTravel = false;
}

void ADoubleTakeGameMode::HandleStartingNewPlayer_Implementation(APlayerController* Player)
{
    // A session owns four persistent bodies. A connection takes over an existing one.
    if (Party.IsValid()) Party->Attach(Cast<ADoubleTakePlayerController>(Player));
}

void ADoubleTakeGameMode::PreLogin(const FString& Options, const FString& Address,
    const FUniqueNetIdRepl& UniqueId, FString& Error)
{
    Super::PreLogin(Options,Address,UniqueId,Error);
    if (GetNumPlayers() >= DT::MaxPlayers) Error = TEXT("DOUBLETAKE_FULL");
}

void ADoubleTakeGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    if (Party.IsValid()) Party->Attach(Cast<ADoubleTakePlayerController>(NewPlayer));
}

void ADoubleTakeGameMode::Logout(AController* Player)
{
    if (Party) Party->Detach(Cast<ADoubleTakePlayerController>(Player));
    Super::Logout(Player);
}

void ADoubleTakeGameMode::StartPlay()
{
    UWorld* W = GetWorld();
    ADTYacht* Deck = nullptr;
    if (TActorIterator<ADTYacht> It(W); It) Deck = *It;
    if (!Deck)
    {
        // Also makes map authoring / empty-level PIE usable before a map is saved.
        FActorSpawnParameters Spawn;
        Spawn.Name = TEXT("NadineDeck");
        Deck = W->SpawnActor<ADTYacht>(ADTYacht::StaticClass(),FTransform::Identity,Spawn);
    }
    if (Deck) Deck->Prepare();
    if (GameSession) GameSession->MaxPlayers = DT::MaxPlayers;
    Super::StartPlay();
    Party = MakeShared<FDTParty>();
    Party->Initialize(W);
    for (auto It = W->GetPlayerControllerIterator(); It; ++It)
        Party->Attach(Cast<ADoubleTakePlayerController>(It->Get()));
    UE_LOG(LogDoubleTake, Display, TEXT("DT READY map=%s net=%d fixtures=%d attendees=%d"), *W->GetMapName(), int32(GetNetMode()), Party->Fixtures.Num(), Party->People.Num());
#if !UE_BUILD_SHIPPING
    Validation = FDTValidation::Create(*Party);
#endif
}

void ADoubleTakeGameMode::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!Party) return;
    Party->Tick(Dt);
#if !UE_BUILD_SHIPPING
    if (Validation) Validation->Tick(*Party,Dt);
#endif
}

void ADoubleTakeGameMode::EndPlay(EEndPlayReason::Type Reason)
{
    Validation.Reset();
    Party.Reset();
    Super::EndPlay(Reason);
}

void ADoubleTakeGameMode::Lobby(ADoubleTakePlayerController* PC, EDTLobby Request, int32 Arg)
{
    if (Party && PC) Party->Lobby(PC,Request,Arg);
}

void ADoubleTakeGameMode::Action(ADoubleTakePlayerController* PC, EDTAction Request, AActor* Target,
    int32 Param, int32 Revision, int32 Round, FVector Direction)
{
    if (!Party || !PC || Round != Party->Score().Round || Party->Score().Phase != EDTPhase::Playing) return;
    FDTPerson* P = Party->ByController(PC);
    if (!P || !P->Body() || PC->GetPawn() != P->Body()) return;
    if (Direction.ContainsNaN() || !Direction.IsUnit(.05)) return;
    const FVector Control = PC->GetControlRotation().Vector();
    if (Request != EDTAction::Cancel && Request != EDTAction::EndHold && FVector::DotProduct(Direction, Control) < .92) return;
    Party->Issue(*P,Request,Target,Param,Revision,Direction);
}
