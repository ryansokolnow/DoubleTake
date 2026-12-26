#include "Network/DTGameInstance.h"
#include "Play/DTMatch.h"
#include "DoubleTake.h"
#include "Common/UdpSocketBuilder.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"

namespace DTNet
{
    constexpr uint16 DiscoveryPort = 17779;
    constexpr uint8 Query[8] = { 'D','T','P','V', 1, 0, 0, 0 };
    const TCHAR* Section = TEXT("DoubleTake.Options");
    static int32 MemoryGiB()
    {
        return static_cast<int32>((FPlatformMemory::GetConstants().TotalPhysical + (1ull<<29)) >> 30);
    }

    // Connectionless discovery exchanges only a version, seat count and game port.
    // Direct travel continues to work if the OS disallows subnet broadcasts.
    class FLan final : public IDTSessionDiscovery
    {
        FSocket* Socket = nullptr;
        double LastPing = -100;
        double LastAttempt = -100;
        bool bListening = false;
        TArray<FDTSession> Servers;
        void Close()
        {
            if (Socket)
            {
                Socket->Close();
                if (ISocketSubsystem* Sub = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)) Sub->DestroySocket(Socket);
                Socket = nullptr;
            }
            Servers.Reset();
            LastPing = -100;
            LastAttempt = -100;
        }
    public:
        virtual ~FLan() override { Close(); }
        virtual const TArray<FDTSession>& Visible() const override { return Servers; }
        virtual void Tick(bool bAdvertise, bool bFind, int32 Count, int32 Port) override
        {
            if (bAdvertise != bListening || (!bAdvertise && !bFind))
            {
                Close();
                bListening = bAdvertise;
            }
            if ((!bAdvertise && !bFind) || !ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)) return;
            double Now = FPlatformTime::Seconds();
            bool bLocal = FParse::Param(FCommandLine::Get(), TEXT("DTLocalOnly"));
            if (!Socket)
            {
                if (Now - LastAttempt < 3) return;
                LastAttempt = Now;
                FUdpSocketBuilder Builder(TEXT("Nadine LAN"));
                Builder.AsNonBlocking().WithReceiveBufferSize(8192);
                if (!bAdvertise && !bLocal) Builder.WithBroadcast();
                Builder.BoundToEndpoint(FIPv4Endpoint(bLocal ? FIPv4Address::InternalLoopback : FIPv4Address::Any, bAdvertise ? DiscoveryPort : 0));
                Socket = Builder.Build();
                if (!Socket) return;
            }
            int32 Sent = 0;
            if (bFind && !bAdvertise && Now - LastPing > 1.2)
            {
                LastPing = Now;
                const FIPv4Endpoint Destination(bLocal ? FIPv4Address::InternalLoopback : FIPv4Address::LanBroadcast, DiscoveryPort);
                Socket->SendTo(Query, sizeof(Query), Sent, *Destination.ToInternetAddr());
                Servers.RemoveAll([Now](const auto& S){ return Now - S.LastSeen > 4.5; });
            }
            uint32 Size = 0;
            for (int32 N=0; N<8 && Socket->HasPendingData(Size); ++N)
            {
                uint8 Data[32]{};
                int32 Read = 0;
                TSharedRef<FInternetAddr> Peer = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
                if (!Socket->RecvFrom(Data, sizeof(Data), Read, *Peer) || Read != sizeof(Query) ||
                    FMemory::Memcmp(Data, Query, 5)) continue;
                if (bAdvertise)
                {
                    if (FMemory::Memcmp(Data, Query, sizeof(Query)) || Port <= 0 || Port > 65535) continue;
                    Data[5] = uint8(Count + 1);
                    Data[6] = uint8(Port >> 8);
                    Data[7] = uint8(Port);
                    Socket->SendTo(Data, Read, Sent, *Peer);
                }
                else if (Peer->GetPort() == DiscoveryPort && Data[5] >= 1 && Data[5] <= 5)
                {
                    FString Normal;
                    if (!UDTGameInstance::ParseAddress(FString::Printf(TEXT("%s:%d"), *Peer->ToString(false), Data[6]*256 + Data[7]), Normal)) continue;
                    auto* Session = Servers.FindByPredicate([&Normal](const auto& S) { return S.Address == Normal; });
                    if (!Session && Servers.Num() < 8) Session = &Servers.AddDefaulted_GetRef();
                    if (Session) *Session = {Normal, Data[5] - 1, Now};
                }
            }
        }
    };
}

