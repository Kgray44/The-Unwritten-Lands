#pragma once

#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Terra/BoulderSupport.h"

namespace Verdant
{
// Resolve once per pass, before either channel fitting or physical placement.
// The rim coordinates belong only to the original fitted mesh.
inline bool CheckStoneSupport(int32 Recipe,const UStaticMesh* Mesh)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    return Recipe==8 && Mesh && FParse::Param(FCommandLine::Get(),TEXT("ValleyFooting")) &&
        Mesh->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/SM_BoulderFit.SM_BoulderFit");
#else
    (void)Recipe;
    (void)Mesh;
    return false;
#endif
}
}
