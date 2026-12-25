#pragma once
#include "CoreMinimal.h"
#include "Math/Float16.h"
#include "ProceduralMeshComponent.h"
namespace WildwoodStudio {
// Read actual registered procedural section, not an analytic replacement.
// Float16 models UE default static-mesh texcoord encoding; NOT GPU capture.
inline bool SlopeFaceWitness(const FProcMeshSection* Section)
{
    if(!Section||Section->ProcIndexBuffer.Num()%3!=0)return false;
    const FVector2D Focus(-20000.,16800.);constexpr double RadiusCm=1800.;
    unsigned Faces=0,Degenerate=0,OverOne=0,OverTwo=0,OverFour=0,HalfChanged=0;
    double MaxStretch=0.,MaxGrade=0.,MaxUVError=0.,MaxHalfError=0.,MaxNormalDelta=0.,Area=0.;
    for(int32 I=0;I<Section->ProcIndexBuffer.Num();I+=3){
        const auto IA=Section->ProcIndexBuffer[I],IB=Section->ProcIndexBuffer[I+1],IC=Section->ProcIndexBuffer[I+2];
        if(!Section->ProcVertexBuffer.IsValidIndex(int32(IA))||!Section->ProcVertexBuffer.IsValidIndex(int32(IB))||!Section->ProcVertexBuffer.IsValidIndex(int32(IC)))return false;
        const auto& A=Section->ProcVertexBuffer[int32(IA)];const auto& B=Section->ProcVertexBuffer[int32(IB)];const auto& C=Section->ProcVertexBuffer[int32(IC)];
        const FVector Center=(A.Position+B.Position+C.Position)/3.;
        if(FVector2D::Distance(FVector2D(Center.X,Center.Y),Focus)>RadiusCm)continue;
        ++Faces;
        for(const auto* V:{&A,&B,&C}){
            const FVector2D Expected(V->Position.X/200.,V->Position.Y/200.);
            MaxUVError=FMath::Max(MaxUVError,FVector2D::Distance(Expected,V->UV0)*200.);
            const FVector2D Half(FFloat16(float(V->UV0.X)).GetFloat(),FFloat16(float(V->UV0.Y)).GetFloat());
            const double Err=FVector2D::Distance(Half,V->UV0)*200.;
            MaxHalfError=FMath::Max(MaxHalfError,Err);HalfChanged+=unsigned(Err>1.e-6);
        }
        const FVector Cross=FVector::CrossProduct(B.Position-A.Position,C.Position-A.Position);
        const double Area2=Cross.Size(),Z=FMath::Abs(Cross.Z);
        if(Z<=1.e-8||Area2<=1.e-8){++Degenerate;continue;}
        const double Stretch=Area2/Z,Grade=FMath::Sqrt(Cross.X*Cross.X+Cross.Y*Cross.Y)/Z;
        const FVector N=Cross.GetSafeNormal()*(Cross.Z<0.?-1.:1.);
        const FVector Smooth=(A.Normal+B.Normal+C.Normal).GetSafeNormal();
        MaxNormalDelta=FMath::Max(MaxNormalDelta,FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(N,Smooth),-1.,1.))));
        Area+=Area2*.5/10000.;MaxStretch=FMath::Max(MaxStretch,Stretch);MaxGrade=FMath::Max(MaxGrade,Grade);
        OverOne+=unsigned(Grade>1.);OverTwo+=unsigned(Grade>2.);OverFour+=unsigned(Grade>4.);
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SLOPE_FACE_WITNESS faces=%u degenerate=%u area_m2=%.5f grade_gt1=%u grade_gt2=%u grade_gt4=%u max_grade=%.6f max_planar_stretch=%.6f uv_error_cm=%.9f half_uv_changed=%u half_uv_max_error_cm=%.9f face_smooth_normal_delta_deg=%.6f actual_cpu_mesh=1 gpu_uv_readback=0"),Faces,Degenerate,Area,OverOne,OverTwo,OverFour,MaxGrade,MaxStretch,MaxUVError,HalfChanged,MaxHalfError,MaxNormalDelta);
    return Faces>0&&Degenerate==0&&MaxUVError<=.001;
}
}
