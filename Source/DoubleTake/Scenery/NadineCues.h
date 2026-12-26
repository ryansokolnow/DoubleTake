#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NadineCues.generated.h"

class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UProceduralMeshComponent;

/** All dynamic scenery references belong to a single world and disappear with its deck. */
UCLASS()
class UNadineCues final : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Bulbs;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MusicPanel;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Swell;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Boats;
    TArray<FVector> Moorings;
    TArray<FVector> SwellPositions;
    TArray<FVector> SwellNormal;
    TArray<int32> MinimumQuality;
    float LastSwell = -1.f;
    float LastBeat = -1.f;
    int32 LastQuality = -1;
    int32 LastTrack = -1;
    int32 LastSwitch = -1;
};
