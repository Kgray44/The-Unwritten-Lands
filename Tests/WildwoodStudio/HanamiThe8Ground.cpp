#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiThe8Ground.h"
#include <cassert>
#include <iostream>
using namespace WildwoodStudio::HanamiThe8Ground;
int main()
{
    SourceAdmission a{};std::vector<ExistingVisual> plants;
    for(unsigned i=1;i<=512;++i)plants.push_back({i,0.,0.,0.,0.,1.,{.92,.91,.72},true,true});
    Habitat open{true,false,false,true,0.,.08,.83,.55,.10,1.,.8};
    assert(Plan(plants,a,[&](auto){return open;}).empty());
    a.NamedHanamiSpring=true;a.ReceiptIdentity=123;a.ActualMaterialAndMotion=true;a.RootedPlantIdentity={11,12,13,14,15};
    const auto p=Plan(plants,a,[&](auto){return open;});assert(p.size()==PlantReplacementBudget);
    auto reversed=plants;std::reverse(reversed.begin(),reversed.end());assert(p==Plan(reversed,a,[&](auto){return open;}));
    for(const auto& x:p){assert(x.Id==x.Original.Id&&x.Variant<3&&Fit(Plants[x.Variant],x.Original.Dimension,x.Scale,x.Original.Scale));}
    auto dark=open;dark.Light=.1;assert(Plan(plants,a,[&](auto){return dark;}).empty());
    auto margin=open;margin.Light=.45;
    assert(Plan(plants,a,[&](auto){return margin;}).empty()); // no tiny single replacement
    auto compact=plants;for(auto& x:compact){x.Dimension={.32,.30,.12};x.RootHalfX=.16;x.RootHalfY=.15;}
    assert(Plan(compact,a,[&](auto){return margin;}).empty()); // no actual child seat callback
    const auto sameSeat=[](const ExistingVisual& x,const MicroChild& y)->std::optional<double>{assert(y.Parent==x.Id);return x.Z;};
    auto low=Plan(compact,a,[&](auto){return margin;},sameSeat);assert(!low.empty()&&low.size()<=MicroParentBudget);
    unsigned childCount=0;std::vector<std::uint64_t> children;
    for(const auto& x:low){
        assert(x.Id==x.Original.Id&&x.Children.size()>=3&&x.Children.size()<=MicroChildrenPerParent);
        childCount+=unsigned(x.Children.size());
        for(const auto& c:x.Children){
            assert(c.Id!=x.Id&&c.Parent==x.Id&&c.Variant>=3&&c.Variant<5&&c.SourceIdentity==a.RootedPlantIdentity[c.Variant]&&c.Scale>=.95&&c.Scale<=1.03);
            const double R=.5*std::hypot(Plants[c.Variant].Width,Plants[c.Variant].Depth)*c.Scale;
            assert(std::abs(c.X-x.Original.X)+R<=x.Original.RootHalfX+1.e-8&&std::abs(c.Y-x.Original.Y)+R<=x.Original.RootHalfY+1.e-8);
            assert(std::find(children.begin(),children.end(),c.Id)==children.end());children.push_back(c.Id);
        }
    }
    assert(childCount<=MicroChildrenPerTile);
    auto reverseCompact=compact;std::reverse(reverseCompact.begin(),reverseCompact.end());
    assert(low==Plan(reverseCompact,a,[&](auto){return margin;},sameSeat));
    assert(Plan(compact,a,[&](auto){return margin;},[](const ExistingVisual&,const MicroChild&)->std::optional<double>{return {};}).empty());
    assert(Plan(plants,a,[&](auto){return margin;},sameSeat).empty()); // tall old plant retained
    for(auto& x:plants)x.Dimension={.04,.04,.08};assert(Plan(plants,a,[&](auto){return open;}).empty());
    auto wet=open;wet.Wet=true;assert(Plan(reversed,a,[&](auto){return wet;}).empty());
    auto noSeat=open;noSeat.ActualSeat=false;assert(Plan(reversed,a,[&](auto){return noSeat;}).empty());
    a.ActualCarpetGeometryAndCount=true;a.CarpetIdentity[0]=71;a.IndependentlyCountedPetals[0]=14;
    assert(!RepresentCarpet(1,2,0,a,13,true,true,true).SourceIdentity);
    assert(!RepresentCarpet(1,2,0,a,14,true,false,true).SourceIdentity);
    const auto c=RepresentCarpet(1,2,0,a,14,true,true,true);assert(c.ExactPetalCount==14&&c.SourceIdentity==71);
    a.ActualCarpetGeometryAndCount=false;assert(!RepresentCarpet(1,2,0,a,14,true,true,true).SourceIdentity);
    std::cout<<"Hanami The8 actual-size role selection, stable visual identities, no envelope expansion, dry coherent habitat and finite carpet representation passed\n";
}
