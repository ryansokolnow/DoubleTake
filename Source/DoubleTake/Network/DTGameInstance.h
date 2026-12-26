#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "DTGameInstance.generated.h"

struct FDTPreferences
{
    int32 Quality = 0;
    int32 Population = 18;
    float Motion = .6f;
    float Stick = 1.f;
    float Mouse = 1.f;
    float Dead = .17f;
    float Volume = .7f;
    bool bInvert = false;
    bool bClean = false;
    bool bCaptions = true;

    void Load();
    void Save() const;
    void ApplyGraphics() const;
    FString QualityName() const;
};

struct FDTSession
{
    FString Address;
    int32 Occupied = 0;
    double LastSeen = 0;
};

/** Local session transport boundary. No online store, login or matchmaking required. */
class IDTSessionDiscovery
{
public:
    virtual ~IDTSessionDiscovery() = default;
    virtual void Tick(bool bAdvertise, bool bFind, int32 Count, int32 Port) = 0;
    virtual const TArray<FDTSession>& Visible() const = 0;
};

UCLASS()
class UDTGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;
    virtual void Shutdown() override;
    virtual void ReturnToMainMenu() override;
    FDTPreferences Options;
    UPROPERTY(Transient) TArray<TObjectPtr<class USoundWave>> Waves;
    UPROPERTY(Transient) TObjectPtr<class USoundAttenuation> Attenuation;
    TSharedPtr<IDTSessionDiscovery> Discovery;
    FString LastError;
    FString Address;
    FString LocalIP;
    FString Hardware;
    bool bTravelling = false;
    double TravelStarted = 0;
    bool bAwaitingHost = false;

    void BeginLocalPlay();
    void Host();
    void Join(const FString& Text);
    void Leave();
    void CheckSessions(bool bBrowsing, int32 Count);
    static bool ParseAddress(const FString& Entry, FString& Normal);
private:
    void NetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Message);
    void TravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Message);
};
