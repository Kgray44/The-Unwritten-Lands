#include "Dugout.h"
#include "Waterline.h"
#include "../Horizon.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace Driftwood
{
// Planked shell with contrasting strakes, ribs and inlaid gunwales.
// Use an existing project-owned vertex-colour surface, with a separate lower skin.
struct Joinery
{
    TArray<FVector> Vertices,Normals;
    TArray<FVector2D> UV;
    TArray<int32> Indices;
    TArray<FLinearColor> Colors;

    void Face(FVector A,FVector B,FVector C,FVector D,FLinearColor Color)
    {
        const int Base=Vertices.Num();
        const FVector Normal=((B-A)^(C-A)).GetSafeNormal();
        Vertices.Append({A,B,C,D});
        UV.Append({{A.X*.001,A.Z*.035},{B.X*.001,B.Z*.035},{C.X*.001,C.Z*.035},{D.X*.001,D.Z*.035}});
        for (int I=0;I<4;++I)
        {
            Normals.Add(Normal);
            Colors.Add(Color);
        }
        Indices.Append({Base,Base+2,Base+1,Base,Base+3,Base+2});
    }
    void Slat(FVector A,FVector B,FVector C,FVector D,FVector Offset,FLinearColor Color)
    {
        if ((((B-A)^(C-A))|Offset)<0.) Swap(B,D);
        Face(A+Offset,B+Offset,C+Offset,D+Offset,Color);
        Face(D,C,B,A,Color*.82f);
        const FVector P[]={A,B,C,D,A};
        for (int I=0;I<4;++I) Face(P[I],P[I+1],P[I+1]+Offset,P[I]+Offset,Color*.91f);
    }
    void Box(FVector C,FVector R,FLinearColor Color)
    {
        const FVector A=C-R, X(2.*R.X,0,0),Y(0,2.*R.Y,0);
        Slat(A,A+X,A+X+Y,A+Y,FVector(0,0,2.*R.Z),Color);
    }
    void Finish(UProceduralMeshComponent* Part,UMaterialInterface* Surface,int32 Layer=0)
    {
        Part->CreateMeshSection_LinearColor(Layer,Vertices,Indices,Normals,UV,Colors,{},false,false);
        if (Surface) Part->SetMaterial(Layer,Surface);
    }
};
}

