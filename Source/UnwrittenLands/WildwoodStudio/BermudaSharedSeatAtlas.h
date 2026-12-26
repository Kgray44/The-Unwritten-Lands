#pragma once
#include "BermudaConformingSward.h"
#include "HanamiBroadField.h"
#include <set>
#include <map>
namespace WildwoodStudio::Ecology::BermudaSharedSeatAtlas {
namespace C=BermudaConformingSward;namespace M=BermudaMediumSwardPilot;namespace O=BermudaOrganicBeds;namespace A=ForestArt;
inline constexpr unsigned Width=4096,MaxCells=24,MaxTriangles=720000,MaxSourceRoots=MaxCells*Width;
inline constexpr unsigned RootRayBatch=128,MinGeneration=1,MaxGeneration=16000000;
inline constexpr double CellPitchM=.68,CellJitterM=.065,MinLight=.72,MinAcceptedFraction=.40,MaxOffsetCm=35.;
static_assert(Width==M::RootDenominator&&MaxCells*30000==MaxTriangles);
struct SourceSeal{unsigned Roots,Triangles;double MaskedTopUnionM2,SupportM2;};
inline constexpr std::array<SourceSeal,2> Exact{{{2498,28208,.33277225,.620377},{2280,26348,.30556875,.57450025}}};
// Measured whole-source masked projection is context only. Runtime budget
// uses exact source triangles and root count, never the projection as accepted.
struct Budget{unsigned Cells=0,SourceTriangles=0,SourceRoots=0;};
using TileKey=std::pair<int,int>;
using TileTriangleMap=std::map<TileKey,unsigned>;
inline constexpr unsigned BroadNearBudget=9*HanamiBroadField::NearTriangleCap;
inline constexpr Budget Residual(unsigned ActualBroadNear){
    return ActualBroadNear>BroadNearBudget?Budget{}:Budget{MaxCells,std::min(MaxTriangles,BroadNearBudget-ActualBroadNear),MaxSourceRoots};
}
inline bool Spend(Budget& Used,const Budget& Limit,unsigned V){
    if(V>=Exact.size()||Limit.Cells>MaxCells||Limit.SourceTriangles>MaxTriangles||Limit.SourceRoots>MaxSourceRoots||Used.Cells>=Limit.Cells||Used.SourceTriangles>Limit.SourceTriangles||Used.SourceRoots>Limit.SourceRoots)return false;
    const auto& S=Exact[V];if(S.Triangles>Limit.SourceTriangles-Used.SourceTriangles||S.Roots>Limit.SourceRoots-Used.SourceRoots)return false;
    ++Used.Cells;Used.SourceTriangles+=S.Triangles;Used.SourceRoots+=S.Roots;return true;
}
struct Candidate{std::uint64_t Id=0;unsigned Variant=0;int TileX=0,TileY=0;double X=0.,Y=0.,Z=0.,Yaw=0.,Weight=0.;};
inline double EntryM(std::uint64_t Id){return 9.+2.*A::Unit(A::Mix(Id^0x67ab911ull));}
inline double ExitM(std::uint64_t Id){return EntryM(Id)+3.;}
inline bool Habitat(const A::Site& H,double Light,double Patch){
    return H.Biome.Active&&H.Biome.Grass>0.&&Light>=MinLight&&BermudaSeat::Habitat(H,Light,Patch)>0.;
}
// Signed world fixed centers; residency changes only which real beds can
// use the expensive near representation. No camera-facing placement or scale.
struct DiscoverStats{unsigned Considered=0,MapInactive=0,GrassAbsent=0,LightRejected=0,PhysicalRejected=0,ClearanceRejected=0,Nonfinite=0,Accepted=0;bool SourceInvalid=false;};
template<class Sampler,class LightAt,class PatchAt,class ClearCenter>
std::vector<Candidate> Discover(int TX,int TY,std::uint64_t Seed,const M::Source& Data,const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearCenter& Clear,DiscoverStats* Stats=nullptr){
    std::vector<Candidate> Out;if(!M::Valid(Data)){if(Stats)Stats->SourceInvalid=true;return Out;}
    const double MinX=TX*A::TileM,MinY=TY*A::TileM;
    for(int J=int(std::floor(MinY/CellPitchM));J<=int(std::ceil((MinY+A::TileM)/CellPitchM));++J)
    for(int I=int(std::floor(MinX/CellPitchM));I<=int(std::ceil((MinX+A::TileM)/CellPitchM));++I){
        const auto Key=A::Key(I,J,Seed,0x67ab912ull);const unsigned V=unsigned(Key%2u);
        const double X=(I+.5)*CellPitchM+2.*CellJitterM*(A::Unit(Key^1ull)-.5),Y=(J+.5)*CellPitchM+2.*CellJitterM*(A::Unit(Key^2ull)-.5);
        // A single signed owner, including partial overlap with neighboring
        // source cells; actual cross-cell roots are indexed globally.
        if(X<MinX||Y<MinY||X>=MinX+A::TileM||Y>=MinY+A::TileM)continue;
        if(Stats)++Stats->Considered;
        const auto Site=Sample(X,Y);const double L=Light(X,Y,Site),P=Patch(X,Y);
        // Exactly the existing short-circuit habitat predicate, split only to
        // distinguish a missing mapped sampler from real ecology rejection.
        if(!Site.Biome.Active){if(Stats)++Stats->MapInactive;continue;}
        if(!(Site.Biome.Grass>0.)){if(Stats)++Stats->GrassAbsent;continue;}
        if(!(L>=MinLight)){if(Stats)++Stats->LightRejected;continue;}
        const double Weight=BermudaSeat::Habitat(Site,L,P);
        if(!(Weight>0.)){if(Stats)++Stats->PhysicalRejected;continue;}
        if(!Clear(X,Y,.004)){if(Stats)++Stats->ClearanceRejected;continue;}
        if(!std::isfinite(Site.HeightM)){if(Stats)++Stats->Nonfinite;continue;}
        if(Stats)++Stats->Accepted;
        // Coherent existing habitat field, not a second stochastic thin-root
        // lottery. Actual budget prioritizes the highest real opportunity.
        Out.push_back({Key?Key:1ull,V,TX,TY,X,Y,Site.HeightM,2.*A::Pi*A::Unit(Key^3ull),Weight});
    }
    return Out;
}
struct SelectStats{unsigned InvalidOrFar=0,MissingTile=0,TileBudget=0,Duplicate=0,GlobalBudget=0,Accepted=0;};
inline std::vector<Candidate> Select(std::vector<Candidate> Rows,const std::set<std::uint64_t>& Resident,double X,double Y,Budget Limit,const TileTriangleMap& ActualBroad,SelectStats* Stats=nullptr){
    if(!std::isfinite(X+Y))return {};
    Rows.erase(std::remove_if(Rows.begin(),Rows.end(),[&](const Candidate& P){const bool Reject=!P.Id||P.Variant>=Exact.size()||std::hypot(P.X-X,P.Y-Y)>(Resident.count(P.Id)?ExitM(P.Id):EntryM(P.Id));if(Reject&&Stats)++Stats->InvalidOrFar;return Reject;}),Rows.end());
    std::sort(Rows.begin(),Rows.end(),[&](const Candidate& L,const Candidate& R){
        const bool A0=Resident.count(L.Id)!=0,B0=Resident.count(R.Id)!=0;if(A0!=B0)return A0>B0;
        const double A1=std::hypot(L.X-X,L.Y-Y)-2.*L.Weight,B1=std::hypot(R.X-X,R.Y-Y)-2.*R.Weight;
        return A1!=B1?A1<B1:L.Id<R.Id;});
    Budget Used;std::vector<Candidate> Out;std::set<std::uint64_t> Seen;
    TileTriangleMap TileUsed=ActualBroad;
    for(const auto& P:Rows){
        const TileKey Key{P.TileX,P.TileY};const auto Actual=TileUsed.find(Key);
        // Missing actual committed stock is not free budget.
        if(Actual==TileUsed.end()){if(Stats)++Stats->MissingTile;continue;}
        if(Actual->second>HanamiBroadField::NearTriangleCap||Exact[P.Variant].Triangles>HanamiBroadField::NearTriangleCap-Actual->second){if(Stats)++Stats->TileBudget;continue;}
        if(!Seen.insert(P.Id).second){if(Stats)++Stats->Duplicate;continue;}
        if(!Spend(Used,Limit,P.Variant)){if(Stats)++Stats->GlobalBudget;continue;}
        Actual->second+=Exact[P.Variant].Triangles;Out.push_back(P);if(Stats)++Stats->Accepted;
    }
    return Out;
}
// Exact existing canonical role extents and heel margins, without the old
// sparse-parent veto. Actual lane predicate remains supplied by world owner.
// Re-query each nominal/bottom heel rather than retaining per-blade mutable
// scratch from a prior callback.
class Clearance {
    const std::vector<A::Placement>& Plants;
    const A::CrownMetrics& Metrics;
    O::CanonicalClearanceIndex Index;
    double Foot(const A::Placement& P)const{
        double R=P.HeelRadiusM;if(const auto* Art=Metrics.Scan(P.Kind,P.Variant))R=std::max(R,.5*std::hypot(Art->WidthM,Art->DepthM)*P.Scale);
        return std::max(R,std::hypot(P.HalfLengthM,P.HalfWidthM));
    }
public:
    Clearance(const std::vector<A::Placement>& P,const A::CrownMetrics& M0):Plants(P),Metrics(M0),Index(P,M0,C::MeasuredMaxBladeRadiusM,true){}
    bool Blade(double X,double Y,double R)const{
        for(const auto I:Index.Query(X,Y,R)){const auto& P=Plants[I];const double D=std::hypot(X-P.X,Y-P.Y);
            if(A::Mature(P.Kind)||A::Young(P.Kind)){if(D<R+P.HeelRadiusM+.15)return false;continue;}
            if(D>=R+Foot(P)+.025)continue;
            if(!BermudaSeat::InterleaveGrass(P,Metrics,true))return false;
        }
        return true;
    }
    bool Root(double X,double Y,double R)const{
        for(const auto I:Index.Query(X,Y,R)){const auto& P=Plants[I];if(BermudaSeat::InterleaveGrass(P,Metrics,true)&&!BermudaSeat::ClearsGrassHeel(X,Y,R,P))return false;}
        return true;
    }
};
struct Pixel{float HeightCm=0.f,Present=0.f,OrdinalToken=0.f,Generation=0.f;bool operator==(const Pixel&)const=default;};
static_assert(sizeof(Pixel)==16);
struct Cell{
    Candidate Place;unsigned Row=0,Generation=0,SubmittedTriangles=0,SubmittedSourceRoots=0;
    std::vector<Pixel> Texels;std::vector<C::RootSeat> Accepted;
    unsigned HabitatRejected=0,ClearanceRejected=0,ResidualRejected=0,SpacingRejected=0;
    bool Valid=false;double MaxOffsetErrorM=0.;
};
inline bool ExactSource(const C::Source& S,unsigned V){
    if(V>=Exact.size()||S.Triangles!=Exact[V].Triangles||S.Blades.size()!=Exact[V].Roots)return false;
    unsigned Count=0;std::vector<bool> Seen(S.Blades.size());
    for(const auto& B:S.Blades){if(B.Ordinal>=Seen.size()||Seen[B.Ordinal]||B.Indices.empty()||B.Indices.size()%3||B.RadiusM<=0.||B.RadiusM>C::MeasuredMaxBladeRadiusM)return false;Seen[B.Ordinal]=true;Count+=unsigned(B.Indices.size()/3);}
    return Count==S.Triangles;
}
inline Pixel Encode(double HeightCm,unsigned Ordinal,unsigned Generation){
    if(!std::isfinite(HeightCm)||std::abs(HeightCm)>MaxOffsetCm||Ordinal>=Width||Generation<MinGeneration||Generation>MaxGeneration)return {};
    return {float(HeightCm),1.f,float(Ordinal+1),float(Generation)};
}
inline bool ValidPixel(const Pixel& P,unsigned Ordinal,unsigned Generation){
    return P.Present==1.f&&P.OrdinalToken==float(Ordinal+1)&&P.Generation==float(Generation)&&std::isfinite(P.HeightCm)&&std::abs(P.HeightCm)<=MaxOffsetCm;
}
// The exact per-source-blade vertical translation is encoded without copying
// or deforming geometry. Native source mesh yaw+translation remain unit scale.
// Full original source triangles are charged even where the shader masks roots.
template<class Sampler,class LightAt,class PatchAt,class ClearBlade,class ClearRoot>
Cell Build(const C::Source& S,const Candidate& P,unsigned Row,unsigned Generation,bool ActualSourceVerified,
    const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearBlade& Clear,const ClearRoot& RootClear,O::RootIndex& WorldRoots){
    Cell Out;Out.Place=P;Out.Row=Row;Out.Generation=Generation;
    if(!ActualSourceVerified||!ExactSource(S,P.Variant)||Row>=MaxCells||Generation<MinGeneration||Generation>MaxGeneration||!std::isfinite(P.X+P.Y+P.Z+P.Yaw))return Out;
    Out.Texels.resize(Width);const double Cos=std::cos(P.Yaw),Sin=std::sin(P.Yaw);
    const auto Rotate=[&](double X,double Y){return std::array<double,2>{Cos*X-Sin*Y,Sin*X+Cos*Y};};
    O::RootIndex Local;
    for(const auto& Blade:S.Blades){
        const auto N=Rotate(Blade.Root.X,Blade.Root.Y),B=Rotate(Blade.Root.BottomX,Blade.Root.BottomY);
        const double NX=P.X+N[0],NY=P.Y+N[1],BX=P.X+B[0],BY=P.Y+B[1];const auto H=Sample(BX,BY),Q=Sample(NX,NY);
        if(!std::isfinite(H.HeightM+Q.HeightM)||!Habitat(H,Light(BX,BY,H),Patch(BX,BY))||!Habitat(Q,Light(NX,NY,Q),Patch(NX,NY))){++Out.HabitatRejected;continue;}
        const double Residual=std::abs(H.HeightM-Q.HeightM);const auto PixelValue=Encode((H.HeightM-P.Z)*100.,Blade.Ordinal,Generation);
        if(Residual>BermudaSeat::RootResidualM||!ValidPixel(PixelValue,Blade.Ordinal,Generation)){++Out.ResidualRejected;continue;}
        if(!Clear(BX,BY,std::max(Blade.RadiusM,std::hypot(Blade.Root.X-Blade.Root.BottomX,Blade.Root.Y-Blade.Root.BottomY)))||!RootClear(BX,BY,.004)||!RootClear(NX,NY,.004)){++Out.ClearanceRejected;continue;}
        const std::vector<O::Point> Points{{NX,NY},{BX,BY}};if(!WorldRoots.Clears(Points)||!Local.Clears(Points)){++Out.SpacingRejected;continue;}
        Out.Texels[Blade.Ordinal]=PixelValue;Out.Accepted.push_back({Blade.Ordinal,NX,NY,BX,BY,H.HeightM,Residual});Local.Add(Points);
        Out.MaxOffsetErrorM=std::max(Out.MaxOffsetErrorM,std::abs(P.Z+.01*double(PixelValue.HeightCm)-H.HeightM));
    }
    // Sparse dark plugs are not a dense bed. A rejected cell contributes
    // nothing to the world index, texture or budget. Real coverage still
    // requires raster; root fraction is not equivalent to masked projection.
    if(Out.Accepted.size()<std::size_t(std::ceil(MinAcceptedFraction*double(S.Blades.size())))||Out.MaxOffsetErrorM>1.e-6){Out.Texels.clear();Out.Accepted.clear();return Out;}
    for(const auto& Root:Out.Accepted)WorldRoots.Add({{Root.NominalX,Root.NominalY},{Root.BottomX,Root.BottomY}});
    Out.SubmittedTriangles=S.Triangles;Out.SubmittedSourceRoots=unsigned(S.Blades.size());Out.Valid=true;return Out;
}
inline bool VerifyRow(const Cell& C0,const std::vector<Pixel>& GPU){
    if(!C0.Valid||C0.Row>=MaxCells||C0.Texels.size()!=Width||GPU.size()!=Width||GPU!=C0.Texels)return false;
    unsigned Active=0;std::set<unsigned> Seen;
    for(const auto& R:C0.Accepted){if(R.Ordinal>=Width||!Seen.insert(R.Ordinal).second||!ValidPixel(GPU[R.Ordinal],R.Ordinal,C0.Generation)||std::abs(C0.Place.Z+.01*double(GPU[R.Ordinal].HeightCm)-R.BottomZ)>1.e-6)return false;}
    for(unsigned I=0;I<Width;++I){if(ValidPixel(GPU[I],I,C0.Generation))++Active;else if(GPU[I]!=Pixel{})return false;}
    return Active==C0.Accepted.size();
}
// Native qualification must stage an entire hidden cell and perform actual
// collision rays for every accepted bottom/nominal, in bounded tick slices,
// followed by GPU atlas/vertex-factory readback and immutable row generation.
// Never re-use the same row while a visible or previous-frame owner references it.
struct RowLease{std::uint64_t Id=0;unsigned Generation=0,VerifiedRoots=0,AcceptedRoots=0;bool GPUVerified=false,Visible=false;};
inline bool Commit(RowLease& R,unsigned Generation,std::uint64_t Id){
    if(R.Visible||R.Generation!=Generation||R.Id!=Id||!R.GPUVerified||!R.AcceptedRoots||R.VerifiedRoots!=R.AcceptedRoots)return false;
    R.Visible=true;return true;
}
// Attended owner commits an uploaded resource, not a diagnostic readback.
// A distinct type prevents setting GPUVerified without actual readback.
struct OwnerUploadLease{std::uint64_t Id=0;unsigned Generation=0,VerifiedRoots=0,AcceptedRoots=0;bool ResourceValidated=false,FenceComplete=false,Visible=false;};
inline bool CommitOwnerUpload(OwnerUploadLease& R,unsigned Generation,std::uint64_t Id){
    if(R.Visible||R.Generation!=Generation||R.Id!=Id||!R.ResourceValidated||!R.FenceComplete||!R.AcceptedRoots||R.VerifiedRoots!=R.AcceptedRoots)return false;
    R.Visible=true;return true;
}
}
