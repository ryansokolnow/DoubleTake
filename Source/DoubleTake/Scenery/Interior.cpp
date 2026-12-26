#include "Scenery/Dressing.h"

namespace Nadine::Art
{
    namespace
    {
        using namespace Ink;

        void Rug(FYard& Y, FVector Center, FVector2D Size, FMix Body)
        {
            Y.Face(Center, {Size.X*.5,0,0}, {0,Size.Y*.5,0}, Body);
            for (double Sign : {-1.,1.})
            {
                for (double Gap : {7.,14.})
                {
                    Y.Face(Center+FVector((Size.X*.5-Gap)*Sign,0,.08),
                        {1.2,0,0}, {0,Size.Y*.5-Gap,0},Twill);
                    Y.Face(Center+FVector(0,(Size.Y*.5-Gap)*Sign,.08),
                        {Size.X*.5-Gap,0,0}, {0,1.2,0},Twill);
                }
                for (int32 J=1; J<62; ++J)
                {
                    const double X=(J/62.-.5)*(Size.X-41.);
                    Y.Face(Center+FVector(X,(Size.Y*.5-23.)*Sign,.08),{1.5,0,0},{0,2.3,0},Twill);
                }
            }
        }

        void Pendant(FYard& Y, FVector Ceiling, double Radius, double Drop)
        {
            Y.Lathe(Ceiling,{{0,-5},{Radius*.17,-4.4},{Radius*.19,-1.},{Radius*.17,0}},Bronze,12);
            const int32 Items=Radius > 36 ? 14 : 8;
            for (int32 I=0;I<Items;++I)
            {
                Y.Yaw(Ceiling,I*360./Items,[&]
                {
                    const double H=-Drop + (I%2 ? 6. : 0.);
                    const FVector Pos(Radius,0,H);
                    const FVector Next=FRotator(0,360./Items,0).RotateVector({Radius,0,-Drop});
                    if (I%2==0) Y.Tube({0.,0.,0.},Pos+FVector(0,0,9.),.61,Bronze,5);
                    Y.Tube({Radius,0,-Drop},Next,1.13,Bronze,7);
                    Y.Lathe(Pos,{{.4,-9.},{3.,-7.},{3.46,-2.1},{3.46,8.1},{1.5,9.},{0,9.}},Amber,7);
                    Y.Tube(Pos+FVector(0,0,6.),Pos+FVector(0,0,9.),3.74,Bronze,7);
                    Y.Ovoid(Pos-FVector(0,0,10.84),{1.8,1.8,4.7},Crystal,7);
                });
            }
        }

        void CeilingLight(FYard& Y, FVector Ceiling, double Radius)
        {
            Y.Lathe(Ceiling, {{0,-3.},{Radius,-3.},{Radius+1.,-1.3},{Radius+1.,.1}}, Bronze,14);
            Y.Ring(Ceiling-FVector(0,0,3.15),Radius-.84,0,Amber,14);
        }

        // A small original three-color gouache, built directly as layers on the framed panel.
        void Painting(FYard& Y, FVector P, double Yaw, double Width, int32 Variation)
        {
            Y.Yaw(P,Yaw,[&]
            {
                Y.Block({0,0,0},{4.,Width,Width*.654},Bronze);
                Y.Block({2.2,0,0},{2.,Width-2.,Width*.654-2.},Rosewood);
                Y.Block({3.3,0,0},{1.,Width-6.,Width*.654-6.},Twill);
                const double H = Width*.22, W = Width*.387;
                Y.Face({3.91,0,0},{0,W,0},{0,0,H},Variation%2 ? FMix(0x7AABA1) : FMix(0xDED5AE));
                Y.At({4.03,W*.4,H*.35},FRotator(-90,0,0),[&]
                {
                    Y.Ring({},H*.42,0,Variation%2?FMix(0xF9CE7F):FMix(0xCE6133),24);
                });
                for (int32 K=0; K<3; ++K)
                {
                    const double X = 4.13 + K*.105;
                    const FMix Colors[] = {0x9C5131,0x377677,0x193D52};
                    auto Hill = [&](double U)
                    {
                        return H*(.11-K*.31+.16*FMath::Sin(8.*U+K+Variation)+.125*FMath::Sin(15.*U-K));
                    };
                    for (int32 I=0; I<28; ++I)
                    {
                        const double A = I/28., B = (I+1)/28.;
                        const double L = (2.*A-1.)*W, R = (2.*B-1.)*W;
                        Y.Panel({X,L,-H},{X,R,-H},{X,R,Hill(B)},{X,L,Hill(A)},Colors[K]);
                    }
                }
                Y.Panel({4.6,-W*.5,-H*.46},{4.6,-W*.16,-H*.46},{4.6,-W*.49,H*.61},{4.6,-W*.5,H*.59},Ivory);
                Y.Block({4.79,-W*.345,-H*.51},{.32,W*.46,H*.087},Midnight);
            });
        }

