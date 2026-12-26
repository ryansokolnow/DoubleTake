#include "DoubleTakePlayerController.h"
#include "Network/DTGameInstance.h"
#include "Audio/DTAudio.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"

FString ADoubleTakePlayerController::KeyText(const TCHAR* Keyboard, const TCHAR* Pad) const
{
    return bUsingPad ? FString(Pad) : FString(Keyboard);
}

void ADoubleTakePlayerController::ReadAddress(FKey Key)
{
    static const FKey Digits[] = {EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    static const FKey Pad[] = {EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
    if (Key == EKeys::BackSpace) { if (Address.Len()) Address.LeftChopInline(1); return; }
    if (Address.Len()>=21) return;
    for (int32 I=0; I<10; ++I)
    {
        if (Key == Digits[I] || Key == Pad[I]) { Address += FString::FromInt(I); Selection=0; return; }
    }
    if (Key == EKeys::Period || Key == EKeys::Decimal) Address += TEXT(".");
    if (Key == EKeys::Semicolon) Address += TEXT(":");
}

void ADoubleTakePlayerController::Navigate(EDTPage Next)
{
    auto* GI = LocalGame();
    if (!IsLocalController() || !GI) return;
    if (Page == EDTPage::Game && Next != EDTPage::Game && Playing()) Submit(EDTAction::Cancel);
    if (Next != EDTPage::Pause && Next != EDTPage::Controls && Next != EDTPage::Settings && bSoloPause)
    {
        UGameplayStatics::SetGamePaused(this,false);
        bSoloPause=false;
    }
    if (Next==EDTPage::Pause && Playing() && GetNetMode()==NM_Standalone && !bSoloPause)
        bSoloPause = UGameplayStatics::SetGamePaused(this,true);
    if (Next==EDTPage::Main) bLocalLobby=false;
    if (Next==EDTPage::Join) Digit=0;
    if (Next==EDTPage::Lobby) bLocalLobby=true;
    if (Next==EDTPage::GuestBook)
    {
        LastWorldPage = Page;
        BookPage=0;
        if (Pocket.CardTarget>0)
        {
            const int32 At = Pocket.Manifest.IndexOfByPredicate([this](const auto& Row){return Row.Name==Pocket.Card.Name;});
            if (At>=0) BookPage=At/8;
        }
    }
    ResetKeys();
    Page=Next;
    Selection=Page==EDTPage::Pockets && Pocket.Selected>=0 ? Pocket.Selected : 0;
    Hover=-1;
    ClickAreas.Reset();
    bShowMouseCursor = Page != EDTPage::Game;
    if (bShowMouseCursor)
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        SetInputMode(Mode);
    }
    else
    {
        FInputModeGameOnly Mode;
        Mode.SetConsumeCaptureMouseDown(false);
        SetInputMode(Mode);
    }
}

void ADoubleTakePlayerController::ToggleClean()
{
    if (!LocalGame()) return;
    auto& Options=LocalGame()->Options;
    Options.bClean=!Options.bClean;
    LastClean=Now();
    Options.Save();
}

void ADoubleTakePlayerController::SaveSettings()
{
    auto* GI = LocalGame();
    if (!GI) return;
    GI->Options.Save();
    GI->Options.ApplyGraphics();
    if (HostPlayer() && Match() && Match()->Score.Phase == EDTPhase::Lobby)
        ServerLobby(EDTLobby::Population,GI->Options.Population);
}

TArray<FDTButton> ADoubleTakePlayerController::Buttons() const
{
    TArray<FDTButton> Out;
    const auto* GI = LocalGame();
    const auto* GS = Match();
    if (!GI) return Out;
    const auto& O=GI->Options;
    auto Add = [&Out](const FString& Label, const FString& Detail=FString(), bool bEnabled=true)
    { Out.Add({Label, Detail, Out.Num(), bEnabled}); };
    auto Percent = [](float Value){ return FString::Printf(TEXT("%d%%"),FMath::RoundToInt(Value*100)); };
    auto On = [](bool bSet){return bSet ? TEXT("On") : TEXT("Off");};
    switch(Page)
    {
        case EDTPage::Main:
            Add(TEXT("Play"),TEXT("Solo with bots"));
            Add(TEXT("Host"),TEXT("Private LAN"));
            Add(TEXT("Join"),TEXT("LAN or address"));
            Add(TEXT("Settings"));
            Add(TEXT("Quit"));
            break;
        case EDTPage::Lobby:
        {
            const bool bSet=GS && Pocket.Slot>=0 && !!(GS->Score.Ready & (1<<Pocket.Slot));
            Add(bSet ? TEXT("Cancel ready") : TEXT("Ready up"), bSet ? TEXT("Waiting") : TEXT("Start when ready"));
            Add(TEXT("Switch team"),Pocket.Guard()?TEXT("Join imposters"):TEXT("Join security"));
            Add(TEXT("Controls"));
            Add(TEXT("Settings"));
            Add(GetNetMode()==NM_Standalone ? TEXT("Main menu") : HostPlayer() ? TEXT("Close host") : TEXT("Leave session"));
            break;
        }
        case EDTPage::Settings:
            Add(TEXT("Graphics"),O.QualityName());
            Add(TEXT("Camera motion"),Percent(O.Motion));
            Add(TEXT("Mouse sensitivity"),Percent(O.Mouse));
            Add(TEXT("Stick sensitivity"),Percent(O.Stick));
            Add(TEXT("Stick dead zone"),Percent(O.Dead));
            Add(TEXT("Invert vertical look"),On(O.bInvert));
            Add(TEXT("Hide HUD in play"),On(O.bClean));
            Add(TEXT("Nearby speech"),On(O.bCaptions));
            Add(TEXT("Volume"),Percent(O.Volume));
            Add(TEXT("Party size"),FString::Printf(TEXT("%d  +  4 roles"),O.Population),HostPlayer()&&!Playing());
            Add(TEXT("Save & return"));
            break;
        case EDTPage::Join:
            Add(TEXT("Connect"),Address.IsEmpty()?TEXT("Type an address"):Address);
            if (GI->Discovery) for (const auto& Server : GI->Discovery->Visible())
                Add(Server.Address, FString::Printf(TEXT("%d of 4"),Server.Occupied),Server.Occupied<4);
            Add(TEXT("Back"));
            break;
        case EDTPage::Pause:
            Add(TEXT("Resume"));
            Add(TEXT("Controls"));
            Add(TEXT("Settings"));
            Add(GetNetMode()==NM_Standalone ? TEXT("Main menu") : HostPlayer() ? TEXT("Close host") : TEXT("Leave session"));
            break;
        case EDTPage::Result:
            Add(TEXT("Rematch"),TEXT("Return to lobby"));
            Add(GetNetMode()==NM_Standalone ? TEXT("Main menu") : HostPlayer() ? TEXT("Close host") : TEXT("Leave session"));
            break;
        case EDTPage::Controls: Add(TEXT("Back")); break;
        case EDTPage::Pockets:
            for (int32 I=0; I<Pocket.Inventory.Num(); ++I)
                Add(DT::Item(Pocket.Inventory[I].Kind),I==Pocket.Selected?TEXT("In hand"):FString());
            Add(TEXT("Empty hands"),TEXT("Put away"));
            if (Pocket.Manifest.Num()) Add(TEXT("Guest manifest"),TEXT("Read"));
            Add(TEXT("Close"));
            break;
        case EDTPage::GuestBook:
            Add(TEXT("Previous page")); Add(TEXT("Next page")); Add(TEXT("Close")); break;
        default: break;
    }
    return Out;
}

int32 ADoubleTakePlayerController::MenuCount() const { return Buttons().Num(); }

void ADoubleTakePlayerController::Cursor(int32 Index)
{
    const int32 N=MenuCount();
    int32 Updated=N>0 ? ((Index%N)+N)%N : 0;
    if (Selection != Updated) DT::PlayUi(GetWorld(),EDTNoise::Tick,.34f);
    Selection=Updated;
}

void ADoubleTakePlayerController::Adjust(int32 Direction)
{
    auto* GI=LocalGame();
    if (!GI) return;
    if (Page==EDTPage::GuestBook)
    {
        const int32 Pages=FMath::Max(1,(Pocket.Manifest.Num()+7)/8);
        BookPage=(BookPage+Direction+Pages)%Pages;
        DT::PlayUi(GetWorld(),EDTNoise::Card,.5f);
        return;
    }
    if (Page==EDTPage::Lobby && Selection==1) { ServerLobby(EDTLobby::ChangeTeam); return; }
    if (Page==EDTPage::Join)
    {
        // An on-screen digit wheel keeps direct connect usable without a physical keyboard.
        Digit=(Digit+Direction+12)%12;
        Selection=0;
        DT::PlayUi(GetWorld(),EDTNoise::Tick,.32f);
        return;
    }
    if (Page!=EDTPage::Settings) return;
    auto& O=GI->Options;
    switch (Selection)
    {
        case 0: O.Quality = (O.Quality+4+Direction)%4; break;
        case 1: O.Motion = FMath::Clamp(O.Motion+Direction*.1f,0.f,1.f); break;
        case 2: O.Mouse = FMath::Clamp(O.Mouse+Direction*.1f,.2f,3.f); break;
        case 3: O.Stick = FMath::Clamp(O.Stick+Direction*.1f,.3f,3.f); break;
        case 4: O.Dead = FMath::Clamp(O.Dead+Direction*.02f,.04f,.36f); break;
        case 5: O.bInvert = !O.bInvert; break;
        case 6: O.bClean = !O.bClean; break;
        case 7: O.bCaptions = !O.bCaptions; break;
        case 8: O.Volume = FMath::Clamp(O.Volume+Direction*.1f,0.f,1.f); break;
        case 9: if(HostPlayer() && !Playing()) O.Population=FMath::Clamp(O.Population+2*Direction,14,36); break;
        default: break;
    }
    DT::PlayUi(GetWorld(),EDTNoise::Tick,.52f);
}

void ADoubleTakePlayerController::Choose(int32 Index)
{
    auto* GI=LocalGame();
    if (!GI || GI->bTravelling) return;
    const auto Rows=Buttons();
    if (!Rows.IsValidIndex(Index) || !Rows[Index].bEnabled) return;
    DT::PlayUi(GetWorld(),EDTNoise::Select,.48f);
    Selection=Index;
    const auto OpenSettings=[this](){ReturnPage=Page; Navigate(EDTPage::Settings);};
    const auto Help=[this](){ReturnPage=Page; Navigate(EDTPage::Controls);};
    switch (Page)
    {
        case EDTPage::Main:
            switch (Index)
            {
                case 0: Navigate(EDTPage::Lobby); break;
                case 1: GI->Host(); break;
                case 2: GI->LastError.Reset(); Navigate(EDTPage::Join); break;
                case 3: OpenSettings(); break;
                case 4: UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false); break;
            }
            break;
        case EDTPage::Join:
            if (Index==0) GI->Join(Address);
            else if (Index==Rows.Num()-1) Back();
            else GI->Join(Rows[Index].Label);
            break;
        case EDTPage::Lobby:
            if (Index==0) ServerLobby(EDTLobby::Ready);
            if (Index==1) ServerLobby(EDTLobby::ChangeTeam);
            if (Index==2) Help();
            if (Index==3) OpenSettings();
            if (Index==4) Back();
            break;
        case EDTPage::Settings:
            if (Index==Rows.Num()-1) Back();
            else Adjust(1);
            break;
        case EDTPage::Controls: Back(); break;
        case EDTPage::Pause:
            if (Index==0) Back();
            if (Index==1) Help();
            if (Index==2) OpenSettings();
            if (Index==3)
            {
                if (bSoloPause) UGameplayStatics::SetGamePaused(this,false);
                bSoloPause=false;
                GI->Leave();
            }
            break;
        case EDTPage::Result:
            if (Index==0) ServerLobby(EDTLobby::Rematch);
            else GI->Leave();
            break;
        case EDTPage::Pockets:
            if (Index==Rows.Num()-1) Back();
            else if (Index>Pocket.Inventory.Num()) Navigate(EDTPage::GuestBook);
            else
            {
                Submit(Index==Pocket.Inventory.Num()?EDTAction::PutAway:EDTAction::Select,Index);
                Navigate(EDTPage::Game);
            }
            break;
        case EDTPage::GuestBook:
            if (Index==2) Back(); else Adjust(Index==0?-1:1);
            break;
        default: break;
    }
}

void ADoubleTakePlayerController::Back()
{
    switch(Page)
    {
        case EDTPage::Lobby:
            if (GetNetMode()==NM_Standalone)
            {
                if (Pocket.Slot>=0 && Match() && (Match()->Score.Ready & (1<<Pocket.Slot))) ServerLobby(EDTLobby::Ready);
                Navigate(EDTPage::Main);
            }
            else if (LocalGame()) LocalGame()->Leave();
            break;
        case EDTPage::Join: Navigate(EDTPage::Main); break;
        case EDTPage::Settings: SaveSettings(); Navigate(ReturnPage); break;
        case EDTPage::Controls: Navigate(ReturnPage); break;
        case EDTPage::Pockets: case EDTPage::Pause: Navigate(EDTPage::Game); break;
        case EDTPage::GuestBook: Navigate(LastWorldPage==EDTPage::Pockets ? LastWorldPage : EDTPage::Game); break;
        case EDTPage::Result: ServerLobby(EDTLobby::Rematch); break;
        default: break;
    }
}
