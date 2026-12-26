#include "Scenery/Dressing.h"

namespace Nadine::Art
{
    using namespace Ink;
    void Console(FYard& Y, FVector P, double Yaw, FVector Size, FMix Face, FMix Top)
    {
        Y.Yaw(P, Yaw, [&]
        {
            const double Width = Size.X, Depth = Size.Y, Z = Size.Z;
            const double Radius = FMath::Min(15., Depth*.21);
            Y.Soft({0,0,5.}, {Width-20., Depth-18.,10.}, Midnight, Radius,1.);
            Y.Soft({0,0,11.}, {Width-13., Depth-12.,3.2}, Bronze, Radius,1.);
            Y.Soft({0,0,(Z+4.)*.5}, {Width-11., Depth-11.,Z-18.}, Face, Radius,1.5);
            Y.Soft({0,0,Z-10.2}, {Width-9., Depth-8.,4.}, Midnight,Radius,.88);
            Y.Soft({0,0,Z-7.7}, {Width-3.,Depth-3.,2.75}, Bronze,Radius,1.);
            Y.Soft({0,0,Z-3.4}, {Width,Depth,6.8}, Top, Radius,1.33);
            for (double Side : {-1.,1.})
            {
                const double Right = (Depth*.5-5.)*Side;
                const double Margin = Width*.5-Radius-8.;
                Y.Block({0,Right,17.},{2.*Margin,.65,1.5},Bronze);
                Y.Block({0,Right,Z-17.},{2.*Margin,.65,1.5},Bronze);
                for (double Edge : {-Margin,Margin})
                {
                    Y.Block({Edge,Right,Z*.5},{1.5,.6,Z-34.},Bronze);
                }
            }
        });
    }

    void Compass(FYard& Y, FVector P, double Radius, FMix A, FMix B)
    {
        Y.Ring(P,Radius,Radius*.969,A,64);
        Y.Ring(P,Radius*.869,Radius*.86,A,64);
        for (int32 I=0; I<16; ++I)
        {
            Y.Yaw(P, I*22.5, [&]
            {
                const double Reach = Radius*(I%4==0 ? .935 : I%2==0 ? .645 : .383);
                const double Width = Radius*(I%4==0 ? .125 : .058);
                Y.Panel({0,0,0},{Radius*.18,-Width,0},{Reach,0,0},{Radius*.14,0,0},A);
                Y.Panel({0,0,0},{Radius*.14,0,0},{Reach,0,0},{Radius*.18,Width,0},B);
                Y.Face({Radius*.927,0,0},{Radius*.033,0,0},{0,Radius*.008,0},A);
            });
        }
        Y.Ring(P+FVector(0,0,.11),Radius*.096,0.,B,18);
    }

    void Flute(FYard& Y, FVector Base, bool bFilled)
    {
        Y.Lathe(Base, {{0,.08},{3.29,.17},{3.27,.45},{.56,.87},{.32,8.9},{1.01,9.7},
                       {2.43,11.64},{2.82,16.93},{2.48,22.68}}, Crystal, 10);
        Y.Ring(Base+FVector(0,0,22.71),2.55,2.39,Steel,12);
        Y.Ring(Base+FVector(0,0,.40),3.3,3.06,Steel,12);
        if (bFilled)
        {
            Y.Lathe(Base, {{.15,10.25},{2.24,11.78},{2.57,16.85},{2.54,17.55},{0,17.59}},0xE49536,10);
            Y.Ring(Base+FVector(0,0,17.6),2.59,1.89,0xFFE991,10);
            if (Y.Quality > 0)
            {
                for (int32 I=0; I<5; ++I)
                {
                    Y.Ovoid(Base+FVector(2.51*FMath::Cos(I*2.4),2.51*FMath::Sin(I*2.4),12.7+I*1.03),{.136,.136,.16}, Glow,5);
                }
            }
        }
    }

