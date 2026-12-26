#include "Testing/DTValidation.h"
#include "Play/DTParty.h"
#include "DoubleTake.h"
#include "DoubleTakeGameMode.h"
#include "Props/DTProps.h"
#include "Scenery/DeckPlan.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Network/DTGameInstance.h"
#include "Sound/SoundWave.h"
#include "InputMappingContext.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"

#if !UE_BUILD_SHIPPING
using ESite=EDTStation;
using ECmd=EDTAction;
namespace
{
    FVector PointAt(FDTPerson& A,AActor* Other)
    {
        auto* Fixture=Cast<ADTStation>(Other);
        const FVector Target=Fixture ? Fixture->Aim() : Other->GetActorLocation()+FVector(0,0,38);
        auto Rot=(Target-A.Body()->GetPawnViewLocation()).Rotation();
        A.Body()->SetActorRotation(FRotator(0,Rot.Yaw,0));
        if (A.Human()) A.Player->SetControlRotation(Rot);
        Rot=(Target-A.Body()->GetPawnViewLocation()).Rotation();
        if (A.Human()) A.Player->SetControlRotation(Rot);
        return Rot.Vector();
    }
    bool Approach(FDTParty& P,FDTPerson& A, ADTStation* Site)
    {
        if (!Site) return false;
        const auto& F=Site->Source;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DTReachability),false,A.Body());
        for (double Dist:{115.,86.,144.,169.,60.}) for (double Shift:{0.,24.,-24.,48.,-48.,72.,-72.,90.,-90.,115.,-115.,145.,-145.,180.})
        {
            const FVector Away=FRotator(0,F.Yaw+Shift,0).Vector();
            FVector Ground=FVector(F.Location.X,F.Location.Y,F.Location.Z>=310?310:0)+Away*Dist;
            if (FMath::Abs(Ground.Y)>640 || FMath::Abs(Ground.X)>2600) continue;
            FHitResult Under;
            if (!P.World->LineTraceSingleByChannel(Under,Ground+FVector(0,0,29),Ground-FVector(0,0,14),ECC_Pawn,Q) || Under.ImpactNormal.Z<.79f) continue;
            Ground.Z=Under.ImpactPoint.Z;
            if (P.World->OverlapBlockingTestByChannel(Ground+FVector(0,0,94),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(30,92),Q)) continue;
            A.Body()->Place(Ground,F.Yaw+Shift+180,A.Human());
            const FVector Ray=PointAt(A,Site);
            if (DTInteraction::Trace(A.Body(),A.Body()->GetPawnViewLocation(),Ray).Hit.Get()==Site && DTInteraction::Valid(A.Body(),Site,Ray)) return true;
        }
        return false;
    }
}

