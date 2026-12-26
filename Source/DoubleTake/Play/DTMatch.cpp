#include "Play/DTMatch.h"
#include "Net/UnrealNetwork.h"
#include "Audio/DTAudio.h"

ADTMatch::ADTMatch()
{
    SetNetUpdateFrequency(10.f);
}

void ADTMatch::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADTMatch, Score);
}

void ADTMatch::Sound_Implementation(EDTNoise Noise, FVector_NetQuantize Origin, float Gain)
{
    if (GetNetMode() != NM_DedicatedServer) DT::PlaySoundAt(GetWorld(), Noise, Origin, Gain);
}

FString DT::Time(int32 Seconds)
{
    return FString::Printf(TEXT("%02d:%02d"), Seconds / 60, Seconds % 60);
}

FString DT::Item(EDTItem Kind)
{
    switch (Kind)
    {
        case EDTItem::Invitation: return TEXT("Invitation");
        case EDTItem::Radio: return TEXT("Radio");
        case EDTItem::Drink: return TEXT("Champagne");
        case EDTItem::Tray: return TEXT("Serving tray");
        case EDTItem::Camera: return TEXT("Film camera");
        case EDTItem::Food: return TEXT("Canapes");
        case EDTItem::Bottle: return TEXT("Bottle");
        case EDTItem::Towel: return TEXT("Linen towel");
        case EDTItem::Book: return TEXT("Guest book");
        case EDTItem::Key: return TEXT("Brass key");
        default: return TEXT("Empty hands");
    }
}

FString DT::ItemNote(EDTItem Kind)
{
    switch (Kind)
    {
        case EDTItem::Invitation: return TEXT("Hold up the card to read it. A borrowed card keeps its name when passed on.");
        case EDTItem::Radio: return TEXT("Send your partner your location and a short report. A spare radio helps you eavesdrop.");
        case EDTItem::Drink: return TEXT("Toast the party, take a sip or offer it to someone.");
        case EDTItem::Tray: return TEXT("Serve a table in the salon or at the bow. Staff can earn clearance this way.");
        case EDTItem::Camera: return TEXT("Frame a face and press the shutter. Photos are saved on this Mac.");
        case EDTItem::Food: return TEXT("Serve canapes to a guest, deliver them to a table or try one yourself.");
        case EDTItem::Bottle: return TEXT("Pour a glass for a guest or open the bottle yourself.");
        case EDTItem::Towel: return TEXT("Wipe down a service table for a shift credit.");
        case EDTItem::Book: return TEXT("A handwritten list of this evening's sponsors.");
        case EDTItem::Key: return TEXT("Borrowed from the bridge. Try it at the helm or in the linen cabinet.");
        default: return TEXT("Pick up an object or choose something from your pockets.");
    }
}

EDTItem DT::FromLabel(const FString& Label)
{
    const TCHAR* Labels[] = { TEXT("None"), TEXT("Invitation"), TEXT("Radio"), TEXT("Drink"), TEXT("Tray"),
        TEXT("Camera"), TEXT("Food"), TEXT("Bottle"), TEXT("Towel"), TEXT("Book"), TEXT("Key") };
    for (int32 I=1; I<UE_ARRAY_COUNT(Labels); ++I)
        if (Label == Labels[I]) return static_cast<EDTItem>(I);
    return EDTItem::None;
}

FString DT::Outfit(EDTOutfit Kind)
{
    static const TCHAR* Names[] = { TEXT("Guest"), TEXT("Crew"), TEXT("Security"), TEXT("Chef"), TEXT("Waiter"),
        TEXT("Performer"), TEXT("Photographer"), TEXT("Host") };
    return Names[FMath::Clamp(static_cast<int32>(Kind), 0, 7)];
}

FString DT::Zone(const FVector& At)
{
    if (At.Z > 280 && At.X >= -950 && At.X < 1250) return At.X < 315 ? TEXT("sun deck") : TEXT("bridge");
    if (At.X < -2030) return TEXT("stern");
    if (At.X < -930) return At.Y < 0 ? TEXT("bar") : TEXT("dance floor");
    if (At.X > 1230) return TEXT("private bow");
    if (At.Y < -425) return TEXT("port walk");
    if (At.Y > 425) return TEXT("starboard walk");
    if (At.X < 125) return TEXT("salon");
    if (At.Y < -130) return TEXT("galley");
    if (At.Y > 130) return At.X > 855 ? TEXT("washroom") : TEXT("cabins");
    return TEXT("companionway");
}

FString DT::EventName(EDTEvent Event)
{
    switch (Event)
    {
        case EDTEvent::Toast: return TEXT("Glasses up!  /  Toast the host at the bar.");
        case EDTEvent::Photo: return TEXT("Group photo at the bow. Bring a camera.");
        case EDTEvent::Blackout: return TEXT("The lights went out. Try the salon switch.");
        case EDTEvent::Supper: return TEXT("Supper is served. The salon needs extra hands.");
        case EDTEvent::LastCall: return TEXT("Last call. The private list closes soon.");
        default: return FString();
    }
}
