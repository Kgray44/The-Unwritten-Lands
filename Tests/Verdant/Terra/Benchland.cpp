#include "Verdant/Terra/Benchland.h"
#include "CragProof.h"
#include "Verdant/Terra/Woodland.h"
#include "../Biosphere/WoodlandFixture.h"

namespace BL=V::Benchland;
struct Habitat
{
    int Fit,Soft,Near,Far;
};
static Habitat Faces(const V::World& w)
{
    int fit=0,flank=0,steep=0,far=0,soft=0;
    for (int j=-114;j<=114;++j)
    for (int i=-114;i<=114;++i)
    for (double q:{1./3.,2./3.})
    {
        const double x=4.*(i+q),y=4.*(j+q);
        const auto p=*w.At(x,y);
        if (p.ElevationM<=6.5 || p.ElevationM>=75. || p.ChannelM<26. || p.CoastM<12.) continue;
        if (std::tan(p.SlopeRad)>.52) {++steep; continue;}
        if (p.Soil<.4 || p.Bedrock>.6) continue;
        ++fit;
        soft+=p.Soil>=.62 && p.Moisture>=.29;
        if (x>=48. && x<=104. && y>=8. && y<=44.) ++flank;
        if (std::hypot(x,y)>=128.) ++far;
    }
    std::printf("fit=%d soft=%d steep=%d near=%d far=%d\n",fit,soft,steep,flank,far);
    return {fit,soft,flank,far};
}

// Physical opportunity only. Use the existing seed lattice and original
// maximum Spire scale, without admitting the new producer to a population.
// Check a closed disc on every triangle. On the hypotenuse the closest
// point is the orthogonal projection clamped to the edge's two ends.
struct Roots {int Fit=0,Near=0,Far=0;};
static Roots Spruce(const V::World& w,const auto& clear)
{
    namespace F=Verdant::Wildwood;
    namespace S=Terra::Woodland::Support;
    const auto& fir=*Art::Find(101);
    const double r=fir.MaxScale*fir.RootM;
    Roots result;
    for (int j=-F::Limit;j<F::Limit;++j)
    for (int i=-F::Limit;i<F::Limit;++i)
    {
        const auto p=F::Scatter(w.Field.Seed,i,j);
        const double x=p.X,y=p.Y;
        const auto g=*w.At(x,y);
        if (g.ElevationM<=6.5 || g.ElevationM>=75. || g.ChannelM<26. || g.CoastM<12. ||
            g.Soil<.4 || g.Bedrock>.6 || g.Moisture>=.94 || g.NormalZ<.887 ||
            std::hypot(x,y)<6.71+r || (x> -r && x<68.+r && std::abs(y)<3.55+r) ||
            (x>43.-r && x<61.+r && y> -r && y<7.+r)) continue;
        if (!S::Faces(w,x-r,y-r,x+r,y+r,[&](const S::Face& f)
        {
            if (std::hypot(f.East,f.North)<=.52) return true;
            const double a=f.Sign*(x-f.X),b=f.Sign*(y-f.Y);
            double u=std::max(0.,a),v=std::max(0.,b);
            if (u+v>4.) {u=std::clamp(2.+.5*(a-b),0.,4.);v=4.-u;}
            return std::hypot(a-u,b-v)>r+1.e-10;
        }) || !clear(x,y,r)) continue;
        ++result.Fit;
        result.Near+=x>=48. && x<=104. && y>=8. && y<=44.;
        result.Far+=std::hypot(x,y)>=128.;
    }
    std::printf("root disc r=%.3f fit=%d near=%d far=%d\n",r,result.Fit,result.Near,result.Far);
    return result;
}

