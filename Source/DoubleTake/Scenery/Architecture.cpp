#include "Scenery/Architecture.h"
#include "Scenery/Yard.h"
#include "Scenery/DeckStructure.h"

namespace Nadine::Art
{
    namespace
    {
        using namespace Ink;
        using Structure::Stations;

        FVector2D LengthAt(double Y)
        {
            const double Width = FMath::Abs(Y);
            double Aft = -2700., Fore = 2700.;
            for (int32 I = 1; I < UE_ARRAY_COUNT(Stations); ++I)
            {
                const FVector2D& A = Stations[I-1];
                const FVector2D& B = Stations[I];
                if (A.Y < Width && B.Y >= Width) Aft = FMath::Lerp(A.X,B.X,(Width-A.Y)/(B.Y-A.Y));
                if (A.Y >= Width && B.Y < Width) Fore = FMath::Lerp(A.X,B.X,(Width-A.Y)/(B.Y-A.Y));
            }
            return {Aft, Fore};
        }

        void LayTeak(FYard& Y, bool bUpper)
        {
            const double Z = bUpper ? 310. : 0.;
            const double Breadth = bUpper ? 455. : 680.;
            const int32 Rows = bUpper ? 76 : 114;
            const double Pitch = 2.*Breadth/Rows;
            FRandomStream Boards(985616);
            for (int32 J = 0; J < Rows; ++J)
            {
                const double L = -Breadth + Pitch*J+.27;
                const double R = L + Pitch-.54;
                const FVector2D X0 = bUpper ? FVector2D(-930.,1230.) : LengthAt(L);
                const FVector2D X1 = bUpper ? FVector2D(-930.,1230.) : LengthAt(R);
                const double Start = FMath::Min(X0.X,X1.X);
                const double Finish = FMath::Max(X0.Y,X1.Y);
                double A = Start;
                double B = Start + 98. + FMath::Fmod(J*117.,222.);
                while (A < Finish)
                {
                    if (B > Finish-82.) B = Finish;
                    const double Tint = Boards.FRandRange(.863f,1.087f);
                    const FMix Wood = FMix(0xEFB97C,ECoat::Wood).Shade(Tint);
                    const double Left = FMath::Max(A,X0.X), Right = FMath::Max(A,X1.X);
                    const double EndLeft = FMath::Min(B,X0.Y), EndRight = FMath::Min(B,X1.Y);
                    const FVector2D Offset(Boards.FRand(), Boards.FRand());
                    // End boards on the taper get their own oblique cut.
                    if (EndLeft > Left && EndRight > Right)
                    {
                        Y.Panel({Left,L,Z},{EndLeft,L,Z},{EndRight,R,Z},{Right,R,Z}, Wood, Offset);
                    }
                    else if (EndLeft > Left || EndRight > Right)
                    {
                        Y.Panel({FMath::Min(Left,EndLeft),L,Z},{EndLeft,L,Z},
                                {EndRight,R,Z},{FMath::Min(Right,EndRight),R,Z},Wood,Offset);
                    }
                    A = B+.59;
                    B += Boards.FRandRange(269.f,414.f);
                }
            }
        }

        void Rail(FYard& Y, FVector A, FVector B, bool bDeck)
        {
            const FVector Axis = B-A;
            const double Length = Axis.Size();
            const double Rise = bDeck ? 36. : 11.;
            const FVector Up(0,0,1);
            const FVector Dir = Axis.GetSafeNormal();
            const int32 N = FMath::Max(1,FMath::RoundToInt(Length/124.));
            Y.Yaw((A+B)*.5, Axis.Rotation().Yaw, [&]
            {
                Y.Block({0,0,Rise*.5}, {Length+.5,9.2,Rise}, Ivory);
                Y.Block({0,0,Rise-3.3}, {Length+.5,10.1,1.35}, Bronze);
                Y.Block({0,0,Rise+.35}, {Length+1.,11.6,2.5}, Walnut);
            });
            // Three rails in polished stainless with a turned teak handgrip.
            for (double H : {59.,81.,107.})
            {
                Y.Tube(A+Up*H-Dir, B+Up*H+Dir, H > 100. ? 2.7 : 1.36, Steel, 8);
            }
            Y.Tube(A+Up*111.-Dir, B+Up*111.+Dir, 3.32, Walnut, 10);
            for (int32 I = 0; I < N; ++I)
            {
                const FVector P = A + Axis * (double(I)/N);
                Y.Tube(P+Up*Rise, P+Up*108., 2.05, Steel);
                Y.Tube(P+Up*(Rise+1.), P+Up*(Rise+6.), 3.77, Bronze, 8, true);
                Y.Tube(P+Up*102., P+Up*109., 2.88, Bronze, 8, true);
                if (I%2 == 0)
                {
                    Y.Ovoid(P + Up*(Rise+8.), {3.8,3.8,2.44}, Amber, 7);
                }
            }
        }