    void Bottle(FYard& Y, FVector Base, int32 Variety)
    {
        const FMix Glass[] = {0x1C382A,0x602A25,0x36563C,0x653E22,0x1E302C,0x356669};
        const FMix Labels[] = {Ivory,Midnight,0xFCDEAA,0xF5C477,0xE9AC77,0xEAF6ED};
        const int32 Style = (Variety%6+6)%6;
        const double H = Style == 3 ? 25. : (Style == 1 ? 29.1 : 31.5);
        const double R = Style == 3 ? 4.72 : 4.07;
        const int32 N = Y.Quality > 0 ? 13 : 9;
        Y.Lathe(Base, {{R*.9,.05},{R,.48},{R,15.9},{R*.88,18.9},{1.44,H-7.25},
                        {1.38,H-.66},{1.64,H-.65},{1.64,H},{0,H}},Glass[Style],N);
        Y.Tube(Base+FVector(0,0,4.15),Base+FVector(0,0,13.4),R+.1,Labels[Style],N);
        Y.Tube(Base+FVector(0,0,5.31),Base+FVector(0,0,5.92),R+.12,Bronze,N);
        Y.Tube(Base+FVector(0,0,11.65),Base+FVector(0,0,12.03),R+.12,Bronze,N);
        Y.Tube(Base+FVector(0,0,H-5.7),Base+FVector(0,0,H+.2),1.71,Style%2?Midnight:Bronze,N,true);
        Y.Tube(Base+FVector(0,0,H-4.51),Base+FVector(0,0,H-4.13),1.75,Steel,N);
        Y.Ovoid(Base+FVector(0,R+.14,8.74),{1.61,.16,2.27},Style%2 ? Gilt : Petrol,7);
    }

    void Candle(FYard& Y, FVector Base)
    {
        Y.Lathe(Base, {{0,.05},{4.36,.05},{4.51,.92},{4.9,9.2}}, Crystal, 10);
        Y.Tube(Base,Base+FVector(0,0,1.84),4.4,Bronze,10,true);
        Y.Tube(Base+FVector(0,0,1.84),Base+FVector(0,0,6.7),3.68,Twill,10,true);
        Y.Ovoid(Base+FVector(.03,.1,7.91),{.77,.61,1.93},Amber,7);
    }

    void PlaceSetting(FYard& Y, FVector Base, double Turn)
    {
        Y.Yaw(Base, Turn, [&]
        {
            Y.Soft({0,0,.42}, {45.,36.,.77}, Marine,4.,.22);
            Y.Lathe({},{{0,.92},{10.4,.92},{15.4,2.6},{15.7,3.19},{15.5,3.7},{10.52,2.21},{0,2.18}},Porcelain,21);
            Y.Ring({0,0,3.73},15.62,14.84,Bronze,21);
            Y.Ring({0,0,2.27},10.49,10.16,Petrol,21);
            Y.Soft({-.2,-.91,3.66},{8.,21.,2.72},Twill,1.32,.65);
            Y.Soft({-.2,-.91,3.72},{8.37,2.6,3.06},Bronze,1.22,.53);
            Y.Tube({18.3,-12.,1.47},{18.3,4.,1.47},.91,Steel,6,true);
            Y.Soft({18.93,6.14,1.44},{2.36,10.9,.71},Steel,.63,.22);
            Y.Tube({-18.4,-12.,1.48},{-18.4,4.,1.48},.87,Steel,6,true);
            Y.Block({-18.4,4.7,1.51},{3.43,2.7,.59},Steel);
            for (int32 I=0;I<4;++I)
            {
                Y.Block({-19.9+I,8.16,1.58},{.4,5.9,.55},Steel);
            }
            Flute(Y,{17.,19.91,.33},Y.Quality > 0);
        });
    }

    void Papers(FYard& Y, FVector Base, double Turn, int32 Count)
    {
        for (int32 I=0; I<Count; ++I)
        {
            Y.Yaw(Base+FVector(I*.36,I*.77,I*.33),Turn + Y.Random.FRandRange(-8.f,8.f),[&]
            {
                Y.Block({0,0,.18},{18.2,25.8,.31},I%2?Ivory:Vanilla);
                if (I == Count-1)
                {
                    Y.Block({-.9,8.75,.36},{12.8,.93,.07},Petrol);
                    for (int32 J=0; J<9; ++J)
                    {
                        const double Length = Y.Random.FRandRange(6.f,14.f);
                        Y.Block({-7.03+Length*.5,5.2-1.32*J,.36},{Length,.28,.051},Coal);
                    }
                    Y.Ring({3.8,-8.82,.37},2.1,1.63,0xAE3B32,12);
                }
            });
        }
    }

