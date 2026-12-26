#include "Scenery/Dressing.h"

namespace Nadine::Art
{
    namespace
    {
        using namespace Ink;

        void Admissions(FYard& Y, FVector Base, int32 Lane)
        {
            const bool bVIP = Lane == 0;
            const FMix Face = Lane < 0 ? Petrol : Lane > 0 ? Midnight : FMix(0x633A31);
            const TCHAR* Heading = Lane < 0 ? TEXT("GUEST  LIST") : Lane > 0 ? TEXT("CREW  PASS") : TEXT("PRIVATE  BOW");
            Console(Y, Base, 90., {220,90,102}, Face, Vein);
            Y.Yaw(Base, 90., [&]
            {
                // A lacquered facade with inset brass starburst and turned lamp columns.
                Y.At({0,41.,52.}, FRotator(0,0,90), [&] { Compass(Y,{},28.4,Gilt,Bronze); });
                for (double Side : {-1.,1.})
                {
                    for (int32 I=0; I<5; ++I)
                    {
                        const double X=Side*(39.+I*9.7);
                        Y.Block({X,40.3,52.},{1.15,.92,39.-4.*I},Bronze);
                    }
                    const FVector Column(Side*97.,-20.,102.);
                    Y.Lathe(Column,{{9,0},{9,4},{6.1,6},{5.4,11},{5.4,100},{7,105},{7,114},{0,114}}, Bronze,15);
                    Y.Tube(Column+FVector(0,0,11.),Column+FVector(0,0,60.),5.74,Face,12);
                    Y.Tube(Column+FVector(0,0,64.),Column+FVector(0,0,96.),5.53,Amber,12);
                    Y.Ovoid(Column+FVector(0,0,138.),{8.4,8.4,9.4},Gilt);
                }
                Y.Soft({0,-20.,215.}, {222.,19.,47.}, Bronze,9.,2.);
                Y.Soft({0,-19.,215.}, {217.,23.,42.}, Face,9.,2.);
                Y.Block({0,-6.88,198.}, {180.,1.,.91},Gilt);
                Y.Block({0,-6.88,232.}, {180.,1.,.91},Gilt);
                Y.Plaque({0,-5.75,215.},90.,30.,192.,Heading);
                Y.Plaque({0,-32.3,215.},-90.,24.,183.,bVIP ? TEXT("SALON   /   AFT") : TEXT("GUEST  SERVICES"));
                Y.Soft({0,-20,239.}, {228.,28.,3.7},Walnut,9.,1.3);
                Y.Tube({-89.,-13.,191.},{89.,-13.,191.},1.34,Amber);
                // The near edge stays free for invitation, tray and other real interactables.
                Papers(Y,{-49.,-24.,102.},18.,3);
                if (Lane < 0 || bVIP) Bouquet(Y,{69.,-13.,102.},Lane < 0 ? Coral : Linen);
                if (bVIP)
                {
                    for (double X : {58.,77.,-66.}) Flute(Y,{X,24.,102.});
                    Candle(Y,{-70.,-14.,102.});
                }
                else if (Lane > 0)
                {
                    Y.Soft({4.,-31.5,103.3},{62.,12.,2.5},Rosewood,5.,1.);
                    for (int32 I=0; I<4; ++I)
                    {
                        Y.Soft({-17.+I*11.,-31.5,105.4},{8.,9.,1.8},I%2?Ivory:Petrol,2.,.41);
                    }
                }
                else
                {
                    Y.Lathe({-52.,18.,102.},{{0,0},{6.,0},{6.,1.3},{5.,2.1},{4.1,4.8},{2.,6.},{0.,6.}},Bronze,13);
                    Y.Tube({-52.,18.,108.},{-52.,18.,109.8},1.3,Steel,9,true);
                }
            });
        }

