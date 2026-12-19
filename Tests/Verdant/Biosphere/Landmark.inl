// Exploratory capacity of A45 in a fresh Ridge. No old-world overrides,
// no proposals accepted. A full disc test is intentionally conservative.
// All physical, wildlife and wood event authorizations remain with Core.
namespace OG=Verdant::Arbor::OldGrowth;
namespace TW=Terra::Woodland;
namespace EC=Verdant::Ecoregions;
const auto& form=OG::TwinCrest;
const auto rows=plan.Rows();
std::map<WoodlandFixture::Cell,std::vector<unsigned>> cells;
for (unsigned j=0;j<rows.size();++j)
    cells[WoodlandFixture::KeyAt(rows[j].Tree.X,rows[j].Tree.Y)].push_back(j);
unsigned forest=0,footing=0,soffit=0,cleared=0,withoutCrown=0,strict=0;
std::ofstream sample104("Lineage104.csv");
sample104<<"X,Y,Z,Scale,Age,OldGrowth,Exposure,Moisture,Pocket,Grade,Clearance,GapM\n"<<std::setprecision(17);
const unsigned salt=w.Digest^w.Producer^0x38ab24c7u;
for (int j=-60;j<60;++j)
for (int i=-60;i<60;++i)
{
    const auto draw=[&](unsigned k){return Coast::Unit(salt,i,j,46000+k);};
    const double x=8.*(i+.15+.70*draw(0)),y=8.*(j+.15+.70*draw(1));
    const auto site=w.At(x,y);
    if (!site || site->ElevationM<5. || site->ElevationM>74. || site->CoastM<12. ||
        site->ChannelM<20. || site->Soil<.4 || site->Bedrock>.5) continue;
    const auto region=EC::Sample(w,x,y,*site);
    const auto soil104=TW::At(w,x,y);
    if (!region || !soil104 || region->Age<.49 || region->Density<.38 ||
        region->Exposure>form.Exposure.Max || region->Exposure<form.Exposure.Min ||
        region->Moisture<form.Moisture.Min || region->Moisture>form.Moisture.Max ||
        region->Salt>form.MaxSalt || region->Disturbance>.59) continue;
    ++forest;
    const double scale=std::round(1000.*(.92+.14*draw(2)))*.001;
    // A geometric search envelope, not permission to use any packing.
    const double root=form.RootM*scale+.025,crown=form.CrownM*scale+.05;
    const auto base104=TW::Footprint(w,x,y,root);
    if (!base104 || base104->Grade>form.MaxGrade ||
        std::max(base104->Above,base104->Below)>form.ReliefM*scale) continue;
    ++footing;
    const auto top104=TW::CrownFootprint(w,x,y,crown);
    if (!top104 || !OG::Support(scale,base104->Grade,std::max(base104->Above,base104->Below),
                                top104->Above+2.35+.05)) continue;
    ++soffit;
    if (std::hypot(x,y)<6.71+crown || (x> -crown && x<68.+crown && std::abs(y)<3.55+crown) ||
        (x>43.-crown && x<61.+crown && y> -crown && y<7.+crown)) continue;
    const auto [u,v]=WoodlandFixture::KeyAt(x,y);
    bool effective=true;
    // 13 m water masks + 5.99 m crown exceed a single 16 m bin.
    for (int dj=v-2;dj<=v+2;++dj)
    for (int di=u-2;di<=u+2;++di)
    {
        auto it=fixture->Masks.find({di,dj});
        if (it!=fixture->Masks.end()) for (const auto& m:it->second)
            if (std::hypot(x-m.X,y-m.Y)<=crown+m.R) effective=false;
    }
    if (!effective) continue;
    ++cleared;
    double gap=16.,stemGap=16.;
    for (int dj=v-1;dj<=v+1;++dj)
    for (int di=u-1;di<=u+1;++di)
    {
        const auto it=cells.find({di,dj});
        if (it!=cells.end()) for (auto k:it->second)
        {
            const auto& tree=rows[k].Tree;
            const auto* art=Art::Find(tree.Form);
            const double d=std::hypot(x-tree.X,y-tree.Y);
            stemGap=std::min(stemGap,d-root-std::max(1.15,art->RootM)*tree.Scale-.14);
            gap=std::min(gap,d-crown-art->CrownM*tree.Scale-.075);
        }
    }
    withoutCrown+=stemGap>0.;
    strict+=gap>0. && stemGap>0.;
    sample104<<x<<','<<y<<','<<site->ElevationM<<','<<scale<<','<<region->Age<<','
             <<region->Weight(EC::Family::OldGrowth)<<','<<region->Exposure<<','<<region->Moisture<<','
             <<soil104->Pocket<<','<<base104->Grade<<','<<form.ClearanceM*scale-top104->Above<<','<<gap<<'\n';
}
assert(sample104);
std::printf("lineage104 provisional habitat=%u grade=%u head=%u dry=%u root=%u crown=%u active=0\n",
            forest,footing,soffit,cleared,withoutCrown,strict);
