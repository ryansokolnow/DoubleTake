#pragma once

#include "CoreMinimal.h"
#include "DoubleTakeCharacter.h"
#include "DoubleTakePlayerController.h"
#include "Play/DTMatch.h"
#include "Props/DTStation.h"
#include "Social/PartyMind.h"

struct FDTHold
{
    TWeakObjectPtr<AActor> Target;
    EDTAction Action = EDTAction::Primary;
    int32 Revision = -1;
    float Started = 0;
    float End = 0;
    FVector Direction = FVector::ZeroVector;
    int32 Round = -1;
    bool Active() const { return End > 0; }
};

struct FDTMemory
{
    float Concern = 0;
    float Seen = -100;
    float Checked = -100;
    float Asked = -100;
    float Until = 0;
    FVector Position = FVector::ZeroVector;
    FString Incident;
    FDTIdentity Shown;
    int32 Checks = 0;
    bool bDoubt = false;
};

struct FDTPerson
{
    TWeakObjectPtr<ADoubleTakeCharacter> Pawn;
    TWeakObjectPtr<ADoubleTakePlayerController> Player;
    int32 Id = -1;
    int32 Seat = -1;
    FDTPrivate Info;
    FDTIdentity TrueCard;
    FDTIdentity Borrowed;
    FDTIdentity Learned;
    TMap<int32,FDTMemory> Memory;
    TSet<int32> Friends;
    TSet<int32> Served;
    TSet<int32> Captured;
    TSet<int32> UsedClues;
    FDTHold Hold;
    TWeakObjectPtr<ADTStation> Chair;
    TWeakObjectPtr<ADTStation> Table;
    FVector StandPoint = FVector::ZeroVector;
    FRotator StandView = FRotator::ZeroRotator;
    float Next = 0;
    float PoseUntil = 0;
    float Cooldown = 0;
    float LastRadio = -60;
    float LastPhoto = -60;
    float LastEvent = -60;
    float LastRemark = -60;
    float LastSound = -60;
    float LastSuspicion = -60;
    float LastSeenPlayer = -60;
    float Immunity = 0;
    float EscortUntil = 0;
    float NextGuidance = 0;
    float LastCallout = -60;
    float LastRisk = -60;
    float ConsumeUntil = 0;
    float OutOfSight = 0;
    int32 Visited = 0;
    int32 EscortBy = -1;
    int32 Escorting = -1;
    int32 ChallengedBy = -1;
    int32 OfferFrom = -1;
    int32 OfferSerial = -1;
    float OfferUntil = 0;
    int32 CoverRoute = 0; // 1 guest, 2 employee
    int32 Stage = 0;
    int32 Route = 0;
    int32 Mark = -1;
    int32 Patron = -1;
    int32 NextNumber = 0;
    float Wait = 0;
    float TargetUntil = 0;
    float Reconsider = 0;
    float ThinkAt = 0;
    float Attention = 0;
    float Recovery = 0;
    FVector LastPosition = FVector::ZeroVector;
    FVector Roam = FVector::ZeroVector;
    FVector LastAim = FVector::ForwardVector;
    int32 IdxToCheck = 0;
    int32 Bluffs = 0;
    bool bResting = false;
    bool bStamped = false;
    bool bPaused = false;
    bool Human() const { return Player.IsValid(); }
    bool Ambient() const { return Seat < 0; }
    bool Imposter() const { return Seat == 0 || Seat == 1; }
    bool Guard() const { return Seat >= 2; }
    ADoubleTakeCharacter* Body() const { return Pawn.Get(); }
    FVector Feet() const { return Body()->Feet(); }
    void Tell(const FString& Line, EDTNoise Sound = EDTNoise::Tick, float Duration = 3.f);
    void Pose(EDTGesture Gesture, float Until);
    bool Free() const { return !Info.bEscorted && !Info.bSeated && !Info.bArrived; }
};

