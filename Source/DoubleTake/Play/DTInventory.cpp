#include "Play/DTParty.h"
#include "DoubleTake.h"
#include "Props/DTProps.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Scenery/DeckPlan.h"

FDTBelonging FDTParty::Stock(EDTItem Kind, FDTIdentity Card)
{
    FDTBelonging B;
    B.Kind = Kind;
    B.SerialNumber = ++Number;
    B.Identity = MoveTemp(Card);
    return B;
}

bool FDTParty::HasItem(const FDTPerson& P, EDTItem Kind) const
{
    return P.Info.Inventory.ContainsByPredicate([Kind](const auto& I){return I.Kind == Kind;});
}

void FDTParty::Select(FDTPerson& P, int32 Index)
{
    auto& Info = P.Info;
    Info.Selected = Info.Inventory.IsValidIndex(Index) ? Index : -1;
    P.Body()->Carry = Info.InHand();
    P.ConsumeUntil=0;
    if (Info.InHand()==EDTItem::Invitation)
    {
        Info.Cover = Info.Inventory[Info.Selected].Identity;
        if (P.Imposter())
        {
            P.CoverRoute=Info.Cover.Outfit==EDTOutfit::Guest?1:2;
            Info.bCleared=P.bStamped;
            UpdateObjective(P);
        }
    }
    P.Body()->ForceNetUpdate();
}

bool FDTParty::Stow(FDTPerson& P, FDTBelonging NewItem, bool bSelect)
{
    if (NewItem.Kind==EDTItem::None || P.Info.Inventory.Num()>=DT::Capacity)
    {
        P.Tell(TEXT("Your pockets are full. Drop or offer something first."),EDTNoise::Denied);
        return false;
    }
    if (P.Info.Inventory.ContainsByPredicate([&NewItem](const auto& Item){return Item.SerialNumber==NewItem.SerialNumber;})) return false;
    const int32 Index = P.Info.Inventory.Add(MoveTemp(NewItem));
    if (bSelect) Select(P,Index);
    return true;
}

bool FDTParty::Add(FDTPerson& P, EDTItem Kind, const FDTIdentity& Who, bool bSelect)
{
    return Stow(P, Stock(Kind,Who), bSelect);
}

void FDTParty::Remove(FDTPerson& P, int32 Index)
{
    auto& Info=P.Info;
    if (!Info.Inventory.IsValidIndex(Index)) return;
    const bool bPass = Info.Inventory[Index].Kind==EDTItem::Invitation;
    Info.Inventory.RemoveAt(Index);
    if (Info.Selected==Index) Select(P,-1);
    else if (Info.Selected>Index) --Info.Selected;
    if (bPass)
    {
        Info.Cover={};
        for (const auto& I:Info.Inventory) if (I.Kind==EDTItem::Invitation) { Info.Cover=I.Identity; break; }
        if (Info.Cover.Name.IsEmpty() && P.Imposter()) {Info.bCleared=false; P.CoverRoute=0;}
        else if (P.Imposter()) {P.CoverRoute=Info.Cover.Outfit==EDTOutfit::Guest?1:2; Info.bCleared=P.bStamped;}
        else if (!Info.Cover.Name.IsEmpty() && P.bStamped) Info.bCleared=true;
    }
}

bool FDTParty::Drop(FDTPerson& P, bool bPlace, FVector Direction)
{
    if (!P.Info.Inventory.IsValidIndex(P.Info.Selected)) return false;
    auto* Body = P.Body();
    const auto& Held = P.Info.Inventory[P.Info.Selected];
    const FVector Eye = Body->GetPawnViewLocation();
    const FVector Size=DTProps::Size(Held.Kind);
    const auto Hit = DTInteraction::Trace(Body,Eye,Direction);
    FHitResult Surface;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DTDrop),false,Body);
    if (bPlace)
    {
        if (!Hit.bFlat || Hit.Hit.IsValid())
        {
            P.Tell(TEXT("Aim at a clear, flat surface within reach."),EDTNoise::Denied);
            return false;
        }
        Surface.ImpactPoint=Hit.Point;
    }
    else
    {
        const FVector Flat=FRotator(0,Direction.Rotation().Yaw,0).Vector();
        const FVector Start=Eye+Flat*70;
        if (!DTInteraction::Clear(World,Eye,Start,Body,nullptr) ||
            !World->LineTraceSingleByChannel(Surface,Start,Start-FVector(0,0,216),ECC_Visibility,Q)
            || Surface.ImpactNormal.Z < .82 || Cast<ADTStation>(Surface.GetActor()) || Cast<ADoubleTakeCharacter>(Surface.GetActor()))
        {
            P.Tell(TEXT("No room here. Step away from the edge or aim at a table."),EDTNoise::Denied);
            return false;
        }
    }
    const FVector Where=Surface.ImpactPoint+FVector(0,0,Size.Z*.5+.65);
    if (FMath::Abs(Where.Y)>677 || FMath::Abs(Where.X)>2665 || Where.Z < -.1 || FVector::Dist(Where, Eye)>DT::Reach+8 ||
        World->OverlapBlockingTestByChannel(Where,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeBox(Size*.46),Q))
    {
        P.Tell(TEXT("Make a little more room first."),EDTNoise::Denied);
        return false;
    }
    Drops.RemoveAll([](const auto& Drop){return !Drop.IsValid() || Drop->State.bTaken;});
    if (Drops.Num()>=48)
    {
        P.Tell(TEXT("Too many loose items. Pick some up before dropping another."),EDTNoise::Denied);
        return false;
    }
    ADTStation* Loose = World->SpawnActor<ADTStation>(Where,FRotator(0,Direction.Rotation().Yaw,0));
    if (!Loose) return false;
    Loose->Initialize(-1,Held);
    Drops.Add(Loose);
    Remove(P,P.Info.Selected);
    GS->Sound(EDTNoise::Clack,Where,.75f);
    P.Pose(EDTGesture::Use,Now+.38f);
    return true;
}

