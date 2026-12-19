#pragma once
#include "DryContact.h"
#include "../Arbor/Wetland.h"
#include "../../CoastRill.h"

namespace Verdant::Biosphere::Woodland::FreshBank
{
// Only the existing inland 25 cm fitted surface is supported. The host
// supplies nodes from the same completed job and edit lifetime, in metres.
// Lower and Upper are signed depth extrema across the admitted weather.
// Missing, tidal, unfitted or unconfirmed nodes have no value.
struct Node
{
    double Z,Lower,Upper,Gravel,Wet;
    bool Valid() const
    {
        return std::isfinite(Z+Lower+Upper) && Lower<=Upper && Gravel>=0. && Gravel<=1. &&
            Wet>=0. && Wet<=1. && Z+Lower>.69;
    }
};

struct Sample
{
    Node Ground;
    double East,North;
};
inline constexpr double Pitch=.25;
template<class Read>
std::optional<Sample> At(const Read& read,double x,double y)
{
    if (!(std::abs(x)<511. && std::abs(y)<511.)) return {};
    const auto f=Coast::RillFace(x/Pitch,y/Pitch);
    const auto a=read(f.X,f.Y),b=read(f.X+f.Step,f.Y),c=read(f.X,f.Y+f.Step);
    if (!a || !b || !c || !a->Valid() || !b->Valid() || !c->Valid()) return {};
    const auto val=[&](double Node::*m){return f.At((*a).*m,(*b).*m,(*c).*m);};
    return Sample{{val(&Node::Z),val(&Node::Lower),val(&Node::Upper),val(&Node::Gravel),val(&Node::Wet)},
                  (b->Z-a->Z)*f.Step/Pitch,(c->Z-a->Z)*f.Step/Pitch};
}

// Clip the square around the projected root to the actual x, y and x+y
// triangle edges. Both relief and maximum depth are affine on each face.
// A 21.28 cm half-width intersects at most two grid lines in either axis.
template<class Read>
std::optional<Fit> Seat(const Read& read,double x,double y,const Arbor::Wetland::Profile& art,double size)
{
    if (!(size>=art.MinScale && size<=art.MaxScale)) return {};
    const double r=art.RootM*size;
    if (!(r>0. && r<Pitch)) return {};
    const auto p=At(read,x,y);
    if (!p || p->Ground.Z<1.25 || std::hypot(p->East,p->North)>art.MaxGrade) return {};
    double high=0.;
    const auto seated=[&](double u,double v){
        const auto point=At(read,u,v);
        if (!point || !(point->Ground.Upper<-.0005)) return false;
        const double gap=std::abs(point->Ground.Z-p->Ground.Z-(u-x)*p->East-(v-y)*p->North);
        high=std::max(gap,high);
        return gap<=size*art.ReliefM;
    };
    const double l=x-r,h=x+r,b=y-r,t=y+r;
    const auto line=[](double v){return Pitch*std::ceil(v/Pitch);};
    for (double u=line(l);u<=h;u+=Pitch)
        for (double v=line(b);v<=t;v+=Pitch)
            if (!seated(u,v)) return {};
    for (double u:{l,h})
    {
        if (!seated(u,b) || !seated(u,t)) return {};
        for (double v=line(b);v<=t;v+=Pitch) if (!seated(u,v)) return {};
        for (double q=line(u+b);q<=u+t;q+=Pitch) if (!seated(u,q-u)) return {};
    }
    for (double v:{b,t})
    {
        for (double u=line(l);u<=h;u+=Pitch) if (!seated(u,v)) return {};
        for (double q=line(l+v);q<=h+v;q+=Pitch) if (!seated(q-v,v)) return {};
    }
    return Fit{p->Ground.Z,p->East,p->North,high};
}

// Centre on the signed fitted route, every 2 m from headwater. Only
// schedule stations with a verified non-tidal channel and normal supply.
struct Station
{
    unsigned Index;
    double X,Y,ForwardX,ForwardY,HalfM;
};
struct Proposal
{
    Bud Plant;
    Fit Plane;
    double WitnessX,WitnessY,AboveM,Gravel,Wet;
};
struct Group
{
    std::array<Proposal,6> Rows{};
    unsigned Count{};
};

// Pure, independently scheduled station. Earlier coverage is supplied by
// the owner, including actual stones, flood and ford sightline exclusions.
// Missing field or coverage at a site never means open ground.
template<class Read,class Clear>
std::optional<Group> Propose(const Canopy& canopy,const World& w,const Station& s,
                             const Read& read,const Clear& clear)
{
    if (!canopy.Current(w) || s.Index>=512 || !(s.HalfM>0. && s.HalfM<=Coast::Rill::MaxWidth &&
        std::abs(std::hypot(s.ForwardX,s.ForwardY)-1.)<1.e-5)) return {};
    const auto center=At(read,s.X,s.Y);
    if (!center || center->Ground.Lower<.04) return {};
    const double level=center->Ground.Z+center->Ground.Lower;
    if (level<1.25) return {};
    Group out;
    for (int side:{-1,1})
    {
        const auto draw=[&](int k){return Coast::Unit(w.Field.Seed,int(s.Index),side,21900+k);};
        const double nearX=s.X-side*s.ForwardY*s.HalfM,nearY=s.Y+side*s.ForwardX*s.HalfM;
        const double patch=w.Field.Noise(nearX,nearY,5.6,21980);
        const double bend=w.Field.Noise(nearX,nearY,15.3,21981);
        if (draw(0)>Unit(.68+.47*patch+.27*bend)) continue;
        const double toe=.22+.47*draw(1),vigor=draw(2);
        for (unsigned k=0;k<3;++k)
        {
            const int key=10+int(k)*10;
            const double u=(double(k)-1.)*.74+.61*(draw(key)-.5);
            const double v=side*(toe+.36*(draw(key+1)-.5)+(k==2 ? 1.36 : k==1 ? .61 : 0.));
            const double x=std::round(1000.*(nearX+u*s.ForwardX-v*s.ForwardY))*.001;
            const double y=std::round(1000.*(nearY+u*s.ForwardY+v*s.ForwardX))*.001;
            const auto site=w.At(x,y);
            const auto floor=canopy.At(w,x,y);
            const auto p=At(read,x,y);
            if (!site || !floor || !p || !Usable(*site) || site->CoastM<8. || floor->Sun<.27 ||
                p->Ground.Upper>=-.0005 || p->Ground.Gravel>.86 || site->Bedrock>.79) continue;
            const double rise=p->Ground.Z-level;
            if (rise<.008 || rise>.72) continue;
            const double damp=Unit(.33*site->Moisture+.54*(1.-Coast::Ramp(.055,.52,rise))+
                                   .26*p->Ground.Wet-.22*floor->Drainage);
            const double cover=Unit(.48+.38*site->Soil+.21*bend+.28*patch-.62*p->Ground.Gravel);
            if (damp<.18 || draw(key+2)>cover) continue;
            const double pick=.7*draw(3)+.3*draw(key+3);
            const unsigned code=damp>.51 && rise<.21 && p->Ground.Gravel<.53 && floor->Sun>.58 && pick<.46 ?
                432u : damp>.42 && rise<.32 && pick<.64 ? 431u : rise>.26 && floor->Sun>.50 ? 434u : 433u;
            const auto& art=*Arbor::Wetland::Find(code);
            const double size=std::round(1000.*(.84+.28*(.56*vigor+.44*draw(key+4))))*.001;
            const double r=art.TiltedRadiusM*size;
            if (std::hypot(x,y)<7.+r || (x>=-r && x<=68.+r && std::abs(y)<3.55+r)) continue;
            const auto known=clear(x,y,r);
            if (!known || !*known) continue;
            const auto fit=Seat(read,x,y,art,size);
            if (!fit) continue;
            const std::uint64_t section=(std::uint64_t(w.Field.Seed)<<32)|0xb4000000ull|(s.Index<<4);
            const auto id=section|(side==1 ? 8u : 4u)|k;
            const Bud plant{id,section,code,art.StemClass,x,y,std::round(360000.*draw(key+5))*.001,
                size,r,size*art.RootM,art.MaxGrade,size*art.ReliefM};
            out.Rows[out.Count++]={plant,*fit,s.X,s.Y,rise,p->Ground.Gravel,p->Ground.Wet};
        }
    }
    return out;
}

// Global stable priority including potential rivals across station and
// tile boundaries. Check all neighbours within 2 m, including losers.
// A later host veto leaves a gap and never triggers another roll.
inline bool Loses(const Bud& a,const Bud& b)
{
    const auto rank=[](const Bud& p){return Coast::Scramble(unsigned(p.Id)^unsigned(p.Id>>32)^21979u);};
    if (a.Id==b.Id) return false;
    const double r=a.RadiusM+b.RadiusM+.06,x=a.X-b.X,y=a.Y-b.Y;
    return x*x+y*y<r*r && (rank(b)>rank(a) || (rank(b)==rank(a) && b.Id<a.Id));
}
}
