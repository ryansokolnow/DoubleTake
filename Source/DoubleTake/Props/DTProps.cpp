#include "Props/DTProps.h"
#include "Props/DTStation.h"
#include "Scenery/Yard.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"

namespace DTProps
{
    using namespace Nadine::Art;
    using namespace Nadine::Art::Ink;

    static const FMix Wine(0x773127), Vermilion(0xCF422E), Olive(0x264C33), Honey(0xEFC05D),
        Dish(0xFFF9EA), Moss(0x28665A,ECoat::Velvet), Cigarette(0xDBBD8D), LCD(0x91AA82);

    FVector Size(EDTItem Kind)
    {
        switch(Kind)
        {
            case EDTItem::Drink: return FVector(8,8,22);
            case EDTItem::Bottle: return FVector(9,9,30);
            case EDTItem::Invitation: return FVector(10,15,1);
            case EDTItem::Tray: return FVector(36,36,4);
            case EDTItem::Food: return FVector(20,20,7);
            case EDTItem::Camera: return FVector(11,14,9);
            case EDTItem::Radio: return FVector(5,6,22);
            case EDTItem::Towel: return FVector(18,26,9);
            case EDTItem::Book: return FVector(19,14,3);
            case EDTItem::Key: return FVector(7,12,1.2);
            default: return FVector(8);
        }
    }

    FVector BaseOffset(EDTItem Kind)
    {
        if (Kind == EDTItem::Drink) return FVector(0,0,7);
        if (Kind == EDTItem::Bottle) return FVector(0,0,14);
        if (Kind == EDTItem::Tray || Kind == EDTItem::Food) return FVector(0,0,1.15);
        if (Kind == EDTItem::Camera) return FVector(-1,5,4.5);
        if (Kind == EDTItem::Radio) return FVector(0,0,7);
        if (Kind == EDTItem::Key) return FVector(-1,0,.6);
        return FVector(0,0,Size(Kind).Z*.5);
    }

    static void Flute(FYard& Y)
    {
        Y.Lathe({0,0,-7}, {{0,0},{2.9,.05},{3.2,.24},{2.9,.47},{.55,.77},{.34,1.5},{.29,8.5},
            {.52,9.7},{1.25,10.1},{2.5,12.2},{2.97,17.4},{2.67,21.6},{2.46,21.65},{2.73,17},{2.18,12},{.2,10.5}},Crystal,22);
        Y.Lathe({0,0,-7}, {{0,10},{1.85,11},{2.54,13.9},{2.65,18.4},{0,18.35}},Honey,22);
        Y.Ring({0,0,14.62},2.68,2.52,Gilt,24);
        Y.Ring({0,0,-6.75},3.22,2.65,Steel,22);
        for (int32 I=0;I<12;++I)
            Y.Ovoid({FMath::Cos(I*4.31)*2.59,FMath::Sin(I*4.31)*2.59,7.+I*.355},FVector(.12),Dish,6);
    }

    static void Card(FYard& Y, bool bHeld)
    {
        const FVector C(0,bHeld ? -5.1 : 0., bHeld ? 3. : 0.);
        Y.Soft(C,{.35,15.5,10.3},Dish,.12,.065);
        for (double S : {-1.,1.})
        {
            for (double A : {-1.,1.})
            {
                Y.Block(C+FVector(.2*S,7.24*A,0),{.08,.11,9.45},Bronze);
                Y.Block(C+FVector(.2*S,0,4.65*A),{.08,14.55,.105},Bronze);
            }
            for (int I=0;I<4;++I) Y.Block(C+FVector(.2*S,-.9,1.9-I*.95),{.077,I==0?9.5:6.-I*.54,I==0?.56:.18},I==0?Petrol:Midnight);
            Y.Tube(C+FVector(.20*S,4,-2.2),C+FVector(.31*S,4,-2.2),1.42,Wine,16,true);
            Y.Tube(C+FVector(.32*S,4,-2.2),C+FVector(.36*S,4,-2.2),.83,Bronze,12,true);
        }
    }

