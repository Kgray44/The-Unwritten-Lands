#pragma once

#include <array>
#include <cstdint>

namespace Ingenuity
{
// Socket numbers are permanent within a Homestead structure GUID. The fixture
// permits one device per mount. Only matched, unoccupied pairs can snap.
enum class Domain { Support, Stage, Penstock, Rotation, Linear, DC, Control };
enum class Part : int { Bed=1, Runner, Hoist, Dynamo };
struct Socket
{
    int Id;
    Part Owner;
    Domain Type;
    bool Output;
    int Xcm, Ycm, Zcm; // local to the bed
    const char* Label;
};

inline constexpr std::array Ports = {
    Socket{1, Part::Bed, Domain::Support, true, 0,-65,10, "Runner seat"},
    Socket{2, Part::Runner, Domain::Support, false, 0,-65,10, "Bearing foot"},
    Socket{3, Part::Bed, Domain::Penstock, true, 0,-117,150, "Gate outlet"},
    Socket{4, Part::Runner, Domain::Penstock, false, 0,-117,150, "Runner inlet"},
    Socket{5, Part::Runner, Domain::Stage, true, 0,-100,85, "Return"},
    Socket{6, Part::Bed, Domain::Stage, false, 0,-100,85, "Tail tank"},
    Socket{7, Part::Runner, Domain::Rotation, true, -45,-65,105, "Shaft"},
    Socket{8, Part::Hoist, Domain::Rotation, false, -45,-65,105, "Gearbox"},
    Socket{9, Part::Hoist, Domain::Rotation, true, -16,15,105, "Power takeoff"},
    Socket{10, Part::Dynamo, Domain::Rotation, false, -16,15,105, "Generator"},
    Socket{11, Part::Dynamo, Domain::DC, true, -16,67,105, "24 V feed"},
    Socket{12, Part::Dynamo, Domain::DC, false, -16,67,105, "Switch"},
    Socket{13, Part::Hoist, Domain::Linear, true, -10,115,215, "Lift line"},
    Socket{14, Part::Hoist, Domain::Linear, false, -10,115,215, "Hook"}
};

using Edge = std::array<int,2>;
inline constexpr std::array Links = { Edge{1,2}, Edge{3,4}, Edge{5,6}, Edge{7,8},
                                      Edge{9,10}, Edge{11,12}, Edge{13,14} };

struct Network
{
    unsigned Used = 0;
    bool Connect(int From, int To)
    {
        if (From<1 || To<1 || From>int(Ports.size()) || To>int(Ports.size())) return false;
        const auto& A=Ports[From-1];
        const auto& B=Ports[To-1];
        const unsigned Pair=(1u<<From)|(1u<<To);
        if ((Used&Pair) || !A.Output || B.Output || A.Type!=B.Type ||
            A.Xcm!=B.Xcm || A.Ycm!=B.Ycm || A.Zcm!=B.Zcm) return false;
        Used|=Pair;
        return true;
    }
};

// A versioned, ordered assembly recipe. Topology changes only on construction.
inline constexpr int DefinitionVersion=1;
inline bool Fits(int Parts)
{
    if (Parts<0 || Parts>4) return false;
    Network Graph;
    for (const auto& Link : Links)
    {
        const int Out=int(Ports[Link[0]-1].Owner), In=int(Ports[Link[1]-1].Owner);
        if (Out<=Parts && In<=Parts && !Graph.Connect(Link[0],Link[1])) return false;
    }
    return true;
}
}
