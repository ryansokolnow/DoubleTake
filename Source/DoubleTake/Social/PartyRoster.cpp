#include "Social/PartyRoster.h"

namespace DTLife
{
    namespace Details
    {
        static constexpr const TCHAR* FirstA[] = {
            TEXT("Elio"), TEXT("Julian"), TEXT("Nico"), TEXT("Otto"), TEXT("Remy"),
            TEXT("Dario"), TEXT("Jean"), TEXT("Arno"), TEXT("Ravi"), TEXT("Milo"),
            TEXT("Isak"), TEXT("Malik"), TEXT("Lorenzo"), TEXT("Luis"), TEXT("Flavio"),
            TEXT("Nils"), TEXT("Alexis"), TEXT("Renzo"), TEXT("Marco"), TEXT("Emil"),
            TEXT("Enzo"), TEXT("Leon"), TEXT("Omar"), TEXT("Roman"), TEXT("Maxime"),
            TEXT("Piero"), TEXT("Santi"), TEXT("Sven"), TEXT("Teo"), TEXT("Marc")
        };
        static constexpr const TCHAR* FirstB[] = {
            TEXT("Alba"), TEXT("Celia"), TEXT("Vera"), TEXT("Leila"), TEXT("Giada"),
            TEXT("Renata"), TEXT("Esme"), TEXT("Iris"), TEXT("Zara"), TEXT("Carla"),
            TEXT("Elena"), TEXT("Maia"), TEXT("Ana"), TEXT("June"), TEXT("Isabel"),
            TEXT("Cora"), TEXT("Ariane"), TEXT("Clara"), TEXT("Nadia"), TEXT("Olivia"),
            TEXT("Amara"), TEXT("Tessa"), TEXT("Marina"), TEXT("Odette"), TEXT("Lena"),
            TEXT("Cleo"), TEXT("Mira"), TEXT("Ines"), TEXT("Nina"), TEXT("Lucia")
        };
        static constexpr const TCHAR* Families[] = {
            TEXT("Rovellis"), TEXT("Sanvero"), TEXT("Mireaux"), TEXT("Levante"),
            TEXT("Montara"), TEXT("Alvarin"), TEXT("Costeri"), TEXT("Bravelle"),
            TEXT("Contiero"), TEXT("Luscari"), TEXT("Bellorsi"), TEXT("Corrade"),
            TEXT("Melussi"), TEXT("Del Oro"), TEXT("Cialto"), TEXT("Liserre"),
            TEXT("Valdesi"), TEXT("Aubrel"), TEXT("Rinaldo"), TEXT("Bordas"),
            TEXT("Bressin"), TEXT("Castri"), TEXT("Traverne"), TEXT("Pelluto"),
            TEXT("Solaro"), TEXT("Violetti"), TEXT("Cassaro"), TEXT("Marell"),
            TEXT("Portene"), TEXT("Veressa"), TEXT("Dorvia"), TEXT("Della Riva"),
            TEXT("Montel"), TEXT("Falesso"), TEXT("Di Lago"), TEXT("Caprisi"),
            TEXT("Morcet"), TEXT("Alliers"), TEXT("D'Esteve"), TEXT("Balsano"),
            TEXT("Virol"), TEXT("Dantero"), TEXT("Nobili"), TEXT("Rivanno"),
            TEXT("Donteri"), TEXT("Sanluis"), TEXT("Rissard"), TEXT("Sovrana")
        };
        static constexpr const TCHAR* Sponsors[] = {
            TEXT("Villa Ferro"), TEXT("Lido Bellora"), TEXT("Arco Films"), TEXT("Mistral Racing"),
            TEXT("Orso Records"), TEXT("Galerie Luna"), TEXT("Vela Press"), TEXT("Casa del Vento"),
            TEXT("Violetta Design"), TEXT("Costa Regatta"), TEXT("Cobalto Club"), TEXT("Porta Blu")
        };
        static constexpr const TCHAR* Careers[] = {
            TEXT("Gallery owner"), TEXT("Perfumer"), TEXT("Silk merchant"), TEXT("Hotel owner"),
            TEXT("Vineyard owner"), TEXT("Watchmaker"), TEXT("Studio executive"), TEXT("Novelist"),
            TEXT("Film producer"), TEXT("Architect"), TEXT("Publisher"), TEXT("Fashion buyer"),
            TEXT("Racing owner"), TEXT("Jeweller"), TEXT("Cellist"), TEXT("Art dealer"),
            TEXT("Opera patron"), TEXT("Record producer"), TEXT("Stage designer"), TEXT("Aviator")
        };
        static constexpr const TCHAR* Stars[] = {
            TEXT("Film star"), TEXT("Racing driver"), TEXT("Pop singer"), TEXT("Tennis champion")
        };

