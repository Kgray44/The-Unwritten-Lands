// Portable reader for the same public profiles consumed by Biosphere.
#include "Verdant/Arbor/StandMeshes.h"
#include <cstdio>
#include <string_view>

using namespace Verdant::Arbor::Stand;
static_assert(!Find(0) && !MeshFor(9999));
static_assert(Find(101)->Intent==Collision::ExistingProxy && MeshFor(101)->Revision==3);
static_assert(Find(303)->Intent==Collision::RequiresAuthority);
static_assert(Find(205)->Class==Age::Fallen && MeshFor(205)->Compliance==0.);

int main()
{
    for (const auto& P : Forms)
    {
        const auto* M=MeshFor(P.Code);
        if (!M || Find(P.Code)!=&P || !(P.MinScale>0 && P.MaxScale>=P.MinScale &&
            P.CrownM>=P.RootM && P.RootM>0 && P.ClearanceM>=0 &&
            P.MaxGrade>0 && P.ReliefM>0 && P.TrunkRadiusM>0 && P.TrunkHeightM>0 &&
            P.MaxSalt>=0 && P.MaxSalt<=1 && M->Compliance>=0 && M->Compliance<=1)) return 1;
        for (const Range& R : {P.Moisture,P.Warmth,P.Sun,P.Drainage,P.Exposure})
            if (!(R.Min>=0 && R.Min<=R.Max && R.Max<=1)) return 2;
        for (const auto& Other : Forms)
            if (&P!=&Other && std::string_view(P.Species)==Other.Species &&
                std::string_view(P.Variant)==Other.Variant) return 3;
        if (M->ScreenSize[0]!=1. || M->Triangles[0]>26000) return 4;
        for (int L=1;L<4;++L)
            if (!M->Triangles[L] || M->Triangles[L]>=M->Triangles[L-1] ||
                !(M->ScreenSize[L]>0. && M->ScreenSize[L]<M->ScreenSize[L-1])) return 5;
        if (P.Intent==Collision::ExistingProxy && (P.TrunkRadiusM!=.16 || P.TrunkHeightM!=4.67))
            return 6;
        std::printf("%u %s %s %s %.6f %.6f %.6f %.6f %.6f %.6f\n",
            P.Code,P.Species,P.Variant,P.Stage,P.CrownM,P.RootM,P.ClearanceM,P.ReliefM,P.MinScale,P.MaxScale);
    }
}
