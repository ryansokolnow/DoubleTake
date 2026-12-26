#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Play/DTMatch.h"
#include "DoubleTakeGameMode.generated.h"

class ADoubleTakePlayerController;
struct FDTParty;
struct FDTValidation;

UCLASS()
class DOUBLETAKE_API ADoubleTakeGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADoubleTakeGameMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* Player) override;
    virtual void Logout(AController* Player) override;
    virtual void EndPlay(EEndPlayReason::Type Reason) override;
    void Lobby(ADoubleTakePlayerController* PC, EDTLobby Request, int32 Arg);
    void Action(ADoubleTakePlayerController* PC, EDTAction Request, AActor* Target, int32 Param, int32 Revision, int32 Round, FVector Direction);
    TSharedPtr<FDTParty> Party;
    TSharedPtr<FDTValidation> Validation;
};
