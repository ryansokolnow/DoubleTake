#include "Play/DTParty.h"
#include "DoubleTake.h"
#include "Scenery/DeckPlan.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

bool FDTParty::Visible(const FDTPerson& P, const FDTPerson& Other, float Range, float Dot) const
{
    if (&Other==&P || !P.Pawn.IsValid() || !Other.Pawn.IsValid()) return false;
    const FVector Eye=P.Body()->GetPawnViewLocation();
    const FVector To=Other.Body()->GetPawnViewLocation()-FVector(0,0,15);
    if (FVector::DistSquared(Eye,To)>FMath::Square(Range)) return false;
    if (Dot> -1 && FVector::DotProduct(P.Body()->GetControlRotation().Vector(),(To-Eye).GetSafeNormal()) < Dot) return false;
    return DTInteraction::Clear(World,Eye,To,P.Body(),Other.Body());
}

void FDTParty::Speak(FDTPerson& P,const FString& Line,float Range)
{
    if (Line.IsEmpty()) return;
    P.LastRemark=Now;
    bool bNear=false;
    for (auto& Other:People)
        if (Other.Human() && Visible(Other,P,Range,-1.1f))
        {
            Other.Player->ClientNearby(Line);
            bNear=true;
        }
    if (bNear && Now-P.LastSound>1.6f)
    {
        GS->Sound(EDTNoise::Chat,P.Body()->GetPawnViewLocation(),.55f);
        P.LastSound=Now;
    }
}

void FDTParty::AddMemory(FDTPerson& Watch, FDTPerson& Who, const FString& Incident, float Weight)
{
    FDTMemory& M=Watch.Memory.FindOrAdd(Who.Id);
    M.Concern=FMath::Clamp(M.Concern+Weight,0.f,100.f);
    M.Seen=Now;
    M.Position=Who.Feet();
    M.Incident=Incident;
    M.Until=Now+18;
    if (Watch.Guard() && (Weight>=18 || M.Concern>=36))
    {
        Watch.Info.Lead=Who.Body()->Describe()+TEXT("  /  ")+Incident+TEXT(" at the ")+DT::Zone(M.Position);
        Watch.Info.FocusId=Who.Id;
        Watch.Info.FocusUntil=M.Until;
        Watch.Info.FocusNote=Incident;
    }
}

void FDTParty::Observe(FDTPerson& P,const FString& Incident,float Weight,float Range)
{
    if (P.Body()->Outfit==EDTOutfit::Security || Incident.IsEmpty()) return;
    P.LastSuspicion=Now;
    bool bReported=false;
    const float Factor=Score().bLights?1.f:.58f;
    for (auto& W:People)
    {
        if (W.Info.bEscorted || W.Imposter() || !Visible(W,P,Range*Factor,.03f)) continue;
        if (W.Guard()) { AddMemory(W,P,Incident,Weight); continue; }
        if (!W.Ambient()) continue;
        Mind->Witness(W.Id,P.Id,Incident,Elapsed);
        const bool bEmployee=W.Body()->Outfit!=EDTOutfit::Guest;
        if (bReported || !bEmployee || Now-W.LastCallout<17 || Weight<18) continue;
        bReported=true;
        W.LastCallout=Now;
        W.Pose(EDTGesture::Radio,Now+1.65f);
        FString Report=W.TrueCard.Occupation+TEXT("  /  ")+P.Body()->Describe()+TEXT(" ")+Incident+TEXT(" at the ")+DT::Zone(P.Feet())+TEXT(".");
        for (auto& G:People)
        {
            if (G.Guard()) AddMemory(G,P,Incident,Weight*.68f);
            if ((G.Guard() || G.Imposter()) && HasItem(G,EDTItem::Radio))
            {
                G.Info.Report=Report;
                G.Info.ReportUntil=Now+6;
                G.Tell(Report,EDTNoise::Radio,4.f);
            }
        }
    }
}

