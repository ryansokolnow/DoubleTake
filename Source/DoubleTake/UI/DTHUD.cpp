#include "UI/DTHUD.h"
#include "DoubleTakePlayerController.h"
#include "DoubleTakeCharacter.h"
#include "Network/DTGameInstance.h"
#include "Play/DTMatch.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Styling/CoreStyle.h"
#include "Engine/World.h"
#include "Cast/PartyFigure.h"

namespace
{
    FLinearColor Hex(const TCHAR* Code,float Alpha=1)
    {
        FLinearColor C=FLinearColor::FromSRGBColor(FColor::FromHex(Code));
        C.A=Alpha;
        return C;
    }
    const FLinearColor Paper=Hex(TEXT("FFF2D8"));
    const FLinearColor Muted=Hex(TEXT("B8CBC6"));
    const FLinearColor Ink=Hex(TEXT("09212B"));
    const FLinearColor Sea=Hex(TEXT("17424A"));
    const FLinearColor Glow=Hex(TEXT("FF9068"));
    const FLinearColor Brass=Hex(TEXT("EBC38A"));
    const FLinearColor Bright=Hex(TEXT("FFFCF4"));
    const FLinearColor Shadow=Hex(TEXT("04151C"),.87f);

    struct FLabel final : FCanvasTextItem
    {
        using FCanvasTextItem::FCanvasTextItem;
        FVector2D Measure() const {return GetTextSize(1.f);}
    };
    // Logical units use a 1280 x 720 safe area. Outer edges expand with aspect ratio.
    struct FPrint
    {
        ADTHUD& Hud;
        UCanvas* Page;
        ADoubleTakePlayerController& PC;
        const FDTPrivate& I;
        const FDTScore& S;
        float Scale,W,H,X,Y,Now;
        FPrint(ADTHUD& In,UCanvas* InPage,ADoubleTakePlayerController& Owner)
            : Hud(In),Page(InPage),PC(Owner),I(Owner.Pocket),S(Owner.Match()->Score)
        {
            Scale=FMath::Max(.1f,FMath::Min(Page->ClipX/1280.f,Page->ClipY/720.f));
            W=Page->ClipX/Scale;H=Page->ClipY/Scale;
            X=(W-1280)*.5f;Y=(H-720)*.5f;Now=PC.Now();
        }
        void Box(float Left,float Top,float Width,float Height,FLinearColor C) const
        {
            Hud.DrawRect(C,Left*Scale,Top*Scale,Width*Scale,Height*Scale);
        }
        void Line(float L,float T,float R,float B,FLinearColor C,float Size=1) const
        {
            Hud.DrawLine(L*Scale,T*Scale,R*Scale,B*Scale,C,FMath::Max(1.f,Size*Scale));
        }
        // Position is the vertical centre. Anchor 0, .5 and 1 are left, centred and right.
        float Text(const FString& V,float L,float Mid,float Size,FLinearColor C,float Max=0,float Anchor=0,
                   const TCHAR* Face=TEXT("Regular"),bool bShadow=false) const
        {
            if (V.IsEmpty()) return 0;
            FSlateFontInfo Font=FCoreStyle::GetDefaultFontStyle(FName(Face),FMath::Max(7.f,FMath::RoundToFloat(Size*.755f*Scale)));
            FLabel Run(FVector2D::ZeroVector,FText::FromString(V),Font,C);
            // In UE 5.9 the canvas still queries a UFont's cache type even
            // when Slate provides the actual typeface and size.
            if (!Run.Font && GEngine) Run.Font=GEngine->GetMediumFont();
            if (!Run.Font) return 0;
            const FVector2D D=Run.Measure();
            const double Rate=Max>0 && D.X>Max*Scale?Max*Scale/D.X:1.;
            Run.Scale=FVector2D(Rate);
            Run.Position=FVector2D(FMath::RoundToDouble(L*Scale-D.X*Rate*Anchor),FMath::RoundToDouble(Mid*Scale-D.Y*Rate*.5));
            if (bShadow) Run.EnableShadow(Hex(TEXT("020C12"),.87f),FVector2D(1,1));
            Page->DrawItem(Run);
            return D.X*Rate/Scale;
        }
        void Bold(const FString& V,float L,float Mid,float Size,FLinearColor C,float Max=0,float Anchor=0) const
        {
            Text(V,L,Mid,Size,C,Max,Anchor,TEXT("Bold"));
        }
        FString Key(const TCHAR* A,const TCHAR* B) const { return PC.KeyText(A,B); }
        void Mark(float L,float T,float Sz,FLinearColor C) const
        {
            for (int N=0;N<2;++N)
            {
                float A=L+N*Sz*.53f;
                Line(A,T,A+Sz*.54f,T+Sz*.45f,C,Sz*.19f);
                Line(A,T+Sz*.9f,A+Sz*.54f,T+Sz*.45f,C,Sz*.19f);
            }
        }
        void Shade(float Strength=1.f) const
        {
            Box(0,0,W,H,Hex(TEXT("06161E"),Strength*.18f));
            const float Length=FMath::Max(W*.59f,X+558);
            const auto Tint=Hex(TEXT("04161F"));
            for (int J=0;J<256;++J)
            {
                const float Edge=J/256.f;
                const float Start=FMath::RoundToFloat(Length*Scale*Edge);
                const float End=FMath::RoundToFloat(Length*Scale*(J+1)/256.f);
                const float A=Strength*(1.f-FMath::SmoothStep(.31f,1.f,Edge));
                Hud.DrawRect(Tint.CopyWithNewOpacity(A*.93f),Start,0,End-Start,Page->ClipY);
            }
        }
        void Hit(float L,float T,float Width,float Height) const
        {
            PC.ClickAreas.Emplace(FVector2D(L,T)*Scale,FVector2D(L+Width,T+Height)*Scale);
        }
        void Buttons(float L,float T,float Width,float Step,bool bMain=false) const
        {
            auto Rows=PC.Buttons();
            for (int Index=0;Index<Rows.Num();++Index)
            {
                auto& Row=Rows[Index];
                float Top=T+Step*Index;
                const bool Active=PC.Selection==Index;
                const FLinearColor C=Active?Ink:Row.bEnabled?Paper:Hex(TEXT("849897"));
                const FLinearColor D=Active?Sea:Row.bEnabled?Muted:Hex(TEXT("849897"));
                if (Active)
                {
                    Box(L,Top,Width,Step-4,Row.bEnabled?Paper:Muted);
                    Box(L,Top,4,Step-4,Glow);
                }
                else
                {
                    Box(L,Top,Width,Step-4,Hex(TEXT("062029"),bMain?.28f:.61f));
                    Box(L,Top+Step-5,Width,1,Hex(TEXT("B9C5B2"),.19f));
                }
                const float Mid=Top+Step*.5f-2;
                const float LabelW=Row.Detail.IsEmpty()?Width-52:(PC.Page==EDTPage::Join?Width*.34f:Width*.53f);
                if (Active && bMain) Mark(L+19,Mid-6,13,Sea);
                Text(Row.Label,L+(Active && bMain?49:19),Mid,bMain?24:Step>=45?20:17,C,LabelW,0,Active?TEXT("Bold"):TEXT("Regular"));
                if (!Row.Detail.IsEmpty())
                    Text(Row.Detail,L+Width-17,Mid,bMain?16:15,D,Width-LabelW-48,1);
                Hit(L,Top,Width,Step);
            }
        }
        void Label(const FString& Title,const FString& SuperTitle) const
        {
            Mark(X+64,Y+53,15,Glow);
            Bold(SuperTitle,X+96,Y+60,15,Brass,610);
            Text(Title,X+62,Y+114,49,Paper,660,0,TEXT("BlackItalic"));
        }
        void Brief(float L,float T,float Width) const
        {
            const bool Guard=I.Guard();
            Box(L,T,Width,225,Shadow);
            Box(L,T,Width,3,Glow);
            Bold(Guard?TEXT("SECURITY"):TEXT("IMPOSTERS"),L+26,T+35,16,Glow);
            Bold(Guard?TEXT("Find the two imposters"):TEXT("Get both names on the list"),L+26,T+75,28,Paper,Width-48);
            const TCHAR* LinesGuest[]={TEXT("Pick up a guest or crew pass at the stern."),TEXT("Mingle with guests or serve a table."),TEXT("Both partners must sign at the private bow.")};
            const TCHAR* LinesGuard[]={TEXT("Ask for invitations and compare the serials."),TEXT("Question suspects, then hold the escort order."),TEXT("Confirm two stops. Three mistakes lose the party.")};
            for (int J=0;J<3;++J)
            {
                Bold(FString::Printf(TEXT("%02d"),J+1),L+26,T+118+J*36,15,Brass);
                Text(Guard?LinesGuard[J]:LinesGuest[J],L+66,T+118+J*36,18,Bright,Width-92);
            }
        }
        void Invite(float L,float T,float Width,const FDTIdentity& Card,const FString& Type) const
        {
            Box(L+4,T+6,Width,144,Hex(TEXT("00131A"),.25f));
            Box(L,T,Width,144,Paper);
            Box(L,T,7,144,Sea);
            Box(L+22,T+40,Width-44,1,Hex(TEXT("B99869")));
            Bold(Type,L+24,T+24,13,Sea,Width*.65f);
            Bold(Card.Serial,L+Width-21,T+24,16,Ink,Width*.27f,1);
            Text(Card.Name.IsEmpty()?TEXT("No invitation shown"):Card.Name,L+22,T+69,28,Ink,Width-50,0,TEXT("BoldItalic"));
            Text(Card.Occupation,L+24,T+101,16,Sea,Width-46);
            Text(Card.Sponsor,L+24,T+124,15,Sea,Width-46);
        }
        void Main() const;
        void Controls() const;
        void GuestBook() const;
        void Game() const;
    };
}

