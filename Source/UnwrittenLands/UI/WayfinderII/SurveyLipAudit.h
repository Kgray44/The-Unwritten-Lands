#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "SurveyFoam.h"
#include "Camera/CameraTypes.h"

namespace WayfinderII::SurveyHost
{
// Diagnostic only. Nominal pinhole rays at the retained 1280x720 aperture.
// Read submitted positions and vertex opacity. No inference about the GPU
// depth buffer, material opacity, temporal accumulation or tonemapping.
struct FSurveyLipAudit
{
    int32 Tick=0;

    struct FHit
    {
        double Cm=1.e8,Row=-1.,Alpha=-1.;
        void Nearest(const FProcMeshSection* Section,FVector Eye,FVector Ray,bool Sheet=false)
        {
            if (!Section || !Section->bSectionVisible) return;
            const auto& F=Section->ProcIndexBuffer;
            const auto& V=Section->ProcVertexBuffer;
            for (int32 I=0;I+2<F.Num();I+=3)
            {
                const auto& A=V[F[I]];
                const auto& B=V[F[I+1]];
                const auto& C=V[F[I+2]];
                const FVector E=B.Position-A.Position,H=C.Position-A.Position;
                const FVector P=FVector::CrossProduct(Ray,H);
                const double Det=FVector::DotProduct(E,P);
                if (FMath::Abs(Det)<1.e-8) continue;
                const FVector T=Eye-A.Position;
                const double U=FVector::DotProduct(T,P)/Det;
                if (U<0. || U>1.) continue;
                const FVector Q=FVector::CrossProduct(T,E);
                const double W=FVector::DotProduct(Ray,Q)/Det;
                if (W<0. || U+W>1.) continue;
                const double Dist=FVector::DotProduct(H,Q)/Det;
                if (Dist<=0. || Dist>=Cm) continue;
                Cm=Dist;
                if (Sheet)
                {
                    constexpr uint32 Stride=FSurveyPlunge::Steps+1;
                    Row=(1.-U-W)*(F[I]%Stride)+U*(F[I+1]%Stride)+W*(F[I+2]%Stride);
                    Alpha=(1.-U-W)*A.Color.A+U*B.Color.A+W*C.Color.A;
                }
            }
        }
        double Result() const {return Cm==1.e8 ? -1. : Cm;}
    };

    void Sample(const FMinimalViewInfo& View,FVector Origin,const FSurveyFoam& Foam,
        const TArray<TWeakObjectPtr<UProceduralMeshComponent>>& Floor,UProceduralMeshComponent* Rock)
    {
        if (Tick<=0 || Tick>19) return;
        const int32 N=Tick++;
        if (N!=4 && N!=13 && N!=18) return;
        auto* Film=Foam.Film.Get();
        const auto Ready=[&](UProceduralMeshComponent* M){
            return M && M->IsRegistered() && M->IsVisible() &&
                M->GetComponentTransform().Equals(FTransform(Origin),.001);
        };
        if (Foam.SourceSeed!=17437 || !Ready(Film) || !Ready(Rock) ||
            FMath::Abs(View.FOV-83.f)>.01f || !Foam.Jet.Active) return;
        const FVector Eye=View.Location-Origin;
        const double Focal=640./FMath::Tan(FMath::DegreesToRadians(double(View.FOV)*.5));
        for (int32 Y:{66,73,81})
        for (int32 X:{206,217,228})
        {
            const auto Dir=View.Rotation.RotateVector(FVector(Focal,X-639.5,359.5-Y).GetSafeNormal());
            FHit Veil,Water,Stone;
            Veil.Nearest(Film->GetProcMeshSection(1),Eye,Dir,true);
            Stone.Nearest(Rock->GetProcMeshSection(0),Eye,Dir);
            for (const auto& Weak:Floor)
            {
                auto* Mesh=Weak.Get();
                if (!Ready(Mesh)) return;
                const auto Read=[&](int32 Slot,FHit& Hit){
                    const auto* Part=Mesh->GetProcMeshSection(Slot);
                    if (Part && Part->SectionLocalBox.ComputeSquaredDistanceToPoint(Foam.Jet.Lip)<FMath::Square(2700.))
                        Hit.Nearest(Part,Eye,Dir);
                };
                Read(0,Stone);
                Read(1,Water);
                Read(2,Stone);
            }
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_LIP tick=%d x=%d y=%d time=%.5f veil=%.3f row=%.4f alpha=%.3f water=%.3f rock=%.3f position=%s rotation=%s fov=%.2f"),
                N,X,Y,Foam.Time,Veil.Result(),Veil.Row,Veil.Alpha,Water.Result(),Stone.Result(),
                *View.Location.ToString(),*View.Rotation.ToString(),View.FOV);
        }
    }
};
}
#endif
