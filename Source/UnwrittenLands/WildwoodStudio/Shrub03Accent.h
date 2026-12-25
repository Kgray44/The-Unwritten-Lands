#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
namespace WildwoodStudio::Ecology::Shrub03 {
// Independent moist, bright understory-edge accent. Not a grass, fern, tree,
// wetland species or runtime admission. No role numbers or existing assets
// change until a real exact native derivative and visible wind qualify.
// A variant is independently admitted only after exact asset, physical
// seat/no-collision, and optical evidence. The buried basal point is not a
// visible pixel; lower-stem stationarity and repeated DIFFERENTIAL leaf motion
// are separate requirements. Digest fields refer to externally reviewed
// immutable receipts, not automatically generated approvals.
struct VariantProof {
    unsigned ReviewedVariant=4;
    bool ExactMeshAndGraph=false,PhysicalRootSeat=false,ActualNoCollision=false;
    bool VisibleLowerStemStationary=false,IndependentLeavesRepeat=false;
    std::array<char,65> NativeReceiptSHA256{},OpticalReviewSHA256{};
    static constexpr bool Digest(const std::array<char,65>& D){
        bool nonzero=false;for(unsigned i=0;i<64;++i){const char c=D[i];
            if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
            nonzero=nonzero||c!='0';
        }return nonzero&&D[64]=='\0';
    }
    constexpr bool Ready(unsigned V)const{return V<4&&ReviewedVariant==V&&ExactMeshAndGraph&&PhysicalRootSeat&&ActualNoCollision&&VisibleLowerStemStationary&&IndependentLeavesRepeat&&Digest(NativeReceiptSHA256)&&Digest(OpticalReviewSHA256);}
};
struct Admission {
    bool PrivateExactTrial=false,FreshNativeFourMeshes=false,AllPackageHashes=false;
    bool ActualMaskedRootWindGraph=false;
    std::array<VariantProof,4> Variants{};
    constexpr bool Ready(unsigned V)const{return PrivateExactTrial&&FreshNativeFourMeshes&&AllPackageHashes&&ActualMaskedRootWindGraph&&V<Variants.size()&&Variants[V].Ready(V);}
    constexpr unsigned Mask()const{unsigned M=0;for(unsigned V=0;V<Variants.size();++V)if(Ready(V))M|=(1u<<V);return M;}
};
struct SourceBounds {double MinX=0.,MaxX=0.,MinY=0.,MaxY=0.,MinZ=0.,MaxZ=0.,RootX=0.,RootY=0.;};
// Actual raw glTF local axes -> intended native LH metres (x,z,y), no baked
// authored lineup offset. These are source expectations, NOT imported asset
// measurements or runtime authorization. Caller supplies real native values.
inline constexpr std::array<SourceBounds,4> RawExpected{{
    {-.0735438168,.1270800233,-.0727055892,.0784974396,-.00182571495,.4009580910,-.00168231910,-.00004292803},
    {-.0926557928,.0916472822,-.0621100329,.0604501292,-.00084605307,.3516577780,-.00189715077,-.00067677803},
    {-.0353968367,.0604163557,-.0527443402,.0604114980,-.00083098758,.3035638034,-.00187846355,-.00053472468},
    {-.0477474071,.0650250688,-.0350885279,.0541900508,-.00095365167,.2545975745,-.00213843095,-.00076285104}
}};
inline constexpr std::array<const char*,4> CandidatePaths{{
    "/Game/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_a.SM_shrub_03_a",
    "/Game/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_b.SM_shrub_03_b",
    "/Game/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_c.SM_shrub_03_c",
    "/Game/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_d.SM_shrub_03_d"
}};
inline bool ExactBounds(const std::array<SourceBounds,4>& D){
    for(std::size_t i=0;i<D.size();++i){const auto a=D[i],b=RawExpected[i];
        const std::array<double,8> x{a.MinX,a.MaxX,a.MinY,a.MaxY,a.MinZ,a.MaxZ,a.RootX,a.RootY},y{b.MinX,b.MaxX,b.MinY,b.MaxY,b.MinZ,b.MaxZ,b.RootX,b.RootY};
        for(std::size_t j=0;j<x.size();++j)if(!std::isfinite(x[j])||std::abs(x[j]-y[j])>2.e-6)return false;
    }return true;
}
struct Site {
    bool Valid=false,Wet=false,Channel=false,ArrivalOrPathClear=false;
    double TerrainM=0.,Slope=0.,WaterDepthM=0.,Moisture=0.,Exposure=0.,Canopy=0.,Rock=0.,DrainageM=0.;
};
struct Accent{std::uint64_t Id=0;unsigned Variant=0;double RootX=0.,RootY=0.,OriginX=0.,OriginY=0.,OriginZ=0.,Yaw=0.,Scale=1.,RadiusM=0.;bool operator==(const Accent&)const=default;};
inline constexpr int TileM=16,CellM=2;
inline constexpr unsigned PerTile=6;
inline constexpr double Pi=3.14159265358979323846;
inline std::uint64_t Mix(std::uint64_t a){a+=0x9e3779b97f4a7c15ull;a=(a^(a>>30))*0xbf58476d1ce4e5b9ull;a=(a^(a>>27))*0x94d049bb133111ebull;return a^(a>>31);}
inline double Unit(std::uint64_t a){return double(Mix(a)>>11)*0x1p-53;}
inline std::uint64_t Key(std::uint64_t Seed,int X,int Y){return Mix(Seed^0x5348525542303355ull^Mix(std::uint32_t(X))^(Mix(std::uint32_t(Y))<<1));}
inline int Cell(double x,double step){return int(std::floor(x/step));}
inline double Smooth(double x){const double q=std::clamp(x,0.,1.);return q*q*(3.-2.*q);}
inline double Patch(std::uint64_t seed,double x,double y,double step){
    const int i=Cell(x,step),j=Cell(y,step);const double u=Smooth(x/step-i),v=Smooth(y/step-j);
    const double a=std::lerp(Unit(Key(seed,i,j)),Unit(Key(seed,i+1,j)),u);
    const double b=std::lerp(Unit(Key(seed,i,j+1)),Unit(Key(seed,i+1,j+1)),u);return std::lerp(a,b,v);
}
inline bool Dry(const Site& s){return s.Valid&&!s.Wet&&!s.Channel&&s.ArrivalOrPathClear&&std::isfinite(s.TerrainM)&&std::isfinite(s.WaterDepthM)&&s.WaterDepthM>=0.&&s.WaterDepthM<=.001&&std::isfinite(s.Slope)&&s.Slope>=0.&&s.Slope<=.42&&std::isfinite(s.DrainageM)&&s.DrainageM>=1.8&&std::isfinite(s.Rock)&&s.Rock>=0.&&s.Rock<=.65;}
inline double Habitat(const Site& s){
    if(!Dry(s)||!std::isfinite(s.Moisture)||!std::isfinite(s.Exposure)||!std::isfinite(s.Canopy)||s.Moisture<.30||s.Moisture>.95||s.Canopy<.18||s.Canopy>.80||s.Exposure<.22||s.Exposure>.89||s.Rock>.42)return 0.;
    // Strongest in humid, partial light, intermediate shrub edge; not
    // submerged banks, bare alpine rock, dense conifer shade or open meadow.
    const auto band=[](double a,double mid,double width){return std::max(0.,1.-std::abs(a-mid)/width);};
    return band(s.Moisture,.62,.34)*band(s.Canopy,.48,.34)*band(s.Exposure,.55,.36)*(.35+.65*(1.-s.Rock/.42));
}
// Sample = actual physical terrain/habitat; Clear = complete signed neighbor
// halo (rooted plants, tree trunk, deadwood, actual rock and navigation/arrival
// exclusion); spareCapacity = already accepted canonical tile budget remainder.
// No existing item may be evicted, retyped or resized. Candidate IDs and roots
// depend on signed world cells, not stream order or random game sequence.
struct PlanDiagnostics {
    unsigned Sampled=0,HabitatEligible=0,VariantRejected=0,PatchRejected=0,Ranked=0,FitRejected=0;
    unsigned Desired=0,SupportRejected=0,PhysicalAttempted=0,PhysicalRejected=0,Accepted=0,Untried=0;
    bool operator==(const PlanDiagnostics&)const=default;
};
inline constexpr unsigned MaxPhysicalClearance=24;
template<class Sampler,class Clear> std::vector<Accent> Plan(std::uint64_t Seed,int Tx,int Ty,const Admission& A,const std::array<SourceBounds,4>& Native,unsigned spareCapacity,Sampler sample,Clear clear,bool exactNativePose=false,PlanDiagnostics* evidence=nullptr){
    PlanDiagnostics stats;std::vector<Accent> out;
    const auto finish=[&](){stats.Accepted=unsigned(out.size());if(evidence)*evidence=stats;return out;};
    if(!A.Mask()||!ExactBounds(Native)||!spareCapacity||Tx< -16||Tx>=16||Ty< -16||Ty>=16)return finish();
    struct Ranked {Accent Item;double Height,Score;};
    std::vector<Ranked> candidates;double sumWeight=0.;
    for(int cy=Ty*(TileM/CellM);cy<(Ty+1)*(TileM/CellM);++cy)for(int cx=Tx*(TileM/CellM);cx<(Tx+1)*(TileM/CellM);++cx){
        ++stats.Sampled;
        const auto k=Key(Seed,cx,cy);const double x=(cx+.5)*CellM+.65*(Unit(k^1)-.5),y=(cy+.5)*CellM+.65*(Unit(k^2)-.5);
        const auto h=sample(x,y);const double habitat=Habitat(h);if(habitat<=0.)continue;
        ++stats.HabitatEligible;
        // Preserve the canonical variant and ID. An unqualified B/C/D cell is
        // OMITTED, never repurposed as an A clone.
        const unsigned variant=unsigned(Mix(k^4)%4);if(!A.Ready(variant)){++stats.VariantRejected;continue;}
        const double patch=Patch(Seed^0x61eafe1ull,x,y,6.),band=Patch(Seed^0x61eafe2ull,x,y,24.);
        // Two coherent spatial scales favor clusters. The previous product
        // of narrow habitat factors and two hard-zero ramps gave almost no
        // opportunities even in genuine habitat; rank the eligible sites
        // instead of repeatedly discarding them before real physical checks.
        if(patch<.25&&band<.30){++stats.PatchRejected;continue;}
        const auto& b=Native[variant];const double scale=exactNativePose?1.:.90+.15*Unit(k^5),angle=exactNativePose?0.:2.*Pi*Unit(k^6),co=std::cos(angle),si=std::sin(angle);
        const double radius=scale*std::hypot(std::max(std::abs(b.MinX-b.RootX),std::abs(b.MaxX-b.RootX)),std::max(std::abs(b.MinY-b.RootY),std::abs(b.MaxY-b.RootY)));
        if(!std::isfinite(radius)||radius<=0.||radius>.18){++stats.FitRejected;continue;}
        const double rx=scale*(co*b.RootX-si*b.RootY),ry=scale*(si*b.RootX+co*b.RootY);
        const double priority=.60*habitat+.25*patch+.15*band+.0001*Unit(k^3);
        const double weight=(.04+.15*habitat)*(.35+.65*patch)*(.45+.55*band);
        sumWeight+=weight;++stats.Ranked;
        candidates.push_back({{Mix(k^0x6a045d9ull),variant,x,y,x-rx,y-ry,h.TerrainM-scale*b.MinZ-.003,angle,scale,radius},h.TerrainM,priority});
    }
    // At most six native opportunities per eligible tile; density follows
    // physical habitat opportunity + coherent patch weights, never a quota
    // for wetlands, deep shade, arrival lanes, open meadow or bare hillside.
    stats.Desired=std::min({PerTile,spareCapacity,unsigned(candidates.size()),unsigned(std::ceil(sumWeight))});
    std::sort(candidates.begin(),candidates.end(),[](const Ranked& L,const Ranked& R){return L.Score!=R.Score?L.Score>R.Score:L.Item.Id<R.Item.Id;});
    unsigned examined=0;
    for(const auto& c:candidates){
        if(out.size()>=stats.Desired||stats.PhysicalAttempted>=MaxPhysicalClearance)break;
        ++examined;const auto& a=c.Item;
        bool support=true;for(int j=0;j<8;++j){const double q=2.*Pi*j/8.;const auto t=sample(a.RootX+.025*std::cos(q),a.RootY+.025*std::sin(q));if(!Dry(t)||std::abs(t.TerrainM-c.Height)>.018){support=false;break;}}
        if(!support){++stats.SupportRejected;continue;}
        ++stats.PhysicalAttempted;if(!clear(a.RootX,a.RootY,a.RadiusM+.07)){++stats.PhysicalRejected;continue;}
        out.push_back(a);
    }
    stats.Untried=unsigned(candidates.size())-examined;
    std::sort(out.begin(),out.end(),[](const Accent&a,const Accent&b){return a.Id<b.Id;});
    return finish();

}
}
