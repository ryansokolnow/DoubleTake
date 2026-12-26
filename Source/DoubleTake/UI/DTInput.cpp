#include "DoubleTakePlayerController.h"
#include "DoubleTake.h"
#include "DoubleTakeCharacter.h"
#include "Props/DTStation.h"
#include "Network/DTGameInstance.h"
#include "Audio/DTAudio.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputTriggers.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

namespace DTInput
{
    FVector2D Stick(float X, float Y, float Threshold, bool bCurve)
    {
        FVector2D StickValue(X,Y);
        const float Mag = StickValue.Size();
        if (Mag <= Threshold) return FVector2D::ZeroVector;
        float Radius = FMath::Clamp((Mag-Threshold)/(1.f-Threshold),0.f,1.f);
        if (bCurve) Radius = FMath::Lerp(Radius*Radius,Radius,.36f);
        return StickValue*(Radius/Mag);
    }
}

void ADoubleTakePlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (IsLocalController()) KeyMap();
}

void ADoubleTakePlayerController::KeyMap()
{
    UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(InputComponent);
    auto* Local = GetLocalPlayer();
    auto* Sub = Local ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Local) : nullptr;
    if (!Enhanced || !Sub || Actions) return;
    Actions = NewObject<UInputMappingContext>(this);
    auto Bind = [&](EDTKey Command, std::initializer_list<FKey> Keys, bool bAxis=false)
    {
        UInputAction* Act = NewObject<UInputAction>(this);
        Bindings.Add(Act);
        Act->ValueType = bAxis ? EInputActionValueType::Axis1D : EInputActionValueType::Boolean;
        Act->bTriggerWhenPaused = true;
        for (const auto& Key : Keys)
        {
            auto& Entry = Actions->MapKey(Act,Key);
            if (Key == EKeys::Gamepad_RightTriggerAxis || Key == EKeys::Gamepad_LeftTriggerAxis)
            {
                auto* Trigger = NewObject<UInputTriggerDown>(Actions);
                Trigger->ActuationThreshold = .32f;
                Entry.Triggers.Add(Trigger);
            }
        }
        if (bAxis)
        {
            Enhanced->BindAction(Act,ETriggerEvent::Triggered,this,&ADoubleTakePlayerController::Analog,Command);
            Enhanced->BindAction(Act,ETriggerEvent::Completed,this,&ADoubleTakePlayerController::Analog,Command);
        }
        else
        {
            Enhanced->BindAction(Act,ETriggerEvent::Started,this,&ADoubleTakePlayerController::Fire,Command,true);
            Enhanced->BindAction(Act,ETriggerEvent::Completed,this,&ADoubleTakePlayerController::Fire,Command,false);
            Enhanced->BindAction(Act,ETriggerEvent::Canceled,this,&ADoubleTakePlayerController::Fire,Command,false);
        }
    };
    using K = EDTKey;
    Bind(K::Forward,{EKeys::W});
    Bind(K::Back,{EKeys::S});
    Bind(K::Left,{EKeys::A});
    Bind(K::Right,{EKeys::D});
    Bind(K::LookX,{EKeys::MouseX},true);
    Bind(K::LookY,{EKeys::MouseY},true);
    Bind(K::WalkX,{EKeys::Gamepad_LeftX},true);
    Bind(K::WalkY,{EKeys::Gamepad_LeftY},true);
    Bind(K::StickX,{EKeys::Gamepad_RightX},true);
    Bind(K::StickY,{EKeys::Gamepad_RightY},true);
    Bind(K::Primary,{EKeys::E,EKeys::LeftMouseButton,EKeys::Gamepad_RightTriggerAxis,EKeys::Gamepad_RightTrigger});
    Bind(K::Focus,{EKeys::RightMouseButton,EKeys::Gamepad_LeftTriggerAxis,EKeys::Gamepad_LeftTrigger});
    Bind(K::Confirm,{EKeys::Enter});
    Bind(K::Jump,{EKeys::SpaceBar,EKeys::Gamepad_FaceButton_Bottom});
    Bind(K::Cancel,{EKeys::BackSpace,EKeys::Gamepad_FaceButton_Right});
    Bind(K::Drop,{EKeys::X});
    Bind(K::Secondary,{EKeys::F,EKeys::Gamepad_FaceButton_Left});
    Bind(K::Inventory,{EKeys::Tab,EKeys::I,EKeys::Gamepad_FaceButton_Top});
    Bind(K::Slow,{EKeys::LeftAlt,EKeys::CapsLock});
    Bind(K::Sprint,{EKeys::LeftShift,EKeys::Gamepad_LeftThumbstick});
    Bind(K::Crouch,{EKeys::C,EKeys::LeftControl,EKeys::Gamepad_RightThumbstick});
    Bind(K::LeanLeft,{EKeys::Q,EKeys::Gamepad_LeftShoulder});
    Bind(K::LeanRight,{EKeys::R,EKeys::Gamepad_RightShoulder});
    Bind(K::Up,{EKeys::Up,EKeys::Gamepad_DPad_Up});
    Bind(K::Down,{EKeys::Down,EKeys::Gamepad_DPad_Down});
    Bind(K::Prev,{EKeys::Left,EKeys::Gamepad_DPad_Left});
    Bind(K::Next,{EKeys::Right,EKeys::Gamepad_DPad_Right});
    Bind(K::Start,{EKeys::Escape,EKeys::P,EKeys::Gamepad_Special_Right});
    Bind(K::Hide,{EKeys::H,EKeys::Gamepad_Special_Left});
    Bind(K::Radio,{EKeys::V});
    Bind(K::Dance,{EKeys::Z});
    Bind(K::Give,{EKeys::G});
    Bind(K::Use,{EKeys::T});
    Bind(K::Accuse,{EKeys::B});
    Bind(K::Place,{EKeys::Y});
    Bind(K::Guide,{EKeys::F1});
    Bind(K::Rolodex,{EKeys::M});
    Sub->AddMappingContext(Actions, 100);
    UE_LOG(LogDoubleTake,Display,TEXT("DT INPUT actions=%d mappings=%d"),Bindings.Num(),Actions->GetMappings().Num());
}

