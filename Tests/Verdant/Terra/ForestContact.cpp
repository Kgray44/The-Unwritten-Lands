// cbdc9541 ForestVersion 2. Test-only 12009798 Biosphere fixtures,
// WalkReplay.py --passage and WildwoodReplay.py Young, WITH_EDITOR=0.
#include "Verdant/Terra/Windfall.h"
#include "Verdant/Biosphere/BeltMix.h"
#include "Verdant/Arbor/Bankwood.h"
#include "../Biosphere/WoodlandFixture.h"
#if defined(TERRA_WARREN454)
#include "WildWarren.h"
#endif
#include <fstream>
#include <sstream>

namespace T=Terra::Woodland;
namespace Hill=Verdant::Arbor::Hillside;

static void Discs(const V::World& w,double x,double y,double radius)
{
    const auto p=T::Footprint(w,x,y,radius);
    if (!p) return;
    // Independent ring samples must always lie inside the analytic bound.
    for (int j=1;j<=4;++j)
    for (int i=0;i<64;++i)
    {
        const double a=i*std::numbers::pi/32.;
        const auto s=w.At(x+radius*.25*j*std::cos(a),y+radius*.25*j*std::sin(a));
        assert(s && s->ElevationM-p->Z<=p->Above+1.e-9 &&
            p->Z-s->ElevationM<=p->Below+1.e-9 && std::tan(s->SlopeRad)<=p->Grade+1.e-9);
    }
}

static void Controls(V::World w)
{
    const auto prior=w.Digest;
    w.Digest^=1;
    assert(!T::At(w,0.,0.) && !T::Footprint(w,0.,0.,.12));
    w.Digest=prior;
    const auto producer=w.Producer;
    w.Producer=V::Revision;
    assert(!T::Supported(w));
    w.Producer=producer;
    assert(!T::At(w,NAN,0.) && !T::At(w,0.,500.) && !T::Footprint(w,0.,0.,-1.));
    // Manufactured plane in a copy to isolate analytic boundary cases.
    for (int j=-5;j<=5;++j)
    for (int i=-5;i<=5;++i)
    {
        auto& n=w.Nodes[V::Index(128+i,128+j)];
        n.Cm=2000+40*i-20*j;
        n.ChannelM=n.CoastM=100.;
    }
    for (double radius:{.12,.26,1.15,3.27})
    {
        const auto p=T::Footprint(w,-2.,2.,radius);
        const double h=radius*std::hypot(.10,.05);
        assert(p && std::abs(p->Above-h)<1.e-10 && std::abs(p->Below-h)<1.e-10);
    }
    for (double scale:{.90,1.,1.06})
    for (double angle:{-.7,0.,1.2,3.14})
    {
        const auto bed=T::Bed(w,0.,0.,20.,angle,.10,-.05,scale,true);
        assert(bed && bed->ResidualM<1.e-10 && std::abs(bed->MinBurialM-.03*scale)<1.e-10 &&
               std::abs(bed->MaxBurialM-.03*scale)<1.e-10);
    }
    assert(!T::Bed(w,0.,0.,20.,0.,.10,-.05,1.,false));
    assert(!T::Bed(w,0.,0.,20.,0.,.10,-.05,1.1,true));
    assert(!T::Bed(w,0.,0.,20.03,0.,.10,-.05,1.,true));
    assert(!T::Mouth(w,0.,0.,20.,1.,0.,false));
    assert(!T::Mouth(w,0.,0.,20.021,1.,0.,true));
    assert(!T::Mouth(w,0.,0.,20.,0.,.9,true));
    const auto pad=T::Mouth(w,0.,0.,20.,1.,0.,true);
    assert(pad && pad->ResidualM<1.e-9 && std::abs(pad->RetreatZ-19.948)<1.e-10);
    assert(!T::Fit205(w,0.,0.,.7,1.,20.,true));
    // Peak off the centreline between the 0.5 m keel stations.
    w.Nodes[V::Index(129,128)].Cm+=32;
    assert(!T::Bed(w,-.25,.022,19.9739,0.,.10,-.05,1.,true));
    // A closed disk tangent to the other triangle must see its steeper slope.
    w.Nodes[V::Index(129,128)].Cm-=32;
    w.Nodes[V::Index(129,129)].Cm+=200;
    const auto tangent=T::Footprint(w,1.,2.,std::sqrt(.5));
    const auto clear=T::Footprint(w,1.,2.,std::sqrt(.5)-1.e-5);
    assert(tangent && clear && tangent->Grade>.6 && clear->Grade<.12);
    for (auto& node:w.Nodes) node.Cm=2000;
    for (double scale:{.90,1.,1.06})
    {
        const auto seat=T::Fit205(w,0.,0.,0.,scale,20.,true);
        const auto rotated=T::Fit205(w,1.,-.1,.77,scale,20.,true);
        assert(seat && rotated);
        for (int k=0;k<4;++k)
        {
            const auto& a=seat->LOD[k];
            const auto& b=rotated->LOD[k];
            assert(a.Count && std::abs(a.ContactM-b.ContactM)<1.e-7 &&
                std::abs(a.MaxBurialM-b.MaxBurialM)<1.e-7 && a.MaxBurialM>.09*scale);
            // Independent authoring-space extrema of Maple.model('Windfall').
            constexpr double peaks[]={.1723983765,.1723983765,.1554903073,.1022843206};
            constexpr double centre[]={-.0279784109,-.0276240193,-.0140966531,-.0256223935};
            assert(std::abs(a.MaxBurialM/scale-peaks[k])<2.e-6 &&
                   std::abs(a.GapM[7]/scale-centre[k])<2.e-6);
            if (scale==1.) std::printf("Flat LOD%d intervals=%u max=%.7f buried=%.6f free=%.6f gap=%.7f\n",
                k,a.Count,a.MaxBurialM,a.ContactM,a.LongestFreeM,*std::max_element(a.GapM.begin(),a.GapM.end()));
        }
    }
    assert(!T::Fit205(w,0.,0.,0.,.88,20.,true) && !T::Fit205(w,0.,0.,0.,1.,20.01,true) &&
           !T::Fit205(w,0.,0.,0.,1.,20.,false));
    w.Nodes[V::Index(128,128)].CoastM=0.f;
    assert(!T::Bed(w,0.,0.,20.,0.,0.,0.,1.,true));
}

