#include "DoubleTakePlayerController.h"
#include "DoubleTakeGameMode.h"
#include "Play/DTParty.h"
#include "Network/DTGameInstance.h"
#include "DoubleTake.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformMisc.h"
#include "InputKeyEventArgs.h"

#if !UE_BUILD_SHIPPING
namespace DTNetQA
{
    struct FRun
    {
        FString Name;
        FString Addr;
        int32 Step=0;
        int32 Failures=0;
        int32 Checks=0;
        int32 Revision=-1;
        int32 LastTime=-1;
        int32 Look=-1;
        double Start=0,At=0;
        FVector Before=FVector::ZeroVector;
        bool bHost=false;
        bool bLocal=false;
        bool bDone=false;
        bool bFound=false;
        bool bLaunched=false;
        FRun()
        {
            bLocal=FParse::Param(FCommandLine::Get(),TEXT("DTLocalOnly"));
            if (bLocal) FParse::Value(FCommandLine::Get(),TEXT("DTNetCheck="),Name);
            int32 Port=7793;
            FParse::Value(FCommandLine::Get(),TEXT("DTTestPort="),Port);
            Addr=FString::Printf(TEXT("127.0.0.1:%d"),Port);
            bHost=Name==TEXT("Host") || Name==TEXT("Capacity");
            Start=FPlatformTime::Seconds();
        }
        void Check(bool Value,const TCHAR* Why)
        {
            ++Checks;
            if (!Value)
            {
                ++Failures;
                UE_LOG(LogDoubleTake,Error,TEXT("DT NET FAIL %s / %s"),*Name,Why);
            }
            else UE_LOG(LogDoubleTake,Display,TEXT("DT NET pass %s / %s"),*Name,Why);
        }
        void End()
        {
            if (bDone) return;
            bDone=true;
            UE_LOG(LogDoubleTake,Display,TEXT("DT NET COMPLETE role=%s checks=%d failures=%d"),*Name,Checks,Failures);
            FPlatformMisc::RequestExit(false);
        }
        void Next(int32 Number,double Delay=.1)
        {
            Step=Number;At=FPlatformTime::Seconds()+Delay;
            UE_LOG(LogDoubleTake,Display,TEXT("DT NET %s stage=%d"),*Name,Step);
        }
    };
    ADTStation* FindDrink(UWorld* World)
    {
        for (TActorIterator<ADTStation> It(World);It;++It)
            if (It->State.Index==8) return *It;
        return nullptr;
    }
    ADoubleTakeCharacter* FindOther(ADoubleTakePlayerController& PC)
    {
        for (TActorIterator<ADoubleTakeCharacter> It(PC.GetWorld());It;++It)
            if (*It!=PC.Body() && FVector::Dist(It->GetActorLocation(),PC.Body()->GetActorLocation())<225) return *It;
        return nullptr;
    }
    void Act(ADoubleTakePlayerController& PC,AActor* Other,EDTAction Action,int32 Revision,int32 Arg=0)
    {
        auto* S=Cast<ADTStation>(Other);
        auto* Player=Cast<ADoubleTakeCharacter>(Other);
        FVector Pos=S?S->Aim():Other?Other->GetActorLocation()+FVector(0,0,42):PC.Body()->GetPawnViewLocation()+PC.GetControlRotation().Vector();
        auto Aim=(Pos-PC.Body()->GetPawnViewLocation()).GetSafeNormal();
        PC.SetControlRotation(Aim.Rotation());
        PC.ServerAct(Action,Other,Arg,Player?Player->PartyId:Revision,PC.Match()->Score.Round,Aim);
    }
}
void DTNetworkCheck(ADoubleTakePlayerController& PC,float Dt)
{
    using namespace DTNetQA;
    static FRun Q;
    if (Q.Name.IsEmpty() || Q.bDone || !PC.IsLocalController() || !PC.LocalGame()) return;
    const double Time=FPlatformTime::Seconds();
    auto* Game=PC.LocalGame();
    auto* World=PC.GetWorld();
    const auto Mode=World->GetNetMode();
    if (Time-Q.Start>140)
    {
        UE_LOG(LogDoubleTake,Error,TEXT("DT NET timeout name=%s mode=%d stage=%d err=%s"),*Q.Name,int32(Mode),Q.Step,*Game->LastError);
        Q.Check(false,TEXT("session completed in time"));
        Q.End();return;
    }
    if (Q.At>Time) return;
    if (Mode==NM_Standalone)
    {
        if (Q.Name==TEXT("Extra") && Q.bLaunched && !Game->LastError.IsEmpty())
        {
            Q.Check(Game->LastError.Contains(TEXT("four seats")),TEXT("fifth connection refused")); Q.End();return;
        }
        if (Q.bLaunched && !Game->bTravelling && !Game->LastError.IsEmpty())
        {
            UE_LOG(LogDoubleTake,Error,TEXT("DT NET travel failure %s"),*Game->LastError);
            Q.Check(false,TEXT("travel succeeds")); Q.End();return;
        }
        if (Q.bLaunched || Time-Q.Start<.65) return;
        if (Q.bHost)
        {
            Q.bLaunched=true;
            PC.Navigate(EDTPage::Main);
            PC.Choose(1);
            return;
        }
        if (PC.Page!=EDTPage::Join) PC.Navigate(EDTPage::Join);
        if (Q.Name==TEXT("Browse"))
        {
            if (!Game->Discovery || Game->Discovery->Visible().IsEmpty()) return;
            const auto& Session=Game->Discovery->Visible()[0];
            UE_LOG(LogDoubleTake,Display,TEXT("DT NET discovered %s players=%d"),*Session.Address,Session.Occupied);
            Q.Check(Session.Address==Q.Addr && Session.Occupied==1,TEXT("UDP discovery returned host address and seat count"));
            Q.bLaunched=true; PC.Choose(1);return;
        }
        Q.bLaunched=true;PC.Address=Q.Addr;PC.Choose(0);return;
    }
    auto* Match=PC.Match();
    if (!Match || !PC.Body() || PC.Pocket.Slot<0) return;
    auto& S=Match->Score;
    auto* GM=World->GetAuthGameMode<ADoubleTakeGameMode>();
    FDTParty* Party=GM?GM->Party.Get():nullptr;
    if (Q.bHost && !Party) return;
    if (Q.Step==0)
    {
        Q.Check(Q.bHost?Mode==NM_ListenServer:Mode==NM_Client,TEXT("travel and possession"));
        if (Q.bHost)
        {
            Q.Check(PC.Pocket.Manifest.IsEmpty(),TEXT("host imposter has no manifest"));
            UE_LOG(LogDoubleTake,Display,TEXT("DT NET LISTEN address=%s"),*Game->LocalIP);
            Party->bHoldBots=true;
        }
        Q.Next(1,.3);return;
    }
    if (Q.Name==TEXT("Capacity") || Q.Name==TEXT("Seat") || Q.Name==TEXT("Extra"))
    {
        if (Q.Name==TEXT("Extra")) {Q.Check(false,TEXT("fifth client attached"));Q.End();return;}
        if (Q.Step==1 && S.Occupied==15)
        {
            Q.Check(PC.Pocket.Guard()==(PC.Pocket.Manifest.Num()>0),TEXT("private inventory by role"));
            Q.Check(S.Occupied==15,TEXT("four real seats"));
            UE_LOG(LogDoubleTake,Display,TEXT("DT NET FOUR READY slot=%d"),PC.Pocket.Slot);
            Q.Next(2,35);
        }
        else if (Q.Step==2) Q.End();
        return;
    }

    if (Q.Step==1)
    {
        if (Q.bHost)
        {
            if (S.Occupied==3) {Q.Check(true,TEXT("client changed to teammate slot"));Q.Next(2);}
        }
        else if (PC.Pocket.Guard() && S.Occupied==5 && PC.Pocket.Manifest.Num()==S.Population)
        {
            Q.Check(true,TEXT("remote received private manifest and guard seat"));
            PC.Choose(1);
            Q.Next(2,.6);
        }
        return;
    }
    if (Q.Step==2)
    {
        if (Q.bHost)
        {
            if (S.Occupied==9 && S.Ready==8)
            {
                Q.Check(true,TEXT("remote ready after switching back"));
                PC.Choose(0);
                Q.Next(4);
            }
        }
        else if (PC.Pocket.Slot==1 && S.Occupied==3)
        {
            Q.Check(PC.Pocket.Manifest.IsEmpty(),TEXT("manifest removed from imposter"));
            PC.Choose(1);Q.Next(3);
        }
        return;
    }
    if (Q.Step==3)
    {
        if (PC.Pocket.Slot==3 && PC.Pocket.Manifest.Num()==S.Population)
        {
            PC.Choose(0);Q.Next(4);
        }
        return;
    }
    if (Q.Step==4)
    {
        if (S.Phase==EDTPhase::Countdown)
        {
            Q.Check(Match->Remaining()>=0 && Match->Remaining()<=4,TEXT("countdown replicated"));
            Q.Next(5);
        }
        return;
    }
    if (Q.Step==5)
    {
        if (S.Phase!=EDTPhase::Playing) return;
        Q.Check(S.Round==1 && Match->Remaining()>=235 && Match->Remaining()<=241,TEXT("playing and timer"));
        int32 Total=0,Ready=0;
        for (TActorIterator<ADoubleTakeCharacter> It(World);It;++It)
        {
            ++Total;if (It->PartyId>0 && It->Look>0 && It->bCanWalk) ++Ready;
        }
        if (Ready!=S.Population+4 && PC.Now()-S.Began<2) return;
        Q.Check(Total==S.Population+4 && Ready==Total,TEXT("replicated public characters and NPC state"));
        Q.Before=PC.Body()->GetActorLocation();
        if (!Q.bHost) PC.Press(EDTKey::Forward,true);
        else Q.Before=Party->People[3].Body()->GetActorLocation();
        Q.Next(6,Q.bHost?1.75:.72);
        return;
    }
    if (Q.Step==6)
    {
        if (Q.bHost)
        {
            Q.Check(FVector::Dist(Q.Before,Party->People[3].Body()->GetActorLocation())>40,TEXT("remote movement reached server"));
            for (auto& P:Party->People) if (!P.Human()) P.Body()->Place(FVector(2240,230,0),180,false);
            auto* Drink=FindDrink(World);
            if (!Drink) {Q.Check(false,TEXT("drink exists"));Q.End();return;}
            for (int32 Slot:{0,3})
            {
                auto& Player=Party->People[Slot];
                Player.Body()->Place(FVector(-1399+(Slot==0?-58:58),-102,0),-90,true);
                auto Rot=(Drink->Aim()-Player.Body()->GetPawnViewLocation()).Rotation();
                Player.Player->SetControlRotation(Rot);
                Player.Player->ClientSetRotation(Rot,true);
            }
            S.Headline=TEXT("qa-pick");
            S.HeadlineUntil=PC.Now()+2.f;
            Match->ForceNetUpdate();
        }
        else
        {
            PC.Press(EDTKey::Forward,false);
            Q.Check(FVector::Dist(PC.Body()->GetActorLocation(),Q.Before)>40,TEXT("client predicted movement"));
        }
        Q.Next(7);return;
    }
    if (Q.Step==7)
    {
        auto* Drink=FindDrink(World);
        if (S.Headline!=TEXT("qa-pick") || !Drink) return;
        if (Q.Revision<0)
        {
            Q.Revision=Drink->State.Revision;
            Q.Check(!Drink->State.bTaken && Drink->State.Stock==EDTItem::Drink,TEXT("loose drink available"));
        }
        PC.SetControlRotation((Drink->Aim()-PC.Body()->GetPawnViewLocation()).Rotation());
        if (PC.Now()<S.HeadlineUntil) return;
        Act(PC,Drink,EDTAction::Primary,Q.Revision);
        Q.Next(8,Q.bHost?1.6:.82);return;
    }
    if (Q.Step==8)
    {
        auto* Drink=FindDrink(World);
        Q.Check(Drink && Drink->State.bTaken,TEXT("shared pickup disappears"));
        auto* Other=FindOther(PC);
        Q.Check(Other && (PC.Pocket.InHand()==EDTItem::Drink)!=(Other->Carry==EDTItem::Drink),TEXT("exactly one replicated drink"));
        Q.bFound=PC.Pocket.InHand()==EDTItem::Drink;
        if (Q.bHost)
        {
            Q.Check(Party->HasItem(Party->People[0],EDTItem::Drink)!=Party->HasItem(Party->People[3],EDTItem::Drink),TEXT("single inventory winner under contention"));
            auto& A=Party->People[0]; auto& B=Party->People[3];
            A.Body()->Place(FVector(-2410,-75,0),90,true);
            B.Body()->Place(FVector(-2410,75,0),-90,true);
            S.Headline=TEXT("qa-offer");
            Match->ForceNetUpdate();
        }
        Q.Next(9,1.4);return;
    }
    if (Q.Step==9)
    {
        if (S.Headline!=TEXT("qa-offer")) return;
        auto* Other=FindOther(PC);
        if (!Other) return;
        if (Q.bFound)
        {
            Act(PC,Other,EDTAction::Offer,Other->PartyId);
            Q.Next(10,.6);
        }
        else if (PC.Pocket.Challenge==1)
        {
            Q.Check(true,TEXT("cross-connection offer received"));
            Act(PC,nullptr,EDTAction::Respond,-1,1);Q.Next(10,.55);
        }
        return;
    }
    if (Q.Step==10)
    {
        if ((PC.Pocket.InHand()==EDTItem::Drink)==Q.bFound) return;
        Q.Check(true,TEXT("ownership moved to recipient"));
        if (Q.bHost)
        {
            Party->EquipCover(Party->People[0],1);
            Party->Flush(true);
            S.Headline=TEXT("qa-id");
        }
        Q.Next(11,.65);return;
    }
    if (Q.Step==11)
    {
        if (S.Headline!=TEXT("qa-id")) return;
        if (!Q.bHost)
        {
            auto* Other=FindOther(PC);
            if (!Other) return;
            Act(PC,Other,EDTAction::Primary,Other->PartyId);
        }
        Q.Next(12,.42);return;
    }
    if (Q.Step==12)
    {
        if (Q.bHost)
        {
            if (Party->People[3].Info.Card.Name.IsEmpty()) return;
            Q.Check(Party->People[3].Info.Card.Serial==PC.Pocket.Cover.Serial,TEXT("guard inspected correct cover"));
            S.bLights=false;S.Music=2;
            Q.Next(13,1.45);
        }
        else if (PC.Pocket.Card.Name.Len() && S.Music==2 && !S.bLights)
        {
            Q.Check(PC.Pocket.Manifest.ContainsByPredicate([&](const auto& Card){return Card.Name==PC.Pocket.Card.Name;}),TEXT("invitation in private manifest"));
            Q.Check(true,TEXT("lights and music synchronized"));
            Q.Next(13);
        }
        return;
    }
    if (Q.Step==13)
    {
        if (Q.bHost)
        {
            S.Deadline=PC.Now()+.45f;
            Match->ForceNetUpdate();
        }
        Q.Next(14);return;
    }
    if (Q.Step==14)
    {
        if (S.Phase!=EDTPhase::Results || PC.Page!=EDTPage::Result) return;
        Q.Check(!S.bImpostersWon && S.Defences==1 && S.Round==1,TEXT("timeout result replicated"));
        Q.Next(15,Q.bHost?.9:.12);return;
    }
    if (Q.Step==15)
    {
        if (Q.bHost) PC.Choose(0);
        Q.Next(16,.28);return;
    }
    if (Q.Step==16)
    {
        if (S.Phase!=EDTPhase::Lobby || PC.Page!=EDTPage::Lobby) return;
        PC.Choose(0);
        Q.Next(17);return;
    }
    if (Q.Step==17)
    {
        if (S.Round!=2 || S.Phase!=EDTPhase::Playing || PC.Page!=EDTPage::Game) return;
        Q.Check(S.Music==1 && S.bLights && PC.Pocket.Card.Name.IsEmpty() && PC.Pocket.InHand()==EDTItem::None,TEXT("rematch resets state"));
        if (!Q.bHost)
        {
            Q.Check(PC.Pocket.Guard() && PC.Pocket.Manifest.Num()==S.Population,TEXT("new manifest"));
            Q.End();
        }
        else
        {
            Party->bHoldBots=false;
            Q.Before=Party->People[3].Body()->GetActorLocation();
            Q.Look=Party->People[3].Body()->Look;
            Q.Next(18);
        }
        return;
    }
    if (Q.Step==18 && S.Occupied==1)
    {
        auto& Slot=Party->People[3];
        if (Slot.Human() || !Slot.Pawn.IsValid()) {Q.Check(false,TEXT("disconnection leaves a valid pawn"));Q.End();return;}
        if (FVector::Dist(Q.Before,Slot.Body()->GetActorLocation())<68) return;
        Q.Check(Q.Look==Slot.Body()->Look && Slot.Info.Manifest.Num()==S.Population,TEXT("disconnected seat moves under substitute AI with same identity"));
        Q.End();
    }
}
#endif
