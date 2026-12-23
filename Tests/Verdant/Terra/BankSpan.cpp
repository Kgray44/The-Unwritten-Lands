// Core cbdc9541, WITH_EDITOR=0. Biosphere 12009798 fixture and the
// same portable includes as Benchland. No actors, placements or water edits.
#include "Verdant/Terra/BankSpan.h"
#include "Verdant/Biosphere/BeltMix.h"
#include "Verdant/Biosphere/BankRead.h"
#include "CragProof.h"
#include "../Biosphere/WoodlandFixture.h"
namespace SpanTest=Terra::Woodland::Banks;
namespace Fresh=W::FreshBank;

static void Analytic(const V::World& w)
{
    const SpanTest::Stamp key{w.Field.Seed,w.Producer,w.Digest,1,2};
    const SpanTest::Request q{0.,0.,1.,0.,4.5,.42,.40,1.,.80,.25,.04,.12,.10,.40};
    const auto good=[&](SpanTest::Stamp k,double,double,double)->std::optional<bool>{
        if (k!=key) return {};
        return true;
    };
    const auto flat=[&](SpanTest::Stamp k,int i,int j,int d)->std::optional<SpanTest::Triangle>{
        if (k!=key) return {};
        const auto node=[](int x,int) {
            const double z=4.6+.55*Coast::Ramp(.75,1.50,.25*std::abs(x));
            return SpanTest::Node{z,z,4.88-z,4.91-z};
        };
        return SpanTest::Triangle{node(i,j),node(i+d,j),node(i,j+d)};
    };
    const auto p=SpanTest::Measure(w,key,q,flat,good);
    assert(p && p->BodyOpen && p->Negative.Run==1. && p->Positive.Run==1.);
    assert(p->Negative.Begin==-2.25 && p->Negative.End==-1.85 && p->Positive.Begin==1.85);
    assert(p->Stations.front().MaxGap<=-.04+1.e-9 && p->Stations.back().MinGap>=-.12-1.e-9);
    int wet=0;
    for (const auto& bin:p->Stations)
        if (bin.WaterGap) {assert(*bin.WaterGap>=.10-1.e-9);++wet;}
    assert(wet>8);
    auto bad=q;
    bad.Clearance=.26;
    assert(!SpanTest::Measure(w,key,bad,flat,good));
    bad=q;bad.DX=.9;
    assert(!SpanTest::Measure(w,key,bad,flat,good));
    bad=q;bad.Pad=1.45;
    assert(!SpanTest::Measure(w,key,bad,flat,good));
    bad=q;bad.Length=2.25;
    assert(!SpanTest::Measure(w,key,bad,flat,good));
    auto stamp=key;
    ++stamp.BedToken;
    assert(!SpanTest::Measure(w,stamp,q,flat,good));
    stamp=key;
    ++stamp.MaskToken;
    assert(!SpanTest::Measure(w,stamp,q,flat,good));
    stamp=key;
    ++stamp.Digest;
    assert(!SpanTest::Measure(w,stamp,q,flat,good));
    for (int fault=0;fault<4;++fault)
    {
        const auto damaged=[&](SpanTest::Stamp k,int i,int j,int d)->std::optional<SpanTest::Triangle>{
            auto t=flat(k,i,j,d);
            if (i==8 && j==0)
            {
                if (!fault) return {};
                if (fault==1) (*t)[0].MeshZ+=.001;
                if (fault==2) (*t)[0].Upper=.001;
                if (fault==3) (*t)[0].Lower=1.;
            }
            return t;
        };
        assert(!SpanTest::Measure(w,key,q,damaged,good));
    }
    const auto blocked=[](SpanTest::Stamp,double x,double,double)->std::optional<bool>{
        return x<2.61 && std::abs(x)>.25;
    };
    const auto cut=SpanTest::Measure(w,key,q,flat,blocked);
    assert(cut && !cut->BodyOpen && cut->Negative.Run==1. && cut->Positive.Run==.25);
    const auto missing=[](SpanTest::Stamp,double x,double,double)->std::optional<bool>{
        if (x< -3.) return {};
        return true;
    };
    assert(!SpanTest::Measure(w,key,q,flat,missing));

    // Neither triangle endpoints alone nor the midpoint finds the
    // minimum freeboard. Stage rises from 4.90 at x=0 to 5.05 at the
    // zero-depth edge x=.15. The .5 mm conservative boundary is at .1505.
    auto edge=[](SpanTest::Stamp,int i,int j,int d)->std::optional<SpanTest::Triangle>{
        const auto node=[](int u,int) {
            const double z=4.75+.5*u,depth=.15-.25*u;
            return SpanTest::Node{z,z,depth,depth};
        };
        return SpanTest::Triangle{node(i,j),node(i+d,j),node(i,j+d)};
    };
    double high=0.,grade=0.;
    assert(SpanTest::Detail::Band(key,q,0.,.25,.2,edge,[&](double,double z,bool water){
        if (water) high=std::max(high,z);
        return true;
    },grade));
    assert(std::abs(high-5.0505)<1.e-9 && grade==2.);
}

