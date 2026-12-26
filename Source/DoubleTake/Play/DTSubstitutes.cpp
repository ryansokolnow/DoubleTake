#include "Play/DTParty.h"
#include "DoubleTake.h"
#include "Scenery/DeckPlan.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
    FVector LookAt(const FDTPerson& P,AActor* Site)
    {
        const auto* S=Cast<ADTStation>(Site);
        const FVector Aim=S?S->Aim():Site->GetActorLocation()+FVector(0,0,35);
        return (Aim-P.Body()->GetPawnViewLocation()).GetSafeNormal();
    }
}

void FDTParty::GuardBot(FDTPerson& G,float Dt)
{
    auto* Body=G.Body();
    if (auto* EscortTarget=ById(G.Escorting))
    {
        Walk(G,EscortTarget->Feet(),Dt,203,124,EscortTarget->Feet());
        return;
    }
    if (G.Info.BusyUntil>Now)
    {
        Walk(G,Spots[15],Dt,114,65);
        G.Mark=-1; G.Stage=0; return;
    }
    auto* Target=ById(G.Mark);
    if (Elapsed>=G.ThinkAt)
    {
        G.ThinkAt=Elapsed+Rng.FRandRange(.35f,.62f);
        // Choose a subject by line of sight, attire, timing, observed acts and radio
        // testimony. Do not inspect seat number, possession, hidden role or inventory.
        float Highest=Target?36.f:1.f;
        FDTPerson* Pick=nullptr;
        const float Reach=Score().bLights?1000.f:605.f;
        for (auto& Other:People)
        {
            if (&Other==&G || Other.Body()->Outfit==EDTOutfit::Security || Other.Body()->bRestrained ||
                Other.Immunity>Now || &Other==Target || !Visible(G,Other,Reach,.04f)) continue;
            const FDTMemory* M=G.Memory.Find(Other.Id);
            const float Risk=M?M->Concern:0;
            const float Dist=FVector::Dist(Other.Feet(),G.Feet());
            float Interest=Risk;
            if (M && Now-M->Checked<20 && !M->bDoubt && Risk<40) continue;
            if (Other.Feet().X>1370 && Other.Feet().X<1920 && FMath::Abs(Other.Feet().Y)<200) Interest+=20;
            if (Other.Body()->Carry==EDTItem::Invitation) Interest+=10;
            if (Other.Body()->GetVelocity().Size2D()>225) Interest+=12;
            if (Dist<470 && Elapsed>=G.Reconsider) Interest+=Rng.FRandRange(3,21);
            Interest-=Dist*.013f;
            if (Interest>Highest) {Highest=Interest;Pick=&Other;}
        }
        if (Pick && (!Target || G.Stage<2))
        {
            Target=Pick;
            G.Mark=Pick->Id;
            G.Stage=1;
            G.OutOfSight=0;
            G.Attention=Elapsed+10;
        }
        if (G.Reconsider<=Elapsed) G.Reconsider=Elapsed+Rng.FRandRange(3.f,6.2f);
    }
    if (Target)
    {
        auto& M=G.Memory.FindOrAdd(Target->Id);
        bool bVisible=Visible(G,*Target,1050,-.2f);
        if (bVisible) {M.Position=Target->Feet();G.OutOfSight=0;}
        else G.OutOfSight+=Dt;
        if (Target->Body()->bRestrained || Target->Immunity>Now || G.OutOfSight>2.1f || Elapsed>G.Attention)
        {
            G.Stage=0;G.Mark=-1;G.Reconsider=Elapsed+2;return;
        }
        if (!Walk(G,M.Position,Dt,M.bDoubt || M.Concern>31?262:198,144,M.Position) || !bVisible) return;
        FVector Aim=LookAt(G,Target->Body());
        if (!DTInteraction::Valid(Body,Target->Body(),Aim,7)) return;
        if (G.Stage<2)
        {
            Inspect(G,*Target);
            G.Stage=2;
            G.Wait=Elapsed+Rng.FRandRange(.6f,1.25f);
            return;
        }
        if (G.Stage==2 && (M.bDoubt || Rng.FRand()<.41f))
        {
            Ask(G,*Target);
            G.Stage=3;
            G.Wait=Elapsed+(Target->Info.Challenge==2?2.85f:1.3f);
            G.Attention+=2;
            return;
        }
        if (Target->Info.Challenge==2 && Target->ChallengedBy==G.Id && Now<Target->Info.ReplyBy) return;
        if (Now-M.Checked<15 && ((M.bDoubt && M.Concern>=32) || M.Concern>71))
        {
            // Same timed, range-checked order as a human. Running away breaks the hold.
            if (Hold(G,EDTAction::Detain,Target->Body(),1.05f,TEXT("Ordering an escort"),Aim))
            {
                if (M.bDoubt && Now-G.LastRadio>8) Radio(G);
                G.Stage=4;
            }
        }
        G.Mark=-1;
        G.Stage=0;
        G.Reconsider=Elapsed+4;
        G.Wait=Elapsed+1.5f;
        return;
    }
    if (G.TargetUntil<Elapsed || G.Recovery>2 || FVector::Dist(G.Roam,G.Feet())<61)
    {
        constexpr int32 Aft[]={6,9,15,16,20,35,38,42,45,24,64,18};
        constexpr int32 Forward[]={22,25,27,44,24,26,66,65,15,24,64,23};
        G.Roam=Spots[G.Seat==2?Aft[Rng.RandRange(0,UE_ARRAY_COUNT(Aft)-1)]:Forward[Rng.RandRange(0,UE_ARRAY_COUNT(Forward)-1)]];
        float Top=16;
        for (const auto& Pair:G.Memory)
        {
            auto& Clue=Pair.Value;
            if (Now-Clue.Seen<12 && Now-Clue.Checked>12 && Clue.Concern>Top && FVector::Dist(Clue.Position,G.Feet())>185)
            {
                G.Roam=Clue.Position; Top=Clue.Concern;
            }
        }
        G.TargetUntil=Elapsed+Rng.FRandRange(9,14);
        G.Recovery=0;
    }
    Walk(G,G.Roam,Dt,148,48);
}

