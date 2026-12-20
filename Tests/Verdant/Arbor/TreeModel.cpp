// Standalone C++20 console. Optional output directory must exist and be empty.
// Synthetic province cells, not world grants. No engine, world edits or imports.
#include "Verdant/Arbor/TreeGeometry.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <set>
#include <string>

namespace T=Verdant::Arbor::TreeModel;
namespace G=T::Growth;
using U=std::uint64_t;
using P=T::Point;

namespace
{
unsigned errors=0;
void check(bool ok,const char* what)
{
    if (!ok && errors++<8) std::cerr<<"FAIL "<<what<<'\n';
}

struct Costs
{
    std::vector<unsigned> v,i,vc,ic;
    std::vector<double> ms;
    template<class V> static void range(const char* label,V& a)
    {
        if (a.empty()) return;
        std::sort(a.begin(),a.end());
        std::cout<<' '<<label<<'='<<a.front()<<'/'<<a[a.size()/2]<<'/'<<a.back();
    }
    void print(unsigned l)
    {
        std::cout<<"L"<<l;
        range("vertices",v);range("indices",i);range("Vcap",vc);range("Icap",ic);
        range("emit_ms",ms);std::cout<<'\n';
    }
};

P pos(const T::Vertex& v){return {v.X,v.Y,v.Z};}
double width(P p){return std::hypot(p.X,p.Y);}
double minLimb=2000.,peak=0.,radius=0.,depth=0.,root=0.,smallest=1000.;
std::set<U> unique[4],wood,foliage;
U digest(U h,P p)
{
    // Millimetre sample of actual emitted shape, excluding attributes and RNG.
    for (double v:{p.X,p.Y,p.Z}) h=T::Seed::Mix(h+U(std::llround(v*10.)));
    return h;
}
void inspect(const T::Mesh& m)
{
    const unsigned l=m.Lod;
    check(!m.Vertices.empty() && m.Vertices.size()<=T::MaxVertices[l] &&
          !m.Indices.empty() && m.Indices.size()<=T::MaxIndices[l] && !(m.Indices.size()%3),"budget");
    U all=0,tree=0,crown=0;
    unsigned grips=0;
    for (const auto& v:m.Vertices)
    {
        const P p=pos(v),n{v.NX,v.NY,v.NZ},t{v.TX,v.TY,v.TZ};
        const double r=width(p);
        check(std::abs(G::Dot(t,t)-1.)<.00001 && std::abs(G::Dot(n,n)-1.)<.00001 &&
              std::abs(G::Dot(t,n))<.00001,"frame");
        check(v.A>=0 && v.A<=1 && v.R>0 && v.G>0 && v.B>0 && v.U>=0 && v.V>=0,"tissue");
        const bool moving=v.A>0 || p.Z>=435.;
        // Half scale error <.00049 at [0.90,1.06]. All rotations preserve
        // length. Round motion outward and check the entire convex envelope.
        const double rr=r+(moving ? 48.12 : 0.);
        check(rr<=291. && p.Z+(moving ? 7.01 : 0.)<=1124. && p.Z>=-85.,"bounds");
        radius=std::max(radius,rr);
        peak=std::max(peak,p.Z+(moving ? 7.01 : 0.));
        depth=std::min(depth,p.Z);
        if (p.Z<147.)
        {
            check(!moving && r<=115.,"root or shaft");
            root=std::max(root,r);
        }
        if (p.Z==56. || p.Z==128.)
        {
            check(std::abs(std::hypot(p.X-4.,p.Y+2.)-16.)<.00001 && !moving,"grip");
            if (p.X==20. && p.Y==-2.) ++grips;
        }
        if (v.U>=2.)
        {
            const double z=p.Z-7.01;
            minLimb=std::min(minLimb,z);
            check(z>=147. && z>=.52*rr+2.,"swept limb");
        }
        all=digest(all,p);
        if (v.U<1.5 && p.Z>128.) tree=digest(tree,p);
        if (v.U>5.5) crown=digest(crown,p);
    }
    check(grips>=2,"signed grip");
    unique[l].insert(all);
    if (l==1) {wood.insert(tree);foliage.insert(crown);}
    for (std::size_t i=0;i+2<m.Indices.size();i+=3)
    {
        const auto a=m.Indices[i],b=m.Indices[i+1],c=m.Indices[i+2];
        if (std::max({a,b,c})>=m.Vertices.size()){check(false,"bad index");continue;}
        const auto x=pos(m.Vertices[a]),y=pos(m.Vertices[b]),z=pos(m.Vertices[c]);
        const auto n=G::Cross(y-x,z-x);
        const auto area=.5*std::sqrt(G::Dot(n,n));
        smallest=std::min(smallest,area);
        check(area>1.e-8,"degenerate");
    }
}
void dump(const char* directory,unsigned j,const T::Mesh& m)
{
    std::ofstream out(std::string(directory)+"/"+std::to_string(j)+"_"+std::to_string(m.Lod)+".bin",std::ios::binary);
    const unsigned size[]={unsigned(m.Vertices.size()),unsigned(m.Indices.size())};
    out.write(reinterpret_cast<const char*>(size),sizeof(size));
    out.write(reinterpret_cast<const char*>(&m.Key),sizeof(m.Key));
    out.write(reinterpret_cast<const char*>(m.Vertices.data()),std::streamsize(size[0]*sizeof(T::Vertex)));
    out.write(reinterpret_cast<const char*>(m.Indices.data()),std::streamsize(size[1]*4));
    out.close();
    check(bool(out),"write");
}
}

