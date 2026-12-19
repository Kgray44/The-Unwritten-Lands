// Fresh-Ridge opportunity only. The same jittered site, scale, support
// and neighbourhood are evaluated for each library. These alternatives
// can overlap one another. The counts are not additive or approved grants.
namespace OG=Verdant::Arbor::OldGrowth;
namespace TW=Terra::Woodland;
namespace EC=Verdant::Ecoregions;
struct Capacity
{
    const Art::Profile& Form;
    unsigned Forest=0,Footing=0,Soffit=0,Cleared=0,WithoutCrown=0,Strict=0;
    std::ofstream Samples;
    explicit Capacity(const Art::Profile& a):Form(a),Samples("Lineage"+std::to_string(a.Code)+".csv")
    {
        assert(a.RootM==2.35 && a.MaxGrade==.22 && a.ReliefM==.517 &&
               a.MinScale==.92 && a.MaxScale==1.06 && a.CrownM*1.06+.05<6.);
        Samples<<"X,Y,Z,Scale,Age,OldGrowth,Exposure,Moisture,Pocket,Grade,Clearance,GapM,RootGapM\n"
               <<std::setprecision(17);
    }
};
Capacity trials[]={Capacity(OG::TwinCrest)
#ifdef BIOSPHERE_DOMINANTS
    ,Capacity(Verdant::Arbor::Dominants::Hemlock),Capacity(Verdant::Arbor::Dominants::Sugar)
#endif
};
const auto rows=plan.Rows();
std::map<WoodlandFixture::Cell,std::vector<unsigned>> cells;
for (unsigned j=0;j<rows.size();++j)
    cells[WoodlandFixture::KeyAt(rows[j].Tree.X,rows[j].Tree.Y)].push_back(j);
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
    if (!region || !soil104 || region->Age<.49 || region->Density<.38 || region->Disturbance>.59) continue;
    const double scale=std::round(1000.*(.92+.14*draw(2)))*.001;
    const double root=OG::TwinCrest.RootM*scale+.025;
    const auto base104=TW::Footprint(w,x,y,root);
    for (auto& trial:trials)
    {
        const auto& form=trial.Form;
        if (region->Exposure>form.Exposure.Max || region->Exposure<form.Exposure.Min ||
            region->Moisture<form.Moisture.Min || region->Moisture>form.Moisture.Max ||
            region->Salt>form.MaxSalt) continue;
        ++trial.Forest;
        if (!base104 || base104->Grade>form.MaxGrade ||
            std::max(base104->Above,base104->Below)>form.ReliefM*scale) continue;
        ++trial.Footing;
        const double crown=form.CrownM*scale+.05;
        const auto top104=TW::CrownFootprint(w,x,y,crown);
        if (!top104) continue;
        const double relief=std::max(base104->Above,base104->Below);
        const double head=top104->Above+2.35+.05;
        bool pass=OG::Support(scale,base104->Grade,relief,head);
#ifdef BIOSPHERE_DOMINANTS
        if (form.Code!=OG::TwinCrest.Code)
            pass=Verdant::Arbor::Dominants::Support(form.Code,scale,base104->Grade,relief,head);
#endif
        if (!pass) continue;
        ++trial.Soffit;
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
        ++trial.Cleared;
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
        trial.WithoutCrown+=stemGap>0.;
        trial.Strict+=gap>0. && stemGap>0.;
        trial.Samples<<x<<','<<y<<','<<site->ElevationM<<','<<scale<<','<<region->Age<<','
                 <<region->Weight(EC::Family::OldGrowth)<<','<<region->Exposure<<','<<region->Moisture<<','
                 <<soil104->Pocket<<','<<base104->Grade<<','<<form.ClearanceM*scale-top104->Above<<','<<gap<<','<<stemGap<<'\n';
    }
}
for (const auto& trial:trials)
{
    assert(trial.Samples);
    std::printf("lineage%u provisional habitat=%u grade=%u head=%u dry=%u root=%u crown=%u active=0\n",
        trial.Form.Code,trial.Forest,trial.Footing,trial.Soffit,trial.Cleared,trial.WithoutCrown,trial.Strict);
}