void FDTPreferences::Load()
{
    const int32 GB = DTNet::MemoryGiB();
    Quality = GB <= 10 ? 0 : GB <= 24 ? 1 : 2;
    Population = GB <= 10 ? 18 : GB <= 20 ? 24 : 28;
    const TCHAR* Section = FParse::Param(FCommandLine::Get(), TEXT("DTTestNoSave")) ? TEXT("DoubleTake.TestDefaults") : DTNet::Section;
    GConfig->GetInt(Section, TEXT("Quality"), Quality, GGameUserSettingsIni);
    GConfig->GetInt(Section, TEXT("Population"), Population, GGameUserSettingsIni);
    GConfig->GetFloat(Section, TEXT("Motion"), Motion, GGameUserSettingsIni);
    GConfig->GetFloat(Section, TEXT("Stick"), Stick, GGameUserSettingsIni);
    GConfig->GetFloat(Section, TEXT("Mouse"), Mouse, GGameUserSettingsIni);
    GConfig->GetFloat(Section, TEXT("DeadZone"), Dead, GGameUserSettingsIni);
    GConfig->GetFloat(Section, TEXT("Volume"), Volume, GGameUserSettingsIni);
    GConfig->GetBool(Section, TEXT("Invert"), bInvert, GGameUserSettingsIni);
    GConfig->GetBool(Section, TEXT("Clean"), bClean, GGameUserSettingsIni);
    GConfig->GetBool(Section, TEXT("Captions"), bCaptions, GGameUserSettingsIni);
    FParse::Value(FCommandLine::Get(), TEXT("DTQuality="), Quality);
    FParse::Value(FCommandLine::Get(), TEXT("DTCrowd="), Population);
    Quality = FMath::Clamp(Quality, 0, 3);
    Population = FMath::Clamp(Population, 14, 36);
    Motion = FMath::Clamp(Motion, 0.f, 1.f);
    Dead = FMath::Clamp(Dead, .04f, .36f);
    Mouse = FMath::Clamp(Mouse, .2f, 3.f);
    Stick = FMath::Clamp(Stick, .3f, 3.f);
    Volume = FMath::Clamp(Volume, 0.f, 1.f);
}

