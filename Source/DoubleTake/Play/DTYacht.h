#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DTYacht.generated.h"

/** Level-owned anchor for identically named movement bases and local-only visual scenery. */
UCLASS()
class DOUBLETAKE_API ADTYacht : public AActor
{
    GENERATED_BODY()
public:
    ADTYacht();
    virtual void PostInitializeComponents() override;
    virtual void Tick(float DeltaTime) override;
    virtual void BeginPlay() override;
    void Prepare();
    void RefreshMusic();
    bool bReady = false;
#if WITH_EDITOR
    virtual void PostRegisterAllComponents() override;
    virtual void Destroyed() override;
    TWeakObjectPtr<AActor> Preview;
#endif
private:
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> DanceFloor;
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> Water;
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> Voices;
    int32 LastMusic = -1;
    float Level = 0;
};
