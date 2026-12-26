#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Play/DTMatch.h"
#include "DoubleTakePlayerController.generated.h"

class ADoubleTakeCharacter;
class UInputAction;
class UInputMappingContext;
class UDTGameInstance;
struct FInputActionValue;

enum class EDTPage : uint8 { Main, Join, Lobby, Settings, Controls, Game, Pause, Pockets, GuestBook, Result };
enum class EDTKey : uint8
{
    Forward, Back, Left, Right, WalkX, WalkY, LookX, LookY, StickX, StickY,
    Primary, Focus, Confirm, Jump, Cancel, Drop, Secondary, Inventory, Slow, Sprint, Crouch,
    LeanLeft, LeanRight, Up, Down, Prev, Next, Start, Hide, Radio, Dance, Give, Use, Accuse, Place,
    Guide, Rolodex, QuickReset, Click, Count
};

struct FDTButton
{
    FString Label;
    FString Detail;
    int32 Choice = 0;
    bool bEnabled = true;
};

UCLASS()
class DOUBLETAKE_API ADoubleTakePlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    ADoubleTakePlayerController();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float Dt) override;
    virtual void PostProcessInput(const float DeltaTime, const bool bGamePaused) override;
    virtual void EndPlay(EEndPlayReason::Type Reason) override;
    virtual void SetupInputComponent() override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void PawnLeavingGame() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(Replicated) FDTPrivate Pocket;
    UFUNCTION(Server,Reliable) void ServerLobby(EDTLobby Request, int32 Arg = 0);
    UFUNCTION(Server,Reliable) void ServerAct(EDTAction Action, AActor* Target, int32 Param, int32 Revision, int32 Round, FVector_NetQuantizeNormal Direction);
    UFUNCTION(Server,Reliable) void ServerPosture(uint8 Pace, int8 Lean, bool bZoom);
    UFUNCTION(Client,Reliable) void ClientMessageDT(const FString& Line, EDTNoise Sound, float Seconds = 3.f);
    UFUNCTION(Client,Unreliable) void ClientGuide(FVector_NetQuantize100 Location, int32 Round);
    UFUNCTION(Client,Unreliable) void ClientNearby(const FString& Line);
    UFUNCTION(Client,Reliable) void ClientRecord();
    UFUNCTION(Client,Reliable) void ClientReflect(class ADTStation* Mirror);
    UFUNCTION(Client,Reliable) void ClientOpenedManifest();

    ADTMatch* Match() const;
    ADoubleTakeCharacter* Body() const;
    UDTGameInstance* LocalGame() const;
    bool InWorld() const;
    bool Focused() const { return bFocus || Page == EDTPage::Pockets; }
    bool Playing() const;
    bool HostPlayer() const { return HasAuthority() && IsLocalController(); }
    void Navigate(EDTPage Next);
    void Adjust(int32 Direction);
    void Press(EDTKey Key, bool bDown);
    void Submit(EDTAction Action, int32 Param = 0, AActor* Override = nullptr);
    void Cursor(int32 Index);
    void Choose(int32 Index);
    void Back();
    void ResetKeys();
    void Posture();
    void ToggleClean();
    void ReadAddress(FKey Key);
    void UpdatePage();
    void UpdateAim();
    void SaveSettings();
    void Move(float Dt);
    TArray<FDTButton> Buttons() const;
    void Fire(const FInputActionValue& Value, EDTKey Key, bool bPressed);
    void Analog(const FInputActionValue& Value, EDTKey Key);
    void KeyMap();
    FString KeyText(const TCHAR* Keyboard, const TCHAR* Pad) const;
    int32 MenuCount() const;
    float Now() const;
    void FrameTest(float Dt);

    EDTPage Page = EDTPage::Main;
    EDTPage ReturnPage = EDTPage::Main;
    EDTPage LastWorldPage = EDTPage::Game;
    int32 Selection = 0;
    int32 Digit = 0;
    int32 BookPage = 0;
    int32 OldRound = -1;
    int32 Hover = -1;
    FVector2D Pointer = FVector2D(-1);
    TArray<FBox2D> ClickAreas;
    FString Address;
    FString Toast;
    FString Heard;
    FString Prompt;
    FString AltPrompt;
    float ToastUntil = 0;
    float HeardUntil = 0;
    float Shutter = 0;
    float LastClean = 0;
    float LastMenuAxis = 0;
    double LastDiscovery = -1;
    bool bUsingPad = false;
    bool bLocalLobby = false;
    bool bFocus = false;
    bool bCursorMode = false;
    bool bShotPending = false;
    bool bHeldPrimary = false;
    bool bHeldAlt = false;
    bool bScreenGrab = false;
    bool bPadSprint = false;
    bool bSoloPause = false;
    float Axes[static_cast<int32>(EDTKey::Count)]{};
    uint8 LastPace = 0;
    int8 LastLean = 0;
    bool bLastFocus = false;
    int32 LastPhase = -1;
    TWeakObjectPtr<AActor> Targeted;
    UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Actions;
    UPROPERTY(Transient) TArray<TObjectPtr<UInputAction>> Bindings;
    TSharedPtr<struct FDTClientTest> ClientTest;
};
