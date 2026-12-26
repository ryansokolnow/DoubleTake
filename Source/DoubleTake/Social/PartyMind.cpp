#include "Social/PartyMind.h"
#include "Social/PartyRoster.h"
#include "Social/DeckRoutes.h"
#include "Scenery/DeckPlan.h"
#include "DoubleTake.h"

namespace DTLife
{
    // Named spans in Nadine::SocialSpots. Reservations keep the arrival desks,
    // serving lanes, stair mouths and one another's standing room clear.
    struct FPlaces { int32 First, Last; };
    namespace Zone
    {
        static constexpr FPlaces Tap{0, 0}, Booth{1, 1}, Stove{2, 2}, Prep{3, 4}, Bar{5, 7};
        static constexpr FPlaces Floor{8, 12}, Salon{13, 15}, Dining{16, 20}, SalonAll{13, 21};
        static constexpr FPlaces Terrace{22, 24}, Bow{25, 30}, Arrival{31, 33}, Aft{34, 36};
        static constexpr FPlaces Rails{37, 42}, Service{43, 45}, Cabins{46, 48};
        static constexpr FPlaces Pad{49, 51}, Bridge{52, 54}, Sun{55, 60}, Stern{61, 63}, Fore{64, 66};
        static constexpr FPlaces Public{5, 66};
    }

    class FDirector
    {
    public:
        DTWalk::FDeckRoutes Routes;
        FRoster Roster;
        bool bDeck = false;
        FRandomStream Dice;
        TArray<FVector> Spots;
        TArray<uint8> Valid;
        TMap<int32, FDTSocialView> People;
        float Now = 0;
        EDTEvent Occasion = EDTEvent::None;
        float NextIncident = 0;
        float NextCaption = 0;
        int32 Tender = -1;
        int32 Photographer = -1;

        void Reset(int32 Seed, const TArray<int32>& Ids)
        {
            Now = NextCaption = 0;
            Tender = Photographer = -1;
            Occasion = EDTEvent::None;
            People.Reset();
            Dice.Initialize(Seed ^ 0x34f0261);
            NextIncident = Dice.FRandRange(11.f, 18.f);
            Routes.Reset();
            Roster.Assign(Seed, Ids);
            Spots = Nadine::SocialSpots();
            Valid.Reset();
            for (auto& Spot : Spots) Valid.Add(!bDeck || Routes.StandAt(Spot));
            for (auto& P : Roster.People)
            {
                P.Feet = Nadine::Start(0);
                P.bOnDeck = true;
                InitialPost(P);
                P.Start = P.LastProgress = P.Feet;
                if (P.Job == EJob::Bartender) Tender = P.Id;
                if (P.Job == EJob::Photographer) Photographer = P.Id;
            }
        }

        bool Visible(FVector A, FVector B) const { return !bDeck || Routes.Sight(A, B); }

        int32 Pick(FPerson& P, FPlaces Range, int32 Beside, bool bInitial)
        {
            int32 Choice = -1;
            double Best = 1e9;
            for (int32 I = Range.First; I <= Range.Last && Spots.IsValidIndex(I); ++I)
            {
                if (!Valid[I]) continue;
                if (Range.First == Zone::Public.First && Range.Last == Zone::Public.Last &&
                    ((I >= 43 && I <= 48) || (I >= 52 && I <= 54))) continue;
                if (bInitial && I >= 46 && I <= 47) continue;
                const FVector S = Spots[I];
                if (bDeck && I > 2 && !Routes.Reachable(P.Feet, S)) continue;
                double Score = P.Random.FRandRange(0., 120.);
                if (Beside >= 0)
                {
                    const double Dist = FVector::Distance(S, Spots[Beside]);
                    if (Dist < 85. || Dist > 212. || !Visible(S, Spots[Beside])) continue;
                    Score += Dist;
                }
                if (P.Destination == I && Range.First != Range.Last) Score += 320.;
                if (!bInitial) Score += 0.025 * FVector::Distance(P.Feet, S);
                bool bTaken = false;
                for (const auto& Q : Roster.People)
                {
                    if (P.Id == Q.Id || Q.Destination < 0) continue;
                    if (FVector::DistSquared(Spots[Q.Destination], S) < 80. * 80.)
                    {
                        bTaken = true;
                        break;
                    }
                    if (!bInitial && FVector::DistSquared(Q.Feet, S) < 86. * 86.) Score += 180.;
                }
                if (bTaken || Score >= Best) continue;
                Best = Score;
                Choice = I;
            }
            return Choice;
        }