void ADugout::RigGeometry()
{
    const FLinearColor Ash(.63f,.36f,.142f), Pitch(.085f,.026f,.011f), Blue(.015f,.095f,.106f);
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/UnwrittenLands/Characters/M_TrailCanvas.M_TrailCanvas"));
    Driftwood::Joinery Craft;
    // Stations follow a rising keel. Quadratic vertical spacing resolves
    // the tight turn at the garboard without a single flat bottom polygon.
    auto Body=[](double X,double U,double Side)
    {
        const Driftwood::Section S(X*.01);
        const double H=U*U;
        return FVector(X,Side*100.*S.beam*Driftwood::Section::breadth(H),100.*S.z(H));
    };
    auto Inside=[&](double X,double U,double Side)
    {
        FVector P=Body(X,U,Side);
        P.Y-=Side*FMath::Min(1.65,FMath::Abs(P.Y)*.55);
        P.Z+=1.7*(1.-U);
        return P;
    };
    auto Normal=[&](double X,double U,double Side)
    {
        const FVector Tangent=Body(X+.05,U,Side)-Body(X-.05,U,Side);
        const FVector Rise=Body(X,FMath::Min(1.,U+.002),Side)-Body(X,FMath::Max(0.,U-.002),Side);
        return (Side*(Rise^Tangent)).GetSafeNormal();
    };
    constexpr int Runs=60, Courses=19;
    const FLinearColor Heart(.32f,.095f,.028f);
    // The lower strakes share their edge vertices. Only this small
    // section updates as the water crosses the planking.
    namespace Wet=Driftwood::WetWood;
    static_assert(Runs==Wet::Runs);
    Driftwood::Joinery Belly;
    for (double Side:{-1.,1.})
    for (int N=0;N<=Runs;++N)
    for (int J=0;J<=Wet::Courses;++J)
    {
        const double X=-234.+468.*N/Runs,U=double(J)/Courses;
        const FVector P=Body(X,U,Side);
        const int K=Belly.Vertices.Add(P);
        Belly.Normals.Add(Normal(X,U,Side));
        Belly.UV.Add({X*.001,P.Z*.035});
        Belly.Colors.Add((J<5 ? Heart:Cedar)*float(.89+.055*FMath::Sin(4.3*J)+.04*FMath::Cos(.25*N+.52*J)));
        if (N && J)
        {
            const int A=K-Wet::Stride-1,B=K-1,D=K-Wet::Stride;
            if (Side>0.) Belly.Indices.Append({A,K,D,A,B,K});
            else Belly.Indices.Append({A,K,B,A,D,K});
        }
    }
    Belly.Finish(Timber,Surface,1);
    Skin=MoveTemp(Belly.Vertices);
    DryTone=MoveTemp(Belly.Colors);
    Moisture.SetNumZeroed(Skin.Num());
    Stain.SetNumZeroed(Skin.Num());
    for (int N=0;N<Runs;++N)
    {
        const double A=-234.+468.*N/Runs,B=-234.+468.*(N+1)/Runs;
        for (double Side:{-1.,1.})
        {
            for (int J=0;J<Courses;++J)
            {
                const double Lo=double(J)/Courses,Hi=double(J+1)/Courses;
                const FVector P=Body(A,Lo,Side),Q=Body(B,Lo,Side),R=Body(B,Hi,Side),S=Body(A,Hi,Side);
                const auto Hue=J==17 ? Blue : J==16 ? Ash : J<5 ? Heart :
                    Cedar*float(.89+.095*FMath::Sin(4.3*J)+.04*FMath::Cos(.25*N+.52*J));
                // Long continuous planks. Share the analytic direction at
                // every seam so sunlight travels smoothly around the bilge.
                if (J>=Wet::Courses)
                {
                    const int First=Craft.Vertices.Num();
                    if (Side>0.) Craft.Face(P,S,R,Q,Hue);
                    else Craft.Face(P,Q,R,S,Hue);
                    Craft.Normals[First]=Normal(A,Lo,Side);
                    Craft.Normals[First+1]=Side>0. ? Normal(A,Hi,Side):Normal(B,Lo,Side);
                    Craft.Normals[First+2]=Normal(B,Hi,Side);
                    Craft.Normals[First+3]=Side>0. ? Normal(B,Lo,Side):Normal(A,Hi,Side);
                }
                const auto IA=Inside(A,Lo,Side),IB=Inside(B,Lo,Side),IC=Inside(B,Hi,Side),ID=Inside(A,Hi,Side);
                if (Side>0.) Craft.Face(IA,IB,IC,ID,Cedar*.79f);
                else Craft.Face(IA,ID,IC,IB,Cedar*.79f);
                if (N%4==2 && N>3 && N<Runs-4 && ID.Z>=12.)
                {
                    const FVector Rib(-2.6,0.,0.);
                    Craft.Slat(IA,IA+Rib,ID+Rib,ID,{0,-Side*1.35,.35},Ash);
                }
            }
            const FVector Edge(0,Side*2.4,0),P=Body(A,1,Side),Q=Body(B,1,Side);
            Craft.Slat(P-Edge,Q-Edge,Q+Edge,P+Edge,{0,0,2.},Ash);
            // A narrow lower rubbing strake follows the curvature aft.
            const FVector TrimA=Body(A,.876,Side),TrimB=Body(B,.876,Side);
            const FVector Rise(0.,0.,.75);
            Craft.Slat(TrimA,TrimB,TrimB+Rise,TrimA+Rise,{0.,Side*.55,0.},Pitch);
        }
        // Four inset longitudinal floorboards follow the rocker at the
        // stems. They sit above the immersed belly, below the seat tops.
        if (FMath::Abs((A+B)*.5)<188.)
        {
            auto Sole=[](double X,int J)
            {
                const Driftwood::Section S(X*.01);
                const double H=FMath::Max(.13,S.rocker+.045);
                return FVector(X,(S.width(H)*100.-1.)*(J*.5-1.),100.*H-1.5);
            };
            for (int J=0;J<4;++J)
                Craft.Slat(Sole(A,J),Sole(B,J),Sole(B,J+1),Sole(A,J+1),{0.,0.,1.5},J%2 ? Cedar:Heart);
        }
    }
    for (double X:{-82.,0.,82.})
    {
        for (int J=-2;J<=2;++J)
            Craft.Box({X+J*4.3,0.,29.8},{2.,Body(X,.84,1).Y-2.,1.2},J%2 ? Ash:Cedar);
        for (double S:{-1.,1.}) Craft.Box({X,S*31.,27.},{12.,2.1,1.7},Pitch);
    }
    for (double S:{-1.,1.})
    {
        Craft.Box({S*149.,0.,40.},{2.,Body(149.,.93,1).Y-1.5,2.},Ash);
        // Narrow swept end caps replace the square stem posts.
        for (int I=0;I<8;++I)
        {
            const double A=S*(187.2+5.85*I),B=S*(187.2+5.85*(I+1));
            Craft.Slat(Body(A,1,-1),Body(B,1,-1),Body(B,1,1),Body(A,1,1),{0,0,1.25},I%2 ? Cedar:Heart);
        }
        const FVector A=Body(234.*S,0.,1.),B=Body(234.*S,1.,1.);
        Craft.Box({S*233.95,0.,(A.Z+B.Z)*.5+.8},{.85,1.45,(B.Z-A.Z)*.5+1.6},Heart);
    }
    Craft.Finish(Timber,Surface);
    Driftwood::Joinery Blade;
    Blade.Box({0,0,66},{1.55,1.55,54},Ash);
    Blade.Box({0,0,120},{1.8,6.,1.7},Pitch);
    for (int I=0;I<8;++I)
    {
        auto Edge=[](int J,double Side)
        {
            return FVector(-.75,Side*Driftwood::Stroke::WidthCm[J],-20.+5.*J);
        };
        Blade.Slat(Edge(I,-1),Edge(I,1),Edge(I+1,1),Edge(I+1,-1),{1.5,0,0},I==1 ? Blue:Cedar);
    }
    for (auto* Part:{Oar[0].Get(),Oar[1].Get()}) Blade.Finish(Part,Surface);
    Driftwood::Joinery Lug;
    Lug.Box({0,0,159.},{2.6,2.6,148.},Ash);
    Lug.Box({-62,0,129},{65.,2.,2.},Pitch);
    for (int I=0;I<10;++I)
    {
        const double X=-12.*I;
        Lug.Slat({X,0,132},{X-12,0,132},{X-12,0,280.+X*.35},{X,0,284.2+X*.35},
                 {0,.6,0},I==8 ? Blue:FLinearColor(.78f,.68f,.48f));
    }
    Lug.Finish(Sail,Surface);
    Sail->SetRelativeLocation({127.,0.,0.});
}