    void Bouquet(FYard& Y, FVector Base, FMix Blossoms)
    {
        Y.Lathe(Base, {{0,0},{7.2,.43},{8.7,2.14},{8.9,12.4},{5.12,18.5},{5.13,21.1}}, Porcelain,12);
        Y.Tube(Base+FVector(0,0,19.6),Base+FVector(0,0,21.56),5.24,Bronze,12);
        const int32 Count = Y.Quality > 0 ? 11 : 7;
        for (int32 I=0; I<Count; ++I)
        {
            Y.Yaw(Base,I*137.5,[&]
            {
                const double X=Y.Random.FRandRange(3,18), H=Y.Random.FRandRange(26,38);
                const FVector Tip(X,0,H);
                Y.Tube({0.,0.,15.},Tip,.38,0x40582F,5);
                Y.At(Tip,FRotator(-27,0,-21),[&]
                {
                    Y.Ovoid({0,0,0},{3.07,3.02,1.93},Blossoms,7);
                    Y.Ovoid({0,0,1.55},{1.12,1.12,.94},Bronze,6);
                    Y.Ovoid({-3.32,1.01,-4.02},{6.26,2.14,.65},0x476039,6);
                });
            });
        }
    }

    void Topiary(FYard& Y, FVector Base, double Scale)
    {
        Y.At(Base, FRotator::ZeroRotator, [&]
        {
            Y.Frame.SetScale3D(FVector(Scale));
            Y.Lathe({},{{0,0},{17,0},{23,31},{25,34},{25,42},{22,42},{22,36},{0,36}},Ivory,15);
            Y.Tube({0,0,33},{0,0,36},25.5,Bronze,15);
            Y.Ring({0,0,36.5},22,0,Rosewood,15);
            for (int32 I=0; I<19;++I)
            {
                Y.Yaw({}, I*137.5, [&]
                {
                    const double Height=Y.Random.FRandRange(54,109);
                    const double Reach=Y.Random.FRandRange(19,47);
                    const FMix Leaf = I%3==0 ? FMix(0x326240) : I%3==1 ? FMix(0x485A29) : FMix(0x537447);
                    auto Spine = [&](double T)
                    {
                        return FVector(T*T*Reach,0,35.+Height*FMath::Sin(T*1.76)-T*T*T*Reach*.47);
                    };
                    for (int32 J=0;J<6;++J)
                    {
                        const double T=J/6., U=(J+1)/6.;
                        const double A=FMath::Sin(T*PI)*7.4+.13, B=FMath::Sin(U*PI)*7.4+.13;
                        for (double Side : {-1.,1.})
                        {
                            Y.Panel(Spine(T),Spine(U),Spine(U)+FVector(0,B*Side,-B*.35),Spine(T)+FVector(0,A*Side,-A*.35),
                                Leaf.Shade(Side<0?.82f:1.f));
                        }
                    }
                });
            }
        });
    }

    void Festoon(FYard& Y, FVector From, FVector To, double Drop, int32 Count)
    {
        FVector Previous = From;
        for (int32 I = 1; I <= Count; ++I)
        {
            const double T = double(I)/Count;
            const FVector End = FMath::Lerp(From,To,T) - FVector(0,0,4.*Drop*T*(1.-T));
            Y.Tube(Previous,End,.47,Coal,5);
            if (I < Count)
            {
                Y.Tube(End,End-FVector(0,0,5.9),1.32,Bronze,6);
                Y.Ovoid(End-FVector(0,0,8.57),{3.36,3.36,4.35},Amber,7);
            }
            Previous=End;
        }
    }

    void Cushion(FYard& Y, FVector P, FVector Size, FMix Color)
    {
        const double Radius = FMath::Min(Size.X, Size.Y)*.21;
        Y.Soft(P,Size,Color,Radius,FMath::Min(Size.Z*.41,9.7));
        // Restrained contrast piping around the upholstered seam.
        Y.Soft(P,{Size.X+.62,Size.Y+.62,1.13},Color.Shade(.77f),Radius,.42);
    }
}
