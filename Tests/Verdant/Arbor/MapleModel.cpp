// Standalone MSVC C++20. One argument, a fresh empty output directory.
// Binary format exactly matches TreeModel.cpp, with the form prefixed.
// Use argv[2] for an optional explicit TSV receipt when stdout is hidden.
#include "Verdant/Arbor/MapleGeometry.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <set>
#include <string>

namespace T=Verdant::Arbor::TreeModel;
namespace M=Verdant::Arbor::MapleModel;
namespace G=T::Growth;
using U=std::uint64_t;
using P=T::Point;

namespace
{
unsigned errors=0;
void require(bool v,const char* message)
{
    if (!v && errors++<12) std::cerr<<message<<'\n';
}
P xyz(const T::Vertex& v){return {v.X,v.Y,v.Z};}
double norm(P v){return std::sqrt(G::Dot(v,v));}
double extent(P v){return std::hypot(v.X,v.Y);}
void exportMesh(const char* folder,unsigned form,unsigned j,const T::Mesh& m)
{
    std::ofstream f(std::string(folder)+"/"+std::to_string(form)+"_"+std::to_string(j)+
                    "_"+std::to_string(m.Lod)+".bin",std::ios::binary);
    const unsigned n[]={unsigned(m.Vertices.size()),unsigned(m.Indices.size())};
    f.write(reinterpret_cast<const char*>(n),sizeof(n));
    f.write(reinterpret_cast<const char*>(&m.Key),sizeof(m.Key));
    f.write(reinterpret_cast<const char*>(m.Vertices.data()),std::streamsize(n[0]*sizeof(T::Vertex)));
    f.write(reinterpret_cast<const char*>(m.Indices.data()),std::streamsize(n[1]*sizeof(unsigned)));
    f.close();
    require(bool(f),"mesh export");
}
struct Cohort
{
    std::set<U> stems[4],crowns[4];
    unsigned torn=0,deaths=0;
    double minimum=2000.,sweep=0.,top=0.,root=0.,leafArea=0.;
    void inspect(const T::Mesh& m,const M::Profile& limits)
    {
        const auto l=m.Lod;
        require(l<4 && m.Vertices.size()<=T::MaxVertices[l] && m.Indices.size()<=T::MaxIndices[l] &&
                !m.Indices.empty() && !(m.Indices.size()%3),"counts");
        U stem=0,leaf=0;
        unsigned contact=0,blades=0;
        for (const auto& v:m.Vertices)
        {
            const auto p=xyz(v);
            const P n{v.NX,v.NY,v.NZ},t{v.TX,v.TY,v.TZ};
            require(std::abs(G::Dot(t,t)-1.)<1.e-5 && std::abs(G::Dot(n,n)-1.)<1.e-5 &&
                    std::abs(G::Dot(t,n))<1.e-5,"frame");
            require(v.U>=0.f && v.V>=0.f && v.A>=0.f && v.A<=1.f &&
                    v.R>0.f && v.G>0.f && v.B>0.f,"attributes");
            const double r=extent(p);
            const bool moving=v.A>0. || p.Z>435.;
            const double rr=r+(moving ? 49.5 : 0.);
            const double z=p.Z+(moving ? 8. : 0.);
            require(rr<=100.*limits.CrownM && z<=100.*limits.HeightM &&
                    p.Z>=-100.*limits.DepthM,"envelope");
            top=std::max(top,z);sweep=std::max(sweep,rr);
            if (p.Z<56.)
            {
                root=std::max(root,r);
                require(!moving && r<=100.*M::Profile::RootM,"roots");
            }
            if (p.Z==56. || p.Z==80. || p.Z==104. || p.Z==128.)
            {
                require(!moving && std::abs(std::hypot(p.X-4.,p.Y+2.)-16.)<1.e-5,"grip");
                contact+=unsigned(p.X==20. && p.Y==-2.);
            }
            if (v.U>=2. || v.A>0.)
            {
                minimum=std::min(minimum,p.Z-8.);
                require(p.Z-8.>=100.*limits.ClearanceM && p.Z-8.>=rr*.52+2.,"limb");
            }
            if (v.U>9.5) ++blades;
            if (v.U<1.5 || v.U>5.5)
            {
                auto& h=v.U<1.5 ? stem : leaf;
                for (double k:{p.X,p.Y,p.Z}) h=T::Seed::Mix(h+U(std::llround(k*10.)));
            }
        }
        require(contact>=4 && bool(blades)==(l==0),"grips or leaf tier");
        stems[l].insert(stem);crowns[l].insert(leaf);
        for (std::size_t i=0;i+2<m.Indices.size();i+=3)
        {
            const unsigned a=m.Indices[i],b=m.Indices[i+1],c=m.Indices[i+2];
            if (std::max({a,b,c})>=m.Vertices.size()){require(false,"index");continue;}
            const auto x=xyz(m.Vertices[a]),y=xyz(m.Vertices[b]),z=xyz(m.Vertices[c]);
            const auto area=.5*norm(G::Cross(y-x,z-x));
            require(area>1.e-8,"degenerate");
            if (m.Vertices[a].U>9.5) leafArea+=area;
        }
    }
};
void continuity(const M::Plan& p,T::Input in)
{
    in.GapX=-.93;in.GapY=-.15;
    const auto changed=M::Resolve(in);
    require(changed && changed->Key!=p.Key,"history receipt");
    if (!changed) return;
    const auto a=M::Grow(p),b=M::Grow(*changed);
    for (unsigned i=0;i<a.Trunk.Count;++i)
        require(norm(a.Trunk.P[i]-b.Trunk.P[i])==0.,"old stem rerolled");
    require(norm(a.Scar.P[4]-b.Scar.P[4])==0.,"old scar rerolled");
    double response=0.;
    for (unsigned i=0;i<7;++i)
    {
        const auto& x=a.Forks[i];
        require(norm(x.Shaft.P[0]-a.Trunk.P[12+i/2])==0.,"unseated scaffold");
        for (unsigned k=0;k<6;++k)
            require(norm(x.Laterals[k].P[0]-x.Shaft.P[2+k/2])==0.,"unseated twig");
        response+=norm(x.Shaft.P[4]-b.Forks[i].Shaft.P[4]);
        const auto& r=a.Roots[i];
        require(r.P[4].Z+.52*(extent(r.P[4])+.069*r.Width)<-2.,"floating distal");
    }
    require(response>1.,"no phototropic response");
}
}