        template<class T>
        void Shuffle(TArray<T>& Values, FRandomStream& RNG)
        {
            for (int32 I = Values.Num() - 1; I > 0; --I) Values.Swap(I, RNG.RandRange(0, I));
        }

        template<SIZE_T Count>
        const TCHAR* Pick(const TCHAR* const (&List)[Count], FRandomStream& RNG)
        {
            return List[RNG.RandRange(0, static_cast<int32>(Count) - 1)];
        }

        static EJob Position(int32 Seat)
        {
            static constexpr EJob Required[] = {
                EJob::Bartender, EJob::Waiter, EJob::Chef, EJob::Crew, EJob::Photographer,
                EJob::Assistant, EJob::Host, EJob::DJ, EJob::Guard, EJob::Star
            };
            if (Seat < UE_ARRAY_COUNT(Required)) return Required[Seat];
            if (Seat == 18 || Seat == 31) return EJob::Waiter;
            if (Seat == 23) return EJob::Crew;
            if (Seat == 25) return EJob::Star;
            return EJob::Guest;
        }

        static void JobCard(FPerson& P, FRandomStream& RNG)
        {
            using E = EDTOutfit;
            auto Set = [&P](const TCHAR* Occupation, E Outfit, const TCHAR* Sponsor)
            {
                P.Card.Occupation = Occupation;
                P.Card.Outfit = Outfit;
                P.Card.Sponsor = Sponsor;
            };
            switch (P.Job)
            {
            case EJob::Bartender: Set(TEXT("Bartender"), E::Waiter, TEXT("Marea Catering")); break;
            case EJob::Waiter: Set(TEXT("Waiter"), E::Waiter, TEXT("Marea Catering")); break;
            case EJob::Chef: Set(TEXT("Chef"), E::Chef, TEXT("Marea Catering")); break;
            case EJob::Crew: Set(TEXT("Yacht crew"), E::Crew, TEXT("Nadine Marine")); break;
            case EJob::Photographer: Set(TEXT("Photographer"), E::Photographer, TEXT("Vela Press")); break;
            case EJob::Assistant: Set(TEXT("Private assistant"), E::Host, Pick(Sponsors, RNG)); break;
            case EJob::Host: Set(TEXT("Party organizer"), E::Host, TEXT("Porta Blu")); break;
            case EJob::DJ: Set(TEXT("Disc jockey"), E::Performer, TEXT("Orso Records")); break;
            case EJob::Guard: Set(TEXT("House security"), E::Security, TEXT("Nadine Marine")); break;
            case EJob::Star: Set(Pick(Stars, RNG), E::Guest, Pick(Sponsors, RNG)); break;
            case EJob::Guest: Set(Pick(Careers, RNG), E::Guest, Pick(Sponsors, RNG)); break;
            }
        }

        static const TCHAR* SmallTalk(EJob Job)
        {
            switch (Job)
            {
            case EJob::Bartender: return TEXT("Peach fizz? I saved the last cold glasses.");
            case EJob::Waiter: return TEXT("If you see my tray, please don't dance on it.");
            case EJob::Chef: return TEXT("Taste the lemon tart before the crew does.");
            case EJob::Crew: return TEXT("See the steps outside? Best view on the boat.");
            case EJob::Photographer: return TEXT("Last roll of film. Give me a good one.");
            case EJob::Assistant: return TEXT("Have you seen a black day planner?");
            case EJob::Host: return TEXT("The private reception is right up at the bow.");
            case EJob::DJ: return TEXT("Someone stuck a dinner request in my record sleeve.");
            case EJob::Guard: return TEXT("Check the seal against the manifest before you act.");
            case EJob::Star: return TEXT("One more flash and I'm borrowing your sunglasses.");
            default: return TEXT("Have we met at the regatta?");
            }
        }

