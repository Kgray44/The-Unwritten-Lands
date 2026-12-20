// Geometry screen for opposing banks only. No grants or actor. Reuse the
// V13 section clipper and feasible-line polygon. Do not create a v8 world,
// replace signed water with a design level or return an admissible Seat.
#include "Verdant/Terra/ProvinceGround.h"
#include "Verdant/Terra/ProvinceSections.h"
#include "Verdant/Terra/Crossing.h"
#if defined(TERRA_BANK_BOUND)
#include "Tributary.h"
#endif
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <utility>

#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace B=Terra::Woodland::Banks;
namespace Body=B::Crossing;
namespace P=Terra::Province;
struct Observation
{
    double MinBed,MaxBed,Grade;
    bool Contact;
};
struct Window
{
    Observation Negative,Positive;
    double MinRise,MaxRise,Underside,Pitch,Shallow,Deep,Air;
};

// Test a fixed nine metre body over each interior station. Absolutely no
// use of a live water grant. The nominal design plane is a preliminary
// rejection threshold. Unknown water/rights still block every real seat.
static std::optional<Window> Opposite(const P::Ground& g,const P::Station& p,double dx,double dy,double extra)
{
    constexpr double half=4.5;
    // Work around the section origin, retaining signed quarter indices
    // and the exact 1 m diagonal even beyond the old 512 m half extent.
    const double east=std::floor(p.X),north=std::floor(p.Y);
    const auto axis=Body::Axis(p.X-east,p.Y-north,dx,dy,2.*half);
    const auto read=[&](B::Stamp,int i,int j,int d)->std::optional<B::Triangle>{
        B::Triangle t{};
        for (int k=0;k<3;++k)
        {
            const double x=east+.25*(i+d*(k==1)),y=north+.25*(j+d*(k==2));
            const auto f=g.Face(x,y);
            if (!f) return {};
            const double z=f->Height(x,y);
            // The provisional dry-pad test is against one design plane
            // only. Its estimate does not include tides, rain or backwater.
            t[k]={z,z,p.StageM-z,p.StageM+extra-z};
        }
        return t;
    };
    B::Detail::Lines lines(axis.MaxRise/axis.Length);
    Window w{};
    for (int sign:{-1,1})
    {
        auto& obs=sign<0?w.Negative:w.Positive;
        obs={1.e6,-1.e6,0.,false};
        const double end=sign*half,begin=sign*(half-axis.Pad);
        const double outside=sign*(half+axis.Run);
        const auto foot=[&](double s,double z,bool wet){
            if (wet) return false;
            obs.MinBed=std::min(obs.MinBed,z);
            obs.MaxBed=std::max(obs.MaxBed,z);
            return lines.Cut(s,z-axis.MaxEmbed,1.) && lines.Cut(s,z-axis.MinEmbed,-1.);
        };
        if (!B::Detail::Band({},axis,std::min(begin,end),std::max(begin,end),axis.Width,read,foot,obs.Grade) ||
            !B::Detail::Band({},axis,std::min(end,outside),std::max(end,outside),axis.Lane,read,
                [](double,double,bool wet){return !wet;},obs.Grade) || obs.Grade>axis.MaxApproachGrade) return {};
        obs.Contact=true;
    }
    // No intermediate ridge may pierce the proposed trunk beyond the
    // embed limit. Require space over the nominal design plane everywhere
    // it intersects this clipped corridor. High-stage approval is separate.
    const auto along=[&](double s,double z,bool wet){
        return lines.Cut(s,z+(wet?axis.Clearance:-axis.MaxEmbed),1.);};
    double unused=0.;
    if (!B::Detail::Band({},axis,-half+axis.Pad,half-axis.Pad,axis.Width,read,along,unused)) return {};
    w.MinRise=1.e6;w.MaxRise=-1.e6;
    for (int k=0;k<lines.Count;++k)
    {
        w.Underside+=lines.P[k].Z/lines.Count;
        w.Pitch+=lines.P[k].G/lines.Count;
        w.MinRise=std::min(w.MinRise,axis.Length*lines.P[k].G);
        w.MaxRise=std::max(w.MaxRise,axis.Length*lines.P[k].G);
    }
    // The convex average is only a witness. Reclip the actual bands and
    // recover both worst embed and worst underside clearance separately.
    w.Shallow=w.Air=1.e6;w.Deep=-1.e6;
    for (const auto& band:{std::pair{-half,-half+axis.Pad},std::pair{half-axis.Pad,half}})
    {
        const auto pad=[&](double s,double z,bool wet){
            const double embed=z-w.Underside-s*w.Pitch;
            w.Shallow=std::min(w.Shallow,embed);w.Deep=std::max(w.Deep,embed);
            return !wet;};
        if (!B::Detail::Band({},axis,band.first,band.second,axis.Width,read,pad,unused)) return {};
    }
    const auto air=[&](double s,double z,bool wet){
        const double gap=w.Underside+s*w.Pitch-z;
        if (wet) w.Air=std::min(w.Air,gap);
        return gap>=(wet?axis.Clearance:-axis.MaxEmbed)-1.e-8;};
    if (!B::Detail::Band({},axis,-half+axis.Pad,half-axis.Pad,axis.Width,read,air,unused) ||
        w.Shallow<axis.MinEmbed-1.e-8 || w.Deep>axis.MaxEmbed+1.e-8 ||
        w.Air>=1.e6 || std::abs(w.Pitch*axis.Length)>axis.MaxRise+1.e-8) return {};
    return w;
}

