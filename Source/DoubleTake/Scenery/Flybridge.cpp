#include "Scenery/Dressing.h"

namespace Nadine::Art
{
    namespace
    {
        using namespace Ink;

        void Pad(FYard& Y)
        {
            // A softly weathered, flush landing circle. The perimeter is free for parties.
            Y.Yaw({-458.,0.,310.19},0.,[&]
            {
                Y.Ring({},373.,0.,FMix(0x355D60,ECoat::Velvet),86);
                Y.Ring({0,0,.16},369.,363.,Ivory,86);
                Y.Ring({0,0,.17},270.,257.,0xF4BD50,78);
                for (int32 I=0; I<24; ++I)
                {
                    Y.Yaw({},I*15.,[&]
                    {
                        Y.Face({337.,0,.22},{16.,0,0},{0,2.4,0},Ivory);
                        if (I%2==0)
                        {
                            Y.Lathe({355.,0,.19},{{0,0},{6.1,0},{5.8,1.1},{3.8,1.64},{0,1.64}},Steel,10);
                            Y.Ring({355.,0,1.94},3.53,0.,I%6?FMix(0x27EBC1,ECoat::Bulb):Amber,9);
                        }
                    });
                }
                for (double Side : {-1.,1.})
                {
                    Y.Face({0,Side*85.,.22},{148.,0,0},{0,21.,0},Ivory);
                    for (double X : {-192.,192.})
                    {
                        Y.Ring({X,183.*Side,.27},10.,0.,Coal,14);
                        Y.Ring({X,183.*Side,.37},10.,8.,Steel,14);
                        Y.Block({X,183.*Side,.84},{15.,2.7,1.43},Steel);
                    }
                }
                Y.Face({0,0,.23},{23.,0,0},{0,64.,0},Ivory);
            });
        }

        void Sunpad(FYard& Y, double Side)
        {
            Y.Yaw({91.,Side*184.,310.},0.,[&]
            {
                Y.Soft({0,0,10.},{182.,80.,20.},Ivory,12.,3.4);
                Y.Soft({0,0,16.},{182.3,80.3,2.3},Bronze,12.,.6);
                Cushion(Y,{-26.,0,25.},{128.,78.,14.},Twill);
                Y.At({62.,0.,36.},FRotator(28.,0.,0.),[&]
                {
                    Cushion(Y,{}, {59.,78.,14.},Twill);
                    Cushion(Y,{7.,0.,11.},{23.,63.,8.},Marine);
                });
                // A monogrammed terry towel folded over the foot.
                Y.Soft({-58.,0,33.6},{39.,81.,3.6},Side<0?Blue:Coral,2.1,.72);
                for (double Edge : {-1.,1.})
                {
                    Y.Block({-58.,Edge*40.,24.6},{39.,2.3,18.},Side<0?Blue:Coral);
                    for (int32 J=0;J<16;++J)
                    {
                        Y.Block({-76.2+J*2.5, Edge*40.,14.32},{1.4,1.7,6.2},Linen);
                    }
                    for (int32 J=0;J<3;++J)
                    {
                        Y.Block({-58.+Edge*(9.+J*3.1),0,35.52},{1.55,78.,.23},Twill);
                    }
                }
            });
        }

        void Wheel(FYard& Y)
        {
            Y.At({894.,-84.,439.},FRotator(90.,0.,0.),[&]
            {
                Y.Tube({0,0,-37.},{0,0,2.},7.,Steel,12,true);
                Y.Lathe({},{{0,-4.},{11.,-4.},{12.,0.},{10.,5.},{8.,8.},{0,8.}},Bronze,18);
                Y.Ring({0,0,8.1},7.45,0.,Midnight,18);
                Compass(Y,{0,0,8.21},6.1,Bronze,Gilt);
                constexpr int32 Segments = 48;
                for (int32 I=0; I<Segments; ++I)
                {
                    const double Turn = 360.*I/Segments;
                    Y.Yaw({},Turn,[&]
                    {
                        const FVector Next = FRotator(0,360./Segments,0).RotateVector({31.,0,0});
                        Y.Tube({31.,0,0},Next,2.75,Walnut,8);
                        if (I%6==0)
                        {
                            Y.Tube({7.,0,0},{34.,0,0},1.68,Bronze,8,true);
                            Y.Tube({31.,0,0},{39.,0,0},2.8,Walnut,8,true);
                            Y.Ovoid({40.,0,0},{3.82,2.95,2.95},Bronze,8);
                        }
                    });
                }
            });
        }

        void Gauge(FYard& Y, FVector Center, double Radius, double Needle)
        {
            Y.At(Center,FRotator(105.,0,0.),[&]
            {
                Y.Tube({0,0,-2.},{0,0,1.},Radius,Bronze,19);
                Y.Ring({0,0,1.},Radius,Radius*.91,Steel,20);
                Y.Ring({0,0,1.1},Radius*.91,0.,Ivory,20);
                for (int32 I=0; I<13; ++I)
                {
                    Y.Yaw({}, -132.+22.*I, [&]
                    {
                        const double L = Radius*(I%3 ? .036 : .075);
                        Y.Face({Radius*.76,0,1.23},{L,0,0},{0,.24,0},I<10?Midnight:Coral);
                    });
                }
                Y.Yaw({},Needle,[&]
                {
                    Y.Block({Radius*.27,0,1.33},{Radius*.86,.59,.35},0xBF4527);
                });
                Y.Ring({0,0,1.61},1.1,0.,Midnight,9);
            });
        }

