#pragma once
#include "SpursStudy.h"

namespace Terra::Valley::Till
{
inline constexpr Coast::U32 Producer=0x5453010bu,Signature=0x9d70615fu;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return version==Recipe && f.Seed==204 && f.Radius==Half && f.Relief==84. &&
        producer==Producer && digest==Signature;
}

inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                            const Coast::Rill& r,const Coast::Discharge& q)
{
    if (!Matches(f,version,w.Producer,w.Digest)) return {};
    return Crags::Check::Aligned(Signature,f,version,w,r,q);
}

namespace RF=Crags::Rockfall;
namespace Drift
{
// The steepest outgoing path can cut across a face, not just follow
// one of its edges. Check each right angle and each pair of 45-degree
// sectors against worst-case neighbour lowering, in integer centimetres.
inline bool Supported(const World& w,const RF::Land& land,int k,int cm)
{
    constexpr int limit=248*248;
    const auto drop=[&](int d){return w.Nodes[k].Cm+cm-w.Nodes[k+d].Cm+land[k+d].Loss;};
    for(int sign:{1,-1})
    {
        const int x=std::max(0,drop(sign)),y=std::max(0,drop(sign*Width));
        if (x*x+y*y>limit) return false;
        const int diagonal=drop(sign*(Width-1));
        if (diagonal<=0) continue;
        if (diagonal*diagonal>2*limit) return false;
        for(int edge:{drop(-sign),y})
        {
            // The downhill gradient lies strictly inside this sector
            // only when the perpendicular component is in (0,edge).
            const int side=diagonal-edge;
            if (side>0 && side<edge && edge*edge+side*side>limit) return false;
        }
    }
    return true;
}

inline void Settle(const World& w,RF::Land& land)
{
    for (int k=0;k<Count;++k)
    {
        auto& s=land[k];
        if (!s.Space || Supported(w,land,k,s.Space)) continue;
        int lo=0,hi=s.Space;
        while (hi>lo+1)
        {
            const int mid=(lo+hi)/2;
            if (Supported(w,land,k,mid)) lo=mid;
            else hi=mid;
        }
        s.Space=lo;
    }
    RF::Carry(w,land);
}

// Every breakpoint of a short parcel path is an X, Y or X+Y grid
// crossing. Offsets up to two cells give denominators of 1,2,3,4.
// Twelfths include every breakpoint. Each face is linear in between.
template<class Height>
inline bool Descends(const Height& height,int from,int dx,int dy)
{
    if (dx<1 || dx>2 || dy< -2 || dy>2) return false;
    const auto at=[&](int t)
    {
        const int u=dx*t,v=24+dy*t;
        const int k=from+u/12+(v/12-2)*Width;
        const int i=u%12,j=v%12;
        return std::abs(12-i-j)*height(i+j>12?k+1+Width:k)+
            std::min(i,12-j)*height(k+1)+std::min(j,12-i)*height(k+Width);
    };
    int previous=at(0);
    for (int t=1;t<=12;++t)
    {
        const int current=at(t);
        if (current>=previous) return false;
        previous=current;
    }
    return true;
}

inline bool Outwash(const World& w,RF::Land& land)
{
    using Coast::Ramp;
    const auto& f=w.Field;
    // Redistribute fine till along the abandoned side channel. Keep its
    // centre mobile through the swales and let its shoulders accrete on
    // alternate sides. The spring, living floodplain and landing stay out.
    const auto point=[](int x,int y){return Index(128+x/4,128+y/4);};
    const auto height=[&](int k){return w.Nodes[k].Cm+land[k].Deposit-land[k].Removed;};
    const auto room=[&](int k){
        const auto& a=w.Nodes[k];
        return a.Cm>440 && a.ChannelM>27. && a.CoastM>26. &&
            std::hypot(X(k),Y(k))>5. && land[k].Locked;};
    const auto safe=[&](int k)
    {
        int drop=0;
        for (int d:RF::Edges) drop=std::max(drop,height(k)-height(k+d));
        if (drop<=0) return false;
        for(int right:{k,k+1,k-1,k+Width,k-Width,k+Width-1,k+1-Width})
        for(int sign:{1,-1})
        {
            const auto h=height(right);
            const int i=height(right+sign)-h,j=height(right+sign*Width)-h;
            const int limit=std::abs(Y(right))<=4 ? 95:170;
            if (i*i+j*j>limit*limit) return false;
        }
        return true;
    };
    for(int x=-8;x<=56;x+=4)
    {
        const double bend=f.Noise(x,0.,19.,17602);
        const double axis=-1.6+6.7*bend+2.8*f.Noise(x,0.,10.,17603);
        const double side=f.Noise(x,0.,12.,17604);
        const double narrow=Ramp(-.59,.54,f.Noise(x,0.,16.,17605));
        for(int y=-8;y<=8;y+=4)
        {
            const int from=point(x,y);
            const auto& a=w.Nodes[from];
            if (!room(from) || land[from].Deposit) continue;
            const double u=y-axis;
            const double head=1.-Ramp(.6,5.1+2.3*narrow,std::abs(u));
            const double stream=Ramp(4.,9.,std::log2(double(a.AreaM2)));
            const double loose=.71+.45*stream+.31*a.Soil;
            const int budget=int(std::round(head*loose*(16.+21.*narrow)));
            if (budget<=0) continue;
            const int bank=(std::abs(u)<1.9?side:u)>0.?1:-1;
            int remaining=budget;
            for(int reach:{1,2})
            for(int offset:{1,2})
            {
                if (remaining<=0) continue;
                const int row=y+4*bank*offset;
                if (std::abs(row)>12 || x+4*reach>64) continue;
                const int to=point(x+4*reach,row);
                if (!room(to) || land[to].Removed) continue;
                // Check the floor at the instant of transport. A new bar
                // may block this run, so recheck before every later move.
                if (!Descends(height,from,reach,offset*bank)) continue;
                const int fall=height(from)-height(to);
                // Limit each transfer to the remaining local fall.
                int step=std::min({remaining,35-land[to].Deposit,(fall-1)/2});
                auto& src=land[from];
                auto& dst=land[to];
                while (step>0)
                {
                    src.Removed+=step;
                    dst.Deposit+=step;
                    bool downhill=safe(from) && safe(to);
                    if (downhill)
                    {
                        for(int d:RF::Edges)
                        {
                            const int k=to+d;
                            bool lower=false;
                            for (int n:RF::Edges) lower|=height(k+n)<height(k);
                            if (!lower) {downhill=false;break;}
                        }
                    }
                    if (downhill) {remaining-=step;break;}
                    src.Removed-=step;
                    dst.Deposit-=step;
                    step/=2;
                }
            }
        }
    }
    int count=0;
    for (int x=-8;x<=64;x+=Step)
    for (int y=-12;y<=12;y+=Step)
    {
        auto& s=land[point(x,y)];
        if (s.Removed || s.Deposit) {s.Locked=false;++count;}
    }
    return count>=12;
}
}

inline World Generate(const Coast::Field& f)
{
    if (f.Seed!=204 || f.Relief!=84. || f.Radius!=Half) return {};
    auto w=Drumlins::Generate(f);
    if (!w.Valid() || w.Producer!=Drumlins::Producer || w.Digest!=0x845b1ddbu) return {};
    RF::Land land(Count);
    RF::Reserve(w,land);
    if (!Spurs::Ice::Carve(w,land)) return {};
    land.assign(Count,{});
    RF::Reserve(w,land);
    RF::Draws(w,land);
    RF::Weather(w,land);
    Drift::Settle(w,land);
    if (!Drift::Outwash(w,land) || !RF::Rebuild(w,land) || w.Digest!=Signature) return {};
    w.Producer=Producer;
    return w;
}
}