        void Assign(FPerson& P, int32 Slot, EVisit Visit, bool bInitial)
        {
            P.Together = -1;
            P.Destination = Slot;
            P.Visit = Visit;
            P.bOrdered = false;
            P.ChatUntil = -1;
            P.Circle = -1;
            P.Arrived = bInitial ? Now : -1.f;
            P.DepartAt = Now + P.Random.FRandRange(6.f, 16.f);
            P.LastStep = Now;
            P.LastProgress = P.Feet;
            if (bInitial) P.Feet = Spots[Slot];
            else ++P.Leg;
        }

        void Send(FPerson& P, EVisit Activity, FPlaces Range, bool bInitial = false)
        {
            int32 Slot = Pick(P, Range, -1, bInitial);
            if (Slot < 0)
            {
                Range = Zone::Public;
                Slot = Pick(P, Range, -1, bInitial);
                Activity = P.IsGuest() ? EVisit::Mingle : EVisit::Inspect;
            }
            if (Slot < 0)
            {
                P.DepartAt = Now + 3.f;
                if (bInitial)
                {
                    UE_LOG(LogDoubleTake, Warning, TEXT("No free social spot for %d."), P.Id);
                    P.Feet = Nadine::Start(P.Id % 4);
                }
                return;
            }
            Assign(P, Slot, Activity, bInitial);
            if (bInitial || !P.IsGuest() || P.NextInvitation > Now) return;

            // Friends occasionally agree on a shared destination rather than
            // moving to the very same point. Let a conversation finish first.
            P.NextInvitation = Now + P.Random.FRandRange(12.f, 26.f);
            FPerson* Q = Roster.Find(P.Friend);
            if (!Q || !Q->CanLeave(Now) || Q->Together >= 0 || Q->Arrived < 0 ||
                (!Q->IsGuest() && Q->Job != EJob::Assistant) ||
                FVector::DistSquared(P.Feet, Q->Feet) > 410. * 410.) return;
            const int32 CompanionSlot = Pick(*Q, Range, Slot, false);
            if (CompanionSlot < 0) return;
            Assign(*Q, CompanionSlot, Activity, false);
            P.Together = Q->Id;
            Q->Together = P.Id;
            Q->NextInvitation = P.NextInvitation;
        }

        void InitialPost(FPerson& P)
        {
            switch (P.Job)
            {
            case EJob::Bartender: Send(P, EVisit::TendBar, Zone::Tap, true); break;
            case EJob::DJ: Send(P, EVisit::Spin, Zone::Booth, true); break;
            case EJob::Chef: Send(P, EVisit::Cook, Zone::Stove, true); break;
            case EJob::Waiter:
                P.bLoaded = P.Random.FRand() < 0.65f;
                if (P.bLoaded) Send(P, EVisit::Deliver, Zone::Dining, true);
                else Send(P, EVisit::Restock, Zone::Prep, true);
                break;
            case EJob::Crew: Send(P, EVisit::Inspect, Zone::Service, true); break;
            case EJob::Photographer: Send(P, EVisit::Picture, Zone::Terrace, true); break;
            case EJob::Host: Send(P, EVisit::Welcome, Zone::Arrival, true); break;
            case EJob::Guard: Send(P, EVisit::Patrol, Zone::Rails, true); break;
            case EJob::Assistant: Send(P, EVisit::Read, Zone::Salon, true); break;
            case EJob::Star: Send(P, EVisit::Mingle, Zone::Salon, true); break;
            case EJob::Guest:
            {
                // Adjacent friends meet at the start and can head off together.
                FPerson* Q = Roster.Find(P.Friend);
                int32 Slot = -1;
                if (Q && Q->Destination >= 0)
                {
                    Slot = Pick(P, Zone::Public, Q->Destination, true);
                    if (Slot >= 0)
                    {
                        Assign(P, Slot, Q->Visit, true);
                        P.NextInvitation = Q->NextInvitation = 0;
                    }
                }
                if (Slot < 0)
                {
                    switch (P.Random.RandRange(0, 6))
                    {
                    case 0: Send(P, EVisit::Order, Zone::Bar, true); break;
                    case 1: Send(P, EVisit::Dance, Zone::Floor, true); break;
                    case 2: Send(P, EVisit::SeaView, Zone::Sun, true); break;
                    case 3: Send(P, EVisit::Mingle, Zone::Bow, true); break;
                    case 4: Send(P, EVisit::Mingle, Zone::Aft, true); break;
                    default: Send(P, EVisit::Mingle, Zone::SalonAll, true); break;
                    }
                }
                if (P.Visit != EVisit::Order && P.Random.FRand() < 0.38f) P.DrinkUntil = P.Random.FRandRange(18.f, 49.f);
                break;
            }
            }
        }

