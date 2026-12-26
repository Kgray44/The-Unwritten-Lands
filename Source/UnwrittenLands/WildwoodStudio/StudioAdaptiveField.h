#pragma once
#include "StudioAdaptiveMesh.h"
#include "StudioTerrain.h"
#include "StudioHanamiPhysicalGroundRelief.h"
#include "HanamiForestHummocks.h"
#include "HanamiMesoHummockComposition.h"
namespace WildwoodStudio {
inline constexpr std::size_t StudioAdaptiveTriangleBudget=1'500'000;

// One coarse habitat observation per four-metre block. Priorities are
// quantized, stable and independent of player position. The exact planner
// accounts for all transition triangles before admission.
inline std::vector<AdaptiveIntent> StudioAdaptiveIntents(const TerrainField& Field,int Width)
{
    std::vector<AdaptiveIntent> Intent(std::size_t(Width)*std::size_t(Width));
    const auto& R=Field.GetRecipe();
    for(int Y=0;Y<Width;Y+=4)for(int X=0;X<Width;X+=4){
        const int EndX=std::min(X+4,Width),EndY=std::min(Y+4,Width);
        const double MX=.5*double(X+EndX)-R.HalfExtentM,MY=.5*double(Y+EndY)-R.HalfExtentM;
        const auto Q=Field.Sample(MX,MY);
        if(!Q.Valid||Q.Wet||Q.Channel||Q.NormalZ<.60||Q.HeightM-Q.WaterSurfaceM<.25)continue;
        for(int J=Y;J<EndY;++J)for(int I=X;I<EndX;++I){
            const double PX=double(I)+.5-R.HalfExtentM,PY=double(J)+.5-R.HalfExtentM;
            const double Patch=.5+.5*Noise(R.Seed,PX,PY,9.3,151);
            const double Score=.35*Q.CanopyPotential+.24*Q.FernPotential+.18*Q.RockPotential+.13*Q.Moisture+.10*Patch;
            auto& A=Intent[std::size_t(J)*std::size_t(Width)+std::size_t(I)];
            A.Priority=int(std::lround(10000.*Score));
            if(Q.CanopyPotential>.28||Q.RockPotential>.29||Q.Moisture>.44)
                A.FinePriority=int(std::lround(10000.*(.60*Score+.40*Patch)));
        }
    }
    return Intent;
}

inline bool BuildStudioAdaptive(const TerrainField& Field,AdaptiveMesh& Mesh,AdaptivePlan& Plan,
                                std::size_t Budget=StudioAdaptiveTriangleBudget,
                                PhysicalGroundRelief::Stats* DryGround=nullptr,const PhysicalMeso::Sources* Meso=nullptr,PhysicalMeso::Stats* MesoStats=nullptr,ForestHummocks::Stats* Hummocks=nullptr,const TerrainField* TopologyReference=nullptr,bool MeadowRelief=false,MesoHummockComposition::Stats* Composition=nullptr,bool DenseForestMantle=false)
{
    if(DenseForestMantle&&(!Composition||!Hummocks||!DryGround))return false;
    if(Composition&&(!DryGround||!Meso||!MesoStats||!Hummocks||Field.GetRecipe().Version!=RosewaterTerrainVersion))return false;
    if(MeadowRelief&&(!Hummocks||(Meso&&!Composition)))return false;
    const double Size=2.*Field.GetRecipe().HalfExtentM;
    if(!std::isfinite(Size)||Size<1.||Size>512.||std::abs(Size-std::round(Size))>1.e-8)return false;
    const int Width=int(std::lround(Size));
    // A terrace morph changes heights, not the adaptive tessellation budget.
    // Use the exact baseline field for intent selection only. Physical
    // collision/habitat/water continue to come from the candidate source.
    const auto& Recipe=Field.GetRecipe();
    if(Recipe.ContinuousDryValley){
        if(!TopologyReference)return false;const auto& Old=TopologyReference->GetRecipe();
        if(Old.ContinuousDryValley||Old.NaturalInletBanks||Old.NaturalDryLandforms||Old.Version!=Recipe.Version||Old.Seed!=Recipe.Seed||Old.HalfExtentM!=Recipe.HalfExtentM||
           Old.CellM!=Recipe.CellM||Old.SeaLevelM!=Recipe.SeaLevelM||Old.ReliefM!=Recipe.ReliefM||Old.ChannelThresholdM2!=Recipe.ChannelThresholdM2||
           Old.MicroReliefM!=Recipe.MicroReliefM||Old.FineReliefM!=Recipe.FineReliefM)return false;
    }else if(TopologyReference)return false;
    const auto Intent=StudioAdaptiveIntents(TopologyReference?*TopologyReference:Field,Width);
    auto Chosen=MakeAdaptivePlan(Width,Intent,Budget);
    if(!Chosen.Valid())return false;
    AdaptiveMesh New;
    if(!New.Build(Chosen,[&](double X,double Y,AdaptiveVertex& V){
        const auto Q=(TopologyReference?*TopologyReference:Field).SurfaceSample(X,Y);if(!Q.Valid)return false;
        V.HeightM=float(Q.HeightM);V.WaterM=float(Q.MeshWaterSurfaceM);
        V.DrainageM=float(Q.DrainageDistanceM);V.Channel=Q.MeshWaterChannel&&Q.MeshWaterSurfaceM>Q.HeightM+.025;return true;
    }))return false;
    if(TopologyReference&&!New.ApplyContinuousDryValley([&](const AdaptiveVertex& V){
        return Field.SurfaceSample(New.X(V),New.Y(V)).HeightM;
    },[&](const AdaptiveVertex& V){
        if(!Recipe.NaturalDryLandforms)return 0.;
        const auto& L=Field.GetRosewaterLayout();const auto P=L.Local(New.X(V),New.Y(V));
        const auto Source=TopologyReference->SurfaceSample(New.X(V),New.Y(V));
        if(!Source.Valid||Source.Wet||Source.Channel||Source.Pond||Source.HeightM<=Source.MeshWaterSurfaceM+.025)return 0.;
        const double D=std::abs(P.X-Rosewater::CenterX(L,P.Y));
        // This is a verified dry head, not a relaxation of the independent
        // actual wet triangle lock. Farther upstream retain the old fade.
        return Rosewater::Smooth(.78*L.E,.795*L.E,P.Y)*
            (1.-Rosewater::Smooth(.89*L.E,.96*L.E,P.Y))*
            (1.-Rosewater::Smooth(9.,24.,D));
    }))return false;
    // Preserve identical baseline adaptive topology. The optional new physical
    // revision modifies only safely dry actual vertices after authority sampling;
    // no change to channel/pond stages, water vertices, or planner priorities.
    if(Field.GetRecipe().Version==RockShelfTerrainVersion&&!New.ApplyDryRockRelief([&](const AdaptiveVertex& V){
        const double grade=std::hypot(double(V.NX),double(V.NY))/double(V.NZ);
        return Field.DryRockShelfRelief(New.X(V),New.Y(V),grade);
    }))return false;
    const auto Classify=[&](const AdaptiveVertex& V,AdaptiveHabitat& H){
        TerrainSample Q;Q.Valid=true;Q.HeightM=V.HeightM;Q.WaterSurfaceM=V.WaterM;
        Q.WaterDepthM=std::max(0.,Q.WaterSurfaceM-Q.HeightM);Q.Wet=Q.WaterDepthM>.025;
        Q.DrainageDistanceM=V.DrainageM;Q.NormalX=V.NX;Q.NormalY=V.NY;Q.NormalZ=V.NZ;
        if(!Field.ClassifySurface(Q,New.X(V),New.Y(V)))return false;
        H.Moisture=float(Q.Moisture);H.Canopy=float(Q.CanopyPotential);H.Fern=float(Q.FernPotential);
        H.Rock=float(Q.RockPotential);H.Exposure=float(Q.Exposure);
        return true;
    };
    std::vector<float> Raw;
    if(Composition){Raw.reserve(New.Vertices().size());for(const auto& V:New.Vertices())Raw.push_back(V.HeightM);}
    std::vector<double> MesoHeight;
    if(Meso&&!Composition&&(!DryGround||!MesoStats||Field.GetRecipe().Version!=RosewaterTerrainVersion||!PhysicalMeso::Prepare(New,*Meso,Classify,MesoHeight,*MesoStats)))return false;
    if(DryGround&&(Field.GetRecipe().Version!=RosewaterTerrainVersion||!PhysicalGroundRelief::Apply(New,Field.GetRecipe().Seed,*DryGround,Meso&&!Composition?&MesoHeight:nullptr,MesoStats)))return false;
    if(Hummocks&&(!DryGround||(Meso&&!Composition)||!ForestHummocks::Apply(New,Field,Field.GetRecipe().Seed,*Hummocks,MeadowRelief,DenseForestMantle)))return false;
    if(Composition){
        PhysicalMeso::Stats Proposed;
        if(!PhysicalMeso::Prepare(New,*Meso,Classify,MesoHeight,Proposed)||!MesoHummockComposition::Apply(New,Raw,std::move(MesoHeight),*Composition))return false;
        *MesoStats=Composition->Meso;
    }
    if(!New.ClassifyHabitat(Classify))return false;
    Mesh=std::move(New);Plan=std::move(Chosen);return true;
}
} // namespace WildwoodStudio
