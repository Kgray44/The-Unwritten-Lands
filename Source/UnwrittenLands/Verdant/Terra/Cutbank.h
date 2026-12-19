#pragma once
#include "Aretes.h"
#include "Corries.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#if defined(_MSC_VER)
#pragma float_control(precise,on,push)
#endif

namespace Terra::Valley::Cutbank
{
// One new physical surface identity, never a replacement for its
// coarse producer or a grant to touch a loaded or authored island.
inline constexpr Coast::U32 Revision=0x5453011au;
struct Key
{
    Coast::U32 Source{},Digest{},Surface{};
    std::uint64_t Lifetime{},Contacts{};
    bool Fresh{},Surveyed{};
    bool operator==(const Key&) const=default;
};

// Unique owners from the completed stock patch walk, after Apply.
// Signed lattice indices, distances and elevations in island metres.
struct Sample
{
    int I,J;
    double Bed,Depth,Wet,Along,Cross;
};
struct Edit
{
    int I,J;
    double Before,After;
    bool operator==(const Edit&) const=default;
};
class Relief
{
    Key Grant;
    std::vector<Edit> Changes;
    Coast::U32 Fingerprint{};
    Relief()=default;
    template<class Clearance>
    friend std::optional<Relief> Stage(const Key&,int,const World&,const Coast::Rill&,
        const Coast::Discharge&,std::span<const Sample>,const Clearance&);
public:
    Coast::U32 Shape() const {return Fingerprint;}
    std::size_t Size() const {return Changes.size();}
    bool Current(const Key& live) const {return live==Grant && !Changes.empty();}

    // Borrow the entire edit list or none. Read returns a pointer to
    // the immutable owner Sample or RillVertex for these lattice indices.
    // Keep that snapshot locked through staging. Its lifetime and survey
    // stamp must change on any world, fit, contact or ownership change.
    template<class Read>
    std::optional<std::span<const Edit>> Resolve(const Key& live,const Read& read) const &
    {
        if (!Current(live)) return {};
        for (const auto& e:Changes)
        {
            const auto* p=read(e.I,e.J);
            if (!p || p->Bed!=e.Before || !(p->Depth<=-.13) || p->Wet!=0.) return {};
        }
        return std::span<const Edit>(Changes);
    }
    template<class Read>
    std::optional<std::span<const Edit>> Resolve(const Key&,const Read&) const &&=delete;
};

namespace Detail
{
inline bool Accept(const World& w,int version,const Coast::Rill& r,const Coast::Discharge& q)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.TrialFloor) return false;
#endif
    if (!w.Valid() || version!=Recipe || r.Count<2 || r.Count>Coast::BendCapacity ||
        w.Course.Count<2 || w.Course.Count>Coast::CreekRoute::Capacity) return false;
    for (int i=0;i<w.Course.Count;++i)
        if (w.Course.Points[i].Index<0 || w.Course.Points[i].Index>=Count) return false;
    const auto& f=w.Field;
    if (w.Producer==Aretes::Producer) return bool(Aretes::Inspect(f,version,w,r,q));
    if (w.Producer==Corries::Producer) return bool(Corries::Inspect(f,version,w,r,q));
    return w.Producer==Drumlins::Producer && Uplands::Matches(f,version,w.Producer,w.Digest) &&
           bool(Uplands::Inspect(f,version,w,r,q));
}

struct Section
{
    double Width,Stone,Bend,Stage;
};

// Carry the bend signal a short distance downstream of the turn. The
// steeper outside bank retains a high shoulder above its foot.
// Broaden the existing low inner shelf and let it recover into a bar.
inline int Shift(const Coast::Field& f,const Sample& a,const Section& s,double gap,double ceiling)
{
    using Coast::Ramp;
    const double x=.25*a.I,y=.25*a.J;
    const double off=std::abs(a.Cross)-s.Width;
    const double run=f.Noise(a.Along,a.Cross>0.?9.:-9.,5.6,18711);
    const double bank=s.Bend*std::copysign(1.,a.Cross);
    // Positive Turn * Cross is inside in RillVertex. Cut a tread
    // there. Keep a steep outer face and a setback at its rim.
    const double turn=std::clamp(22.*bank+.68*run,-1.,1.);
    const double centre=1.06+.31*s.Stone+.23*run+.12*turn;
    const double nose=off-centre;
    const double front=1.-Ramp(.04,.62+.13*s.Stone,std::abs(nose));
    const double rear=1.-Ramp(.06,.57,std::abs(nose-.68));
    const double shoulder=Ramp(.47,.86,off)*(1.-Ramp(1.97,2.97,off));
    const double root=Ramp(.36,.89,gap);
    const double head=Ramp(1.55,2.3,s.Stage)*Ramp(5.,12.,a.Along);
    const double weather=.82+.18*f.Noise(x,y,1.85,18712);
    const double mm=weather*head*root*shoulder*(turn*(-134.*front+85.*rear)-16.*front);
    const double lower=std::min(.115,.65*(a.Bed-s.Stage-.13));
    if (lower<=0. || ceiling<=a.Bed) return 0;
    const auto limit=std::min(.09,.86*(ceiling-a.Bed));
    return int(std::clamp(mm,-1000.*lower,1000.*limit));
}
}