        void Hull(FYard& Y)
        {
            for (int32 I = 1; I < UE_ARRAY_COUNT(Stations); ++I)
            {
                const FVector2D& A = Stations[I-1];
                const FVector2D& B = Stations[I];
                // Dark caulk bed sits just below the plank tops.
                Y.Panel({A.X,-A.Y,-.38},{B.X,-B.Y,-.38},{B.X,B.Y,-.38},{A.X,A.Y,-.38},Coal);
                for (double Side : {-1.,1.})
                {
                    const FVector P(A.X, A.Y*Side, 0), Q(B.X, B.Y*Side, 0);
                    auto Strip = [&](double High, double Low, FMix Paint)
                    {
                        auto Part = [](FVector V, double Z)
                        {
                            V.Y *= 1.+Z*.00029;
                            V.Z = Z;
                            return V;
                        };
                        Y.Panel(Part(P,High),Part(Q,High),Part(Q,Low),Part(P,Low),Paint);
                    };
                    Strip(.1,-31.,Ivory);
                    Strip(-31.,-37.,Midnight);
                    Strip(-37.,-41.,Bronze);
                    Strip(-41.,-202.,Vanilla);
                    Strip(-202.,-216.,Ivory);
                    Strip(-216.,-378.,Petrol);
                    Rail(Y, P, Q, true);
                }
            }
            Y.Block({-2695,0,-132},{10,964,264}, Ivory);
            Rail(Y,{-2700,-480,0},{-2700,480,0},true);
            for (double Side : {-1.,1.})
            {
                for (double YPos : {319., 418.})
                {
                    const FVector P(-2671.,Side*YPos,0.);
                    for (double Offset : {-12.,12.})
                    {
                        Y.Tube(P+FVector(0,Offset,0),P+FVector(0,Offset,16.),5.5,Steel);
                    }
                    Y.Tube(P+FVector(0,-26.,15.),P+FVector(0,26.,15.),4.1,Steel,12,true);
                }
                for (double X : {-2340.,-1750.,-864.,-274.,314.,954.,1365.})
                {
                    const FVector P(X, Side*673., 109.);
                    Y.Tube(P,P+FVector(-4,Side*39.,-44.),1.4,Twill,7);
                    Y.Lathe(P+FVector(-4.,Side*39.,-118.),{{0,0},{13,4},{17,15},{17,60},{13,70},{0,76}},Ivory);
                    Y.Tube(P+FVector(-4,Side*39.,-63.),P+FVector(-4,Side*39.,-57.),17.68,Midnight);
                }
            }
            LayTeak(Y,false);
            Y.Flush(TEXT("NadineHullAndRails"));

            // Cornice and shadow gaps at deck level echo the long, low superstructure.
            Y.Soft({150.,0.,293.5},{2160.,910.,15.},Vanilla,23.,2.2);
            Y.Soft({150.,0.,301.},{2164.,914.,3.},Bronze,22.,.8);
            Y.Soft({150.,0.,305.9},{2160.,910.,7.7},Coal,21.,1.7);
            LayTeak(Y,true);
            Rail(Y, {-930,-455,310}, {1230,-455,310}, false);
            Rail(Y, {-930,455,310}, {1230,455,310}, false);
            Rail(Y, {-930,-455,310}, {-930,276,310}, false);
            Rail(Y, {-930,414,310}, {-930,455,310}, false);
            Rail(Y, {1230,455,310}, {1230,-276,310}, false);
            Rail(Y, {1230,-414,310}, {1230,-455,310}, false);
            Y.Flush(TEXT("NadineUpperDeck"));
        }