        void Reception(FYard& Y)
        {
            Console(Y,{-882.,-263.,0.},-90.,{230.,77.,103.},Walnut,Vein);
            Y.Nameplate({-918.,-263.,174.},0.,184.,26.,TEXT("MANIFEST"));
            Y.Nameplate({-918.,-263.,147.},0.,153.,13.,TEXT("PURSER'S  OFFICE"));
            const FVector Lamp(-894.,-186.,103.);
            Y.Lathe(Lamp,{{0,0},{11,0},{11,3},{6.2,5},{2.14,7.2},{1.6,33.}},Bronze,12);
            Y.Lathe(Lamp,{{15.,29.},{10.6,46.},{0,47.}},Amber,17);
            Y.Tube(Lamp+FVector(0,0,44.82),Lamp+FVector(0,0,46.19),11.12,Bronze,15);
            Papers(Y,{-900.,-314.,103.1},-75.,5);
            Y.Soft({-891.,-259.,104.7},{24.,42.,3.2},Blue,2.,.7);
            Y.Block({-890.,-258.,106.6},{22.,31.,.47},Ivory);
            Y.Tube({-876.,-220.,104.},{-873.,-206.,104.},.83,Bronze,6,true);
        }

        void Lounge(FYard& Y)
        {
            Rug(Y,{-452.,-233.,.23},{705.,320.},Marine);
            Y.Soft({-448.,-365.,16.8},{513.,91.,33.6},Walnut,18.,3.);
            Y.Soft({-448.,-365.,10.2},{514.,92.,2.7},Bronze,18.,.71);
            for (int32 I=-2; I<=2; ++I)
            {
                const double X = -448.+I*96.;
                Cushion(Y,{X,-357.,39.}, {94.8,76.2,18.},Twill);
                Y.At({X,-396.,65.},FRotator(0,0,79.),[&]
                {
                    Cushion(Y,{}, {95.,53.,18.},Twill);
                });
                if (I == 0 || I == 1) continue;
                Y.At({X,-372.,66.}, FRotator(I*9.,I*7.,62.), [&]
                {
                    Cushion(Y,{}, {49.,44.,17.}, I == -1 ? Coral : Blue);
                    Y.Block({0,0,8.56}, {40.,2.,.2},Twill);
                });
            }
            for (double X : {-695.,-201.})
            {
                Y.Soft({X,-369.,44.},{19.,85.,47.},Leather,8.,5.);
                Y.Soft({X,-365.,65.},{21.,87.,8.},Twill,8.,2.);
            }
            // Bullnose marble and trestles leave the underside of the table visible at knee height.
            for (double X : {-526.,-370.})
            {
                Y.Soft({X,-182.,24.},{19.,58.,48.},Walnut,7.,1.);
                Y.Soft({X,-182.,6.},{21.,60.,5.},Bronze,7.,1.);
            }
            Y.Soft({-448.,-182.,47.3},{214.,79.,3.9},Bronze,28.,1.);
            Y.Soft({-448.,-182.,51.45},{216.,81.,5.1},Vein,28.,1.4);
            Bouquet(Y,{-490.,-205.,54.},Coral);
            Flute(Y,{-394.,-193.,54.});
            Candle(Y,{-410.,-156.,54.});
            Papers(Y,{-469.,-165.,54.},7.,2);
            Painting(Y,{112.,-274.,169.},180.,179.,0);
            Topiary(Y,{80.,-370.,.1},.87);
        }

        void DiningChair(FYard& Y, FVector P, double Yaw)
        {
            Y.Yaw(P,Yaw,[&]
            {
                for (double X : {-1.,1.})
                {
                    for (double Side : {-1.,1.}) Y.Tube({X*23.,Side*22.,0},{X*19.,Side*18.,44.},2.6,Walnut,7);
                    Y.Tube({X*19.,-18.,41.},{X*22.,-26.,86.},2.31,Bronze);
                }
                Y.Soft({0,0,41.4},{50.,49.,6.},Walnut,6.,1.);
                Cushion(Y,{0,0,46.},{50.,49.,9.5},Marine);
                Y.At({0,-24.,72.},FRotator(0,0,83.),[&]
                {
                    Cushion(Y,{}, {48.,32.,8.},Twill);
                    Y.Block({0,0,4.17},{39.,2.,.5},Marine);
                });
            });
        }

