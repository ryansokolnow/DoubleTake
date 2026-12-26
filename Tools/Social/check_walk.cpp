// Standalone C++20 regression harness for the same graph used by UE.
// This tests path decisions. It does not create an Unreal world or physics scene.
#include "../../Source/DoubleTake/Social/DeckWalk.h"
#include <cassert>
#include <cstdio>
#include <random>

namespace
{
    using DTWalk::FGrid;
    using DTWalk::FPoint;
    constexpr int S = FGrid::Step;
    constexpr double Inf = 1e14;
    constexpr int Width = 43, Height = 17;
    constexpr int NavCount = Width * Height;
    using Map = std::array<bool, NavCount>;

    bool Clear(FPoint, FPoint) { return true; }

    FPoint Position(int I)
    {
        return {double(I % Width - Width / 2) * S, double(I / Width - Height / 2) * S, 0};
    }

    double Dijkstra(const Map& Cells, int From, int Goal)
    {
        // Independent reference on XY coordinates, directly on the source mask.
        if (!Cells[From] || !Cells[Goal]) return Inf;
        std::array<double, NavCount> Cost;
        Cost.fill(Inf);
        Cost[From] = 0.;
        using Item = std::pair<double, int>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> Queue;
        Queue.push({0., From});
        while (!Queue.empty())
        {
            auto [Length, Current] = Queue.top();
            Queue.pop();
            if (Length > Cost[Current]) continue;
            if (Current == Goal) return Length;
            const int X = Current % Width, Y = Current / Width;
            for (int V = Y - 1; V <= Y + 1; ++V)
            {
                for (int U = X - 1; U <= X + 1; ++U)
                {
                    if (U < 0 || V < 0 || U >= Width || V >= Height || (X == U && Y == V)) continue;
                    const int Next = V * Width + U;
                    if (!Cells[Next] || !Cells[V * Width + X] || !Cells[Y * Width + U]) continue;
                    double Trial = Length + S * (X == U || Y == V ? 1. : std::sqrt(2.));
                    if (Trial < Cost[Next])
                    {
                        Queue.push({Trial, Next});
                        Cost[Next] = Trial;
                    }
                }
            }
        }
        return Inf;
    }

    void DynamicMaps()
    {
        std::mt19937 Random(293795);
        int Searches = 0, Paths = 0, Closed = 0, Changes = 0;
        for (int Round = 0; Round < 96; ++Round)
        {
            Map Cells{};
            const unsigned Density = 12 + (Round % 7) * 5;
            for (auto& C : Cells) C = (Random() % 100) >= Density;
            auto HeightAt = [&Cells](int X, int Y, int Layer, double& Z)
            {
                Z = 0.;
                const int U = X / S + Width / 2, V = Y / S + Height / 2;
                return Layer == 0 && U >= 0 && V >= 0 && U < Width && V < Height && Cells[U + V * Width];
            };
            FGrid Grid;
            Grid.Build(HeightAt, Clear);
            for (int Step = 0; Step < 12; ++Step)
            {
                const int Change = int(Random() % NavCount);
                Cells[Change] = !Cells[Change];
                Grid.Refresh(Position(Change), 64, HeightAt, Clear);
                ++Changes;
                assert(Grid.Available() == int(std::count(Cells.begin(), Cells.end(), true)));
                for (int Pair = 0; Pair < 5; ++Pair)
                {
                    int A = int(Random() % NavCount), B = int(Random() % NavCount);
                    while (!Cells[A]) A = (A + 1) % NavCount;
                    while (!Cells[B]) B = (B + 1) % NavCount;
                    const int Start = Grid.Nearest(Position(A), 0), End = Grid.Nearest(Position(B), 0);
                    assert(Start >= 0 && End >= 0);
                    std::vector<int> Path;
                    const double Best = Dijkstra(Cells, A, B);
                    const bool Found = Grid.Route(Start, End, Path);
                    ++Searches;
                    assert(Found == (Best < Inf));
                    assert(Grid.Connected(Start, End) == Found);
                    if (!Found)
                    {
                        ++Closed;
                        assert(Path.empty());
                        continue;
                    }
                    ++Paths;
                    assert(Path.front() == Start && Path.back() == End);
                    double Length = 0.;
                    for (std::size_t I = 1; I < Path.size(); ++I)
                    {
                        const auto P = Grid.Point(Path[I - 1]), Q = Grid.Point(Path[I]);
                        assert(Grid.Supported(P, Q));
                        Length += (Q - P).Length();
                    }
                    assert(std::abs(Length - Best) < 0.0001);
                }
            }
        }
        assert(Paths > 2000 && Closed > 500);
        std::printf("%d A* searches matched Dijkstra, %d accessible, %d blocked, %d local graph updates\n",
                    Searches, Paths, Closed, Changes);
    }

    void VerticalAndOccluded()
    {
        // A main deck and a bridge directly above it, linked by a single slope.
        bool Ramp = true;
        auto HeightAt = [&Ramp](int X, int Y, int L, double& Z)
        {
            if (std::abs(Y) > S * 6 || std::abs(X) > S * 20) return false;
            if (L == 1)
            {
                Z = 310.;
                return X > 0;
            }
            if (Y == -S * 6 && X >= -S * 16 && X <= 0)
            {
                Z = (X + S * 16) * 310. / (S * 16);
                return Ramp;
            }
            Z = 0.;
            return true;
        };
        FGrid Grid;
        Grid.Build(HeightAt, Clear);
        const int Lower = Grid.Nearest({128, 128, 0}), Upper = Grid.Nearest({128, 128, 310});
        assert(Lower >= 0 && Upper >= 0 && Lower != Upper);
        assert(Grid.Nearest({128, 128, 155}) == FGrid::Missing);
        assert(!Grid.Supported({128, 128, 0}, {128, 128, 310}));
        assert(Grid.Supported({-S * 16, -S * 6, 0}, {0, -S * 6, 310}));
        std::vector<int> Path;
        assert(Grid.Route(Lower, Upper, Path));
        assert(Path.size() > 30);
        for (std::size_t I = 1; I < Path.size(); ++I)
        {
            const auto A = Grid.Point(Path[I]), B = Grid.Point(Path[I - 1]);
            assert(std::abs(A.Z - B.Z) <= FGrid::Rise);
        }
        assert(Grid.Route(Upper, Lower, Path));
        Ramp = false;
        Grid.Refresh({-256, -192, 0}, 300., HeightAt, Clear);
        assert(!Grid.Route(Upper, Lower, Path));
        Ramp = true;
        Grid.Refresh({-256, -192, 0}, 300., HeightAt, Clear);
        assert(Grid.Route(Upper, Lower, Path));
        auto SolidWall = [](FPoint A, FPoint B)
        {
            return (A.X < 64.) == (B.X < 64.);
        };
        Grid.Build(HeightAt, SolidWall);
        assert(!Grid.Route(Lower, Upper, Path));
        assert(!Grid.Route(-1, Upper, Path));
        assert(Grid.Nearest({1.e16, 0, 0}) < 0);
        assert(Grid.Nearest({std::numeric_limits<double>::quiet_NaN(), 0, 0}) < 0);
        std::puts("Stacked floors, sloped link, slope removal, solid-wall rejection and bad inputs passed");
    }
}

int main()
{
    DynamicMaps();
    VerticalAndOccluded();
}