        void Stair(FYard& Y, const Structure::FStair& Stairway)
        {
            Y.Yaw(Stairway.Foot, Stairway.Direction > 0 ? 0 : 180, [&]
            {
                constexpr int32 Steps = 18;
                constexpr double Run = 520./Steps;
                constexpr double Rise = 310./Steps;
                for (int32 I = 0; I < Steps; ++I)
                {
                    const double X = Run*(I+.5);
                    const double Z = Rise*(I+.5);
                    Y.Block({X,0,(Z-3.)*.5},{Run+.06,128.,Z-3.},Ivory);
                    Y.Block({X-1.,0,Z-1.5},{Run+2.5,130.,3.},Oak);
                    Y.Block({X-Run*.5-1.6,0,Z-.53},{2.,130.,1.06},Bronze);
                    Y.Block({X-Run*.5-2.3,0,Z-2.45},{.54,130.,1.6},Walnut);
                    if (I%2)
                    {
                        for (double Side : {-51.,51.})
                        {
                            Y.Block({X-Run*.5-.45,Side,Z-9.75},{1.,14.,3.},Amber);
                        }
                    }
                }
                for (double Side : {-69.,69.})
                {
                    const FVector Foot(0,Side,0), Top(520.,Side,310.);
                    for (double H : {2.,8.,54.,103.,107.})
                    {
                        Y.Tube(Foot+FVector(0,0,H),Top+FVector(0,0,H),H==54. ? 1.8 : 3.45,
                               H==107. ? Walnut : Steel,10,true);
                    }
                    for (int32 I = 0; I <= 5; ++I)
                    {
                        const FVector Base = FMath::Lerp(Foot,Top,I*.2);
                        Y.Tube(Base,Base+FVector(0,0,106),2.55,Steel);
                        Y.Ovoid(Base+FVector(0,0,107),{4.8,4.8,4.8},Bronze,10);
                    }
                    // A skirt follows the rail rather than projecting above the step noses.
                    Y.Panel(Foot-FVector(0,0,2),Top-FVector(0,0,2),FVector(520.,Side,0),FVector(0.,Side,-3.),Vanilla);
                }
            });
        }

        void Wall(FYard& Y, const Structure::FWall& W)
        {
            using E = Structure::FWall::EFace;
            const bool bAcross = W.Size.X < W.Size.Y;
            const double L = FMath::Max(W.Size.X, W.Size.Y);
            const double D = FMath::Min(W.Size.X, W.Size.Y);
            const double H = W.Size.Z;
            // Local +Y faces the outside of an exterior wall.
            const double Turn = bAcross ? (W.Center.X < 0 ? 90. : -90.) : (W.Center.Y > 0 ? 0. : 180.);
            Y.Yaw(W.Center-FVector(0,0,H*.5),Turn,[&]
            {
                const bool bGlass = W.Face == E::Window || W.Face == E::Bridge;
                const double Sill = W.Face == E::Bridge ? 96. : 89.;
                const double Top = W.Face == E::Bridge ? 216. : 222.;
                if (bGlass)
                {
                    Y.Block({0,0,Sill*.5},{L,D,Sill},Ivory);
                    Y.Block({0,0,(H+Top)*.5},{L,D,H-Top},Ivory);
                    Y.Block({0,-D*.5-.7,Sill*.48},{L,1.5,Sill*.96}, Walnut);
                    Y.Panel({-L*.5,0,Sill},{L*.5,0,Sill},{L*.5,0,Top},{-L*.5,0,Top},Glazing);
                    for (double Z : {Sill,Top})
                    {
                        Y.Block({0,0,Z},{L,D+4.,7.},Midnight);
                        Y.Block({0,0,Z-3.},{L,D+6.,1.42},Bronze);
                    }
                    Y.Block({0,-D*.5-4.,Sill+1.},{L,10.,4.5},Oak);
                    const int32 Panes = FMath::Max(1,FMath::RoundToInt(L/163.));
                    for (int32 I=0; I <= Panes; ++I)
                    {
                        const double X = (double(I)/Panes-.5)*(L-8.);
                        Y.Block({X,0,(Sill+Top)*.5},{8.,D+1.,Top-Sill},Midnight);
                        Y.Block({X,0,(Sill+Top)*.5},{4.,D+2.,Top-Sill},Steel);
                        if (I < Panes && W.Face == E::Window && W.Center.X < 0)
                        {
                            // Gathered silk at the mullions keeps the central view clear.
                            for (int32 Fold = 0; Fold < 4; ++Fold)
                            {
                                const double F = X+4.+5.3*Fold;
                                const double Gap = -D*.5-13.-(Fold%2)*3.;
                                Y.Panel({F,Gap,47.},{F+6.2,Gap+2.,47.},{F+9.3,Gap+2.,239.},{F,Gap,239.},
                                        Linen.Shade(.79f+.18f*(Fold%2)));
                            }
                            Y.Block({X+13.,-D*.5-15.,118.},{25.,5.,6.5},Bronze);
                        }
                    }
                }
                else
                {
                    const bool bFace = FMath::Abs(W.Center.X)>910. || FMath::Abs(W.Center.Y)>400.;
                    Y.Block({0,0,H*.5},{L,D,H}, bFace || W.Face == E::Transit ? Ivory : Walnut);
                    if (W.Face == E::Transit)
                    {
                        Y.Block({0,0,2.7},{L,D+1.1,4.5},Walnut);
                        Y.Block({0,0,5.8},{L,D+1.5,1.4},Bronze);
                        Y.Block({0,0,-.2},{L*.7,5.,1.1},Amber);
                        return;
                    }
                    const int32 Panels = FMath::Max(1,FMath::RoundToInt(L/82.));
                    for (int32 I = 0; I <= Panels; ++I)
                    {
                        const double X = (double(I)/Panels-.5)*(L-2.2);
                        Y.Block({X,0,H*.5},{1.1,D+.7,H-.5},bFace?Vanilla:Rosewood);
                    }
                    for (double Z : {13.,95.,H-21.})
                    {
                        Y.Block({0,0,Z},{L,D+2.,6.3},bFace?Midnight:Rosewood);
                        Y.Block({0,0,Z-.5},{L,D+2.4,1.25},Bronze);
                    }
                }
                Y.Block({0,0,4.9},{L,D+3.,9.8},Rosewood);
                Y.Block({0,0,10.1},{L,D+3.3,1.81},Bronze);
                Y.Block({0,0,H-5.5},{L,D+5.,11.},Ivory);
                Y.Block({0,0,H-11.5},{L,D+5.4,1.5},Bronze);
            });
        }

