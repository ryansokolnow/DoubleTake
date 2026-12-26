#include "Play/DTParty.h"
#include "DoubleTake.h"
#include "Scenery/DeckPlan.h"
#include "Network/DTGameInstance.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/CharacterMovementComponent.h"

void FDTPerson::Tell(const FString& Line, EDTNoise Sound, float Duration)
{
    if (Player.IsValid()) Player->ClientMessageDT(Line,Sound,Duration);
}

void FDTPerson::Pose(EDTGesture Gesture, float Until)
{
    PoseUntil = Until;
    if (Pawn.IsValid()) Pawn->Gesture = Gesture;
}

FDTPerson* FDTParty::ById(int32 Id)
{
    return Id >= 0 ? People.FindByPredicate([Id](const FDTPerson& P){ return P.Id == Id; }) : nullptr;
}
FDTPerson* FDTParty::ByController(ADoubleTakePlayerController* PC)
{
    return PC ? People.FindByPredicate([PC](const FDTPerson& P){ return P.Player.Get() == PC; }) : nullptr;
}
FDTPerson* FDTParty::ByActor(AActor* Actor)
{
    return Actor ? People.FindByPredicate([Actor](const FDTPerson& P){ return P.Body() == Actor; }) : nullptr;
}
ADTStation* FDTParty::Station(EDTStation Kind, int32 Which) const
{
    for (const auto& S : Fixtures) if (S.IsValid() && S->Source.Kind == Kind && Which-- == 0) return S.Get();
    return nullptr;
}

void FDTParty::Initialize(UWorld* InWorld)
{
    World = InWorld;
    GS = World->GetGameState<ADTMatch>();
    check(GS);
    Now = GS->Now();
    const auto* GI = World->GetGameInstance<UDTGameInstance>();
    Score().Population = GI ? GI->Options.Population : 18;
    Spots = Nadine::SocialSpots();
    FParse::Value(FCommandLine::Get(),TEXT("DTSeed="),SeedOverride);
    Seed = SeedOverride ? SeedOverride : int32(FDateTime::UtcNow().GetTicks() & 0x3fffffff);
    Rng.Initialize(Seed);
    Mind = MakeShared<FPartyMind>();
    SpawnFixtures();
    Mind->Build(World);
    ResetPeople(true);
    ResetObjects();
    bReadyForPlay = true;
}

void FDTParty::SpawnFixtures()
{
    const auto Plan = Nadine::Fixtures();
    for (int32 Index=0; Index<Plan.Num(); ++Index)
    {
        const auto& F = Plan[Index];
        ADTStation* Site = World->SpawnActor<ADTStation>(F.Location,FRotator(0,F.Yaw,0));
        check(Site);
        EDTItem Kind = EDTItem::None;
        if (F.Kind == EDTStation::Loose) Kind = DT::FromLabel(F.Label);
        if (F.Kind == EDTStation::Drawer) Kind = EDTItem::Invitation;
        if (F.Kind == EDTStation::Cabinet) Kind = EDTItem::Towel;
        if (F.Kind == EDTStation::Fridge) Kind = EDTItem::Bottle;
        Site->Initialize(Index,Stock(Kind));
        Fixtures.Add(Site);
    }
}

void FDTParty::ResetObjects()
{
    for (const auto& Drop : Drops) if (Drop.IsValid()) Drop->Destroy();
    Drops.Reset();
    for (auto& Ptr : Fixtures)
    {
        auto* S = Ptr.Get();
        if (!S) continue;
        auto& State = S->State;
        S->NextUse = 0;
        S->ReservedBy = -1;
        S->ReserveUntil = 0;
        State.bOpen = false;
        State.bTaken = false;
        State.Occupant = -1;
        auto Kind = S->Source.Kind;
        if (Kind == EDTStation::Loose) State.Stock = DT::FromLabel(S->Source.Label);
        if (Kind == EDTStation::Fridge) State.Stock = EDTItem::Bottle;
        if (Kind == EDTStation::Cabinet) State.Stock = EDTItem::Towel;
        if (Kind == EDTStation::Drawer) State.Stock = EDTItem::Invitation;
        S->Contents = Stock(State.Stock, State.Stock == EDTItem::Invitation ? Alias(false,State.Index) : FDTIdentity{});
        S->Changed();
    }
}

