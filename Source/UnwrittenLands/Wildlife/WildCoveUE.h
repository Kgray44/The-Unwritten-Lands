#pragma once
#include "CoreMinimal.h"
#include "WildEcology.h"

class AIsland;
class UHierarchicalInstancedStaticMeshComponent;

namespace Wilds
{
bool AdmitsHabitat(const AIsland& Land);
namespace Cove
{
bool Ready(const AIsland& Land,UHierarchicalInstancedStaticMeshComponent* Trees,
           UHierarchicalInstancedStaticMeshComponent* Stones);
TOptional<SiteConditions> Habitat(const AIsland& Land,FVector P,
                                  UHierarchicalInstancedStaticMeshComponent* Trees);
bool Pool(const AIsland& Land,FVector P,int32 Points);
double Browse(const AIsland& Land,FVector P);
}
}