static unsigned Refuges(const V::World& w,const W::BeltMix& stand,const char* path,const std::string& name)
{
    std::ifstream file(path);
    std::string line;
    assert(std::getline(file,line));
    unsigned checked=0,accepted=0;
    while (std::getline(file,line))
    {
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream row(line);
        std::string label;
        std::uint64_t id,parent;
        unsigned key;
        double x,y,z,dx,dy;
        assert(row>>label>>id>>parent>>key>>x>>y>>z>>dx>>dy);
        if (label!=name) continue;
        ++checked;
        const auto rows=stand.Rows();
        const auto owner=std::find_if(rows.begin(),rows.end(),[&](const auto& p){return p.Tree.Id==parent;});
        assert(id && key && owner!=rows.end());
        const auto& p=owner->Tree;
#if defined(TERRA_WARREN454)
        // Wilds still owns the original full feeding lane. Validate the
        // relocated mouth, including its new identity, then recover the
        // original refuge reference solely for the parent range check.
        const auto offer=Wilds::Warren::Offer(2,w.Digest,parent,key,x,y,z,dx,dy);
        assert(offer.Id==id && !Wilds::Warren::Offer(1,w.Digest,parent,key,x,y,z,dx,dy).Id);
        assert(Wilds::Warren::Offer(2,w.Digest,parent,key,x-1.40*dx,y-1.40*dy,z,dx,dy).Id!=id);
        const double gap=std::hypot(x-1.40*dx-p.X,y-1.40*dy-p.Y);
#else
        const double gap=std::hypot(x-p.X,y-p.Y);
#endif
        assert(gap>=1.1 && gap<=1.85);
        const auto r=T::Mouth(w,x,y,z,dx,dy,true);
        if (!r) continue;
        assert(r==T::Mouth(w,x,y,z,dx,dy,true));
        ++accepted;
        std::printf("Mouth %s %u residual=%.5f grade=%.3f/%.3f cover=%.3f pocket=%.3f\n",
            name.c_str(),key,r->ResidualM,r->Along,r->Across,r->SoilDepthM,r->Pocket);
    }
    std::printf("%s terrain pads %u/%u\n",name.c_str(),accepted,checked);
    assert(checked && accepted);
    return checked;
}

