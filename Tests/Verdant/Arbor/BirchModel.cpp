// A63 standalone C++20. Run only in a coordinated private portable turn.
// Pass an empty directory and a TSV receipt. Dumps use the A55 layout.
#include "Verdant/Arbor/BirchGeometry.h"
#if defined(ARBOR_BIRCH_COLLAR)
#include "Verdant/Arbor/BirchCollar.h"
namespace C=Verdant::Arbor::BirchCollar;
#endif
#include <cstring>
#include <fstream>
#include <set>
#include <string>
namespace B=Verdant::Arbor::BirchModel;
namespace T=B::T;
namespace G=B::G;
using U=std::uint64_t;

namespace
{
unsigned errors{};
void check(bool value){if (!value) ++errors;}
T::Point pos(const T::Vertex& v){return {v.X,v.Y,v.Z};}
double norm(T::Point p){return std::sqrt(G::Dot(p,p));}
double radius(T::Point p){return std::hypot(p.X,p.Y);}

double checkGraph(const B::Graph& g,const B::Graph& original)
{
    check(g.Shaft.Count==20 && g.Consumed<=64 && g.Retired<=5 && g.Spurs<=24);
    for (unsigned j=0;j<20;++j)
    {
        check(g.Shaft.Radius[j]>0. && !norm(g.Shaft.P[j]-original.Shaft.P[j]));
        if (j) check(g.Shaft.P[j].Z>g.Shaft.P[j-1].Z);
    }
    for (unsigned j=0;j<7;++j)
    {
        const auto& foot=g.Roots[j];
        for (unsigned k=0;k<5;++k)
            check(!norm(foot.P[k]-original.Roots[j].P[k]));
        check(foot.P[4].Z+.52*(radius(foot.P[4])+.069*foot.Width)<-2.);
    }
    double sum=0.;
    unsigned votes=g.Consumed;
    for (unsigned j=0;j<8;++j)
    {
        const auto& arm=g.Arms[j];
        const auto& a=arm.Main;
        votes+=arm.Votes;
        check(a.Parent==12+j && !norm(a.P[0]-g.Shaft.P[12+j]));
        if (a.Lost)
        {
            check(!arm.LongMask && !arm.Votes);
            continue;
        }
        sum+=a.P[4].X;
        check((arm.LongMask&8u)!=0);
        for (unsigned k=0;k<4;++k)
        {
            const auto& b=arm.Twig[k];
            check(b.Parent==a.Bud && !norm(b.P[0]-a.P[k+1]));
            check(b.Reach>=12. && b.Reach<=118.);
            for (unsigned n=1;n<=4;++n)
                check(norm(b.P[n]-b.P[n-1])>.0001 && radius(b.P[n])<=354.001 &&
                      b.P[n].Z<=1360.001 && b.P[n].Z>=269.999);
        }
    }
    check(votes<=B::Samples*B::Nodes);
    return sum;
}

void inspect(const T::Mesh& m,const B::Graph& g,U& stem,U& canopy)
{
    const auto& verts=m.Vertices;
    check(m.Lod<4 && verts.size()<=T::MaxVertices[m.Lod] && !m.Indices.empty() &&
          !(m.Indices.size()%3) && m.Indices.size()<=T::MaxIndices[m.Lod]);
    constexpr unsigned n[]={20,10,7,4};
    const auto step=n[m.Lod]+1;
    if (verts.size()<20*step) {++errors;return;}
    for (unsigned i=0;i<20;++i)
    {
        const auto p=pos(verts[step*i]);
        check(std::abs(p.Z-g.Shaft.P[i].Z)<.001);
        if (i>=4 && i<=7) check(p.X==20. && p.Y==-2. && p.Z==56.+24.*(i-4));
    }
    std::size_t tips=0;
    unsigned blades=0;
    for (std::size_t i=0;i<verts.size();++i)
    {
        const auto& v=verts[i];const auto p=pos(v);
        const T::Point normal{v.NX,v.NY,v.NZ},tangent{v.TX,v.TY,v.TZ};
        check(std::abs(norm(normal)-1.)<.00001 && std::abs(norm(tangent)-1.)<.00001 &&
              std::abs(G::Dot(normal,tangent))<.00001);
        check(v.A>=0.f && v.A<=1.f && v.R>0.f && v.G>0.f && v.B>0.f);
        const bool moving=v.A>0.f || p.Z>435.;
        const double r=radius(p)+(moving ? 49.5 : 0.);
        check(r<=425. && p.Z+(moving ? 8. : 0.)<=1411. && p.Z>=-56.);
        if (p.Z<=56.) check(!moving && r<=100.);
        if (i>=20*step && (v.U>=2.f || moving))
            check(p.Z-8.>=235. && p.Z-8.>=.52*r+2.);
        if (i<20*step || v.U>5.5f)
        {
            auto& hash=i<20*step ? stem : canopy;
            for (double k:{p.X,p.Y,p.Z}) hash=T::Seed::Mix(hash+U(std::llround(10.*k)));
        }
        if (v.U==6.5f && v.V==1.f) tips=i;
        if (v.U==10.5f && v.V==.43f)
        {
            if (tips+4!=i || i+20>=verts.size()) {++errors;continue;}
            const auto joined=[&](std::size_t x,std::size_t y)
            {
                return !norm(pos(verts[x])-pos(verts[y])) && verts[x].A==verts[y].A;
            };
            check(joined(tips,tips+1) && joined(i-1,i+1));
            ++blades;
        }
    }
    check(bool(blades)==!m.Lod);
    // The terminal flush must be physically seated on its parent at
    // all four levels. The far tier's reduced shoot keeps this hinge.
    for (const auto& arm:g.Arms)
    {
        if (arm.Main.Lost) continue;
        for (unsigned j=0;j<4;++j)
        {
            const auto& twig=arm.Twig[j];
            const float f=float(.05*(j+1)+.24);
            const auto occupied=[&](const T::Vertex& v)
            {
                return v.U==(m.Lod==3 ? 8.5f : 6.5f) && !v.V && v.A==f &&
                    norm(pos(v)-twig.P[4])<.0002;
            };
            check(std::count_if(verts.begin(),verts.end(),occupied)==1);
        }
    }
    for (std::size_t k=0;k+2<m.Indices.size();k+=3)
    {
        const auto* f=m.Indices.data()+k;
        if (std::max({f[0],f[1],f[2]})>=verts.size()) {++errors;continue;}
        const auto p=pos(verts[f[0]]);
        check(norm(G::Cross(pos(verts[f[1]])-p,pos(verts[f[2]])-p))>2.e-8);
    }
}

bool dump(const std::string& dir,unsigned index,const T::Mesh& m,const char* prefix="302")
{
    std::ofstream file(dir+"/"+prefix+"_"+std::to_string(index)+"_"+std::to_string(m.Lod)+".bin",std::ios::binary);
    const unsigned counts[]={unsigned(m.Vertices.size()),unsigned(m.Indices.size())};
    file.write(reinterpret_cast<const char*>(counts),sizeof(counts));
    file.write(reinterpret_cast<const char*>(&m.Key),sizeof(m.Key));
    file.write(reinterpret_cast<const char*>(m.Vertices.data()),std::streamsize(sizeof(T::Vertex)*counts[0]));
    file.write(reinterpret_cast<const char*>(m.Indices.data()),std::streamsize(sizeof(unsigned)*counts[1]));
    file.close();
    return bool(file);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    std::ofstream report(argv[2]);
    T::Input base{1,302,1.,0.,.45,.72,.4,.78,.35,.72,0.,0.,0.,0.,.24,.32};
    T::Mesh m,repeat;
    for (unsigned form:{101u,202u,203u,301u})
    {
        auto bad=base;bad.Form=form;
        check(!B::Resolve(bad));
    }
    auto bad=base;bad.Grade=.521;check(!B::Resolve(bad));
    auto stale=B::Resolve(base).value();++stale.Traits[6];
    check(!B::Build(stale,0,m) && !m.Id && !m.Key);
    std::set<U> wood[4],leaf[4];
    unsigned response=0;
    report<<"case\tgap\tid\tkey\tlod\tverts\tindices\tused\tretired\tspurs\ttip_sum_x_cm\n";
    for (unsigned i=0;i<32;++i)
    {
        auto x=base;
        x.Id=(U(204)<<32)|U(0x51000000+314*640+297+i);
        if (i>=16)
        {
            x.Maturity=(i%5)*.25;x.Enclosure=(i%3)*.5;
            x.Solar=1.-x.Enclosure;x.Scale=(i%2) ? .9 : 1.06;
            x.Grade=.52;x.East=-.48;x.North=.2;x.Exposure=(i%8)/7.;
            x.LeeX=.8;x.LeeY=.6;
        }
        const auto start=B::Resolve(x);
        if (!start) return 3;
        const auto old=B::Grow(*start);
        double signedResponse=0.;
        for (int sign:{-1,0,1})
        {
            x.GapX=.92*sign;
            const auto p=B::Resolve(x);
            if (!p || p!=B::Resolve(x)) return 4;
            check((p->Key==start->Key)==(sign==0));
            const auto g=B::Grow(*p);
            const auto sum=checkGraph(g,old);
            signedResponse+=sign*sum;
            for (unsigned l=0;l<4;++l)
            {
                if (!B::Build(*p,l,m)) return 5;
                check(m.Id==p->Id && m.Key==p->Key && m.Lod==l);
                U stem=0,crown=0;
                inspect(m,g,stem,crown);
                if (!sign)
                {
                    wood[l].insert(stem);leaf[l].insert(crown);
                    if ((i<4 || (i<16 && l==1)) && !dump(argv[1],i,m)) return 6;
                }
                report<<i<<'\t'<<sign<<'\t'<<p->Id<<'\t'<<p->Key<<'\t'<<l<<'\t'<<m.Vertices.size()<<'\t'
                      <<m.Indices.size()<<'\t'<<g.Consumed<<'\t'<<g.Retired<<'\t'<<g.Spurs<<'\t'<<sum<<'\n';
                check(B::Build(*p,3-l,repeat) && B::Build(*p,l,repeat) &&
                      m.Indices==repeat.Indices && m.Vertices.size()==repeat.Vertices.size() &&
                      !std::memcmp(m.Vertices.data(),repeat.Vertices.data(),sizeof(T::Vertex)*m.Vertices.size()));
#if defined(ARBOR_BIRCH_COLLAR)
                if (i<4 && !sign)
                {
                    repeat=m;
                    if (C::Apply(*p,6401,repeat) || !C::Apply(*p,B::Revision,repeat)) return 9;
                    check(repeat.Indices==m.Indices && repeat.Vertices.size()==m.Vertices.size());
                    constexpr unsigned starts[]={420,220,160,100},counts[]={315,245,175,0};
                    unsigned changed=0;
                    for (std::size_t k=0;k<m.Vertices.size();++k)
                    {
                        const auto& a=m.Vertices[k];
                        const auto& b=repeat.Vertices[k];
                        if (!std::memcmp(&a,&b,sizeof(a))) continue;
                        ++changed;
                        check(k>=starts[l] && k<starts[l]+counts[l] && !std::memcmp(&a,&b,44) && a.A==b.A);
                    }
                    check((changed>0)==(l<3));
                    if (!dump(argv[1],i,repeat,"collar")) return 10;
                    if (l<3)
                    {
                        repeat=m;
                        repeat.Vertices[starts[l]+counts[l]-1].R=0.f;
                        check(!C::Apply(*p,B::Revision,repeat) &&
                              !std::memcmp(repeat.Vertices.data(),m.Vertices.data(),
                                           sizeof(T::Vertex)*(starts[l]+counts[l]-1)));
                    }
                }
#endif
            }
        }
        response+=unsigned(signedResponse>0.);
    }
    for (unsigned l=0;l<4;++l) check(wood[l].size()==32 && leaf[l].size()==32);
    check(response>=24);
    report<<"# positive="<<response<<" errors="<<errors<<" graph_bytes="<<sizeof(B::Graph)<<std::endl;
    return errors || !report ? 1 : 0;
}