void FPrint::Main() const
{
    using E=EDTPage;
    const auto* GI=PC.LocalGame();
    const float L=X+64,Right=X+680;
    Shade();
    PC.ClickAreas.Reset();
    switch (PC.Page)
    {
        case E::Main:
            Mark(L+2,Y+92,21,Glow);
            Bold(TEXT("THE IMPOSTERS    /    01"),L+45,Y+102,16,Brass);
            Text(TEXT("DoubleTake"),L-5,Y+179,88,Paper,489,0,TEXT("BlackItalic"));
            Box(L,Y+243,46,2,Glow);
            Text(TEXT("NADINE    /    FRENCH RIVIERA    /    1996"),L+61,Y+244,14,Muted,420,0,TEXT("Bold"));
            Buttons(L,Y+314,390,55,true);
            Text(Key(TEXT("W S   Navigate       Enter   Select       F1   Controls"),TEXT("D-pad   Navigate       A / Cross   Select")),L,Y+660,15,Muted,455);
            break;
        case E::Lobby:
        {
            Label(TEXT("Boarding list"),PC.GetNetMode()==NM_Standalone?TEXT("SOLO    /    THE IMPOSTERS"):TEXT("PRIVATE LAN    /    THE IMPOSTERS"));
            Text(FString::Printf(TEXT("Four minutes    /    %d guests and crew"),S.Population),L,Y+165,18,Muted);
            Buttons(L,Y+221,423,54);
            if (PC.GetNetMode()!=NM_Standalone && PC.HostPlayer())
            {
                Bold(TEXT("JOIN THIS MAC"),L,Y+547,15,Brass);
                Bold(GI->LocalIP,L,Y+580,25,Paper,474);
            }
            else Text(TEXT("Bots fill all unclaimed seats."),L,Y+543,17,Muted);
            Box(Right,Y+103,519,225,Shadow);
            for (int J=0;J<4;++J)
            {
                float T=Y+133+J*53;
                const bool You=I.Slot==J,Real=!!(S.Occupied & (1<<J));
                const FString Who=You?TEXT("You"):Real?TEXT("Player"):TEXT("Bot");
                Bold(FString::Printf(TEXT("%02d"),J+1),Right+24,T,15,You?Glow:Muted);
                Text(J<2?TEXT("Imposter"):TEXT("Security"),Right+71,T,20,Paper);
                Bold(Who,Right+232,T,18,You?Glow:Paper);
                Text(Real?(S.Ready & (1<<J)?TEXT("Ready"):TEXT("Waiting")):TEXT("Auto"),Right+491,T,17,Muted,120,1);
                if (J==1) Box(Right+22,T+27,475,1,Hex(TEXT("CFC293"),.6f));
            }
            Brief(Right,Y+347,519);
            Bold(Key(TEXT("Enter   Select         Esc   Back"),TEXT("A / Cross   Select         B / Circle   Back")),L,Y+663,15,Muted,470);
            break;
        }
        case E::Join:
            Label(TEXT("Join a party"),TEXT("PRIVATE LAN    /    DIRECT CONNECTION"));
            Text(TEXT("Enter the host's IPv4 address or select a nearby game."),L,Y+173,18,Paper,560);
            Buttons(L,Y+211,508,FMath::Min(51.f,356.f/FMath::Max(1,PC.MenuCount())));
            Text(Key(TEXT("Period   Dot       Colon   Port       Backspace   Erase"),TEXT("Left / right   Pick digit     Y / Triangle   Type     X / Square   Erase")),L,Y+606,16,Muted,615);
            if (PC.bUsingPad) Bold(FString::Printf(TEXT("DIGIT     <    %c    >"),TEXT("0123456789.:")[PC.Digit]),L,Y+570,19,Brass);
            if (GI && !GI->LastError.IsEmpty()) Bold(GI->LastError,L,Y+646,17,Glow,730);
            break;
        case E::Pause:
            Label(PC.bSoloPause?TEXT("Paused"):TEXT("On board"),PC.bSoloPause?TEXT("SOLO    /    CLOCK STOPPED"):TEXT("PRIVATE LAN    /    ROUND IN PROGRESS"));
            Buttons(L,Y+215,410,55);
            Brief(Right,Y+185,515);
            Bold(I.Objective,L,Y+507,18,Paper,560);
            break;
        case E::Result:
            Box(0,0,W,H,Hex(TEXT("061A22"),.46f));
            Label((S.bImpostersWon!=I.Guard())?TEXT("Victory"):TEXT("Defeat"),S.bImpostersWon?TEXT("IMPOSTERS WIN"):TEXT("SECURITY WINS"));
            Text(S.Result,L,Y+196,25,Paper,996);
            Bold(FString::Printf(TEXT("Signed  %d / 2      Confirmed stops  %d / 2      False accusations  %d / 3"),S.Guests,S.Stops,S.Mistakes),L,Y+264,19,Brass,850);
            Text(FString::Printf(TEXT("Session score     Imposters  %d       Security  %d"),S.Victories,S.Defences),L,Y+314,18,Muted);
            Buttons(L,Y+401,448,56);
            break;
        case E::Settings:
            Label(TEXT("Settings"),TEXT("DOUBLETAKE    /    PREFERENCES"));
            Buttons(L,Y+171,497,41);
            Box(Right,Y+171,490,239,Shadow);
            Bold(TEXT("ON THIS MAC"),Right+26,Y+206,15,Brass);
            Text(GI->Hardware,Right+26,Y+249,19,Paper,440);
            Text(TEXT("Use left and right to adjust values."),Right+26,Y+300,17,Muted);
            Text(TEXT("Graphics and crowd size apply in full"),Right+26,Y+342,17,Paper);
            Text(TEXT("when a new level and round load."),Right+26,Y+368,17,Paper);
            Text(Key(TEXT("H   Toggle the HUD during play"),TEXT("View   Toggle the HUD during play")),L,Y+665,16,Muted);
            break;
        case E::Controls: Controls(); break;
        case E::Pockets:
        {
            Label(TEXT("Pockets"),I.Guard()?TEXT("SECURITY    /    ON DUTY"):TEXT("IMPOSTERS    /    YOUR COVER"));
            Buttons(L,Y+178,421,46);
            if (I.Inventory.IsValidIndex(PC.Selection))
            {
                const auto& Thing=I.Inventory[PC.Selection];
                if (Thing.Kind==EDTItem::Invitation) Invite(Right,Y+155,512,Thing.Identity,TEXT("NADINE   /   ADMIT ONE"));
                else
                {
                    Box(Right,Y+155,512,146,Shadow);
                    Bold(DT::Item(Thing.Kind),Right+23,Y+195,24,Brass,455);
                    FString Note=DT::ItemNote(Thing.Kind);
                    int32 Break=FMath::Min(Note.Len(),51);
                    if (Break<Note.Len()) while (Break>0 && Note[Break]!=' ') --Break;
                    Text(Note.Left(Break),Right+23,Y+237,18,Paper,464);
                    Text(Note.Mid(Break).TrimStart(),Right+23,Y+266,18,Paper,464);
                }
            }
            Box(Right,Y+318,512,223,Shadow);
            Bold(I.Guard()?TEXT("LAST REPORT"):TEXT("NOTES"),Right+24,Y+348,14,Brass);
            Text(I.Guard()?I.Lead:I.Note,Right+24,Y+380,18,Paper,467);
            Text(I.Objective,Right+24,Y+425,17,Paper,467);
            Text(FString::Printf(TEXT("%d conversations     %d tasks     %d photos"),I.Conversations,I.Duties,I.Photos),Right+24,Y+471,16,Muted);
            if (I.PartnerLook>0) Text(TEXT("Partner   /   ")+FPartyFigure::Description(I.PartnerLook,I.Guard()?EDTOutfit::Security:EDTOutfit::Guest),Right+24,Y+509,16,Muted,458);
            Text(Key(TEXT("Enter   Take out        F   Drop        Tab   Close"),TEXT("A   Take out       X   Drop       Y   Close")),L,Y+652,16,Paper);
            break;
        }
        case E::GuestBook: GuestBook(); break;
        default: break;
    }
    if (GI && GI->bTravelling)
    {
        Box(0,0,W,H,Shadow);
        Bold(TEXT("Connecting to the party..."),W/2,H/2,26,Paper,800,.5f);
    }
    else if (PC.ToastUntil>Now && !PC.Toast.IsEmpty() && PC.Page!=E::Result && PC.Page!=E::GuestBook)
    {
        Box(X+615,Y+614,601,56,Shadow);
        Bold(PC.Toast,X+915,Y+642,17,Paper,565,.5f);
    }
}

