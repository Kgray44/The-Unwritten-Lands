#pragma once
#include "PilotMasks.h"

namespace Verdant::Biosphere::Regional
{
struct PilotGroup
{
    std::uint32_t Form;
    int First,Count;
};

// Borrow the result only after Resolve succeeds. Copy into the existing
// writer's staging area before releasing the pilot. Group spans refer
// to tree rows only. IDs never derive from their position in a group.
class PilotBatch
{
    friend class Pilot;
    std::vector<Tree> Stems;
    std::vector<Plant> Herbs;
    std::array<PilotGroup,16> Families{};
    int Used=0;
    PilotArea Area=PilotArea::Opening;
public:
    bool IsExtension() const {return Area==PilotArea::West;}
    int TileCount() const {return IsExtension() ? ExtensionTiles : RouteTiles;}
    Ticket Input{};
    int Physical=0;
    std::array<HerbMix,RouteTiles> HabitatMix{};
    std::span<const Tree> Trees() const {return Stems;}
    std::span<const Plant> Plants() const {return Herbs;}
    std::span<const PilotGroup> Groups() const {return {Families.data(),std::size_t(Used)};}
    std::size_t Bytes() const {return Stems.capacity()*sizeof(Tree)+Herbs.capacity()*sizeof(Plant);}
};
}
