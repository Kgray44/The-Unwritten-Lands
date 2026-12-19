#pragma once
#include "Async/Async.h"
#include "Biosphere/Brakes.h"

namespace Verdant::Underwood
{
namespace W=Biosphere::Woodland;
using FStoneGrid=TMap<FIntPoint,TArray<FVector>>;

inline bool StoneAt(const FStoneGrid& RockCells,double X,double Y,double Radius)
{
    const FIntPoint Cell(FMath::FloorToInt(X/8.),FMath::FloorToInt(Y/8.));
    for (int J=-2;J<=2;++J)
    for (int I=-2;I<=2;++I)
        if (const auto* Rocks=RockCells.Find(Cell+FIntPoint(I,J)))
            for (const auto& R:*Rocks)
                if (FMath::Square(R.X-X)+FMath::Square(R.Y-Y)<FMath::Square(R.Z+Radius)) return true;
    return false;
}

// One pinned address for the entire chain. The ecological plans hold
// identity pointers to their predecessors, including rejected footprints.
// No component, actor, landscape or live query crosses the thread boundary.
struct FForestPlan
{
    W::Regeneration Prior;
    TUniquePtr<W::Thicket> Brush;
    TUniquePtr<W::AdvanceGrowth> Young;
    TUniquePtr<W::DryShade> Shade;
    TUniquePtr<W::Brakes> Ferns;
    FStoneGrid Stones;
    TAtomic<bool> Cancelled{false};
    double DurationMs=0.;

    bool OnStone(double X,double Y,double Radius) const
    {
        return StoneAt(Stones,X,Y,Radius);
    }

    template<class Layer,class... Inputs>
    bool Prepare(TUniquePtr<Layer>& Out,const W::Canopy& Trees,const W::World& Terrain,
                 uint64 Token,const Inputs&... Earlier)
    {
        if (Cancelled.Load()) return false;
        auto Next=MakeUnique<Layer>();
        if (!Next->Begin(Trees,Terrain,Token,Prior,Earlier...)) return false;
        while (!Next->Ready())
            if (Cancelled.Load() || !Next->Step(Trees,Terrain,Token,Prior,Earlier...,16)) return false;
        Out=MoveTemp(Next);
        return true;
    }

    bool Generate(const W::Canopy& Trees,const W::World& Terrain,uint64 Token)
    {
        while (!Prior.Ready())
            if (Cancelled.Load() || !Prior.Step(Trees,Terrain,Token,16)) return false;

        // Leave an unavailable optional tail to the usual serial fallback.
        if (!Prepare(Brush,Trees,Terrain,Token) ||
            !Prepare(Young,Trees,Terrain,Token,*Brush) ||
            !Prepare(Shade,Trees,Terrain,Token,*Brush,*Young)) return !Cancelled.Load();
        auto Last=MakeUnique<W::Brakes>();
        if (!Last->Begin(Trees,Terrain,Token,Prior,*Brush,*Young,*Shade,true)) return true;
        while (!Last->Ready())
        {
            if (Cancelled.Load()) return false;
            if (!Last->Step(Trees,Terrain,Token,Prior,*Brush,*Young,*Shade,*this,16)) return true;
        }
        Ferns=MoveTemp(Last);
        return true;
    }
};
}