void FPrint::Controls() const
{
    Box(0,0,W,H,Hex(TEXT("051D27"),.81f));
    Label(TEXT("Controls"),TEXT("QUICK REFERENCE   /   THE IMPOSTERS"));
    struct FPair { const TCHAR* Task;const TCHAR* KB;const TCHAR* Pad; };
    const FPair Actions[]={
        {TEXT("Move / look"),TEXT("W A S D   /   mouse"),TEXT("Left / right stick")},
        {TEXT("Sprint / crouch"),TEXT("Shift   /   C"),TEXT("L3   /   R3")},
        {TEXT("Walk slowly"),TEXT("Left Option"),TEXT("Light stick or LT")},
        {TEXT("Lean left / right"),TEXT("Q   /   R"),TEXT("LB   /   RB")},
        {TEXT("Jump / confirm"),TEXT("Space   /   Enter"),TEXT("A  /  Cross")},
        {TEXT("Interact / hold"),TEXT("E or left click"),TEXT("RT  /  R2")},
        {TEXT("Inspect / zoom"),TEXT("Right click"),TEXT("LT  /  L2")},
        {TEXT("Secondary / knock"),TEXT("F"),TEXT("X  /  Square")},
        {TEXT("Drop / cancel"),TEXT("X or Backspace"),TEXT("B  /  Circle")},
        {TEXT("Pockets"),TEXT("Tab"),TEXT("Y  /  Triangle")},
        {TEXT("Offer to someone"),TEXT("G"),TEXT("LT + D-pad up")},
        {TEXT("Use held item"),TEXT("T"),TEXT("D-pad right")},
        {TEXT("Dance"),TEXT("Z"),TEXT("D-pad left")},
        {TEXT("Radio / signal"),TEXT("V"),TEXT("D-pad down")},
        {TEXT("Manifest / show pass"),TEXT("M"),TEXT("D-pad up")},
        {TEXT("Escort after ID"),TEXT("Hold B"),TEXT("LT + hold X")},
        {TEXT("Place on surface"),TEXT("Y or F"),TEXT("X on surface")},
        {TEXT("Hide HUD"),TEXT("H"),TEXT("View  /  Create")},
        {TEXT("Pause / back"),TEXT("Esc or P"),TEXT("Menu  /  Options")},
        {TEXT("Switch pages"),TEXT("Left / right"),TEXT("D-pad L / R")}
    };
    for (int J=0;J<20;++J)
    {
        float L=X+64+(J/10)*590;
        float Mid=Y+207+(J%10)*39;
        auto& Row=Actions[J];
        if (!(J%10)) {Bold(TEXT("ACTION"),L,Y+167,13,Brass);Bold(TEXT("KEYBOARD"),L+206,Y+167,13,Brass);Bold(TEXT("CONTROLLER"),L+376,Y+167,13,Brass);}
        Text(Row.Task,L,Mid,17,Paper,192);
        Text(Row.KB,L+206,Mid,16,Muted,160);
        Text(Row.Pad,L+376,Mid,16,Muted,178);
        Box(L,Mid+18,544,1,Hex(TEXT("B4BFAC"),.18f));
    }
    Buttons(X+64,Y+619,267,51);
    Text(TEXT("To cancel an action, release the button, look away or move out of reach."),X+376,Y+642,17,Paper,803);
}

