#pragma once

#include "CoreMinimal.h"

class UProceduralMeshComponent;

namespace Radiance
{
#if !UE_BUILD_SHIPPING
// Game thread. Track identifies the final displayed section, never a solver step.
// Give each object a stable numbered tag. Call again on reset or replacement.
// Lead denotes the first vertex of an eight-sided ring. Other tags denote a vertex.
void Start();
void Stop();
void Track(const UProceduralMeshComponent* Mesh, int32 Section, int32 Vertex,
           FName Tag, bool bReset = false);
#endif
}