        void NextPost(FPerson& P)
        {
            switch (P.Job)
            {
            case EJob::Chef: Send(P, EVisit::Cook, Zone::Stove); break;
            case EJob::DJ: Send(P, EVisit::Spin, Zone::Booth); break;
            case EJob::Bartender: Send(P, EVisit::TendBar, Zone::Tap); break;
            case EJob::Waiter:
                if (!P.bLoaded) Send(P, EVisit::Restock, Zone::Prep);
                else Send(P, EVisit::Deliver, Occasion == EDTEvent::Supper || P.Random.FRand() > 0.4f ?
                          Zone::Dining : Zone::Terrace);
                break;
            case EJob::Crew:
                if (Occasion == EDTEvent::Blackout) Send(P, EVisit::Inspect, Zone::SalonAll);
                else
                {
                    static constexpr FPlaces Stops[] = {Zone::Bridge, Zone::Pad, Zone::Rails, Zone::Cabins, Zone::Service};
                    Send(P, EVisit::Inspect, Stops[P.Leg % UE_ARRAY_COUNT(Stops)]);
                }
                break;
            case EJob::Photographer:
            {
                static constexpr FPlaces Stops[] = {Zone::Floor, Zone::Pad, Zone::SalonAll, Zone::Bow, Zone::Aft};
                Send(P, EVisit::Picture, Occasion == EDTEvent::Photo ? Zone::Terrace : Stops[P.Leg % UE_ARRAY_COUNT(Stops)]);
                break;
            }
            case EJob::Assistant:
            {
                const FPerson* Star = Roster.Find(P.Friend);
                const int32 NearbySlot = Star && Star->Destination >= 0 ? Pick(P, Zone::Public, Star->Destination, false) : -1;
                if (NearbySlot >= 0) Assign(P, NearbySlot, EVisit::Read, false);
                else Send(P, EVisit::Read, P.Leg % 2 ? Zone::Salon : Zone::Fore);
                break;
            }
            case EJob::Host:
                if (Occasion == EDTEvent::Supper) Send(P, EVisit::Welcome, Zone::Dining);
                else Send(P, EVisit::Welcome, P.Leg % 2 ? Zone::Arrival : Zone::Terrace);
                break;
            case EJob::Guard:
            {
                static constexpr FPlaces Stops[] = {Zone::Arrival, Zone::SalonAll, Zone::Fore, Zone::Bridge, Zone::Rails};
                Send(P, EVisit::Patrol, Stops[P.Leg % UE_ARRAY_COUNT(Stops)]);
                break;
            }
            default:
            {
                const float Roll = P.Random.FRand();
                if (Occasion == EDTEvent::Photo && Roll < 0.62f) Send(P, EVisit::Mingle, Zone::Bow);
                else if (Occasion == EDTEvent::Supper && Roll < 0.58f) Send(P, EVisit::Supper, Zone::Dining);
                else if (Occasion == EDTEvent::LastCall && Roll < 0.5f) Send(P, EVisit::Order, Zone::Bar);
                else if (Now < P.IrritatedUntil) Send(P, EVisit::SeaView, Zone::Sun);
                else if (P.DrinkUntil <= Now && Roll < 0.28f) Send(P, EVisit::Order, Zone::Bar);
                else if (Roll < 0.36f) Send(P, EVisit::Dance, Zone::Floor);
                else if (Roll < 0.51f) Send(P, EVisit::SeaView, P.Leg % 2 ? Zone::Sun : Zone::Bow);
                else if (Roll < 0.77f) Send(P, EVisit::Mingle, Zone::SalonAll);
                else if (Roll < 0.86f) Send(P, EVisit::Search, Zone::Cabins);
                else Send(P, EVisit::Mingle, P.Leg % 2 ? Zone::Aft : Zone::Terrace);
                break;
            }
            }
        }