void FDTParty::Inspect(FDTPerson& G,FDTPerson& P)
{
    if (!G.Guard() || P.Info.bEscorted || G.Info.BusyUntil>Now || !Visible(G,P,DT::Reach+36,-1.1f)) return;
    auto& I=G.Info;
    auto& M=G.Memory.FindOrAdd(P.Id);
    if (Now-M.Checked<1.1f) return;
    const auto Card=P.Ambient()?P.TrueCard:P.Info.Cover;
    if (P.Body()->Outfit==EDTOutfit::Security && Card.Name.IsEmpty())
    {
        G.Tell(TEXT("On duty. Show your partner a radio report instead."),EDTNoise::Card);
        return;
    }
    M.Checked=M.Seen=Now;
    M.Shown=I.Card=Card;
    M.Position=P.Feet();
    ++M.Checks;
    I.CardTarget=P.Id;
    I.CardExpiry=Now+21;
    G.Pose(EDTGesture::Check,Now+1.35f);
    P.Pose(EDTGesture::Check,Now+1.45f);
    if (P.Ambient())
    {
        Mind->Talk(P.Id,G.Id,EDTChat::ID,Elapsed);
        P.Body()->Carry=EDTItem::Invitation;
    }
    else
    {
        P.Tell(TEXT("Security requested your invitation."),EDTNoise::Card,3);
        if (HasItem(P,EDTItem::Invitation)) {P.Body()->Carry=EDTItem::Invitation;P.ConsumeUntil=Now+1.45f;}
    }
    I.LastReply=Card.Name.IsEmpty()?TEXT("I left it on the tender."):M.Checks>1?TEXT("Again? You just saw it."):TEXT("Here you are.");
    GS->Sound(EDTNoise::Card,G.Body()->GetPawnViewLocation(),.75f);
    // A substitute guard compares only the card shown, the clothing and its own book.
    const auto* Entry=I.Manifest.FindByPredicate([&Card](const FDTIdentity& C){return C.Name==Card.Name;});
    const bool bMatch=Entry && Entry->Serial==Card.Serial && Entry->Sponsor==Card.Sponsor;
    M.bDoubt=!bMatch || (Entry && Entry->Outfit!=P.Body()->Outfit);
    if (M.bDoubt) AddMemory(G,P,!bMatch?TEXT("presented inconsistent papers"):TEXT("wore the wrong uniform"),!bMatch?48:32);
    else M.Concern*=.55f;
    // A copied invitation can still be noticed if the same guard has just
    // taken down another person's name and serial. The guard can be wrong.
    if (bMatch)
    {
        for (const auto& Pair:G.Memory) if (Pair.Key!=P.Id && Pair.Value.Shown.Serial==Card.Serial && Now-Pair.Value.Checked<55)
        {
            M.bDoubt=true;
            AddMemory(G,P,TEXT("shared a pass number"),46);
            break;
        }
    }
    I.Lead=P.Body()->Describe()+TEXT(" at the ")+DT::Zone(P.Feet())+TEXT("  /  ")+(Card.Name.IsEmpty()?TEXT("no invitation"):Card.Serial);
    if (M.Checks>=3) G.Tell(TEXT("This guest has already been checked twice."),EDTNoise::Tick);
}

void FDTParty::Ask(FDTPerson& G,FDTPerson& P)
{
    if (!G.Guard() || !Visible(G,P,DT::Reach+36,-1.1f) || P.Info.bEscorted || G.Info.BusyUntil>Now) return;
    auto& M=G.Memory.FindOrAdd(P.Id);
    if (Now-M.Asked<2.4f) {G.Tell(TEXT("Give them a moment."));return;}
    M.Asked=Now;
    G.Pose(EDTGesture::Talk,Now+1.65f);
    P.Pose(EDTGesture::Talk,Now+1.95f);
    if (P.Ambient())
    {
        const FString Line=Mind->Talk(P.Id,G.Id,EDTChat::Question,Elapsed);
        Speak(P,Line);
        G.Info.LastReply=Line;
        G.Info.CardExpiry=G.Info.CardTarget==P.Id?Now+15:0;
        G.Tell(Line,EDTNoise::Chat,4.5f);
        return;
    }
    if (P.Guard()) { Radio(G);return; }
    if (P.Info.Challenge || P.Info.bSeated || P.Info.Game>=0 || P.Hold.Active())
    {
        G.Tell(TEXT("Just a moment. My hands are full."),EDTNoise::Chat); return;
    }
    P.ChallengedBy=G.Id;
    P.Info.Challenge=2;
    P.Info.Ticket=TEXT("Security   /   Who invited you?");
    P.Info.ReplyBy=Now+6.5f;
    G.Tell(TEXT("Who invited you?"),EDTNoise::Chat,2.3f);
    if (P.Human()) P.Tell(P.Info.Ticket,EDTNoise::Chat);
    else
    {
        Answer(P,!P.Info.Cover.Name.IsEmpty() && Rng.FRand()>.15f?1:2);
        if (Rng.FRand()<.72f) P.Wait=FMath::Max(P.Wait,Elapsed+Rng.FRandRange(2.1f,4.6f));
    }
}