void FPrint::GuestBook() const
{
    const int32 Pages=FMath::Max(1,(I.Manifest.Num()+7)/8);
    const int32 Current=FMath::Clamp(PC.BookPage,0,Pages-1);
    Box(0,0,W,H,Shadow);
    const float L=X+64,T=Y+73;
    Box(L,T,1152,581,Paper);
    Box(L,T,1152,9,Sea);
    Text(TEXT("Nadine"),L+31,T+55,41,Ink,320,0,TEXT("BlackItalic"));
    Bold(TEXT("GUEST & CREW MANIFEST"),L+209,T+58,15,Sea);
    Bold(FString::Printf(TEXT("PAGE   %d   /   %d"),Current+1,Pages),L+1119,T+55,16,Sea,170,1);
    const float Col[]={32,366,645,958};
    const TCHAR* Labels[]={TEXT("NAME"),TEXT("OCCUPATION"),TEXT("SPONSOR"),TEXT("SERIAL")};
    for(int N=0;N<4;++N) Bold(Labels[N],L+Col[N],T+112,14,Sea);
    Box(L+29,T+131,1094,1,Sea);
    for (int J=0;J<8 && I.Manifest.IsValidIndex(Current*8+J);++J)
    {
        auto& Row=I.Manifest[Current*8+J];
        const float Mid=T+155+J*39;
        if (Row.Name==I.Card.Name) Box(L+21,Mid-18,1110,37,Hex(TEXT("F2D098")));
        Text(Row.Name,L+Col[0],Mid,19,Ink,312);
        Text(Row.Occupation,L+Col[1],Mid,18,Sea,255);
        Text(Row.Sponsor,L+Col[2],Mid,18,Sea,292);
        Bold(Row.Serial,L+Col[3],Mid,18,Ink,155);
        Box(L+31,Mid+19,1090,1,Hex(TEXT("14434A"),.17f));
    }
    Box(L+22,T+464,1108,50,Sea);
    const FString Card=I.CardTarget>0?I.Card.Name.IsEmpty()?TEXT("No invitation shown."):
        I.Card.Name+TEXT("    /    ")+I.Card.Occupation+TEXT("    /    ")+I.Card.Sponsor+TEXT("    /    ")+I.Card.Serial:TEXT("Request an invitation to compare it here.");
    Bold(TEXT("SHOWN"),L+36,T+489,14,Brass);
    Text(Card,L+139,T+489,19,Paper,965);
    const auto Rows=PC.Buttons();
    for (int J=0;J<Rows.Num();++J)
    {
        float Left=L+24+J*371;
        Hit(Left,T+523,360,47);
        Box(Left,T+523,360,43,PC.Hover==J?Brass:Hex(TEXT("EADABA")));
        Bold(Rows[J].Label,Left+180,T+545,17,Ink,340,.5);
    }
}

