#pragma once

#include "CoreMinimal.h"
#include "DTTypes.h"

class ACharacter;
struct FPartyFigureState;

/** Purely visual rig, with one seed shared by the attendee and all remote views. */
class FPartyFigure
{
public:
    void Build(ACharacter* Owner, int32 Look, EDTOutfit Outfit, bool bFirstPerson);
    void Update(float DeltaTime, const FTransform& Camera, EDTGesture Gesture,
                EDTItem Item, bool bFocus, float MotionScale);
    /** World-space hand socket. +X faces away from the wearer, +Z points up. */
    FTransform Grip() const;
    void Clear();
    static FString Description(int32 Look, EDTOutfit Outfit);

private:
    TSharedPtr<FPartyFigureState> State;
};