// Exclude the complete corridor from the closed 32 m waterfall zone,
// including other reaches that pass near the selected station. A nearest
// arm label or dry endpoints cannot rule out these intersections.
static bool Protected(const P::Ground& g,const P::Station& p)
{
    const auto near=[&](const P::Station& a,const P::Station& b,double clearance){
        const double dx=b.X-a.X,dy=b.Y-a.Y;
        const double n=dx*dx+dy*dy;
        const double t=n>0.?std::clamp(((p.X-a.X)*dx+(p.Y-a.Y)*dy)/n,0.,1.):0.;
        return std::hypot(p.X-a.X-t*dx,p.Y-a.Y-t*dy)<=clearance+6.;};
    const auto main=g.Course(0);
    for (int r=0;r<3;++r)
    {
        const auto arm=g.Course(r);
        if (!arm.empty() && near(arm[0],arm[0],18.)) return true;
        const auto drop=g.Drop(r);
        const auto head=g.Headwater(r);
        if (head) for (int i=0;i<head->Exit;++i)
            if (near(arm[i],arm[i+1],18.)) return true;
        if (drop) for (int i=drop->Upper;i<drop->Tail;++i)
            if (near(arm[i],arm[i+1],32.)) return true;
    }
    for (int j:{g.Junction(1),g.Junction(2)}) if (near(main[j],main[j],24.)) return true;
    if (const auto bar=g.Bar())
        for (int j:{bar->Split,bar->Rejoin}) if (near(main[j],main[j],18.)) return true;
    const double run=std::max(g.Estuary().Left.RunM,g.Estuary().Right.RunM);
    for (int i=g.Mouth();i>0 && main[g.Mouth()].AlongM-main[i].AlongM<=run;--i)
        if (near(main[i],main[i-1],12.)) return true;
    return false;
}

#if defined(TERRA_BANK_BOUND)
namespace BB=P::BankProof;
namespace Pass=P::Passage;

// Simulated row lookup by signed tile and per-section index, never an
// authority callback. Assert that the source mapping survives both halves.
static std::optional<Pass::Registered> Section(const P::Ground& g,P::Upper::Key key,Pass::Address a)
{
    Pass::Registered row{key,a,{}};
    for (int n=0;n<3;++n)
    {
        const int x=a.U*64+a.Nodes[n]%65,y=a.V*64+a.Nodes[n]/65;
        const auto face=g.Face(x,y);
        if (!face) return {};
        row.HeightCm[n]=float(100.*face->Height(x,y));
    }
    return row;
}