        void Dining(FYard& Y)
        {
            Rug(Y,{-457.,243.,.23},{613.,320.},Blue);
            for (double X : {-559.,-355.})
            {
                Y.Lathe({X,251.,.5},{{0,0},{38,0},{37.,5.},{24.,11.},{10.,19.},{9.,52.},{32.,66.},{0,67.}},Walnut,18);
                Y.Tube({X,251.,7.},{X,251.,12.},26.,Bronze,16);
            }
            Y.Soft({-457.,251.,68.},{361.,127.,6.7},Bronze,41.,2.);
            Y.Soft({-457.,251.,73.9},{366.,132.,6.2},Walnut,42.,2.);
            Y.Soft({-457.,251.,77.24},{335.,32.,.48},Linen,9.,.19);
            for (int32 I=-2;I<=2;++I)
            {
                const double X = -457.+I*67.;
                DiningChair(Y,{X,349.,0.},180.);
                PlaceSetting(Y,{X,286.,77.},180.);
            }
            DiningChair(Y,{-690.,251.,0.},-90.);
            DiningChair(Y,{-224.,251.,0.},90.);
            PlaceSetting(Y,{-607.,251.,77.5},-90.);
            PlaceSetting(Y,{-307.,251.,77.5},90.);
            PlaceSetting(Y,{-540.,214.,77.},0.);
            for (double X : {-482.,-366.}) Candle(Y,{X,251.,77.52});
            Bouquet(Y,{-433.,251.,77.52},Coral);
            Bottle(Y,{-581.,222.,77.},0);
            Flute(Y,{-597.,222.,77.});
            Bottle(Y,{-394.,219.,77.},1);
            Y.Nameplate({-457.,183.,65.},-90.,144.,16.,TEXT("TABLE  ONE"));
            Painting(Y,{112.,272.,169.},180.,183.,1);
            Painting(Y,{-920.,307.,160.},0.,145.,2);
            Topiary(Y,{67.,369.,.1},1.07);
        }

        void Cooker(FYard& Y)
        {
            Y.Soft({216.,-379.,95.1},{113.,52.,2.2},Coal,6.,.87);
            for (double X : {185.,222.,253.})
            {
                Y.Ring({X,-376.,96.3},13.,10.8,Steel,16);
                Y.Ring({X,-376.,96.4},7.8,6.,Steel,14);
            }
            Y.Lathe({188.,-376.,96.6},{{0,0},{12.,0},{14.,2.},{14.,20.},{15.,20.},{12.,23.},{3.,25.},{0.,25.}},Steel);
            Y.Tube({188.,-376.,121.5},{188.,-376.,124.},3.3,Coal,9,true);
            Y.Lathe({253.,-375.,96.6},{{0,0},{9.,0},{12.,2.},{13.,6.},{11.,6.},{0,3.}},Coal);
            Y.Tube({253.,-365.,100.},{253.,-337.,104.},1.67,Walnut,8,true);
            Y.Soft({216.,-375.,202.},{132.,69.,11.},Steel,5.4,2.);
            Y.Soft({216.,-391.,247.},{85.,35.,80.},Steel,6.,1.);
            Y.Block({216.,-361.,196.},{75.,6.,.61},Amber);
        }

        void Faucet(FYard& Y, FVector Base)
        {
            Y.Tube(Base,Base+FVector(0,0,22.),1.78,Steel);
            FVector P=Base+FVector(0,0,22.);
            for (int32 I=1;I<=10;++I)
            {
                const double A=I*PI/10.;
                const FVector Next=Base+FVector(0.,9.*(1-FMath::Cos(A)),22.+9.*FMath::Sin(A));
                Y.Tube(P,Next,1.81,Steel);
                P=Next;
            }
            Y.Tube(P,P-FVector(0,0,4.),2.4,Steel,10,true);
            for (double X : {-9.,9.})
            {
                Y.Tube(Base+FVector(X,0,0),Base+FVector(X,0,6.),2.68,Steel,10,true);
                Y.Tube(Base+FVector(X-3.1,0,6.),Base+FVector(X+3.1,0,6.),1.26,Bronze,8,true);
            }
        }