void FDTPreferences::Save() const
{
    if (FParse::Param(FCommandLine::Get(), TEXT("DTTestNoSave"))) return;
    const TCHAR* Section = DTNet::Section;
    GConfig->SetInt(Section, TEXT("Quality"), Quality, GGameUserSettingsIni);
    GConfig->SetInt(Section, TEXT("Population"), Population, GGameUserSettingsIni);
    GConfig->SetFloat(Section, TEXT("Motion"), Motion, GGameUserSettingsIni);
    GConfig->SetFloat(Section, TEXT("Stick"), Stick, GGameUserSettingsIni);
    GConfig->SetFloat(Section, TEXT("Mouse"), Mouse, GGameUserSettingsIni);
    GConfig->SetFloat(Section, TEXT("DeadZone"), Dead, GGameUserSettingsIni);
    GConfig->SetFloat(Section, TEXT("Volume"), Volume, GGameUserSettingsIni);
    GConfig->SetBool(Section, TEXT("Invert"), bInvert, GGameUserSettingsIni);
    GConfig->SetBool(Section, TEXT("Clean"), bClean, GGameUserSettingsIni);
    GConfig->SetBool(Section, TEXT("Captions"), bCaptions, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
}

FString FDTPreferences::QualityName() const
{
    const TCHAR* Names[] = {TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Cinematic")};
    return Names[FMath::Clamp(Quality, 0, 3)];
}

void FDTPreferences::ApplyGraphics() const
{
    if (!GEngine || IsRunningDedicatedServer() || FParse::Param(FCommandLine::Get(), TEXT("nullrhi"))) return;
    if (UGameUserSettings* Settings = GEngine->GetGameUserSettings())
    {
        const float Scale[] = {78.f, 87.f, 100.f, 100.f};
        Settings->SetOverallScalabilityLevel(Quality == 3 ? 4 : Quality);
        Settings->SetShadowQuality(Quality == 0 ? 1 : Quality + 1);
        Settings->SetTextureQuality(FMath::Clamp(Quality + 1, 1, 3));
        Settings->SetAntiAliasingQuality(FMath::Clamp(Quality + 1, 1, 3));
        Settings->SetPostProcessingQuality(FMath::Clamp(Quality + 1, 1, 3));
        Settings->SetGlobalIlluminationQuality(0);
        Settings->SetReflectionQuality(Quality == 0 ? 0 : Quality);
        Settings->SetResolutionScaleValueEx(Scale[Quality]);
        Settings->SetFrameRateLimit(Quality == 0 ? 45.f : 60.f);
        Settings->ApplyNonResolutionSettings();
        // Screen percentage can be overridden by the editor viewport or command line.
    }
}

void UDTGameInstance::Init()
{
    Super::Init();
    Discovery = MakeShared<DTNet::FLan>();
    Options.Load();
    Hardware = FString::Printf(TEXT("%s  /  %d GB"), *FPlatformMisc::GetCPUBrand(), DTNet::MemoryGiB());
    UE_LOG(LogDoubleTake, Display, TEXT("DT machine %s | %s | %d guests"), *Hardware, *Options.QualityName(), Options.Population);
    if (GEngine)
    {
        GEngine->OnNetworkFailure().AddUObject(this, &UDTGameInstance::NetworkFailure);
        GEngine->OnTravelFailure().AddUObject(this, &UDTGameInstance::TravelFailure);
    }
}

void UDTGameInstance::Shutdown()
{
    if (GEngine)
    {
        GEngine->OnNetworkFailure().RemoveAll(this);
        GEngine->OnTravelFailure().RemoveAll(this);
    }
    Discovery.Reset();
    Super::Shutdown();
}

void UDTGameInstance::BeginLocalPlay()
{
    bTravelling = false;
    if (GetWorld()->GetNetMode() == NM_ListenServer)
    {
        LastError.Reset();
        bool bAll = false;
        if (auto* Sub = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
        {
            LocalIP = Sub->GetLocalHostAddr(*GLog, bAll)->ToString(false);
            TArray<TSharedPtr<FInternetAddr>> Adapters;
            Sub->GetLocalAdapterAddresses(Adapters);
            for (const auto& Addr : Adapters)
            {
                const FString IP = Addr->ToString(false);
                if (IP.StartsWith(TEXT("192.168.")) || IP.StartsWith(TEXT("10.")) || IP.StartsWith(TEXT("172.")))
                {
                    LocalIP = IP;
                    if (IP.StartsWith(TEXT("192.168."))) break;
                }
            }
        }
        if (FParse::Param(FCommandLine::Get(), TEXT("DTLocalOnly"))) LocalIP = TEXT("127.0.0.1");
        LocalIP += FString::Printf(TEXT(":%d"), GetWorld()->URL.Port);
    }
    else if (bAwaitingHost && GetWorld()->GetNetMode() != NM_Client)
    {
        LastError = TEXT("Could not host. Check whether the game port is in use.");
    }
    bAwaitingHost = false;
    Options.ApplyGraphics();
}

bool UDTGameInstance::ParseAddress(const FString& Entry, FString& Normal)
{
    FString IP = Entry.TrimStartAndEnd(), Port = TEXT("7777");
    if (IP.Len() > 21 || IP.IsEmpty()) return false;
    if (int32 Pos = INDEX_NONE; IP.FindChar(':', Pos))
    {
        Port = IP.Mid(Pos+1);
        IP.LeftInline(Pos);
    }
    auto Digits = [](const FString& S)
    {
        if (S.IsEmpty()) return false;
        for (TCHAR C : S) if (C < '0' || C > '9') return false;
        return true;
    };
    if (!Digits(Port) || Port.Len() > 5 || FCString::Atoi(*Port) < 1 || FCString::Atoi(*Port) > 65535) return false;
    if (IP.Equals(TEXT("localhost"), ESearchCase::IgnoreCase)) IP = TEXT("127.0.0.1");
    TArray<FString> Bytes;
    IP.ParseIntoArray(Bytes, TEXT("."), false);
    if (Bytes.Num() != 4) return false;
    for (FString& B : Bytes)
    {
        if (!Digits(B) || B.Len() > 3 || FCString::Atoi(*B) > 255) return false;
        B = FString::FromInt(FCString::Atoi(*B));
    }
    if (FCString::Atoi(*Bytes[0]) == 0 || FCString::Atoi(*Bytes[0]) >= 224) return false;
    Normal = FString::Join(Bytes, TEXT(".")) + TEXT(":") + FString::FromInt(FCString::Atoi(*Port));
    return true;
}

void UDTGameInstance::CheckSessions(bool bBrowsing, int32 Count)
{
    if (!Discovery.IsValid() || !GetWorld()) return;
    const ENetMode Mode = GetWorld()->GetNetMode();
    Discovery->Tick(!bTravelling && (Mode == NM_ListenServer || Mode == NM_DedicatedServer),
                    !bTravelling && bBrowsing, Count, GetWorld()->URL.Port);
}

void UDTGameInstance::Host()
{
    if (bTravelling || !GetWorld()) return;
    LastError.Reset();
    bTravelling = bAwaitingHost = true;
    TravelStarted = FPlatformTime::Seconds();
    UGameplayStatics::OpenLevel(this, FName(DT::Map), true, TEXT("listen"));
}

void UDTGameInstance::Join(const FString& Text)
{
    if (bTravelling || !GetFirstLocalPlayerController()) return;
    FString Normal;
    if (!ParseAddress(Text, Normal))
    {
        LastError = TEXT("Enter an IPv4 address, for example 192.168.1.54");
        return;
    }
    Address = Normal;
    LastError.Reset();
    bTravelling = true;
    TravelStarted = FPlatformTime::Seconds();
    GetFirstLocalPlayerController()->ClientTravel(Normal, TRAVEL_Absolute);
}

void UDTGameInstance::Leave()
{
    bAwaitingHost = false;
    bTravelling = false;
    if (Discovery) Discovery->Tick(false, false, 0, 0);
    if (GetWorld()) UGameplayStatics::OpenLevel(this, FName(DT::Map), true);
}

void UDTGameInstance::ReturnToMainMenu()
{
    Leave();
}

void UDTGameInstance::NetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Message)
{
    if (World && World != GetWorld()) return;
    if (World && World->GetNetMode() == NM_ListenServer && !bAwaitingHost) return;
    bTravelling = bAwaitingHost = false;
    LastError = Message.Contains(TEXT("FULL")) ? TEXT("All four seats are taken.") : TEXT("Connection lost. Check the host address and try again.");
    UE_LOG(LogDoubleTake, Warning, TEXT("DT network %d %s"), int32(Type), *Message);
}

void UDTGameInstance::TravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Message)
{
    if (World && World != GetWorld()) return;
    bTravelling = bAwaitingHost = false;
    LastError = TEXT("Could not load the session. Check the host and game version.");
    UE_LOG(LogDoubleTake, Warning, TEXT("DT travel %d %s"), int32(Type), *Message);
}