void FDTParty::Offer(FDTPerson& P, FDTPerson& To)
{
    auto& I=P.Info;
    const EDTItem Kind = I.InHand();
    if (!I.Inventory.IsValidIndex(I.Selected)) { P.Tell(TEXT("Choose something to offer first."),EDTNoise::Denied); return; }
    if (!To.Free() || To.Info.Challenge)
    {
        P.Tell(TEXT("They're busy just now."),EDTNoise::Denied);
        return;
    }
    if (To.Ambient())
    {
        if (Kind!=EDTItem::Drink && Kind!=EDTItem::Food && Kind!=EDTItem::Bottle && Kind!=EDTItem::Tray)
        {
            if (Kind==EDTItem::Invitation) ShowCard(P,To);
            else P.Tell(TEXT("No, thank you. Try one of the other guests."),EDTNoise::Chat);
            return;
        }
        if (P.Served.Contains(To.Id))
        {
            P.Tell(TEXT("One is plenty, thank you."),EDTNoise::Chat); return;
        }
        P.Served.Add(To.Id);
        P.Pose(EDTGesture::Serve,Now+1.6f);
        To.Pose(Kind==EDTItem::Food?EDTGesture::Talk:EDTGesture::Drink,Now+2.6f);
        To.Body()->Carry = Kind==EDTItem::Food ? EDTItem::Food : EDTItem::Drink;
        const FString Response=Mind->Talk(To.Id,P.Id,EDTChat::Serve,Elapsed);
        Speak(To,Response);
        if (Kind==EDTItem::Tray || Kind==EDTItem::Bottle) Select(P,-1);
        else Remove(P,I.Selected);
        if (P.Imposter())
        {
            P.Friends.Add(To.Id);
            ++I.Duties;
            Blend(P,2);
        }
        GS->Sound(EDTNoise::Glass,To.Feet()+FVector(0,0,120),.65f);
        return;
    }
    if (To.Info.Inventory.Num()>=DT::Capacity) { P.Tell(TEXT("Their pockets are full."),EDTNoise::Denied); return; }
    To.OfferFrom=P.Id;
    To.OfferSerial=I.Inventory[I.Selected].SerialNumber;
    To.OfferUntil=Now+6;
    To.Info.ReplyBy=To.OfferUntil;
    To.Info.Challenge=1;
    To.Info.Ticket=TEXT("Offered  /  ") + DT::Item(Kind);
    P.Pose(EDTGesture::Serve,Now+2.2f);
    P.Tell(TEXT("Offered ") + DT::Item(Kind).ToLower()+TEXT(". Stay close while they decide."),EDTNoise::Card);
    To.Tell(To.Info.Ticket,EDTNoise::Card);
    if (!To.Human()) Respond(To,1);
}

void FDTParty::Respond(FDTPerson& P, int32 Choice)
{
    if (P.Info.Challenge==2) { Answer(P,Choice); return; }
    if (P.Info.Challenge!=1) return;
    P.Info.Challenge=0;
    P.Info.ReplyBy=0;
    P.Info.Ticket.Reset();
    auto* Sender=ById(P.OfferFrom);
    P.OfferFrom=-1;
    if (!Sender) return;
    auto& From=Sender->Info;
    const int32 Index=From.Inventory.IndexOfByPredicate([&P](const auto& I){return I.SerialNumber==P.OfferSerial;});
    if (Choice!=1 || Now>P.OfferUntil || Index==INDEX_NONE || Index!=From.Selected ||
        !Sender->Free() || !P.Free() || !Visible(*Sender,P,DT::Reach+16,-1.1f))
    {
        Sender->Tell(TEXT("Offer declined or withdrawn."),EDTNoise::Fabric);
        return;
    }
    if (!Stow(P,From.Inventory[Index])) {Sender->Tell(TEXT("They couldn't take it."),EDTNoise::Denied);return;}
    const auto Kind=P.Info.InHand();
    Remove(*Sender,Index);
    P.Pose(EDTGesture::Use,Now+.7f);
    P.Tell(TEXT("Received ") + DT::Item(Kind).ToLower()+TEXT("."),EDTNoise::Clack);
    Sender->Tell(TEXT("Handed over ") + DT::Item(Kind).ToLower()+TEXT("."),EDTNoise::Fabric);
}