// Control-only 12009798 Biosphere fixtures. Rebuild the signed
// post-carve stone and channel masks before calling unmodified Grow.
// No admission to the versioned Belt or BeltMix controls.
static void Stand(const V::World& old,const V::World& w)
{
    namespace F=Verdant::Wildwood;
    const PassageStand stock(PassageStand::WaterOnly{},w,[](const auto& world,const auto& r,const auto& q){
        return BL::Inspect(world.Field,8,world,r,q).has_value();
    });
    const WoodlandFixture original(old);
    assert(original.Identity==0x6911f098e9386a2bull && original.Parents.size()==1608);
    unsigned stems=0,bodies=0,local=0;
    std::uint64_t id=14695981039346656037ull;
    const auto clear=[&](double x,double y,double r)
    {
        for (const auto& a:stock.Course)
            if (std::hypot(x-.01*a.X,y-.01*a.Y)<13.+r) return false;
        for (const auto& a:stock.Stones)
            if (std::hypot(x-a.X,y-a.Y)<a.R+r) return false;
        return true;
    };
    for (int j=-F::Limit;j<F::Limit;++j)
    for (int i=-F::Limit;i<F::Limit;++i)
    {
        const auto p=F::Grow(w,i,j,.64f,clear);
        if (!p) continue;
        const auto* c=Art::CrownFor(p->Form,p->Id);
        id=((id^p->Id)*1099511628211ull^(p->Form*4+(c?c->Slot:0u)))*1099511628211ull;
        ++stems;
        local+=p->X>=48. && p->X<=104. && p->Y>=8. && p->Y<=44.;
        bodies+=Art::Find(p->Form)->Intent==Art::Collision::ExistingProxy;
    }
    std::printf("boulders=%d shingle=%zu Grow=%u bodies=%u near=%u id=%llx\n",stock.Boulders,
        stock.Stones.size()-stock.Boulders,stems,bodies,local,static_cast<unsigned long long>(id));
    const auto a=Spruce(old,[&](double x,double y,double r){return original.Clear(x,y,r);});
    const auto b=Spruce(w,clear);
    assert(b.Fit>a.Fit && b.Near>a.Near && b.Far>a.Far);
    assert(stock.Boulders==1939 && stock.Stones.size()==2895 &&
        stems==1575 && bodies==1504 && id==0xc79bc149f1d1f30dull);
}

struct Eye {double X,Y,Z,Pitch;};
struct Hit {double X,Y,Depth;};
// Logged 0080b3d3 and 22c8600d RIDGE_EYE, yaw 0, horizontal FOV 90. Advance to
// the next +X, +Y or diagonal edge. Only the positive X,Y quadrant
// at the lower dry tread is tested. All distances in island metres.
static Hit First(const V::World& w,const Eye& e,double px,double py)
{
    const double pitch=e.Pitch*std::numbers::pi/180.;
    const double t=(360.-py)/640.;
    const double dx=std::cos(pitch)-t*std::sin(pitch);
    const double dy=(px-640.)/640.,dz=std::sin(pitch)+t*std::cos(pitch);
    double d=0.,h=e.Z-w.At(e.X,e.Y)->ElevationM;
    while (d<120.)
    {
        const auto edge=[&](double start,double rate){
            return (4.*(1.+std::floor(.25*(start+rate*(d+1.e-7))))-start)/rate;};
        const double b=std::min({edge(e.X,dx),edge(e.Y,dy),edge(e.X+e.Y,dx+dy)});
        const auto g=w.At(e.X+b*dx,e.Y+b*dy);
        assert(g && g->ChannelM>20. && h>0. && b>d);
        const double gap=e.Z+b*dz-g->ElevationM;
        if (gap<=0.)
        {
            const double l=d+(b-d)*h/(h-gap);
            return {e.X+l*dx,e.Y+l*dy,l};
        }
        d=b;h=gap;
    }
    return {};
}

