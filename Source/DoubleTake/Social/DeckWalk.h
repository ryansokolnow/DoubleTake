#pragma once

// Server-side navigation for stacked walkable surfaces. This part has no world
// dependency so the exact path search can also run in the small native test rig.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <queue>
#include <vector>

namespace DTWalk
{
    struct FPoint
    {
        double X = 0, Y = 0, Z = 0;
        FPoint operator+(FPoint Other) const { return {X + Other.X, Y + Other.Y, Z + Other.Z}; }
        FPoint operator-(FPoint Other) const { return {X - Other.X, Y - Other.Y, Z - Other.Z}; }
        FPoint operator*(double Scale) const { return {X * Scale, Y * Scale, Z * Scale}; }
        double LengthSq() const { return X * X + Y * Y + Z * Z; }
        double Length() const { return std::sqrt(LengthSq()); }
    };

    // Two samples per XY cell suffice for the main deck and its roof/ramp.
    // Links match actual heights, not layer numbers, where slopes join floors.
    class FGrid
    {
    public:
        static constexpr int Step = 32;
        static constexpr int XLimit = 85;
        static constexpr int YLimit = 22;
        static constexpr int NX = 2 * XLimit + 1;
        static constexpr int NY = 2 * YLimit + 1;
        static constexpr int Count = 2 * NX * NY;
        static constexpr int Missing = -1;
        static constexpr double Rise = 26.0;

        // Height(X,Y,Layer,Z) accepts only supported capsule-clear positions.
        // Clear(A,B) tests the whole body between two such positions.
        template<class FHeight, class FClear>
        void Build(FHeight&& Height, FClear&& Clear)
        {
            Cells.assign(Count, FCell{});
            Search.resize(Count);
            Resample(-XLimit, XLimit, -YLimit, YLimit, Height, Clear);
        }

        template<class FHeight, class FClear>
        void Refresh(FPoint Center, double Radius, FHeight&& Height, FClear&& Clear)
        {
            if (Cells.empty() || !InBounds(Center)) return;
            const int Span = std::clamp(static_cast<int>(std::ceil(Radius / Step)), 1, NX);
            const int X = Lattice(Center.X), Y = Lattice(Center.Y);
            Resample(std::max(-XLimit, X - Span), std::min(XLimit, X + Span),
                     std::max(-YLimit, Y - Span), std::min(YLimit, Y + Span), Height, Clear);
        }

        int Revision() const { return Generation; }
        int Available() const { return Walkable; }
        int Groups() const { return Regions; }
        int Region(int Node) const { return IsValid(Node) ? Cells[Node].Region : 0; }
        bool Connected(int A, int B) const { return Region(A) != 0 && Region(A) == Region(B); }
        bool IsValid(int Node) const { return Node >= 0 && Node < int(Cells.size()) && Cells[Node].Valid; }

        FPoint Point(int Node) const
        {
            const int XY = Node / 2;
            return {double((XY % NX - XLimit) * Step), double((XY / NX - YLimit) * Step), Cells[Node].Z};
        }

        // Reject distant or vertically separated alternatives. In particular a
        // locked cabin is not the corridor on the other side of its wall.
        int Nearest(FPoint Target, double Radius = 98.0, int RequiredRegion = 0, double MaxZ = 63.0) const
        {
            if (Cells.empty() || !InBounds(Target) || !(Radius >= 0)) return Missing;
            const int X = Lattice(Target.X), Y = Lattice(Target.Y);
            const int Span = std::clamp(static_cast<int>(std::ceil(Radius / Step)), 1, NX);
            int Best = Missing;
            double BestCost = Radius * Radius + 0.001;
            for (int V = std::max(Y - Span, -YLimit); V <= std::min(Y + Span, YLimit); ++V)
            {
                const double DY = V * Step - Target.Y;
                if (DY * DY > BestCost) continue;
                for (int U = std::max(X - Span, -XLimit); U <= std::min(X + Span, XLimit); ++U)
                {
                    const double DX = U * Step - Target.X;
                    const double XYCost = DX * DX + DY * DY;
                    if (XYCost > BestCost) continue;
                    for (int Floor = 0; Floor < 2; ++Floor)
                    {
                        const int Candidate = Index(U, V, Floor);
                        const auto& Cell = Cells[Candidate];
                        if (!Cell.Valid || (RequiredRegion && Cell.Region != RequiredRegion)) continue;
                        const double DZ = Cell.Z - Target.Z;
                        const double Cost = XYCost + DZ * DZ;
                        if (std::abs(DZ) <= MaxZ && Cost < BestCost)
                        {
                            Best = Candidate;
                            BestCost = Cost;
                        }
                    }
                }
            }
            return Best;
        }