void FDTParty::GuestBot(FDTPerson& P,float Dt)
{
    auto& I=P.Info;
    auto* B=P.Body();
    auto Visit=[&](EDTStation Kind,int32 Index=0)
    {
        auto* S=Station(Kind,Index);
        if (!S) return false;
        const FVector Goal=S->Approach(108);
        const float Speed=Score().Deadline-Now<39?299.f:173.f;
        const bool bThere=Walk(P,Goal,Dt,Speed,31,S->GetActorLocation());
        if (!bThere && FVector::Dist(Goal,P.Feet())>77) return false;
        FVector Aim=LookAt(P,S);
        if (!DTInteraction::Valid(B,S,Aim)) return false;
        Issue(P,EDTAction::Primary,S,0,S->State.Revision,Aim);
        P.Wait=Elapsed+1.1f;
        return true;
    };
    auto& Mate=People[P.Seat^1];
    if (Mate.Info.bEscorted && (I.bArrived || FVector::Dist(P.Feet(),Mate.Feet())<810))
    {
        if (Walk(P,Mate.Feet(),Dt,296,115,Mate.Feet()))
        {
            const FVector Ray=LookAt(P,Mate.Body());
            if (DTInteraction::Valid(B,Mate.Body(),Ray))
                Issue(P,EDTAction::Primary,Mate.Body(),0,Mate.Id,Ray);
        }
        return;
    }
    if (I.bArrived)
    {
        if (Walk(P,Spots[25+(P.Id%5)],Dt,108,45,Mate.Feet()) && Now-P.LastRadio>36) Radio(P);
        return;
    }
    if (P.Recovery>3.2f)
    {
        P.Recovery=0;P.Route=(P.Route+1)%4;P.Patron=-1;P.Visited=0;
        if (!I.bCleared) P.Stage=0;
    }
    if (I.Cover.Name.IsEmpty())
    {
        P.Stage=0;
        P.Visited=0;
        P.Patron=-1;
        Visit((P.Route==1 || P.Route==3)?EDTStation::CrewPass:EDTStation::GuestPass);
        return;
    }
    if (!I.bCleared)
    {
        if (P.CoverRoute==2)
        {
            if (!HasItem(P,EDTItem::Tray))
            {
                auto* Counter=Station(EDTStation::Bar);
                if (Counter && Walk(P,Counter->Approach(),Dt,149,55,Counter->Aim()))
                    Issue(P,EDTAction::Secondary,Counter,0,Counter->State.Revision,LookAt(P,Counter));
                return;
            }
            if (I.InHand()!=EDTItem::Tray) Select(P,I.Inventory.IndexOfByPredicate([](const auto& Item){return Item.Kind==EDTItem::Tray;}));
            if (P.Route==3 && !P.Visited)
            {
                if (Visit(EDTStation::Clue)) P.Visited=1;
                return;
            }
            Visit(EDTStation::Service);
            return;
        }
        if (P.Route==2 && Score().Music)
        {
            if (Walk(P,Spots[10],Dt,158,36,Spots[1]) && B->Gesture!=EDTGesture::Dance)
                Issue(P,EDTAction::Dance,nullptr,0,-1,B->GetActorForwardVector());
            return;
        }
        auto* Other=ById(P.Patron);
        if (!Other || Elapsed>P.Reconsider || Other->Info.bEscorted || P.Friends.Contains(Other->Id))
        {
            P.Patron=-1;
            float Dist=1.e7f;
            for (auto& Who:People)
            {
                if (!Who.Ambient() || !Who.Free() || P.Friends.Contains(Who.Id) || Who.Body()->Outfit==EDTOutfit::Security ||
                    Who.TrueCard.Occupation==TEXT("Bartender") || Who.Body()->Outfit==EDTOutfit::Chef || Who.Feet().Z>225) continue;
                float Travel=FVector::Dist(P.Feet(),Who.Feet());
                if (Who.Body()->Outfit!=EDTOutfit::Guest) Travel+=460;
                if (Travel<Dist) {Dist=Travel;P.Patron=Who.Id;}
            }
            P.Reconsider=Elapsed+9;
            Other=ById(P.Patron);
        }
        if (!Other) {P.Route=2;return;}
        if (Walk(P,Other->Feet(),Dt,169,127,Other->Feet()))
        {
            FVector Ray=LookAt(P,Other->Body());
            if (DTInteraction::Valid(B,Other->Body(),Ray))
            {
                const bool bGossip=P.Friends.Num()==1 && Rng.FRand()<.62f;
                Select(P,-1);
                Issue(P,bGossip?EDTAction::Secondary:EDTAction::Primary,Other->Body(),0,Other->Id,Ray);
                P.Wait=Elapsed+Rng.FRandRange(2,4.1f);
                P.Patron=-1;
            }
            else if (Elapsed>P.Reconsider-3.f) {P.Route=2;P.Patron=-1;}
        }
        return;
    }
    if (P.Stage==0)
    {
        Select(P,-1);
        P.Stage=1;
        P.Wait=Elapsed+Rng.FRandRange(3.5f,7.3f);
        P.TargetUntil=Elapsed+20;
        if (Mate.Human()) Radio(P);
        return;
    }
    if (P.Stage==1)
    {
        constexpr int32 Waypoints[]={38,20,41,44};
        if (Elapsed>P.TargetUntil || Walk(P,Spots[Waypoints[P.Route]],Dt,168,99))
        {
            P.Stage=2;
            P.Wait=Elapsed+Rng.FRandRange(1.9f,4.8f);
            P.TargetUntil=Elapsed+23;
            P.Roam=Spots[Rng.RandRange(0,1)?Rng.RandRange(22,25):Rng.RandRange(64,65)];
        }
        return;
    }
    if (P.Stage==2 && Score().Deadline-Now>40)
    {
        // Mingle on the terrace before approaching the book. This also lets a
        // guard observe a stranger before the short window at the ledger.
        if (Walk(P,P.Roam,Dt,129,67,Spots[26]) || Elapsed>P.TargetUntil)
        {
            P.Stage=3;
            P.Wait=Elapsed+Rng.FRandRange(6.f,13.f);
            P.Pose(EDTGesture::Wave,Now+2);
            for (auto& Visitor:People)
            {
                if (Visitor.Ambient() && Visitor.Free() && Visible(P,Visitor,180,.04f))
                {
                    Socialize(P,Visitor,false);
                    break;
                }
            }
        }
        return;
    }
    Visit(EDTStation::VIP);
}