        void Galley(FYard& Y)
        {
            // Inset steel line and contrasting checker floor.
            for (int32 I = 0; I < 29; ++I)
            {
                for (int32 J=0; J<7;++J)
                {
                    Y.Face({150.+I*37.5,-388.+J*38.,.14},{18.48,0,0},{0,18.69,0},(I+J)%2 ? Vein : Slate);
                }
            }
            Y.Soft({477.,-377.,44.},{689.,70.,88.},Steel,6.,1.);
            Y.Soft({477.,-377.,90.9},{689.,70.,6.2},Vein,7.,1.2);
            for (int32 I=0; I<10;++I)
            {
                const double X=169.+I*68.5;
                Y.Soft({X,-341.,47.},{66.8,4.,73.},Ivory,1.8,.73);
                Y.Tube({X-12.,-335.,72.},{X+12.,-335.,72.},1.21,Steel,8,true);
                for (double Side : {-1.,1.})
                {
                    Y.Block({X+Side*10.,-337.,72.},{1.84,4.4,2.},Steel);
                }
            }
            Cooker(Y);
            Y.Soft({548.,-376.,95.},{67.,45.,2.},Steel,11.,.82);
            Y.Soft({548.,-376.,96.13},{58.,37.,.66},Coal,9.,.3);
            Y.Soft({548.,-376.,96.48},{51.,31.,.23},0x406269,7.,.11);
            Faucet(Y,{548.,-404.,94.});
            // Brass pot rail carries a set of ladles and saucepan lids.
            Y.Tube({346.,-401.,181.},{812.,-401.,181.},1.41,Bronze);
            for (int32 I=0; I<8; ++I)
            {
                const double X=385.+I*32.;
                const double Z=136.+(I%3)*4.;
                Y.Tube({X,-398.,Z},{X,-399.,181.},1.08,Steel);
                Y.Ovoid({X,-397.,Z},{6.78,2.54,9.23}, I%2? Bronze:Steel,9);
            }
            Y.Block({576.,-395.,208.},{466.,36.,3.8},Steel);
            Y.Block({576.,-380.,205.},{452.,3.,2.3},Amber);
            for (int32 I=0; I<12; ++I)
            {
                const double X=380.+I*33.;
                Y.Tube({X,-392.,210.},{X,-392.,232.},9.,Ivory,9,true);
                Y.Tube({X,-392.,230.},{X,-392.,234.},9.55,Walnut,9,true);
                Y.Block({X,-383.,218.},{10.,1.,7.},I%2?Petrol:Bronze);
            }
            Y.Soft({389.,-374.,95.5},{72.,37.,3.},Oak,3.,.76);
            for (int32 I=0;I<6;++I)
            {
                Y.Ovoid({374.+I*6.,-375.+I%3*9.,100.},{4.2,4.2,4.},I%3?FMix(0xC73721):FMix(0xABC444),8);
            }
            Y.Nameplate({652.,-139.,152.},-90.,179.,21.,TEXT("GALLEY  /  PREP"));
            Y.Nameplate({643.,-120.,163.},90.,215.,24.,TEXT("PRIVATE  BOW   >"));
            for (double X : {238.,602.,978.}) CeilingLight(Y,{X,-270.,286.},18.);
        }

        void Cabin(FYard& Y, double X, FMix Accent)
        {
            // Two different colorways over a varnished storage plinth.
            Rug(Y,{X-75.,277.,.2},{309.,241.},Accent);
            Y.Soft({X,313.,15.},{148.,194.,30.},Walnut,12.,3.);
            Y.Soft({X,313.,9.},{149.,195.,2.8},Bronze,12.,1.);
            Cushion(Y,{X,313.,42.},{149.,196.,29.},Linen);
            Y.Soft({X,404.,63.},{152.,11.,110.},Leather,5.,1.);
            for (double Side : {-1.,1.})
            {
                Y.At({X+Side*32.,365.,65.},FRotator(0,Side*5.,16.),[&]
                {
                    Cushion(Y,{}, {64.,43.,21.},Twill);
                });
            }
            Y.Soft({X,272.,58.},{150.,90.,5.},Accent,9.,2.);
            for (double Z : {249.,258.,304.}) Y.Block({X,Z,60.59},{142.,1.64,.23},Twill);
            Y.At({X-26.,308.,64.},FRotator(0.,16.,0.),[&]
            {
                Y.Soft({}, {18.,25.,4.},Rosewood,1.6,.71);
                Y.Block({0,0,2.14},{16.,1.1,.31},Bronze);
            });
            Painting(Y,{X,139.,154.},90.,114.,X<500.?3:4);
            CeilingLight(Y,{X-74.,272.,286.},16.);
            Y.Lathe({X+88.,368.,0.},{{0,0},{12.,0},{9.,4.},{1.6,8.},{1.6,143.}},Bronze,8);
            Y.Lathe({X+88.,368.,0.},{{15.,119.},{12.,145.},{0.,145.}},Amber,13);
        }

