#pragma once
#include "../../../Source/UnwrittenLands/CoastField.h"

namespace TerraTest
{
struct Guid {Coast::U32 A,B,C,D; bool operator==(const Guid&) const=default;};
struct Probe
{
    struct { Guid World; int RecipeVersion; Coast::U32 TerrainDigest,Seed; int AuthoredRevision; float RadiusM,ReliefM; } RegionKey;
    enum class Kind { Dry, Channel };
    struct { Guid World; Kind Body=Kind::Dry; double DepthM=0.,BedM=0.,Wetness=0.; } Water;
    enum class Origin { Missing, Derived, ArtisticProxy };
    struct Value { double Number=0.; Origin Source=Origin::Missing; unsigned Revision=0; };
    Value SoilMoisture{},Exposure{},Drainage{},Sediment{};
    struct { double X,Y,Z; } LocalM;
    struct { double X=0.,Y=0.,Z=1.; } GroundNormal{};
};
}