static void FixedContacts(const P::Ground& g)
{
    const P::Upper::Key k{g.ChartSignature(),g.Digest(),1,1};
    const auto live=[&](auto key){return k==key;};
    const auto section=[&](auto key,Pass::Address face){return Section(g,key,face);};
    for (const auto& w:BB::Tributary::Cases)
    {
        const auto r=BB::Tributary::Axis(g,w);
        assert(r.Length==9. && !Protected(g,g.Course(2)[w.StationIndex]));
        const auto inspect=[&](double rise){
            const BB::Tributary::Design level{g,w,rise};
            return BB::InspectRegistered(g,k,r,w.Z,w.Pitch,section,level,live);
        };
        const auto pair=inspect(0.);
        assert(pair);
        for (const auto* bed:{&pair->GroundBed,&pair->SectionBed})
        {
            assert(std::abs(bed->Air-w.Air)<.00001);
            assert(std::abs(std::max(bed->Ends[0].Grade,bed->Ends[1].Grade)-w.Approach)<.00001);
            for (int i=0;i<2;++i)
            {
                assert(std::abs(bed->Ends[i].Shallow-w.Embed[2*i])<.00001);
                assert(std::abs(bed->Ends[i].Deep-w.Embed[2*i+1])<.00001);
            }
        }
        assert(bool(inspect(.02))==(w.StationIndex==204));
        assert(!inspect(.05));
        std::printf("fixed design arm 2 station %d air %.9f / %.9f\n",
            w.StationIndex,pair->GroundBed.Air,pair->SectionBed.Air);
    }
}

static void Synthetic(const P::Ground& g)
{
    const P::Upper::Key k{g.ChartSignature(),g.Digest(),1,1};
    // Work well outside the earlier 512 m extent. The original 1 m
    // diagonal and all 32 quarter-metre pieces must agree at both ends.
    const auto cert=[](auto key,const P::Triangle& t)->std::optional<BB::Bounds>{
        const auto high=[&](double z,double y){return z-.020+.10*(y-64.25);};
        const std::array<double,3> h{high(t.A,t.Y),high(t.B,t.Y),high(t.C,t.Y+t.Step)};
        return BB::Bounds{{key,t,h},{t.A-.08,t.B-.08,t.C-.08}};
    };
    // Synthetic local plane for the clipped sliver. No nominal river
    // geometry from another world is an input to the test.
    struct Plane
    {
        std::optional<P::Triangle> Face(double x,double y) const
        {
            const int i=int(std::floor(x)),j=int(std::floor(y));
            if (x-i+y-j<=1.) return P::Triangle{i,j,1,10.,10.,10.};
            return P::Triangle{i+1,j+1,-1,10.,10.,10.};
        }
    } flat;
    const auto read=[&](B::Stamp,int i,int j,int d){
        return BB::Detail::Split(flat,k,-768,64,i,j,d,cert);
    };
    int left=0,right=0;
    for (int i=0;i<4;++i) for (int j=0;j<4;++j) for (int d:{1,-1})
    {
        const int u=i+(d<0),v=j+(d<0);
        const auto t=read({},u,v,d);
        assert(t);
        for (int n=0;n<3;++n)
            assert(std::abs((*t)[n].Upper+.020-.025*(v+d*(n==2)-1))<1.e-10);
        const double x=-768.+.25*(u+d/3.),y=64.+.25*(v+d/3.);
        if (flat.Face(x,y)->Step>0) ++left; else ++right;
    }
    assert(left==16 && right==16);
    for (int d:{1,-1})
    {
        const P::Triangle t{-768,64,d,10.003,10.101,10.069};
        const auto where=Pass::Locate(t);
        assert(where);
        const auto section=[&](auto key,Pass::Address a)->std::optional<Pass::Registered>{
            return Pass::Registered{key,a,{float(100.*t.A),float(100.*t.C),float(100.*t.B)}};};
        const auto q=BB::Detail::Packed<decltype(section)>{section}(k,t);
        assert(q && q->B>q->C && q->A!=t.A && std::abs(q->A-t.A)<1.e-6);
        for (int bad=0;bad<4;++bad)
        {
            const auto stale=[&](auto key,Pass::Address a)->std::optional<Pass::Registered>{
                auto p=*section(key,a);
                if (!bad) return {};
                if (bad==1) ++p.Source.Water;
                if (bad==2) ++p.Face.Primitive;
                if (bad==3) std::swap(p.HeightCm[1],p.HeightCm[2]);
                return p;};
            assert(!BB::Detail::Packed<decltype(stale)>{stale}(k,t));
        }
    }
    const auto r=Body::Axis(.5,.25,1.,0.,9.);
    const auto dry=[](double,double,bool wet){return !wet;};
    double grade=0.;
    assert(B::Detail::Band({},r,-.175,.175,.32,read,dry,grade));
    assert(!B::Detail::Band({},r,-.175,.175,.48,read,dry,grade));
    for (int bad=0;bad<4;++bad)
    {
        const auto broken=[&](auto key,const P::Triangle& t)->std::optional<BB::Bounds>{
            auto b=*cert(key,t);
            if (!bad) return {};
            if (bad==1) ++b.UpperFace.Source.Water;
            if (bad==2) b.UpperFace.Bed.B+=.001;
            if (bad==3) b.LowM[1]=100.;
            return b;
        };
        assert(!BB::Detail::Split(flat,k,-768,64,0,0,1,broken));
    }
}