static void CheckSamples(const SpanTest::Profile& p,const SpanTest::Request& r,const auto& read)
{
    std::optional<double> previous;
    for (const auto& b:p.Stations)
    {
        assert(b.End>b.Begin && b.End-b.Begin<=.25+1.e-9);
        if (previous) assert(std::abs(b.Begin-*previous)<1.e-9);
        previous=b.End;
        for (int i=0;i<=8;++i)
        for (int j=-8;j<=8;++j)
        {
            const double t=b.Begin+(b.End-b.Begin)*i/8.,side=r.Width*j/16.;
            const double x=r.X+t*r.DX-side*r.DY,y=r.Y+t*r.DY+side*r.DX;
            const auto f=Coast::RillFace(4.*x,4.*y);
            const auto tri=read(p.Input,f.X,f.Y,f.Step);
            assert(tri);
            const auto& [a,c,d]=*tri;
            const double gap=p.Z+p.Grade*t-f.At(a.Z,c.Z,d.Z);
            const double physical=p.Z+p.Grade*t-f.At(a.MeshZ,c.MeshZ,d.MeshZ);
            assert(physical>=b.MinGap-1.e-8 && physical<=b.MaxGap+1.e-8);
            const double upper=f.At(a.Upper,c.Upper,d.Upper);
            assert(gap>=b.MinGap-1.e-8 && gap<=b.MaxGap+1.e-8);
            if (upper>-.0005)
            {
                assert(b.WaterGap && gap-upper>=*b.WaterGap-1.e-8);
                assert(*b.WaterGap>=r.Clearance-1.e-8);
            }
            if (t<=p.Negative.End || t>=p.Positive.Begin)
                assert(gap<=-r.MinEmbed+1.e-8 && upper<-.0005);
        }
    }
}

