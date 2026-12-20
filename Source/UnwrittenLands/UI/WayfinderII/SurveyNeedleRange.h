#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"

namespace WayfinderII::SurveyHost::BranchAudit
{
// Necessary conditions for an initially stationary Zephyr needle in a
// constant wind. Drift.h applies the same positive relaxation to all
// three axes, so an interval bound on velocity / descent also holds for
// displacement / drop. No wet contact or crown release is granted here.
struct FNeedleRange
{
    FVector Along=FVector::ZeroVector,Across=FVector::ZeroVector;
    double Carry=0.,Swing=0.;
    int32 Tested=0,Possible=0,First=INDEX_NONE,Patch=INDEX_NONE,Face=INDEX_NONE;
    FVector Candidate=FVector::ZeroVector;
    double Best=1.e30;

    explicit FNeedleRange(FVector2D Wind)
    {
        const double Speed=Wind.Size();
        if (!(Speed>0.) || !FMath::IsFinite(Speed)) return;
        Along=FVector(Wind/Speed,0.);
        Across=FVector(-Along.Y,Along.X,0.);
        Carry=Speed*(.14*(.58+.81)/1.98);
        Swing=Speed*(.087/1.98);
    }

    bool Intersects(FVector Tip,FVector A,FVector B,FVector C,FVector& Point) const
    {
        if (!(Carry>0.)) return false;
        // Clip the whole wet face. A sliver can cross the envelope
        // without any of its vertices or the closest point inside.
        // Space for even alternating signs from floating-point roundoff.
        FVector P[14]={A-Tip,B-Tip,C-Tip},Q[14];
        int32 Count=3;
        const auto Keep=[&](FVector N)
        {
            int32 M=0;
            for (int32 J=0;J<Count;++J)
            {
                const FVector X=P[J],Y=P[(J+1)%Count];
                const double D=FVector::DotProduct(X,N),E=FVector::DotProduct(Y,N);
                if (D>=0.) Q[M++]=X;
                if ((D>0. && E<0.) || (D<0. && E>0.))
                    Q[M++]=X+(Y-X)*(D/(D-E));
            }
            Count=M;
            for (int32 J=0;J<Count;++J) P[J]=Q[J];
            return Count>0;
        };
        if (!Keep(Along) || !Keep(-Along-FVector::UpVector*Carry) ||
            !Keep(Across-FVector::UpVector*Swing) || !Keep(-Across-FVector::UpVector*Swing)) return false;
        FVector Middle=FVector::ZeroVector;
        for (int32 I=0;I<Count;++I) Middle+=P[I];
        Point=Tip+Middle/double(Count);
        return Point.Z<Tip.Z;
    }

    template<class Terrain>
    void Check(const Terrain& Ground,int32 Reach,const TArray<FVector>& Tips,
        FVector A,FVector B,FVector C,int32 Tile,int32 Triangle)
    {
        for (int32 I=0;I<Tips.Num();++I)
        {
            FVector P;
            ++Tested;
            if (!Intersects(Tips[I],A,B,C,P)) continue;
            const auto Site=Ground.Sample(P.X*.01,P.Y*.01);
            if (!Site || Site->Reach!=Reach) continue;
            ++Possible;
            const double Distance=FVector::DistSquared(Tips[I],P);
            if (Distance>=Best) continue;
            Best=Distance;
            First=I;
            Candidate=P;
            Patch=Tile;
            Face=Triangle;
        }
    }
};
}
#endif
