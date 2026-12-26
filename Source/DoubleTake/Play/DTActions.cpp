#include "Play/DTParty.h"
#include "DoubleTake.h"
#include "Network/DTGameInstance.h"
#include "Scenery/DeckPlan.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"

void FDTParty::UpdateObjective(FDTPerson& P)
{
    auto& I=P.Info;
    if (P.Ambient()) return;
    if (P.Guard())
    {
        if (P.Escorting>0) I.Objective=TEXT("Escort in progress. Stay close or radio your partner.");
        else if (I.BusyUntil>Now) I.Objective=TEXT("Stand down. Review the guest manifest.");
        else I.Objective=TEXT("Check invitations against the manifest. Confirm two stops.");
        return;
    }
    if (I.bEscorted) I.Objective=TEXT("Under escort. Your partner can intervene before the stern.");
    else if (I.bArrived) I.Objective=TEXT("You're on the private list. Help your partner get in.");
    else if (I.Cover.Name.IsEmpty()) I.Objective=TEXT("Take a guest or crew pass at the two desks on the stern.");
    else if (!I.bCleared && P.CoverRoute==2) I.Objective=TEXT("Serve the tray to a guest or ring a service bell.");
    else if (!I.bCleared) I.Objective=FString::Printf(TEXT("Meet two guests (%d/2), dance near the DJ or win a hand."),FMath::Min(2,P.Friends.Num()));
    else I.Objective=TEXT("Go forward to the private bow. Hold to sign the book.");
}

FDTIdentity FDTParty::Alias(bool bCrew, int32 Salt) const
{
    TArray<const FDTIdentity*> Names;
    for (const auto& Who : Book)
    {
        if ((!bCrew && Who.Outfit==EDTOutfit::Guest) ||
            (bCrew && (Who.Outfit==EDTOutfit::Waiter || Who.Outfit==EDTOutfit::Crew))) Names.Add(&Who);
    }
    if (Names.IsEmpty()) return {};
    FDTIdentity Borrowed = *Names[(uint32(Salt)+uint32(Seed))%Names.Num()];
    // A rushed copy has one incorrect digit. Players can learn authentic details socially.
    if (Borrowed.Serial.Len())
    {
        auto& Last=Borrowed.Serial[Borrowed.Serial.Len()-1];
        Last = TCHAR('0'+(Last-'0'+2+uint32(Salt)%7)%10);
    }
    return Borrowed;
}

void FDTParty::EquipCover(FDTPerson& P, int32 Route)
{
    if (!P.Imposter() || P.Info.bArrived || !P.Free()) return;
    auto& I=P.Info;
    const int32 Pass = I.Inventory.IndexOfByPredicate([](const auto& B){return B.Kind==EDTItem::Invitation;});
    const bool bUseNote=P.Learned.Name.Len() && ((Route==1 && P.Learned.Outfit==EDTOutfit::Guest) ||
        (Route==2 && (P.Learned.Outfit==EDTOutfit::Crew || P.Learned.Outfit==EDTOutfit::Waiter)));
    FDTIdentity AliasCard=bUseNote ? P.Learned : Alias(Route==2,P.Id+P.Bluffs);
    if (AliasCard.Name.IsEmpty()) return;
    if (Pass>=0)
    {
        I.Inventory[Pass]=Stock(EDTItem::Invitation,AliasCard);
        Select(P,Pass);
    }
    else if (!Add(P,EDTItem::Invitation,AliasCard)) return;
    P.Borrowed=AliasCard;
    I.Cover=AliasCard;
    P.CoverRoute=Route;
    P.Body()->Outfit=AliasCard.Outfit;
    P.Pose(EDTGesture::Use,Now+.9f);
    if (Route==2 && !HasItem(P,EDTItem::Tray)) Add(P,EDTItem::Tray);
    else if (Route==2) Select(P,I.Inventory.IndexOfByPredicate([](const auto& B){return B.Kind==EDTItem::Tray;}));
    I.bCleared=P.bStamped;
    I.Note=bUseNote ? TEXT("Copied from your notes.") : TEXT("Check the last digit. Meet guests to improve your cover.");
    UpdateObjective(P);
    P.Tell(I.Cover.Name+TEXT("  /  ")+I.Cover.Serial+TEXT("     ")+I.Objective,EDTNoise::Card,5.f);
    if (P.Bluffs++) Observe(P,TEXT("took a second identity"),44);
}