void FDTParty::Answer(FDTPerson& P,int32 Choice)
{
    if (P.Info.Challenge!=2) return;
    auto* G=ById(P.ChallengedBy);
    P.ChallengedBy=-1;
    P.Info.Challenge=0;
    P.Info.ReplyBy=0;
    P.Info.Ticket.Reset();
    if (!G) return;
    const bool bNear=Visible(*G,P,440,-1.f);
    FString Reply;
    if (!bNear || Choice<1 || Choice>2) Reply=TEXT("I'd rather not say.");
    else if (Choice==2) Reply=TEXT("I'm with the captain. Ask him yourself.");
    else if (P.Info.Cover.Sponsor.IsEmpty()) Reply=TEXT("I'm here with a friend from the marina.");
    else Reply=FString::Printf(TEXT("I'm with %s. My pass ends in %s."),*P.Info.Cover.Sponsor,*P.Info.Cover.Serial.Right(2));
    if (Choice!=1 || !bNear || P.Info.Cover.Name.IsEmpty()) AddMemory(*G,P,TEXT("avoided a question"),16);
    if (bNear)
    {
        Speak(P,Reply);
        P.Pose(EDTGesture::Talk,Now+1.45f);
        G->Tell(Reply,EDTNoise::Chat,4.f);
        G->Info.LastReply=Reply;
        G->Info.CardExpiry=G->Info.CardTarget==P.Id?Now+15:0;
    }
}

bool FDTParty::ShowCard(FDTPerson& P,FDTPerson& To)
{
    const auto& C=P.Info.Cover;
    if (C.Name.IsEmpty()) {P.Tell(TEXT("You have no invitation to show."),EDTNoise::Card);return false;}
    if (!Visible(P,To,DT::Reach+36,-1.1f)) return false;
    P.Pose(EDTGesture::Check,Now+1.68f);
    P.Body()->Carry=EDTItem::Invitation;
    P.ConsumeUntil=Now+1.68f;
    if (To.Guard()) Inspect(To,P);
    else
    {
        To.Tell(C.Name+TEXT("  /  ")+C.Serial+TEXT("  /  ")+C.Sponsor,EDTNoise::Card,4);
        if (To.Ambient())
        {
            if (To.TrueCard.Name==C.Name)
            {
                Speak(To,TEXT("That's my invitation! Where did you get it?"));
                Observe(P,TEXT("used someone else's name"),58);
            }
            else Speak(To,Mind->Talk(To.Id,P.Id,EDTChat::Greet,Elapsed));
        }
    }
    P.Tell(TEXT("Showed the invitation for ")+C.Name+TEXT("."),EDTNoise::Card);
    return true;
}

