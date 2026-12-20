#pragma once
#include "ProvinceUpper.h"

namespace Terra::Province::Passage
{
// Lookup in Core's unmodified 65 x 65 ProvinceTile. The triangle owns
// its cell, even if its right-angle vertex belongs to a different tile.
// Primitive is the SOURCE section ordinal, not a cooked Chaos face ID.
struct Address
{
    int U,V,Primitive;
    std::array<int,3> Nodes;
    bool operator==(const Address&) const=default;
};
inline std::optional<Address> Locate(const Triangle& t)
{
    if ((t.Step!=1 && t.Step!=-1) || t.X< -Half || t.X>Half || t.Y< -Half || t.Y>Half) return {};
    const int second=t.Step<0;
    const int x=t.X+Half-second,y=t.Y+Half-second;
    if (x<0 || y<0 || x>=2*Half || y>=2*Half) return {};
    const int i=x%Span,j=y%Span,row=Span+1;
    const int a=i+j*row+second*(row+1);
    return Address{x/Span-Across/2,y/Span-Across/2,2*(i+j*Span)+second,
                   {a,a+row*t.Step,a+t.Step}};
}

// Obtain from retained collision-ready section inputs. The callback
// verifies the cooked shape, generation, local frame, full presence,
// no replacement/edit and actual Pawn registration before returning.
// Unknown, visual-only or a different LOD returns nullopt.
struct Registered
{
    Upper::Key Source;
    Address Face;
    std::array<float,3> HeightCm; // UE clockwise A,C,B at Face.Nodes
};

inline bool Matches(const Registered& row,Upper::Key k,const Triangle& t)
{
    const auto a=Locate(t);
    return a && row.Source==k && row.Face==*a &&
        row.HeightCm==std::array<float,3>{float(100.*t.A),float(100.*t.C),float(100.*t.B)};
}

// Compile the existing dry interval and an omnidirectional collision
// lookup into one conservative support result for a step or a stop.
// Does not authorize motion. Core still sweeps the body, checks slope,
// obstacles, approach rights and actual contact at each current tick.
template<class Read,class Bound,class Current>
std::optional<Upper::Limit> Check(const Ground& g,Upper::Key k,double ax,double ay,
    double bx,double by,double radius,const Read& read,const Bound& bound,const Current& current)
{
    double peak=0.,loss=0.;
    const auto inspect=[&](Upper::Key key,const Triangle& t)->std::optional<Upper::Envelope>{
        const auto a=Locate(t);
        if (!a) return {};
        const std::optional<Registered> p=read(key,*a);
        if (!p || !Matches(*p,key,t)) return {};
        const auto& h=p->HeightCm;
        const double z=.01*h[0],b=.01*h[2],c=.01*h[1];
        // Barycentric height error is bounded by the three vertices.
        loss=std::max({loss,t.A-z,t.B-b,t.C-c});
        peak=std::max(peak,std::hypot(b-z,c-z));
        return bound(key,t);
    };
    auto q=(ax==bx && ay==by)
        ?Upper::Disc(g,k,ax,ay,radius,inspect,current)
        :Upper::Sweep(g,k,ax,ay,bx,by,radius,inspect,current);
    if (!q || !q->Faces || current(k)!=true) return {};
    q->GapM-=loss+1.e-9;
    q->MaxGrade=std::max(q->MaxGrade,peak);
    return q;
}
}