    static void Item(FYard& Y, EDTItem Kind, bool bHeld)
    {
        switch (Kind)
        {
        case EDTItem::Drink: Flute(Y); break;
        case EDTItem::Bottle:
            Y.Lathe({0,0,-14}, {{0,0},{3.45,0},{4,.7},{4,16},{3.9,17.3},{2.9,18.7},{1.85,19.6},{1.5,21.3},{1.5,28},{0,28}},Olive,22);
            Y.Lathe({0,0,-14}, {{1.85,19.6},{1.56,25},{1.67,28.7},{1.55,29.5},{0,29.7}},Bronze,18);
            Y.Lathe({0,0,-14}, {{4.04,4},{4.04,13}},Vanilla,22);
            for (double Z:{-9.9,-1.35}) Y.Lathe({0,0,Z},{{4.08,0},{4.08,.23}},Wine,24);
            Y.Tube({-4,0,-5.4},{-4.12,0,-5.4},1.5,Wine,18,true);
            Y.Tube({-4.13,0,-5.4},{-4.19,0,-5.4},.85,Bronze,15,true);
            break;
        case EDTItem::Camera:
        {
            const FVector C(0,-5,0);
            Y.Soft(C,{5.6,13.6,7.9},Rubber,1.05,.56);
            Y.Soft(C+FVector(0,0,3.35),{5.8,13.9,1.7},Steel,.96,.2);
            Y.Soft(C+FVector(-2.85,0,-.05),{.4,10.9,4.8},Midnight,.16);
            Y.Soft(C+FVector(-2.98,3.8,2.35),{.38,3.1,1.94},Coal,.17);
            Y.Block(C+FVector(-3.2,3.8,2.35),{.2,2.35,1.19},Glazing);
            Y.Soft(C+FVector(0,5,-.2),{6.6,3.3,7.3},Coal,1.5);
            Y.Tube(C+FVector(0,3.8,4),C+FVector(0,3.8,4.8),1.19,Steel,16,true);
            Y.Tube(C+FVector(0,3.8,4.8),C+FVector(0,3.8,4.98),.51,Vermilion,14,true);
            Y.Tube(C+FVector(0,-4.3,4),C+FVector(0,-4.3,4.8),1.65,Coal,22,true);
            Y.Tube(C+FVector(2,-.8,0),C+FVector(7,-.8,0),3.15,Rubber,24,true);
            for(int I=0;I<5;++I) Y.Tube(C+FVector(3.1+.74*I,-.8,0),C+FVector(3.34+.74*I,-.8,0),3.27,I==1?Bronze:Coal,24);
            Y.Tube(C+FVector(7.02,-.8,0),C+FVector(7.1,-.8,0),2.77,Glazing,22,true);
            Y.Ovoid(C+FVector(7.1,-.8,0),{.35,2.24,2.24},Midnight,16);
            break;
        }
        case EDTItem::Radio:
            Y.Soft({0,0,0},{4.35,6.37,14},Coal,1,.4);
            Y.Soft({0,0,-5.9},{4.68,6.55,2.75},Rubber,.9);
            Y.Tube({0,-1.6,6.9},{0,-1.6,14.95},.47,Midnight,10,true);
            Y.Tube({0,1.53,6.8},{0,1.53,8.4},.92,Steel,12,true);
            Y.Soft({-2.18,0,4.7},{.22,4.39,2},LCD,.09);
            for(int I=-1;I<=1;++I) Y.Block({-2.32,I*.95,4.5},{.09,.35,1.+I*.27},Coal);
            for(int I=0;I<6;++I) Y.Block({-2.22,0,2.7-I*.63},{.2,4.05,.26},Midnight);
            Y.Soft({0,3.21,1},{2.08,.5,3},Vermilion,.2);
            break;
        case EDTItem::Tray:
        case EDTItem::Food:
        {
            bool bMeal=Kind==EDTItem::Food;
            const double R=bMeal?9.8:17.7;
            Y.Lathe({0,0,-1.1},{{0,0},{R*.79,0},{R,.8},{R,2.43},{R-.55,2.47},{R-1.,1.1},{R*.7,.85},{0,.87}},bMeal?Porcelain:Steel,32);
            Y.Ring({0,0,1.43},R,R-.55,Bronze,32);
            if (!bMeal)
            {
                Y.Lathe({0,0,-.2},{{0,0},{15.67,0},{15.67,.38},{0,.38}},Petrol,26);
                for(double S:{-1.,1.})
                    Y.Soft({S*6,4,.55},{9,12,.6},Twill,.9);
            }
            for (int32 I=0; I< (bMeal?4:3); ++I)
            {
                const double A=I*HALF_PI+.68;
                const FVector Base(bMeal?5*FMath::Sin(A):I*8-8,bMeal?5*FMath::Cos(A):-6, bMeal?.54:1.1);
                Y.Ovoid(Base,{3.7,2.7,.85},Cigarette,10);
                Y.Ovoid(Base+FVector(.5,0,1),{2.5,1.96,.6},Dish,10);
                Y.Ovoid(Base+FVector(0,.27,1.8),{1.45,1.12,.74},I%2?Olive:Vermilion,9);
                Y.Tube(Base+FVector(0,0,1),Base+FVector(.8,0,4.45),.09,Bronze,6);
            }
            break;
        }
        case EDTItem::Towel:
            for(int I=0;I<3;++I) Y.Soft({0,(I-1)*.4,-2.9+I*2.9},{17.8,24.8,3.05},Linen,1.4);
            for(double D:{6.,7.1}) Y.Block({D,0,4.52},{.55,22,.13},Marine);
            break;
        case EDTItem::Book:
        case EDTItem::Invitation:
            if(Kind==EDTItem::Book)
            {
                Y.Soft({0,0,0},{2.76,13.95,18.77},Vanilla,.4);
                for (double S:{-1.,1.}) Y.Soft({1.45*S,0,0},{.22,14.2,19},Wine,.09);
                Y.Tube({0,-6.8,-9.5},{0,-6.8,9.5},1.54,Rosewood,12);
                for (double Z:{-6.4,6.4,1.9}) Y.Block({-1.6,0,Z},{.12,9.33,.33},Gilt);
            }
            else Card(Y,bHeld);
            break;
        case EDTItem::Key:
            Y.Ring({0,0,0},2.4,1.5,Bronze,18);
            Y.Soft({0,-5,0},{1.35,6.2,.57},Gilt,.25);
            for (int I=0;I<3;++I) Y.Block({.65,-7.5+I*.92,0},{2.7-I*.28,.55,.61},Gilt);
            Y.Soft({0,2.3,0},{3.1,3.8,.6},Marine,.75);
            break;
        default: break;
        }
    }