        static const TCHAR* Purpose(EVisit Visit)
        {
            switch (Visit)
            {
            case EVisit::Order: return TEXT("I'm waiting for a peach fizz.");
            case EVisit::Dance: return TEXT("I promised someone a dance.");
            case EVisit::Supper: return TEXT("I'm meeting someone for dinner.");
            case EVisit::SeaView: return TEXT("I needed a little air.");
            case EVisit::Picture: return TEXT("I'm covering the party.");
            case EVisit::Restock: return TEXT("The galley needs these trays back.");
            case EVisit::Deliver: return TEXT("I've got a table to serve.");
            case EVisit::Inspect: return TEXT("I'm on deck duty.");
            case EVisit::Welcome: return TEXT("I'm checking the guest list.");
            case EVisit::Patrol: return TEXT("I'm covering this deck.");
            case EVisit::Spin: return TEXT("I'm playing the last set.");
            case EVisit::TendBar: return TEXT("I'm on the late shift.");
            case EVisit::Cook: return TEXT("I'm getting supper out.");
            case EVisit::Read: return TEXT("I have the schedule here.");
            case EVisit::Search: return TEXT("I left something in a cabin.");
            default: return TEXT("I'm catching up with friends.");
            }
        }

        static const TCHAR* TemperLine(ETemper Mood)
        {
            switch (Mood)
            {
            case ETemper::Generous: return TEXT("Come sit with us. There's room.");
            case ETemper::Discreet: return TEXT("Can we talk away from that camera?");
            case ETemper::Witty: return TEXT("This is my first dinner with a wake.");
            case ETemper::Restless: return TEXT("I left something in the salon again.");
            case ETemper::Shy: return TEXT("I only know one person here.");
            case ETemper::Exacting: return TEXT("We were supposed to cast off an hour ago.");
            }
            return TEXT("Nice evening.");
        }
    }

    FPerson* FRoster::Find(int32 Id)
    {
        const int32* Index = ById.Find(Id);
        return Index ? &People[*Index] : nullptr;
    }

    const FPerson* FRoster::Find(int32 Id) const
    {
        const int32* Index = ById.Find(Id);
        return Index ? &People[*Index] : nullptr;
    }