static void Slope(const V::World& base,const V::World& fresh,Eye e)
{
    unsigned visible=0,changed=0,shelf=0,was=0;
    double shift=0.;
    for (int y=203;y<351;y+=4)
    for (int x=820;x<1170;x+=4)
    {
        const auto a=First(base,e,x+.5,y+.5);
        const auto b=First(fresh,e,x+.5,y+.5);
        if (!a.Depth || !b.Depth) continue;
        const auto suitable=[](const auto& w,Hit h)
        {
            const auto p=*w.At(h.X,h.Y);
            return std::tan(p.SlopeRad)<=.52 && p.Soil>=.40 && p.Bedrock<=.60;
        };
        ++visible;
        const double move=std::abs(a.Depth-b.Depth);
        changed+=move>.5;
        shift+=move;
        was+=suitable(base,a);
        shelf+=suitable(fresh,b);
    }
    std::printf("eye=%.2f hits=%u moved=%u mean=%.3f shelf=%u -> %u\n",
        e.X,visible,changed,shift/std::max(1u,visible),was,shelf);
    assert(visible>3200 && changed>700 && shelf>was+100);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    const auto before=Clock::now();
    const auto old=V::Drumlins::Generate(f);
    std::printf("Drumlins %08x %.3fms\n",old.Digest,Elapsed(before));
    assert(old.Digest==0x845b1ddbu);
    BL::Ledger sum;
    const auto start=Clock::now();
    const auto w=BL::Generate(f,&sum);
    std::printf("Benchland %08x %.3fms scars=%d lost=%d stone=%d fines=%d export=%d\n",
        w.Digest,Elapsed(start),sum.Scars,sum.CutCm,sum.TalusCm,sum.FinesCm,sum.ExportCm);
    if (!w.Valid()) return 2;
    const auto t=Clock::now();
    const auto repeat=BL::Generate(f);
    std::printf("replay %.3fms\n",Elapsed(t));
    assert(w.Nodes==repeat.Nodes && w.Digest==repeat.Digest && w.Producer==repeat.Producer);
    const auto a0=Faces(old),a1=Faces(w);
    assert(a1.Far>a0.Far && a1.Near>a0.Near && a1.Fit>a0.Fit && a1.Soft>a0.Soft);
    assert(sum.CutCm==sum.FinesCm+sum.TalusCm+sum.ExportCm);
    constexpr Eye eyes[]={{35.7300,.0003,10.2728,.163},{39.4950,.0173,9.6410,-.420},{43.2575,.0190,9.4311,-.083}};
    for (const auto& eye:eyes) Slope(old,w,eye);
    int cut=0,deep=0,basin=0,maxCut=0,worse=0,oldLoose=0,loose=0,net=0,limit=0;
    BL::RF::Land mask(V::Count);
    BL::RF::Reserve(old,mask);
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=old.Nodes[k];
        const auto& b=w.Nodes[k];
        net+=a.Cm-b.Cm;
        assert(b.SedimentM>=b.TalusM && b.TalusM>=0.f && a.CoastM==b.CoastM && a.ChannelM==b.ChannelM);
        assert(std::abs(.01*(b.Cm-a.Cm)-(b.SedimentM-a.SedimentM-b.ScourM+a.ScourM))<.00001);
        if (mask[k].Locked) assert(a.Cm==b.Cm);
        if (mask[k].Basin) {assert(a==b);++basin;}
        if (a.Cm<=0) continue;
        assert(b.Receiver>=0 && w.HeightCm(b.Receiver)<b.Cm);
        cut+=a.Cm>b.Cm;
        deep+=a.Cm-b.Cm>100;
        limit+=a.Cm-b.Cm==610;
        maxCut=std::max(maxCut,a.Cm-b.Cm);
        assert(a.Cm>b.Cm || b.Cm-a.Cm<=48);
        const bool unstable=a.TalusM>0.f && !V::Till::Drift::Supported(old,mask,k,0);
        oldLoose+=unstable;
        if (b.TalusM>0.f && !V::Till::Drift::Supported(w,mask,k,0))
        {
            ++loose;
            worse+=!unstable || b.TalusM>a.TalusM;
        }
    }
    std::printf("cut=%d deep=%d basin=%d max=%d worse=%d\n",cut,deep,basin,maxCut,worse);
    std::printf("unsupported talus %d -> %d net cm=%d\n",oldLoose,loose,net);
    std::printf("at depth cap=%d\n",limit);
    assert(net==sum.ExportCm && sum.CutCm==586891 && sum.TalusCm==122846 &&
        sum.FinesCm==42198 && sum.ExportCm==421847);
    assert(!worse && deep>1000 && cut>deep && basin && maxCut<=610);
    TerrainCheck::River control(old),fit(w);
    const auto proof=BL::Inspect(f,8,w,fit.Course,fit.Budget);
    assert(proof && !BL::Inspect(f,8,old,fit.Course,fit.Budget));
    assert(!BL::Matches(f,7,w.Producer,w.Digest) && !BL::Generate({232,512.,84.}).Valid());
    BL::Ledger denied=sum;
    assert(!BL::Generate({204,512.,85.},&denied).Valid() && !denied.CutCm);
    assert(!BL::Matches(f,8,old.Producer,w.Digest) && !BL::Matches(f,8,w.Producer,old.Digest));
    auto stale=w;
    ++stale.Nodes[V::Index(143,135)].Cm;
    assert(!BL::Inspect(f,8,stale,fit.Course,fit.Budget));
    stale=w;
    stale.Course.Points[0].Index=V::Count;
    assert(!BL::Inspect(f,8,stale,fit.Course,fit.Budget));
    auto damage=fit.Budget;
    damage.Gains[121]*=.4;
    assert(!BL::Inspect(f,8,w,fit.Course,damage));
    damage.Supply.clear();
    assert(!BL::Inspect(f,8,w,fit.Course,damage));
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest);
    const auto walk=Approach(w,fit.Course,proof->Route,grid);
    std::printf("arrival %d forward=%.3f turn=%.3f resume=%.3f flux=%.9g\n",
        walk.Starts,walk.Forward,walk.Cross,walk.Resume,proof->MaxFluxErrorM3s);
    control.Stock(old);
    fit.Stock(w);
    TerrainCheck::CompareCreek(control,fit);
    assert(walk.Clear() && walk.Starts>=7 && proof->Route.MaxGrade<.22);
    for (const auto& s:fit.Sites) assert(Seated(w,fit.Course,s)>.015);
    Stand(old,w);
    Fields(w);
    Seams(w);
}
