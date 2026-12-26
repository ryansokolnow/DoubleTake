#pragma once

#include "CoreMinimal.h"
#include "DTTypes.h"

class UWorld;

/**
 * Server-only life aboard the Nadine. The game owns all pawn transforms, role
 * assignments and evidence. Social observations deliberately omit player status.
 * Every position passed to or returned by this class is a world-space foot point.
 */
class FPartyMind
{
public:
    FPartyMind();
    ~FPartyMind();
    FPartyMind(const FPartyMind&) = delete;
    FPartyMind& operator=(const FPartyMind&) = delete;

    /** Sample the built deck, after static scenery and interactive fixtures have collision. */
    void Build(UWorld* World);
    /** New identities, memories, gatherings and per-attendee routes. Reuses deck sampling. */
    void Reset(int32 Seed, const TArray<int32>& Ids);

    FDTIdentity Identity(int32 Id) const;
    int32 Look(int32 Id) const;
    FVector Start(int32 Id) const;

    /** Called at 5 Hz with elapsed round seconds. Emits only ambient participants. */
    void Think(float Seconds, EDTEvent Event, const TArray<FDTSocialView>& All, TMap<int32, FDTSocialIntent>& Out);
    FString Talk(int32 Id, int32 Speaker, EDTChat Chat, float Seconds);
    void Witness(int32 Id, int32 Subject, const FString& Incident, float Seconds);

    /** Shared by role substitutes and ambient attendees at movement cadence. */
    FVector Advance(int32 Id, FVector Feet, FVector Goal, float Speed, float Dt);
    bool Reachable(FVector From, FVector To) const;

private:
    struct FImpl;
    TUniquePtr<FImpl> Impl;
};
