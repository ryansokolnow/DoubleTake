#pragma once

#include "CoreMinimal.h"
#include "DTTypes.h"
#include "GameFramework/GameStateBase.h"
#include "DTMatch.generated.h"

UENUM()
enum class EDTPhase : uint8 { Lobby, Countdown, Playing, Results };

UENUM()
enum class EDTAction : uint8
{
    Primary, Secondary, Show, Detain, Cancel, Drop, Place, Select, PutAway,
    Offer, Dance, Radio, UseHeld, Respond, Profile, Assist, Stand, EndHold, Guess, Emote
};

UENUM()
enum class EDTLobby : uint8 { Invite, ChangeTeam, Ready, Start, Rematch, Reset, Population };

UENUM()
enum class EDTNoise : uint8
{
    Tick, Select, Step, Door, Knock, Latch, Card, Pour, Glass, Clack, Camera, Radio, Horn, Music,
    Arrival, Announce, Success, Denied, Win, Loss, Room, Sea, Chat, Fabric, Count
};

USTRUCT()
struct FDTScore
{
    GENERATED_BODY()
    UPROPERTY() EDTPhase Phase = EDTPhase::Lobby;
    UPROPERTY() int32 Round = 0;
    UPROPERTY() float Deadline = 0;
    UPROPERTY() float Began = 0;
    UPROPERTY() int32 Guests = 0;
    UPROPERTY() int32 Stops = 0;
    UPROPERTY() int32 Mistakes = 0;
    UPROPERTY() int32 Victories = 0;
    UPROPERTY() int32 Defences = 0;
    UPROPERTY() int32 Population = 20;
    UPROPERTY() int32 Occupied = 0;
    UPROPERTY() int32 Ready = 0;
    UPROPERTY() bool bImpostersWon = false;
    UPROPERTY() bool bLights = true;
    UPROPERTY() int32 Music = 1;
    UPROPERTY() EDTEvent Event = EDTEvent::None;
    UPROPERTY() FString Headline;
    UPROPERTY() float HeadlineUntil = 0;
    UPROPERTY() FString Result;
};

USTRUCT()
struct FDTBelonging
{
    GENERATED_BODY()
    UPROPERTY() EDTItem Kind = EDTItem::None;
    UPROPERTY() FDTIdentity Identity;
    UPROPERTY() int32 SerialNumber = 0;
};

USTRUCT()
struct FDTPrivate
{
    GENERATED_BODY()
    UPROPERTY() int32 Slot = -1;
    UPROPERTY() int32 PartnerLook = -1;
    UPROPERTY() int32 Selected = -1;
    UPROPERTY() TArray<FDTBelonging> Inventory;
    UPROPERTY() TArray<FDTIdentity> Manifest;
    UPROPERTY() FDTIdentity Cover;
    UPROPERTY() FDTIdentity Card;
    UPROPERTY() int32 CardTarget = -1;
    UPROPERTY() float CardExpiry = 0;
    UPROPERTY() FString LastReply;
    UPROPERTY() FString Lead;
    UPROPERTY() FString Objective;
    UPROPERTY() FString Note;
    UPROPERTY() float BusyUntil = 0;
    UPROPERTY() bool bCleared = false;
    UPROPERTY() bool bArrived = false;
    UPROPERTY() bool bSeated = false;
    UPROPERTY() bool bEscorted = false;
    UPROPERTY() bool bCanRescue = false;
    UPROPERTY() int32 Challenge = 0;
    UPROPERTY() float ReplyBy = 0;
    UPROPERTY() int32 Game = -1;
    UPROPERTY() float GameBy = 0;
    UPROPERTY() FString GameHint;
    UPROPERTY() float HoldFrom = 0;
    UPROPERTY() float HoldTo = 0;
    UPROPERTY() FString HoldLabel;
    UPROPERTY() int32 Clues = 0;
    UPROPERTY() int32 Duties = 0;
    UPROPERTY() int32 Photos = 0;
    UPROPERTY() int32 Conversations = 0;
    UPROPERTY() FString Report;
    UPROPERTY() float ReportUntil = 0;
    UPROPERTY() FString Ticket;
    UPROPERTY() int32 FocusId = -1;
    UPROPERTY() FString FocusNote;
    UPROPERTY() float FocusUntil = 0;

    bool Guard() const { return Slot >= 2; }
    EDTItem InHand() const { return Inventory.IsValidIndex(Selected) ? Inventory[Selected].Kind : EDTItem::None; }
};

UCLASS()
class ADTMatch : public AGameStateBase
{
    GENERATED_BODY()
public:
    ADTMatch();
    UPROPERTY(Replicated) FDTScore Score;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    float Now() const { return static_cast<float>(GetServerWorldTimeSeconds()); }
    int32 Remaining() const { return FMath::Max(0, FMath::CeilToInt(Score.Deadline - Now())); }
    UFUNCTION(NetMulticast, Unreliable)
    void Sound(EDTNoise Noise, FVector_NetQuantize Origin, float Gain = 1.f);
};

namespace DT
{
    constexpr float Reach = 228.f;
    constexpr int32 Capacity = 6;
    constexpr int32 MaxPlayers = 4;
    constexpr int32 MistakeLimit = 3;
    constexpr int32 StopLimit = 2;
    constexpr float RoundTime = 240.f;
    constexpr const TCHAR* Map = TEXT("/Game/Nadine/TheImposters");
    FString Item(EDTItem Kind);
    FString Outfit(EDTOutfit Kind);
    FString Zone(const FVector& At);
    FString ItemNote(EDTItem Kind);
    FString Time(int32 Seconds);
    FString EventName(EDTEvent Event);
    EDTItem FromLabel(const FString& Label);
}
