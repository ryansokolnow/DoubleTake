#include "Scenery/DeckPlan.h"

namespace Nadine
{
    FVector Start(int32 Seat)
    {
        if (Seat < 2) return FVector(-2420, Seat == 0 ? -265 : 265, 0);
        return FVector(920, Seat == 2 ? -79 : 79, 0);
    }

    FVector Waiting()
    {
        return FVector(-2550, 0, 0);
    }

    TArray<FVector> SocialSpots()
    {
        // Deck-level foot positions. The indices here are shared with the social director.
        return {
            {-1490, -339, 0},                                          // 0 bartender faces +Y
            {-1867, 268, 0},                                           // 1 DJ faces +X
            {642, -245, 0}, {507, -245, 0}, {306, -237, 0},          // 2-4 galley
            {-1490, -124, 0}, {-1350, -127, 0}, {-1630, -104, 0},    // 5-7 bar rail
            {-1550, 127, 0}, {-1420, 134, 0}, {-1600, 280, 0},       // 8-10 dance
            {-1681, 195, 0}, {-1270, 140, 0},                         // 11-12 dance
            {-726, -158, 0}, {-610, -88, 0}, {-459, -68, 0},         // 13-15 salon
            {-723, 110, 0}, {-815, 210, 0}, {-817, 343, 0},          // 16-18 dining
            {-63, 278, 0}, {-69, 143, 0}, {-58, -269, 0},            // 19-21 vestibule
            {1418, 134, 0}, {1558, 138, 0}, {1702, 248, 0},          // 22-24 bow terrace
            {1988, -202, 0}, {2090, -88, 0}, {2106, 69, 0},          // 25-27 bow
            {2110, 225, 0}, {2316, 54, 0}, {2303, -92, 0},           // 28-30 bow
            {-1928, -164, 0}, {-1940, 4, 0}, {-2278, 104, 0},        // 31-33 arrival
            {-1090, -382, 0}, {-1120, -246, 0}, {-1242, 12, 0},      // 34-36 aft
            {-1750, -557, 0}, {-745, -556, 0}, {426, -539, 0},       // 37-39 port
            {-1660, 544, 0}, {-805, 549, 0}, {640, 543, 0},          // 40-42 starboard
            {975, -242, 0}, {885, 43, 0}, {261, -38, 0},             // 43-45 service
            {226, 244, 0}, {594, 248, 0}, {1037, 243, 0},            // 46-48 rooms
            {-588, -93, 310}, {-497, 19, 310}, {-268, 62, 310},      // 49-51 helipad
            {683, -82, 310}, {756, 56, 310}, {451, 40, 310},         // 52-54 bridge
            {-291, 302, 310}, {-154, 306, 310}, {791, 348, 310},     // 55-57 upper
            {1111, 138, 310}, {1110, -19, 310}, {531, -334, 310},    // 58-60 upper
            {-2247, -492, 0}, {-2380, -496, 0}, {-2352, 458, 0},     // 61-63 transom
            {1384, -139, 0}, {1528, -122, 0}, {1180, 552, 0}         // 64-66 fore
        };
    }

