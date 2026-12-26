#include "Play/DTParty.h"
#include "DoubleTake.h"
#include "Scenery/DeckPlan.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

void FDTParty::Event(EDTEvent Kind,const FString& Caption,float Length)
{
    auto& S=Score();
    if (S.Event==EDTEvent::Blackout) S.bLights=bLightsBefore;
    if (Kind==EDTEvent::Blackout) {bLightsBefore=S.bLights;S.bLights=false;}
    S.Event=Kind;
    S.Headline=Caption;
    S.HeadlineUntil=Now+FMath::Min(8.f,Length);
    EventEnds=Now+Length;
    for (auto& P:People) if (P.Human()) P.Tell(Caption,EDTNoise::Announce,4);
    GS->ForceNetUpdate();
}

void FDTParty::RunEvents()
{
    if (EventEnds>0 && EventEnds<=Now)
    {
        if (Score().Event==EDTEvent::Blackout) Score().bLights=bLightsBefore;
        Score().Event=EDTEvent::None;
        EventEnds=0;
    }
    if (Elapsed>=NextPartyEvent && Score().Event==EDTEvent::None)
    {
        if (EventCursor<Events.Num())
        {
            const auto Kind=Events[EventCursor++];
            Event(Kind,DT::EventName(Kind),Kind==EDTEvent::Blackout?13:22);
            NextPartyEvent=EventCursor==Events.Num()?RoundDuration-26:Elapsed+Rng.FRandRange(38,50);
        }
        else
        {
            Event(EDTEvent::LastCall,DT::EventName(EDTEvent::LastCall),26);
            NextPartyEvent=RoundDuration+60;
        }
    }
}

void FDTParty::Face(FDTPerson& P,FVector Point,float Dt)
{
    auto* B=P.Body();
    const FVector Delta=(Point-B->GetActorLocation()).GetSafeNormal2D();
    if (Delta.IsNearlyZero()) return;
    const FRotator Aim(0,Delta.Rotation().Yaw,0);
    B->SetActorRotation(FMath::RInterpConstantTo(B->GetActorRotation(),Aim,Dt,210));
}

bool FDTParty::Walk(FDTPerson& P,FVector Goal,float Dt,float Speed,float Radius,FVector FacePoint)
{
    auto* B=P.Body();
    auto* Move=B->GetCharacterMovement();
    const FVector Feet=P.Feet();
    const bool bThere=FVector::DistSquared(Feet,Goal)<=FMath::Square(Radius);
    if (bThere || Speed<1)
    {
        Move->Velocity=FVector::ZeroVector;
        if (!FacePoint.IsNearlyZero()) Face(P,FacePoint,Dt);
        return bThere;
    }
    FVector Point=Mind->Advance(P.Id,Feet,Goal,Speed,Dt);
    if (Point.ContainsNaN() || FVector::DistSquared(Point,Feet)>FMath::Square(Speed*Dt+1.f)) Point=Feet;
    const FVector Delta=Point-Feet;
    if (!Delta.IsNearlyZero(.1))
    {
        B->SetActorLocation(Point+FVector(0,0,B->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),false);
        Face(P,Point+Delta*4,Dt);
        P.Recovery=0;
    }
    else
    {
        P.Recovery+=Dt;
        Face(P,Goal,Dt);
        // A shut door can block the grid. Open it only from within arm's reach.
        if (P.Recovery>.55f && Now-P.LastEvent>1.2f)
        {
            P.LastEvent=Now;
            for (auto& Entry:Fixtures)
            {
                auto* Door=Entry.Get();
                if (!Door || Door->Source.Kind!=EDTStation::Door || Door->State.bOpen) continue;
                const FVector Ray=(Door->Aim()-B->GetPawnViewLocation()).GetSafeNormal();
                if (DTInteraction::Valid(B,Door,Ray)) {UseStation(P,Door,false);break;}
            }
        }
    }
    Move->Velocity=Delta/Dt;
    return false;
}

