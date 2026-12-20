#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "InstalledWindfallUE.h"
#include "Survivor.h"

namespace Verdant::Relics::BarkPath
{
// One separate spruce beside the actual standing 101. Local cm for
// resident CPU triangles. The V08 spruce carrying 455 is excluded.
using Tri=NurseLog::Installed::FTri;
inline constexpr double X0=300.,X1=345.,Y0=-13.5,Y1=10.5,Middle=-1.5;
inline constexpr double Grade=-.02056,Across=-.0848;
inline constexpr double Height(double X,double Y){return 39.784+Grade*(X-X0)+Across*(Y-Middle);}
inline Point Datum(const Frame& Pose,double Xcm,double Ycm)
{
    return Pose.At(Xcm*.01,Ycm*.01,Height(Xcm,Ycm)*.01);
}

struct FLevel
{
    struct FInterval {double Start,End;};
    TArray<FInterval> Left,Right,LeftInner,RightInner;
    double PeakCm=-1.e6,NormalZ=1.,ErrorCm=0.;
    bool Valid=true;

    // Clip the complete triangle, including both sides, pegs and
    // narrow projections whose three vertices all lie outside.
    void Add(const Tri& Face)
    {
        if (!Valid) return;
        FVector P[8]{Face[0],Face[1],Face[2]},Q[8];
        int32 Count=3;
        const auto Cut=[&](const auto& Side){
            int32 N=0;
            for (int32 I=0;I<Count;++I)
            {
                const auto A=P[I],B=P[(I+1)%Count];
                const double U=Side(A),V=Side(B);
                if (U>=0.) Q[N++]=A;
                if ((U<0. && V>0.) || (U>0. && V<0.)) Q[N++]=A+(B-A)*(U/(U-V));
            }
            Count=N;
            for (int32 I=0;I<N;++I) P[I]=Q[I];
        };
        Cut([](FVector A){return A.X-X0;});
        Cut([](FVector A){return X1-A.X;});
        Cut([](FVector A){return A.Y-Y0;});
        Cut([](FVector A){return Y1-A.Y;});
        if (!Count) return;
        const auto Rise=[](FVector A){return A.Z-Height(A.X,A.Y);};
        for (int32 I=0;I<Count;++I) PeakCm=FMath::Max(PeakCm,Rise(P[I]));
        if (!(PeakCm<=.8)) {Valid=false;return;}

        // UE source faces are clockwise. Use the actual face normal,
        // not an authored shading normal or a collision cylinder.
        const FVector N=FVector::CrossProduct(Face[2]-Face[0],Face[1]-Face[0]).GetSafeNormal();
        const auto Rail=[&](double Y,TArray<FInterval>& Rows){
            double MinX=1.e6,MaxX=-1.e6,Low=1.e6,High=-1.e6;
            const auto Take=[&](FVector A){
                MinX=FMath::Min(MinX,A.X); MaxX=FMath::Max(MaxX,A.X);
                Low=FMath::Min(Low,Rise(A)); High=FMath::Max(High,Rise(A));
            };
            for (int32 I=0;I<Count;++I)
            {
                const auto A=P[I],B=P[(I+1)%Count];
                if (A.Y==Y) Take(A);
                if ((A.Y-Y)*(B.Y-Y)<0.) Take(A+(B-A)*((Y-A.Y)/(B.Y-A.Y)));
            }
            if (High<-.8 || MaxX<MinX) return;
            if (!(N.Z>=.935 && Low>=-.8)) {Valid=false;return;}
            NormalZ=FMath::Min(NormalZ,N.Z);
            ErrorCm=FMath::Max(ErrorCm,FMath::Max(-Low,High));
            Rows.Add(FInterval{MinX,MaxX});
        };
        Rail(Middle-3.4,Left);
        Rail(Middle+3.4,Right);
        Rail(Middle-3.38,LeftInner);
        Rail(Middle+3.38,RightInner);
    }
    static bool Complete(TArray<FInterval>& Spans)
    {
        Spans.Sort([](const auto& A,const auto& B){return A.Start<B.Start;});
        double X=X0;
        for (const auto& S:Spans)
        {
            if (S.Start>X+1.e-7) return false;
            X=FMath::Max(X,S.End);
        }
        return X>=X1-1.e-7;
    }
    bool Check(){return Valid && Complete(Left) && Complete(Right) && Complete(LeftInner) && Complete(RightInner);}
};

struct FReport
{
    int32 Levels=0;
    double PeakCm=-1.e6,NormalZ=1.,ErrorCm=0.;
    bool StaticClear=false,PawnClear=false;
};
// Current must use Survivor::Current and the actual unaltered standing
// and fallen instances on the same generation. Never grant a resident
// from this report. Wilds owns all paw, motion and transfer tests.
template<class Verify>
bool Check(const Bodies::FHost& Host,const Survivor::Pair& Pair,const Verify& Current,FReport& Out)
{
    Out={};
    if (!IsInGameThread() || !Bodies::Trial3303::Selected ||
        Pair.Fallen.Id!=Survivor::SpruceLog || Pair.Fallen.Code!=Uprooted ||
        Pair.Standing.Id!=876185976927ull || Pair.Standing.Form!=101 ||
        Pair.Fallen.Neighbour!=Pair.Standing.Id || !Host.Current(Pair.Generation) ||
        Current(Pair)!=true) return false;
    const auto Body=NurseLog::Locate(Host,Pair.Fallen.Id,Uprooted);
    FTransform T;
    if (!Body || Body->Pose!=Pair.Fallen.Bed.Pose ||
        !Body->Component->GetInstanceTransform(Body->Instance,T,true) ||
        !T.IsValid() || !T.GetScale3D().Equals(FVector::OneVector,.00001)) return false;
    for (int32 L=0;L<4;++L)
    {
        FLevel Row;
        if (!NurseLog::Installed::Faces(Body->Component->GetStaticMesh(),L,
            [&](const Tri& F){Row.Add(F);}) || !Row.Check()) return false;
        Out.PeakCm=FMath::Max(Out.PeakCm,Row.PeakCm);
        Out.NormalZ=FMath::Min(Out.NormalZ,Row.NormalZ);
        Out.ErrorCm=FMath::Max(Out.ErrorCm,Row.ErrorCm);
        ++Out.Levels;
    }
    // Enclose all eight corners of the sheared clearance box, with
    // its bottom parallel to the plane above the allowed bark relief.
    const FQuat Axes=FRotationMatrix::MakeFromXZ(FVector(1.,0.,Grade),FVector(-Grade,-Across,1.)).ToQuat();
    FBox Bounds(ForceInit);
    for (double X:{X0,X1}) for (double Y:{Y0,Y1}) for (double Z:{.8,35.8})
        Bounds+=Axes.UnrotateVector(FVector(X,Y,Height(X,Y)+Z));
    const auto Centre=T.TransformPosition(Axes.RotateVector(Bounds.GetCenter()));
    const auto Rotation=T.GetRotation()*Axes;
    const auto Box=FCollisionShape::MakeBox(Bounds.GetExtent()+FVector(.001));
    auto* Level=Body->Component->GetWorld();
    if (!Level) return false;
    FCollisionObjectQueryParams Static;
    Static.AddObjectTypesToQuery(ECC_WorldStatic);
    Out.StaticClear=!Level->OverlapAnyTestByObjectType(Centre,Rotation,Static,Box);
    Out.PawnClear=!Level->OverlapBlockingTestByChannel(Centre,Rotation,ECC_Pawn,Box);
    return Out.StaticClear && Out.PawnClear && Host.Current(Pair.Generation) && Current(Pair)==true;
}
}
#endif
