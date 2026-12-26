#pragma once
#include "HanamiHorizonEcology.h"
namespace WildwoodStudio::HanamiHorizonDenseInfill {
namespace H=HanamiHorizonEcology;namespace A=ForestArt;namespace B=HanamiBroadField;
inline constexpr double PitchM=.22,PatchPitchM=2.8,PatchRadiusM=1.45;
inline constexpr unsigned MaxPatchesPerChunk=6;
struct Evidence{unsigned Patches=0,Eligible=0,SeatRejected=0,ConflictRejected=0,Added=0,SourceTriangles=0;double RawProjectionM2=0.;};
struct Patch{int X=0,Y=0;double Score=0.;unsigned Existing=0;};
inline bool RootConflict(const A::Placement& P,const A::Placement& Q){
    if(H::Conflict(P,Q))return true;
    // Retain the distinct fern/shrub/flower rooted heel; leave adequate
    // actual root margin without treating the entire fern crown as a rock.
    return A::Rooted(Q.Kind)&&std::hypot(P.X-Q.X,P.Y-Q.Y)<std::max(H::RootGapM,.75*(P.HeelRadiusM+Q.HeelRadiusM));
}
// Append only in genuine already-admitted germination cells. Original pitch,
// selection, shape, positions and IDs cannot change. No new field, material,
// shrub or fern role; no larger blade, no extra standing source budget.
template<class Sampler,class Clear> Evidence Append(H::Plan& Plan,std::uint64_t Seed,H::Budget Limit,const Sampler& Sample,const Clear& ClearRoot,
 const A::CrownMetrics& M,const A::TilePlan& Near,const std::vector<A::Placement>& Crowns,const std::vector<A::Placement>& Midstory){
    Evidence Result;
    if(Plan.Cell.X!=Near.X||Plan.Cell.Y!=Near.Y||Plan.RootCost!=Plan.Roots.size()||Plan.RootCost>Limit.Roots||Plan.RootCost>H::MaxRootsPerChunk||Plan.TriangleCost>Limit.Triangles||
        Near.Items.size()<Near.GrassSwardAccepted+Near.HanamiFieldRoots||Near.Items.size()-Near.GrassSwardAccepted-Near.HanamiFieldRoots>A::TileBudget||
        Plan.ExistingRoots>Plan.RootCost)return Result;
    const unsigned OrdinaryFree=unsigned(A::TileBudget-(Near.Items.size()-Near.GrassSwardAccepted-Near.HanamiFieldRoots));
    if(Plan.RootCost-Plan.ExistingRoots>OrdinaryFree)return Result;
    unsigned OriginalCost=0;std::map<std::pair<int,int>,Patch> Beds;
    for(const auto& R:Plan.Roots){
        const auto* S=H::Find(R.Place.Variant);if(!S||R.Cost!=S->Upper||!A::Owns(R.Place,Near.X,Near.Y))return Result;OriginalCost+=R.Cost;
        if(!R.Supplemental)continue;
        const int X=int(std::floor(R.Place.X/PatchPitchM)),Y=int(std::floor(R.Place.Y/PatchPitchM));auto& Bed=Beds[{X,Y}];Bed.X=X;Bed.Y=Y;++Bed.Existing;
        Bed.Score+=H::At(Seed,R.Place.X,R.Place.Y,Sample,M,Crowns,Midstory).Total();
    }
    if(OriginalCost!=Plan.TriangleCost)return Result;
    std::vector<Patch> Ranked;for(auto& Row:Beds)Ranked.push_back(Row.second);
    std::sort(Ranked.begin(),Ranked.end(),[](const Patch& L,const Patch& R){const double A0=L.Score/double(L.Existing),B0=R.Score/double(R.Existing);return A0!=B0?A0>B0:std::pair(L.X,L.Y)<std::pair(R.X,R.Y);});
    const double MinX=Near.X*A::TileM,MinY=Near.Y*A::TileM;
    const auto Full=[&](){return Plan.RootCost>=Limit.Roots||Plan.RootCost>=H::MaxRootsPerChunk||Plan.TriangleCost+290u>Limit.Triangles||Plan.RootCost-Plan.ExistingRoots>=OrdinaryFree;};
    for(const auto& Bed:Ranked){
        if(Full()||Result.Patches>=MaxPatchesPerChunk)break;
        const auto PK=A::Key(Bed.X,Bed.Y,Seed,0x8af406ull);
        const double CX=(Bed.X+.5)*PatchPitchM+.7*(A::Unit(PK^1ull)-.5),CY=(Bed.Y+.5)*PatchPitchM+.7*(A::Unit(PK^2ull)-.5);
        const auto Center=H::At(Seed,CX,CY,Sample,M,Crowns,Midstory);
        // Same actual germination predicate that admitted the original cohort.
        if(Center.Total()<=0.||A::Unit(PK^3ull)>=Center.Total())continue;
        ++Result.Patches;
        struct Candidate{A::Placement Root;double Score;unsigned Cost;};std::vector<Candidate> Choices;
        for(int J=int(std::floor((CY-PatchRadiusM)/PitchM));J<=int(std::ceil((CY+PatchRadiusM)/PitchM));++J)
        for(int I=int(std::floor((CX-PatchRadiusM)/PitchM));I<=int(std::ceil((CX+PatchRadiusM)/PitchM));++I){
            const auto K=A::Key(I,J,Seed,0x8af407ull);const double X=(I+.5)*PitchM+.10*(A::Unit(K^1ull)-.5),Y=(J+.5)*PitchM+.10*(A::Unit(K^2ull)-.5);
            if(X<MinX+.20||X>MinX+A::TileM-.20||Y<MinY+.20||Y>MinY+A::TileM-.20||std::hypot(X-CX,Y-CY)>PatchRadiusM||
                int(std::floor(X/PatchPitchM))!=Bed.X||int(std::floor(Y/PatchPitchM))!=Bed.Y)continue;
            const auto O=H::At(Seed,X,Y,Sample,M,Crowns,Midstory);if(O.Total()<=0.)continue;++Result.Eligible;
            const unsigned V=8u+unsigned(K%3u);const auto* D=M.Scan(A::Role::Grass,V);const auto* S=B::Find(V);const auto* Cost=H::Find(V);
            if(!D||!S||!Cost||std::abs(D->WidthM-S->WidthM)>.001||std::abs(D->DepthM-S->DepthM)>.001||std::abs(D->HeightM-S->HeightM)>.001)continue;
            const auto Site=Sample(X,Y);A::Placement P{A::Mix(K^0x8af408ull),Plan.Cell.Id,A::Assembly::GroundMass,A::Role::Grass,V,X,Y,Site.HeightM-.01,Site.NormalX,Site.NormalY,Site.NormalZ,2.*A::Pi*A::Unit(K^4ull),1.,0.,H::RootHeelM,.01,A::Contact::Rooted};
            P.GroundCanopyLight=A::GroundLightAt(X,Y,Site,M,Crowns,Midstory);
            bool Fit=ClearRoot(P);for(unsigned Rim=0;Rim<8&&Fit;++Rim){const double Angle=2.*A::Pi*Rim/8.,DX=H::RootHeelM*std::cos(Angle),DY=H::RootHeelM*std::sin(Angle);
                const auto Q=Sample(X+DX,Y+DY);const double Z=Site.HeightM-(Site.NormalX*DX+Site.NormalY*DY)/Site.NormalZ;
                Fit=A::Safe(Q,.50,1.4)&&!Q.Wet&&Q.WaterDepthM<=.001&&std::abs(Q.HeightM-Z)<=.035;}
            if(!Fit){++Result.SeatRejected;continue;}
            for(const auto& Q:Near.Items)if(RootConflict(P,Q)){Fit=false;break;}
            if(Fit)for(const auto& Q:Crowns)if(RootConflict(P,Q)){Fit=false;break;}
            if(Fit)for(const auto& Q:Midstory)if(RootConflict(P,Q)){Fit=false;break;}
            if(Fit)for(const auto& Q:Plan.Roots)if(RootConflict(P,Q.Place)){Fit=false;break;}
            if(!Fit){++Result.ConflictRejected;continue;}
            Choices.push_back({P,O.Total()+.05*A::Unit(K^5ull),Cost->Upper});
        }
        std::sort(Choices.begin(),Choices.end(),[](const Candidate& L,const Candidate& R){return L.Score!=R.Score?L.Score>R.Score:L.Root.Id<R.Root.Id;});
        for(const auto& Choice:Choices){
            if(Full())break;
            if(Choice.Cost>Limit.Triangles-Plan.TriangleCost||std::any_of(Plan.Roots.begin(),Plan.Roots.end(),[&](const H::Root& Q){return RootConflict(Choice.Root,Q.Place);}))continue;
            Plan.Roots.push_back({Choice.Root,Choice.Cost,true});++Plan.RootCost;Plan.TriangleCost+=Choice.Cost;
            const auto O=H::At(Seed,Choice.Root.X,Choice.Root.Y,Sample,M,Crowns,Midstory);Plan.OpenRoots+=O.Open>=O.Edge;Plan.EdgeRoots+=O.Edge>O.Open;
            const double Projection=B::Find(Choice.Root.Variant)->ProjectionM2;Plan.SourceProjectionM2+=Projection;
            ++Result.Added;Result.SourceTriangles+=Choice.Cost;Result.RawProjectionM2+=Projection;
        }
    }
    return Result;
}
}
