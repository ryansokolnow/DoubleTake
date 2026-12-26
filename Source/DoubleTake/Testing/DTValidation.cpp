#include "Testing/DTValidation.h"
#include "Play/DTParty.h"
#include "DoubleTakeGameMode.h"
#include "Network/DTGameInstance.h"
#include "DoubleTake.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"

#if !UE_BUILD_SHIPPING
struct FDTClientTest
{
    FString Name;
    int32 Stage = 0;
    int32 FrameCount = 0;
    int32 Photo = 0;
    double At = 0;
    double Started = 0;
    double SampleStart = 0;
    float TotalMS = 0;
    int32 Samples = 0;
    int32 Leg = -1;
    TArray<float> Timings;
    bool bTookPicture=false;
};

void ADoubleTakePlayerController::FrameTest(float Dt)
{
    extern void DTNetworkCheck(ADoubleTakePlayerController&,float);
    DTNetworkCheck(*this,Dt);
    extern void DTInputCheck(ADoubleTakePlayerController&,float);
    DTInputCheck(*this,Dt);
    if (!ClientTest)
    {
        ClientTest = MakeShared<FDTClientTest>();
        FParse::Value(FCommandLine::Get(),TEXT("DTView="),ClientTest->Name);
        ClientTest->Started = FPlatformTime::Seconds();
    }
    auto& T=*ClientTest;
    if (T.Name.IsEmpty() || !Match() || !Body()) return;
    const double Time=FPlatformTime::Seconds()-T.Started;
    if (Time > 800)
    {
        UE_LOG(LogDoubleTake, Error, TEXT("DT camera QA timed out"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (!HasAuthority() || GetNetMode()!=NM_Standalone) return;
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { T.At=Time+1.6; return; }
#endif
    if (Time < T.At || Time<1.3 || FScreenshotRequest::IsScreenshotRequested()) return;
    if (T.Name==TEXT("Perf"))
    {
        auto* GM=GetWorld()->GetAuthGameMode<ADoubleTakeGameMode>();
        if (!GM || !GM->Party) return;
        auto& Party=*GM->Party;
        if (T.Stage==0)
        {
            Party.Countdown();Party.BeginRound();
            Navigate(EDTPage::Game);
            T.Stage=1;T.SampleStart=Time;T.Timings.Reserve(1800);
            return;
        }
        const double Since=Time-T.SampleStart;
        const int32 Which=FMath::Min(4,int32(Since/5.));
        const FVector Point[]={FVector(-1950,10,0),FVector(-835,-30,0),FVector(210,25,0),FVector(-445,68,310),FVector(1370,45,0)};
        const double Turn[]={-9.,0.,-10.,24.,-8.};
        if (Which!=T.Leg)
        {
            T.Leg=Which;
            Body()->Place(Point[Which],Turn[Which],true);
        }
        SetControlRotation(FRotator(-8.+5.*FMath::Cos(Since*1.2),Turn[Which]+52.*FMath::Sin(Since*.86),0));
        if (!T.bTookPicture && Since>=7.5)
        {
            T.bTookPicture=true;
            auto& Owner=Party.People[0];
            Party.Add(Owner,EDTItem::Camera);
            Party.UseHand(Owner,nullptr,GetControlRotation().Vector());
            Party.Flush(true);
        }
        if (Since>2 && Since<=25 && Dt>0) {T.TotalMS+=Dt*1000;T.Timings.Add(Dt*1000);}
        if (Since>25)
        {
            T.Timings.Sort();
            T.Samples=T.Timings.Num();
            if (T.Samples>0)
            {
                auto Q=[&](double Percent){return T.Timings[FMath::FloorToInt(Percent*(T.Samples-1))];};
                UE_LOG(LogDoubleTake,Display,TEXT("DT PERF COMPLETE quality=%d crowd=%d frames=%d mean_fps=%.1f p50_ms=%.2f p95_ms=%.2f p99_ms=%.2f worst_ms=%.2f memories=%d audio=%d"),
                    LocalGame()->Options.Quality,Party.Score().Population,T.Samples,T.Samples*1000.f/T.TotalMS,Q(.5),Q(.95),Q(.99),T.Timings.Last(),
                    Party.People[2].Memory.Num()+Party.People[3].Memory.Num(),LocalGame()->Waves.Num());
            }
            T.Name.Reset();FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (T.Name==TEXT("Gallery"))
    {
        const TCHAR* Shots[]={TEXT("Title"),TEXT("Lobby"),TEXT("Settings"),TEXT("Controls"),TEXT("AtDesk"),TEXT("CheckIn"),TEXT("Inventory"),TEXT("InHand"),
            TEXT("Cocktail"),TEXT("Film"),TEXT("Tray"),TEXT("Mirror"),TEXT("Guard"),TEXT("Book"),TEXT("Result")};
        auto* GM=GetWorld()->GetAuthGameMode<ADoubleTakeGameMode>();
        if (!GM || !GM->Party) return;
        auto& Party=*GM->Party;
        if (T.Photo>=UE_ARRAY_COUNT(Shots))
        {
            UE_LOG(LogDoubleTake,Display,TEXT("DT TOUR gallery done"));
            FPlatformMisc::RequestExit(false);
            T.Name.Reset();
            return;
        }
        if (T.Stage==0)
        {
            T.At=Time+1.1;
            T.FrameCount=0;
            T.Stage=1;
            auto PlaceAt=[this](FVector Feet,float Heading,float Pitch)
            {
                Body()->Place(Feet,Heading,true);
                SetControlRotation(FRotator(Pitch,Heading,0));
            };
            auto& A=Party.People[0];
            auto ShowProp=[&](EDTItem Kind)
            {
                Party.Add(A,Kind);
                Party.Flush(true);
                bFocus=true;
                Posture();
            };
            switch(T.Photo)
            {
                case 0: break;
                case 1: Choose(0); break;
                case 2: Choose(3); break;
                case 3: Back(); Choose(2);break;
                case 4:
                    Back();Party.Countdown();Party.BeginRound();Party.bHoldBots=true;
                    Navigate(EDTPage::Game);PlaceAt(FVector(-2267,-285,0),0,-23);T.At+=.45;break;
                case 5: Party.EquipCover(A,1);Party.Flush(true);bFocus=true;Posture();break;
                case 6: Navigate(EDTPage::Pockets);break;
                case 7: Navigate(EDTPage::Game);PlaceAt(FVector(-1887,-91,0),-24,-19);bFocus=true;Posture();bScreenGrab=true;break;
                case 8: ShowProp(EDTItem::Drink);break;
                case 9: ShowProp(EDTItem::Camera);break;
                case 10: ShowProp(EDTItem::Tray);break;
                case 11: PlaceAt(FVector(986,239,0),93,-4);bFocus=false;Posture();Party.Select(A,-1);
                    Party.Station(EDTStation::Mirror)->InspectMirror(6.f);T.At+=.8;break;
                case 12:
                {
                    bScreenGrab=false;
                    Party.EndRound(false,TEXT("Review"));Party.Lobby(this,EDTLobby::Rematch,0);Party.Lobby(this,EDTLobby::ChangeTeam,0);
                    Party.Countdown();Party.BeginRound();
                    auto& Other=Party.People[5];
                    PlaceAt(FVector(-1385,35,0),0,-6);
                    Other.Body()->Place(FVector(-1228,35,0),180,false);
                    Party.Inspect(Party.People[2],Other);
                    Party.Flush(true);
                    break;
                }
                case 13: Navigate(EDTPage::GuestBook);break;
                case 14: Party.EndRound(false,TEXT("Security made two confirmed stops."));break;
            }
        }
        else if (++T.FrameCount>=4)
        {
            UE_LOG(LogDoubleTake,Display,TEXT("DT TOUR %s %.2f ms"),Shots[T.Photo],Dt*1000);
            FScreenshotRequest::RequestScreenshot(FString(TEXT("DT_"))+Shots[T.Photo],false,false);
            ++T.Photo; T.Stage=0;T.At=Time+.23;
        }
        return;
    }
    if (T.Name == TEXT("Tour"))
    {
        struct FShot { FVector At; float Yaw; float Pitch; const TCHAR* Label; };
        const FShot Views[] = {
            {{-2420,-265,0},0,-4,TEXT("Arrival")}, {{-1575,42,0},-78,-8,TEXT("Bar")},
            {{-680,1,0},35,-6,TEXT("Salon")}, {{584,0,310},0,-10,TEXT("Bridge")},
            {{-458,55,310},-40,-10,TEXT("Sun")}, {{570,-246,0},-43,-9,TEXT("Galley")},
            {{1420,-82,0},16,-6,TEXT("Bow")}, {{235,231,0},40,-12,TEXT("Cabin")},
            {{-1706,20,0},59,-6,TEXT("Dance")}, {{-1110,-210,0},-24,-70,TEXT("Body")},
            {{-1808,-90,0},-45,-23,TEXT("Hands")}, {{-1140,-114,0},-151,-4,TEXT("Party")}
        };
        if (T.Photo>=UE_ARRAY_COUNT(Views))
        {
            UE_LOG(LogDoubleTake,Display,TEXT("DT TOUR done"));
            FPlatformMisc::RequestExit(false);
            T.Name.Reset();
            return;
        }
        bScreenGrab=true;
        auto& Shot=Views[T.Photo];
        if (T.Stage==0)
        {
            Navigate(EDTPage::Game);
            Body()->Place(Shot.At, Shot.Yaw,true);
            SetControlRotation(FRotator(Shot.Pitch,Shot.Yaw,0));
            Body()->Carry=T.Photo==10?EDTItem::Drink:EDTItem::None;
            T.At=Time+1.5;
            T.Stage=1;
            T.FrameCount=0;
        }
        else if (++T.FrameCount>=6)
        {
            UE_LOG(LogDoubleTake,Display,TEXT("DT TOUR %s dt=%.2fms"), Shot.Label,Dt*1000);
            FScreenshotRequest::RequestScreenshot(FString(TEXT("DT_"))+Shot.Label,false,false);
            ++T.Photo;
            T.Stage=0;
            T.At=Time+.35;
        }
    }
}

TSharedPtr<FDTValidation> FDTValidation::Create(FDTParty& P)
{
    FString Name;
    if (!FParse::Value(FCommandLine::Get(),TEXT("DTValidate="),Name) ||
        !FParse::Param(FCommandLine::Get(),TEXT("DTLocalOnly")) || P.World->GetNetMode()!=NM_Standalone) return {};
    auto Result = MakeShared<FDTValidation>();
    Result->Suite=Name;
    Result->Started = FPlatformTime::Seconds();
    P.bTest=true;
    return Result;
}

void FDTValidation::Expect(bool Value, const FString& What)
{
    ++Checks;
    if (!Value)
    {
        ++Failures;
        UE_LOG(LogDoubleTake, Error, TEXT("DT QA FAILED %s"),*What);
    }
    else UE_LOG(LogDoubleTake,Display,TEXT("DT QA pass %s"),*What);
}

void FDTValidation::Tick(FDTParty& P, float Dt)
{
    if (Suite==TEXT("Interactions"))
    {
        extern void DTInteractionChecks(FDTValidation&,FDTParty&);
        DTInteractionChecks(*this,P);
        UE_LOG(LogDoubleTake,Display,TEXT("DT QA COMPLETE checks=%d failures=%d"),Checks,Failures);
        Suite.Reset();
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (Suite==TEXT("Bots"))
    {
        if (Stage==0)
        {
            P.bReadyForPlay=false;
            if (P.People[0].Player.IsValid()) P.Detach(P.People[0].Player.Get());
            P.bAllBots=true;
            Iterations=12;
            FParse::Value(FCommandLine::Get(),TEXT("DTRounds="),Iterations);
            Iterations=FMath::Clamp(Iterations,1,200);
            P.Now=1;
            P.Countdown();
            P.BeginRound();
            Stage=1;
        }
        // Reuse actual physics, intent, occlusion, fixed step and adjudication.
        // The artificial clock advances only inside this standalone development test.
        for (int32 I=0;I<160 && P.Score().Phase==EDTPhase::Playing;++I)
        {
            P.Elapsed+=.05f;
            P.Now=P.Score().Began+P.Elapsed;
            P.Step(.05f);
            if (FParse::Param(FCommandLine::Get(),TEXT("DTTraceBots")) && FMath::Fmod(P.Elapsed,10.f)<.05f)
                for (int32 J=0; J<4; ++J)
                {
                    auto& A=P.People[J];
                    UE_LOG(LogDoubleTake,Display,TEXT("DT sim t=%.1f seat=%d xyz=%s route=%d stage=%d mark=%d cover=%s credit=%d arrived=%d wait=%.1f stuck=%.1f"),
                           P.Elapsed,J,*A.Feet().ToCompactString(),A.Route,A.Stage,A.Mark,*A.Info.Cover.Serial,A.Info.bCleared,A.Info.bArrived,A.Wait,A.Recovery);
                }
        }
        if (P.Score().Phase==EDTPhase::Results)
        {
            for (int32 J=0; J<2; ++J)
            {
                auto& A=P.People[J];
                UE_LOG(LogDoubleTake,Display,TEXT("DT bot summary seat=%d xyz=%s route=%d stage=%d cover=%s credit=%d arrived=%d stuck=%.1f"),
                       J,*A.Feet().ToCompactString(),A.Route,A.Stage,*A.Info.Cover.Serial,A.Info.bCleared,A.Info.bArrived,A.Recovery);
            }
            if (P.Score().bImpostersWon) ++Wins;
            Expect(P.Elapsed>1 && P.Elapsed<=P.RoundDuration+.15f,TEXT("bounded round duration"));
            Expect(P.Score().Guests<=2 && P.Score().Stops<=2 && P.Score().Mistakes<=3,TEXT("bounded scoring"));
            if (P.Score().Round<Iterations)
            {
                P.Now+=2;
                P.Countdown();
                P.BeginRound();
            }
            else
            {
                if (Iterations>=12) Expect(Wins>0 && Wins<Iterations,TEXT("at least one win for each side"));
                UE_LOG(LogDoubleTake,Display,TEXT("DT QA COMPLETE rounds=%d imposters=%d security=%d checks=%d failures=%d real=%.2fs"),
                       Iterations,Wins,Iterations-Wins,Checks,Failures,FPlatformTime::Seconds()-Started);
                Suite.Reset();
                FPlatformMisc::RequestExit(false);
            }
        }
        return;
    }
    if (Suite == TEXT("Smoke"))
    {
        Expect(P.Fixtures.Num()>=40,TEXT("fixture set"));
        Expect(P.Book.Num()==P.Score().Population,TEXT("manifest population"));
        Expect(P.People.Num()==P.Score().Population+4,TEXT("four seats"));
        Expect(P.People[0].Human(),TEXT("first controller"));
        UE_LOG(LogDoubleTake,Display,TEXT("DT QA COMPLETE checks=%d failures=%d"),Checks,Failures);
        Suite.Reset();
        FPlatformMisc::RequestExit(false);
    }
}
#endif