    void FRoster::Assign(int32 Seed, const TArray<int32>& Ids)
    {
        People.Reset();
        ById.Reset();
        FRandomStream RNG(Seed);
        TArray<int32> Shuffled;
        for (int32 Id : Ids)
        {
            if (Id > 0 && Shuffled.Num() < UE_ARRAY_COUNT(Details::Families)) Shuffled.AddUnique(Id);
        }
        Details::Shuffle(Shuffled, RNG);
        TArray<int32> Surnames;
        for (int32 I = 0; I < UE_ARRAY_COUNT(Details::Families); ++I) Surnames.Add(I);
        Details::Shuffle(Surnames, RNG);
        TSet<int32> SerialNumbers;
        TSet<int32> Looks;
        constexpr TCHAR Series[] = TEXT("ABCDEFGHJKLMNPQRSTUVXYZ");
        for (int32 I = 0; I < Shuffled.Num(); ++I)
        {
            FPerson& P = People.AddDefaulted_GetRef();
            P.Id = Shuffled[I];
            ById.Add(P.Id, I);
            do P.Look = RNG.RandRange(1, 0x7fffff); while (Looks.Contains(P.Look));
            Looks.Add(P.Look);
            P.Job = Details::Position(I);
            P.Temper = static_cast<ETemper>(RNG.RandRange(0, 5));
            P.Pace = RNG.FRandRange(108.f, 143.f);
            if (P.Job == EJob::Waiter || P.Temper == ETemper::Restless) P.Pace += 19.f;
            const TCHAR* Given = (P.Look & 1) ? Details::Pick(Details::FirstB, RNG) : Details::Pick(Details::FirstA, RNG);
            P.Card.Name = FString::Printf(TEXT("%s %s"), Given, Details::Families[Surnames[I]]);
            int32 Number;
            do Number = RNG.RandRange(1000, 9999); while (SerialNumbers.Contains(Number));
            SerialNumbers.Add(Number);
            P.Card.Serial = FString::Printf(TEXT("%c-%04d"), Series[RNG.RandRange(0, UE_ARRAY_COUNT(Series) - 2)], Number);
            Details::JobCard(P, RNG);
            P.Random.Initialize(RNG.RandRange(1, 0x7fffff));
            P.NextAside = P.Random.FRandRange(4.f, 24.f);
            P.NextInvitation = P.Random.FRandRange(9.f, 30.f);
        }
        // Co-workers and the star's assistant know each other. Each set of
        // friends can vouch for the name and sponsor on another invitation.
        auto Link = [this](int32 I, int32 J, bool bSameSponsor)
        {
            if (!People.IsValidIndex(I) || !People.IsValidIndex(J)) return;
            People[I].Friend = People[J].Id;
            People[J].Friend = People[I].Id;
            if (bSameSponsor) People[J].Card.Sponsor = People[I].Card.Sponsor;
        };
        Link(0, 1, false);
        Link(2, 3, false);
        Link(4, 6, false);
        Link(7, 8, false);
        Link(9, 5, true);
        int32 Unpaired = -1;
        for (int32 I = 10; I < People.Num(); ++I)
        {
            if (!People[I].IsGuest())
            {
                People[I].Friend = People[People[I].Job == EJob::Waiter ? 2 : 8].Id;
                continue;
            }
            if (Unpaired < 0) Unpaired = I;
            else
            {
                Link(Unpaired, I, true);
                Unpaired = -1;
            }
        }
        if (Unpaired >= 0) People[Unpaired].Friend = People[9].Id;
    }

    void FRoster::Notice(FPerson& P, int32 Subject, const FString& Incident, float Now)
    {
        if (P.Id == Subject || Subject < 0 || Incident.IsEmpty() || Now < P.SeenAt) return;
        P.Seen = Subject;
        P.SeenAt = Now;
        P.Testimony = Incident.Left(60);
        if (Now >= P.SpeakingUntil)
        {
            P.Addressee = Subject;
            P.SpeakingUntil = Now + 1.25f;
            if (P.Job == EJob::Guard || P.Job == EJob::Crew)
                P.Perform(EDTGesture::Radio, EDTItem::Radio, Now + 1.4f);
        }
    }