        void Transom(FYard& Y)
        {
            Y.Soft({-2643,0,17.},{88.,361.,34.},Ivory,21.,3.);
            Y.Soft({-2643,0,13.},{89.,362.,3.7},Bronze,21.,1.);
            for (int32 I=-2; I<=2; ++I)
            {
                Cushion(Y,{-2630,I*68.,38.},{63.,66.,18.},Twill);
                Y.At({-2670,I*68.,60.}, FRotator(81.,0.,0.), [&]
                {
                    Cushion(Y,{}, {46.,67.,18.},Twill);
                });
            }
            for (double Side : {-1.,1.})
            {
                Y.Soft({-2640.,Side*172.,43.},{76.,16.,46.},Marine,7.,3.);
                Y.Tube({-2683.,Side*161.,56.},{-2683.,Side*161.,183.},2.,Bronze);
                Y.At({-2647.,Side*125.,65.}, FRotator(69.,Side*22.,Side*8.), [&]
                {
                    Cushion(Y,{}, {44.,46.,16.},Blue);
                });
            }
            Y.Tube({-2683.,-161.,181.},{-2683.,161.,181.},2.,Bronze);
            Y.Nameplate({-2682.,0,178.},0,228.,32.,TEXT("WAITING  AREA"));
            Y.Plaque({-2681.,0,62.},180,37.,262.,TEXT("N A D I N E"));
            Y.Ring({-2547.,0,.22},74.,72.,Bronze,52);
            Compass(Y,{-2547.,0,.24},63.,Walnut,Oak);
        }

        void Aperitivo(FYard& Y)
        {
            Console(Y,{-1490.,-240.,0.},0.,{510.,68.,109.},Petrol,Vein);
            for (int32 I=-18; I<=18; ++I)
            {
                const double X = -1490.+I*12.;
                Y.Tube({X,-210.,19.},{X,-210.,89.},1.21, Bronze, 6);
            }
            Y.Tube({-1711.,-193.,18.},{-1269.,-193.,18.},2.95, Bronze,10,true);
            for (double X : {-1702.,-1490.,-1278.})
            {
                Y.Tube({X,-213.,17.},{X,-192.,18.},2.26,Bronze);
            }
            Y.Tube({-1726.,-207.,100.},{-1254.,-207.,100.},1.46,Amber);
            Y.Nameplate({-1490.,-207.,57.},90.,187.,36.,TEXT("APERITIVO"));
            // Mirrored niches house individual foil tops, pale labels and glassware.
            Console(Y,{-1490.,-432.,0.},0.,{519.,65.,111.},Walnut,Slate);
            Y.Soft({-1490.,-457.,165.},{516.,14.,121.},Midnight,6.,2.);
            for (int32 I=-2; I<=2; ++I)
            {
                const double X = -1490.+I*99.;
                Y.Block({X,-449.,169.},{91.,3.,105.},Steel);
                for (double Edge : {-47.,47.})
                {
                    Y.Tube({X+Edge,-416.,106.},{X+Edge,-416.,226.},1.86,Bronze);
                }
                for (double H : {112.,161.,216.})
                {
                    Y.Block({X,-431.,H},{97.,43.,2.5},Walnut);
                    Y.Block({X,-409.,H},{97.,1.9,2.1},Bronze);
                    Y.Block({X,-429.,H-2.1},{94.,3.,1.75},Amber);
                }
                const int32 Bottles = Y.Quality > 0 ? 5 : 4;
                for (int32 J=0; J<Bottles; ++J)
                {
                    const double X0 = X+(J-(Bottles-1)*.5)*16.;
                    Bottle(Y,{X0,-425.+(J%2)*5.,113.3}, I+J+2);
                    if (I%2)
                    {
                        Flute(Y,{X0,-418.,162.3},false);
                    }
                    else Bottle(Y,{X0,-421.+(J%2)*6.,162.3},I+4+J/2);
                }
            }
            // Stripe-cut awning and brass rails hang above the staff passage.
            Y.Soft({-1490.,-433.,224.},{526.,76.,10.},Ivory,16.,2.3);
            for (double X : {-1730.,-1250.})
            {
                Y.Tube({X,-421.,218.},{X,-421.,277.},4.2,Bronze);
                Y.Tube({X,-421.,226.},{X,-233.,257.},2.33,Steel);
            }
            Y.Tube({-1751.,-215.,253.},{-1229.,-215.,253.},3.2,Bronze);
            for (int32 I=0; I<19; ++I)
            {
                const double X=-1756.+I*28.;
                const FMix Stripe = I%2 ? Marine : Linen;
                Y.Panel({X,-464.,279.},{X+28.,-464.,279.},{X+28.,-216.,255.},{X,-216.,255.},Stripe);
                Y.Panel({X,-216.,255.},{X+28.,-216.,255.},{X+28.,-216.,239.},{X,-216.,239.},Stripe);
                Y.Block({X+14.,-216.,239.},{28.,1.9,1.55},Bronze);
            }
            Y.Nameplate({-1490.,-394.,222.},90.,221.,26.,TEXT("SUNSET  BAR"));
            for (double X : {-1713.,-1271.})
            {
                Y.Lathe({X,-249.,109.},{{0,0},{8.4,0},{11.,2.},{13.,22.},{12.,22.},{10.2,20.},{0,20.}},Steel);
                Y.At({X,-249.,119.},FRotator(0.,20.,-18.),[&]{ Bottle(Y,{},1); });
            }
            Y.Soft({-1349.,-253.,110.5},{41.,24.,3.}, Walnut, 3.);
            for (int32 I=0; I<5; ++I)
            {
                Y.Ovoid({-1361.+I*6.1,-256.+(I%2)*8.,115.},{3.87,4.51,4.}, I%2?FMix(0xD6BE35):FMix(0x8EAD4A),8);
            }
            Candle(Y,{-1533.,-241.,109.});
        }

