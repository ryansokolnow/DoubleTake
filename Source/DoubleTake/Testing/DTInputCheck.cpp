#include "DoubleTakePlayerController.h"
#include "DoubleTakeGameMode.h"
#include "Play/DTParty.h"
#include "Network/DTGameInstance.h"
#include "DoubleTake.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Camera/PlayerCameraManager.h"
#include "InputKeyEventArgs.h"
#include "InputMappingContext.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformMisc.h"

#if !UE_BUILD_SHIPPING
namespace DTKeyQA
{
    struct FKeys
    {
        int32 Stage=0,Checks=0,Failures=0,Frames=0;
        bool bDone=false;
        double At=0;
        double Started=0;
        FVector Prior=FVector::ZeroVector;
        FRotator Turn=FRotator::ZeroRotator;
        float Clock=0;
        TArray<FKey> Up;
        void Expect(bool Condition,const TCHAR* What)
        {
            ++Checks;
            if (!Condition)
            {
                ++Failures;
                UE_LOG(LogDoubleTake,Error,TEXT("DT INPUT FAIL %s"),What);
            }
            else UE_LOG(LogDoubleTake,Display,TEXT("DT INPUT pass %s"),What);
        }
    };
}

void DTInputCheck(ADoubleTakePlayerController& PC,float Dt)
{
    static const bool bActive=FParse::Param(FCommandLine::Get(),TEXT("DTLocalOnly")) &&
                              FParse::Param(FCommandLine::Get(),TEXT("DTTestInput"));
    if (!bActive || !PC.IsLocalController() || PC.GetNetMode()!=NM_Standalone || !PC.Match() || !PC.Body()) return;
    static DTKeyQA::FKeys Data;
    auto& T=Data;
    if (T.bDone) return;
    const double Time=FPlatformTime::Seconds();
    if (!T.Started) {T.Started=Time;T.At=Time+.5;return;}
    auto* Mode=PC.GetWorld()->GetAuthGameMode<ADoubleTakeGameMode>();
    if (!Mode || !Mode->Party) return;
    auto& Party=*Mode->Party;
    auto& Person=Party.People[0];
    auto* B=PC.Body();
    auto* Camera=PC.PlayerCameraManager.Get();
    FViewport* Viewport=PC.GetWorld()->GetGameViewport()?PC.GetWorld()->GetGameViewport()->Viewport:nullptr;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Send=[&](FKey Key,bool Down)
    {
        PC.InputKey(FInputKeyEventArgs(Viewport,Device,Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Tap=[&](FKey Key){Send(Key,true);T.Up.Add(Key);};
    auto Axis=[&](FKey Key,float Value){PC.InputKey(FInputKeyEventArgs(Viewport,Device,Key,Value,Dt,1,FPlatformTime::Cycles64()));};
    auto Next=[&](double Delay=.25)
    {
        T.Stage++;T.Frames=0;
        T.At=FPlatformTime::Seconds()+Delay;
        UE_LOG(LogDoubleTake,Verbose,TEXT("DT INPUT phase=%d page=%d pos=%s view=%s"),T.Stage,int32(PC.Page),*B->Feet().ToCompactString(),*PC.GetControlRotation().ToCompactString());
    };
    auto Finish=[&]()
    {
        T.bDone=true;
        UE_LOG(LogDoubleTake,Display,TEXT("DT INPUT COMPLETE checks=%d failures=%d"),T.Checks,T.Failures);
        FPlatformMisc::RequestExit(false);
    };
    for (auto K:T.Up) Send(K,false);
    T.Up.Reset();
    if (Time-T.Started>60) {T.Expect(false,TEXT("bounded input test"));Finish();return;}
    if (T.Stage==16 || T.Stage==17) Axis(EKeys::Gamepad_LeftY,T.Stage==16?.05f:.89f);
    if (T.Stage==18) Axis(EKeys::Gamepad_RightX,.78f);
    if (T.Stage==19 || T.Stage==20) Axis(EKeys::Gamepad_RightY,.78f);
    if (T.Stage==22) Axis(EKeys::Gamepad_LeftTriggerAxis,.94f);
    if (T.Stage==26) Axis(EKeys::Gamepad_RightTriggerAxis,.96f);
    if (T.Stage>=18 && T.Stage<=21) Axis(EKeys::Gamepad_LeftY,0);
    if (T.Stage>=19 && T.Stage<=21) Axis(EKeys::Gamepad_RightX,0);
    if (T.Stage==21 || T.Stage==22) Axis(EKeys::Gamepad_RightY,0);
    if (T.Stage==23 || T.Stage==24) Axis(EKeys::Gamepad_LeftTriggerAxis,0);
    if (T.Stage==27 || T.Stage==28) Axis(EKeys::Gamepad_RightTriggerAxis,0);
    ++T.Frames;
    if (Time<T.At || T.Frames<5) return;
    using Page=EDTPage;
    switch (T.Stage)
    {
        case 0:
            T.Expect(PC.Page==Page::Main && PC.Actions && PC.Actions->GetMappings().Num()>=60,TEXT("menu and mapping context"));
            Party.bHoldBots=true;
            PC.LocalGame()->Options.bClean=false;
            Tap(EKeys::Gamepad_FaceButton_Bottom);Next();break;
        case 1:
            T.Expect(PC.Page==Page::Lobby,TEXT("gamepad confirmation opens lobby"));
            if (PC.Page!=Page::Lobby) PC.Navigate(Page::Lobby);
            Tap(EKeys::Gamepad_DPad_Down);Next();break;
        case 2:
            T.Expect(PC.Selection==1,TEXT("D-pad navigation"));
            Tap(EKeys::Gamepad_DPad_Up);Next();break;
        case 3:
            T.Expect(PC.Selection==0,TEXT("D-pad up"));
            Tap(EKeys::Enter);Next();break;
        case 4:
            T.Expect(Party.Score().Phase==EDTPhase::Countdown,TEXT("Enter ready"));
            if (Party.Score().Phase!=EDTPhase::Countdown) Party.Countdown();
            Party.BeginRound();
            Next(.48);break;
        case 5:
            T.Expect(PC.Page==Page::Game && B->CanMove(),TEXT("player gains control after countdown"));
            B->Place(FVector(-2335,-546,0),0,true);
            T.Prior=B->Feet();
            Send(EKeys::W,true);Next(.47);break;
        case 6:
            T.Expect(B->Feet().X-T.Prior.X>36 && B->GetVelocity().Size2D()>120,TEXT("keyboard forward with acceleration"));
            Send(EKeys::LeftShift,true);Next(.4);break;
        case 7:
            T.Expect(B->Pace==2 && B->GetVelocity().Size2D()>290,TEXT("sprint speed"));
            Send(EKeys::LeftShift,false);Send(EKeys::LeftAlt,true);Next(.48);break;
        case 8:
            T.Expect(B->Pace==1 && B->GetVelocity().Size2D()<=110,TEXT("slow walking"));
            Send(EKeys::LeftAlt,false);Send(EKeys::W,false);Next(.32);break;
        case 9:
            T.Expect(B->GetVelocity().Size2D()<5,TEXT("stop and brake"));
            Tap(EKeys::Gamepad_RightThumbstick);Next(.46);break;
        case 10:
            T.Expect(B->IsCrouched() && Camera->GetCameraLocation().Z-B->Feet().Z<121,TEXT("R3 crouch lowers eyes"));
            Tap(EKeys::C);Next(.46);break;
        case 11:
            T.Expect(!B->IsCrouched() && FMath::Abs(Camera->GetCameraLocation().Z-B->Feet().Z-166)<4,TEXT("stand and recover eye height"));
            T.Prior=Camera->GetCameraLocation();Send(EKeys::Gamepad_RightShoulder,true);Next(.31);break;
        case 12:
            T.Expect(B->Lean==1 && Camera->GetCameraLocation().Y-T.Prior.Y>16,TEXT("RB lean"));
            Send(EKeys::Gamepad_RightShoulder,false);Send(EKeys::Q,true);Next(.31);break;
        case 13:
            T.Expect(B->Lean== -1 && Camera->GetCameraLocation().Y<T.Prior.Y-15,TEXT("Q lean left"));
            Send(EKeys::Q,false);Tap(EKeys::SpaceBar);Next(.23);break;
        case 14:
            T.Expect(B->GetCharacterMovement()->IsFalling() && B->Feet().Z>15,TEXT("jump impulse"));
            Next(.76);break;
        case 15:
            T.Expect(!B->GetCharacterMovement()->IsFalling(),TEXT("landing"));
            T.Prior=B->Feet(); Next(.24);break;
        case 16:
            T.Expect(FVector::Dist2D(T.Prior,B->Feet())<4,TEXT("stick dead zone"));
            Next(.39);break;
        case 17:
            T.Expect(B->Feet().X-T.Prior.X>24,TEXT("left stick movement"));
            Axis(EKeys::Gamepad_LeftY,0);T.Turn=PC.GetControlRotation();
            Next(.38);break;
        case 18:
            T.Expect(PC.GetControlRotation().Yaw-T.Turn.Yaw>5,TEXT("right stick yaw"));
            T.Expect(B->GetVelocity().Size2D()<10,TEXT("released stick returns to rest"));
            Axis(EKeys::Gamepad_RightX,0);PC.LocalGame()->Options.bInvert=false;
            T.Turn=PC.GetControlRotation();Next(.4);break;
        case 19:
            T.Expect(FRotator::NormalizeAxis(PC.GetControlRotation().Pitch-T.Turn.Pitch)>4,TEXT("right stick up looks up"));
            PC.LocalGame()->Options.bInvert=true;T.Turn=PC.GetControlRotation();Next(.42);break;
        case 20:
            T.Expect(FRotator::NormalizeAxis(PC.GetControlRotation().Pitch-T.Turn.Pitch)< -4,TEXT("inverted stick"));
            Axis(EKeys::Gamepad_RightY,0);PC.LocalGame()->Options.bInvert=false;
            PC.SetControlRotation(FRotator(0,0,0)); Axis(EKeys::MouseX,115);Next(.35);break;
        case 21:
            T.Expect(FMath::Abs(PC.GetControlRotation().Yaw)>1,TEXT("mouse turns camera"));
            Next(.42);break;
        case 22:
            T.Expect(PC.Focused() && Camera->GetFOVAngle()<82,TEXT("left trigger focus"));
            Axis(EKeys::Gamepad_LeftTriggerAxis,0);Tap(EKeys::Gamepad_FaceButton_Top);Next(.3);break;
        case 23:
            T.Expect(PC.Page==Page::Pockets,TEXT("Y opens inventory"));
            Tap(EKeys::Gamepad_FaceButton_Right);Next(.31);break;
        case 24:
            T.Expect(PC.Page==Page::Game,TEXT("B closes inventory"));
            if (PC.Page!=Page::Game) PC.Navigate(Page::Game);
            B->Place(FVector(-2265,-285,0),0,true);
            PC.SetControlRotation(FRotator(-24,0,0));Next(.56);break;
        case 25:
            T.Expect(PC.Targeted.Get()==Party.Station(EDTStation::GuestPass),TEXT("camera targets check-in book"));
            Next(1.2);break;
        case 26:
            T.Expect(Person.Info.InHand()==EDTItem::Invitation && !Person.Hold.Active(),TEXT("right trigger hold interacts"));
            Axis(EKeys::Gamepad_RightTriggerAxis,0);Tap(EKeys::Gamepad_DPad_Left);Next(.32);break;
        case 27:
            T.Expect(B->Gesture==EDTGesture::Dance,TEXT("D-pad dance"));
            Tap(EKeys::Gamepad_FaceButton_Right);Next(.32);break;
        case 28:
            T.Expect(B->Gesture!=EDTGesture::Dance && Person.Info.InHand()==EDTItem::Invitation,TEXT("cancel preserves object"));
            Tap(EKeys::Gamepad_Special_Left);Next(.26);break;
        case 29:
            T.Expect(PC.LocalGame()->Options.bClean,TEXT("clean recording mode"));
            Tap(EKeys::H);Next(.34);break;
        case 30:
            T.Expect(!PC.LocalGame()->Options.bClean,TEXT("show HUD"));
            T.Clock=PC.Now();Tap(EKeys::Gamepad_Special_Right);Next(.46);break;
        case 31:
            T.Expect(PC.Page==Page::Pause && PC.bSoloPause && PC.Now()-T.Clock<.19f,TEXT("solo pause freezes round"));
            Tap(EKeys::Escape);Next(.32);break;
        case 32:
            T.Expect(PC.Page==Page::Game && !PC.bSoloPause && PC.Now()-T.Clock>.19f,TEXT("Esc resumes the round"));
            B->Place(FVector(-2305,-152,0),0,true);
            Tap(EKeys::X);Next(.52);break;
        case 33:
            T.Expect(Person.Info.InHand()==EDTItem::None && Party.Drops.Num()>0,TEXT("X drops an item"));
            Tap(EKeys::Gamepad_FaceButton_Left);Next(.21);break;
        case 34:
            T.Expect(B->Gesture==EDTGesture::Wave,TEXT("gamepad secondary gesture"));
            B->Place(FVector(-2262,-285,0),0,true);PC.SetControlRotation(FRotator(-24,0,0));Next(.38);break;
        case 35:Send(EKeys::E,true);Next(.3);break;
        case 36:
            T.Expect(Person.Hold.Active(),TEXT("keyboard starts hold"));
            Send(EKeys::E,false);Next(.57);break;
        case 37:
            T.Expect(!Person.Hold.Active() && Person.Info.Cover.Name.IsEmpty(),TEXT("key-up cancels hold"));
            T.Prior=B->Feet();Send(EKeys::W,true);Next(1.0);break;
        case 38:
            Send(EKeys::W,false);
            T.Expect(B->Feet().X>T.Prior.X+5 && B->Feet().X < -2160,TEXT("solid desk stops walking"));
            Finish();break;
        default:Finish();break;
    }
}
#endif