void FPrint::Game() const
{
    const float Mid=W*.5f;
    if (PC.LocalGame()->Options.bClean) return;
    if (S.Phase==EDTPhase::Countdown)
    {
        Box(0,0,W,H,Hex(TEXT("071B24"),.52f));
        Brief(Mid-265,Y+169,530);
        Bold(FString::FromInt(FMath::Clamp(PC.Match()->Remaining(),1,3)),Mid,Y+456,64,Paper,180,.5f);
        Text(Key(TEXT("Esc    Cancel ready"),TEXT("Menu    Cancel ready")),Mid,Y+537,17,Paper,420,.5);
        return;
    }
    if (!PC.Playing()) return;
    const bool Guard=I.Guard();
    const auto* Body=PC.Body();
    const auto* GI=PC.LocalGame();
    // One compact watch and an objective strip. No overhead character labels or target markers.
    Box(25,23,318,43,Shadow);
    Box(25,23,4,43,Glow);
    Bold(DT::Time(PC.Match()->Remaining()),43,44,21,PC.Match()->Remaining()<=30?Glow:Paper);
    Bold(Guard?TEXT("SECURITY"):TEXT("IMPOSTER"),124,44,14,Muted);
    Bold(FString::Printf(TEXT("%s   %d / 2"),Guard?TEXT("Stops"):TEXT("In"),Guard?S.Stops:S.Guests),326,44,15,Paper,104,1);
    Text(I.Objective,28,88,17,Bright,566,0,TEXT("Bold"),true);
    if (Guard) Text(FString::Printf(TEXT("False stops   %d / 3      Signed   %d / 2"),S.Mistakes,S.Guests),28,116,15,Paper,417,0,TEXT("Regular"),true);
    else if (Body) Text(DT::Zone(Body->Feet()).ToUpper()+TEXT("    /    ")+DT::Outfit(Body->Outfit),28,115,14,Muted,412,0,TEXT("Bold"),true);
    if (S.HeadlineUntil>Now && !S.Headline.IsEmpty())
    {
        Box(W-511,23,486,43,Shadow);
        Bold(S.Headline,W-268,44,16,Brass,451,.5f);
    }
    if (Guard && I.CardTarget>0 && I.CardExpiry>Now)
    {
        Invite(W-395,89,370,I.Card,TEXT("NADINE   /   ADMIT ONE"));
        Box(W-395,233,370,60,Shadow);
        Bold(Key(TEXT("M    Compare manifest      Hold B    Escort"),TEXT("Up   Manifest    LT + hold X   Escort")),W-210,249,15,Paper,336,.5);
        Text(I.LastReply,W-210,275,15,Muted,336,.5);
    }
    else if (!Guard && I.InHand()==EDTItem::Invitation && PC.Focused()) Invite(W-403,92,375,I.Cover,TEXT("YOUR INVITATION"));
    else if (I.ReportUntil>Now)
    {
        Box(W-546,81,521,45,Shadow);
        Text(I.Report,W-285,103,16,Paper,482,.5);
    }
    if (!I.bEscorted && !I.bSeated)
    {
        Box(Mid-2.3f,H*.5f-2.3f,4.6f,4.6f,Hex(TEXT("08151A"),.52f));
        Box(Mid-1.25f,H*.5f-1.25f,2.5f,2.5f,PC.Targeted.IsValid()?Paper:Muted);
    }
    if (I.HoldTo>Now && I.HoldTo>I.HoldFrom)
    {
        const float Ratio=FMath::Clamp((Now-I.HoldFrom)/(I.HoldTo-I.HoldFrom),0.f,1.f);
        Box(Mid-149,H*.5f+54,298,42,Shadow);
        Box(Mid-149,H*.5f+93,298*Ratio,3,Glow);
        Bold(I.HoldLabel,Mid,H*.5f+75,17,Paper,276,.5);
    }
    if (I.Game>=0 || (I.Challenge && I.ReplyBy>Now))
    {
        Box(Mid-287,H-222,574,111,Shadow);
        Bold(I.Game>=0?I.GameHint:I.Ticket,Mid,H-188,20,Paper,533,.5);
        FString Reply=I.Game>=0?Key(TEXT("E   Higher          F   Lower"),TEXT("RT   Higher          X   Lower")):
            I.Challenge==1?Key(TEXT("E   Accept          F   Decline"),TEXT("RT   Accept          X   Decline")):
            Key(TEXT("E   Name sponsor          F   Bluff          X   Decline"),TEXT("RT   Name sponsor        X   Bluff        B   Decline"));
        Text(Reply,Mid,H-146,18,Brass,518,.5);
    }
    else if (!PC.Prompt.IsEmpty() && I.HoldTo<=Now)
    {
        const bool Alt=PC.AltPrompt.Len()>0;
        const float Width=Alt?541:327;
        Box(Mid-Width*.5f,H-137,Width,43,Shadow);
        FString A=Key(TEXT("E"),TEXT("RT"))+TEXT("    ")+PC.Prompt;
        Bold(A,Alt?Mid-134:Mid,H-116,17,Paper,Alt?247:295,.5);
        if (Alt)
        {
            Box(Mid,H-127,1,22,Hex(TEXT("B3CCC5"),.55f));
            Text(Key(TEXT("F"),TEXT("X"))+TEXT("    ")+PC.AltPrompt,Mid+136,H-116,17,Brass,248,.5);
        }
    }
    if (PC.ToastUntil>Now && !PC.Toast.IsEmpty() && PC.Toast!=I.Objective && PC.Toast!=S.Headline && PC.Toast!=I.Ticket)
        Text(PC.Toast,Mid,H-66,18,Bright,768,.5,TEXT("Bold"),true);
    if (GI->Options.bCaptions && PC.HeardUntil>Now && !PC.Heard.IsEmpty() && PC.Heard!=PC.Toast)
        Text(PC.Heard,Mid,H-32,17,Paper,758,.5,TEXT("Italic"),true);
    if (I.InHand()!=EDTItem::None)
        Text(DT::Item(I.InHand())+TEXT("   /   ")+Key(TEXT("Tab"),TEXT("Y")),W-29,H-29,16,Paper,214,1,TEXT("Bold"),true);
    if (PC.Shutter>Now) Box(0,0,W,H,Hex(TEXT("FEF9E5"),FMath::Clamp((PC.Shutter-Now)*1.55f,0.f,.24f)));
}

void ADTHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=Cast<ADoubleTakePlayerController>(GetOwningPlayerController());
    if (!Canvas || !PC || !PC->Match() || !PC->LocalGame() || PC->bScreenGrab || PC->bShotPending) return;
    FPrint Print(*this,Canvas,*PC);
    if (PC->Page==EDTPage::Game) Print.Game(); else Print.Main();
}