void FDTParty::ResetPeople(bool bLobby)
{
    Intent.Reset();
    Book.Reset();
    TArray<int32> Ids;
    const int32 N = Score().Population + 4;
    for (int32 I=N; I<People.Num(); ++I) if (People[I].Pawn.IsValid()) People[I].Body()->Destroy();
    People.SetNum(N);
    TSet<int32> Used;
    for (int32 I=0; I<N; ++I)
    {
        auto& P = People[I];
        auto PC = P.Player;
        auto Body = P.Pawn;
        P = FDTPerson();
        P.Player = PC;
        P.Pawn = Body;
        P.Seat = I < 4 ? I : -1;
        P.Info.Slot = P.Seat;
        do { P.Id = Rng.RandRange(1000,999999); } while (Used.Contains(P.Id));
        Used.Add(P.Id);
        if (I >= 4) Ids.Add(P.Id);
    }
    Mind->Reset(Seed,Ids);
    TArray<int32> Order;
    for (int32 I=0; I<N; ++I) Order.Add(I);
    for (int32 I=N-1; I>0; --I) Order.Swap(I,Rng.RandRange(0,I));
    for (int32 Index : Order)
    {
        auto& P = People[Index];
        FVector Ground = P.Ambient() ? Mind->Start(P.Id) : Nadine::Start(P.Seat);
        float Yaw = P.Ambient() ? Rng.FRandRange(-180,180) : P.Guard() ? 180 : 0;
        if (!P.Pawn.IsValid())
        {
            FActorSpawnParameters Spawn;
            Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            P.Pawn = World->SpawnActor<ADoubleTakeCharacter>(ADoubleTakeCharacter::StaticClass(),Ground+FVector(0,0,95),FRotator(0,Yaw,0),Spawn);
            check(P.Pawn.IsValid());
        }
        auto* B = P.Body();
        B->PartyId = P.Id;
        B->Look = P.Ambient() ? Mind->Look(P.Id) : Rng.RandRange(1, 0x7fffff);
        B->bRestrained = B->bGroundedSeat = false;
        B->Carry = EDTItem::None;
        B->bCanWalk = !bLobby && Score().Phase == EDTPhase::Playing;
        if (P.Ambient())
        {
            P.TrueCard = Mind->Identity(P.Id);
            B->Outfit = P.TrueCard.Outfit;
            if (P.TrueCard.Occupation == TEXT("Bartender")) Yaw = 90;
            if (B->Outfit == EDTOutfit::Performer) Yaw = 0;
            Book.Add(P.TrueCard);
        }
        else
        {
            B->Outfit = P.Guard() ? EDTOutfit::Security : EDTOutfit::Guest;
            P.Roam = Ground;
            P.LastPosition = Ground;
            P.Route = Rng.RandRange(0,3);
            if (P.Guard()) Add(P,EDTItem::Radio,FDTIdentity{},false);
        }
        B->Place(Ground,Yaw,P.Human());
        P.Wait = Rng.FRandRange(1.8f,5.7f);
        P.Reconsider = Rng.FRandRange(2.f,6.f);
        P.ThinkAt = Rng.FRandRange(.25f,1.f);
    }
    Book.Sort([](const auto& A, const auto& B){return A.Name < B.Name;});
    for (int32 I=0; I<4; ++I)
    {
        auto& P = People[I];
        if (P.Guard()) P.Info.Manifest = Book;
        P.Info.PartnerLook = People[I^1].Body()->Look;
        P.Info.Cover = {};
        P.Info.Card = {};
        UpdateObjective(P);
        if (P.Human()) Possess(P);
    }
    LastBrain = LastSchedule = -5;
    Flush(true);
    UE_LOG(LogDoubleTake, Display, TEXT("DT Roster seed=%d attendees=%d manifest=%d"),Seed,People.Num(),Book.Num());
}

void FDTParty::Possess(FDTPerson& P)
{
    if (!P.Human() || !P.Body()) return;
    auto* PC = P.Player.Get();
    if (PC->GetPawn() != P.Body()) PC->Possess(P.Body());
    P.Body()->Locomotion(true);
    PC->Pocket = P.Info;
    PC->SetControlRotation(P.Body()->GetActorRotation());
    PC->ClientSetRotation(P.Body()->GetActorRotation(),true);
    PC->ForceNetUpdate();
}

