#pragma once

#include "WaterQuery.h"

namespace Confluence::HullV1
{
// Call on the game thread. Points are vertical, non-overlapping hull
// columns. Sample at the keel, with the top given as a distance in SI.
inline constexpr int32 Limit=16;
struct FColumn
{
    FVector BottomWorldCm=FVector::ZeroVector;
    double HeightM=0.;
};
struct FContact
{
    FWaterQuery Water;
    double ClearanceM=0.; // signed keel to bed
    double ImmersedM=0.;  // bed-clipped, never counts solid ground
    TOptional<double> CentreZMetres;
};
struct FBatch
{
    FContact Points[Limit];
    int32 Count=0;
};

inline bool Clip(const FColumn& Column,const FWaterQuery& Water,FContact& Out)
{
    Out={};
    if (Column.BottomWorldCm.ContainsNaN() || !FMath::IsFinite(Column.HeightM) ||
        Column.HeightM<=0. || Water.Body==EBody::Outside || !Water.World.IsValid() ||
        !FMath::IsFinite(Water.ServerSeconds) || !FMath::IsFinite(Water.BedM)) return false;
    const double Bottom=Column.BottomWorldCm.Z*.01;
    const double Top=Bottom+Column.HeightM;
    const double Gap=Bottom-Water.BedM;
    if (!FMath::IsFinite(Top) || !FMath::IsFinite(Gap) || Top<=Bottom) return false;
    if (Water.Body!=EBody::Dry)
    {
        if (!Water.SurfaceM.IsSet() || !FMath::IsFinite(*Water.SurfaceM) ||
            *Water.SurfaceM<Water.BedM) return false;
        const double Low=FMath::Max(Bottom,Water.BedM);
        Out.ImmersedM=FMath::Clamp(FMath::Min(Top,*Water.SurfaceM)-Low,0.,Column.HeightM);
        if (Out.ImmersedM>0.) Out.CentreZMetres=Low+.5*Out.ImmersedM;
    }
    Out.ClearanceM=Gap;
    Out.Water=Water;
    return true;
}

inline bool Sample(const AIsland& Island,const FGuid ExpectedWorld,
                   TConstArrayView<FColumn> Columns,FBatch& Out)
{
    Out={};
    if (!IsInGameThread() || !ExpectedWorld.IsValid() || !Island.Ready ||
        Island.WorldId!=ExpectedWorld || Columns.IsEmpty() || Columns.Num()>Limit) return false;
    for (const FColumn& Column:Columns)
    {
        if (Column.BottomWorldCm.ContainsNaN()) { Out={}; return false; }
        const FWaterQuery Q=At(Island,Column.BottomWorldCm);
        if (Q.World!=ExpectedWorld || (Out.Count && Q.ServerSeconds!=Out.Points[0].Water.ServerSeconds)
            || !Clip(Column,Q,Out.Points[Out.Count]))
        {
            Out={};
            return false;
        }
        ++Out.Count;
    }
    return true;
}
}