bool ADoubleTakePlayerController::InputKey(const FInputKeyEventArgs& Params)
{
    if (Params.Event == IE_Pressed || (Params.Event == IE_Axis && FMath::Abs(Params.AmountDepressed)>.26f))
        bUsingPad = Params.Key.IsGamepadKey();
    if (Page == EDTPage::Join && Params.Event == IE_Pressed && !bUsingPad)
    {
        FString Old = Address;
        ReadAddress(Params.Key);
        if (Old != Address || Params.Key == EKeys::BackSpace) return true;
    }
    if (Page != EDTPage::Game && Params.Key == EKeys::LeftMouseButton && Params.Event == IE_Pressed)
    {
        float X=0,Y=0;
        if (GetMousePosition(X,Y))
        {
            int32 Hit = ClickAreas.IndexOfByPredicate([X,Y](const FBox2D& R){return R.IsInside(FVector2D(X,Y));});
            if (Hit >= 0) { Cursor(Hit); Choose(Hit); }
        }
        return true;
    }
    return Super::InputKey(Params);
}

void ADoubleTakePlayerController::Fire(const FInputActionValue& Value, EDTKey Key, bool bPressed)
{
    Press(Key,bPressed);
}

void ADoubleTakePlayerController::Analog(const FInputActionValue& Value, EDTKey Key)
{
    float V = Value.Get<float>();
    const float Previous = Axes[int32(Key)];
    Axes[int32(Key)] = V;
    if (Page != EDTPage::Game)
    {
        if (FMath::Abs(V) > .62 && FMath::Abs(Previous)<.62)
        {
            if (Key == EDTKey::WalkY) Press(V>0 ? EDTKey::Up : EDTKey::Down,true);
            if (Key == EDTKey::WalkX) Press(V>0 ? EDTKey::Next : EDTKey::Prev,true);
        }
        return;
    }
    if (!Playing() || !LocalGame()) return;
    const auto& Pref = LocalGame()->Options;
    const float Scale = Pref.Mouse * (bFocus ? .084f : .13f);
    if (Key == EDTKey::LookX) AddYawInput(V*Scale);
    if (Key == EDTKey::LookY) AddPitchInput(V*Scale*(Pref.bInvert ? -1 : 1));
}

