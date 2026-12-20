#include "Verdant/Terra/ProvinceUpper.h"
#include "Verdant/Terra/ProvinceSections.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <limits>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace P=Terra::Province;
namespace U=P::Upper;
using T=P::Triangle;

static void Fixtures(const P::Ground& g,U::Key key)
{
    const auto current=[key](U::Key k){return k==key;};
    const auto tilted=[](U::Key k,T t){
        // At .25, .25 the centre is 20 mm dry, the east tangent is
        // submerged by 5 mm. All faces agree on a linear gap.
        const double a=.02-.10*(t.X-.25);
        return U::Envelope{k,t,{t.A-a,t.B-a+.10*t.Step,t.C-a}};};
    const auto depth=U::Disc(g,key,.25,.25,.25,tilted,current);
    assert(depth && depth->Faces>=3 && !depth->Dry(key,0.) && std::abs(depth->GapM+.005)<1.e-10);
    const auto positive=U::Disc(g,key,.25,.25,.05,tilted,current);
    assert(positive && positive->Dry(key,.0149) && !positive->Dry(key,.0151));
    auto wrong=key;++wrong.Water;
    assert(!positive->Dry(wrong,0.));
    assert(!U::Disc(g,key,.25,.25,.25,[&](U::Key k,T t)->std::optional<U::Envelope>{
        if (t.X<0 || (t.X==0 && t.Step<0)) return {};
        return tilted(k,t);},current));
    for (int i=0;i<3;++i)
        assert(!U::Disc(g,key,.25,.25,.25,[&](U::Key k,T t){
            auto e=tilted(k,t);
            if (!i) ++e.Source.Water;
            if (i==1) e.Bed.A+=.001;
            if (i==2) e.HighM[2]=std::numeric_limits<double>::infinity();
            return e;},current));
    int n=0;
    assert(!U::Sweep(g,key,-1.,-1.,1.,1.,.44,tilted,[&](U::Key){return !n++;}));
    const auto isle=[](U::Key k,T t){
        const auto z=[](int x,int y){return !x && !y ? .05 : -.25;};
        return U::Envelope{k,t,{t.A+z(t.X,t.Y),t.B+z(t.X+t.Step,t.Y),t.C+z(t.X,t.Y+t.Step)}};};
    for (double x:{-2.,2.}) assert(U::Disc(g,key,x,0.,.24,isle,current)->Dry(key,.1));
    const auto under=U::Sweep(g,key,-2.,0.,2.,0.,.24,isle,current);
    assert(under && !under->Dry(key,0.) && std::abs(under->GapM+.05)<1.e-10);
}

// Compare two DESIGN levels only. There is no water signature here.
// Survey the two outer benches and the interchannel body independently.
static void Read(const P::Ground& g,U::Key k)
{
    const auto bar=*g.Bar();
    const auto side=g.Course(3),main=g.Course(0);
    const auto current=[k](U::Key a){return a==k;};
    int dry[3]{},high[3]{},supported[3]{};
    double length=0.,best=0.;
    for (int j=1;j+1<int(side.size());++j)
    {
        const auto a=main[bar.Split+j],b=side[j];
        const double dx=b.X-a.X,dy=b.Y-a.Y,w=std::hypot(dx,dy);
        if (w<10.) {length=0.;continue;}
        const auto level=[&](U::Key key,T t){
            return U::Envelope{key,t,{a.StageM,a.StageM,a.StageM}};};
        const auto aa=main[bar.Split+j-1],bb=side[j-1];
        const double past=std::hypot(aa.X-bb.X,aa.Y-bb.Y);
        for (int h=0;h<3;++h)
        {
            const double offset=h==0?-a.HalfWidthM-3.:h==1?w*.5:w+b.HalfWidthM+3.;
            const double x=a.X+offset*dx/w,y=a.Y+offset*dy/w;
            const auto contact=g.Footprint(x,y,1.30);
            const auto q=U::Disc(g,k,x,y,1.30,level,current);
            assert(q && contact && std::abs(q->MaxGrade-contact->MaxGrade)<1.e-10 &&
                std::abs(q->GapM-(contact->ElevationM-contact->DropM-a.StageM))<1.e-8);
            if (contact->MinBankM<=0. || contact->MinCoastM<=0. || !q->Dry(k,0.)) continue;
            ++dry[h];
            if (!q->Dry(k,.30)) continue;
            ++high[h];
            supported[h]+=q->MaxGrade<=.52 && contact->MinSoil>=.40 && contact->MaxBedrock<=.60;
        }
        if (past<10.) {length=0.;continue;}
        const double ax=.5*(aa.X+bb.X),ay=.5*(aa.Y+bb.Y),bx=.5*(a.X+b.X),by=.5*(a.Y+b.Y);
        const auto swept=U::Sweep(g,k,ax,ay,bx,by,.44,[&](U::Key key,T t){
            return U::Envelope{key,t,{aa.StageM,aa.StageM,aa.StageM}};},current);
        assert(swept);
        if (!swept->Dry(k,.08)) {length=0.;continue;}
        length+=std::hypot(bx-ax,by-ay);
        best=std::max(best,length);
    }
    std::printf("design 1.30m discs outer-main/bar/outer-side dry %d/%d/%d +30cm %d/%d/%d "
        "root screens %d/%d/%d longest swept bar at +8cm %.4fm\n",
        dry[0],dry[1],dry[2],high[0],high[1],high[2],supported[0],supported[1],supported[2],best);
    assert(dry[1]>0 && best>0.);
}

int main(int argc,char** argv)
{
    const unsigned seed=argc>1?unsigned(std::strtoul(argv[1],nullptr,10)):204u;
    const auto g=P::Ground::BuildBar(seed,Verdant::Province::Make(seed));
    assert(g.Valid() && g.Bar());
    const U::Key key{g.ChartSignature(),g.Digest(),2,3};
    std::printf("upper design %u %016llx\n",seed,static_cast<unsigned long long>(g.Digest()));
    Fixtures(g,key);
    Read(g,key);
}
