#include "Play/DTYacht.h"
#include "Play/DTMatch.h"
#include "Network/DTGameInstance.h"
#include "Scenery/Nadine.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Audio/DTAudio.h"
#include "TimerManager.h"

ADTYacht::ADTYacht()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Nadine")));
    RootComponent->SetMobility(EComponentMobility::Static);
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = .04f;
    bNetLoadOnClient = true;
    SetNetAddressable();
}

void ADTYacht::Prepare()
{
    if (bReady || !GetWorld() || !GetWorld()->IsGameWorld()) return;
    bReady = true;
    const auto* GI = GetGameInstance<UDTGameInstance>();
    const int32 Quality = FParse::Param(FCommandLine::Get(), TEXT("nullrhi")) ? -1 : GI ? GI->Options.Quality : 0;
    Nadine::Build(this, Quality);
}

void ADTYacht::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    Prepare();
}

void ADTYacht::BeginPlay()
{
    Super::BeginPlay();
    Prepare();
}

void ADTYacht::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (GetNetMode() == NM_DedicatedServer || FParse::Param(FCommandLine::Get(), TEXT("nullrhi"))) return;
    const auto* GI = GetGameInstance<UDTGameInstance>();
    if (const auto* Match = GetWorld()->GetGameState<ADTMatch>())
    {
        Nadine::Update(this,Match->Now(),Match->Score.bLights, Match->Score.Music, GI ? GI->Options.Quality : 0);
        RefreshMusic();
    }
}

#if WITH_EDITOR
void ADTYacht::PostRegisterAllComponents()
{
    Super::PostRegisterAllComponents();
    UWorld* World = GetWorld();
    if (!World || IsRunningCommandlet() || World->WorldType != EWorldType::Editor || Preview.IsValid()) return;
    // Editor previews are transient. PIE and packaged games build their own fresh components.
    World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
    {
        UWorld* W = GetWorld();
        if (!W || W->WorldType != EWorldType::Editor || W->bIsTearingDown || Preview.IsValid()) return;
        FActorSpawnParameters Params;
        Params.ObjectFlags = RF_Transient | RF_DuplicateTransient | RF_TextExportTransient;
        Params.bTemporaryEditorActor = true;
        AActor* Model = W->SpawnActor<AActor>(AActor::StaticClass(),FTransform::Identity,Params);
        if (!Model) return;
        Model->SetActorLabel(TEXT("Nadine • scenery preview"), false);
        USceneComponent* Anchor = NewObject<USceneComponent>(Model);
        Anchor->SetMobility(EComponentMobility::Static);
        Model->SetRootComponent(Anchor);
        Anchor->RegisterComponent();
        Preview = Model;
        Nadine::Build(Model,0);
    }));
}
void ADTYacht::Destroyed()
{
    if (Preview.IsValid() && GetWorld() && !GetWorld()->bIsTearingDown) Preview->Destroy();
    Super::Destroyed();
}
#endif