// The caller retains the signed pre-tail course, then captures the
// post-tail stock nodes once. Clearance is the conservative distance
// to the closest protected footprint, capped at 1 m. Include stock,
// shingle, roots, infrastructure, crossings and all other established
// contacts, including supports whose centres lie outside the patch.
// A missing result means incomplete coverage, invalidating the plan.
// Resolve clearance(grant,i,j) against the frozen survey. At commit
// require Resolve against all Before values and rebuild the unified
// floor, collider and rendering together. Never edit a live island.
template<class Clearance>
inline std::optional<Relief> Stage(const Key& grant,int version,const World& w,
    const Coast::Rill& r,const Coast::Discharge& q,std::span<const Sample> nodes,const Clearance& clearance)
{
    if (!grant.Fresh || !grant.Surveyed || !grant.Lifetime || !grant.Contacts || grant.Surface!=Revision ||
        grant.Source!=w.Producer || grant.Digest!=w.Digest ||
        nodes.size()!=(w.Field.Seed==204?61809u:65425u) || !Detail::Accept(w,version,r,q)) return {};
    constexpr int stride=1281,rows=353;
    std::vector<int> index(stride*rows,-1);
    std::vector<int> mm(nodes.size());
    std::vector<double> bend(r.Count);
    Coast::U32 curve=0;
    for (int k=0;k<r.Count;++k)
    {
        const auto& a=r.Path[k];
        if (k && !(a.Along>r.Path[k-1].Along)) return {};
        for (double v:{a.X,a.Y,a.Z,a.Along,r.Width[k],r.Apron[k],r.Turn[k],r.Stone[k]})
        {
            if (!(std::abs(v)<1024.)) return {};
            curve=Coast::Scramble(curve^Coast::U32(int(std::round(v*10000.))));
        }
        double weight=0.;
        for (int j=std::max(k-5,0);j<=std::min(r.Count-1,k+4);++j)
        {
            const double d=r.Path[j].Along-r.Path[k].Along+1.15;
            const double gain=1.-Coast::Ramp(0.,6.,std::abs(d));
            weight+=gain;
            bend[k]+=gain*r.Turn[j];
        }
        bend[k]/=weight;
    }
    // The fitted course and the stock grid have distinct witnesses.
    // Compare the former at 0.1 mm and the latter at 1 mm. Neither
    // replaces the lifetime/occupancy key or exact Before check.
    if (curve!=(w.Field.Seed==204?0x4ee76db8u:0x46d4be0fu)) return {};
    const auto slot=[](int i,int j){return (j+384)*stride+i+512;};
    Coast::U32 stock=0;
    for (int k=0;k<int(nodes.size());++k)
    {
        const auto& a=nodes[k];
        if (a.I< -512 || a.I>768 || a.J< -384 || a.J> -32 || !(std::abs(a.Bed)<128. &&
            a.Depth>=-.131 && a.Depth<=.65 && a.Wet>=0. && a.Wet<=1. && a.Along>=0. &&
            a.Along<=512. && std::abs(a.Cross)<8.)) return {};
        auto& n=index[slot(a.I,a.J)];
        if (n!=-1) return {};
        n=k;
        const auto hash=[](double m){return Coast::U32(int(std::round(1000.*m)));};
        auto h=Coast::Scramble(Coast::U32(slot(a.I,a.J))^hash(a.Bed));
        for (double v:{a.Depth,a.Wet,a.Along,a.Cross}) h=Coast::Scramble(h^hash(v));
        stock+=h;
    }
    if (stock!=(w.Field.Seed==204?0x38721f6cu:0x2fe16ad7u)) return {};
    const auto at=[&](int i,int j){
        return i< -512 || i>768 || j< -384 || j> -32 ? -1:index[slot(i,j)];
    };
    constexpr int dx[]={1,0,-1,-1,0,1,1},dy[]={0,1,1,0,-1,-1,0};
    for (int k=0;k<int(nodes.size());++k)
    {
        const auto& a=nodes[k];
        if (a.Bed<1.8 || a.Depth>-.13 || a.Wet>0. || (a.I%16==0 && a.J%16==0) ||
            a.Along<=5. || a.Along>=r.Path[r.Count-1].Along-10.) continue;
        const auto b=std::lower_bound(r.Path.begin(),r.Path.begin()+r.Count,a.Along,
            [](const auto& p,double s){return p.Along<s;});
        const int n=int(b-r.Path.begin());
        if (!n || n>=r.Count) return {};
        const double t=(a.Along-r.Path[n-1].Along)/(b->Along-r.Path[n-1].Along);
        const auto mix=[&](const auto& v){return Coast::Mix(v[n-1],v[n],t);};
        const double width=mix(r.Width),off=std::abs(a.Cross)-width;
        if (off<=.47 || off>=2.97) continue;
        const auto gap=clearance(grant,a.I,a.J);
        if (!gap || !(*gap>=0. && *gap<=1.)) return {};
        if (*gap<=.36) continue;
        bool dry=true;
        for (int d=0;d<6;++d)
        {
            const int u=at(a.I+dx[d],a.J+dy[d]);
            if (u<0 || nodes[u].Depth>=0. || nodes[u].Wet>0.) {dry=false;break;}
        }
        if (!dry) continue;
        const Detail::Section s{width,mix(r.Stone),mix(bend),Coast::Mix(r.Path[n-1].Z,b->Z,t)};
        const auto floor=w.At(.25*a.I,.25*a.J);
        if (!floor) return {};
        mm[k]=Detail::Shift(w.Field,a,s,*gap,floor->ElevationM);
    }

    const auto z=[&](int k){return nodes[k].Bed+.001*mm[k];};
    // Recheck only affected one-rings. An unsafe face or blocked
    // downhill exit withdraws its contributors together. The initial
    // order is canonical. Each withdrawal can enqueue at most 7 slots
    // and no slot can be scheduled twice at once.
    std::vector<int> work;
    work.reserve(nodes.size());
    std::vector<unsigned char> queued(nodes.size());
    const auto schedule=[&](int k){
        if (k>=0 && !queued[k]) {queued[k]=1;work.push_back(k);}
    };
    const auto ring=[&](int k){
        schedule(k);
        const auto& a=nodes[k];
        for (int d=0;d<6;++d) schedule(at(a.I+dx[d],a.J+dy[d]));
    };
    for (int k:index) if (k>=0 && mm[k]) ring(k);
    const auto withdraw=[&](int k){
        if (k>=0 && mm[k]) {mm[k]=0;ring(k);}
    };
    while (!work.empty())
    {
        const int k=work.back();
        work.pop_back();
        queued[k]=0;
        const auto& a=nodes[k];
        bool changed=mm[k]!=0,now=false;
        int adj[6];
        for (int d=0;d<6;++d)
        {
            const int u=adj[d]=at(a.I+dx[d],a.J+dy[d]);
            if (u<0) continue;
            changed|=mm[u]!=0;
            now|=z(u)<z(k)-.00002;
        }
        if (!changed) continue;
        if (!now)
        {
            withdraw(k);
            for (int u:adj) withdraw(u);
            continue;
        }
        for (int d:{0,3})
        {
            const int i=adj[d],j=adj[d+1];
            if (i<0 || j<0 || !(mm[k] || mm[i] || mm[j])) continue;
            // 0.62 grade on the full triangle, before and after.
            if (std::hypot(z(i)-z(k),z(j)-z(k))>.155 ||
                std::hypot(nodes[i].Bed-a.Bed,nodes[j].Bed-a.Bed)>.155)
            {
                withdraw(k);withdraw(i);withdraw(j);
            }
        }
    }
    Relief out;
    out.Grant=grant;
    out.Changes.reserve(nodes.size()-std::count(mm.begin(),mm.end(),0));
    for (int n:index)
    {
        if (n<0 || !mm[n]) continue;
        const auto& a=nodes[n];
        out.Changes.push_back({a.I,a.J,a.Bed,z(n)});
        out.Fingerprint+=Coast::Scramble(Coast::Scramble(Coast::U32(slot(a.I,a.J)))^Coast::U32(mm[n]));
    }
    if (out.Changes.empty()) return {};
    return out;
}
}
#if defined(_MSC_VER)
#pragma float_control(pop)
#endif
