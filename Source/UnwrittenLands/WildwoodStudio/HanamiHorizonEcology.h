#pragma once
#include "ForestArt.h"
#include <map>
#include <set>
#include <string_view>
namespace WildwoodStudio::HanamiHorizonEcology {
namespace A=ForestArt;namespace B=HanamiBroadField;
// Same signed 16m tile authority as Studio canopy/ground. No new actors,
// physical surfaces, source variants, or standing-budget increase.
inline constexpr unsigned MaxChunks=24,MaxRootsPerChunk=96,SourceTriangleCeiling=340;
inline constexpr unsigned ExistingRootBudget=9*B::RootCap,ExistingTallBudget=9*B::TallTriangleCap;
inline constexpr double CullStartM=90.,CullEndM=112.,RootGapM=.18,RootHeelM=.09;
struct Source{unsigned Variant,ActualLOD0,Upper;double HeightM;std::string_view Package;};
// Actual prior native scan readback and independent source upper. The actual
// native runtime must independently verify the live same source Asset/LOD0.
inline constexpr std::array<Source,3> Sources{{
    {8,255,290,.322546,"/Game/Foundry/Scans/Grass/grass_medium_01_2k/StaticMeshes/grass_medium_01_tall_a_LOD0"},
    {9,256,310,.285664,"/Game/Foundry/Scans/Grass/grass_medium_01_2k/StaticMeshes/grass_medium_01_tall_b_LOD0"},
    {10,256,340,.236256,"/Game/Foundry/Scans/Grass/grass_medium_01_2k/StaticMeshes/grass_medium_01_tall_c_LOD0"}}};
inline constexpr const Source* Find(unsigned V){for(const auto& S:Sources)if(S.Variant==V)return &S;return nullptr;}
inline constexpr bool NativeSource(unsigned V,unsigned Triangles,double HeightM){const auto* S=Find(V);return S&&Triangles==S->ActualLOD0&&HeightM>=S->HeightM-.001&&HeightM<=S->HeightM+.001;}
struct Budget{unsigned Roots=0,Triangles=0;};
inline constexpr Budget Residual(unsigned Roots,unsigned Tall){
    return Roots<=ExistingRootBudget&&Tall<=ExistingTallBudget?Budget{ExistingRootBudget-Roots,ExistingTallBudget-Tall}:Budget{};
}
struct Opportunity{double Open=0.,Edge=0.;double Total()const{return Open+Edge;}};
inline Opportunity Habitat(const A::Site& H,double Light,double Broad,double Fine,bool NearCrown){
    using Ecology::GroundCurve;using Ecology::GroundUnit;
    if(!A::Safe(H,.50,1.4)||!H.Biome.Active||H.Wet||H.WaterDepthM>.001||H.NormalZ<.89||H.RockPotential>=.60||H.Biome.Grass<=0.||!std::isfinite(Light+Broad+Fine+H.Biome.Grass+H.Moisture+H.Exposure+H.RockPotential))return {};
    const double Soil=(1.-GroundCurve(.34,.60,H.RockPotential))*(1.-GroundCurve(.36,.50,H.Slope));
    const double Moisture=GroundCurve(.18,.46,H.Moisture)*(1.-.8*GroundCurve(.85,.98,H.Moisture));
    const double Patch=GroundCurve(.20,.76,Broad)*(.55+.45*GroundUnit(Fine));
    const double Potential=Soil*Moisture*Patch*std::sqrt(GroundUnit(H.Biome.Grass));
    // Real grass in mapped viable mineral/organic soil and actual transmitted
    // light. No HanamiFloor or existing near Grass parent is presumed.
    const double Open=Light>=.65?Potential*GroundCurve(.65,.93,Light)*GroundCurve(.35,.72,H.Exposure):0.;
    const double Edge=NearCrown&&Light>=.56&&Light<.84?Potential*.58*GroundCurve(.56,.67,Light)*(1.-GroundCurve(.72,.84,Light)):0.;
    return {Open,Edge};
}
struct Chunk{int X=0,Y=0;std::uint64_t Id=0;unsigned Dry=0,Open=0,Edge=0;double Score=0.;};
inline bool CrownMargin(double X,double Y,const A::CrownMetrics& M,const std::vector<A::Placement>& Crowns){
    for(const auto& C:Crowns)if(const auto* D=M.Scan(C.Kind,C.Variant)){
        const double Radius=.5*std::max(D->WidthM,D->DepthM)*C.Scale;
        if(std::hypot(X-C.X,Y-C.Y)<=Radius+4.5)return true;
    }
    return false;
}
template<class Sampler> Opportunity At(std::uint64_t Seed,double X,double Y,const Sampler& Sample,const A::CrownMetrics& M,const std::vector<A::Placement>& Crowns,const std::vector<A::Placement>& Midstory){
    const auto H=Sample(X,Y);const double Light=A::GroundLightAt(X,Y,H,M,Crowns,Midstory);
    return Habitat(H,Light,A::Region(X,Y,12.,Seed,0x8af401ull),A::Region(X,Y,3.2,Seed,0x8af402ull),CrownMargin(X,Y,M,Crowns));
}
template<class Sampler> Chunk Rank(std::uint64_t Seed,int X,int Y,const Sampler& Sample,const A::CrownMetrics& M,const std::vector<A::Placement>& Crowns,const std::vector<A::Placement>& Midstory){
    Chunk R{X,Y,A::Key(X,Y,Seed,0x8af403ull)};
    for(double DY:{2.,6.,10.,14.})for(double DX:{2.,6.,10.,14.}){
        const double WX=X*A::TileM+DX,WY=Y*A::TileM+DY;const auto H=Sample(WX,WY);const auto O=At(Seed,WX,WY,Sample,M,Crowns,Midstory);
        R.Dry+=H.Valid&&!H.Wet&&!H.Channel&&H.WaterDepthM<=.001;R.Open+=O.Open>0.;R.Edge+=O.Edge>0.;R.Score+=O.Total();
    }
    // No artificial isolated plant rows; real coherent patches on dry ground.
    if(R.Dry<4||R.Open+R.Edge<3)R.Score=0.;
    return R;
}
// Prioritize visible coherent cells in a physical distance band. Stable
// deterministic rank, not a camera-facing density or fake view-space grass.
inline std::vector<Chunk> Select(std::vector<Chunk> Cells,double PawnX,double PawnY,Budget Limit){
    if(!std::isfinite(PawnX+PawnY)||Limit.Roots==0||Limit.Triangles<SourceTriangleCeiling)return {};
    Cells.erase(std::remove_if(Cells.begin(),Cells.end(),[&](const Chunk& C){
        const double D=std::hypot((C.X+.5)*A::TileM-PawnX,(C.Y+.5)*A::TileM-PawnY);
        return C.Score<=0.||D<44.||D>CullEndM+12.;
    }),Cells.end());
    std::sort(Cells.begin(),Cells.end(),[](const Chunk& L,const Chunk& R){return L.Score!=R.Score?L.Score>R.Score:L.Id<R.Id;});
    std::set<std::pair<int,int>> Seen;std::vector<Chunk> Out;
    for(const auto& C:Cells)if(Seen.emplace(C.X,C.Y).second){Out.push_back(C);if(Out.size()>=MaxChunks)break;}
    return Out;
}
struct Root{A::Placement Place;unsigned Cost=0;bool Supplemental=false;};
struct Plan{Chunk Cell;std::vector<Root> Roots;unsigned RootCost=0,TriangleCost=0;double SourceProjectionM2=0.;unsigned OpenRoots=0,EdgeRoots=0,ExistingRoots=0,RejectSeat=0,RejectConflict=0;};
inline bool Conflict(const A::Placement& P,const A::Placement& Q){
    return P.Id==Q.Id||A::PhysicalConflict(P,Q)||(Q.Kind==A::Role::Grass&&std::hypot(P.X-Q.X,P.Y-Q.Y)<RootGapM);
}
template<class Sampler,class Clear> Plan Build(Chunk C,std::uint64_t Seed,Budget Limit,const Sampler& Sample,const Clear& ClearRoot,const A::CrownMetrics& M,const A::TilePlan& Near,const std::vector<A::Placement>& Crowns,const std::vector<A::Placement>& Midstory,bool IncludeCanonical=true,bool CoherentPatches=false){
    Plan Out;Out.Cell=C;
    if(!C.Id||C.Score<=0.||Near.X!=C.X||Near.Y!=C.Y||Near.Items.size()<Near.GrassSwardAccepted+Near.HanamiFieldRoots||Near.Items.size()-Near.GrassSwardAccepted-Near.HanamiFieldRoots>A::TileBudget)return Out;
    const unsigned OrdinaryFree=unsigned(A::TileBudget-(Near.Items.size()-Near.GrassSwardAccepted-Near.HanamiFieldRoots));
    struct Candidate{A::Placement P;double Score;bool Extra,Edge;};std::vector<Candidate> Rows;
    // First preserve actual existing compatible canonical roots, selecting
    // only real variant 8/9/10 and unchanged pose/ID. No near duplicate.
    if(IncludeCanonical)for(const auto& P:Near.Items)if(P.Kind==A::Role::Grass&&P.Interaction==A::Contact::Rooted&&P.Scale==1.&&Find(P.Variant)){
        const auto Chance=At(Seed,P.X,P.Y,Sample,M,Crowns,Midstory);if(Chance.Total()>0.)Rows.push_back({P,1.+Chance.Total(),false,Chance.Edge>Chance.Open});
    }
    const double MinX=C.X*A::TileM,MinY=C.Y*A::TileM;
    // Source-aware independent gaps on a globally signed jitter lattice. No
    // anchor reset or parent dependence, no new role replacing shrubs/fern.
    constexpr double Pitch=.42;
    for(int J=int(std::floor(MinY/Pitch));J<=int(std::ceil((MinY+A::TileM)/Pitch));++J)for(int I=int(std::floor(MinX/Pitch));I<=int(std::ceil((MinX+A::TileM)/Pitch));++I){
        const auto K=A::Key(I,J,Seed,0x8af404ull);const double X=(I+.5)*Pitch+.34*(A::Unit(K^1ull)-.5),Y=(J+.5)*Pitch+.34*(A::Unit(K^2ull)-.5);
        if(X<MinX+.20||X>MinX+A::TileM-.20||Y<MinY+.20||Y>MinY+A::TileM-.20)continue;
        const auto O=At(Seed,X,Y,Sample,M,Crowns,Midstory);if(O.Total()<=0.)continue;
        // Shared germination cell, not independent salt-and-pepper roots.
        // Each actual local point still requires positive actual guild habitat
        // and root seat. The center roll determines a contiguous seed patch.
        if(CoherentPatches){
            constexpr double PatchPitch=2.8;const int PX=int(std::floor(X/PatchPitch)),PY=int(std::floor(Y/PatchPitch));
            const auto PK=A::Key(PX,PY,Seed,0x8af406ull);const double CX=(PX+.5)*PatchPitch+.7*(A::Unit(PK^1ull)-.5),CY=(PY+.5)*PatchPitch+.7*(A::Unit(PK^2ull)-.5);
            const auto Center=At(Seed,CX,CY,Sample,M,Crowns,Midstory);
            if(Center.Total()<=0.||A::Unit(PK^3ull)>=Center.Total()||std::hypot(X-CX,Y-CY)>1.45)continue;
        }else if(A::Unit(K^3ull)>=O.Total())continue;
        const unsigned V=8u+unsigned(K%3u);const auto* D=M.Scan(A::Role::Grass,V);const auto* S=B::Find(V);
        if(!D||!S||std::abs(D->WidthM-S->WidthM)>.001||std::abs(D->DepthM-S->DepthM)>.001||std::abs(D->HeightM-S->HeightM)>.001)continue;
        const auto H=Sample(X,Y);A::Placement P{A::Mix(K^0x8af405ull),C.Id,A::Assembly::GroundMass,A::Role::Grass,V,X,Y,H.HeightM-.01,H.NormalX,H.NormalY,H.NormalZ,2.*A::Pi*A::Unit(K^4ull),1.,0.,RootHeelM,.01,A::Contact::Rooted};
        P.GroundCanopyLight=A::GroundLightAt(X,Y,H,M,Crowns,Midstory);
        bool Fit=ClearRoot(P);for(unsigned Rim=0;Rim<8&&Fit;++Rim){const double Theta=2.*A::Pi*Rim/8.,DX=RootHeelM*std::cos(Theta),DY=RootHeelM*std::sin(Theta);
            const auto Q=Sample(X+DX,Y+DY);const double Z=H.HeightM-(H.NormalX*DX+H.NormalY*DY)/H.NormalZ;
            Fit=A::Safe(Q,.50,1.4)&&!Q.Wet&&Q.WaterDepthM<=.001&&std::abs(Q.HeightM-Z)<=.035;}
        if(!Fit){++Out.RejectSeat;continue;}
        for(const auto& Q:Near.Items)if(Conflict(P,Q)){Fit=false;break;}
        if(Fit)for(const auto& Q:Crowns)if(Conflict(P,Q)){Fit=false;break;}
        if(Fit)for(const auto& Q:Midstory)if(Conflict(P,Q)){Fit=false;break;}
        if(!Fit){++Out.RejectConflict;continue;}
        Rows.push_back({P,O.Total()+.1*A::Unit(K^5ull),true,O.Edge>O.Open});
    }
    std::sort(Rows.begin(),Rows.end(),[](const Candidate& L,const Candidate& R){return L.Score!=R.Score?L.Score>R.Score:L.P.Id<R.P.Id;});
    for(const auto& R:Rows){
        if(Out.Roots.size()>=MaxRootsPerChunk||Out.RootCost>=Limit.Roots)break;
        const auto* S=Find(R.P.Variant);if(!S||S->Upper>Limit.Triangles-Out.TriangleCost||(R.Extra&&Out.RootCost-Out.ExistingRoots>=OrdinaryFree))continue;
        if(std::any_of(Out.Roots.begin(),Out.Roots.end(),[&](const Root& Q){return Conflict(R.P,Q.Place);}))continue;
        Out.Roots.push_back({R.P,S->Upper,R.Extra});++Out.RootCost;Out.TriangleCost+=S->Upper;Out.SourceProjectionM2+=B::Find(R.P.Variant)->ProjectionM2;
        Out.ExistingRoots+=!R.Extra;Out.OpenRoots+=!R.Edge;Out.EdgeRoots+=R.Edge;
    }
    return Out;
}
// A single immutable roster; the existing near tile plan receives extra roots
// without changing any existing root. Existing compatible originals are *not*
// appended again. Near native grouping uses Contains() for long cull range.
inline bool Contains(const Plan& P,std::uint64_t Id){return std::any_of(P.Roots.begin(),P.Roots.end(),[&](const Root& R){return R.Place.Id==Id;});}
inline bool AppendNear(const Plan& P,const std::vector<A::Placement>& Frozen,A::TilePlan& Near){
    if(Near.X!=P.Cell.X||Near.Y!=P.Cell.Y||Near.Items!=Frozen)return false;
    auto Next=Near.Items;
    for(const auto& R:P.Roots){
        const auto I=std::find_if(Next.begin(),Next.end(),[&](const A::Placement& Q){return Q.Id==R.Place.Id;});
        if(R.Supplemental){if(I!=Next.end())return false;Next.push_back(R.Place);}
        else if(I==Next.end()||*I!=R.Place)return false;
    }
    if(Next.size()<Near.GrassSwardAccepted+Near.HanamiFieldRoots||Next.size()-Near.GrassSwardAccepted-Near.HanamiFieldRoots>A::TileBudget)return false;
    std::sort(Next.begin(),Next.end(),[](const A::Placement& L,const A::Placement& R){return L.Id<R.Id;});Near.Items=std::move(Next);
    return true;
}
// Record observations from actual native HISM registration, not estimates.
struct NativeRoot{
    std::uint64_t Id=0;unsigned Variant=0,Triangles=0;double HeightM=0.;
    double X=0.,Y=0.,Z=0.,Scale=0.;std::string_view Package;bool Registered=false,Rooted=false,Collision=false,WPO=false,ActualTerrainSeat=false;
};
inline bool Readback(const Plan& P,const std::vector<NativeRoot>& Actual,bool NearOwner){
    if(Actual.size()!=P.Roots.size())return false;
    std::set<std::uint64_t> IDs;
    for(const auto& R:Actual){
        if(!R.Id||!IDs.insert(R.Id).second||!NativeSource(R.Variant,R.Triangles,R.HeightM)||R.Package!=Find(R.Variant)->Package||!R.Registered||R.Collision||!R.WPO||!R.ActualTerrainSeat||R.Rooted!=NearOwner||R.Scale!=1.)return false;
        const auto It=std::find_if(P.Roots.begin(),P.Roots.end(),[&](const Root& Q){return Q.Place.Id==R.Id;});
        if(It==P.Roots.end()||It->Place.Variant!=R.Variant||std::hypot(It->Place.X-R.X,It->Place.Y-R.Y)>.001||std::abs(It->Place.Z-R.Z)>.015)return false;
    }
    return true;
}
// Transactional visibility/identity gate. Native owner must have registered
// hidden target batch and exact seat/readback before toggling visible owner.
// Existing near owner owns collision/tactile tags; far source is visual only.
enum class Owner{None,Far,Near};
struct Handoff{Owner Visible=Owner::None;std::uint64_t Generation=0;};
inline bool Commit(Handoff& H,Owner From,Owner To,std::uint64_t ExpectedGeneration,bool ActualComplete,bool ExactRoster,bool StagedHidden,bool PhysicalNearReady){
    if(H.Visible!=From||H.Generation!=ExpectedGeneration||To==From||!ActualComplete||!ExactRoster||!StagedHidden||(To==Owner::Near&&!PhysicalNearReady))return false;
    H.Visible=To;++H.Generation;return true;
}
inline bool GlobalBudget(const std::vector<Plan>& Chunks,Budget Limit){
    if(Chunks.size()>MaxChunks)return false;
    unsigned Roots=0,Triangles=0;std::set<std::pair<int,int>> Tiles;std::set<std::uint64_t> IDs;
    for(const auto& P:Chunks){if(P.Roots.size()>MaxRootsPerChunk||P.RootCost!=P.Roots.size()||!Tiles.emplace(P.Cell.X,P.Cell.Y).second)return false;
        unsigned Cost=0;for(const auto& R:P.Roots){const auto* S=Find(R.Place.Variant);if(!S||R.Cost!=S->Upper||!IDs.insert(R.Place.Id).second)return false;Cost+=R.Cost;}
        if(Cost!=P.TriangleCost)return false;Roots+=P.RootCost;Triangles+=Cost;
    }
    return Roots<=Limit.Roots&&Triangles<=Limit.Triangles;
}
}