void FDTParty::Attach(ADoubleTakePlayerController* PC)
{
    if (!PC || ByController(PC)) return;
    int32 Pick = -1;
    for (int32 Slot : {0,2,1,3}) if (!People[Slot].Human() && !People[Slot].Info.bArrived) { Pick = Slot; break; }
    if (Pick < 0) for (int32 Slot : {0,2,1,3}) if (!People[Slot].Human()) { Pick = Slot; break; }
    if (Pick < 0)
    {
        if (AGameModeBase* GM = World->GetAuthGameMode(); GM && GM->GameSession)
            GM->GameSession->KickPlayer(PC,FText::FromString(TEXT("DOUBLETAKE_FULL")));
        return;
    }
    auto& P = People[Pick];
    P.Player = PC;
    Cancel(P,false);
    Possess(P);
    if (Score().Phase == EDTPhase::Countdown)
    {
        Score().Phase = EDTPhase::Lobby;
        Score().Deadline = 0;
    }
    Occupancy();
    UE_LOG(LogDoubleTake,Display,TEXT("DT JOIN slot=%d mask=%d net=%d"),Pick,Score().Occupied,int32(World->GetNetMode()));
}

void FDTParty::Detach(ADoubleTakePlayerController* PC)
{
    auto* P = ByController(PC);
    if (!P) return;
    if (P->Info.bSeated) Stand(*P);
    Cancel(*P,true);
    P->Player.Reset();
    if (PC->GetPawn()) PC->UnPossess();
    if (P->Pawn.IsValid())
    {
        P->Body()->SetOwner(nullptr);
        P->Body()->Locomotion(false);
        P->Body()->Lean = 0;
        P->Body()->SetPace(0);
        P->Body()->bExamining = false;
        P->Body()->ForceNetUpdate();
    }
    P->Wait = Elapsed + 1;
    P->Stage = 0;
    P->Mark = -1;
    P->ThinkAt = 0;
    P->Recovery = 0;
    Score().Ready &= ~(1<<P->Seat);
    Occupancy();
    UE_LOG(LogDoubleTake, Display, TEXT("DT LEAVE slot=%d bot=%d mask=%d"),P->Seat,P->Pawn.IsValid(),Score().Occupied);
}

void FDTParty::Occupancy()
{
    Score().Occupied = 0;
    for (int32 I=0; I<4; ++I)
        if (People[I].Human()) Score().Occupied |= (1<<I);
    Score().Ready &= Score().Occupied;
    GS->ForceNetUpdate();
}

void FDTParty::Lobby(ADoubleTakePlayerController* PC, EDTLobby Request, int32 Arg)
{
    FDTPerson* Current = ByController(PC);
    if (!Current) return;
    auto& S = Score();
    if (S.Phase == EDTPhase::Playing) return;
    const int32 Index = Current->Seat;
    const bool bLeader = PC->IsLocalController() || (World->GetNetMode() == NM_DedicatedServer && Index==0);
    if (Request == EDTLobby::Rematch && S.Phase == EDTPhase::Results)
    {
        S.Phase = EDTPhase::Lobby;
        S.Deadline = 0;
        S.Ready = 0;
        S.Event = EDTEvent::None;
        S.Headline.Reset();
        S.bLights = true;
        S.Music = 1;
        GS->ForceNetUpdate();
        return;
    }
    if (S.Phase == EDTPhase::Results) return;
    if (Request == EDTLobby::Ready)
    {
        S.Ready ^= (1<<Index);
        if (S.Phase == EDTPhase::Countdown && S.Ready != S.Occupied)
        {
            S.Phase = EDTPhase::Lobby;
            S.Deadline = 0;
        }
    }
    if (Request == EDTLobby::Reset && S.Phase == EDTPhase::Countdown && bLeader)
    {
        S.Phase = EDTPhase::Lobby;
        S.Ready = 0;
    }
    if (S.Phase != EDTPhase::Lobby) { GS->ForceNetUpdate(); return; }
    if (Request == EDTLobby::ChangeTeam)
    {
        int32 Slot = Index^2;
        if (People[Slot].Human()) Slot ^= 1;
        if (People[Slot].Human()) Current->Tell(TEXT("That team has two players."),EDTNoise::Denied);
        else
        {
            PC->UnPossess();
            Current->Player.Reset();
            Current->Body()->Locomotion(false);
            People[Slot].Player = PC;
            Possess(People[Slot]);
            S.Ready &= ~((1<<Index) | (1<<Slot));
            Occupancy();
        }
    }
    if (Request == EDTLobby::Population && bLeader) S.Population = FMath::Clamp(Arg,14,36);
    if (Request == EDTLobby::Start && bLeader)
    {
        S.Ready |= (1<<Index);
        if (S.Ready != S.Occupied) Current->Tell(TEXT("Waiting for the other players to ready up."),EDTNoise::Tick);
    }
    if (S.Occupied && S.Ready == S.Occupied) Countdown();
    GS->ForceNetUpdate();
}