        void Music(FYard& Y)
        {
            Console(Y, {-1775,266,0}, -90., {245,84,100}, Rosewood, Midnight);
            Y.Nameplate({-1735,266,60},0.,156.,27.,TEXT("STEREO  CLUB"));
            for (int32 I=0; I<21; ++I)
            {
                const double D=6.6+4.*FMath::Sin(0.8*I);
                Y.Block({-1734.,176.+I*9.,24.+D*.5},{1.8,4.9,D},Track);
            }
            Y.Soft({-1775.,355.,124.},{42.,38.,48.},Coal,5.,2.);
            Y.At({-1753.,355.,120.},FRotator(-90.,0,0),[&]
            {
                Y.Ring({},14.2,13.2,Steel);
                Y.Ring({},13.2,7.1,Rubber);
                Y.Ovoid({0,0,0},{6.8,6.8,2.6},Midnight);
                Y.Ring({18.,0,0},4.62,3.2,Bronze,18);
            });
            for (int32 J=0; J<3; ++J)
            {
                // Record sleeves and edge of a vinyl pressing on the console.
                Y.Yaw({-1800.,265.,100.+J*.71},J*6.,[&]
                {
                    Y.Block({0,0,.36},{29.,29.,.68}, J%2?FMix(0xB24529):Blue);
                });
            }
            Y.Ring({-1797.,266.,102.21},14.8,0.,Coal);
            Y.Ring({-1797.,266.,102.26},4.88,0.,Coral);
            // A round inset of marquetry pulls the dancers into the eye-line from boarding.
            Y.Yaw({-1471.,124.,.19},7.,[&]
            {
                Y.Ring({},131.,0.,Walnut,54);
                Compass(Y,{0,0,.21},124.,Oak,Bronze);
                Y.Ring({0,0,.24},136.,134.1,Track,54);
            });
        }

        void Games(FYard& Y)
        {
            Y.Yaw({-1080.,171.,0.},0,[&]
            {
                Y.Lathe({},{{0,0},{35,0},{36.,4.},{28.,6.},{15.,11.},{11.,60.},{15.,69.},{35.,76.},{0,76.}},Walnut,20);
                Y.Tube({0,0,9.},{0,0,13.},16.1,Bronze,16);
                Y.Tube({0,0,64.},{0,0,68.},15.32,Bronze,16);
                Y.Soft({0,0,79.},{114.,112.,11.},Walnut,29.,3.8);
                Y.Soft({0,0,84.14},{100.,98.,1.7},Marine,22.,.4);
                Y.Nameplate({-54.,0.,69.},180.,93.,14.,TEXT("HIGH OR LOW"));
                for (int32 I=0; I<5; ++I)
                {
                    Y.Yaw({14.,-41.,85.+.27*I},3.+I*7.,[&]
                    {
                        Y.Block({0,0,.14},{9.,13.,.27},Ivory);
                        Y.Block({0,0,.26},{7.5,11.7,.11},Coral);
                    });
                }
                Candle(Y,{39.,19.,85.});
            });
        }