void FDTParty::Teach(FDTPerson& P, const FDTIdentity& Who)
{
    if (Who.Name.IsEmpty()) return;
    auto& I=P.Info;
    P.Learned=Who;
    I.Note=FString::Printf(TEXT("%s   /   %s   /   %s"),*Who.Name,*Who.Sponsor,*Who.Serial);
    ++I.Clues;
    if (P.Imposter() && !I.Cover.Name.IsEmpty() &&
        ((Who.Outfit==EDTOutfit::Guest && P.CoverRoute==1) || ((Who.Outfit==EDTOutfit::Waiter || Who.Outfit==EDTOutfit::Crew) && P.CoverRoute==2)))
    {
        const int32 Card=I.Inventory.IndexOfByPredicate([&I](const auto& B){return B.Kind==EDTItem::Invitation && B.Identity.Name==I.Cover.Name;});
        if (Card!=INDEX_NONE)
        {
            I.Inventory[Card].Identity=Who;
            I.Cover=Who;
            P.Borrowed=Who;
            P.Tell(TEXT("Matched your pass to ")+Who.Name+TEXT("  /  ")+Who.Serial,EDTNoise::Card,4);
            return;
        }
    }
    P.Tell(I.Note,EDTNoise::Card,5.5f);
}

void FDTParty::Blend(FDTPerson& P, int32 Reason)
{
    if (!P.Imposter()) return;
    auto& I=P.Info;
    I.Conversations=P.Friends.Num();
    if (P.bStamped || I.Cover.Name.IsEmpty()) return;
    if ((Reason==1 && P.Friends.Num()<2) || (P.CoverRoute==2 && Reason!=2 && Reason!=5)) return;
    P.bStamped = I.bCleared = true;
    UpdateObjective(P);
    P.Tell(TEXT("You've earned a place. ")+I.Objective,EDTNoise::Success,5);
    P.Pose(EDTGesture::Wave,Now+1.1f);
}

void FDTParty::CloseTable(FDTPerson& P)
{
    if (P.Table.IsValid() && P.Table->State.Occupant==P.Id)
    {
        P.Table->State.Occupant=-1;
        P.Table->Changed();
    }
    P.Table.Reset();
    P.Info.Game=-1;
    P.Info.GameBy=0;
    P.Info.GameHint.Reset();
    P.NextNumber=0;
}

void FDTParty::Stand(FDTPerson& P)
{
    if (!P.Info.bSeated || !P.Pawn.IsValid()) return;
    auto* B=P.Body();
    const FVector Ground=P.StandPoint;
    P.Info.bSeated=B->bGroundedSeat=false;
    P.Pose(EDTGesture::Idle,0);
    B->Place(Ground,P.StandView.Yaw,P.Human());
    if (P.Chair.IsValid())
    {
        P.Chair->State.Occupant=-1;
        P.Chair->Changed();
    }
    P.Chair.Reset();
    GS->Sound(EDTNoise::Fabric,B->GetActorLocation(),.45f);
}

void FDTParty::Cancel(FDTPerson& P, bool bAll)
{
    if (auto* Site=Cast<ADTStation>(P.Hold.Target.Get()); Site && Site->ReservedBy==P.Id)
    {
        Site->ReservedBy=-1;
        Site->ReserveUntil=0;
    }
    P.Hold={};
    P.Info.HoldTo=P.Info.HoldFrom=0;
    P.Info.HoldLabel.Reset();
    if (!bAll) return;
    if (P.Table.IsValid() || P.Info.Game>=0) CloseTable(P);
    if (P.Info.Challenge==1) Respond(P,0);
    if (P.Info.Challenge==2) Answer(P,0);
    if (P.Pawn.IsValid() && P.Body()->Gesture==EDTGesture::Dance) P.Pose(EDTGesture::Idle,0);
    for (auto& To : People)
        if (To.Info.Challenge==1 && To.OfferFrom==P.Id) Respond(To,0);
}