        void React(FPerson& P)
        {
            if (!P.CanLeave(Now) || Occasion == EDTEvent::None) return;
            const float Until = Now + P.Random.FRandRange(1.2f, 3.8f);
            switch (Occasion)
            {
            case EDTEvent::Toast:
                if (P.Job == EJob::Bartender) P.Perform(EDTGesture::Serve, EDTItem::Bottle, Until);
                else if (P.DrinkUntil > Now) P.Perform(EDTGesture::Drink, EDTItem::Drink, Until);
                else if (P.IsGuest() || P.Job == EJob::Host) P.Perform(EDTGesture::Wave, EDTItem::None, Until);
                break;
            case EDTEvent::Photo:
                if (P.Job == EJob::Photographer) P.Perform(EDTGesture::Photo, EDTItem::Camera, Until);
                else if (P.IsGuest()) P.Perform(EDTGesture::Wave, EDTItem::None, Until);
                break;
            case EDTEvent::Blackout:
                if (P.Job == EJob::Crew || P.Job == EJob::Guard) P.Perform(EDTGesture::Radio, EDTItem::Radio, Until);
                else P.Perform(EDTGesture::Check, EDTItem::None, Until);
                break;
            case EDTEvent::Supper:
                if (P.Job == EJob::Waiter && P.bLoaded) P.Perform(EDTGesture::Serve, EDTItem::Tray, Until);
                else if (P.Job == EJob::Chef) P.Perform(EDTGesture::Serve, EDTItem::Food, Until);
                break;
            case EDTEvent::LastCall:
                if (P.Job == EJob::Bartender) P.Perform(EDTGesture::Wave, EDTItem::Bottle, Until);
                else if (P.Job == EJob::Host) P.Perform(EDTGesture::Check, EDTItem::Book, Until);
                break;
            default: break;
            }
            if (!P.Stationed() && P.Arrived >= 0 && Occasion != EDTEvent::Toast)
                P.DepartAt = FMath::Min(P.DepartAt, Until + P.Random.FRandRange(0.f, 3.f));
        }

        void Aside(FPerson& P, FDTSocialIntent& I, const FString& Text)
        {
            if (Now < NextCaption || Now < P.NextAside || !I.Remark.IsEmpty()) return;
            I.Remark = Text;
            NextCaption = Now + 0.9f;
            P.NextAside = Now + P.Random.FRandRange(10.f, 25.f);
        }

        int32 Neighbor(const FPerson& P, double Radius) const
        {
            int32 Best = -1;
            double Score = 1e8;
            for (const auto& Pair : People)
            {
                const auto& Q = Pair.Value;
                if (P.Id == Q.Id || Q.bBusy || FMath::Abs(Q.Feet.Z - P.Feet.Z) > 65.) continue;
                const double Dist = FVector::Distance(P.Feet, Q.Feet);
                if (Dist > Radius || Dist < 36.) continue;
                const double Cost = Dist - (P.Friend == Q.Id ? 100. : 0.) - (Q.Gesture == EDTGesture::Talk ? 25. : 0.);
                if (Cost >= Score || !Visible(P.Feet, Q.Feet)) continue;
                Score = Cost;
                Best = Q.Id;
            }
            return Best;
        }