void ADoubleTakePlayerController::Move(float Dt)
{
    auto* B = Body();
    if (!B || !LocalGame() || !Playing()) return;
    const auto& Pref = LocalGame()->Options;
    auto Axis = [&](EDTKey K){ return Axes[int32(K)]; };
    const auto Look = DTInput::Stick(Axis(EDTKey::StickX),Axis(EDTKey::StickY),Pref.Dead,true);
    const float Scale = FMath::Min(.075f,Dt) * Pref.Stick * (bFocus ? 91.f : 154.f);
    if (!Look.IsNearlyZero())
    {
        AddYawInput(Scale * Look.X);
        AddPitchInput(Scale * .78 * Look.Y * (Pref.bInvert ? -1.f : 1.f));
    }
    if (!B->CanMove()) return;
    const FVector2D Stick = DTInput::Stick(Axis(EDTKey::WalkX),Axis(EDTKey::WalkY),Pref.Dead,false);
    const double Y = Axis(EDTKey::Forward)-Axis(EDTKey::Back)+Stick.Y;
    const double X = Axis(EDTKey::Right)-Axis(EDTKey::Left)+Stick.X;
    const FVector Dir = FRotator(0,GetControlRotation().Yaw,0).RotateVector(FVector(Y,X,0).GetClampedToMaxSize(1.0));
    B->AddMovementInput(Dir,1.f);
    if (bPadSprint && X*X+Y*Y < .02 && Axis(EDTKey::Sprint)<=0) { bPadSprint=false; Posture(); }
}

void ADoubleTakePlayerController::ResetKeys()
{
    FMemory::Memzero(Axes,sizeof(Axes));
    bFocus = bPadSprint = bHeldAlt = bHeldPrimary = false;
    if (auto* B = Body()) B->StopJumping();
    Posture();
}

void ADoubleTakePlayerController::Posture()
{
    const uint8 Pace = (Axes[int32(EDTKey::Slow)] || bFocus) ? 1 : (bPadSprint || Axes[int32(EDTKey::Sprint)]) ? 2 : 0;
    const int8 Tilt = int8(Axes[int32(EDTKey::LeanRight)]-Axes[int32(EDTKey::LeanLeft)]);
    if (auto* B = Body(); B && Playing())
    {
        B->SetPace(Pace);
        B->Lean = Tilt;
        B->bExamining = bFocus;
        if (LastPace != Pace || LastLean != Tilt || bFocus != bLastFocus)
        {
            LastPace = Pace;
            LastLean = Tilt;
            bLastFocus = bFocus;
            ServerPosture(Pace,Tilt,bFocus);
        }
    }
    else { LastPace = 0; LastLean = 0; bLastFocus = false; }
}