int main(int argc,char** argv)
{
    std::ofstream receipt;
    if (argc>2) receipt.open(argv[2]);
    std::ostream& out=argc>2 ? static_cast<std::ostream&>(receipt) : std::cout;
    T::Mesh mesh,again;
    T::Input base{1,202,1.,0.,.45,.72,.4,.78,.35,.72,.76,.25,0.,0.,.24,.32};
    auto bad=base;bad.Form=101;require(!M::Resolve(bad),"spruce cross-use");
    bad=base;bad.GapX=1.;require(!M::Resolve(bad),"unnormalized cue");
    bad=base;bad.Grade=.521;require(!M::Resolve(bad),"slope");
    bad=base;bad.Solar=std::numeric_limits<double>::infinity();require(!M::Resolve(bad),"infinite");
    auto stale=M::Resolve(base).value();stale.Form=203;
    require(!M::Build(stale,0,again) && again.Id==0,"wrong receipt");
    out<<"form\tid\tplan\ttier\tvertices\tindices\temit_us\n";
    for (unsigned form:{202u,203u})
    {
        Cohort stats;
        for (unsigned j=0;j<24;++j)
        {
            auto in=base;
            in.Form=form;
            in.Id=(U(204)<<32)|U(0x51000000+314*640+297+j);
            if (j>=12)
            {
                in.Exposure=(j%5)/4.;in.Maturity=(j%3)/2.;
                in.Moisture=1.-in.Exposure;in.Scale=(j%2) ? .9 : 1.06;
                in.Yaw=19.*(int(j)-17);in.Solar=(j%6)/5.;
                in.Enclosure=1.-in.Solar;
                in.Grade=.52;in.East=-.48;in.North=.2;in.LeeX=.8;in.LeeY=.6;
            }
            const auto p=M::Resolve(in);
            require(p && p==M::Resolve(in),"invalid plan");
            if (!p) continue;
            const auto graph=M::Grow(*p);
            stats.deaths+=graph.Lost;
            for (const auto& fork:graph.Forks) stats.torn+=unsigned(fork.Torn);
            continuity(*p,in);
            for (unsigned l=0;l<4;++l)
            {
                const auto ts=std::chrono::steady_clock::now();
                const bool ok=M::Build(*p,l,mesh);
                const auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-ts).count();
                require(ok && mesh.Id==in.Id && mesh.Key==p->Key && mesh.Lod==l,"build");
                if (!ok) continue;
                stats.inspect(mesh,*M::Find(form));
                out<<form<<'\t'<<in.Id<<'\t'<<mesh.Key<<'\t'<<l<<'\t'<<mesh.Vertices.size()<<'\t'
                   <<mesh.Indices.size()<<'\t'<<us<<'\n';
                if (argc>1 && (j<2 || (j<8 && l==1))) exportMesh(argv[1],form,j,mesh);
                require(M::Build(*p,3-l,again) && M::Build(*p,l,again) &&
                        mesh.Indices==again.Indices && mesh.Vertices.size()==again.Vertices.size() &&
                        !std::memcmp(mesh.Vertices.data(),again.Vertices.data(),mesh.Vertices.size()*sizeof(T::Vertex)),
                        "replay");
            }
        }
        for (unsigned l=0;l<4;++l)
            require(stats.stems[l].size()==24 && stats.crowns[l].size()==24,"shape repetition");
        require(stats.deaths && stats.torn && stats.leafArea>0.,"injury or leaves");
        out<<"# form="<<form<<" forks_torn="<<stats.torn<<" lost="<<stats.deaths<<" trunk="<<stats.stems[1].size()
           <<" crown="<<stats.crowns[1].size()<<" root_cm="<<stats.root<<" sweep_cm="<<stats.sweep
           <<" height_cm="<<stats.top<<" low_cm="<<stats.minimum<<'\n';
    }
    out<<"# errors="<<errors<<" graph_bytes="<<sizeof(M::Graph)<<std::endl;
    return errors || !out ? 1 : 0;
}