        // The collision sweep alone cannot catch walking off a deck edge. A
        // shortcut also needs a floor close to the line at half-cell intervals.
        bool Supported(FPoint Start, FPoint End) const
        {
            if (Cells.empty() || !InBounds(Start) || !InBounds(End)) return false;
            const FPoint D = End - Start;
            const int Samples = 1 + static_cast<int>(D.Length() / (Step * 0.5));
            for (int I = 0; I <= Samples; ++I)
            {
                const FPoint P = Start + D * (double(I) / Samples);
                const int U = Lattice(P.X), V = Lattice(P.Y);
                if (std::abs(U) > XLimit || std::abs(V) > YLimit) return false;
                const int A = Index(U, V, 0);
                if (!AtHeight(A, P.Z, 15.5) && !AtHeight(A + 1, P.Z, 15.5)) return false;
            }
            return true;
        }

        // A* on the sampled graph. Search scratch is amortized over all agents.
        bool Route(int From, int To, std::vector<int>& Result)
        {
            Result.clear();
            if (!Connected(From, To)) return false;
            if (++SearchId == 0)
            {
                Search.assign(Count, FVisit{});
                ++SearchId;
            }
            const FPoint Goal = Point(To);
            std::priority_queue<FOpen> Open;
            Search[From] = {0, Missing, SearchId};
            Open.push({(Point(From) - Goal).Length(), 0, From});
            while (!Open.empty())
            {
                const FOpen Current = Open.top();
                Open.pop();
                if (Current.G > Search[Current.Node].G) continue;
                if (Current.Node == To)
                {
                    for (int Node = To; Node != Missing; Node = Search[Node].Parent)
                        Result.push_back(Node);
                    std::reverse(Result.begin(), Result.end());
                    return true;
                }
                const FPoint Here = Point(Current.Node);
                for (int Next : Cells[Current.Node].Links)
                {
                    if (Next == Missing) continue;
                    FVisit& Visit = Search[Next];
                    const FPoint There = Point(Next);
                    const double NewCost = Current.G + (There - Here).Length();
                    if (Visit.Stamp == SearchId && NewCost >= Visit.G - 1e-5) continue;
                    Visit = {NewCost, Current.Node, SearchId};
                    Open.push({NewCost + (Goal - There).Length(), NewCost, Next});
                }
            }
            return false;
        }

    private:
        struct FCell
        {
            std::array<int, 8> Links{{-1, -1, -1, -1, -1, -1, -1, -1}};
            double Z = 0;
            int Region = 0;
            bool Valid = false;
        };
        struct FVisit
        {
            double G = 0;
            int Parent = Missing;
            std::uint32_t Stamp = 0;
        };
        struct FOpen
        {
            double F;
            double G;
            int Node;
            bool operator<(const FOpen& B) const
            {
                if (F != B.F) return F > B.F;
                if (G != B.G) return G < B.G;
                return Node > B.Node;
            }
        };

        std::vector<FCell> Cells;
        std::vector<FVisit> Search;
        std::uint32_t SearchId = 0;
        int Generation = 0, Walkable = 0, Regions = 0;