void FDTParty::Countdown()
{
    Score().Phase = EDTPhase::Countdown;
    Score().Deadline = Now + 3.f;
    Score().Round++;
    Seed = (Seed + 7919) & 0x3fffffff;
    Rng.Initialize(Seed);
    Score().Guests = Score().Mistakes = Score().Stops = 0;
    Score().Result.Reset();
    Score().Headline.Reset();
    Score().bLights = true;
    Score().Music = 1;
    Score().Event = EDTEvent::None;
    ResetPeople(false);
    ResetObjects();
    Occupancy();
    UE_LOG(LogDoubleTake,Display,TEXT("DT COUNTDOWN round=%d seed=%d occupied=%d"),Score().Round,Seed,Score().Occupied);
}

void FDTParty::BeginRound()
{
    auto& S = Score();
    S.Phase = EDTPhase::Playing;
    S.Began = Now;
    S.Deadline = Now + RoundDuration;
    S.Ready = 0;
    Clock = Elapsed = 0;
    NextPartyEvent = Rng.FRandRange(18,26);
    Events = {EDTEvent::Toast, EDTEvent::Supper, EDTEvent::Blackout, EDTEvent::Photo};
    for (int32 I=Events.Num()-1; I>0; --I) Events.Swap(I,Rng.RandRange(0,I));
    EventCursor = 0;
    EventEnds = NextHorn = NextAnnouncement = 0;
    for (auto& P : People)
    {
        P.Body()->bCanWalk = true;
        P.Body()->Locomotion(P.Human());
        P.Body()->ForceNetUpdate();
        if (P.Human()) P.Tell(P.Info.Objective, EDTNoise::Arrival,5.5f);
    }
    GS->ForceNetUpdate();
    Flush(true);
    UE_LOG(LogDoubleTake,Display,TEXT("DT START round=%d mask=%d deadline=%.2f"),S.Round,S.Occupied,S.Deadline);
}

void FDTParty::EndRound(bool bWin, const FString& Why)
{
    if (Score().Phase != EDTPhase::Playing) return;
    auto& S = Score();
    S.Phase = EDTPhase::Results;
    S.bImpostersWon = bWin;
    S.Result = Why;
    if (bWin) ++S.Victories; else ++S.Defences;
    for (auto& P : People)
    {
        Cancel(P,true);
        P.Body()->bCanWalk = false;
        P.Body()->Locomotion(P.Human());
        if (P.Human()) P.Tell(Why, bWin == P.Imposter() ? EDTNoise::Win : EDTNoise::Loss, 4.f);
    }
    GS->ForceNetUpdate();
    Flush(true);
    UE_LOG(LogDoubleTake,Display,TEXT("DT RESULT round=%d seed=%d winner=%s seconds=%.1f admitted=%d stops=%d errors=%d reason=%s"),
           S.Round,Seed,bWin ? TEXT("Imposters") : TEXT("Security"),Elapsed,S.Guests,S.Stops,S.Mistakes,*Why);
}

void FDTParty::Evaluate()
{
    if (Score().Guests >= 2) EndRound(true,TEXT("Both imposters made the private list."));
    else if (Score().Mistakes >= DT::MistakeLimit) EndRound(true,TEXT("Three innocent guests were accused. Security lost the host's trust."));
    else if (Score().Stops >= DT::StopLimit) EndRound(false,TEXT("Security made two confirmed stops."));
    else if (Now >= Score().Deadline) EndRound(false,TEXT("The guest list closed before both imposters could sign in."));
}

void FDTParty::Flush(bool bForce)
{
    if (!bForce && Now-LastUpdate < .09f) return;
    LastUpdate = Now;
    for (auto& P : People) if (P.Human())
    {
        auto* PC = P.Player.Get();
        if (P.Info.PartnerLook != People[P.Seat^1].Body()->Look) P.Info.PartnerLook = People[P.Seat^1].Body()->Look;
        PC->Pocket = P.Info;
        if (bForce) PC->ForceNetUpdate();
    }
}

void FDTParty::Tick(float Delta)
{
    if (!bReadyForPlay) return;
    Now = GS->Now();
    if (Score().Phase == EDTPhase::Countdown && Now >= Score().Deadline) BeginRound();
    if (Score().Phase == EDTPhase::Playing)
    {
        Elapsed = Now - Score().Began;
        Evaluate();
        Clock = FMath::Min(.4f, Clock + Delta);
        while (Clock >= .05f && Score().Phase == EDTPhase::Playing)
        {
            Step(.05f);
            Clock -= .05f;
        }
    }
    Flush();
}