        void Directions(FYard& Y)
        {
            Y.Nameplate({-941,0,260},180,239,35,TEXT("N A D I N E"));
            Y.Nameplate({-918,0,260},0,216,28,TEXT("SUNSET  BAR"));
            Y.Nameplate({-941,-271,165},180,203,33,TEXT("GRAND  SALON"));
            Y.Nameplate({-941,-271,129},180,165,20,TEXT("DINNER   /   20.30"));
            Y.Nameplate({1241,0,258},0,199,29,TEXT("GRAND  SALON"));
            Y.Nameplate({1219,0,258},180,181,30,TEXT("PRIVATE  BOW"));
            Y.Nameplate({-918,190,172},0,63,12,TEXT("LIGHTS"));
            for (double Sign : {-1.,1.})
            {
                Y.Nameplate({-51,Sign*430,253},Sign*90.,129,21,TEXT("SALON"));
                Y.Nameplate({-51,Sign*410,253},-Sign*90.,117,19,Sign<0?TEXT("PORT"):TEXT("STARBOARD"));
            }
            Y.Nameplate({268,-120,251},90,150,24,TEXT("GALLEY"));
            Y.Nameplate({1015,-120,251},90,139,22,TEXT("SERVICE"));
            Y.Nameplate({235,120,251},-90,112,21,TEXT("CABIN  01"));
            Y.Nameplate({602,120,251},-90,112,21,TEXT("CABIN  02"));
            Y.Nameplate({1034,120,251},-90,112,21,TEXT("POWDER"));
            Y.Nameplate({310,0,549},180,137,20,TEXT("BRIDGE"));
        }
    }

    void Architecture(FYard& Y)
    {
        Hull(Y);
        for (const Structure::FStair& Steps : Structure::Stairs) Stair(Y,Steps);
        Y.Flush(TEXT("NadineStaircases"));
        for (const Structure::FWall& W : Structure::Bulkheads()) Wall(Y,W);
        Y.Soft({672.,0.,576.},{772.,503.,20.}, Ivory, 29., 3.);
        Y.Soft({672.,0.,578.},{773.,504.,3.}, Bronze, 29., .8);
        Directions(Y);
        Y.Flush(TEXT("NadineSuperstructure"));
    }
}