        void Converse(FPerson& P, FDTSocialIntent& I)
        {
            if (Now < P.IrritatedUntil || Now < P.SpeakingUntil) return;
            if (Now >= P.ChatUntil && Now >= P.NextChat)
            {
                P.Circle = Neighbor(P, 216.);
                P.ChatUntil = P.Circle < 0 ? -1.f : Now + P.Random.FRandRange(3.1f, 7.5f);
                P.NextChat = FMath::Max(Now, P.ChatUntil) + P.Random.FRandRange(0.8f, 3.1f);
            }
            const FDTSocialView* Q = Now < P.ChatUntil ? People.Find(P.Circle) : nullptr;
            if (!Q || Q->bBusy || FVector::DistSquared(P.Feet, Q->Feet) > 238. * 238. || !Visible(P.Feet, Q->Feet))
            {
                P.ChatUntil = -1;
                return;
            }
            I.Face = Q->Feet;
            const bool bSpeaking = (FMath::FloorToInt(Now * 0.56f) % 2 == 0) == (P.Id < Q->Id);
            if (bSpeaking) I.Gesture = EDTGesture::Talk;
            if (P.Friend == P.Circle && Now - P.LastReunion > 35.f)
            {
                if (const auto* Known = Roster.Find(P.Circle))
                {
                    I.Gesture = EDTGesture::Wave;
                    Aside(P, I, FString::Printf(TEXT("%s! Over here, I saved you a place."), *Known->Card.Name));
                    P.LastReunion = Now;
                }
            }
            else if (bSpeaking && Now >= P.NextAside && Now >= NextCaption)
            {
                static const TCHAR* Lines[] = {
                    TEXT("I swear the pianist was steering earlier."),
                    TEXT("The captain confiscated my mixtape."),
                    TEXT("Who ordered a birthday cake for a boat?"),
                    TEXT("That photo cannot end up in a magazine."),
                    TEXT("I lost my sunglasses. Have you seen them?"),
                    TEXT("Is it rude to ask for a third dessert?"),
                    TEXT("There's a much better breeze upstairs."),
                    TEXT("They've been playing the B-side all evening.")
                };
                if (P.Random.FRand() < 0.35f)
                    Aside(P, I, FString::Printf(TEXT("%s put me on the list."), *P.Card.Sponsor));
                else Aside(P, I, Lines[P.Random.RandRange(0, UE_ARRAY_COUNT(Lines) - 1)]);
            }
        }

        EDTItem InHand(const FPerson& P) const
        {
            switch (P.Job)
            {
            case EJob::Photographer: return EDTItem::Camera;
            case EJob::Guard: return EDTItem::Radio;
            case EJob::Waiter: return P.bLoaded ? EDTItem::Tray : EDTItem::None;
            case EJob::Crew: return P.Leg % 2 == 0 ? EDTItem::Towel : EDTItem::Radio;
            case EJob::Assistant: case EJob::Host: return EDTItem::Book;
            case EJob::Bartender: return EDTItem::Bottle;
            default: return Now < P.DrinkUntil ? EDTItem::Drink : EDTItem::None;
            }
        }

