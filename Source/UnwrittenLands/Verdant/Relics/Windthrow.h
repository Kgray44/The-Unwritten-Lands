#pragma once
#include "Contact.h"
#include "../Arbor/Blowdown.h"

namespace Verdant::Relics
{
namespace Art=Arbor::Blowdown;
inline constexpr unsigned Uprooted=451,Hollow=452,Arch=453,Undercut=454;
inline constexpr unsigned Revision=1;
static_assert(Art::SupportX==6. && Art::KeelDepth==.03 && Art::KeelHalfWidth==.035);

struct Seat
{
    Frame Pose;
    Fit Ground;
    std::array<Patch,18> Holds{};
    unsigned Count=0;
    bool operator==(const Seat&) const=default;

    // Test every component against the same borrowed V3 rights. The
    // closed Z interval covers the whole tilted band at every LOD.
    template<class Clear>
    bool Sweep(const Clear& clear) const
    {
        if (!Count || Count>Holds.size()) return false;
        for (unsigned k=0;k<Count;++k)
        {
            const auto& p=Holds[k];
            if (!(p.LowM<p.HighM) || !ClearBand(p,[&](double x,double y,double r){
                return clear(x,y,r,p.LowM,p.HighM);
            })) return false;
        }
        return true;
    }

    template<class Clear>
    bool ClearAll(const Clear& clear) const
    {
        for (unsigned k=0;k<Count;++k)
            if (!ClearBand(Holds[k],clear)) return false;
        return Count!=0;
    }
};

// Fit through lip and transform each section. All patches must clear the
// same unmodified surface and the same immutable reservation snapshot.
template<class Clear>
std::optional<Seat> Survey(const World& w,unsigned code,double x,double y,
                           double dx,double dy,const Clear& clear)
{
    const auto* art=Art::Find(code);
    if (!art) return {};
    constexpr auto l=Art::LaneAtLip;
    const Patch lane{x,y,dx,dy,-l.X0,l.X1,l.Y1};
    const auto lip=Support(w,lane,Art::MaxGrade,Art::MaxResidual);
    if (!lip || !ClearBand(lane,clear)) return {};
    Frame pose=Tangent({x,y,lip->Z},dx,dy,*lip);
    pose.Origin=pose.At(-art->Mouth.X,-art->Mouth.Y);
    Seat seat{pose,*lip};
    seat.Holds[seat.Count++]=lane;
    // The lip corridor is shorter than one metre in plan. Pad both
    // elevation limits by the worst permitted slope and residual.
    seat.Holds[0].LowM=lip->Z+l.Z0-Art::MaxGrade-Art::MaxResidual;
    seat.Holds[0].HighM=lip->Z+l.Z1+Art::MaxGrade+Art::MaxResidual;
    const auto include=[&](Art::Band b)
    {
        double bottom=pose.Origin.Z+10.,top=pose.Origin.Z-10.;
        double lo=10.,hi=-10.,start=10.,end=-10.;
        for (double a:{b.X0,b.X1})
        for (double side:{b.Y0,b.Y1})
        for (double c:{b.Z0,b.Z1})
        {
            const auto p=pose.At(a,side,c);
            bottom=std::min(bottom,p.Z);
            top=std::max(top,p.Z);
            const double d=(p.X-x)*dx+(p.Y-y)*dy;
            const double lateral=(p.Y-y)*dx-(p.X-x)*dy;
            start=std::min(start,d);
            end=std::max(end,d);
            lo=std::min(lo,lateral);
            hi=std::max(hi,lateral);
        }
        const Patch hold{x,y,dx,dy,.005-start,end+.005,.5*(hi-lo)+.005,.5*(hi+lo),bottom-.005,top+.005};
        if (seat.Count>=seat.Holds.size() || !ClearBand(hold,clear)) return false;
        const auto g=Support(w,hold,Art::MaxGrade,Art::MaxResidual);
        if (!g) return false;
        seat.Ground.Residual=std::max(seat.Ground.Residual,g->Residual);
        seat.Holds[seat.Count++]=hold;
        return true;
    };
    for (const auto& band:art->Bands) if (!include(band)) return {};
    for (const auto& pad:art->Feet)
    {
        const double r=pad.Radius;
        if (!include({pad.X-r,pad.X+r,pad.Y-r,pad.Y+r,art->Bounds.Z0,0.})) return {};
    }
    if (art->Keel && !include({0.,Art::SupportX,-Art::SupportHalfWidth,Art::SupportHalfWidth,
                               -Art::KeelDepth,0.})) return {};
    return seat;
}

struct Soil
{
    Point Centre;
    double RadiusM,Disturbance;
    bool operator==(const Soil&) const=default;
};

struct Warren
{
    std::uint64_t Id,TreeId;
    std::uint32_t Key;
    unsigned Code;
    Seat Bed;
    std::array<Soil,3> Spoil;
    bool operator==(const Warren&) const=default;
};

// Wilds owns Mouth and the feeding lane. Never excavate the floor or fold
// a living tree into the rear stump. Clear must include the parent tree.
template<class Mouth,class Clear>
std::optional<Warren> Entrance(const World& w,const Canopy& trees,std::size_t parent,
                                const Mouth& m,const Clear& clear,unsigned code=Undercut)
{
    const auto tree=trees.Parent(parent);
    if (!trees.Current(w) || !tree || !m.Id || tree->Id!=m.TreeId ||
        !(std::abs(std::hypot(m.OutX,m.OutY)-1.)<1.e-9)) return {};
    // Wilds may shift a registered lip up to 1.40 m along the same
    // surveyed lane. Use the revised canonical Mouth, never move it here.
    const double range=std::hypot(tree->X-m.X,tree->Y-m.Y);
    if (!(range>=1.1 && range<=3.25)) return {};
    if (code!=Arch && code!=Undercut) return {};
    const auto bed=Survey(w,code,m.X,m.Y,-m.OutX,-m.OutY,clear);
    if (!bed || !Terra::Woodland::Mouth(w,m.X,m.Y,m.Z,m.OutX,m.OutY,true)) return {};
    Warren result{m.Id,m.TreeId,m.Key,code,*bed,{}};
    // Side fans only, keeping the walking surface and throat intact.
    for (int i=0;i<3;++i)
    {
        const auto q=bed->Pose.At(i==2 ? -.49 : -.23,i==1 ? -.47 : .43);
        const auto s=w.At(q.X,q.Y);
        if (!s || !Woods::Usable(*s) || clear(q.X,q.Y,i==2 ? .105 : .14)!=true) return {};
        result.Spoil[i]={{q.X,q.Y,s->ElevationM},i==2 ? .105 : .14,i==2 ? .41 : .84};
    }
    return result;
}

enum class Phase { Fresh,Weathered,Soft,Humus };
struct History
{
    Phase Stage;
    double Storm,Decay,Opening,Recruitment,Fern,Moss,Fungi;
    bool operator==(const History&) const=default;
};

struct Contact
{
    Point Floor;
    double RadiusM,ClearanceM;
    bool operator==(const Contact&) const=default;
};

struct Shelter
{
    Point Lip,Inside,Out;
    double WidthM,HeightM,DepthM;
    bool operator==(const Shelter&) const=default;
};

struct Event
{
    // Full key is Core world + recipe + Revision + producer/digest + Id.
    // The snapshot and caller's rights token expire on rebuild or edit.
    std::uint64_t Id,Neighbour,Snapshot,Token;
    unsigned Producer,Digest,Code;
    Seat Bed;
    History Past;
    std::array<Contact,11> Keel;
    Shelter Refuge;
    std::optional<Soil> RootPit; // Terra proposal only, requires re-seat if cut
    bool operator==(const Event&) const=default;
};

inline bool Current(const World& w,const Canopy& trees,std::uint64_t token,const Event& e)
{
    return token && e.Token==token && trees.Current(w) && e.Snapshot==trees.Snapshot() &&
        e.Producer==w.Producer && e.Digest==w.Digest;
}

// A bounded fan in a disturbed stand, never remove the live parent.
// Regional fields are long-term proxies until V5 admission, not live wind.
// Use all parents in immutable order for V3 arbitration, never view distance.
inline constexpr unsigned Bearings=12;
enum class Sector { Interior,Edge };

template<class Clear>
std::optional<Event> Windthrow(const World& w,const Canopy& trees,std::uint64_t token,
                              std::size_t parent,const Clear& clear,unsigned attempt=0,
                              Sector sector=Sector::Interior)
{
    if (attempt>=Bearings || !token || !trees.Current(w)) return {};
    const auto p=trees.Parent(parent);
    if (!p || p->Form==201 || p->Form==301) return {};
    const auto salt=Coast::Scramble(w.Field.Seed^w.Producer^w.Digest^0x726c6301u);
    const int i=int(p->Id&65535u),j=int((p->Id>>16)&65535u);
    auto draw=[&](int n){return Coast::Unit(salt,i,j,28100+n);};
    const Coast::Field field{salt,w.Field.Radius,w.Field.Relief};
    const double swath=field.Noise(p->X,p->Y,54.,28140);
    const double storm=Coast::Ramp(.08,.65,swath+.34*field.Noise(p->X,p->Y,16.,28141));
    const bool edge=sector==Sector::Edge;
    if (draw(0)>(edge ? .35 : .12)+.46*storm) return {};
    // Offset rotates through open edges rather than pushing straight
    // through a surviving parent. The slot stays in the persistent key.
    const double gust=1.23*field.Noise(p->X,p->Y,78.,28142)+(draw(1)-.5)*(3.6-2.8*storm);
    const double bearing=6.283185307179586*draw(2)+2.399963229728653*attempt;
    // At an exposed boundary, look from the crown rim into a clearing.
    // Reject throws against strong storm direction. Gentler terrain-led
    // falls can lie on either side of the regional wind.
    if (edge && storm>.55 && std::cos(gust-bearing)<.1) return {};
    const double angle=edge ? bearing+.37*std::sin(gust-bearing) : gust;
    const double dx=std::cos(angle),dy=std::sin(angle);
    const double crown=Arbor::Stand::Find(p->Form)->CrownM*p->Scale;
    const double offset=edge ? crown+1.15+4.6*draw(30+int(attempt)) : 3.8+7.2*draw(10+int(attempt));
    const double x=p->X+offset*std::cos(bearing),y=p->Y+offset*std::sin(bearing);
    if (clear(x,y,.24)!=true) return {};
    const auto s=w.At(x,y);
    if (!s || !Woods::Usable(*s) || s->Soil<.25 || s->Bedrock>.72 ||
        s->Moisture>.86 || s->NormalZ<.974 || s->ChannelM<16. || s->CoastM<9.) return {};

    const auto f=trees.At(w,x,y);
    if (!f) return {};
    using Woods::Unit;
    const double age=Unit(.43+.43*field.Noise(x,y,36.,28143)+.55*(draw(4)-.5)+.18*f->Duff);
    const double decay=Unit(age*(.69+.68*s->Moisture+.27*f->Shade)+.12*f->Breakage);
    const bool spruce=p->Form/100==1;
    // The mature cavity is a later decay feature. Keep deciduous
    // windfall local to maple stands even beside birch pioneers.
    if (!spruce && (decay<.33 || (p->Form==302 && f->Maple<.03))) return {};
    const auto seat=Survey(w,spruce ? Uprooted : Hollow,x,y,dx,dy,clear);
    if (!seat) return {};
    const double opening=(1.-f->Shade)*(.98-.53*decay);
    const double nurse=Unit(.19+.76*s->Moisture+.38*f->Shade-.25*f->Drainage);
    const double succession=4.*decay*(1.-decay);
    const History history{decay<.22 ? Phase::Fresh : decay<.47 ? Phase::Weathered :
                          decay<.78 ? Phase::Soft : Phase::Humus,
        storm,decay,opening,Unit(s->Soil*opening*succession+.24*f->Regrowth),
        Unit(nurse*(.34+.66*succession)*s->Soil),Unit(nurse*decay+.28*f->Moss),
        Unit(nurse*succession*Coast::Ramp(.15,.6,decay))};
    const auto id=(std::uint64_t(w.Digest)<<32)|(edge ? 0x63000000u : 0x60000000u)|(attempt<<20)|(unsigned(j)<<10)|unsigned(i);
    Event e{id,p->Id,trees.Snapshot(),token,w.Producer,w.Digest,spruce ? Uprooted : Hollow,
            *seat,history,{},{},{}};
    const auto& pose=seat->Pose;
    if (!Terra::Woodland::Bed(w,pose.Origin.X,pose.Origin.Y,pose.Origin.Z,angle,
                              seat->Ground.East,seat->Ground.North,1.,true)) return {};
    for (int k=0;k<11;++k)
    {
        const double a=.5+.5*k;
        const auto q=pose.At(a,0.,-.03);
        const auto ground=w.At(q.X,q.Y);
        if (!ground || !Woods::Usable(*ground)) return {};
        const double gap=q.Z-ground->ElevationM;
        if (!(gap>=-.050 && gap<=-.011)) return {};
        e.Keel[k]={{q.X,q.Y,ground->ElevationM},.035,gap};
    }
    const Point out{-pose.Forward.X,-pose.Forward.Y,-pose.Forward.Z};
    if (spruce)
    {
        constexpr auto mouth=Art::Find(Uprooted)->Mouth;
        const auto lip=pose.At(mouth.X,mouth.Y);
        e.Refuge={lip,pose.At(mouth.X+.52,mouth.Y),out,.42,.44,.82};
        const auto q=pose.At(-.33,-.48);
        const auto ground=w.At(q.X,q.Y);
        if (!ground) return {};
        e.RootPit=Soil{{q.X,q.Y,ground->ElevationM},.32,.94-.68*decay};
    }
    else e.Refuge={pose.At(0.,0.,Art::BoreZ),pose.At(.45,0.,Art::BoreZ),out,
                   2.*Art::BoreRadius,2.*Art::BoreRadius,Art::BoreDepth};
    return e;
}
}