static bool Verify(const P::Ground& g,const B::Request& r,const P::Station& p,
                   const Window& line,double extra)
{
    const P::Upper::Key k{g.ChartSignature(),g.Digest(),1,1};
    const auto level=[&](auto key,const P::Triangle& t){
        const double h=p.StageM+extra;
        return BB::Bounds{{key,t,{h,h,h}},{p.StageM,p.StageM,p.StageM}};
    };
    const auto live=[&](auto key){return k==key;};
    const auto check=BB::Inspect(g,k,r,line.Underside,line.Pitch,level,live);
    if (!check) return false;
    assert(std::abs(check->Air-line.Air)<1.e-7);
    const auto& a=check->Ends[0];const auto& b=check->Ends[1];
    assert(std::abs(std::min(a.Shallow,b.Shallow)-line.Shallow)<1.e-7);
    assert(std::abs(std::max(a.Deep,b.Deep)-line.Deep)<1.e-7);
    int calls=0;
    assert(!BB::Inspect(g,k,r,line.Underside,line.Pitch,level,[&](auto){return !calls++;}));
    assert(calls==2);
    const auto flood=[&](auto key,const P::Triangle& t){
        auto e=level(key,t);
        // A different bound only on the positive landing, beyond the
        // pad. Keeping the axis and both contact intervals is insufficient.
        const double s=(t.X+t.Step/3.-r.X)*r.DX+(t.Y+t.Step/3.-r.Y)*r.DY;
        if (s>4.5) e.UpperFace.HighM={t.A+.03,t.B+.03,t.C+.03};
        return e;
    };
    assert(!BB::Inspect(g,k,r,line.Underside,line.Pitch,flood,live));
    const auto section=[&](auto key,Pass::Address face){return Section(g,key,face);};
    const auto dual=BB::InspectRegistered(g,k,r,line.Underside,line.Pitch,section,level,live);
    if (!dual) return false; // a real packed rounding veto is permitted
    assert(dual->GroundBed.Air==check->Air && dual->SectionBed.Air>=r.Clearance);
    const auto lost=[&](auto key,Pass::Address face){
        auto p=section(key,face);
        if (p) ++p->Face.Primitive;
        return p;};
    assert(!BB::InspectRegistered(g,k,r,line.Underside,line.Pitch,lost,level,live));
    calls=0;
    assert(!BB::InspectRegistered(g,k,r,line.Underside,line.Pitch,section,level,
        [&](auto){return ++calls<5;}));
    assert(calls==5);
    return true;
}
#endif