void DTInteractionChecks(FDTValidation& Test,FDTParty& P)
{
    auto Check=[&](bool Pass,const FString& Label){Test.Expect(Pass,Label);};
    const TCHAR* Parents[]={TEXT("M_Vertex"),TEXT("M_Teak"),TEXT("M_Glass"),TEXT("M_Mirror"),TEXT("M_Unlit"),TEXT("M_Surface"),TEXT("M_Ocean")};
    for (const auto* Name:Parents)
    {
        const FString Path=FString::Printf(TEXT("/Game/Nadine/%s.%s"),Name,Name);
        Check(LoadObject<UMaterialInterface>(nullptr,*Path)!=nullptr,TEXT("material ")+Path);
    }
    for (const TCHAR* Name:{TEXT("T_Canvas"),TEXT("T_Marble"),TEXT("T_Mirror"),TEXT("T_Ocean_N"),TEXT("T_Teak")})
    {
        const FString Path=FString::Printf(TEXT("/Game/Nadine/Scenery/%s.%s"),Name,Name);
        auto* Texture=LoadObject<UTexture2D>(nullptr,*Path);
        Check(Texture && Texture->GetSizeX()>0 && Texture->GetSizeY()>0,TEXT("texture ")+Path);
    }
    const TCHAR* AudioNames[]={TEXT("Announce"),TEXT("Arrival"),TEXT("Camera"),TEXT("Card"),TEXT("Chat"),TEXT("Clack"),
        TEXT("Denied"),TEXT("Door"),TEXT("Fabric"),TEXT("Glass"),TEXT("Horn"),TEXT("Knock"),TEXT("Latch"),TEXT("Loop_Music1"),
        TEXT("Loop_Music2"),TEXT("Loop_Room"),TEXT("Loop_Sea"),TEXT("Loss"),TEXT("Music"),TEXT("Pour"),TEXT("Radio"),TEXT("Select"),
        TEXT("Step"),TEXT("Success"),TEXT("Tick"),TEXT("Win")};
    for (const TCHAR* Name:AudioNames)
    {
        const FString Path=FString::Printf(TEXT("/Game/Nadine/Audio/%s.%s"),Name,Name);
        auto* Wave=LoadObject<USoundWave>(nullptr,*Path);
        Check(Wave && Wave->Duration>0 && Wave->bLooping==FString(Name).StartsWith(TEXT("Loop_")),TEXT("audio ")+Path);
    }
    auto* PC=P.People[0].Player.Get();
    Check(PC && PC->GetPawn()==P.People[0].Body(),TEXT("local controller has a body"));
    if (!PC) return;
    Check(P.World->GetMapName().EndsWith(TEXT("TheImposters")) && P.World->GetAuthGameMode<ADoubleTakeGameMode>(),TEXT("startup map and native game mode"));
    Check(PC->Bindings.Num()>=36 && PC->Actions,TEXT("Enhanced Input initialized"));
    FString Normal;
    Check(UDTGameInstance::ParseAddress(TEXT("192.168.1.44"),Normal) && Normal==TEXT("192.168.1.44:7777"),TEXT("direct IPv4 normalisation"));
    Check(UDTGameInstance::ParseAddress(TEXT("localhost:7788"),Normal) && Normal==TEXT("127.0.0.1:7788"),TEXT("explicit local port"));
    for (const TCHAR* Bad:{TEXT(""),TEXT("1.2.3.256"),TEXT("1.2.3.4:0"),TEXT("1.2.3.4:65536"),TEXT("127.0.0.1?listen"),TEXT("127.0.0.1/"),TEXT("1..3.4"),TEXT("239.0.0.1")})
        Check(!UDTGameInstance::ParseAddress(Bad,Normal),FString(TEXT("rejected address "))+Bad);
    Check(P.People.Num()==P.Score().Population+4 && P.Fixtures.Num()>=44,TEXT("population and fixtures"));
    P.Lobby(PC,EDTLobby::ChangeTeam,0);
    Check(PC->Pocket.Slot==2 && PC->Pocket.Manifest.Num()==P.Score().Population && P.Score().Occupied==4,TEXT("server switched team and delivered private manifest"));
    P.Lobby(PC,EDTLobby::ChangeTeam,0);
    Check(PC->Pocket.Slot==0 && !PC->Pocket.Manifest.Num() && P.Score().Occupied==1,TEXT("guest privacy after switch"));
    P.Lobby(PC,EDTLobby::Ready,0);
    Check(P.Score().Phase==EDTPhase::Countdown,TEXT("solo readiness starts countdown"));
    P.Lobby(PC,EDTLobby::Ready,0);
    Check(P.Score().Phase==EDTPhase::Lobby,TEXT("cancel countdown"));
    P.bHoldBots=true;
    P.Lobby(PC,EDTLobby::Ready,0);
    P.Now=10;
    P.BeginRound();
    P.NextPartyEvent=1000;
    const FString First=P.Book[0].Serial;
    const int32 Round=P.Score().Round;
    auto& A=P.People[0];auto& B=P.People[1];auto& G=P.People[2];auto& H=P.People[3];
    auto& Civil=P.People[4];
    auto Advance=[&](float Time)
    {
        const int32 N=FMath::CeilToInt(Time*20.f);
        for(int32 J=0;J<N && P.Score().Phase==EDTPhase::Playing;++J)
        {
            P.Now+=.05f;P.Elapsed=P.Now-P.Score().Began;P.Step(.05f);
        }
    };
    auto Use=[&](FDTPerson& Person,AActor* Actor,ECmd Command=ECmd::Primary,int32 Arg=0)
    {
        const FVector Ray=Actor?PointAt(Person,Actor):Person.Body()->GetControlRotation().Vector();
        auto* S=Cast<ADTStation>(Actor);
        auto* Body=Cast<ADoubleTakeCharacter>(Actor);
        int32 Revision=S?S->State.Revision:Body?Body->PartyId:-1;
        if (Person.Human()) Person.Player->ServerAct(Command,Actor,Arg,Revision,P.Score().Round,Ray);
        else P.Issue(Person,Command,Actor,Arg,Revision,Ray);
    };
    auto Clear=[&](FDTPerson& Person)
    {
        P.Cancel(Person,true);
        Person.Info.Inventory.Reset();
        Person.Info.Cover={};
        Person.Info.bCleared=Person.bStamped=false;
        Person.CoverRoute=0;
        P.Select(Person,-1);
        Person.Next=0;
    };
    auto Meet=[&](FDTPerson& One,FDTPerson& Two)
    {
        One.Body()->Place(FVector(-2415,-84,0),90,One.Human());
        Two.Body()->Place(FVector(-2415,54,0),-90,Two.Human());
        Advance(1.45f);
    };
    auto StowAway=[&](FDTPerson& Person)
    {
        Person.Body()->Place(FVector(2270,-60,0),180,Person.Human());
    };
    for(int32 J=0;J<4;++J)
    {
        auto& Actor=P.People[J];
        const FVector At=Actor.Body()->GetActorLocation();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DTInitialCheck),false,Actor.Body());
        Check(!P.World->OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(30,92),Q) &&
             P.World->LineTraceTestByChannel(At,At-FVector(0,0,109),ECC_Pawn,Q),FString::Printf(TEXT("spawn %d clear and supported"),J));
        Check(FMath::Abs(Actor.Body()->GetPawnViewLocation().Z-Actor.Feet().Z-166)<.05,FString::Printf(TEXT("standing eyes %d"),J));
    }
    for(int32 J=1;J<P.People.Num();++J) StowAway(P.People[J]);
    for (auto& F:P.Fixtures)
    {
        auto* S=F.Get();
        Check(S && Approach(P,A,S),FString::Printf(TEXT("unobstructed player aim at site %d / %s"),S->State.Index,*S->Source.Label));
    }
    auto* Desk=P.Station(ESite::GuestPass);
    auto* Crew=P.Station(ESite::CrewPass);
    auto* VIP=P.Station(ESite::VIP);
    A.Body()->Place(Nadine::Start(0),0,true);
    Use(A,Desk);
    Check(!A.Hold.Active(),TEXT("cannot reach desk from spawn"));
    Approach(P,A,Desk);
    PC->ServerAct(ECmd::Primary,Desk,0,Desk->State.Revision,Round-1,PointAt(A,Desk));
    Check(!A.Hold.Active(),TEXT("stale round request ignored"));
    PC->ServerAct(ECmd::Primary,Desk,0,Desk->State.Revision,Round,-PointAt(A,Desk));
    Check(!A.Hold.Active(),TEXT("backward request ignored"));
    Advance(.35f);
    Use(A,Desk);Advance(.2f);
    Check(A.Hold.Active(),TEXT("hold starts at desk"));
    Use(A,nullptr,ECmd::EndHold);Advance(.8f);
    Check(!A.Hold.Active() && A.Info.Cover.Name.IsEmpty(),TEXT("releasing button cancels hold"));
    Use(A,Desk);
    PC->SetControlRotation(FRotator(0,180,0));Advance(.82f);
    Check(!A.Hold.Active() && A.Info.Cover.Name.IsEmpty(),TEXT("looking away cancels hold"));
    Use(A,Desk);Advance(.87f);
    Check(A.CoverRoute==1 && A.Info.InHand()==EDTItem::Invitation,TEXT("borrowed guest ID"));
    auto* Original=P.Book.FindByPredicate([&](const auto& Card){return Card.Name==A.Info.Cover.Name;});
    Check(Original && Original->Serial!=A.Info.Cover.Serial,TEXT("imperfect copy has different serial"));
    Approach(P,A,VIP); Use(A,VIP);Advance(.32f);
    Check(!A.Hold.Active() && !A.Info.bArrived,TEXT("bow refuses unearned access"));
    auto* Clue=P.Station(ESite::Clue);
    Approach(P,A,Clue); Use(A,Clue);Advance(.4f);
    Check(Original && Original->Serial==A.Info.Cover.Serial && A.Info.Clues==1,TEXT("clue improves matching papers"));
    Approach(P,A,P.Station(ESite::Manifest));Use(A,P.Station(ESite::Manifest));Advance(.3f);
    Check(A.Info.Clues==2,TEXT("read staff ledger"));
    auto* Wardrobe=P.Station(ESite::Wardrobe);
    Approach(P,A,Wardrobe);Use(A,Wardrobe);Advance(1);
    Check(A.Body()->Outfit==EDTOutfit::Waiter,TEXT("employee outfit"));
    Use(A,Wardrobe,ECmd::Secondary);Advance(1);
    Check(A.Body()->Outfit==EDTOutfit::Guest,TEXT("guest outfit"));
    auto* Door=P.Station(ESite::Door);
    Approach(P,A,Door);Use(A,Door,ECmd::Secondary);Advance(.65);
    Check(!Door->State.bOpen,TEXT("knock leaves door closed"));
    Use(A,Door);Advance(.6);
    Check(Door->State.bOpen,TEXT("open door"));
    B.Body()->Place(FVector(Door->Source.Location.X,Door->Source.Location.Y,0),90,false);
    Check(!Door->Toggle() && Door->State.bOpen,TEXT("occupied doorway cannot close"));
    StowAway(B);
    Check(Door->Toggle() && !Door->State.bOpen,TEXT("door closes after exit"));
    for (auto Type : {ESite::Cabinet,ESite::Fridge,ESite::Drawer})
    {
        Clear(A);
        auto* S=P.Station(Type);
        Approach(P,A,S);
        const auto Stock=S->State.Stock;
        Use(A,S);Advance(.65f);
        Check(S->State.bOpen,TEXT("open ")+S->Source.Label);
        Use(A,S,ECmd::Secondary);Advance(.65f);
        Check(S->State.Stock==EDTItem::None && A.Info.InHand()==Stock,TEXT("take from ")+S->Source.Label);
        Use(A,S,ECmd::Secondary);Advance(.65f);
        Check(A.Info.Inventory.Num()==1,TEXT("no duplicate from ")+S->Source.Label);
        Use(A,S);Advance(.7f);
        Check(!S->State.bOpen,TEXT("close ")+S->Source.Label);
    }
    Clear(A);Clear(B);
    auto* Chair=P.Station(ESite::Seat);
    Approach(P,A,Chair);
    const auto Start=A.Feet();
    Use(A,Chair);
    Check(A.Info.bSeated && !A.Body()->CanMove() && Chair->State.Occupant==A.Id,TEXT("sit and reserve seat"));
    Check(FMath::Abs(A.Body()->GetPawnViewLocation().Z-A.Feet().Z-119)<1,TEXT("seated camera"));
    P.UseStation(B,Chair,false);
    Check(!B.Info.bSeated,TEXT("second occupant refused"));
    Use(A,nullptr,ECmd::Stand);Advance(.42f);
    Check(A.Body()->CanMove() && !A.Info.bSeated && Chair->State.Occupant<0 && FVector::Dist(Start,A.Feet())<5,TEXT("stand and restore position"));
    auto* Toggle=P.Station(ESite::Switch);
    Approach(P,A,Toggle);Use(A,Toggle);Advance(.4f);
    Check(!P.Score().bLights,TEXT("lighting off"));
    Use(A,Toggle);Advance(.4f);Check(P.Score().bLights,TEXT("lighting on"));
    auto* Decks=P.Station(ESite::Music);
    Approach(P,A,Decks);Use(A,Decks);Advance(.9f);Check(P.Score().Music==2,TEXT("switch song"));
    Use(A,Decks,ECmd::Secondary);Advance(.9f);Check(P.Score().Music==0,TEXT("stop song"));
    Use(A,Decks);Advance(.9f);Check(P.Score().Music==1,TEXT("start song"));
    auto* Loose=P.Station(ESite::Loose,1);
    Approach(P,A,Loose);
    const int32 OldRev=Loose->State.Revision;
    const int32 Serial=Loose->Contents.SerialNumber;
    B.Body()->Place(A.Feet()+FVector(0,54,0),0,false);
    Use(A,Loose);
    P.Issue(B,ECmd::Primary,Loose,0,OldRev,PointAt(B,Loose));
    Check(Loose->State.bTaken && A.Info.Inventory.Num()==1 && !B.Info.Inventory.Num(),TEXT("one winner for concurrent pickup"));
    Meet(A,B);Use(A,B.Body(),ECmd::Offer);Advance(.25f);
    Check(!A.Info.Inventory.Num() && B.Info.Inventory.Num()==1 && B.Info.Inventory[0].SerialNumber==Serial,TEXT("ownership transfer conserves serial"));
    Use(B,A.Body(),ECmd::Offer);Advance(.3f);
    Check(A.Info.Challenge==1,TEXT("human receives offer"));
    Use(A,nullptr,ECmd::Respond,2);
    Check(B.Info.Inventory.Num()==1 && !A.Info.Inventory.Num(),TEXT("declined offer retains item"));
    Advance(.4f);Use(B,A.Body(),ECmd::Offer);StowAway(B);
    Use(A,nullptr,ECmd::Respond,1);Advance(.35f);
    Check(B.Info.Inventory.Num()==1 && !A.Info.Inventory.Num(),TEXT("moved-away offer cannot transfer"));
    Meet(A,B);Use(B,A.Body(),ECmd::Offer);Use(A,nullptr,ECmd::Respond,1);Advance(.4f);
    Check(!B.Info.Inventory.Num() && A.Info.Inventory.Num()==1,TEXT("accepted exchange"));
    StowAway(B);
    const FVector Down=FRotator(-63,0,0).Vector();
    Check(P.Drop(A,true,Down),TEXT("place on clear surface"));
    if (P.Drops.Num())
    {
        auto* Prop=P.Drops.Last().Get();
        Advance(.54f);Use(A,Prop);Advance(.4f);
        Check(A.Info.Inventory.Num()==1 && A.Info.Inventory[0].SerialNumber==Serial,TEXT("placed object recoverable"));
    }
    Check(P.Drop(A,false,FVector::ForwardVector),TEXT("drop held object"));
    Clear(A);
    for (int J=0;J<DT::Capacity;++J) P.Add(A,EDTItem::Drink);
    Check(!P.Add(A,EDTItem::Radio) && A.Info.Inventory.Num()==DT::Capacity,TEXT("inventory capacity"));
    Clear(A);

    auto* Bar=P.Station(ESite::Bar);
    auto* Kitchen=P.Station(ESite::Kitchen);
    Approach(P,A,Bar);Use(A,Bar);Advance(1.28f);
    Check(A.Info.InHand()==EDTItem::Drink,TEXT("order champagne"));
    P.Event(EDTEvent::Toast,TEXT("Raise a glass"),6);
    P.UseHand(A,nullptr,FVector::ForwardVector);
    Check(!P.HasItem(A,EDTItem::Drink) && A.Body()->Carry==EDTItem::Drink,TEXT("consume during toast with hand animation"));
    Advance(1.5f);
    Check(A.Body()->Carry==EDTItem::None,TEXT("glass clears after sip"));
    Approach(P,A,Kitchen);Use(A,Kitchen);Advance(1.45f);
    Check(A.Info.InHand()==EDTItem::Food,TEXT("order food"));
    Meet(A,Civil);Use(A,Civil.Body(),ECmd::Offer);Advance(.4);
    Check(!P.HasItem(A,EDTItem::Food) && A.Served.Contains(Civil.Id),TEXT("deliver food to guest"));
    auto* Tender=P.People.FindByPredicate([](const auto& C){return C.TrueCard.Occupation==TEXT("Bartender");});
    if (Tender)
    {
        StowAway(Civil);Meet(A,*Tender);Use(A,Tender->Body());Advance(1.2f);
        Check(A.Info.InHand()==EDTItem::Drink,TEXT("accept directly from bartender"));
        StowAway(*Tender);
    }
    else Check(false,TEXT("bartender in roster"));
    Clear(A);
    P.Add(A,EDTItem::Bottle);P.UseHand(A,nullptr,FVector::ForwardVector);
    Check(A.Info.InHand()==EDTItem::Drink && !P.HasItem(A,EDTItem::Bottle),TEXT("pour bottle"));
    P.Add(A,EDTItem::Book);const int32 Pages=A.Info.Clues;P.UseHand(A,nullptr,FVector::ForwardVector);
    Check(A.Info.Clues==Pages+1,TEXT("read portable book"));
    P.Add(A,EDTItem::Camera);Meet(A,Civil);Use(A,Civil.Body(),ECmd::UseHeld);Advance(.4f);
    Check(A.Info.Photos==1 && A.Captured.Contains(Civil.Id),TEXT("camera visible subject"));
    Use(A,Civil.Body(),ECmd::UseHeld);Advance(.4f);
    Check(A.Info.Photos==1,TEXT("shutter cooldown"));
    StowAway(Civil);
    auto* Table=P.Station(ESite::Game);
    Approach(P,A,Table);
    Use(A,Table);Advance(.35f);
    Check(A.Info.Game>=2 && Table->State.Occupant==A.Id,TEXT("join higher or lower"));
    P.UseStation(B,Table,false);Check(B.Info.Game<0,TEXT("card table lock"));
    Use(A,Table,ECmd::Guess,A.NextNumber>A.Info.Game?1:0);Advance(.5f);
    Check(A.Info.Game<0 && Table->State.Occupant<0,TEXT("resolve card hand"));
    Use(A,Table);Advance(9.6f);
    Check(A.Info.Game<0 && Table->State.Occupant<0,TEXT("card table timeout"));
    Clear(A);
    auto* Mirror=P.Station(ESite::Mirror);Approach(P,A,Mirror);Use(A,Mirror);Advance(.5f);
    Check(PC->Toast.Contains(TEXT("Reflection")),TEXT("mirror feedback"));
    auto* Intercom=P.Station(ESite::Intercom);Approach(P,A,Intercom);Use(A,Intercom);Advance(.5f);
    Check(P.Score().Event==EDTEvent::Photo,TEXT("intercom announcement"));
    auto* Helm=P.Station(ESite::Helm);Approach(P,A,Helm);P.Add(A,EDTItem::Key);Use(A,Helm);Advance(.5f);
    Check(P.Score().Event==EDTEvent::Blackout && !P.Score().bLights,TEXT("key at helm starts blackout"));
    Advance(12.1f);Check(P.Score().bLights && P.Score().Event==EDTEvent::None,TEXT("lighting recovers"));
    Clear(A);Clear(B);
    Approach(P,A,Desk);Use(A,Desk);Advance(.94f);
    Approach(P,A,Decks);Use(A,nullptr,ECmd::Dance);Check(A.Body()->Gesture==EDTGesture::Dance,TEXT("dance starts in sight of DJ"));Advance(4.5f);
    Check(A.Info.bCleared,TEXT("dancing near DJ earns guest credit"));
    A.bStamped=A.Info.bCleared=false;A.Friends.Reset();
    P.Select(A,-1);
    auto* Friend=P.People.FindByPredicate([](const auto& C){return C.Ambient() && C.TrueCard.Outfit==EDTOutfit::Guest;});
    auto* Friend2=P.People.FindByPredicate([&](const auto& C){return C.Ambient() && C.TrueCard.Outfit==EDTOutfit::Guest && &C!=Friend;});
    if (Friend && Friend2)
    {
        Meet(A,*Friend);Use(A,Friend->Body());Advance(1.05f);
        Check(A.Friends.Num()==1 && !A.Info.bCleared,TEXT("conversation with one guest"));
        Use(A,Friend->Body(),ECmd::Secondary);Advance(1.05f);
        Check(A.Friends.Num()==1 && A.Info.Cover.Name==Friend->TrueCard.Name,TEXT("gossip teaches identity without duplicate credit"));
        StowAway(*Friend); Meet(A,*Friend2);Use(A,Friend2->Body());Advance(1.05f);
        Check(A.Friends.Num()==2 && A.Info.bCleared,TEXT("two unique guests earn clearance"));
        StowAway(*Friend2);
    }
    else Check(false,TEXT("at least two society guests"));
    Approach(P,B,Crew);Use(B,Crew);Advance(.85f);
    Check(B.CoverRoute==2 && B.Info.InHand()==EDTItem::Tray,TEXT("crew ID and tray"));
    auto* Service=P.Station(ESite::Service);
    Approach(P,B,Service);Use(B,Service);Advance(.5f);
    Check(B.Info.bCleared && B.Info.Duties>0,TEXT("crew earns service credit"));
    Meet(G,A);
    Use(G,A.Body(),ECmd::Detain);Advance(1.4f);
    Check(!A.Info.bEscorted && !G.Hold.Active(),TEXT("cannot escort before checking ID"));
    Use(G,A.Body());Advance(.6f);
    Check(G.Info.CardTarget==A.Id && G.Info.Card.Name==A.Info.Cover.Name,TEXT("guard sees only presented invitation"));
    Use(G,A.Body(),ECmd::Secondary);Advance(.4f);
    Check(A.Info.Challenge==2,TEXT("server question delivered"));
    Use(A,nullptr,ECmd::Respond,1);Advance(.5f);
    Check(!A.Info.Challenge && G.Info.LastReply.Contains(A.Info.Cover.Sponsor),TEXT("sponsor answer"));
    P.Radio(G);
    Check(!H.Info.Report.IsEmpty() && H.Info.ReportUntil>P.Now,TEXT("location and lead relayed to guard"));
    Use(G,A.Body(),ECmd::Detain);Advance(1.18f);
    Check(A.Info.bEscorted && G.Escorting==A.Id,TEXT("escort holds and locks"));
    H.Body()->Place(G.Feet()+FVector(100,0,0),90,false);
    Check(!P.Accuse(H,A),TEXT("cannot double-escort a subject"));
    if (A.Info.bEscorted) P.Release(A,false);
    Check(!A.Info.bEscorted && G.Escorting<0 && P.Score().Stops==0,TEXT("intervention stops adjudication"));
    StowAway(H);StowAway(G);
    Approach(P,A,VIP);Use(A,VIP);Advance(.78f);
    A.Body()->Place(Nadine::Start(0),0,true);Advance(2.f);
    Check(!A.Info.bArrived && P.Score().Guests==0,TEXT("leaving ledger cancels signature"));
    Approach(P,A,VIP);Use(A,VIP);Advance(2.65f);
    Check(A.Info.bArrived && P.Score().Guests==1,TEXT("first signature"));
    Use(A,VIP);Advance(.5f);
    Check(P.Score().Guests==1,TEXT("no duplicate signature"));
    StowAway(A);Approach(P,B,VIP);Use(B,VIP);Advance(2.8f);
    Check(P.Score().Phase==EDTPhase::Results && P.Score().bImpostersWon,TEXT("two signatures end round"));
    if (P.Score().Phase!=EDTPhase::Results) P.EndRound(false,TEXT("QA cleanup"));
    P.Lobby(PC,EDTLobby::Rematch,0);
    Check(P.Score().Phase==EDTPhase::Lobby,TEXT("rematch returns to lobby"));
    P.Lobby(PC,EDTLobby::Ready,0);P.BeginRound();
    Check(P.Score().Round>Round && P.Book[0].Serial!=First && !A.Info.bArrived && !A.Info.Inventory.Num() &&
          !P.Drops.Num() && !Loose->State.bTaken && !P.Score().Guests,TEXT("new roster, items restored, score reset"));
    for(int J=1;J<P.People.Num();++J) StowAway(P.People[J]);
    for (int J=0;J<2;++J)
    {
        auto& Imp=P.People[J];
        Meet(G,Imp);Use(G,Imp.Body());Advance(.6f);
        Use(G,Imp.Body(),ECmd::Detain);Advance(3.6f);
        Check(P.Score().Stops==J+1,FString::Printf(TEXT("escort reaches stern %d"),J+1));
        StowAway(Imp);
    }
    Check(P.Score().Phase==EDTPhase::Results && !P.Score().bImpostersWon,TEXT("two confirmed stops win"));
    P.Countdown();P.BeginRound();
    for(int J=0;J<P.People.Num();++J) StowAway(P.People[J]);
    int32 False=0;
    for (int J=4;J<P.People.Num() && False<3;++J)
    {
        auto& Attendee=P.People[J];
        if (Attendee.Body()->Outfit==EDTOutfit::Security) continue;
        Meet(G,Attendee);Use(G,Attendee.Body());Advance(.45f);
        Use(G,Attendee.Body(),ECmd::Secondary);Advance(.55f);
        Check(!G.Info.LastReply.IsEmpty(),TEXT("NPC answers questions"));
        Use(G,Attendee.Body(),ECmd::Detain);Advance(4.f);
        Check(P.Score().Mistakes==++False && G.Info.BusyUntil>P.Now,TEXT("innocent released and guard suspended"));
        StowAway(Attendee);Advance(13.f);
    }
    Check(P.Score().Phase==EDTPhase::Results && P.Score().bImpostersWon,TEXT("three mistakes end round"));
    P.Countdown();P.BeginRound();
    P.Now=P.Score().Deadline;P.Evaluate();
    Check(P.Score().Phase==EDTPhase::Results && !P.Score().bImpostersWon,TEXT("deadline awards security"));
}
#endif