    FString FRoster::Respond(FPerson& P, int32 Speaker, EDTChat Chat, float Now)
    {
        FEncounter& Memory = P.Encounters.FindOrAdd(Speaker);
        const bool bKnown = Now - Memory.LastSpoke < 65.f;
        Memory.LastSpoke = Now;
        P.Addressee = Speaker;
        P.SpeakingUntil = Now + 2.25f;
        P.ChatUntil = -1;
        P.NextChat = Now + 4.f;
        P.Perform(EDTGesture::Talk, EDTItem::None, Now + 2.25f);
        const FPerson* Friend = Find(P.Friend);
        const bool bChecking = Chat == EDTChat::ID || Chat == EDTChat::Question;
        if (bChecking)
        {
            if (Now - Memory.LastCheck > 32.f) Memory.Checks = 0;
            Memory.LastCheck = Now;
            const int32 Patience = P.Temper == ETemper::Exacting ? 2 : (P.Temper == ETemper::Generous ? 4 : 3);
            if (++Memory.Checks >= Patience)
            {
                P.IrritatedUntil = Now + 15.f;
                P.DepartAt = Now + 2.35f;
                if (Chat == EDTChat::Question)
                    return P.Temper == ETemper::Witty ? TEXT("If you ask again, I'll start charging admission.") :
                        TEXT("You've already asked me. Please find the organizer.");
            }
        }
        if ((Chat == EDTChat::Question || Chat == EDTChat::Gossip) && Now - P.SeenAt < 32.f)
        {
            if (P.Seen == Speaker) return TEXT("I saw you. Don't make me get the crew.");
            return FString::Printf(TEXT("I saw someone %s just now."), *P.Testimony);
        }
        switch (Chat)
        {
        case EDTChat::Greet:
            if (Now - Memory.AccusedAt < 45.f) return TEXT("After that scene? Talk to my host.");
            if (Now < P.IrritatedUntil) return TEXT("Please. I'm trying to enjoy my evening.");
            if (bKnown) return P.IsGuest() ? Details::TemperLine(P.Temper) : Details::SmallTalk(P.Job);
            if (P.IsGuest()) return FString::Printf(TEXT("I'm %s, with %s."), *P.Card.Name, *P.Card.Sponsor);
            return Details::SmallTalk(P.Job);

        case EDTChat::ID:
            P.Perform(EDTGesture::Check, EDTItem::Invitation, Now + 2.6f);
            return FString::Printf(TEXT("%s%s / %s / %s"), Now < P.IrritatedUntil ? TEXT("Again? ") : TEXT(""),
                                   *P.Card.Name, *P.Card.Sponsor, *P.Card.Serial);

        case EDTChat::Question:
            if (Friend && (P.Temper == ETemper::Shy || P.Temper == ETemper::Generous))
                return FString::Printf(TEXT("I'm with %s. Ask %s about me."), *P.Card.Sponsor, *Friend->Card.Name);
            if (P.Temper == ETemper::Exacting)
                return FString::Printf(TEXT("My host is %s. My pass ends in %s."), *P.Card.Sponsor, *P.Card.Serial.Right(2));
            if (P.Temper == ETemper::Discreet)
                return FString::Printf(TEXT("%s. I'm here through %s."), *P.Card.Occupation, *P.Card.Sponsor);
            return FString::Printf(TEXT("%s invited me. %s"), *P.Card.Sponsor, Details::Purpose(P.Visit));

        case EDTChat::Serve:
            P.DrinkUntil = Now + P.Random.FRandRange(22.f, 45.f);
            P.Perform(EDTGesture::Drink, EDTItem::Drink, Now + 2.2f);
            return P.Temper == ETemper::Witty ? TEXT("Perfect timing. The ice was getting lonely.") :
                TEXT("Grazie. Do you have one more for my friend?");

        case EDTChat::Offer:
            if (P.Job == EJob::Chef)
            {
                P.Perform(EDTGesture::Serve, EDTItem::Food, Now + 2.f);
                return TEXT("One lemon tart, straight from the galley.");
            }
            if (P.Job == EJob::Bartender || P.Job == EJob::Waiter)
            {
                P.Perform(EDTGesture::Serve, EDTItem::Drink, Now + 2.f);
                return TEXT("Peach fizz. Mind the step on your way back.");
            }
            return TEXT("The outdoor bar's still serving.");

        case EDTChat::Gossip:
            if (Friend && (!bKnown || P.Random.RandRange(0, 1) == 0))
                return FString::Printf(TEXT("%s came with %s. The seal ends in %s."), *Friend->Card.Name,
                                       *Friend->Card.Sponsor, *Friend->Card.Serial.Right(2));
            return FString::Printf(TEXT("%s. That's me on the list, under %s."), *P.Card.Name, *P.Card.Sponsor);

        case EDTChat::Accuse:
            Memory.AccusedAt = Now;
            P.IrritatedUntil = Now + 35.f;
            return Friend ? FString::Printf(TEXT("Please tell %s where you're taking me."), *Friend->Card.Name) :
                TEXT("I haven't done anything. Check the list.");
        case EDTChat::Release:
            P.DepartAt = Now + 2.5f;
            return Now - Memory.AccusedAt < 45.f ? TEXT("My invitation was valid all along.") :
                TEXT("All sorted? I need to get back.");
        }
        return FString();
    }
}
