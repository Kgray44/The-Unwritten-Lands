#include "../../Source/UnwrittenLands/WildwoodStudio/Shrub03Accent.h"
#include <cassert>
#include <set>
#include <cstdio>
using namespace WildwoodStudio::Ecology::Shrub03;
int main(){
    Admission admitted;admitted.PrivateExactTrial=admitted.FreshNativeFourMeshes=admitted.AllPackageHashes=admitted.ActualMaskedRootWindGraph=true;
    for(unsigned i=0;i<4;++i){auto& V=admitted.Variants[i];V.ReviewedVariant=i;V.ExactMeshAndGraph=V.PhysicalRootSeat=V.ActualNoCollision=V.VisibleLowerStemStationary=V.IndependentLeavesRepeat=true;V.NativeReceiptSHA256.fill('a');V.NativeReceiptSHA256[64]=0;V.OpticalReviewSHA256.fill('b');V.OpticalReviewSHA256[64]=0;}auto full=[](double,double){return Site{true,false,false,true,18.,.1,0.,.62,.55,.48,.12,8.};};
    auto clear=[](double,double,double){return true;};
    assert(Plan(42,0,0,{},RawExpected,320,full,clear).empty());
    auto absent=admitted;for(auto& V:absent.Variants)V.VisibleLowerStemStationary=false;assert(Plan(42,0,0,absent,RawExpected,320,full,clear).empty());
    auto wrong=RawExpected;wrong[2].MaxZ+=.001;assert(Plan(42,0,0,admitted,wrong,320,full,clear).empty());
    assert(Plan(42,0,0,admitted,RawExpected,0,full,clear).empty());
    auto onlyA=admitted;for(unsigned i=1;i<4;++i)onlyA.Variants[i].VisibleLowerStemStationary=false;assert(onlyA.Mask()==1);
    auto falseProof=onlyA;falseProof.Variants[0].OpticalReviewSHA256[0]='X';assert(!falseProof.Mask());falseProof=onlyA;falseProof.Variants[1]=falseProof.Variants[0];assert(falseProof.Mask()==1);falseProof=onlyA;falseProof.PrivateExactTrial=false;assert(!falseProof.Mask());
    unsigned totalA=0,minimum=PerTile,maximum=0;std::set<std::uint64_t> ids;std::set<unsigned> variants;unsigned total=0,empty=0,wetTotal=0,shadeTotal=0,meadowTotal=0,blockedTotal=0;
    for(int y=-5;y<=5;++y)for(int x=-5;x<=5;++x){
        auto a=Plan(42,x,y,admitted,RawExpected,320,full,clear);assert(a==Plan(42,x,y,admitted,RawExpected,320,full,clear)&&a.size()<=PerTile);
        auto limited=Plan(42,x,y,admitted,RawExpected,1,full,clear);assert(limited.size()<=1);for(const auto& q:limited)assert(std::find(a.begin(),a.end(),q)!=a.end());
        auto individual=Plan(42,x,y,onlyA,RawExpected,320,full,clear);totalA+=unsigned(individual.size());
        const auto native=Plan(42,x,y,onlyA,RawExpected,320,full,clear,true);for(const auto& q:native){assert(q.Variant==0&&q.Scale==1.&&q.Yaw==0.);assert(std::abs(q.OriginZ+RawExpected[0].MinZ-17.997)<1.e-8);}
        // No remapping: an unqualified candidate is omitted, not silently replaced.
        for(const auto& q:individual){assert(q.Variant==0);auto fullSame=Plan(42,x,y,admitted,RawExpected,320,full,clear);if(auto it=std::find_if(fullSame.begin(),fullSame.end(),[&](const Accent& z){return z.Id==q.Id;});it!=fullSame.end())assert(*it==q);}
        minimum=std::min(minimum,unsigned(a.size()));maximum=std::max(maximum,unsigned(a.size()));total+=unsigned(a.size());empty+=unsigned(a.empty());
        for(auto p:a){assert(ids.insert(p.Id).second&&p.Variant<4&&p.Scale>=.90&&p.Scale<=1.05&&Cell(p.RootX,TileM)==x&&Cell(p.RootY,TileM)==y);variants.insert(p.Variant);const auto b=RawExpected[p.Variant];const double actualZ=p.OriginZ+p.Scale*b.MinZ;assert(std::abs(actualZ-17.997)<1.e-8);}
        auto wet=[&](double a,double b){auto s=full(a,b);s.Wet=true;s.WaterDepthM=.01;return s;};
        auto shade=[&](double a,double b){auto s=full(a,b);s.Exposure=.10;s.Canopy=.95;return s;};
        auto meadow=[&](double a,double b){auto s=full(a,b);s.Exposure=.95;s.Canopy=.05;return s;};
        wetTotal+=unsigned(Plan(42,x,y,admitted,RawExpected,320,wet,clear).size());shadeTotal+=unsigned(Plan(42,x,y,admitted,RawExpected,320,shade,clear).size());meadowTotal+=unsigned(Plan(42,x,y,admitted,RawExpected,320,meadow,clear).size());blockedTotal+=unsigned(Plan(42,x,y,admitted,RawExpected,320,full,[](double,double,double){return false;}).size());
    }
    std::printf("Ranked ideal habitat actual counts all=%u A=%u min=%u max=%u variants=%zu empty=%u wet=%u shade=%u meadow=%u blocked=%u\n",total,totalA,minimum,maximum,variants.size(),empty,wetTotal,shadeTotal,meadowTotal,blockedTotal);std::fflush(stdout);
    assert(totalA>0&&totalA<total&&total>100&&total<=121*PerTile&&minimum<maximum&&variants.size()==4&&wetTotal==0&&shadeTotal==0&&meadowTotal==0&&blockedTotal==0);
    PlanDiagnostics fertile,blocked,wetEvidence;unsigned actualQueries=0;
    // A-like moist partial light with genuine physical rejection before a
    // later distinct A candidate; no habitat/collision threshold is changed.
    for(int y=-10;y<=10&&actualQueries<3;++y)for(int x=-10;x<=10&&actualQueries<3;++x){
        actualQueries=0;
        auto retry=Plan(42,x,y,onlyA,RawExpected,320,full,[&](double,double,double){return ++actualQueries>2;},true,&fertile);
        assert(fertile.Sampled==64&&fertile.HabitatEligible==64&&fertile.PhysicalAttempted<=MaxPhysicalClearance&&fertile.Ranked+fertile.PatchRejected+fertile.VariantRejected+fertile.FitRejected==fertile.HabitatEligible);
        assert(fertile.Accepted==retry.size()&&fertile.PhysicalRejected<=2&&fertile.PhysicalAttempted==fertile.PhysicalRejected+fertile.Accepted);
        if(actualQueries>=3)assert(!retry.empty());
    }
    assert(actualQueries>=3);
    const auto none=Plan(42,0,0,onlyA,RawExpected,320,full,[](double,double,double){return false;},true,&blocked);
    assert(none.empty()&&blocked.Accepted==0&&blocked.PhysicalAttempted==blocked.PhysicalRejected);
    auto bog=[&](double x,double y){auto t=full(x,y);t.Wet=true;return t;};
    assert(Plan(42,0,0,onlyA,RawExpected,320,bog,clear,true,&wetEvidence).empty()&&wetEvidence.HabitatEligible==0&&wetEvidence.PhysicalAttempted==0);
    std::printf("SHRUB03 independent accent source fixture: %u placements, %zu variants, %u empty tiles; no wet/shade/meadow/blocked admission\n",total,variants.size(),empty);
}
