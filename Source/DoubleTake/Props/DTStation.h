#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Play/DTMatch.h"
#include "DTStation.generated.h"

class UBoxComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UProceduralMeshComponent;
class ADoubleTakeCharacter;

USTRUCT()
struct FDTStationState
{
    GENERATED_BODY()
    UPROPERTY() int32 Index = -2; // -1 is a new loose item
    UPROPERTY() EDTItem Stock = EDTItem::None;
    UPROPERTY() uint16 Revision = 0;
    UPROPERTY() int32 Occupant = -1;
    UPROPERTY() bool bOpen = false;
    UPROPERTY() bool bTaken = false;
};

UCLASS()
class ADTStation : public AActor
{
    GENERATED_BODY()
public:
    ADTStation();
    virtual void Tick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void BeginPlay() override;
    UPROPERTY(ReplicatedUsing=Sync) FDTStationState State;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Bounds;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Front;
    UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> Capture;
    UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Reflection;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Pane;
    FDTFixture Source{};
    FDTBelonging Contents; // server only, never broadcast card details
    float NextUse = 0;
    int32 ReservedBy = -1;
    float ReserveUntil = 0;
    void Initialize(int32 Index, const FDTBelonging& Stored);
    void Changed();
    bool Toggle();
    bool CanClose() const;
    FVector Approach(float Distance = 108.f) const;
    FVector Aim() const;
    bool IsContainer() const;
    bool IsExclusive() const;
    FString Hint(bool bGuard, bool bArmed) const;
    void InspectMirror(float Duration);
    UFUNCTION() void Sync();
private:
    bool bBuilt = false;
    float Blend = 0;
    float MirrorUntil = 0;
    float NextReflection = 0;
    void DrawPanel();
    void DrawMirror();
};

namespace DTInteraction
{
    struct FTarget
    {
        TWeakObjectPtr<AActor> Hit;
        FVector Point = FVector::ZeroVector;
        bool bFlat = false;
    };

    FTarget Trace(ADoubleTakeCharacter* Body, FVector Eye, FVector Aim);
    bool Valid(ADoubleTakeCharacter* Body, AActor* Target, FVector Aim, float Extra = 0.f);
    bool Clear(UWorld* World, FVector A, FVector B, const AActor* Ignore, const AActor* Other);
}