void FDTParty::Socialize(FDTPerson& P,FDTPerson& To,bool Alt)
{
    if (P.Guard()) {if (Alt) Ask(P,To); else Inspect(P,To); return;}
    if (Alt && P.Info.InHand()!=EDTItem::None) {Offer(P,To);return;}
    P.Pose(EDTGesture::Talk,Now+2.1f);
    if (To.Guard()) { ShowCard(P,To);return; }
    if (!To.Ambient())
    {
        To.Tell(TEXT("A guest waves you over."),EDTNoise::Chat);
        P.Tell(TEXT("You join the conversation."),EDTNoise::Chat);
        Speak(P,TEXT("Have you seen the view from the bow?"));
        return;
    }
    P.Next=Now+.78f;
    const bool bServing=To.TrueCard.Occupation==TEXT("Bartender") || To.TrueCard.Outfit==EDTOutfit::Chef;
    if (bServing && !Alt)
    {
        const bool bChef=To.TrueCard.Outfit==EDTOutfit::Chef;
        if (Add(P,bChef?EDTItem::Food:EDTItem::Drink))
        {
            Speak(To,Mind->Talk(To.Id,P.Id,EDTChat::Offer,Elapsed));
            To.Pose(EDTGesture::Serve,Now+1.9f);
            GS->Sound(bChef?EDTNoise::Clack:EDTNoise::Pour,To.Body()->GetActorLocation());
        }
        return;
    }
    To.Pose(EDTGesture::Talk,Now+2.5f);
    const bool bMet=P.Friends.Contains(To.Id);
    Speak(To,Mind->Talk(To.Id,P.Id,Alt || bMet?EDTChat::Gossip:EDTChat::Greet,Elapsed));
    if (Alt || bMet) Teach(P,To.TrueCard);
    P.Friends.Add(To.Id);
    Blend(P,1);
    UpdateObjective(P);
}

void FDTParty::Radio(FDTPerson& P)
{
    if (Now-P.LastRadio<3.f) return;
    if (P.Guard() && !HasItem(P,EDTItem::Radio)) { P.Tell(TEXT("Recover a radio to call your partner."),EDTNoise::Denied);return; }
    P.LastRadio=Now;
    const bool bRadio=HasItem(P,EDTItem::Radio);
    auto& Team=People[P.Seat^1];
    FString Message=TEXT("Partner  /  ")+DT::Zone(P.Feet());
    if (P.Guard() && !P.Info.Lead.IsEmpty()) Message+=TEXT("  /  ")+P.Info.Lead;
    if (P.Imposter()) Message+=P.Info.bArrived?TEXT("  /  I'm in."):P.Info.bCleared?TEXT("  /  Heading for the book."):TEXT("  /  Meet me here.");
    Team.Info.Report=Message;
    Team.Info.ReportUntil=Now+7;
    Team.Tell(Message,bRadio?EDTNoise::Radio:EDTNoise::Chat,5);
    Team.Roam=P.Feet();
    Team.TargetUntil=Elapsed+10;
    if (P.Guard() && P.Info.FocusId>=0 && P.Info.FocusUntil>Now)
    {
        if (const auto* M=P.Memory.Find(P.Info.FocusId))
        {
            auto& Lead=Team.Memory.FindOrAdd(P.Info.FocusId);
            Lead.Concern=FMath::Max(Lead.Concern,M->Concern*.7f);
            Lead.Seen=M->Seen; Lead.Position=M->Position; Lead.Incident=M->Incident;
        }
    }
    if (P.Guard() && bRadio) for (int32 I=0;I<2;++I)
        if (HasItem(People[I],EDTItem::Radio)) People[I].Tell(TEXT("Overheard  /  ")+Message,EDTNoise::Radio,4);
    P.Pose(bRadio?EDTGesture::Radio:EDTGesture::Wave,Now+1.6f);
    if (bRadio) { P.Body()->Carry=EDTItem::Radio; P.ConsumeUntil=Now+1.55f; }
    P.Tell(bRadio?TEXT("Location and report sent to partner."):TEXT("Signalled your location to your partner."),bRadio?EDTNoise::Radio:EDTNoise::Chat);
}