void ADugout::RefreshCedar()
{
    namespace Wet=Driftwood::WetWood;
    if (Skin.Num()!=Wet::Vertices) return;
    const double Now=GetWorld()->GetTimeSeconds();
    const bool StainDue=Now>=LastStain+Wet::Seconds;
    const bool Live=GetNetMode()==NM_Standalone && Crew() && RimStamp>=0. && RimStamp==Clock();
    const bool DrawRim=Live && Now+1.e-5>=LastRim+1./30.;
    if (!StainDue && !DrawRim) return;
    TRACE_CPUPROFILER_EVENT_SCOPE(Driftwood_WetWood);
    const double Dt=LastStain<0. ? Wet::Seconds:Now-LastStain;
    if (StainDue) LastStain=Now;
    if (DrawRim) LastRim=Now;
    if (RimGain.IsEmpty()) RimGain.SetNumZeroed(2*(Wet::Runs+1));
    const FVector Up=Timber->GetComponentQuat().UnrotateVector(FVector::UpVector);
    namespace Edge=Driftwood::Waterline;
    const auto* Coast=Island();
    const bool Visible=Coast && Coast->SprayMaterial && Coast->SprayDensity>0.f &&
        WaterlineContrast>0.f && FApp::CanEverRender();
    const bool Present=Visible && (!Live || DrawRim);
    if (!StainDue && !Visible) return;
    const bool Create=WaterEdge.IsEmpty();
    if (Present && Create)
    {
        WaterEdge.Init(FVector::ZeroVector,Edge::Vertices);
        WaterTone.Init(FColor::Transparent,Edge::Vertices);
    }
    if (!Visible && !Create && Timber->IsMeshSectionVisible(2)) Timber->SetMeshSectionVisible(2,false);
    struct Rim
    {
        FVector Point=FVector::ZeroVector;
        double Fade=0.,Fresh=0.,Glint=0.;
    };
    const double Day=Visible ? Coast->DaylightWeight():0.;
    Rim End[2]{};
    bool Changed=false;
    int Low=0,Spans=0;
    for (int Side=0;Side<2;++Side)
    for (int N=0;N<=Wet::Runs;++N)
    {
        const double Level=Live ? Wet::rimHeightCm(RimCm,Side,N):Wet::heightCm(Wash,Side,N);
        const int Offset=(Side*(Wet::Runs+1)+N)*Wet::Stride;
        double Depth[Wet::Stride],Gain[Wet::Stride]{};
        for (int J=0;J<Wet::Stride;++J)
        {
            const int K=Offset+J;
            const double Immersion=Level-(Skin[K]|Up);
            Depth[J]=Immersion;
            if (!StainDue) continue;
            const float Before=Moisture[K];
            Moisture[K]=Wet::soak(Before,Immersion,Dt);
            // Derive the climbing front from new wetting, with a short
            // glint along the receding line as the wood drains.
            Gain[J]=Before<Moisture[K] ? Moisture[K]-Before:.48*(Before-Moisture[K]);
            const float Weight=Moisture[K];
            Low+=Immersion>0.;
            const auto& C=DryTone[K];
            const FColor Tone=FLinearColor(C.R*(1.f-.59f*Weight),C.G*(1.f-.52f*Weight),
                                          C.B*(1.f-.32f*Weight),C.A).ToFColor(false);
            if (Tone!=Stain[K]) { Stain[K]=Tone; Changed=true; }
        }
        if (!Visible) continue;
        const auto Cut=Edge::cross(Depth);
        auto& Shine=RimGain[Side*(Wet::Runs+1)+N];
        if (!Cut.valid()) Shine=0.f;
        else if (StainDue) Shine=float(FMath::Max(Gain[Cut.lower],Gain[Cut.lower+1])*.3/FMath::Max(.1,Dt));
        if (!Present) continue;
        End[0]=End[1];
        End[1]={};
        if (Cut.valid())
        {
            const int K=Offset+Cut.lower;
            End[1].Point=FMath::Lerp(Skin[K],Skin[K+1],Cut.fraction);
            End[1].Fade=Cut.fade;
            End[1].Glint=Edge::glint(N,Side,Level,Now);
            End[1].Fresh=Shine;
        }
        if (!N) continue;
        // Independent spans let a missing observation interrupt the ribbon.
        const int Base=(Side*Wet::Runs+(N-1))*Edge::Corners;
        if (!End[0].Fade || !End[1].Fade)
        {
            for (int I=0;I<Edge::Corners;++I)
            {
                WaterTone[Base+I]=FColor::Transparent;
                WaterEdge[Base+I]=Skin[Offset];
            }
            continue;
        }
        ++Spans;
        const FVector Out=FVector::VectorPlaneProject(FVector(0.,Side ? 1.:-1.,0.),Up).GetSafeNormal();
        for (int J=0;J<2;++J)
        for (int Lane=0;Lane<Edge::Lanes;++Lane)
        {
            const int Index=Base+J*Edge::Lanes+Lane;
            const auto Band=Edge::tint(Lane,End[J].Fresh,Day,End[J].Glint);
            WaterEdge[Index]=End[J].Point+Out*Band.offset+Up*Band.lift;
            WaterTone[Index]=FLinearColor(float(Band.r),float(Band.g),float(Band.b),
                float(Band.opacity*End[J].Fade*WaterlineContrast*FMath::Min(1.f,Coast->SprayDensity))).ToFColor(false);
        }
    }
    if (Spans) ++EdgeFrames;
    if (Present && Create)
    {
        TArray<FVector2D> Tex;
        Tex.Init(FVector2D(.5,.5),Edge::Vertices);
        TArray<int32> Indices;
        for (int I=0;I<Edge::Vertices;I+=Edge::Corners)
        for (int Lane=1;Lane<Edge::Lanes;++Lane)
        {
            const int B=I+Lane,C=B+Edge::Lanes;
            Indices.Append({B-1,B,C,C,C-1,B-1});
        }
        Timber->SetMaterial(2,SurfaceLight(Coast->SprayMaterial));
        Timber->CreateMeshSection(2,WaterEdge,Indices,{},Tex,WaterTone,{},false);
    }
    else if (Present && Spans)
        Timber->UpdateMeshSection(2,WaterEdge,{},{},WaterTone,{});
    if (Present && (Create || Timber->IsMeshSectionVisible(2)!=(Spans>0)))
        Timber->SetMeshSectionVisible(2,Spans>0);
    if (Changed) Timber->UpdateMeshSection(1,Skin,{},{},Stain,{});
    if (StainDue && bReport && Low && !ReportedWet)
    {
        ReportedWet=true;
        UE_LOG(LogTemp,Display,TEXT("DRIFT waterline received=%d submerged=%d vertices=%d"),
               int(!HasAuthority()),Low,Skin.Num());
    }
}