void ADoubleTakePlayerController::Press(EDTKey Key, bool bDown)
{
    using K=EDTKey;
    if (!bDown)
    {
        Axes[int32(Key)] = 0;
        if (Key == K::Jump && Body()) Body()->StopJumping();
        if (Key == K::Focus) bFocus = false;
        if (Key==K::Focus || Key==K::Slow || Key==K::Sprint || Key==K::LeanLeft || Key==K::LeanRight) Posture();
        if ((Key==K::Primary && bHeldPrimary) || ((Key==K::Secondary || Key==K::Accuse) && bHeldAlt))
        {
            bHeldPrimary = bHeldAlt = false;
            Submit(EDTAction::EndHold);
        }
        return;
    }
    if (Key == K::Hide) { ToggleClean(); return; }
    if (Key == K::Start)
    {
        if (Page == EDTPage::Game && Playing()) Navigate(EDTPage::Pause);
        else if (Page == EDTPage::Game && Match() && Match()->Score.Phase==EDTPhase::Countdown) ServerLobby(EDTLobby::Ready);
        else Back();
        return;
    }
    if (Key == K::Guide)
    {
        if (Page == EDTPage::Controls) Back();
        else { ReturnPage=Page; Navigate(EDTPage::Controls); }
        return;
    }
    if (Page != EDTPage::Game)
    {
        if (Key==K::Cancel || Key==K::Drop || (Key==K::Inventory && Page==EDTPage::Pockets)
            || ((Key==K::Rolodex || Key==K::Inventory) && Page==EDTPage::GuestBook)) { Back(); return; }
        if (Page==EDTPage::GuestBook)
        {
            if (Key==K::Right || Key==K::Next || Key==K::Down || Key==K::Back) Adjust(1);
            else if (Key==K::Left || Key==K::Prev || Key==K::Up || Key==K::Forward) Adjust(-1);
            else if (Key==K::Confirm || Key==K::Jump || Key==K::Primary) Back();
            return;
        }
        if (Key==K::Forward || Key==K::Up) Cursor(Selection-1);
        else if (Key==K::Back || Key==K::Down) Cursor(Selection+1);
        else if (Key==K::Left || Key==K::Prev || Key==K::LeanLeft) Adjust(-1);
        else if (Key==K::Right || Key==K::Next || Key==K::LeanRight) Adjust(1);
        else if (Key==K::Confirm || Key==K::Primary || Key==K::Jump) Choose(Selection);
        else if (Key==K::Secondary && Page==EDTPage::Pockets && Pocket.Inventory.IsValidIndex(Selection))
        {
            Submit(EDTAction::Drop, Selection+1);
            Navigate(EDTPage::Game);
        }
        else if (Key==K::Secondary && Page==EDTPage::Join && !Address.IsEmpty()) Address.LeftChopInline(1);
        else if (Key==K::Inventory && Page==EDTPage::Join && Address.Len()<21)
        {
            Address.AppendChar(TEXT("0123456789.:")[Digit]); Selection=0;
        }
        return;
    }
    if (!Playing() || !Body()) return;
    if (Pocket.Game >= 0)
    {
        if (Key==K::Primary || Key==K::Up || Key==K::Jump) Submit(EDTAction::Guess,1);
        else if (Key==K::Secondary || Key==K::Down) Submit(EDTAction::Guess,0);
        else if (Key==K::Cancel || Key==K::Drop || Key==K::Inventory) Submit(EDTAction::Cancel);
        return;
    }
    if (Pocket.Challenge && Pocket.ReplyBy > Now() && (Key==K::Primary || Key==K::Secondary || Key==K::Cancel || Key==K::Drop))
    {
        Submit(EDTAction::Respond, Key==K::Primary ? 1 : Key==K::Secondary ? 2 : 0);
        return;
    }
    auto* B=Body();
    Axes[int32(Key)] = 1.f;
    switch (Key)
    {
        case K::Focus: bFocus=true; Posture(); break;
        case K::LeanLeft: case K::LeanRight: case K::Slow: Posture(); break;
        case K::Sprint: if (bUsingPad) bPadSprint=!bPadSprint; Posture(); break;
        case K::Crouch:
            if (B->CanMove()) { if (B->IsCrouched() || B->GetCharacterMovement()->bWantsToCrouch) B->UnCrouch(); else B->Crouch(); }
            break;
        case K::Jump:
            if (Pocket.bSeated) Submit(EDTAction::Stand);
            else if (B->CanMove()) { if(B->IsCrouched()) B->UnCrouch(); else B->Jump(); }
            break;
        case K::Inventory: Navigate(EDTPage::Pockets); break;
        case K::Primary:
            bHeldPrimary=true;
            Submit(Pocket.bSeated ? EDTAction::Stand : (bFocus && Pocket.InHand()==EDTItem::Camera) ? EDTAction::UseHeld : EDTAction::Primary);
            break;
        case K::Secondary:
            bHeldAlt=true;
            Submit(bFocus && Pocket.Guard() && Cast<ADoubleTakeCharacter>(Targeted.Get()) ? EDTAction::Detain : EDTAction::Secondary);
            break;
        case K::Accuse: bHeldAlt=true; Submit(EDTAction::Detain); break;
        case K::Drop: case K::Cancel:
            Submit((Pocket.HoldTo>Now() || Pocket.bSeated || B->Gesture==EDTGesture::Dance || Pocket.Challenge || Pocket.InHand()==EDTItem::None) ? EDTAction::Cancel : EDTAction::Drop);
            break;
        case K::Up: case K::Rolodex:
            if (bFocus && Key == K::Up) Submit(EDTAction::Offer);
            else if (Pocket.Guard() || Pocket.Manifest.Num()) Navigate(EDTPage::GuestBook);
            else Submit(EDTAction::Show);
            break;
        case K::Down: case K::Radio: Submit(EDTAction::Radio); break;
        case K::Prev: case K::Dance: Submit(EDTAction::Dance); break;
        case K::Next: case K::Use: Submit(EDTAction::UseHeld); break;
        case K::Give: Submit(EDTAction::Offer); break;
        case K::Place: Submit(EDTAction::Place); break;
        default: break;
    }
}