bool FDTParty::Accuse(FDTPerson& G,FDTPerson& P)
{
    const auto* M=G.Memory.Find(P.Id);
    if (!G.Guard() || G.Escorting>=0 || !M || Now-M->Checked>30 || G.Info.BusyUntil>Now || P.Immunity>Now ||
        P.Info.bEscorted || P.Body()->Outfit==EDTOutfit::Security || !Visible(G,P,DT::Reach+35,-1.1f)) return false;
    if (P.Info.bSeated) Stand(P);
    Cancel(P,true);
    P.Info.bEscorted=P.Body()->bRestrained=true;
    P.Body()->Locomotion(P.Human());
    P.EscortUntil=Now+30;
    P.EscortBy=G.Id;
    G.Escorting=P.Id;
    P.Pose(EDTGesture::Escort,P.EscortUntil);
    G.Pose(EDTGesture::Radio,Now+1.8f);
    G.Tell(TEXT("Crew dispatched. Verification takes place at the stern."),EDTNoise::Radio,4);
    if (P.Ambient()) Speak(P,Mind->Talk(P.Id,G.Id,EDTChat::Accuse,Elapsed));
    else
    {
        P.Tell(TEXT("Under escort. Your partner can intervene."),EDTNoise::Denied,4);
        auto& Team=People[P.Seat^1];
        Team.Info.bCanRescue=true;
        Team.Tell(TEXT("Your partner is being led from the ")+DT::Zone(P.Feet())+TEXT(". Hold interact near them to intervene."),EDTNoise::Radio,6);
    }
    UpdateObjective(G);
    UpdateObjective(P);
    P.Body()->ForceNetUpdate();
    Flush(true);
    return true;
}

void FDTParty::Escort(FDTPerson& P,float Dt)
{
    const bool bThere=Walk(P,Nadine::Waiting(),Dt,185,75);
    if (P.Human() && !P.Player->IsLocalController() && P.NextGuidance<Now)
    {
        P.Player->ClientGuide(P.Body()->GetActorLocation(),Score().Round);
        P.NextGuidance=Now+.075f;
    }
    if (bThere || Now>=P.EscortUntil) Release(P,true);
}

void FDTParty::Release(FDTPerson& P,bool bAtStern)
{
    if (!P.Info.bEscorted) return;
    auto* G=ById(P.EscortBy);
    P.Info.bEscorted=P.Body()->bRestrained=false;
    P.EscortBy=-1;
    P.Immunity=Now+(bAtStern?12.f:6.f);
    P.EscortUntil=0;
    P.Pose(EDTGesture::Idle,0);
    if (P.Imposter()) People[P.Seat^1].Info.bCanRescue=false;
    if (G) G->Escorting=-1;
    if (bAtStern)
    {
        P.Body()->Place(Nadine::Waiting()+FVector(0,Rng.RandRange(-60,60),0),0,P.Human());
        if (P.Imposter())
        {
            ++Score().Stops;
            if (P.Info.bArrived) {P.Info.bArrived=false;Score().Guests=FMath::Max(0,Score().Guests-1);}
            P.bStamped=P.Info.bCleared=false;
            P.Friends.Reset(); P.Served.Reset(); P.Captured.Reset();
            P.Info.Conversations=0;
            P.Info.Inventory.Reset(); Select(P,-1);
            P.Info.Cover={}; P.Borrowed={}; P.CoverRoute=0;
            P.Body()->Outfit=EDTOutfit::Guest;
            P.Stage=0; P.Route=Rng.RandRange(0,3); P.Wait=Elapsed+3.2f;
            P.Tell(TEXT("Pass confiscated. Get a new identity at the stern."),EDTNoise::Denied,5);
            Score().Headline=TEXT("Security confirmed an invalid invitation.");
            if (G) G->Tell(TEXT("Confirmed stop. The invitation was invalid."),EDTNoise::Success,4);
        }
        else
        {
            ++Score().Mistakes;
            P.Immunity=Now+48;
            if (G)
            {
                G->Info.BusyUntil=Now+12;
                G->Tell(TEXT("Valid invitation. Stand down for 12 seconds."),EDTNoise::Denied,5);
                if (P.Ambient()) Speak(P,Mind->Talk(P.Id,G->Id,EDTChat::Release,Elapsed));
            }
            Score().Headline=TEXT("Security detained an innocent guest.");
        }
        Score().HeadlineUntil=Now+4;
    }
    else
    {
        P.Body()->Place(P.Feet()-FVector(0,0,2),P.Body()->GetActorRotation().Yaw,P.Human());
        P.Tell(TEXT("You're free. Get clear of the escort."),EDTNoise::Success);
        if (G) G->Tell(TEXT("Escort interrupted."),EDTNoise::Denied);
    }
    for (auto& Watch:People) if (Watch.Guard()) Watch.Memory.Remove(P.Id);
    if (G) UpdateObjective(*G);
    UpdateObjective(P);
    Evaluate();
}