        void Foredeck(FYard& Y)
        {
            Admissions(Y,{1845.,0.,0.},0);
            Y.Ring({1697.,0,.18},83.,79.4,Bronze,58);
            Compass(Y,{1697.,0,.19},71.,Walnut,Bronze);
            Y.Lathe({1490.,260.,0.}, {{0,0},{44,0},{44,4},{17,12},{12,76},{17,89},{52,95},{0,95}},Ivory,19);
            Y.Tube({1490.,260.,12.},{1490.,260.,19.},17.3,Bronze,16);
            Y.Soft({1490.,260.,95.},{166.,132.,7.},Bronze,41.,1.43);
            Y.Soft({1490.,260.,99.6},{167.,133.,4.8},Vein,41.,1.);
            Bouquet(Y,{1544.,274.,102.},Coral);
            Bottle(Y,{1441.,264.,102.},4);
            Flute(Y,{1455.,276.,102.});
            Candle(Y,{1509.,268.,102.});
            Y.Nameplate({1490.,193.,89.},-90.,110.,18.,TEXT("BOW  SERVICE"));
            // Brightworks at the stem and a small knuckle boom over the starboard rail.
            Y.Lathe({2516.,0.,0.},{{0,0},{51.,0},{53.,17.},{33.,20.},{31.,36.},{45.,42.},{45.,52.},{0,52.}},Steel,21);
            for (double S : {-1.,1.})
            {
                Y.Tube({2494.,S*31.,26.},{2593.,S*113.,26.},4.26,Coal);
                Y.Tube({2588.,S*108.,0.},{2588.,S*108.,41.},11.,Steel,10,true);
                for (int32 I=0;I<9;++I)
                {
                    Y.Ring({2480.,S*145.,2.34*I+1.17},38.-I*.45,31.-I*.45,Twill,25);
                }
            }
            Y.Yaw({2437.,344.,0.}, -11., [&]
            {
                Y.Lathe({},{{0,0},{25.,0},{24.,28.},{15.,47.},{13.,147.},{24.,152.},{0,153.}},Ivory,15);
                Y.Tube({0,0,132.},{0,0,154.},24.5,Midnight,15,true);
                Y.Tube({0,0,156.},{0,171.,267.},11.,Ivory,12,true);
                Y.Tube({0,0,111.},{0,132.,231.},5.,Steel,10,true);
                Y.Tube({0,171.,267.},{0,420.,236.},9.,Ivory,10,true);
                Y.Tube({0,0,141.},{0,0,284.},3.3,Steel);
                Y.Tube({0,0,284.},{0,420.,236.},1.14,Coal);
                Y.Tube({0,420.,236.},{0,420.,72.},.97,Coal);
                Y.Ovoid({0,420.,72.},{7.,7.,11.},Bronze,10);
            });
        }
    }

    void OuterDeck(FYard& Y)
    {
        Admissions(Y,{-2110.,-285.,0.},-1);
        Admissions(Y,{-2110.,285.,0.},1);
        Transom(Y);
        // Keep the drooping festoon in the gap between the two admission boards.
        Festoon(Y,{-2090.,-186.,241.},{-2090.,186.,241.},14.,9);
        Festoon(Y,{-2090.,-380.,241.},{-1729.,-424.,273.},30.,9);
        Festoon(Y,{-2090.,376.,241.},{-930.,179.,282.},29.,18);
        Festoon(Y,{-1729.,-424.,273.},{-930.,179.,282.},38.,17);
        Y.Flush(TEXT("NadineArrival"));
        Aperitivo(Y);
        Music(Y);
        Games(Y);
        Y.Flush(TEXT("NadineAperitivo"));
        Foredeck(Y);
        Y.Flush(TEXT("NadineBowParty"));
    }
}
