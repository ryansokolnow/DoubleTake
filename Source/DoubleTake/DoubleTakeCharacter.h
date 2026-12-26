#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DTTypes.h"
#include "DoubleTakeCharacter.generated.h"

class FPartyFigure;
class UProceduralMeshComponent;

/** Same public representation for the player, party staff, patrons and substitute teammates. */
UCLASS()
class DOUBLETAKE_API ADoubleTakeCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ADoubleTakeCharacter();
    virtual void Tick(float DeltaTime) override;
    virtual void EndPlay(EEndPlayReason::Type Reason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual FVector GetPawnViewLocation() const override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& Out) override;
    virtual void Landed(const FHitResult& Hit) override;

    UPROPERTY(Replicated) int32 PartyId = -1;
    UPROPERTY(Replicated) int32 Look = 0;
    UPROPERTY(Replicated) EDTOutfit Outfit = EDTOutfit::Guest;
    UPROPERTY(Replicated) EDTGesture Gesture = EDTGesture::Idle;
    UPROPERTY(Replicated) EDTItem Carry = EDTItem::None;
    UPROPERTY(Replicated) bool bRestrained = false;
    UPROPERTY(Replicated) bool bGroundedSeat = false;
    UPROPERTY(Replicated) int8 Lean = 0;
    UPROPERTY(Replicated) bool bExamining = false;
    UPROPERTY(Replicated) uint8 Pace = 0;
    UPROPERTY(Replicated) bool bCanWalk = false;
    FVector Feet() const;
    void Place(FVector Ground, float Heading, bool bHuman);
    void SetPace(uint8 InPace);
    void Locomotion(bool bPlayer);
    void CarryFromHands(const FTransform& Grip, EDTItem Item);
    FString Describe() const;
    bool CanMove() const { return bCanWalk && !bRestrained && !bGroundedSeat; }
    float Landing = 0;
private:
    TSharedPtr<FPartyFigure> Figure;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Held;
    EDTItem Drawn = EDTItem::None;
    int32 DrawnLook = -1;
    EDTOutfit DrawnOutfit = EDTOutfit::Guest;
    bool bSelf = false;
    float Walked = 0;
    float StepDelay = 0;
    float LastPace = -1;
};