bool FDTParty::Hold(FDTPerson& P, EDTAction Action, AActor* Target, float Length, const FString& Label, FVector Direction)
{
    if (!Target || P.Hold.Active()) return false;
    int32 Revision=-1;
    if (auto* Site=Cast<ADTStation>(Target))
    {
        if (Site->IsExclusive())
        {
            if (Site->ReserveUntil>Now && Site->ReservedBy!=P.Id) { P.Tell(TEXT("Someone is using that."),EDTNoise::Denied);return false; }
            Site->ReservedBy=P.Id;
            Site->ReserveUntil=Now+Length+.35f;
        }
        Revision=Site->State.Revision;
    }
    P.Hold.Target=Target;
    P.Hold.Action=Action;
    P.Hold.Revision=Revision;
    P.Hold.Round=Score().Round;
    P.Hold.Direction=Direction;
    P.Hold.Started=P.Info.HoldFrom=Now;
    P.Hold.End=P.Info.HoldTo=Now+Length;
    P.Info.HoldLabel=Label;
    P.Pose(P.Guard()?EDTGesture::Check:EDTGesture::Use,Now+Length);
    return true;
}

void FDTParty::CheckHold(FDTPerson& P)
{
    auto& H=P.Hold;
    if (!H.Active()) return;
    AActor* Target=H.Target.Get();
    auto* Site=Cast<ADTStation>(Target);
    auto* Person=ByActor(Target);
    FVector Gaze=P.Human()?P.Player->GetControlRotation().Vector():H.Direction;
    if ((!P.Free() && !(H.Action==EDTAction::Assist && !P.Info.bEscorted && !P.Info.bSeated)) || !Target || H.Round!=Score().Round ||
        (Site && (Site->State.Revision!=H.Revision || Site->State.bTaken)) ||
        !DTInteraction::Valid(P.Body(),Target,Gaze,9.f))
    {
        Cancel(P,false);
        return;
    }
    if (H.End>Now) return;
    const EDTAction Command=H.Action;
    Cancel(P,false);
    if (Command==EDTAction::Detain && Person) Accuse(P,*Person);
    else if (Command==EDTAction::Assist && Person && Person->Info.bEscorted && P.Imposter())
    {
        Release(*Person,false);
        Observe(P,TEXT("interrupted an escort"),60);
    }
    else if (Site) UseStation(P,Site,Command==EDTAction::Secondary);
}

