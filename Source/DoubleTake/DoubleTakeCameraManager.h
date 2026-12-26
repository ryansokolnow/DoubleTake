#pragma once
#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "DoubleTakeCameraManager.generated.h"

UCLASS()
class ADoubleTakeCameraManager : public APlayerCameraManager
{
    GENERATED_BODY()
public:
    ADoubleTakeCameraManager();
    virtual void UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime) override;
private:
    double Stride = 0;
    float Motion = 0;
    float Side = 0;
    float Height = 166;
    float Zoom = 0;
    float Run = 0;
    float HeadTurn = 0;
    float Nod = 0;
    FRotator Prior = FRotator::ZeroRotator;
    FVector Velocity = FVector::ZeroVector;
    TWeakObjectPtr<AActor> PriorBody;
};
