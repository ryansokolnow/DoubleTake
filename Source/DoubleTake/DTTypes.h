#pragma once

#include "CoreMinimal.h"
#include "DTTypes.generated.h"

// Shared public vocabulary. No team, possession, evidence or AI flags in an attendee's appearance.
UENUM()
enum class EDTOutfit : uint8 { Guest, Crew, Security, Chef, Waiter, Performer, Photographer, Host };

UENUM()
enum class EDTGesture : uint8 { Idle, Talk, Drink, Dance, Sit, Check, Use, Photo, Radio, Escort, Serve, Wave };

UENUM()
enum class EDTItem : uint8 { None, Invitation, Radio, Drink, Tray, Camera, Food, Bottle, Towel, Book, Key };

UENUM()
enum class EDTStation : uint8
{
    GuestPass, CrewPass, VIP, Door, Cabinet, Drawer, Fridge, Seat, Switch, Music, Bar, Kitchen,
    Wardrobe, Game, Service, Manifest, Intercom, Helm, Mirror, Loose, Clue
};

struct FDTFixture
{
    EDTStation Kind;
    FVector Location;
    float Yaw;
    FVector Size;
    FString Label;
};

UENUM()
enum class EDTEvent : uint8 { None, Toast, Photo, Blackout, Supper, LastCall };

USTRUCT()
struct FDTIdentity
{
    GENERATED_BODY()

    UPROPERTY() FString Name;
    UPROPERTY() FString Occupation;
    UPROPERTY() FString Serial;
    UPROPERTY() FString Sponsor;
    UPROPERTY() EDTOutfit Outfit = EDTOutfit::Guest;
};

// Server-only data passed to the social simulation. Position vectors denote feet.
struct FDTSocialView
{
    int32 Id = -1; // random round identifier, also used for temporary conversation and route memory
    FVector Feet = FVector::ZeroVector;
    float Yaw = 0;
    EDTOutfit Outfit = EDTOutfit::Guest;
    EDTGesture Gesture = EDTGesture::Idle;
    EDTItem Item = EDTItem::None;
    bool bBusy = false;
};

struct FDTSocialIntent
{
    FVector Goal = FVector::ZeroVector;
    FVector Face = FVector::ZeroVector; // zero = face travel direction
    float Speed = 0; // zero = remain in place
    EDTGesture Gesture = EDTGesture::Idle;
    EDTItem Item = EDTItem::None;
    FString Remark; // occasional line audible at short range
    FString Observable; // discrete suspicious incidents, e.g. pocketing silverware
};

enum class EDTChat : uint8 { Greet, ID, Question, Serve, Offer, Gossip, Accuse, Release };