        void AtStop(FPerson& P, FDTSocialIntent& I)
        {
            const float Here = Now - P.Arrived;
            const bool bBeat = FMath::Fmod(Here, 5.5f) < 1.7f;
            switch (P.Visit)
            {
            case EVisit::TendBar:
                I.Face = P.Feet + FVector(0, 200, 0);
                I.Gesture = bBeat ? EDTGesture::Serve : EDTGesture::Idle;
                Aside(P, I, TEXT("Peach fizz, blood orange, or something with ice?"));
                break;
            case EVisit::Spin:
                I.Face = P.Feet + FVector(200, 0, 0);
                I.Gesture = bBeat ? EDTGesture::Use : EDTGesture::Dance;
                break;
            case EVisit::Cook:
                I.Face = P.Feet + FVector(0, -200, 0);
                I.Gesture = bBeat ? EDTGesture::Serve : EDTGesture::Use;
                I.Item = bBeat ? EDTItem::Food : EDTItem::None;
                Aside(P, I, TEXT("Service! Take the little plates first."));
                break;
            case EVisit::Restock:
                I.Face = P.Feet + FVector(0, -200, 0);
                I.Gesture = EDTGesture::Use;
                if (Here > 1.5f) P.bLoaded = true;
                break;
            case EVisit::Deliver:
                I.Gesture = EDTGesture::Serve;
                if (const auto* Recipient = People.Find(Neighbor(P, 198.)))
                {
                    I.Face = Recipient->Feet;
                    if (Here > 2.f && P.bLoaded)
                    {
                        if (auto* Guest = Roster.Find(Recipient->Id); Guest && Guest->IsGuest())
                            Guest->DrinkUntil = Now + P.Random.FRandRange(24.f, 47.f);
                        P.bLoaded = false;
                    }
                }
                if (Here > 3.f) P.bLoaded = false;
                Aside(P, I, TEXT("Something cold for the table?"));
                break;
            case EVisit::Order:
                if (auto* Bar = Roster.Find(Tender); Bar && Bar->bOnDeck && !Bar->bBusy &&
                    FVector::DistSquared(P.Feet, Bar->Feet) < 330. * 330. && Visible(P.Feet, Bar->Feet))
                {
                    I.Face = Bar->Feet;
                    if (!P.bOrdered)
                    {
                        I.Gesture = EDTGesture::Talk;
                        Aside(P, I, TEXT("Could I get a peach fizz?"));
                        if (Here > 2.1f && Bar->CanLeave(Now))
                        {
                            Bar->Perform(EDTGesture::Serve, EDTItem::Drink, Now + 1.5f);
                            P.bOrdered = true;
                            P.DrinkUntil = Now + P.Random.FRandRange(24.f, 49.f);
                            P.Perform(EDTGesture::Drink, EDTItem::Drink, Now + 2.3f);
                        }
                    }
                    else Converse(P, I);
                }
                break;
            case EVisit::Dance:
                I.Gesture = EDTGesture::Dance;
                I.Face = Spots[Zone::Booth.First];
                break;
            case EVisit::Picture:
                I.Gesture = bBeat ? EDTGesture::Photo : EDTGesture::Check;
                if (const auto* Subject = People.Find(Neighbor(P, 650.))) I.Face = Subject->Feet;
                Aside(P, I, TEXT("Everybody in! I've only got two frames left."));
                break;
            case EVisit::Inspect:
                I.Gesture = P.Leg % 2 ? EDTGesture::Radio : EDTGesture::Use;
                break;
            case EVisit::Patrol:
                if (const auto* Guest = People.Find(Neighbor(P, 500.))) I.Face = Guest->Feet;
                I.Gesture = bBeat ? EDTGesture::Radio : EDTGesture::Idle;
                break;
            case EVisit::SeaView:
                I.Face = P.Feet + FVector(45, P.Feet.Y < 0 ? -200 : 200, 0);
                if (Here > 3.f) Converse(P, I);
                break;
            case EVisit::Read: case EVisit::Search:
                I.Gesture = EDTGesture::Check;
                if (P.Visit == EVisit::Search) I.Item = EDTItem::Invitation;
                if (Here > 3.f) Converse(P, I);
                break;
            case EVisit::Welcome:
                I.Face = P.Feet - FVector(200, 0, 0);
                if (bBeat) I.Gesture = EDTGesture::Wave;
                Converse(P, I);
                break;
            case EVisit::Supper:
                if (bBeat) I.Item = EDTItem::Food;
                Converse(P, I);
                break;
            default:
                if (I.Item == EDTItem::Drink && bBeat) I.Gesture = EDTGesture::Drink;
                Converse(P, I);
                break;
            }
        }

        void Travel(FPerson& P, FDTSocialIntent& I)
        {
            if (!Spots.IsValidIndex(P.Destination)) return;
            const FVector Goal = Spots[P.Destination];
            I.Goal = Goal;
            if (FVector::DistSquared(P.Feet, Goal) < 37. * 37. && Visible(P.Feet, Goal))
            {
                if (P.Arrived < 0)
                {
                    P.Arrived = Now;
                    const bool bShortStop = P.Visit == EVisit::Restock || P.Visit == EVisit::Deliver ||
                        P.Visit == EVisit::Inspect || P.Visit == EVisit::Patrol;
                    const float Dwell = bShortStop ? P.Random.FRandRange(4.f, 8.f) : P.Random.FRandRange(8.f, 18.f);
                    P.DepartAt = Now + Dwell;
                    P.Together = -1;
                }
                AtStop(P, I);
                return;
            }
            P.Arrived = -1;
            if (FVector::DistSquared(P.LastProgress, P.Feet) > 40. * 40.)
            {
                P.LastProgress = P.Feet;
                P.LastStep = Now;
            }
            // A closed door can make an old destination unreachable. Release
            // the reservation and pick a visit on the current side of the door.
            if (Now - P.LastStep > 5.5f && !P.Stationed())
            {
                P.LastStep = Now;
                NextPost(P);
                return;
            }
            I.Speed = Now < P.RushUntil ? 315.f : P.Pace;
            if (P.Together >= 0 && Now >= P.RushUntil)
            {
                const auto* Q = Roster.Find(P.Together);
                if (Q && Q->Together == P.Id && Q->CanLeave(Now))
                {
                    I.Speed = FMath::Min(P.Pace, Q->Pace);
                    const bool bAhead = FVector::DistSquared(P.Feet, Goal) < FVector::DistSquared(Q->Feet, Goal);
                    if (bAhead && FVector::DistSquared(P.Feet, Q->Feet) > 190. * 190.) I.Speed *= 0.6f;
                }
                else P.Together = -1;
            }
        }