void FDTParty::UseHand(FDTPerson& P, AActor* Target, FVector Direction)
{
    auto& Info=P.Info;
    const EDTItem Item=Info.InHand();
    auto* Other=ByActor(Target);
    if (Other && !DTInteraction::Valid(P.Body(),Other->Body(),Direction)) Other=nullptr;
    switch(Item)
    {
        case EDTItem::Invitation:
            if (!Other || !ShowCard(P,*Other))
                P.Tell(Info.Cover.Name+TEXT("   /   ")+Info.Cover.Serial+TEXT("   /   ")+Info.Cover.Sponsor,EDTNoise::Card,4);
            break;
        case EDTItem::Radio: Radio(P); break;
        case EDTItem::Food: case EDTItem::Drink: case EDTItem::Bottle: case EDTItem::Tray:
            if (Other) Offer(P,*Other);
            else if (Item==EDTItem::Tray) P.Tell(TEXT("Bring this to a guest or a service bell."),EDTNoise::Tick);
            else if (Item == EDTItem::Bottle)
            {
                if (Add(P,EDTItem::Drink)) { Remove(P,Info.Inventory.IndexOfByPredicate([](const auto& B){return B.Kind==EDTItem::Bottle;})); GS->Sound(EDTNoise::Pour,P.Body()->GetActorLocation()); }
            }
            else
            {
                P.Pose(EDTGesture::Drink,Now+1.6f);
                P.Tell(Item==EDTItem::Food?TEXT("A little taste of the Riviera."):TEXT("To the host!"),EDTNoise::Glass);
                if (Score().Event==EDTEvent::Toast && P.Imposter() && Item==EDTItem::Drink) Blend(P,4);
                Remove(P,Info.Selected);
                P.ConsumeUntil=Now+1.38f;
                P.Body()->Carry=Item;
            }
            break;
        case EDTItem::Camera:
        {
            if (Now-P.LastPhoto<1.9f) return;
            P.LastPhoto=Now;
            FVector Eye=P.Body()->GetPawnViewLocation();
            FHitResult Hit;
            World->LineTraceSingleByChannel(Hit,Eye,Eye+Direction*1550,ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(DTPhoto),false,P.Body()));
            FDTPerson* Subject=ByActor(Hit.GetActor());
            if (Subject && Subject->Free())
            {
                P.Captured.Add(Subject->Id);
                Subject->Pose(EDTGesture::Wave,Now+1.62f);
                Subject->Tell(TEXT("Smile! Someone took your photograph."),EDTNoise::Camera);
                if (Subject->Ambient()) Mind->Talk(Subject->Id,P.Id,EDTChat::Greet,Elapsed);
                if (P.Imposter() && (P.Captured.Num()>=2 || Score().Event==EDTEvent::Photo)) Blend(P,4);
                if (P.Guard())
                {
                    auto& Memory=P.Memory.FindOrAdd(Subject->Id);
                    Memory.Position=Subject->Feet();
                    Memory.Seen=Now;
                    Info.Lead=Subject->Body()->Describe()+TEXT(" at the ")+DT::Zone(Subject->Feet());
                }
            }
            ++Info.Photos;
            P.Pose(EDTGesture::Photo,Now+.95f);
            if (P.Human()) P.Player->ClientRecord();
            GS->Sound(EDTNoise::Camera,Eye);
            P.Tell(Subject?TEXT("Portrait taken."):TEXT("Photograph taken."),EDTNoise::Tick);
            if (DT::Zone(P.Feet())==TEXT("bridge")) Observe(P,TEXT("photographed the bridge"),29);
            break;
        }
        case EDTItem::Book:
            if (!Book.IsEmpty()) Teach(P,Book[(P.Id+Info.Clues)%Book.Num()]);
            break;
        case EDTItem::Key: P.Tell(TEXT("Bridge stamp. Fits the helm and linen cabinet."),EDTNoise::Clack); break;
        case EDTItem::Towel: P.Tell(TEXT("Look for a service bell to clean the table."),EDTNoise::Fabric); break;
        default: P.Tell(TEXT("Your hands are empty.")); break;
    }
}
