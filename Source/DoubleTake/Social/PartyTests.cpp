#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Social/PartyMind.h"
#include "Social/PartyRoster.h"
#include "Social/DeckWalk.h"
#include "Scenery/DeckPlan.h"
#include "Scenery/DeckStructure.h"
#include "Engine/World.h"
#include "Components/BoxComponent.h"
#include "Misc/ScopeExit.h"

namespace DTPartyTests
{
    constexpr float TestSeconds = 240.f;
    constexpr auto Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter;

    static TArray<int32> MakeIds(int32 Count)
    {
        TArray<int32> Ids;
        for (int32 I = 0; I < Count; ++I) Ids.Add(539 + I * 1987);
        return Ids;
    }

    static EDTEvent Cue(float Seconds)
    {
        if (Seconds >= DTPartyTests::TestSeconds - 25) return EDTEvent::LastCall;
        if (Seconds >= 102 && Seconds < 124) return EDTEvent::Supper;
        if (Seconds >= 70 && Seconds < 81) return EDTEvent::Blackout;
        if (Seconds >= 38 && Seconds < 55) return EDTEvent::Photo;
        if (Seconds >= 18 && Seconds < 27) return EDTEvent::Toast;
        return EDTEvent::None;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTPartyRosterSpec, "DoubleTake.Social.Manifest", DTPartyTests::Flags)
bool FDTPartyRosterSpec::RunTest(const FString& Parameters)
{
    FPartyMind Life;
    TSet<FString> Headliners;
    for (int32 Seed = 1; Seed <= 96; ++Seed)
    {
        const auto Ids = DTPartyTests::MakeIds(Seed % 3 == 0 ? 36 : (Seed % 3 == 1 ? 14 : 22));
        Life.Reset(Seed, Ids);
        TSet<FString> Names, Seals, Jobs;
        TSet<int32> Faces;
        TArray<FVector> Spawns;
        for (int32 Id : Ids)
        {
            const auto Card = Life.Identity(Id);
            const FVector Here = Life.Start(Id);
            if (Card.Serial.Len() != 6 || Card.Serial[1] != TCHAR('-') || !Card.Serial.Right(4).IsNumeric() ||
                Card.Name.IsEmpty() || Card.Name.Len() > 24 || Card.Sponsor.IsEmpty() || Card.Occupation.IsEmpty() ||
                Names.Contains(Card.Name) || Seals.Contains(Card.Serial) || Faces.Contains(Life.Look(Id)) ||
                Here.ContainsNaN() || Here.IsZero())
            {
                AddError(FString::Printf(TEXT("Invalid guest identity or spawn in seed %d, attendee %d"), Seed, Id));
                return false;
            }
            for (const FVector& Other : Spawns)
            {
                if (FVector::Distance(Here, Other) < 79.)
                {
                    AddError(FString::Printf(TEXT("Overlapping social starts in seed %d"), Seed));
                    return false;
                }
            }
            Names.Add(Card.Name);
            Seals.Add(Card.Serial);
            Jobs.Add(Card.Occupation);
            Faces.Add(Life.Look(Id));
            Spawns.Add(Here);
        }
        for (const TCHAR* Required : {TEXT("Bartender"), TEXT("Chef"), TEXT("Waiter"), TEXT("Yacht crew"),
                                     TEXT("Photographer"), TEXT("Private assistant"), TEXT("Disc jockey"),
                                     TEXT("Party organizer"), TEXT("House security")})
        {
            if (!Jobs.Contains(Required))
            {
                AddError(FString::Printf(TEXT("Missing %s in seed %d"), Required, Seed));
                return false;
            }
        }
        const auto Before = Life.Identity(Ids[0]);
        Headliners.Add(Before.Name);
        Life.Reset(Seed, Ids);
        const auto After = Life.Identity(Ids[0]);
        if (Before.Serial != After.Serial || Before.Name != After.Name || Before.Sponsor != After.Sponsor)
        {
            AddError(TEXT("Manifest changed while replaying the same seed."));
            return false;
        }
    }
    TestTrue(TEXT("Round seed changes the attendee list"), Headliners.Num() > 65);
    TestTrue(TEXT("Unknown identity is empty"), Life.Identity(-9).Name.IsEmpty());
    Life.Reset(42, {53, 53, -8, 0, 21});
    TestTrue(TEXT("Duplicate and invalid IDs ignored"), Life.Identity(0).Name.IsEmpty() && !Life.Identity(21).Name.IsEmpty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTPartyDialogueSpec, "DoubleTake.Social.Memory", DTPartyTests::Flags)
bool FDTPartyDialogueSpec::RunTest(const FString& Parameters)
{
    FPartyMind Life;
    const auto Ids = DTPartyTests::MakeIds(22);
    Life.Reset(17, Ids);
    const int32 Id = Ids[1], A = 41, B = 42;
    const FString Hello = Life.Talk(Id, A, EDTChat::Greet, 0);
    TestFalse(TEXT("Greeting available"), Hello.IsEmpty());
    const auto Card = Life.Identity(Id);
    TestTrue(TEXT("Identity presentation includes seal"), Life.Talk(Id, A, EDTChat::ID, 1).Contains(Card.Serial));
    FString Annoyed;
    for (int32 I = 0; I < 5; ++I) Annoyed = Life.Talk(Id, A, EDTChat::Question, I + 2.f);
    TestNotEqual(TEXT("Check fatigue remembers the speaker"), Annoyed, Life.Talk(Id, B, EDTChat::Question, 7));
    TestNotEqual(TEXT("Check fatigue fades"), Annoyed, Life.Talk(Id, A, EDTChat::Question, 40));
    const FString Report = TEXT("hiding a radio");
    Life.Witness(Id, B, Report, 44);
    TestTrue(TEXT("A recent witness can describe the incident"), Life.Talk(Id, A, EDTChat::Gossip, 45).Contains(Report));
    TestFalse(TEXT("Memory expires"), Life.Talk(Id, A, EDTChat::Gossip, 79).Contains(Report));
    Life.Talk(Id, A, EDTChat::Accuse, 83);
    TestNotEqual(TEXT("Being accused changes a greeting"), Life.Talk(Id, A, EDTChat::Greet, 84), Hello);
    Life.Reset(17, Ids);
    TestEqual(TEXT("Rematch clears grudges"), Life.Talk(Id, A, EDTChat::Greet, 0), Hello);
    for (const auto Chat : {EDTChat::Question, EDTChat::Serve, EDTChat::Offer, EDTChat::Accuse, EDTChat::Release})
        TestFalse(TEXT("Contextual reply is present"), Life.Talk(Id, A, Chat, 5).IsEmpty());
    TestTrue(TEXT("No dialogue invented for a player"), Life.Talk(100, A, EDTChat::ID, 9).IsEmpty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTPartyInvitationSpec, "DoubleTake.Social.JoinIn", DTPartyTests::Flags)
bool FDTPartyInvitationSpec::RunTest(const FString& Parameters)
{
    FPartyMind Life;
    const auto Ids = DTPartyTests::MakeIds(20);
    Life.Reset(848, Ids);
    const int32* Id = Ids.FindByPredicate([&Life](int32 Probe) { return Life.Identity(Probe).Outfit == EDTOutfit::Guest; });
    if (!Id) return false;
    FDTSocialView Guest, Visitor;
    Guest.Id = *Id;
    Guest.Feet = Life.Start(*Id);
    Guest.Yaw = 0;
    Visitor.Id = 17;
    Visitor.Yaw = 180;
    Visitor.Gesture = EDTGesture::Wave;
    TMap<int32, FDTSocialIntent> Out;
    auto Scene = [&](float At, const FVector& Offset)
    {
        Visitor.Feet = Guest.Feet + Offset;
        Life.Think(At, EDTEvent::None, {Guest, Visitor}, Out);
        return Out.FindChecked(Guest.Id).Gesture;
    };
    TestTrue(TEXT("No wave through the deck"), Scene(0, {105, 0, 310}) != EDTGesture::Wave);
    TestTrue(TEXT("No wave out of sight"), Scene(.2f, {-110, 0, 0}) != EDTGesture::Wave);
    TestTrue(TEXT("No wave from across the room"), Scene(.4f, {420, 0, 0}) != EDTGesture::Wave);
    Guest.bBusy = true;
    TestTrue(TEXT("A busy attendee is left alone"), Scene(.6f, {116, 0, 0}) != EDTGesture::Wave);
    Guest.bBusy = false;
    TestTrue(TEXT("A nearby wave is acknowledged"), Scene(.8f, {116, 0, 0}) == EDTGesture::Wave);
    TestTrue(TEXT("The guest faces the right person"), Out.FindChecked(Guest.Id).Face.Equals(Visitor.Feet));
    TestTrue(TEXT("Reciprocal waves cannot loop forever"), Scene(3.f, {116, 0, 0}) != EDTGesture::Wave);
    Life.Reset(848, Ids);
    Visitor.Gesture = EDTGesture::Photo;
    Visitor.Item = EDTItem::Camera;
    Visitor.Yaw = 0;
    TestTrue(TEXT("Camera is aimed away"), Scene(.2f, {120, 0, 0}) != EDTGesture::Wave);
    Visitor.Yaw = 180;
    TestTrue(TEXT("A guest poses for a nearby camera"), Scene(.4f, {120, 0, 0}) == EDTGesture::Wave);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTPartyScheduleSpec, "DoubleTake.Social.Schedules", DTPartyTests::Flags)
bool FDTPartyScheduleSpec::RunTest(const FString& Parameters)
{
    // Exercise the real director at its production cadence. To isolate decision
    // logic this test feeds direct travel between goals, without world collision.
    FPartyMind Life;
    int32 Calls = 0, Asides = 0, Incidents = 0, DrinkOrders = 0, Service = 0;
    TSet<uint64> MatchedWalkers;
    TSet<EDTGesture> Gestures;
    for (int32 Seed = 1; Seed <= 12; ++Seed)
    {
        const auto Ids = DTPartyTests::MakeIds(Seed % 2 == 0 ? 36 : 14);
        Life.Reset(Seed * 3571, Ids);
        TArray<FDTSocialView> Views;
        TMap<int32, FDTSocialIntent> Intent;
        TSet<int32> Travelers;
        for (const int32 Id : Ids)
        {
            FDTSocialView V;
            V.Id = Id;
            V.Feet = Life.Start(Id);
            V.Outfit = Life.Identity(Id).Outfit;
            Views.Add(V);
        }
        FDTSocialView Extra;
        Extra.Id = 7;
        Extra.Feet = Nadine::Start(0);
        Views.Add(Extra);
        for (int32 Tick = 0; Tick < FMath::RoundToInt(DTPartyTests::TestSeconds * 5); ++Tick)
        {
            const float Time = Tick * 0.2f;
            Views[0].bBusy = Tick >= 120 && Tick < 160;
            Life.Think(Time, DTPartyTests::Cue(Time), Views, Intent);
            ++Calls;
            if (Intent.Num() != Ids.Num() || Intent.Contains(7))
            {
                AddError(TEXT("Director emitted an intent for the wrong person."));
                return false;
            }
            for (int32 Index = 0; Index < Ids.Num(); ++Index)
            {
                auto& V = Views[Index];
                const auto* I = Intent.Find(V.Id);
                if (!I || I->Goal.ContainsNaN() || I->Face.ContainsNaN() || !FMath::IsFinite(I->Speed) ||
                    I->Speed < 0 || I->Speed > 315 || (V.bBusy && I->Speed != 0))
                {
                    AddError(FString::Printf(TEXT("Invalid social intent in seed %d, tick %d"), Seed, Tick));
                    return false;
                }
                if (!I->Observable.IsEmpty())
                {
                    ++Incidents;
                    if (I->Speed <= 300 && (I->Gesture != EDTGesture::Radio || I->Item != EDTItem::Radio))
                    {
                        AddError(TEXT("Incident has no matching visible behavior."));
                        return false;
                    }
                }
                if (!I->Remark.IsEmpty()) ++Asides;
                if (I->Gesture == EDTGesture::Drink && I->Item == EDTItem::Drink) ++DrinkOrders;
                if (I->Gesture == EDTGesture::Serve && I->Item == EDTItem::Drink) ++Service;
                if (I->Speed > 0)
                {
                    for (int32 J = 0; J < Index; ++J)
                    {
                        const auto& Other = Intent.FindChecked(Views[J].Id);
                        if (I->Speed != Other.Speed || I->Speed > 300.f) continue;
                        const double Gap = FVector::Distance(I->Goal, Other.Goal);
                        if (Gap > 80. && Gap < 214. && FVector::Distance(V.Feet, Views[J].Feet) < 285.)
                            MatchedWalkers.Add((uint64(V.Id) << 32) | uint64(Views[J].Id));
                    }
                    Travelers.Add(V.Id);
                    V.Feet = FMath::VInterpConstantTo(V.Feet, I->Goal, 0.2f, I->Speed);
                }
                Gestures.Add(I->Gesture);
                V.Gesture = I->Gesture;
                V.Item = I->Item;
            }
        }
        TestTrue(TEXT("Roaming attendees change locations"), Travelers.Num() >= Ids.Num() - 4);
    }
    AddInfo(FString::Printf(TEXT("%d director ticks across 12 rounds, %d remarks, %d incidents"), Calls, Asides, Incidents));
    TestTrue(TEXT("Innocent atypical behavior occurs"), Incidents > 70 && Incidents < 224);
    TestTrue(TEXT("Conversation is audible"), Asides > 100);
    TestTrue(TEXT("Attendees take a drink"), DrinkOrders > 60);
    TestTrue(TEXT("The bartender fills actual orders"), Service > 12);
    TestTrue(TEXT("Pairs travel at a shared pace toward adjacent destinations"), MatchedWalkers.Num() > 4);
    for (const auto Activity : {EDTGesture::Drink, EDTGesture::Dance, EDTGesture::Talk, EDTGesture::Photo,
                                EDTGesture::Check, EDTGesture::Serve, EDTGesture::Radio, EDTGesture::Wave})
        TestTrue(TEXT("Expected party activity"), Gestures.Contains(Activity));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTPartyRouteSpec, "DoubleTake.Social.Navigation", DTPartyTests::Flags)
bool FDTPartyRouteSpec::RunTest(const FString& Parameters)
{
    using namespace DTWalk;
    FGrid Grid;
    bool bOpen = false;
    auto Height = [&bOpen](int X, int Y, int L, double& Z)
    {
        Z = 0.;
        return L == 0 && FMath::Abs(X) <= 512 && FMath::Abs(Y) <= 128 && (X != 0 || (bOpen && Y == 0));
    };
    auto Clear = [](FPoint, FPoint) { return true; };
    Grid.Build(Height, Clear);
    const int A = Grid.Nearest({-474, -94, 0}), B = Grid.Nearest({475, 93, 0});
    std::vector<int> Path;
    TestFalse(TEXT("No path through a closed door"), Grid.Route(A, B, Path));
    bOpen = true;
    Grid.Refresh({0, 0, 0}, 96., Height, Clear);
    TestTrue(TEXT("Opening a door creates a path"), Grid.Route(A, B, Path));
    TestTrue(TEXT("Path endpoints match"), !Path.empty() && Path.front() == A && Path.back() == B);
    TestTrue(TEXT("The same route is reversible"), Grid.Route(B, A, Path));
    bOpen = false;
    Grid.Refresh({0, 0, 0}, 96., Height, Clear);
    TestFalse(TEXT("Closing it invalidates the return route"), Grid.Route(B, A, Path));
    TestTrue(TEXT("A failed search clears stale waypoints"), Path.empty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDTPartyDeckSpec, "DoubleTake.Social.DeckPhysics", DTPartyTests::Flags)
bool FDTPartyDeckSpec::RunTest(const FString& Parameters)
{
    // Isolated physics scene. Reuse every live deck collision primitive and
    // model the enlarged furniture/door bounds without rendering the yacht.
    UWorld::InitializationValues Settings;
    Settings.CreateNavigation(false).CreateAISystem(false).CreatePhysicsScene(true)
        .AllowAudioPlayback(false).RequiresHitProxies(false).EnableTraceCollision(true)
        .ShouldSimulatePhysics(false).SetTransactional(false).CreateFXSystem(false);
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true,
                                       ERHIFeatureLevel::Num, &Settings);
    if (!TestNotNull(TEXT("Isolated deck test world"), World)) return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };
    AActor* Vessel = World->SpawnActor<AActor>();
    if (!TestNotNull(TEXT("Collision owner"), Vessel)) return false;
    auto* Root = NewObject<USceneComponent>(Vessel);
    Root->SetMobility(EComponentMobility::Static);
    Vessel->SetRootComponent(Root);
    Root->RegisterComponent();
    Nadine::Structure::Collision(Vessel);
    TArray<UBoxComponent*> Doors;
    for (const auto& F : Nadine::Fixtures())
    {
        using K = EDTStation;
        if (F.Kind != K::Door && F.Kind != K::Wardrobe && F.Kind != K::Drawer && F.Kind != K::Seat &&
            F.Kind != K::Fridge && F.Kind != K::Cabinet) continue;
        UBoxComponent* B = NewObject<UBoxComponent>(Vessel);
        B->SetupAttachment(Root);
        B->InitBoxExtent(F.Size * 0.5);
        B->SetRelativeLocationAndRotation(F.Location, FRotator(0, F.Yaw, 0));
        B->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        B->SetGenerateOverlapEvents(false);
        B->SetCanEverAffectNavigation(false);
        B->RegisterComponent();
        if (F.Kind == K::Door) Doors.Add(B);
    }
    FPartyMind Life;
    Life.Build(World);
    const auto Spots = Nadine::SocialSpots();
    if (!TestTrue(TEXT("Cabin doors and social spots"), Doors.Num() == 2 && Spots.Num() > 65)) return false;
    const FVector Origin = Nadine::Start(0);
    for (int32 I = 0; I < 4; ++I)
        TestTrue(TEXT("Spawn reaches the waiting area"), Life.Reachable(Nadine::Start(I), Nadine::Waiting()));
    for (int32 I = 0; I < Spots.Num(); ++I)
    {
        if (I == 46 || I == 47) continue;
        if (!Life.Reachable(Origin, Spots[I]))
            AddError(FString::Printf(TEXT("Disconnected social stop %d at %s"), I, *Spots[I].ToString()));
    }
    TestFalse(TEXT("Guest cabin is isolated when closed"), Life.Reachable(Origin, Spots[46]));
    for (auto* B : Doors) B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TMap<int32, FDTSocialIntent> Intent;
    Life.Think(0.f, EDTEvent::None, {}, Intent);
    TestTrue(TEXT("Open cabin creates traversable passage"), Life.Reachable(Origin, Spots[46]));
    TestTrue(TEXT("Open adjacent cabin creates traversable passage"), Life.Reachable(Origin, Spots[47]));

    // Human-to-bot handoff in mid-jump and over the low table in the salon.
    // Both start above the navigable surface and must return without popping.
    for (const FVector& Raised : TArray<FVector>{Origin + FVector(0, 0, 54), {-448, -182, 56}})
    {
        FVector Substitute = Raised;
        const FVector Return = Raised.X < -2000. ? Origin + FVector(100, 0, 0) : Spots[14];
        for (int32 I = 0; I < 100 && FVector::DistSquared(Substitute, Return) > 30. * 30.; ++I)
        {
            const FVector Lower = Life.Advance(50, Substitute, Return, 160.f, .05f);
            if (FVector::Distance(Lower, Substitute) > 8.01)
            {
                AddError(TEXT("Airborne substitute moved faster than its step budget."));
                return false;
            }
            Substitute = Lower;
        }
        TestTrue(TEXT("Airborne substitute returned to walking"),
                 Substitute.Z < 4. && FVector::DistSquared(Substitute, Return) <= 30. * 30.);
    }

    FVector Feet = Origin;
    int32 Leg = 0;
    for (const FVector& Finish : TArray<FVector>{
             {-2240, -285, 0}, Spots[5], Spots[46], Spots[47], Spots[49], Spots[52],
             Spots[22], {1710, 0, 0}, Nadine::Waiting()})
    {
        ++Leg;
        int32 Stopped = 0;
        for (int32 N = 0; N < 1400 && FVector::DistSquared(Feet, Finish) > 39. * 39.; ++N)
        {
            const FVector Step = Life.Advance(1, Feet, Finish, 185.f, 0.05f);
            if (Step.ContainsNaN() || FVector::DistSquared(Step, Feet) > 9.26 * 9.26)
            {
                AddError(FString::Printf(TEXT("Motion discontinuity on leg %d"), Leg));
                return false;
            }
            Stopped = Step.Equals(Feet, 0.1) ? Stopped + 1 : 0;
            Feet = Step;
            if (Stopped > 12) break;
        }
        if (FVector::DistSquared(Feet, Finish) > 39. * 39.)
        {
            AddError(FString::Printf(TEXT("Failed deck leg %d near %s, goal %s"), Leg, *Feet.ToString(), *Finish.ToString()));
            return false;
        }
    }
    for (auto* B : Doors) B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Life.Think(0.2f, EDTEvent::None, {}, Intent);
    TestFalse(TEXT("Door closure invalidates old paths"), Life.Reachable(Origin, Spots[46]));

    const auto Ids = DTPartyTests::MakeIds(24);
    Life.Reset(729, Ids);
    TArray<FDTSocialView> Views;
    for (int32 Id : Ids)
    {
        FDTSocialView V;
        V.Id = Id;
        V.Feet = Life.Start(Id);
        V.Outfit = Life.Identity(Id).Outfit;
        Views.Add(V);
    }
    TMap<int32, double> Travel;
    TSet<int32> OnUpper;
    int32 Arrivals = 0;
    TSet<int32> InTransit;
    for (int32 Tick = 0; Tick < FMath::RoundToInt(DTPartyTests::TestSeconds * 20); ++Tick)
    {
        if (Tick % 4 == 0)
            Life.Think(Tick * 0.05f, DTPartyTests::Cue(Tick * 0.05f), Views, Intent);
        for (auto& V : Views)
        {
            const auto& I = Intent.FindChecked(V.Id);
            V.Gesture = I.Gesture;
            V.Item = I.Item;
            if (I.Speed <= 0) continue;
            const FVector Step = Life.Advance(V.Id, V.Feet, I.Goal, I.Speed, 0.05f);
            const double Distance = FVector::Distance(V.Feet, Step);
            if (Step.ContainsNaN() || Distance > I.Speed * 0.05 + 0.01 || Step.Z < -1 || Step.Z > 311)
            {
                AddError(FString::Printf(TEXT("Invalid crowd movement at tick %d"), Tick));
                return false;
            }
            if (FVector::DistSquared(V.Feet, I.Goal) > 140. * 140.) InTransit.Add(V.Id);
            if (FVector::DistSquared(Step, I.Goal) < 38. * 38. && InTransit.Remove(V.Id) > 0) ++Arrivals;
            if (Step.Z >= 309.) OnUpper.Add(V.Id);
            Travel.FindOrAdd(V.Id) += Distance;
            V.Feet = Step;
        }
    }
    int32 Moved = 0;
    for (const auto& Pair : Travel) if (Pair.Value > 450.) ++Moved;
    AddInfo(FString::Printf(TEXT("Deck physics: %d landmarks, %d travelers, %d upper visitors, %d arrivals"),
                            Leg, Moved, OnUpper.Num(), Arrivals));
    TestTrue(TEXT("Mobile attendees circulate on the live collision layout"), Moved >= 19);
    TestTrue(TEXT("At least one attendee crosses an upper-deck ramp"), OnUpper.Num() > 0);
    TestTrue(TEXT("Guests reach their destinations"), Arrivals >= 50);
    return true;
}
#endif