        void JoinIn(FPerson& P)
        {
            // Read public poses from the previous update. This also lets two
            // strangers start a conversation without requiring a UI command.
            if (!P.IsGuest() || P.Arrived < 0 || !P.CanLeave(Now) || P.IrritatedUntil > Now ||
                P.NextReaction > Now || Occasion == EDTEvent::Blackout) return;
            const FDTSocialView* Self = People.Find(P.Id);
            if (!Self) return;
            const FVector Forward = FRotator(0, Self->Yaw, 0).Vector();
            const FDTSocialView* Partner = nullptr;
            double Best = 260.;
            for (const auto& Pair : People)
            {
                const auto& Q = Pair.Value;
                if (Q.Id == P.Id || Q.bBusy) continue;
                if (Q.Gesture != EDTGesture::Wave && Q.Gesture != EDTGesture::Dance &&
                    !(Q.Gesture == EDTGesture::Photo && Q.Item == EDTItem::Camera) &&
                    !(Q.Gesture == EDTGesture::Drink && Q.Item == EDTItem::Drink && P.DrinkUntil > Now)) continue;
                const FVector Offset = Q.Feet - P.Feet;
                const double Dist = Offset.Size2D();
                if (Dist < 42. || Dist > Best || FMath::Abs(Offset.Z) > 62.) continue;
                if (FVector::DotProduct(Forward, Offset) < -0.18 * Dist) continue;
                if ((Q.Gesture == EDTGesture::Photo || Q.Gesture == EDTGesture::Wave) &&
                    FVector::DotProduct(FRotator(0, Q.Yaw, 0).Vector(), -Offset) < 0.53 * Dist) continue;
                if (!Visible(P.Feet, Q.Feet)) continue;
                Partner = &Q;
                Best = Dist;
            }
            if (!Partner) return;
            P.Addressee = Partner->Id;
            P.NextReaction = Now + P.Random.FRandRange(14.f, 27.f);
            P.ChatUntil = -1.f;
            if (Partner->Gesture == EDTGesture::Dance && P.Temper != ETemper::Shy && P.Temper != ETemper::Discreet)
                P.Perform(EDTGesture::Dance, EDTItem::None, Now + P.Random.FRandRange(3.5f, 6.1f));
            else if (Partner->Gesture == EDTGesture::Drink)
                P.Perform(EDTGesture::Drink, EDTItem::Drink, Now + 2.2f);
            else P.Perform(EDTGesture::Wave, EDTItem::None, Now + 1.65f);
            P.SpeakingUntil = P.PoseUntil;
        }

        void Incident()
        {
            if (Now < NextIncident || Roster.People.IsEmpty()) return;
            NextIncident = Now + Dice.FRandRange(13.f, 23.f);
            const int32 First = Dice.RandRange(0, Roster.People.Num() - 1);
            for (int32 N = 0; N < Roster.People.Num(); ++N)
            {
                auto& P = Roster.People[(First + N) % Roster.People.Num()];
                if (!P.CanLeave(Now) || !P.IsGuest() || P.Destination < 0) continue;
                // Innocent but observable red herrings. Never assign a narrative
                // accusation to someone who isn't performing the behavior.
                if (P.Arrived < 0 && FVector::DistSquared(P.Feet, Spots[P.Destination]) > 610. * 610.)
                    P.RushUntil = Now + 2.55f;
                else P.Perform(EDTGesture::Radio, EDTItem::Radio, Now + 2.45f);
                Suspicious = P.Id;
                break;
            }
        }

