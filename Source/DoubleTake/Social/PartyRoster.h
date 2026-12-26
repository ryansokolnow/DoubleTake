#pragma once

#include "CoreMinimal.h"
#include "DTTypes.h"

namespace DTLife
{
    enum class EJob : uint8
    {
        Bartender, Waiter, Chef, Crew, Photographer, Assistant, Host, DJ,
        Guard, Star, Guest
    };
    enum class ETemper : uint8 { Generous, Discreet, Witty, Restless, Shy, Exacting };
    enum class EVisit : uint8
    {
        Mingle, Order, Dance, Supper, SeaView, Picture, Restock, Deliver,
        Inspect, Welcome, Patrol, Spin, TendBar, Cook, Read, Search
    };

    struct FEncounter
    {
        float LastSpoke = -1000;
        float LastCheck = -1000;
        float AccusedAt = -1000;
        int32 Checks = 0;
    };

    // These records never replicate. Only public appearance, observable activity
    // and the particular line heard by a listener leave the server.
    struct FPerson
    {
        int32 Id = -1;
        int32 Look = 0;
        int32 Friend = -1;
        EJob Job = EJob::Guest;
        ETemper Temper = ETemper::Generous;
        FDTIdentity Card;
        FRandomStream Random;

        FVector Start = FVector::ZeroVector;
        FVector Feet = FVector::ZeroVector;
        FVector LastProgress = FVector::ZeroVector;
        int32 Destination = -1;
        int32 Together = -1;
        EVisit Visit = EVisit::Mingle;
        int32 Leg = 0;
        float Pace = 120;
        float Arrived = -1;
        float DepartAt = 0;
        float LastStep = 0;
        float DrinkUntil = -1;
        float RushUntil = -1;
        float NextInvitation = 0;
        bool bOrdered = false;
        bool bLoaded = false;
        bool bOnDeck = false;
        bool bBusy = false;

        TMap<int32, FEncounter> Encounters;
        int32 Addressee = -1;
        float SpeakingUntil = -1;
        int32 Circle = -1;
        float ChatUntil = -1;
        float NextChat = 0;
        float LastReunion = -1000;
        float IrritatedUntil = -1;
        int32 Seen = -1;
        float SeenAt = -1000;
        FString Testimony;
        float PoseUntil = -1;
        EDTGesture Pose = EDTGesture::Idle;
        EDTItem Prop = EDTItem::None;
        float NextAside = 0;
        float NextReaction = 0;

        bool IsGuest() const { return Job == EJob::Guest || Job == EJob::Star; }
        bool Stationed() const { return Job == EJob::Bartender || Job == EJob::DJ || Job == EJob::Chef; }
        bool CanLeave(float Now) const { return bOnDeck && !bBusy && Now >= SpeakingUntil && Now >= PoseUntil; }
        void Perform(EDTGesture Gesture, EDTItem Item, float Until)
        {
            Pose = Gesture;
            Prop = Item;
            PoseUntil = Until;
        }
    };

    class FRoster
    {
    public:
        TArray<FPerson> People;
        void Assign(int32 Seed, const TArray<int32>& Ids);
        FPerson* Find(int32 Id);
        const FPerson* Find(int32 Id) const;
        FString Respond(FPerson& P, int32 Speaker, EDTChat Chat, float Now);
        static void Notice(FPerson& P, int32 Subject, const FString& Incident, float Now);

    private:
        TMap<int32, int32> ById;
    };
}