void FDTParty::Issue(FDTPerson& P, EDTAction Action, AActor* Target, int32 Param, int32 Revision, FVector Direction)
{
    if (Score().Phase!=EDTPhase::Playing || !P.Body() || P.Ambient()) return;
    auto& I=P.Info;
    if (Action==EDTAction::EndHold) { Cancel(P,false); return; }
    if (Action==EDTAction::Cancel || Action==EDTAction::Stand)
    {
        if (I.bSeated) Stand(P);
        Cancel(P,true);
        return;
    }
    if (I.bEscorted || I.bSeated || P.Hold.Active()) return;
    if (Action==EDTAction::Respond) { Respond(P,Param); return; }
    if (I.Challenge || P.Cooldown>Now || P.Next>Now) return;
    if (I.Game>=0)
    {
        if (Action==EDTAction::Guess && P.Table.IsValid() && Now<I.GameBy &&
            P.Table->State.Occupant==P.Id && DTInteraction::Valid(P.Body(),P.Table.Get(),Direction,14))
        {
            bool bWin=(Param==1) == (P.NextNumber>I.Game);
            const int32 Card=P.NextNumber;
            CloseTable(P);
            P.Tell(FString::Printf(TEXT("%d!  %s"),Card,bWin?TEXT("You won the hand."):TEXT("The dealer takes it.")),bWin?EDTNoise::Success:EDTNoise::Card);
            if (bWin) Blend(P,3);
        }
        else CloseTable(P);
        return;
    }
    if (I.BusyUntil>Now && (Action==EDTAction::Primary || Action==EDTAction::Secondary || Action==EDTAction::Detain))
    {
        P.Tell(TEXT("Wait for radio clearance."),EDTNoise::Denied); return;
    }
    P.Next=Now+.14f;
    if (Action==EDTAction::Select && I.Inventory.IsValidIndex(Param)) { Select(P,Param);return; }
    if (Action==EDTAction::PutAway) { Select(P,-1);return; }
    if (Action==EDTAction::Radio) { Radio(P);return; }
    if (Action==EDTAction::Dance)
    {
        if (P.Body()->Gesture==EDTGesture::Dance) P.Pose(EDTGesture::Idle,0);
        else
        {
            P.Pose(EDTGesture::Dance,Now+10);
            P.Attention=Now;
            P.Tell(Score().Music ? TEXT("Keep dancing near the DJ for a few seconds.") : TEXT("Dancing in silence? Bold."),EDTNoise::Music);
            GS->Sound(EDTNoise::Fabric,P.Feet()+FVector(0,0,130),.45f);
        }
        return;
    }
    if (Action==EDTAction::Drop || Action==EDTAction::Place)
    {
        if (Param>0 && I.Inventory.IsValidIndex(Param-1)) Select(P,Param-1);
        if (I.InHand()!=EDTItem::None) Drop(P,Action==EDTAction::Place,Direction);
        return;
    }
    if (Action==EDTAction::UseHeld)
    {
        UseHand(P,Target,Direction);
        return;
    }
    auto* Site=Cast<ADTStation>(Target);
    FDTPerson* Other=ByActor(Target);
    if (Target && ((!Site && !Other) || !DTInteraction::Valid(P.Body(),Target,Direction) ||
                   (Site && (Site->State.Revision!=Revision || Site->State.bTaken)) || (Other && Other->Id!=Revision)))
    {
        P.Tell(TEXT("Move closer and look directly at it."),EDTNoise::Denied,1.55f);
        return;
    }
    if (Other && Other!=&P)
    {
        if (Action==EDTAction::Offer) { Offer(P,*Other); return; }
        if (Action==EDTAction::Show) { ShowCard(P,*Other); return; }
        if (Other->Info.bEscorted)
        {
            if (P.Imposter() && Action==EDTAction::Primary)
                Hold(P,EDTAction::Assist,Target,1.35f,TEXT("Interrupting escort"),Direction);
            else P.Tell(TEXT("The crew is escorting this guest to the stern."));
            return;
        }
        if (Action==EDTAction::Detain && P.Guard())
        {
            const auto* Read=P.Memory.Find(Other->Id);
            if (!Read || Now-Read->Checked>30)
            {
                P.Tell(TEXT("Ask for an invitation before ordering an escort."),EDTNoise::Denied);
                return;
            }
            if (Other->Body()->Outfit==EDTOutfit::Security || Other->Immunity>Now || P.Escorting>=0)
            {
                P.Tell(TEXT("You cannot order this escort right now."),EDTNoise::Denied);
                return;
            }
            Hold(P,Action,Target,1.05f,TEXT("Ordering an escort"),Direction);
            return;
        }
        if (Action==EDTAction::Primary || Action==EDTAction::Secondary)
            Socialize(P,*Other,Action==EDTAction::Secondary);
        return;
    }
    if (Action==EDTAction::Show)
    {
        P.Tell(I.Cover.Name.IsEmpty()?TEXT("No invitation yet. Visit the stern."):I.Cover.Name+TEXT("  /  ")+I.Cover.Serial+TEXT("  /  ")+I.Cover.Sponsor,EDTNoise::Card);
        return;
    }
    if (Action!=EDTAction::Primary && Action!=EDTAction::Secondary) return;
    if (!Site)
    {
        if (I.InHand()!=EDTItem::None)
        {
            if (Action==EDTAction::Secondary) Drop(P,true,Direction);
            else UseHand(P,nullptr,Direction);
        }
        else if (Action==EDTAction::Secondary) P.Pose(EDTGesture::Wave,Now+1.6f);
        return;
    }
    if (Site->NextUse>Now || (Site->ReserveUntil>Now && Site->ReservedBy!=P.Id)) { P.Tell(TEXT("Just a moment."),EDTNoise::Tick,1);return; }
    if (Site->Source.Kind==EDTStation::VIP && P.Imposter())
    {
        if (!I.bCleared || I.Cover.Name.IsEmpty() || I.bArrived) { UpdateObjective(P); P.Tell(I.Objective,EDTNoise::Denied,4);return; }
        Observe(P,TEXT("signed the private ledger"),26,800);
        Hold(P,EDTAction::Primary,Target,2.4f,TEXT("Signing the private list"),Direction);
        return;
    }
    if ((Site->Source.Kind==EDTStation::GuestPass || Site->Source.Kind==EDTStation::CrewPass) && P.Imposter())
    {
        if (I.bArrived) return;
        Hold(P,Action,Target,.65f,TEXT("Preparing a pass"),Direction);
        return;
    }
    UseStation(P,Site,Action==EDTAction::Secondary);
}