void FDTParty::Crowd()
{
    TArray<FDTSocialView> Eyes;
    Eyes.Reserve(People.Num());
    for (const auto& P:People)
    {
        const auto* B=P.Body();
        auto& V=Eyes.AddDefaulted_GetRef();
        V.Id=P.Id;
        V.Feet=P.Feet();
        V.Yaw=B->GetActorRotation().Yaw;
        V.Outfit=B->Outfit;
        V.Gesture=B->Gesture;
        V.Item=B->Carry;
        V.bBusy=P.Info.bEscorted || P.Info.bSeated || P.Hold.Active() || P.Info.Challenge!=0 || P.Info.Game>=0;
    }
    Mind->Think(Elapsed,Score().Event,Eyes,Intent);
    for (auto& P:People)
    {
        if (P.Info.bEscorted) continue;
        auto* B=P.Body();
        if (P.Ambient())
        {
            const auto* A=Intent.Find(P.Id);
            if (!A) continue;
            if (!A->Remark.IsEmpty() && P.LastRemark+2.5f<Now) Speak(P,A->Remark,393);
            if (!A->Observable.IsEmpty()) Observe(P,A->Observable,23,640);
            if (P.PoseUntil<=Now)
            {
                B->Gesture=A->Gesture;
                B->Carry=A->Item;
            }
        }
        if (B->Outfit!=EDTOutfit::Security && Now-P.LastRisk>7)
        {
            const double Speed=B->GetVelocity().Size2D();
            if (Speed>331) {Observe(P,TEXT("ran through the party"),24); P.LastRisk=Now;}
            else if (B->IsCrouched() && Speed>35) {Observe(P,TEXT("crept behind guests"),19);P.LastRisk=Now;}
            else if (B->Carry==EDTItem::Radio && B->Outfit==EDTOutfit::Guest) {Observe(P,TEXT("carried a crew radio"),22);P.LastRisk=Now;}
            else if (P.Feet().Z>280 && P.Feet().X>360 && B->Outfit==EDTOutfit::Guest) {Observe(P,TEXT("entered the bridge"),21);P.LastRisk=Now;}
        }
        if (P.Guard())
            for (auto& Pair:P.Memory) if (Now-Pair.Value.Seen>3) Pair.Value.Concern=FMath::Max(0.f,Pair.Value.Concern-.21f);
    }
}

void FDTParty::Agent(FDTPerson& P,float Dt)
{
    auto* Move=P.Body()->GetCharacterMovement();
    if (P.Info.bSeated || P.Hold.Active() || P.Wait>Elapsed || P.Info.Challenge>0 ||
        (P.PoseUntil>Now && P.Ambient() && P.Body()->Gesture!=EDTGesture::Dance))
    {
        Move->Velocity=FVector::ZeroVector;
        return;
    }
    if (P.Ambient())
    {
        if (auto* A=Intent.Find(P.Id))
            Walk(P,A->Goal,Dt,A->Speed,18,A->Face);
        return;
    }
    if (P.Guard()) GuardBot(P,Dt);
    else GuestBot(P,Dt);
}

void FDTParty::Step(float Dt)
{
    RunEvents();
    if (Elapsed-LastBrain>=.199f && !bHoldBots)
    {
        LastBrain=Elapsed;
        Crowd();
    }
    const bool bSchedule=Elapsed-LastSchedule>=.45f;
    if (bSchedule) LastSchedule=Elapsed;
    for (auto& P:People)
    {
        if (Score().Phase!=EDTPhase::Playing) break;
        auto* B=P.Body();
        if (!B) continue;
        auto& I=P.Info;
        if (I.bEscorted) {Escort(P,Dt);continue;}
        if (P.PoseUntil>0 && Now>=P.PoseUntil)
        {
            P.Pose(EDTGesture::Idle,0);
            if (P.Ambient()) B->Carry=EDTItem::None;
        }
        if (P.ConsumeUntil>0 && Now>=P.ConsumeUntil) {B->Carry=I.InHand();P.ConsumeUntil=0;}
        if (B->Gesture==EDTGesture::Dance && P.Imposter() && !P.bStamped && Score().Music)
        {
            const auto* DJ=Station(EDTStation::Music);
            if (!DJ || FVector::DistSquared(P.Feet(),DJ->Source.Location)>FMath::Square(455.)) P.Attention=Now;
            else if (Now-P.Attention>4.f) Blend(P,4);
        }
        if (I.Challenge && I.ReplyBy<=Now) Respond(P,0);
        if (I.Game>=0 && (I.GameBy<=Now || !P.Table.IsValid() || FVector::Dist(P.Table->GetActorLocation(),B->GetPawnViewLocation())>DT::Reach+56)) CloseTable(P);
        if (P.Hold.Active()) CheckHold(P);
        if (Score().Phase!=EDTPhase::Playing) break;
        if (bSchedule)
        {
            const FVector At=P.Feet();
            if (At.Z< -75 || FMath::Abs(At.X)>2810 || FMath::Abs(At.Y)>745)
            {
                Cancel(P,true);
                if (P.Info.bSeated) Stand(P);
                B->Place(P.Ambient()?Mind->Start(P.Id):Nadine::Start(P.Seat),P.Guard()?180:0,P.Human());
                P.Tell(TEXT("Crew helped you back aboard."),EDTNoise::Arrival);
            }
            if (!P.Ambient()) UpdateObjective(P);
        }
        if ((!P.Human() || bAllBots) && !bHoldBots) Agent(P,Dt);
    }
    Evaluate();
}