    UProceduralMeshComponent* Held(AActor* Owner, EDTItem Kind)
    {
        FYard Yard(Owner,nullptr,1);
        Item(Yard,Kind,true);
        FString Name = MakeUniqueObjectName(Owner,UProceduralMeshComponent::StaticClass(),TEXT("Grip")).ToString();
        auto* Mesh = Yard.Flush(*Name,true,true);
        Mesh->SetCanEverAffectNavigation(false);
        return Mesh;
    }

    static void Lying(FYard& Yard, EDTItem Kind, FVector Bottom)
    {
        const bool bFlat = Kind==EDTItem::Invitation || Kind==EDTItem::Book;
        Yard.At(Bottom+BaseOffset(Kind), FRotator(bFlat?-90:0,0,0), [&](){Item(Yard,Kind,false);});
    }

    static void Hardware(FYard& Y, FVector P)
    {
        for (double S : {-1.,1.}) Y.Tube(P+FVector(0,0,S*10),P+FVector(5,0,S*10),1.44,Bronze,12,true);
        Y.Tube(P+FVector(5,0,-11),P+FVector(5,0,11),1.35,Gilt,12,true);
    }
}

void DTProps::Construct(AActor* Owner, USceneComponent* Parent, USceneComponent* Panel, const FDTFixture& F, EDTItem Stock)
{
    using E = EDTStation;
    FYard Y(Owner,nullptr,1);
    const double W=F.Size.Y, H=F.Size.Z, D=F.Size.X;
    const double X=D*.5, Z=H*.5;
    const double Floor=-Z;
    const bool bDrawer=F.Kind==E::Drawer;
    auto Flush=[&](const TCHAR* Name,USceneComponent* Where) -> UProceduralMeshComponent*
    {
        auto* Mesh=Y.Flush(Name,true,true);
        if (Where!=Parent) Mesh->AttachToComponent(Where,FAttachmentTransformRules::KeepRelativeTransform);
        return Mesh;
    };
    auto OpenLedger=[&](double Offset)
    {
        Y.Soft({0,0,Floor+1.3},{D*.91,W*.94,2.5},Wine,1.2);
        for(double S : {-1.,1.})
        {
            Y.Soft({0,S*W*.218,Floor+3.24},{D*.84,W*.424,2.4},Ivory,1.03);
            for(int I=0;I<9;++I)
                Y.Block({I*D*.069-D*.255,S*W*.218,Floor+4.49},{.21, I==0 ? W*.264 : W*(.3+FMath::Cos(I*4.)*.05),.10},I==0?Bronze:Midnight);
        }
        Y.Tube({-D*.43,0,Floor+4.3},{D*.43,0,Floor+4.3},.56,Bronze,12,true);
        Y.Yaw({Offset,W*.23,Floor+4.96},24,[&](){Y.Tube({0,-7,0},{0,7,0},.49,Petrol,8,true);Y.Tube({0,6,0},{0,8,0},.47,Gilt,8,true);});
    };
    switch (F.Kind)
    {
        case E::Loose: Lying(Y,Stock,{0,0,Floor}); break;
        case E::Door:
            Y.Soft({0,0,0},F.Size,Rosewood,2.1);
            for(double S : {-1.,1.})
            {
                Y.Block({S*(X+.25),0,0},{.7,W-12,H-10},Walnut);
                for (double A:{-1.,1.}) Y.Block({S*(X+.75),A*(W*.5-5.5),0},{1.3,1.2,H-6},Bronze);
                for (int I=0;I<10;++I) Y.Block({S*(X+.8),-43+I*9.5,-11},{.24,.63,H-46},Rosewood);
                Y.Yaw({S*(X+1),-W*.41,0},S<0?180:0,[&](){ Hardware(Y,FVector::ZeroVector); });
                Y.Tube({S*(X+.65),0,43},{S*(X+2),0,43},15.7,Bronze,28,true);
                Y.Tube({S*(X+2.1),0,43},{S*(X+2.5),0,43},12.8,Midnight,28,true);
                for(double A:{-1.,1.}) Y.Block({S*(X+2.55),A*5,43},{.4,.83,14.6},Gilt);
            }
            break;
        case E::Wardrobe: case E::Fridge: case E::Cabinet: case E::Drawer:
        {
            const bool bCold=F.Kind==E::Fridge, bClothes=F.Kind==E::Wardrobe;
            const FMix Case = bCold ? Steel : bDrawer ? Ivory : Walnut;
            Y.Block({-X+1,0,0},{2,W,H},bCold?Ivory:Rosewood);
            for (double A:{-1.,1.})
            {
                Y.Soft({0, A*(W*.5-1.5),0},{D,3,H},Case,1.25);
                Y.Soft({0,0,A*(Z-2)},{D,W,4},Case,1.2);
            }
            if (!bClothes)
            {
                for (int32 I=-1;I<=1;++I)
                    Y.Soft({0,0,H*I*.25},{D-7,W-5,1.8},bCold?Crystal:Case,.9);
            }
            else
            {
                Y.Tube({0,-W*.5+1,Z-17},{0,W*.5-1,Z-17},2.3,Bronze,10,true);
                for (int I=0;I<6;++I)
                {
                    Y.Soft({0,-36+I*14.,31},{45,12,108},I%3==0?Blue:I%3==1?Linen:Marine,5);
                    Y.Soft({0,-36+I*14.,85},{14,10,8},Ivory,3);
                }
            }
            if(bCold)
            {
                for(int I=-2;I<=2;++I) Lying(Y,EDTItem::Bottle,{-13,I*13.,1.2});
                for(int I=0;I<4;++I) Lying(Y,EDTItem::Food,{0,0,-Z*.5+1.+I*4});
                Y.Block({-X+3,0,Z-18},{2,W-13,4},Glow);
            }
            Flush(TEXT("Casework"),Parent);
            if (Stock != EDTItem::None)
            {
                Lying(Y,Stock,{X-21,0,bDrawer?H*.25+1:1.1});
                auto* Obj=Flush(TEXT("InCabinet"),bDrawer?Panel:Parent);
                Obj->ComponentTags.Add(TEXT("Stock"));
            }
            if (bDrawer)
            {
                for (int I=0;I<3;++I)
                {
                    const double Shelf=Floor+H*(I+.5)*.25;
                    Y.Soft({X,0,Shelf},{3,W-2,H*.24},Ivory,1.1);
                    Y.Soft({X+2,0,Shelf},{3,24,2.4},Bronze,1.2);
                }
                Flush(TEXT("BottomDrawers"),Parent);
                Y.Soft({X,0,H*.375},{4,W-2,H*.24},Ivory,1.1);
                Y.Soft({X+2,0,H*.375},{3.3,24,2.7},Bronze,1.2);
                Y.Block({0,0,H*.25},{D-3,W-7,2.1},Oak);
                for (double A:{-1.,1.}) Y.Block({0,A*(W*.5-5),H*.345},{D-3,2,H*.17},Walnut);
            }
            else
            {
                Y.Soft({X,0,0},{4,W-2,H-2},bCold?Ivory:Case,1.95);
                Y.Block({X+2.3,0,0},{.96,W-12,H-12},bCold?Steel:Rosewood);
                for (double A:{-1.,1.}) Y.Block({X+2.95,A*(W*.5-9),0},{.48,1.3,H-15},Bronze);
                if (!bCold)
                    for(int I=0; I<10;++I)
                        Y.Block({X+2.92,0,13+I*2.1},{.43,W*.52,1.03},Walnut);
                Hardware(Y,{X+3,W*.36,bCold?9.:0.});
                if (bCold) Y.Block({X+3,0,Z*.4},{.7,W-7,1.28},Coal);
            }
            Flush(TEXT("OpenPanel"),Panel);
            return;
        }
        case E::Seat:
            for (double S:{-1.,1.})
            {
                Y.Tube({-25,26*S,Floor+1.8},{22,26*S,Floor+52},2.36,Walnut,12,true);
                Y.Tube({25,26*S,Floor+1.8},{-25,26*S,Floor+56},2.36,Walnut,12,true);
                Y.Tube({-21,26*S,Floor+48},{-27,26*S,Z-6},2.43,Walnut,10,true);
                Y.Soft({0,26*S,Floor+55},{53,7.1,5.4},Oak,3.45,1.7);
                Y.Tube({0,26*S,Floor+28},{0,29*S,Floor+28},3.03,Bronze,12,true);
            }
            Y.Soft({0,0,Floor+38},{57,55,5.4},Rosewood,3.4);
            Y.Soft({0,0,Floor+43},{55,50,8},Twill,5.7,3.65);
            Y.At({-24,0,Floor+69},FRotator(9,0,0),[&](){
                Y.Soft({0,0,0},{10,53,43},Twill,4.78,4);
                for(double A:{-1.,1.}) Y.Block({5.08,15*A,0},{.22,1.6,33},Marine);
                Y.Soft({10,0,-11},{11,41,14},Marine,5,4.6);
            });
            break;
        case E::Switch:
            Y.Soft({0,0,0},F.Size,Bronze,1.35);
            Flush(TEXT("Plate"),Parent);
            Y.Soft({3.3,0,0},{3.4,7.2,11.2},Dish,1.2);
            Y.Block({5.1,0,2},{.5,3.2,1.28},Glow);
            Flush(TEXT("Rocker"),Panel);
            return;
        case E::Mirror:
        {
            Y.Soft({0,0,0},F.Size,Bronze,2.6);
            Y.Block({X+.3,0,0},{.4,W-4,H-4},Glazing);
            Flush(TEXT("Vanity"),Parent);
            auto& S=Y.Part(ECoat::Enamel);
            FVector T(0,1,0), N(1,0,0);
            const double U=W*.5-4, V=Z-4, L=X+.66;
            Y.Vert(S,{L,-U,V},N,{1,0},FColor::White,T);
            Y.Vert(S,{L,U,V},N,{0,0},FColor::White,T);
            Y.Vert(S,{L,U,-V},N,{0,1},FColor::White,T);
            Y.Vert(S,{L,-U,-V},N,{1,1},FColor::White,T);
            Y.Tri(S,0,2,1); Y.Tri(S,0,3,2);
            UProceduralMeshComponent* Pane=Flush(TEXT("Reflection"),Parent);
            if (auto* Actor = Cast<ADTStation>(Owner)) Actor->Pane=Pane;
            if (auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nadine/M_Mirror.M_Mirror"))) Pane->SetMaterial(0,M);
            return;
        }
        case E::Game:
            Y.Soft({0,0,Floor+2.9},{D,W,5.8},Walnut,5);
            Y.Soft({0,0,Floor+5.71},{D-4,W-4,1.2},Moss,4.4);
            for (int I=-1;I<=1;++I) Y.Yaw({0,I*17.,Floor+6.84},I*3,[&](){Lying(Y,EDTItem::Invitation,{});});
            for (int I=0;I<5;++I) Y.Lathe({14,23,Floor+6.34+I*.77},{{0,0},{3.3,0},{3.3,.76},{0,.76}},I%2?Wine:Ivory,16);
            break;
        case E::Music:
            Y.Soft({0,0,Floor+4.8},{D,W,9.6},Coal,3);
            for (double A:{-1.,1.})
            {
                const FVector Platter(0,A*25,Floor+9.8);
                Y.Lathe(Platter,{{0,0},{16,0},{16,1.55},{0,1.55}},Steel,32);
                Y.Lathe(Platter,{{0,1.56},{15.5,1.56},{15.5,1.95},{0,1.95}},Rubber,36);
                Y.Lathe(Platter,{{0,1.96},{5,1.96},{5,2.1},{0,2.1}},A<0?Wine:Gilt,16);
                for(int I=0;I<5;++I) Y.Ring(Platter+FVector(0,0,2.06),8.+I*1.55,7.86+I*1.55,Midnight,28);
                Y.Tube(Platter+FVector(-18,12,2),Platter+FVector(6,7,3.65),.62,Steel,8,true);
            }
            for(int I=0;I<12;++I) Y.Lathe({-13.+(I%4)*5,(I/4-1)*4.,Floor+9.7},{{0,0},{1.47,0},{1.47,2},{0,2}},I%3?Gilt:Steel,8);
            for(int I=0;I<5;++I) Y.Soft({13,(I-2)*3.,Floor+9.9},{2.7,1.65,.75},I==1?Vermilion:Glow,.42);
            break;
        case E::Helm:
        {
            Y.At({0,0,-4},FRotator(56,0,0),[&](){
                Y.Ring({0,0,0},17.7,14.98,Walnut,36);
                for(int I=0;I<6;++I) Y.Yaw({0,0,0},I*60.,[&](){Y.Tube({0,0,0},{15.6,0,0},1.43,Steel,8);});
                Y.Lathe({0,0,0},{{0,-3.6},{4.3,-3.6},{4.3,3},{0,3}},Bronze,16);
            });
            for(double A:{-1.,1.})
            {
                Y.Soft({0,A*28,Floor+4.7},{22,13,9.4},Steel,3);
                Y.Tube({0,A*28,Floor+6},{-4,A*28,5.1},1.35,Bronze,10);
                Y.Ovoid({-4,28*A,5.1},{3.4,3.4,3.4},Rosewood);
            }
            break;
        }
        case E::Intercom:
            Y.Soft({0,0,Floor+6},{D,W,12},Midnight,4);
            Y.Soft({0,0,Floor+12},{D-4,W-4,1.44},Steel,3);
            for(int I=0;I<12;++I) Y.Soft({-6+(I%4)*4.6,2.+I/4*4.4,Floor+13.1},{3.7,3.6,1.79},I==10?Vermilion:Rubber,.96);
            Y.Soft({0,-9,Floor+15},{28,8,5.6},Coal,3);
            for(double A:{-1.,1.}) Y.Ovoid({A*11,-9,Floor+15},{4.9,4.8,4.93},Rubber);
            break;
        case E::Kitchen: case E::Bar: case E::Service:
        {
            const bool bBar=F.Kind==E::Bar;
            Y.Soft({0,0,Floor+1.7},{D,W,3.4},bBar?Rubber:Walnut,2.6);
            Y.Soft({0,0,Floor+3.2},{D-3,W-3,.88},Petrol,2.1);
            if (F.Kind!=E::Service)
            {
                if (bBar) Lying(Y,EDTItem::Drink,{0,-15,Floor+3.6});
                else Lying(Y,EDTItem::Food,{0,-14,Floor+3.6});
            }
            else Lying(Y,EDTItem::Towel,{0,-10,Floor+3.7});
            Y.Lathe({1,13,Floor+3.6},{{0,0},{7,0},{7,1.3},{6,1.7},{5,5.7},{3,7},{0,7}},Bronze,20);
            Y.Tube({1,13,Floor+10},{1,13,Floor+12.6},.7,Steel,12);
            Y.Ovoid({1,13,Floor+13},{2.5,2.5,1.25},Gilt);
            break;
        }
        case E::GuestPass: case E::CrewPass: case E::VIP:
            OpenLedger(1.2);
            for(int I=0;I<4;++I)
                Y.Yaw({D*.14,-W*.16,Floor+5+I*.44},9.+I*2,[&](){Lying(Y,EDTItem::Invitation,{0,0,0});});
            break;
        case E::Clue: case E::Manifest: OpenLedger(1.2); break;
        default: break;
    }
    Flush(TEXT("Fitting"),Parent);
}