static void SurveySpans(const V::World& w,std::uint64_t expected)
{
    const auto old=w.Nodes;
    const WoodlandFixture stock(w);
    TerrainCheck::River fit(w);
    fit.Stock(w);
    const auto raw=fit.Nodes;
    W::BeltMix mixed;
    assert(mixed.Build(w,.64f,[&](double x,double y,double r){return stock.Clear(x,y,r);},true));
    std::uint64_t hash=14695981039346656037ull;
    using Disc=std::array<double,3>;
    std::map<std::pair<int,int>,std::vector<Disc>> masks;
    const auto keep=[&](double x,double y,double r){
        assert(r<6.);
        masks[{int(std::floor(x/8.)),int(std::floor(y/8.))}].push_back({x,y,r});
    };
    for (const auto& row:mixed.Rows())
    {
        const auto& a=row.Tree;
        const auto* c=Art::CrownFor(a.Form,a.Id);
        hash=((hash^a.Id)*1099511628211ull^(a.Form*4+(c?c->Slot:0u)))*1099511628211ull;
        keep(a.X,a.Y,a.Scale*Art::Find(a.Form)->RootM);
    }
    assert(hash==expected);
    for (const auto& rock:stock.Stones) keep(rock.X,rock.Y,rock.R);
    const SpanTest::Stamp key{w.Field.Seed,w.Producer,w.Digest,121,hash};
    const auto clear=[&](SpanTest::Stamp k,double x,double y,double r)->std::optional<bool>{
        if (k!=key) return {};
        const int u=int(std::floor(x/8.)),v=int(std::floor(y/8.));
        for (int j=v-1;j<=v+1;++j)
        for (int i=u-1;i<=u+1;++i)
            if (auto bin=masks.find({i,j});bin!=masks.end())
                for (const auto& [a,b,radius]:bin->second)
                    if (std::hypot(a-x,b-y)<=r+radius) return false;
        return true;
    };
    // The interior microvertex at the centre exists only in a complete
    // regular patch. A real caller must check the actual face ownership.
    const auto read=[&](SpanTest::Stamp k,int x,int y,int d)->std::optional<SpanTest::Triangle>{
        const int i=int(std::floor((x-(d<0))/16.)),j=int(std::floor((y-(d<0))/16.));
        if (key!=k || !fit.Nodes.contains({16*i+8,16*j+8})) return {};
        SpanTest::Triangle result{};
        for (int n=0;n<3;++n)
        {
            const int u=x+d*(n==1),v=y+d*(n==2);
            const auto iter=fit.Nodes.find({u,v});
            if (iter==fit.Nodes.end()) return {};
            const auto& a=iter->second;
            const auto p=Fresh::Packed(float((a.Bed+a.Depth)*100.),float(a.Depth*100.),a.Gravel,a.Wet,
                stock.Base(.25*u,.25*v)<.69);
            if (!p || !p->Valid()) return {};
            result[n]={a.Bed,p->Z,p->Lower,p->Upper};
        }
        return result;
    };
    int stations=0,measured=0,unblocked=0,both=0,verified=0,high=0,longer=0;
    std::uint64_t poses=14695981039346656037ull;
    const auto record=[&](int i,const SpanTest::Profile& a){
        for (int v:{i,int(std::round(1.e5*a.Z)),int(std::round(1.e5*a.Grade)),int(a.FullRun())})
            poses=(poses^unsigned(v))*1099511628211ull;
    };
    double elapsed=0.,peak=0.;
    const auto& course=fit.Course;
    for (int i=4;i<fit.Mouth-4;++i)
    {
        const auto& a=course.Path[i-1];
        const auto& b=course.Path[i+1];
        const auto& p=course.Path[i];
        if (p.Z<1.65) continue;
        const double norm=std::hypot(b.X-a.X,b.Y-a.Y);
        const double dx=(a.Y-b.Y)/norm,dy=(b.X-a.X)/norm;
        // One trial per original interior station. Illustration of input
        // dimensions, not an art envelope, gameplay rule or placement.
        SpanTest::Request request{p.X,p.Y,dx,dy,2.*course.Width[i]+1.70,.32,.30,1.,.64,.65,.008,.18,.06,.55};
        if (request.Length>10.) continue;
        const auto start=Clock::now();
        auto result=SpanTest::Measure(w,key,request,read,clear);
        const double took=Elapsed(start);
        elapsed+=took; peak=std::max(peak,took);
        ++stations;
        auto raised=request;
        raised.Clearance=.30;
        const auto tall=SpanTest::Measure(w,key,raised,read,clear);
        if (tall && tall->FullRun())
        {
            ++high;
            assert(result && result->FullRun());
            CheckSamples(*tall,raised,read);
        }
        if (raised.Length<=8.)
        {
            raised.Length+=2.;
            const auto wide=SpanTest::Measure(w,key,raised,read,clear);
            if (wide && wide->FullRun())
            {
                ++longer;
                CheckSamples(*wide,raised,read);
                record(-i,*wide);
                if (longer==1)
                {
                    double minimum=100.;
                    for (const auto& s:wide->Stations) minimum=std::min(minimum,s.WaterGap.value_or(100.));
                    std::printf("longer i=%d (%.5f %.5f) span=%.5f axis=%.6f %.6f z=%.5f slope=%.5f air=%.5f\n",
                        i,p.X,p.Y,raised.Length,dx,dy,wide->Z,wide->Grade,minimum);
                }
            }
        }
        if (!result) continue;
        ++measured;
        const auto& q=*result;
        record(i,q);
        unblocked+=q.BodyOpen;
        const bool full=q.BodyOpen && q.Negative.Run>=request.Run && q.Positive.Run>=request.Run;
        assert(q.FullRun()==full && q.Axis==request);
        if (full) ++both;
        if ((full && both==1) || measured==1)
        {
            double air=100.,gap=-100.;
            for (const auto& s:q.Stations)
            {
                if (s.WaterGap) air=std::min(air,*s.WaterGap);
                gap=std::max(gap,s.MaxGap);
            }
            std::printf("i=%d (%.3f %.3f) length=%.3f air=%.4f gap=%.4f runs %.2f / %.2f open=%d\n",
                i,p.X,p.Y,request.Length,air,gap,q.Negative.Run,q.Positive.Run,int(q.BodyOpen));
        }
        assert(result==SpanTest::Measure(w,key,request,read,clear));
        CheckSamples(q,request,read);
        ++verified;
    }
    assert(old==w.Nodes && raw.size()==fit.Nodes.size());
    for (const auto& [idx,node]:raw) assert(Unwritten::Reach::Same(node,fit.Nodes.at(idx)));
    std::printf("%08x mixed=%zu tried=%d seated=%d unblocked=%d both=%d verified=%d total=%.3f peak=%.3f ms\n",
        w.Digest,mixed.Rows().size(),stations,measured,unblocked,both,verified,elapsed,peak);
    std::printf("30cm body clear both runs original=%d longer=%d\n",high,longer);
    std::printf("pose receipt %016llx\n",static_cast<unsigned long long>(poses));
    assert(!high && longer==(w.Field.Seed==204 ? 27 : 11));
    assert(stations>80 && verified==measured && measured>0 && both>0);
    if (w.Field.Seed==204) assert(stations==125 && measured==56 && both==35);
    else assert(stations==134 && measured==44 && both==31);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    const auto w=V::Drumlins::Generate(f);
    Analytic(w);
    SurveySpans(w,0x2f28620e5b94821dull);
    SurveySpans(V::Aretes::Generate(f),0x0e1d287073a85e52ull);
    SurveySpans(V::Corries::Generate({232,512.,84.}),0xbd81ec3a3c469280ull);
}