void FDTParty::UseStation(FDTPerson& P, ADTStation* S, bool Alt)
{
    if (!S || S->State.bTaken || (S->IsExclusive() && S->NextUse>Now)) return;
    auto& I=P.Info;
    using E=EDTStation;
    const E Kind=S->Source.Kind;
    const FVector Where=S->GetActorLocation();
    auto* B=P.Body();
    auto Play=[&](EDTNoise Sound, float Gain=.8f){GS->Sound(Sound,Where,Gain);};
    P.Pose(EDTGesture::Use,Now+.65f);
    S->NextUse=Now+.19f;
    switch (Kind)
    {
        case E::GuestPass: case E::CrewPass:
            if (P.Guard()) { if(P.Human()) P.Player->ClientOpenedManifest(); }
            else EquipCover(P,Kind==E::CrewPass ? 2 : 1);
            Play(EDTNoise::Card);
            break;
        case E::VIP:
            if (P.Guard()) P.Tell(FString::Printf(TEXT("%d private signatures so far."),Score().Guests),EDTNoise::Card);
            else if (!I.bArrived && I.bCleared && I.Cover.Name.Len() && I.bEscorted==false)
            {
                I.bArrived = true;
                ++Score().Guests;
                UpdateObjective(P);
                P.Tell(I.Objective,EDTNoise::Success,5.f);
                Play(EDTNoise::Arrival);
                Score().Headline=TEXT("A private invitation was accepted.");
                Score().HeadlineUntil=Now+3;
                People[P.Seat^1].Tell(TEXT("Your partner made it onto the private list."),EDTNoise::Success);
                Evaluate();
            }
            break;
        case E::Loose:
            if (S->State.Stock!=EDTItem::None && Stow(P,S->Contents))
            {
                S->State.bTaken=true;
                S->Changed();
                Play(EDTNoise::Clack);
                P.Tell(DT::Item(I.InHand())+TEXT(" in hand."),EDTNoise::Fabric,1.5f);
                if (I.InHand()==EDTItem::Invitation && P.Imposter())
                {
                    P.CoverRoute=I.Cover.Outfit==EDTOutfit::Guest?1:2;
                    I.bCleared=P.bStamped;
                    UpdateObjective(P);
                }
                if (I.InHand()==EDTItem::Key) Observe(P,TEXT("pocketed the captain's key"),43);
                if (S->State.Index<0) { S->SetLifeSpan(.7f); }
            }
            break;
        case E::Door:
            if (Alt)
            {
                Play(EDTNoise::Knock);
                for (auto& Patron:People) if (Patron.Ambient() && FVector::Dist(Patron.Feet(),Where)<320)
                {
                    Patron.Pose(EDTGesture::Talk,Now+2);
                    Speak(Patron,TEXT("One minute! Who is it?"));
                    break;
                }
            }
            else if (S->Toggle()) Play(EDTNoise::Door);
            else P.Tell(TEXT("Someone is in the doorway."),EDTNoise::Denied);
            S->NextUse=Now+.47f;
            break;
        case E::Cabinet: case E::Drawer: case E::Fridge:
            if (Alt && S->State.bOpen)
            {
                if (S->State.Stock==EDTItem::None) P.Tell(TEXT("Nothing left inside."),EDTNoise::Fabric);
                else if (Stow(P,S->Contents))
                {
                    S->State.Stock=EDTItem::None;
                    S->Changed();
                    if (Kind==E::Cabinet && HasItem(P,EDTItem::Key)) { Teach(P,Alias(true,4)); Blend(P,5); }
                    if (I.InHand()==EDTItem::Invitation && P.Imposter()) { P.CoverRoute=1; I.bCleared=P.bStamped; }
                    Play(EDTNoise::Fabric);
                }
            }
            else
            {
                S->Toggle();
                Play(Kind==E::Fridge ? EDTNoise::Door : EDTNoise::Latch);
                if (S->State.bOpen) P.Tell(S->State.Stock==EDTItem::None ? TEXT("Empty.") : DT::Item(S->State.Stock)+TEXT(" inside. Use secondary to take it."));
            }
            S->NextUse=Now+.45f;
            break;
        case E::Seat:
            if (S->State.Occupant>=0 || B->GetCharacterMovement()->IsFalling() || B->IsCrouched())
            {
                P.Tell(B->IsCrouched()?TEXT("Stand before sitting."):TEXT("That seat isn't available."),EDTNoise::Denied); return;
            }
            P.StandPoint=P.Feet()-FVector(0,0,2);
            P.StandView=B->GetControlRotation();
            S->State.Occupant=P.Id;
            S->Changed();
            P.Chair=S;
            I.bSeated=B->bGroundedSeat=true;
            B->Place(Where-FVector(0,0,S->Source.Size.Z*.5),S->Source.Yaw,P.Human());
            P.Pose(EDTGesture::Sit,Now+3600);
            Play(EDTNoise::Fabric);
            break;
        case E::Switch:
            Score().bLights=!Score().bLights;
            S->State.bOpen=!Score().bLights;
            S->Changed();
            if (!Score().bLights) Observe(P,TEXT("cut the party lighting"),37);
            Play(EDTNoise::Latch);
            break;
        case E::Music:
            Score().Music=Alt ? 0 : Score().Music%2+1;
            P.Tell(Alt ? TEXT("The music stops.") : Score().Music==1 ? TEXT("Playing  /  Coral Hour") : TEXT("Playing  /  After the Regatta"),EDTNoise::Music);
            Play(EDTNoise::Clack);
            S->NextUse=Now+.75f;
            break;
        case E::Bar: case E::Kitchen:
        {
            const EDTItem Item=Alt?EDTItem::Tray:Kind==E::Bar?EDTItem::Drink:EDTItem::Food;
            if (Add(P,Item))
            {
                for (auto& Staff : People)
                {
                    if (Staff.Ambient() && ((Kind==E::Bar && Staff.TrueCard.Occupation==TEXT("Bartender")) || (Kind==E::Kitchen && Staff.TrueCard.Outfit==EDTOutfit::Chef))
                        && FVector::Dist(Where,Staff.Feet())<410)
                    {
                        Staff.Pose(EDTGesture::Serve,Now+1.85f);
                        Speak(Staff,Mind->Talk(Staff.Id,P.Id,EDTChat::Offer,Elapsed));
                        break;
                    }
                }
                Play(Item==EDTItem::Drink?EDTNoise::Pour:EDTNoise::Clack);
                P.Tell(DT::Item(Item)+TEXT(" ready. Offer it to a guest or serve a table."),EDTNoise::Tick);
                P.Next=Now+1.2f;
            }
            break;
        }
        case E::Wardrobe:
            if (P.Guard()) P.Tell(TEXT("Catering whites, crew jackets and evening wear."),EDTNoise::Fabric);
            else
            {
                S->Toggle();
                if (Alt) B->Outfit=EDTOutfit::Guest;
                else B->Outfit=B->Outfit==EDTOutfit::Guest ? EDTOutfit::Waiter : B->Outfit==EDTOutfit::Waiter ? EDTOutfit::Crew : EDTOutfit::Guest;
                P.Tell(TEXT("Changed into ")+DT::Outfit(B->Outfit).ToLower()+TEXT(" attire."),EDTNoise::Fabric);
                Observe(P,TEXT("changed into another outfit"),30);
                Play(EDTNoise::Door);
            }
            S->NextUse=Now+.8f;
            break;
        case E::Game:
            if(S->State.Occupant>=0) {P.Tell(TEXT("Wait for the next hand."));break;}
            P.Table=S; S->State.Occupant=P.Id; S->Changed();
            I.Game=Rng.RandRange(2,12);
            do { P.NextNumber=Rng.RandRange(1,13); } while (P.NextNumber==I.Game);
            I.GameBy=Now+9.f;
            I.GameHint=FString::Printf(TEXT("Card %d of 13. Is the next one higher or lower?"),I.Game);
            Play(EDTNoise::Card);
            break;
        case E::Service:
            if (I.InHand()==EDTItem::Tray || I.InHand()==EDTItem::Food || I.InHand()==EDTItem::Towel || I.InHand()==EDTItem::Drink)
            {
                ++I.Duties;
                if (I.InHand()==EDTItem::Food || I.InHand()==EDTItem::Drink) Remove(P,I.Selected);
                else Select(P,-1);
                Play(EDTNoise::Glass);
                P.Tell(TEXT("Service complete. The table is ready."),EDTNoise::Success);
                Blend(P,2);
            }
            else P.Tell(TEXT("Bring a tray, drink, canapes or a clean towel."),EDTNoise::Card);
            break;
        case E::Manifest:
            if (P.Guard()) {if(P.Human()) P.Player->ClientOpenedManifest();}
            else if (!Book.IsEmpty())
            {
                const FDTIdentity Real=Book[(P.Id+I.Clues)%Book.Num()];
                const auto* Match=Book.FindByPredicate([&I](const auto& Card){return Card.Name==I.Cover.Name;});
                Teach(P,Match?*Match:Real);
                Observe(P,TEXT("read a staff-only manifest"),42);
            }
            Play(EDTNoise::Card);
            break;
        case E::Intercom:
            if (NextAnnouncement<=Now)
            {
                Event(Alt?EDTEvent::Toast:EDTEvent::Photo,DT::EventName(Alt?EDTEvent::Toast:EDTEvent::Photo),15);
                NextAnnouncement=Now+22;
                Observe(P,TEXT("used the crew intercom"),24);
                Play(EDTNoise::Announce);
            }
            else P.Tell(TEXT("The intercom is busy."),EDTNoise::Denied);
            break;
        case E::Helm:
            if (NextHorn<=Now)
            {
                const bool bKey=HasItem(P,EDTItem::Key);
                Event(bKey?EDTEvent::Blackout:EDTEvent::Supper,bKey?TEXT("Bridge test. Party lighting interrupted."):TEXT("A long blast. The captain calls for supper."),12);
                Observe(P,TEXT("operated the bridge controls"),52);
                Play(EDTNoise::Horn);
                NextHorn=Now+17;
            }
            else P.Tell(TEXT("The horn is recharging."),EDTNoise::Denied);
            break;
        case E::Mirror:
            if (P.Human()) P.Player->ClientReflect(S);
            P.Tell(TEXT("Reflection  /  ")+B->Describe(),EDTNoise::Fabric,4);
            break;
        case E::Clue:
            if (!Book.IsEmpty())
            {
                if (!P.UsedClues.Contains(S->State.Index)) P.UsedClues.Add(S->State.Index);
                const FDTIdentity* Real=Book.FindByPredicate([&I](const auto& Card){return Card.Name==I.Cover.Name;});
                Teach(P,Real?*Real:Book[(S->State.Index+I.Clues)%Book.Num()]);
            }
            Play(EDTNoise::Card);
            break;
        default: break;
    }
    UpdateObjective(P);
}