int main(int argc,char** argv)
{
    constexpr unsigned count=64;
    T::Mesh mesh[4],copy[4];
    Costs costs[4];
    unsigned forks=0,snaps=0,limbs=0,dead=0;
    T::Input ref{1,101,1.,0.,.62,.78,.28,.7,.48,.72,0.,0.,0.,0.,.28,0.};
    auto bad=ref;bad.Form=302;check(!T::Resolve(bad),"wrong species");
    bad=ref;bad.Solar=std::numeric_limits<double>::quiet_NaN();check(!T::Resolve(bad),"NaN");
    bad=ref;bad.Yaw=360.;check(T::Resolve(ref)==T::Resolve(bad),"wrapped");
    bad=ref;bad.Grade=.520001;check(!T::Resolve(bad),"support");
    auto stale=T::Resolve(ref).value();stale.Traits[6]++;
    check(!T::Build(stale,0,copy[0]) && !copy[0].Id,"stale");
    check(!T::Build(*T::Resolve(ref),4,copy[0]),"tier");
    for (unsigned j=0;j<count;++j)
    {
        auto input=ref;
        input.Id=(U(204)<<32)|U(0x51000000+314*640+297+j);
        // First sixteen hold site and pose fixed. Then stress extremes.
        if (j>=16)
        {
            const double z=(j%7)/6.;
            input.Scale=(j&1) ? .90 : 1.06;
            input.Exposure=z;
            input.Maturity=(j%3)/2.;
            input.Grade=.52;
            input.East=-.48; input.North=.2;
            input.Yaw=17.*(int(j%40)-20);
            input.Solar=1.-z;
            input.Enclosure=(j%4)/3.;
            input.Moisture=1.-input.Maturity;
            input.GapX=(j%2)*2.-1.;
            input.LeeY=(j&4) ? .9 : -.9;
        }
        const auto plan=T::Resolve(input);
        check(plan && plan==T::Resolve(input),"resolve");
        if (!plan) continue;
        const auto g=T::Grow(*plan);
        forks+=unsigned(g.Fork!=0);snaps+=unsigned(g.Snapped);
        limbs+=g.Count;dead+=g.Dead;
        check(g.Count<=90,"buds");
        for (const auto& r:g.Roots)
            check(r.P[4].Z+.52*(width(r.P[4])+.069*r.Width)<-2.,"buried");
        for (unsigned k=0;k<g.Count;++k)
        {
            const auto& b=g.Arms[k];
            const P delta=G::Station(b.Parent ? g.Relay : g.Stem,b.P[0].Z)-b.P[0];
            check(G::Dot(delta,delta)<1.e-10,"attachment");
        }
        for (unsigned l=0;l<4;++l)
        {
            auto& m=mesh[l];auto& c=costs[l];
            const auto t=std::chrono::steady_clock::now();
            const bool ok=T::Build(*plan,l,m);
            c.ms.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
            check(ok && m.Id==input.Id && m.Key==plan->Key && m.Lod==l,"identity");
            if (!ok) continue;
            c.v.push_back(unsigned(m.Vertices.size()));c.i.push_back(unsigned(m.Indices.size()));
            c.vc.push_back(unsigned(m.Vertices.capacity()));c.ic.push_back(unsigned(m.Indices.capacity()));
            inspect(m);
            if (argc==2 && (j<4 || (j<16 && l==1))) dump(argv[1],j,m);
        }
        for (unsigned l=4;l-->0;)
        {
            const auto& a=mesh[l];auto& b=copy[l];
            check(T::Build(*plan,l,b) && a.Indices==b.Indices && a.Vertices.size()==b.Vertices.size() &&
                  !std::memcmp(a.Vertices.data(),b.Vertices.data(),a.Vertices.size()*sizeof(T::Vertex)),"replay");
        }
        if (j==15) check(wood.size()==16 && foliage.size()==16,"fixed site diversity");
    }
    for (unsigned l=0;l<4;++l)
    {
        costs[l].print(l);
        check(unique[l].size()==count,"repetition");
    }
    check(wood.size()==count && foliage.size()==count && forks && snaps && dead,"cohort");
    std::cout<<"stems="<<wood.size()<<" crowns="<<foliage.size()<<" forks="<<forks<<" snapped="<<snaps
             <<" arms="<<limbs<<" dead="<<dead<<" GraphBytes="<<sizeof(T::Graph)
             <<" PlanBytes="<<sizeof(T::Plan)<<" VertexBytes="<<sizeof(T::Vertex)
             <<"\nlocal_cm crown="<<radius<<" height="<<peak<<" depth="<<depth<<" root="<<root
             <<" limb="<<minLimb<<" minTriangleCm2="<<smallest<<"\nerrors="<<errors<<'\n';
    return errors ? 1 : 0;
}