        void Instruments(FYard& Y)
        {
            Console(Y,{951.,0,310.},90.,{393.,99.,98.},Walnut,Slate);
            Y.Soft({982.,0.,431.},{29.,390.,48.},Coal,9.,3.);
            Y.Soft({982.,0.,457.},{36.,396.,5.6},Walnut,9.,2.);
            for (int32 I=0; I<6; ++I)
            {
                Gauge(Y,{965.,-166.+I*26.,437.},10.9,-83.+I*25.);
            }
            Y.Nameplate({966.,0,451.},180.,81.,11.,TEXT("M.Y.  NADINE"));
            for (int32 I=0;I<5;++I)
            {
                for (int32 J=0;J<3;++J)
                {
                    const double Dist = -24.+I*12.;
                    Y.Block({967.,Dist,419.+J*7.8},{3.,8.,4.},I==2?FMix(0x87DBC4,ECoat::Light):Midnight);
                }
            }
            Y.At({963.,121.,436.},FRotator(90.,0,0.),[&]
            {
                Y.Block({0,0,-1.},{41.,44.,6.},Midnight);
                Y.Ring({0,0,2.27},18.1,0.,0x163D39,22);
                for (double R : {5.,10.,15.}) Y.Ring({0,0,2.51},R,R-.41,FMix(0x52DCAF,ECoat::Light),24);
                Y.Face({0,0,2.53},{16.,0,0},{0,.19,0},Marine);
                Y.Face({0,0,2.53},{.19,0,0},{0,16.,0},Marine);
                Y.Yaw({0,0,2.61},54.,[&]
                {
                    Y.Face({8.,0,0},{8.,0,0},{0,.26,0},FMix(0x50F7B4,ECoat::Light));
                });
                Y.Ring({-5.,6.,2.72},1.4,0.,Glow,7);
                Y.Ring({11.,7.,2.72},.94,0.,Glow,7);
            });
            for (double Offset : {62.,77.})
            {
                Y.Soft({926.,Offset,411.},{32.,12.,6.},Coal,5.,1.8);
                Y.Tube({922.,Offset,414.},{939.,Offset,435.},1.81,Steel);
                Y.Ovoid({939.,Offset,435.},{4.3,4.7,4.3},Offset<70 ? FMix(0xC63829) : Rubber,10);
            }
            Papers(Y,{934.,166.,408.},-82.,3);
            Wheel(Y);
            Y.Nameplate({901.,-84.,373.},180.,118.,17.,TEXT("PORTO CERVO"));
            for (double X : {438.,667.,903.})
            {
                Y.Tube({X,0,562.},{X,0,566.},13.,Bronze,12);
                Y.Ring({X,0,561.9},12.,0.,Amber,12);
            }
            Y.Face({606.,0.,310.27},{266.,0,0},{0,197.,0},Blue);
            Y.Face({606.,0.,310.42},{248.,0,0},{0,184.,0},Twill);
            Y.Face({606.,0.,310.58},{243.,0,0},{0,179.,0},Marine);
            Compass(Y,{576.,0.,310.84},117.,Blue,Twill);
        }

        void Mast(FYard& Y)
        {
            // Stacked radomes, sweep antenna and a swallowtail burgee, visible on the approach.
            for (double Side : {-1.,1.})
            {
                Y.Tube({704.,Side*194.,585.},{569.,Side*119.,746.},12.,Ivory,10);
                Y.Tube({576.,Side*193.,585.},{569.,Side*119.,746.},8.,Ivory,10);
                Y.Tube({902.,Side*194.,585.},{902.,Side*194.,608.},7.,Coal,8);
                Y.Ovoid({902.,Side*194.,611.},{9.,9.,12.},FMix(Side<0?0xFF4140:0x42FE89,ECoat::Light),10);
                Y.Lathe({809.,Side*116.,586.},{{0,0},{29.,0},{24.,13.},{21.,29.},{37.,32.},
                    {38.,64.},{36.,79.},{27.,92.},{16.,97.},{0,100.}},Ivory,17);
                Y.Tube({809.,Side*116.,623.},{809.,Side*116.,626.},38.31,Midnight,17);
                Y.Tube({579.,Side*86.,748.},{584.,Side*95.,882.},1.23,Steel,6);
            }
            Y.Soft({570.,0.,745.},{64.,325.,16.},Ivory,14.,4.);
            Y.Tube({570.,0.,750.},{570.,0.,826.},8.,Ivory,12);
            Y.Tube({570.,0.,815.},{570.,0.,849.},4.,Steel);
            Y.Ovoid({570.,0.,852.},{5.,5.,6.},Glow);
            Y.Tube({570.,-112.,815.},{570.,112.,815.},2.44,Steel);
            Y.Soft({570.,0.,777.},{26.,249.,12.},Vanilla,12.,3.4);
            Y.Tube({346.,0.,585.},{346.,0.,722.},3.2,Walnut);
            Y.Ovoid({346.,0.,724.},{5.,5.,6.},Gilt);
            auto Cloth = [](double U, double V)
            {
                return FVector(346.-102.*U+FMath::Abs(2.*V-1.)*(-12.)*U,
                    12.*U*FMath::Sin(8.*U+V),716.-65.*V-11.*U*U+3.*U*FMath::Sin(U*9.+V));
            };
            for (int32 I=0; I<15; ++I)
            {
                for (int32 J=0; J<3; ++J)
                {
                    const double U=I/15., V=J/3.;
                    Y.Panel(Cloth(U,V), Cloth(U+1./15.,V), Cloth(U+1./15.,V+1./3.), Cloth(U,V+1./3.),
                            J==0?Marine:J==1?Linen:Coral);
                }
            }
        }
    }

    void Flybridge(FYard& Y)
    {
        Pad(Y);
        Sunpad(Y,-1.);
        Sunpad(Y,1.);
        Y.Flush(TEXT("NadineSunTerrace"));
        Instruments(Y);
        Mast(Y);
        Y.Flush(TEXT("NadineBridge"));
    }
}