/** This structure exists only on the authority. No identity-to-player map crosses the network. */
struct FDTParty
{
    UWorld* World = nullptr;
    ADTMatch* GS = nullptr;
    TSharedPtr<FPartyMind> Mind;
    TArray<FDTPerson> People;
    TArray<TWeakObjectPtr<ADTStation>> Fixtures;
    TArray<TWeakObjectPtr<ADTStation>> Drops;
    TArray<FDTIdentity> Book;
    TMap<int32,FDTSocialIntent> Intent;
    TArray<FVector> Spots;
    FRandomStream Rng;
    int32 Seed = 0;
    int32 SeedOverride = 0;
    int32 Number = 0;
    float Now = 0;
    float Elapsed = 0;
    float Clock = 0;
    float LastBrain = -5;
    float LastSchedule = -5;
    float LastUpdate = -5;
    float EventEnds = 0;
    float NextPartyEvent = 0;
    float NextHorn = 0;
    float NextAnnouncement = 0;
    int32 EventCursor = 0;
    TArray<EDTEvent> Events;
    bool bLightsBefore = true;
    bool bReadyForPlay = false;
    bool bAllBots = false;
    bool bHoldBots = false;
    bool bTest = false;
    int32 RoundDuration = 240;
    int32 Sequence = 0;
    void Initialize(UWorld* InWorld);
    void SpawnFixtures();
    void ResetPeople(bool bLobby);
    void ResetObjects();
    void Attach(ADoubleTakePlayerController* Controller);
    void Detach(ADoubleTakePlayerController* Controller);
    void Possess(FDTPerson& Person);
    void Lobby(ADoubleTakePlayerController* PC, EDTLobby Request, int32 Arg);
    void Occupancy();
    void Countdown();
    void BeginRound();
    void EndRound(bool bWin, const FString& Why);
    void Tick(float Delta);
    void Flush(bool bForce = false);
    void UpdateObjective(FDTPerson& P);
    void RunEvents();
    void Event(EDTEvent Kind, const FString& Caption, float Length);
    void Speak(FDTPerson& P, const FString& Line, float Range = 440.f);
    void Step(float Dt);
    void Crowd();
    void Agent(FDTPerson& P, float Dt);
    void GuardBot(FDTPerson& P, float Dt);
    void GuestBot(FDTPerson& P, float Dt);
    bool Walk(FDTPerson& P, FVector Goal, float Dt, float Speed, float Radius = 30.f, FVector Face = FVector::ZeroVector);
    void Face(FDTPerson& P, FVector Point, float Dt);
    void Observe(FDTPerson& P, const FString& Incident, float Weight, float Range = 770.f);
    void AddMemory(FDTPerson& Observer, FDTPerson& P, const FString& Incident, float Weight);
    void Inspect(FDTPerson& Guard, FDTPerson& P);
    void Ask(FDTPerson& Guard, FDTPerson& P);
    void Answer(FDTPerson& P, int32 Choice);
    bool Accuse(FDTPerson& Guard, FDTPerson& P);
    void Release(FDTPerson& P, bool bAtStern);
    void Escort(FDTPerson& P, float Dt);
    void Teach(FDTPerson& P, const FDTIdentity& Who);
    void Blend(FDTPerson& P, int32 Reason);
    void EquipCover(FDTPerson& P, int32 Route);
    bool ShowCard(FDTPerson& P, FDTPerson& To);
    void Radio(FDTPerson& P);
    void Respond(FDTPerson& P, int32 Choice);
    void Issue(FDTPerson& P, EDTAction Action, AActor* Target, int32 Param, int32 Revision, FVector Direction);
    bool Hold(FDTPerson& P, EDTAction Action, AActor* Target, float Length, const FString& Label, FVector Direction);
    void Cancel(FDTPerson& P, bool bAll = false);
    void CheckHold(FDTPerson& P);
    void UseStation(FDTPerson& P, ADTStation* Site, bool bSecondary);
    void Socialize(FDTPerson& P, FDTPerson& Target, bool bSecondary);
    void UseHand(FDTPerson& P, AActor* Target, FVector Direction);
    void Stand(FDTPerson& P);
    bool Stow(FDTPerson& P, FDTBelonging Item, bool bSelect = true);
    bool Add(FDTPerson& P, EDTItem Kind, const FDTIdentity& Who = FDTIdentity{}, bool bSelect = true);
    void Select(FDTPerson& P, int32 Index);
    void Remove(FDTPerson& P, int32 Index);
    bool Drop(FDTPerson& P, bool bPlace, FVector Direction);
    void Offer(FDTPerson& P, FDTPerson& To);
    void CloseTable(FDTPerson& P);
    bool HasItem(const FDTPerson& P, EDTItem Kind) const;
    FDTBelonging Stock(EDTItem Kind, FDTIdentity Card = FDTIdentity{});
    bool Visible(const FDTPerson& P, const FDTPerson& Other, float Range, float Dot) const;
    FDTPerson* ById(int32 Id);
    FDTPerson* ByController(ADoubleTakePlayerController* PC);
    FDTPerson* ByActor(AActor* Actor);
    ADTStation* Station(EDTStation Kind, int32 Which = 0) const;
    FDTScore& Score() const { return GS->Score; }
    void Evaluate();
    FDTIdentity Alias(bool bCrew, int32 Salt) const;
};
