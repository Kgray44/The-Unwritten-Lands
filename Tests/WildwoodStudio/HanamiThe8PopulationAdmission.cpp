#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiThe8PopulationAdmission.h"
#include <cassert>
#include <iostream>
using namespace WildwoodStudio::HanamiThe8Ground;
int main(){
    VerifiedEvidence e{};assert(!BindVerified(e).ReceiptIdentity);
    e.NamedHanamiV7=true;e.ExactProfileVerified=true;e.ReceiptIdentity=1;e.ManifestSHA256=std::string(64,'a');
    VariantEvidence v{1,11,std::string(64,'b'),std::string(64,'c'),std::string(64,'d'),std::string(64,'e'),true,true,true,false,0};
    e.Variants={v};assert(!BindVerified(e).Rooted(1));v.ActualMotionOrContact=true;e.Variants={v};
    auto a=BindVerified(e);assert(a.Rooted(1)&&!a.Rooted(0)&&!a.Rooted(2)&&!a.Carpet(0));
    auto w=v;w.Variant=5;w.SourceIdentity=22;w.BiologicalPetalCount=36;e.Variants={v,w};assert(!BindVerified(e).ReceiptIdentity);
    w.BiologicalPetalCount=37;e.Variants={v,w};a=BindVerified(e);assert(a.Rooted(1)&&a.Carpet(0)&&!a.Carpet(1));
    e.Variants={v,w,w};assert(!BindVerified(e).ReceiptIdentity);
    std::vector<AcceptedPetal> stock;std::vector<CarpetPoint> points;
    for(unsigned i=0;i<37;++i){const double x=.02*double(i);stock.push_back({100+i,2,x,0.,0.,true,true,false});points.push_back({x,0.,0.,true,true});}
    const auto q=ClaimExactCarpet(2,3,0,a,stock,points,{});assert(q.Representation.ExactPetalCount==37&&q.ExistingTokens.size()==37);
    auto reversed=stock;std::reverse(reversed.begin(),reversed.end());assert(ClaimExactCarpet(2,3,0,a,reversed,points,{}).ExistingTokens==q.ExistingTokens);
    assert(!ClaimExactCarpet(2,3,0,a,stock,points,{100}).Representation.SourceIdentity);
    stock[0].PlayerContact=true;assert(!ClaimExactCarpet(2,3,0,a,stock,points,{}).Representation.SourceIdentity);stock[0].PlayerContact=false;
    points[0].X+=.006;assert(!ClaimExactCarpet(2,3,0,a,stock,points,{}).Representation.SourceIdentity);
    points[0].X-=.006;points[0].ActualTerrainSupport=false;assert(!ClaimExactCarpet(2,3,0,a,stock,points,{}).Representation.SourceIdentity);
    std::cout<<"Exact per-variant source, uneven, optical, motion/contact approval and same-id finite stock claims passed\n";
}