        int32 Suspicious = -1;
        void Update(float Seconds, EDTEvent Event, const TArray<FDTSocialView>& All, TMap<int32, FDTSocialIntent>& Out)
        {
            Out.Reset();
            Routes.Observe(All);
            const bool bChange = Occasion != Event;
            Now = Seconds;
            Occasion = Event;
            People.Reset();
            for (const auto& V : All) People.Add(V.Id, V);
            for (auto& P : Roster.People)
            {
                const auto* V = People.Find(P.Id);
                P.bOnDeck = V != nullptr;
                if (!V) continue;
                P.Feet = V->Feet;
                P.bBusy = V->bBusy;
                if (bChange) React(P);
                JoinIn(P);
            }
            Suspicious = -1;
            Incident();
            for (auto& P : Roster.People)
            {
                if (!P.bOnDeck) continue;
                FDTSocialIntent I;
                I.Goal = P.Feet;
                I.Item = InHand(P);
                if (P.CanLeave(Now))
                {
                    if (P.Arrived >= 0 && Now >= P.DepartAt && !P.Stationed()) NextPost(P);
                    Travel(P, I);
                }
                else
                {
                    P.LastStep = Now;
                    if (Now < P.SpeakingUntil)
                    {
                        const auto* Listener = People.Find(P.Addressee);
                        if (Listener && FVector::DistSquared(Listener->Feet, P.Feet) < 750. * 750.)
                            I.Face = Listener->Feet;
                        I.Gesture = EDTGesture::Talk;
                    }
                    if (Now < P.PoseUntil)
                    {
                        I.Gesture = P.Pose;
                        if (P.Prop != EDTItem::None) I.Item = P.Prop;
                        if (Occasion == EDTEvent::Photo && I.Face.IsZero() && P.Id != Photographer)
                            if (const auto* Lens = People.Find(Photographer)) I.Face = Lens->Feet;
                    }
                }
                if (P.Id == Suspicious)
                {
                    if (I.Speed > 300.f)
                    {
                        I.Observable = TEXT("running through the party");
                        I.Remark = TEXT("Wait! I left my wallet!");
                    }
                    else if (I.Gesture == EDTGesture::Radio)
                    {
                        I.Observable = TEXT("using a crew radio in guest clothes");
                        I.Remark = TEXT("Hello? I found this by the bar.");
                    }
                }
                Out.Add(P.Id, MoveTemp(I));
            }
        }
    };
}

struct FPartyMind::FImpl : DTLife::FDirector {};

FPartyMind::FPartyMind() : Impl(MakeUnique<FImpl>()) {}
FPartyMind::~FPartyMind() = default;

void FPartyMind::Build(UWorld* World)
{
    Impl->Routes.Build(World);
    Impl->bDeck = World != nullptr;
}

void FPartyMind::Reset(int32 Seed, const TArray<int32>& Ids)
{
    Impl->Reset(Seed, Ids);
}

FDTIdentity FPartyMind::Identity(int32 Id) const
{
    const auto* P = Impl->Roster.Find(Id);
    return P ? P->Card : FDTIdentity{};
}

int32 FPartyMind::Look(int32 Id) const
{
    const auto* P = Impl->Roster.Find(Id);
    return P ? P->Look : 0;
}

FVector FPartyMind::Start(int32 Id) const
{
    const auto* P = Impl->Roster.Find(Id);
    return P ? P->Start : FVector::ZeroVector;
}

void FPartyMind::Think(float Seconds, EDTEvent Event, const TArray<FDTSocialView>& All, TMap<int32, FDTSocialIntent>& Out)
{
    Impl->Update(Seconds, Event, All, Out);
}

FString FPartyMind::Talk(int32 Id, int32 Speaker, EDTChat Chat, float Seconds)
{
    auto* P = Impl->Roster.Find(Id);
    return P ? Impl->Roster.Respond(*P, Speaker, Chat, Seconds) : FString();
}

void FPartyMind::Witness(int32 Id, int32 Subject, const FString& Incident, float Seconds)
{
    if (auto* P = Impl->Roster.Find(Id)) DTLife::FRoster::Notice(*P, Subject, Incident, Seconds);
}

FVector FPartyMind::Advance(int32 Id, FVector Feet, FVector Goal, float Speed, float Dt)
{
    return Impl->Routes.Advance(Id, Feet, Goal, Speed, Dt);
}

bool FPartyMind::Reachable(FVector From, FVector To) const
{
    return Impl->Routes.Reachable(From, To);
}
