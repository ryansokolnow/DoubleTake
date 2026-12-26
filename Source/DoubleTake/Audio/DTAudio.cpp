#include "Audio/DTAudio.h"
#include "Play/DTYacht.h"
#include "Network/DTGameInstance.h"
#include "DoubleTake.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"

namespace
{
    constexpr const TCHAR* DTWaveNames[]={TEXT("Tick"),TEXT("Select"),TEXT("Step"),TEXT("Door"),TEXT("Knock"),TEXT("Latch"),
        TEXT("Card"),TEXT("Pour"),TEXT("Glass"),TEXT("Clack"),TEXT("Camera"),TEXT("Radio"),TEXT("Horn"),
        TEXT("Music"),TEXT("Arrival"),TEXT("Announce"),TEXT("Success"),TEXT("Denied"),TEXT("Win"),TEXT("Loss"),
        TEXT("Loop_Room"),TEXT("Loop_Sea"),TEXT("Chat"),TEXT("Fabric"),TEXT("Loop_Music1"),TEXT("Loop_Music2")};
    static_assert(UE_ARRAY_COUNT(DTWaveNames)==int32(EDTNoise::Count)+2);
    bool HasAudio(UWorld* World)
    {
        static const bool bDisabled=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
        return !bDisabled && World && World->GetNetMode()!=NM_DedicatedServer && !World->bIsTearingDown;
    }
    FVector Listener(UWorld* World)
    {
        const auto* PC=World->GetFirstPlayerController();
        return PC && PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():FVector::ZeroVector;
    }
    USoundWave* Cue(UDTGameInstance* Game,int32 Index)
    {
        if (!Game || Index<0 || Index>=UE_ARRAY_COUNT(DTWaveNames)) return nullptr;
        if (!Game->Waves.Num())
        {
            for (const TCHAR* Name:DTWaveNames)
            {
                const FString Path=FString::Printf(TEXT("/Game/Nadine/Audio/%s.%s"),Name,Name);
                auto* Sound=LoadObject<USoundWave>(nullptr,*Path);
                Game->Waves.Add(Sound);
                if (!Sound) UE_LOG(LogDoubleTake,Error,TEXT("DT audio missing %s"),*Path);
            }
            Game->Attenuation=NewObject<USoundAttenuation>(Game);
            auto& A=Game->Attenuation->Attenuation;
            A.bSpatialize=true;
            A.bAttenuate=true;
            A.AttenuationShapeExtents=FVector(145,0,0);
            A.FalloffDistance=1040;
            A.NonSpatializedRadiusStart=135; A.NonSpatializedRadiusEnd=60;
            UE_LOG(LogDoubleTake,Display,TEXT("DT audio loaded %d waves"),Game->Waves.Num());
        }
        return Game->Waves[Index];
    }
}

void DT::PlayUi(UWorld* World, EDTNoise Kind, float Gain)
{
    if (!HasAudio(World)) return;
    auto* Game=World->GetGameInstance<UDTGameInstance>();
    if (auto* Sound=Cue(Game,int32(Kind))) UGameplayStatics::PlaySound2D(World,Sound,Game->Options.Volume*Gain*.7f);
}

void DT::PlaySoundAt(UWorld* World, EDTNoise Kind, FVector Position, float Gain)
{
    if (!HasAudio(World)) return;
    auto* Game=World->GetGameInstance<UDTGameInstance>();
    if (Kind==EDTNoise::Horn || Kind==EDTNoise::Announce) {PlayUi(World,Kind,Gain);return;}
    if (FVector::DistSquared(Listener(World),Position)>FMath::Square(1185.)) return;
    if (auto* Sound=Cue(Game,int32(Kind)))
    {
        const float Pitch=Kind==EDTNoise::Step?FMath::FRandRange(.91f,1.09f):1.f;
        UGameplayStatics::PlaySoundAtLocation(World,Sound,Position,Gain*Game->Options.Volume,Pitch,0,Game->Attenuation);
    }
}

void ADTYacht::RefreshMusic()
{
    UWorld* World=GetWorld();
    if (!HasAudio(World)) return;
    const auto* GS=World->GetGameState<ADTMatch>();
    auto* Game=GetGameInstance<UDTGameInstance>();
    if (!GS || !Game) return;
    const FVector Ear=Listener(World);
    const bool bRoom=Ear.Z<310 && Ear.X>-945 && Ear.X<1225 && FMath::Abs(Ear.Y)<424;
    const float Mix=Game->Options.Volume;
    auto Loop=[&](TObjectPtr<UAudioComponent>& Speaker,int32 Index,float Gain)
    {
        if (!IsValid(Speaker))
        {
            auto* Sound=Cue(Game,Index);
            if (!Sound) return;
            const float Start=FMath::Fmod(GS->Now(),FMath::Max(.01f,Sound->Duration));
            Speaker=UGameplayStatics::SpawnSound2D(World,Sound,.001f,1,Start,nullptr,false,false);
        }
        if (Speaker) Speaker->SetVolumeMultiplier(Gain*Mix);
    };
    Loop(Water,int32(EDTNoise::Sea),bRoom?.05f:.31f);
    Loop(Voices,int32(EDTNoise::Room),bRoom?.36f:.235f);
    int32 Track=GS->Score.Music;
    if (LastMusic!=Track)
    {
        if (IsValid(DanceFloor)) {DanceFloor->Stop(); DanceFloor->DestroyComponent();DanceFloor=nullptr;}
        LastMusic=Track;
        Level=0;
    }
    const float Distance=FVector::Dist(Ear,FVector(-1760,266,175));
    Level=FMath::FInterpTo(Level,FMath::Clamp(1.04f-Distance/2970.f,.12f,1.f)*(bRoom?.52f:1.f),.04f,3.f);
    if (Track) Loop(DanceFloor,int32(EDTNoise::Count)+Track-1,Level*.43f);
}