static unsigned Check(const V::World& w,const char* name,std::uint64_t expected,const char* path)
{
    assert(T::Supported(w));
    const auto before=w.Nodes;
    const WoodlandFixture stock(w);
    W::BeltMix stand;
    assert(stand.Build(w,.64f,[&](double x,double y,double r){return stock.Clear(x,y,r);},true));
    std::uint64_t id=14695981039346656037ull;
    unsigned supported=0,bench=0,pocket=0,wet=0;
    const auto start=Clock::now();
    for (const auto& row:stand.Rows())
    {
        const auto& p=row.Tree;
        const auto* c=Art::CrownFor(p.Form,p.Id);
        id=((id^p.Id)*1099511628211ull^(p.Form*4+(c?c->Slot:0u)))*1099511628211ull;
        const auto s=T::At(w,p.X,p.Y);
        assert(s && s->SoilDepthM>=0. && s->SoilDepthM<=1.38);
        for (double q:{s->Bench,s->Pocket,s->WetHollow,s->ExposedRoot,s->Shelter})
            assert(q>=0. && q<=1.);
        bench+=s->Bench>=.35;
        pocket+=s->Pocket>=.35;
        wet+=s->WetHollow>=.30;
        const auto f=row.Slope ? Hill::BankProfile(p.Form) : *Art::Find(p.Form);
        if (const auto patch=T::Footprint(w,p.X,p.Y,p.Scale*f.RootM))
        {
            assert(std::abs(patch->Z-p.Z)<1.e-8 && patch->Grade<=f.ReliefM/f.RootM+1.e-9 &&
                std::max(patch->Above,patch->Below)<=p.Scale*f.ReliefM+1.e-9);
            ++supported;
        }
    }
    std::printf("%s %08x count=%zu bodies=%u id=%llx dry=%u bench=%u pocket=%u wet=%u %.3f ms\n",
        name,w.Digest,stand.Rows().size(),stand.Stats().Physical,static_cast<unsigned long long>(id),
        supported,bench,pocket,wet,Milliseconds(start));
    assert(id==expected && supported && bench && pocket && wet);
    for (unsigned i=0;i<stand.Rows().size();i+=97)
    {
        const auto& p=stand.Rows()[i].Tree;
        Discs(w,p.X,p.Y,.26);
        Discs(w,p.X,p.Y,1.15);
        Discs(w,p.X,p.Y,3.27);
        assert(T::At(w,p.X,p.Y)==T::At(w,p.X,p.Y));
    }
    unsigned small[2]{},ribs[2]{},beds=0,logs=0;
    double maxBurial=0.,longest=0.;
    for (int j=-114;j<=114;++j)
    for (int i=-114;i<=114;++i)
    {
        const double x=4.*i+1.5,y=4.*j+2.5;
        const auto s=T::At(w,x,y);
        if (!s) continue;
        const auto other=T::At(w,x+1.e-8,y);
        if (other)
        {
            assert(std::abs(s->Bench-other->Bench)<1.e-6 && std::abs(s->Pocket-other->Pocket)<1.e-6);
        }
        for (int k:{0,1})
        {
            const auto& form=*Art::Find(k==0 ? 201 : 301);
            const auto p=T::Footprint(w,x,y,form.RootM);
            if (p && p->Grade<=form.ReliefM/form.RootM && std::max(p->Above,p->Below)<=form.ReliefM)
            {
                ++small[k];
                ribs[k]+=std::max(s->Bench,s->Pocket)>=.35;
            }
        }
        const auto a=w.At(x,y);
        if (a->NormalZ>.996 && logs<80)
        {
            const auto seat=T::Fit205(w,x,y,.67,1.,a->ElevationM,true);
            if (seat)
            {
                for (const auto& l:seat->LOD)
                {
                    maxBurial=std::max(maxBurial,l.MaxBurialM);
                    longest=std::max(longest,l.LongestFreeM);
                }
                ++logs;
            }
        }
        if (a->NormalZ>.975 && T::Bed(w,x,y,a->ElevationM,.67,-a->NormalX/a->NormalZ,
            -a->NormalY/a->NormalZ,1.,true)) ++beds;
    }
    std::printf("%s terrain only 201=%u/%u 301=%u/%u beds=%u\n",name,ribs[0],small[0],ribs[1],small[1],beds);
    std::printf("%s 205 seats capped at 80 count=%u burial=%.6f unsupported=%.6f\n",name,logs,maxBurial,longest);
    assert(ribs[0] && ribs[1] && beds && w.Nodes==before);
    return path ? Refuges(w,stand,path,name) : 0;
}

int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    assert(argc==1 || argc==2);
    const Coast::Field f{204,512.,84.};
    const auto w=V::Drumlins::Generate(f);
    Controls(w);
    unsigned n=Check(w,"Wildwood",0x2f28620e5b94821dull,argv[1]);
    n+=Check(V::Aretes::Generate(f),"Ridge",0x0e1d287073a85e52ull,argv[1]);
    n+=Check(V::Corries::Generate({232,512.,84.}),"Corrie",0xbd81ec3a3c469280ull,argv[1]);
    if (argc==2)
    {
#if defined(TERRA_WARREN454)
        assert(n==48 || n==53);
#else
        assert(n==48);
#endif
    }
}
