// Compare the mixed editor receipts at 2e74f668 to the complete offline
// proposal stream. Deliberately avoid any change to the placement headers.
#define main OriginalCorrieControl
#include "CorrieFern.cpp"
#undef main
#include "Verdant/Biosphere/BeltMix.h"
#include <iomanip>

namespace
{
void Mixed(const W::World& w,WoodlandFixture& s)
{
    W::BeltMix plan;
    auto clear=[&](double x,double y,double r){return s.Clear(x,y,r);};
    assert(plan.Build(w,.64f,clear,true));
    s.Parents.clear();
    s.Identity=14695981039346656037ull;
    for (const auto& r:plan.Rows())
    {
        const auto& p=r.Tree;
        s.Parents.push_back(p);
        const auto* crown=Art::CrownFor(p.Form,p.Id);
        s.Identity=((s.Identity^p.Id)*1099511628211ull^(p.Form*4+(crown ? crown->Slot : 0u)))*1099511628211ull;
    }
    assert(s.Identity==0xbd81ec3a3c469280ull);
}
void Report(const InitialFloor& s,const W::World& w,const W::Canopy& c,std::span<const W::Bud> rows,
            const std::string& name,unsigned omitted,std::uint64_t actual)
{
    std::vector<W::Bud> kept;
    std::map<unsigned,unsigned> forms;
    Receipt receipt;
    std::ofstream file(name+".csv");
    file<<"Id,Parent,Code,X,Y,Radius,Mask,NormalZ,Shade,Sun,Soil,Bedrock,Moisture,GradeMargin,ReliefMargin\n"<<std::setprecision(17);
    for (const auto& b:rows)
    {
        const auto m=Fit(s,w,b);
        const auto p=w.At(b.X,b.Y).value();
        const auto f=c.At(w,b.X,b.Y).value();
        const auto hit=W::DryContact(w,b,p.ElevationM,true);
        file<<b.Id<<','<<b.Parent<<','<<b.Code<<','<<b.X<<','<<b.Y<<','<<b.RadiusM<<','<<Reasons[m]<<','
            <<p.NormalZ<<','<<f.Shade<<','<<f.Sun<<','<<p.Soil<<','<<p.Bedrock<<','<<p.Moisture<<','
            <<b.MaxGrade-std::hypot(p.NormalX,p.NormalY)/p.NormalZ<<','<<(hit?b.ReliefM-hit->Residual:-1.)<<'\n';
        if (m==Keep) {++forms[b.Code]; kept.push_back(b); receipt.Add(b);}
    }
    file.close();
    assert(file);
    for (const auto& [form,n]:forms) std::printf("%u=%u ",form,n);
    std::printf(" %s proposed=%zu accepted=%u ids=%016llx\n",name.c_str(),rows.size(),receipt.Count,receipt.Hash);
    Receipt prefix;
    unsigned matches=0;
    for (std::size_t k=0;k+omitted<=kept.size();++k)
    {
        if (omitted==1 ? kept[k].Code==503 :
            (int(kept[k].Code==441)+int(kept[k+1].Code==441)+int(kept[k+2].Code==441)==1 &&
             int(kept[k].Code==521)+int(kept[k+1].Code==521)+int(kept[k+2].Code==521)==2))
        {
            Receipt trial=prefix;
            for (std::size_t n=k+omitted;n<kept.size();++n) trial.Add(kept[n]);
            if (trial.Hash==actual)
            {
                ++matches;
                for (std::size_t j=k;j<k+omitted;++j) Inspect(s,w,c,rows,kept[j]);
            }
        }
        prefix.Add(kept[k]);
    }
    std::printf("contiguous matches=%u\n",matches);
}

void Compare(const InitialFloor& s,const W::World& w,const W::Canopy& c,bool control)
{
    constexpr unsigned token=129;
    W::Regeneration prior;
    assert(prior.Begin(c,w,token,s.Prior.size()+unsigned(control)));
    for (const auto& d:s.Prior) assert(prior.Keep(d.X,d.Y,d.R));
    // A synthetic closed point only in the second, causal test. If the
    // isolated fern disappears, compare every subsequent layer afresh.
    if (control) assert(prior.Keep(-236.893,195.177,.0001));
    while (!prior.Ready()) assert(prior.Step(c,w,token,32));
    const auto reg=prior.Resolve(c,w,token).value();
    const std::string tag=control?"Point":"Portable";
    Report(s,w,c,reg,tag+"Regeneration",1,0x3703779b22eb19caull);
    W::Thicket brush;
    W::AdvanceGrowth young;
    W::DryShade shade;
    W::Brakes brakes;
    assert(brush.Begin(c,w,token,prior));
    while (!brush.Ready()) assert(brush.Step(c,w,token,prior,32));
    assert(young.Begin(c,w,token,prior,brush));
    while (!young.Ready()) assert(young.Step(c,w,token,prior,brush,32));
    assert(shade.Begin(c,w,token,prior,brush,young));
    while (!shade.Ready()) assert(shade.Step(c,w,token,prior,brush,young,32));
    assert(brakes.Begin(c,w,token,prior,brush,young,shade,true));
    while (!brakes.Ready()) assert(brakes.Step(c,w,token,prior,brush,young,shade,s,32));
    Report(s,w,c,brakes.Resolve(c,w,token,prior,brush,young,shade).value(),tag+"Brakes",3,0xf3fa72cde64f5667ull);
}
}

int main()
{
    const auto w=Route::ForestFor({232,512.,84.},Route::Corrie.Digest);
    auto floor=std::make_unique<InitialFloor>(w,true,nullptr,Mixed);
    W::Canopy c;
    for (const auto& t:floor->Parents) assert(c.Add(t));
    assert(c.Freeze(w));
    Compare(*floor,w,c,false);
    Compare(*floor,w,c,true);
    return 0;
}