        static int Index(int X, int Y, int Floor)
        {
            return ((Y + YLimit) * NX + X + XLimit) * 2 + Floor;
        }
        static int Lattice(double Value) { return static_cast<int>(std::round(Value / Step)); }
        static bool InBounds(FPoint P)
        {
            return std::abs(P.X) < (XLimit + 6) * Step && std::abs(P.Y) < (YLimit + 6) * Step &&
                   std::abs(P.Z) < 1000;
        }
        bool AtHeight(int Node, double Height, double Tolerance) const
        {
            return Cells[Node].Valid && std::abs(Cells[Node].Z - Height) <= Tolerance;
        }
        bool HasSide(int X, int Y, double Height) const
        {
            const int Side = Index(X, Y, 0);
            return AtHeight(Side, Height, Rise) || AtHeight(Side + 1, Height, Rise);
        }

        template<class FHeight, class FClear>
        void Resample(int XMin, int XMax, int YMin, int YMax, FHeight& Height, FClear& Clear)
        {
            for (int Y = YMin; Y <= YMax; ++Y)
            {
                for (int X = XMin; X <= XMax; ++X)
                {
                    for (int Level = 0; Level < 2; ++Level)
                    {
                        auto& Cell = Cells[Index(X, Y, Level)];
                        Cell.Valid = Height(X * Step, Y * Step, Level, Cell.Z);
                    }
                }
            }

            // Four undirected connections per cell. Update the reverse link in
            // the same operation so opening and reclosing a door is symmetric.
            static constexpr int DX[] = {1, 0, 1, -1};
            static constexpr int DY[] = {0, 1, 1, 1};
            for (int Y = std::max(-YLimit, YMin - 1); Y <= std::min(YLimit, YMax + 1); ++Y)
            {
                for (int X = std::max(-XLimit, XMin - 1); X <= std::min(XLimit, XMax + 1); ++X)
                {
                    for (int Dir = 0; Dir < 4; ++Dir)
                    {
                        const int U = X + DX[Dir], V = Y + DY[Dir];
                        if (std::abs(U) > XLimit || std::abs(V) > YLimit) continue;
                        const int A = Index(X, Y, 0), B = Index(U, V, 0);
                        Cells[A].Links[Dir] = Cells[A + 1].Links[Dir] = Missing;
                        Cells[B].Links[Dir + 4] = Cells[B + 1].Links[Dir + 4] = Missing;
                        for (int Start = A; Start <= A + 1; ++Start)
                        {
                            if (!Cells[Start].Valid) continue;
                            for (int Finish = B; Finish <= B + 1; ++Finish)
                            {
                                if (!AtHeight(Finish, Cells[Start].Z, Rise)) continue;
                                if (Cells[Finish].Links[Dir + 4] != Missing) continue;
                                const double Z = 0.5 * (Cells[Start].Z + Cells[Finish].Z);
                                if (Dir > 1 && (!HasSide(U, Y, Z) || !HasSide(X, V, Z))) continue;
                                if (!Clear(Point(Start), Point(Finish))) continue;
                                Cells[Start].Links[Dir] = Finish;
                                Cells[Finish].Links[Dir + 4] = Start;
                                break;
                            }
                        }
                    }
                }
            }

            Walkable = Regions = 0;
            for (auto& Cell : Cells) Cell.Region = 0;
            std::vector<int> Queue;
            Queue.reserve(Count);
            for (int First = 0; First < Count; ++First)
            {
                if (!Cells[First].Valid || Cells[First].Region != 0) continue;
                Cells[First].Region = ++Regions;
                Queue.clear();
                Queue.push_back(First);
                for (std::size_t I = 0; I < Queue.size(); ++I)
                {
                    ++Walkable;
                    for (int Next : Cells[Queue[I]].Links)
                    {
                        if (Next == Missing || Cells[Next].Region) continue;
                        Cells[Next].Region = Regions;
                        Queue.push_back(Next);
                    }
                }
            }
            ++Generation;
        }
    };
}