static void Screen(const P::Ground& g,int reach,double extra)
{
    const auto arm=g.Course(reach);
    int checked=0,pairs=0,emerged=0,rewet=0;
#if defined(TERRA_BANK_BOUND)
    int bounded=0;
#endif
    double difference=0.;
    for (size_t i=1;i+1<arm.size();++i)
    {
        const auto& p=arm[i];
        if ((g.Drop(0) && Protected(g,p)) || p.StageM<3. || p.AlongM<18. || p.AlongM>arm.back().AlongM-18.) continue;
        if (!reach && (std::abs(p.AlongM-arm[g.Junction(1)].AlongM)<24. ||
                       std::abs(p.AlongM-arm[g.Junction(2)].AlongM)<24.)) continue;
        const double dx=arm[i-1].Y-arm[i+1].Y,dy=arm[i+1].X-arm[i-1].X;
        const double run=std::hypot(dx,dy);
        if (run<.1) continue;
        ++checked;
        const auto banks=P::Sections::Across(g,reach,i,5.7);
        assert(banks);
        if (!banks->Left.FirstDryM || !banks->Right.FirstDryM) continue;
        const double left=*banks->Left.FirstDryM,right=*banks->Right.FirstDryM;
        if (std::min(left,right)<=0.) continue;
        ++emerged;
        difference+=std::abs(left-right);
        if (banks->Left.Reenters || banks->Right.Reenters) {++rewet; continue;}
        const auto seat=Opposite(g,p,dx/run,dy/run,extra);
        if (!seat) continue;
        const auto& a=seat->Negative;const auto& b=seat->Positive;
        assert(a.Contact && b.Contact && a.MinBed>p.StageM && b.MinBed>p.StageM);
        assert(seat->MinRise>=-.500001 && seat->MaxRise<=.500001 && seat->MinRise<=seat->MaxRise);
#if defined(TERRA_BANK_BOUND)
        bounded+=Verify(g,Body::Axis(p.X,p.Y,dx/run,dy/run,9.),p,*seat,extra);
#endif
        if (!pairs++)
        {
            std::printf("design only seed %u arm %d station %zu XY %.4f %.4f axis %.5f %.5f "
                "first dry L/R %.4f %.4f pad Z R/L %.4f..%.4f / %.4f..%.4f max grade R/L %.4f %.4f rise %.4f..%.4f\n",
                g.Seed(),reach,i,p.X,p.Y,dx/run,dy/run,left,right,a.MinBed,a.MaxBed,b.MinBed,b.MaxBed,
                a.Grade,b.Grade,seat->MinRise,seat->MaxRise);
            std::printf("extra %.2f Z %.6f pitch %.7f pad embed %.5f..%.5f air %.5f\n",
                extra,seat->Underside,seat->Pitch,seat->Shallow,seat->Deep,seat->Air);
        }
    }
    assert(checked>0 || reach==3);
#if defined(TERRA_BANK_BOUND)
    std::printf("synthetic bound + float section confirmed %d/%d preliminary lines, no live authorization\n",bounded,pairs);
#endif
    std::printf("seed %u arm %d nominal+%.2f geometry %d/%d, paired lips %d rewet %d "
        "mean asymmetry %.4f m, no crossing authorized\n",
        g.Seed(),reach,extra,pairs,checked,emerged,rewet,difference/std::max(1,emerged));
}

int main(int argc,char** argv)
{
    const std::string_view option=argc>2?argv[2]:"control";
    if (option!="control" && option!="falls" && option!="bar" && option!="spur") return 2;
    const auto run=[option](unsigned seed){
        const auto c=Verdant::Province::Make(seed);
        const auto g=option=="spur"?P::Ground::BuildSpur(seed,c,false,true):
            option=="falls"?P::Ground::BuildFalls(seed,c):
            option=="bar"?P::Ground::BuildBar(seed,c):P::Ground::Build(seed,c);
        assert(g.Valid());
#if defined(TERRA_BANK_BOUND)
        Synthetic(g);
        if (seed==232 && option=="spur") FixedContacts(g);
#endif
        std::printf("opposite %u %016llx\n",seed,static_cast<unsigned long long>(g.Digest()));
        for (int r=0;r<(g.Bar()?4:3);++r)
        {
            Screen(g,r,0.);
            if (option!="control") Screen(g,r,.30);
        }
    };
    if (argc>1) run(unsigned(std::strtoul(argv[1],nullptr,10)));
    else for (unsigned seed:{204u,232u,17437u}) run(seed);
}