    TArray<FDTFixture> Fixtures()
    {
        using E = EDTStation;
        TArray<FDTFixture> Out;
        // 'Base' is the supporting surface. Sizes are local depth, width, height.
        auto Stand = [&Out](E Type, FVector Base, float Yaw, FVector Size, const TCHAR* Label)
        {
            Out.Add(FDTFixture{Type, Base + FVector(0, 0, Size.Z * 0.5), Yaw, Size, Label});
        };
        auto Loose = [&Stand](FVector Base, float Yaw, FVector Size, const TCHAR* Label)
        {
            Stand(E::Loose, Base, Yaw, Size, Label);
        };
        auto Chair = [&Stand](FVector Feet, float Facing)
        {
            Stand(E::Seat, Feet, Facing, {64, 64, 94}, TEXT("Deck chair"));
        };

        Stand(E::GuestPass, {-2127, -285, 102}, 180, {40, 69, 10}, TEXT("Guest list"));
        Stand(E::CrewPass, {-2127, 285, 102}, 180, {40, 69, 10}, TEXT("Crew pass"));
        Stand(E::VIP, {1829, 0, 102}, 180, {43, 81, 12}, TEXT("Private bow"));
        Loose({-2123, -217, 102}, 161, {15, 23, 2}, TEXT("Invitation"));
        Loose({-2122, 216, 102}, 173, {8, 10, 25}, TEXT("Radio"));
        Loose({-2112, 348, 102}, 183, {32, 46, 5}, TEXT("Tray"));

        Stand(E::Bar, {-1490, -224, 109}, 90, {34, 66, 10}, TEXT("Sunset bar"));
        Stand(E::Clue, {-1660, -225, 109}, 98, {24, 32, 4}, TEXT("Bar tab"));
        Loose({-1399, -225, 109}, 80, {11, 11, 23}, TEXT("Drink"));
        Loose({-1310, -238, 109}, 84, {11, 11, 32}, TEXT("Bottle"));
        Loose({-1574, -225, 109}, 90, {11, 11, 23}, TEXT("Drink"));
        Stand(E::Music, {-1762, 266, 100}, 0, {49, 92, 12}, TEXT("Turntables"));
        Loose({-1767, 177, 100}, 25, {14, 21, 14}, TEXT("Camera"));
        Stand(E::Game, {-1080, 171, 85}, 180, {62, 72, 10}, TEXT("Party game"));

        Stand(E::Manifest, {-858, -257, 103}, 0, {39, 53, 9}, TEXT("Guest manifest"));
        Loose({-856, -334, 103}, 19, {9, 10, 25}, TEXT("Radio"));
        Stand(E::Switch, {-916, 190, 127}, 0, {6, 14, 20}, TEXT("Party lights"));
        Stand(E::Clue, {-448, -169, 54}, 81, {23, 34, 4}, TEXT("Table plan"));
        Loose({-378, -183, 54}, 75, {11, 11, 23}, TEXT("Drink"));
        Loose({-521, -182, 54}, 108, {18, 25, 5}, TEXT("Book"));
        Stand(E::Service, {-457, 213, 77}, -90, {34, 58, 8}, TEXT("Dining service"));
        Loose({-356, 221, 77}, -67, {24, 24, 8}, TEXT("Food"));
        Chair({-153, -198, 0}, 180);

        Stand(E::Kitchen, {645, -367, 94}, 90, {42, 65, 12}, TEXT("Galley"));
        Stand(E::Intercom, {309, -366, 94}, 90, {33, 36, 22}, TEXT("Intercom"));
        Loose({467, -366, 94}, 87, {33, 47, 5}, TEXT("Tray"));
        Loose({747, -365, 94}, 93, {24, 24, 8}, TEXT("Food"));
        Stand(E::Drawer, {887, -378, 0}, 90, {70, 125, 94}, TEXT("Galley drawers"));
        Stand(E::Fridge, {1033, -373, 0}, 90, {79, 111, 210}, TEXT("Icebox"));
        Stand(E::Door, {235, 130, 0}, -90, {8, 122, 223}, TEXT("Cabin one"));
        Stand(E::Door, {602, 130, 0}, -90, {8, 122, 223}, TEXT("Cabin two"));
        Stand(E::Wardrobe, {221, 380, 0}, -90, {63, 115, 209}, TEXT("Wardrobe"));
        Stand(E::Cabinet, {593, 379, 0}, -90, {65, 114, 105}, TEXT("Linen cabinet"));
        Stand(E::Mirror, {977, 407, 104}, -90, {6, 109, 102}, TEXT("Vanity mirror"));
        Loose({1033, 356, 94}, -87, {18, 26, 9}, TEXT("Towel"));

        Stand(E::Service, {1490, 225, 102}, -90, {36, 59, 8}, TEXT("Bow service"));
        Loose({1477, 299, 102}, -52, {11, 11, 23}, TEXT("Drink"));
        Chair({2054, 338, 0}, -95);
        Chair({2054, -338, 0}, 95);
        Stand(E::Helm, {947, 0, 408}, 180, {43, 75, 38}, TEXT("Bridge controls"));
        Loose({943, 118, 408}, 166, {9, 14, 4}, TEXT("Key"));
        Loose({945, -126, 408}, 172, {8, 10, 25}, TEXT("Radio"));
        Chair({162, 349, 310}, 180);
        Chair({162, -349, 310}, 180);
        return Out;
    }
}
