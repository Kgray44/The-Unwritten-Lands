#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <map>
namespace A=WildwoodStudio::ForestArt;
using A::Role;
int main(){
    auto m=NativeGroundReadbackFixture();PopulateCC0ActualBounds(m);m.SpatialLayers=true;m.GeologicalLayers=true;m.GroundArtTrial=true;
    // Actual d533 independent native fresh readback, centimetres converted to m.
    const A::ScanDimensions branch[]={{.323063736,1.299152908,.340985290},{.151163793,1.038503799,.141887359},{.130568962,.777125854,.143259794}};
    const A::ScanDimensions tuft[]={{.119121857,.119762416,.156930378},{.179126997,.199268369,.179564011},{.261677132,.249510345,.231661503},{.317376099,.361925735,.260376492},{.355569382,.433246555,.403236134}};
    const A::ScanDimensions flowers[]={{.275726776,.228235779,.185851623},{.251713028,.30665802,.144528322},{.257147179,.186339970,.175587368},{.186736603,.222927452,.149497896},{.188279877,.216305904,.123658178}};
    for(unsigned v=0;v<3;++v)m.Scans[unsigned(Role::GroundBranch)][v]=branch[v];
    for(unsigned v=0;v<5;++v){m.Scans[unsigned(Role::GroundTuft)][v]=tuft[v];m.Scans[unsigned(Role::GroundCelandine)][v]=flowers[v];}
    auto vary=m;vary.GroundArtVariations=true;
    unsigned grassCount=0,flowerCount=0;
    for(int habitat=0;habitat<3;++habitat){
        const auto sample=[&](double x,double y){const double gx=.04,gy=.02,n=std::sqrt(1.+gx*gx+gy*gy);const bool wet=std::abs(x)<1.;
            return A::Site{true,10.+gx*x+gy*y,wet?.1:0.,-gx/n,-gy/n,1./n,std::hypot(gx,gy),habitat==0?.42:.84,habitat==0?.73:.28,habitat==0?.24:.71,habitat==0?.35:.19,.12,std::abs(x)+3.,wet,wet};};
        for(int y=-2;y<=2;++y)for(int x=-3;x<=3;++x){
            const auto seed=0x5712ull+std::uint64_t(habitat);
            const auto first=A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&m);
            const auto newplan=A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&vary);
            assert(first.Items.size()==newplan.Items.size()&&first.GroundAccents==newplan.GroundAccents&&newplan.GroundVariantReplaced<=A::GroundVariantBudget);
            assert(A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&m,false,true,true).Items==A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&vary,false,true,true).Items);
            unsigned changed=0;
            for(std::size_t i=0;i<first.Items.size();++i){
                const auto& a=first.Items[i];auto b=newplan.Items[i];
                if(b.OriginalVisualRole==Role::Count){assert(a==b);continue;}
                ++changed;assert(b.Id==a.Id&&b.OriginalVisualRole==a.Kind&&b.OriginalVisualVariant==a.Variant);
                assert(a.Interaction==A::Contact::Rooted&&b.Interaction==a.Interaction);
                assert(a.Kind==Role::Grass||a.Kind==Role::Flower);
                assert(b.Kind==(a.Kind==Role::Grass?Role::GroundTuft:Role::GroundCelandine));
                grassCount+=unsigned(a.Kind==Role::Grass);flowerCount+=unsigned(a.Kind==Role::Flower);
                const auto* old=m.Scan(a.Kind,a.Variant);const auto* fresh=m.Scan(b.Kind,b.Variant);assert(old&&fresh);
                assert(b.Scale>=.82&&b.Scale<=1.18&&fresh->WidthM*b.Scale<=old->WidthM*b.OriginalVisualScale+1.e-9&&fresh->DepthM*b.Scale<=old->DepthM*b.OriginalVisualScale+1.e-9&&fresh->HeightM*b.Scale<=old->HeightM*b.OriginalVisualScale*1.04+1.e-9);
                b.Kind=a.Kind;b.Variant=a.Variant;b.Scale=a.Scale;b.TargetLengthM=a.TargetLengthM;b.OriginalVisualRole=Role::Count;b.OriginalVisualVariant=0;b.OriginalVisualScale=0.;
                assert(a==b); // all stable positions, IDs, roots, semantics identical
            }
            assert(changed==newplan.GroundVariantReplaced);
            assert(A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&vary).Items==newplan.Items);
        }
    }
    assert(grassCount>0&&flowerCount>0);
    std::printf("Ground variation same accepted identities: grass=%u flower=%u, no displacement or extra capacity\n",grassCount,flowerCount);
}