        void Bath(FYard& Y)
        {
            Y.Face({1044.,276.,.26},{174.,0,0},{0,133.,0},Vein);
            Console(Y,{969.,379.,0.},180.,{180.,66.,94.},Petrol,Vein);
            Y.Lathe({966.,369.,94.},{{0,0},{16.,0},{20.,4.},{24.,16.},{21.,16.},{20.,10.},{0,4.}},Porcelain,20);
            Y.Ring({966.,369.,98.32},3.,0.,Steel,12);
            Y.Yaw({966.,398.,94.},180.,[&]{ Faucet(Y,{}); });
            for (double X : {913.,1043.})
            {
                Y.Tube({X,404.,124.},{X,404.,195.},2.77,Bronze);
                Y.Tube({X,401.,128.},{X,401.,191.},2.28,Amber);
            }
            // Glass shower stall with a chrome rose, hand shower and a teak slatted grate.
            Y.Soft({1143.,313.,4.},{128.,194.,8.},Ivory,7.,2.);
            for (int32 I=0; I<13;++I) Y.Block({1143.,232.+I*13.,8.9},{104.,11.,2.},Oak);
            Y.Block({1217.,313.,107.},{6.,194.,214.},Vein);
            Y.Panel({1081.,218.,8.},{1081.,410.,8.},{1081.,410.,214.},{1081.,218.,214.},Crystal);
            Y.Panel({1211.,218.,8.},{1081.,218.,8.},{1081.,218.,214.},{1211.,218.,214.},Crystal);
            for (double Edge : {218.,408.}) Y.Tube({1081.,Edge,0.},{1081.,Edge,214.},2.1,Steel);
            Y.Tube({1081.,218.,214.},{1081.,408.,214.},2.1,Steel);
            Y.Tube({1081.,218.,214.},{1217.,218.,214.},2.1,Steel);
            Y.Tube({1208.,302.,104.},{1208.,302.,211.},1.57,Steel);
            Y.Tube({1208.,302.,211.},{1157.,302.,211.},1.57,Steel);
            Y.Tube({1157.,302.,207.},{1157.,302.,212.},14.,Steel,13,true);
            Y.Tube({1079.,255.,87.},{1079.,255.,124.},1.89,Bronze,8,true);
            Y.Soft({887.,251.,39.},{16.,44.,78.},Porcelain,7.,3.);
            Y.Lathe({915.,251.,0.},{{0,0},{19.,0},{16.,14.},{23.,38.},{24.,44.},{0,45.}},Ivory,17);
            Y.Soft({917.,251.,46.},{57.,46.,5.1},Porcelain,21.,1.51);
            CeilingLight(Y,{958.,267.,286.},12.5);
        }
    }

    void Saloon(FYard& Y)
    {
        Reception(Y);
        Lounge(Y);
        Pendant(Y,{-448.,-197.,286.},32.,54.);
        Y.Flush(TEXT("NadineSaloon"));
        Dining(Y);
        Pendant(Y,{-457.,251.,286.},48.,62.);
        for (double X : {-823.,-491.,-204.,45.}) CeilingLight(Y,{X,0,286.},11.);
        Y.Flush(TEXT("NadineDining"));
    }

    void LowerCabins(FYard& Y)
    {
        Galley(Y);
        Y.Flush(TEXT("NadineGalley"));
        Cabin(Y,380.,Marine);
        Cabin(Y,747.,Coral);
        Bath(Y);
        for (double X : {211.,418.,656.,878.,1114.}) CeilingLight(Y,{X,0,286.},9.);
        for (double Sign : {-1.,1.})
        {
            Y.Block({677.,78.*Sign,.26},{1087.,5.,.47},Walnut);
            Y.Block({677.,82.*Sign,.27},{1087.,1.57,.48},Bronze);
        }
        Y.Flush(TEXT("NadineCabinDeck"));
    }
}
