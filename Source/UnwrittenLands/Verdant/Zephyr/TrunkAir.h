#pragma once
#include "Blade.h"
#include "LeafFit.h"

namespace Verdant::Zephyr::TrunkAir
{
// Island-local metres. A synchronous borrowing of the existing accepted
// 451, never a collision owner or a new stand lookup. No emitted particles.
inline constexpr std::uint64_t Event=9537249463940356182ull;
inline constexpr std::uint64_t Receipt=0x935b84b7db428fe9ull;
inline double Dot(V a,V b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}

struct Section {V A,B;double Radius;};
// Eight existing 451 chamber supports in zero-based V6 layout order.
// These include vertical and reversed sections. They never drive Shelter.
// Keep the immutable group outside the per-frame borrow.
struct RootPad
{
    static constexpr std::array<unsigned,8> Ordinals{36,37,43,44,50,51,54,55};
    std::array<Section,8> Parts{};
    V Low{},High{};

    template<class Body>
    static constexpr RootPad Read(const Body& body)
    {
        RootPad out;
        for (unsigned i=0;i<Ordinals.size();++i)
        {
            const auto& c=body.Segments[Ordinals[i]];
            out.Parts[i]={{c.A.X,c.A.Y,c.A.Z},{c.B.X,c.B.Y,c.B.Z},c.Radius};
            // Include the entire soft edge, sqrt(1.12) times the radius,
            // and one mm of tolerance. Only zero-weight rays may be culled.
            const double pad=1.06*c.Radius+.001;
            const auto grow=[&](double a,double b,double& low,double& high){
                const double lo=std::min(a,b)-pad,hi=std::max(a,b)+pad;
                low=i ? std::min(low,lo) : lo;
                high=i ? std::max(high,hi) : hi;
            };
            grow(c.A.X,c.B.X,out.Low.X,out.High.X);
            grow(c.A.Y,c.B.Y,out.Low.Y,out.High.Y);
            grow(c.A.Z,c.B.Z,out.Low.Z,out.High.Z);
        }
        return out;
    }

    bool Reached(V p,V d) const
    {
        double entry=0.,exit=3.;
        const auto slab=[&](double origin,double slope,double lo,double hi){
            if (slope==0.) return lo<=origin && origin<=hi;
            const double a=(lo-origin)/slope,b=(hi-origin)/slope;
            entry=std::max(entry,std::min(a,b));
            exit=std::min(exit,std::max(a,b));
            return entry<=exit;
        };
        return slab(p.X,d.X,Low.X,High.X) && slab(p.Y,d.Y,Low.Y,High.Y) && slab(p.Z,d.Z,Low.Z,High.Z);
    }
};
struct Sample
{
    V Origin{},Forward{},Side{},Up{};
    std::array<Section,6> Bole{};
    const RootPad* Roots{};
    V Axes(V v) const {return {Dot(Forward,v),Dot(Side,v),Dot(Up,v)};}

    // Only cross-trunk flow can shelter a point. Find the upwind crossing
    // in the signed trunk frame. Cap above, past either end and downstream.
    double Shelter(V point,V wind) const
    {
        const V p=Axes(point-Origin);
        if (!(p.X> -2. && p.X<8. && std::abs(p.Y)<2. && p.Z>-.2 && p.Z<1.3)) return 0.;
        const double speed=std::hypot(wind.X,wind.Y);
        if (!(speed>.12 && std::isfinite(speed))) return 0.;
        const V d=Axes(V{wind.X,wind.Y,0.}*(1./speed));
        if (std::abs(d.Y)<=.12) return 0.;
        const double run=p.Y/d.Y;
        if (!(run>0. && run<2.)) return 0.;
        const V q=p-d*run;
        double weight=0.;
        for (const auto& s:Bole)
        {
            const double u=std::clamp((q.X-s.A.X)/(s.B.X-s.A.X),0.,1.);
            const V c=s.A+(s.B-s.A)*u;
            const double r=s.Radius;
            const double top=1.-Coast::Ramp(.55,1.7,(q.Z-c.Z)/r);
            const double end=1.-Coast::Ramp(.1,1.,std::abs(q.X-c.X)/r);
            const double lee=1.-Coast::Ramp(1.1,8.,run/r);
            weight=std::max(weight,top*end*lee*Coast::Ramp(-1.8,-.9,(q.Z-c.Z)/r));
        }
        return weight*Coast::Ramp(.12,.9,std::abs(d.Y))*Coast::Ramp(.12,1.25,speed);
    }

    // Direct fine-particle glint only. Compare the positive sun ray with
    // each centre line in the measured proxy, feathering the silhouette.
    // No ambient light, fog density, material or shadow-map writer.
    double Transmission(V point,V toward) const
    {
        const V p=Axes(point-Origin);
        if (!(p.X> -3. && p.X<9. && std::abs(p.Y)<3. && p.Z>-.3 && p.Z<1.3 &&
              toward.Z>0. && std::abs(toward.Squared()-1.)<.001)) return 1.;
        const V d=Axes(toward);
        double loss=0.;
        const auto block=[&](const Section& s)
        {
            const V a=s.A-p,b=s.B-s.A;
            const double along=Dot(b,d);
            const V perpendicular=b-d*along;
            const double n=perpendicular.Squared();
            const double t=n>1.e-10 ? std::clamp(-Dot(a,perpendicular)/n,0.,1.) :
                (along>0. ? 1. : 0.);
            const V v=a+b*t;
            const double ahead=Dot(v,d);
            if (ahead<=0. || ahead>=3.) return;
            const double radius=(v-d*ahead).Squared()/(s.Radius*s.Radius);
            loss=std::max(loss,(1.-Coast::Ramp(.59,1.12,radius))*
                Coast::Ramp(0.,s.Radius,ahead)*(1.-Coast::Ramp(2.3,3.,ahead)));
        };
        for (const auto& s:Bole) block(s);
        if (Roots && loss<1. && Roots->Reached(p,d))
            for (const auto& s:Roots->Parts) block(s);
        return 1.-loss;
    }
};

// Must be borrowed and consumed synchronously within the same host update.
struct Borrow
{
    Sample Shape;
    const void* Owner{};
    std::uint64_t Tick{},Snapshot{},Generation{},SourceEvent{};
    const Sample* For(const void* island,std::uint64_t frame,std::uint64_t stand) const
    {
        return Owner && Owner==island && Tick==frame && Snapshot && Snapshot==stand ? &Shape : nullptr;
    }
};

struct Effect
{
    unsigned Sheltered{},Retained{},ChangedFans{},NegativeY{},PositiveY{};
    double PeakLee{},PeakCling{};
    unsigned Sliding{},Embedded{},Drawn{},Framed{};
    std::uint64_t FirstParent{};
    double NearestM=-1.,FarthestM=-1.;
    // One Advance and Render only. Slots are fixed and never reused
    // between the motion step and submission of this frame's draw list.
    std::array<const Flake*,Pool::Budget> Contacts{};
    void ObserveSlide(const Flake& f)
    {
        if (Sliding<Contacts.size()) Contacts[Sliding++]=&f;
    }
    void ObserveFan(const Flake& f,const std::array<Vertex,Stride>& fan,const Framing& lens,
                    const Sample* shape=nullptr)
    {
        for (unsigned i=0;i<Sliding;++i)
            if (Contacts[i]==&f && f.State==Phase::Air)
            {
                ++Drawn;
                if (lens.Contains(fan))
                {
                    ++Framed;
                    if (!FirstParent) FirstParent=f.Parent;
                    // Measure the drawn vertices after distance and age fades.
                    // Bounds the nearest point from above, not a visibility test.
                    if (shape)
                    {
                        double nearest=100.;
                        for (const auto& vertex:fan)
                        {
                            const auto p=shape->Axes(vertex.Point-shape->Origin);
                            for (const auto& s:shape->Bole)
                                nearest=std::min(nearest,std::sqrt(LeafSlide::Radial(s,p).Squared())-s.Radius);
                        }
                        NearestM=Framed==1 ? nearest : std::min(NearestM,nearest);
                        FarthestM=std::max(FarthestM,nearest);
                    }
                }
                return;
            }
    }
};

struct Motion
{
    const Sample* Site{};
    Effect* Observed{};
    bool CatchLeaves=false;
    bool FitLeaves=false;
    void operator()(Flake& f,Breeze air,double dt) const
    {
        if (Site && f.State!=Phase::Float && f.Type!=Kind::Bee &&
            !(f.Type==Kind::Gnat && f.Lifted) && f.Type!=Kind::Twig)
        {
            const double lee=Site->Shelter(f.P,air.Wind);
            if (Observed && lee>0.)
            {
                ++Observed->Sheltered;
                const double y=Site->Axes(f.P-Site->Origin).Y;
                if (y<0.) ++Observed->NegativeY;
                if (y>0.) ++Observed->PositiveY;
                Observed->PeakLee=std::max(Observed->PeakLee,lee);
            }
            air.Wind=air.Wind*(1.-.44*lee);
            // Keep rain, wetness, thresholds and impact behavior intact.
            // Only slow the loss of already present water on resting litter.
            if (lee>0. && f.State==Phase::Rest && f.Cling>0. && air.Wet>0.)
            {
                const double before=f.Cling;
                const double rain=f.LocalRain>=0. ? f.LocalRain : air.Rain;
                if (rain<.1)
                {
                    f.Cling=before+dt*(1.-air.Wet)*.36*lee*air.Wet;
                    if (Observed)
                    {
                        const double loss=dt*(1.-air.Wet);
                        const double retained=std::max(0.,f.Cling-loss)-std::max(0.,before-loss);
                        if (retained>0.)
                        {
                            ++Observed->Retained;
                            Observed->PeakCling=std::max(Observed->PeakCling,retained);
                        }
                    }
                }
            }
        }
        if (CatchLeaves && Site && f.Parent && f.Type<=Kind::Samara)
        {
            const Flake prior=f;
            Move(f,air,dt);
            const auto result=FitLeaves ? LeafSlide::Fit(*Site,prior,f) : LeafSlide::Deflect(*Site,prior.P,f);
            if (result==LeafSlide::Result::Embedded)
            {
                // Retire an overlapping cosmetic particle, never respawn
                // a replacement or move a parent to make contact work.
                f={};
                if (Observed) ++Observed->Embedded;
            }
            else if (Observed && result==LeafSlide::Result::Slide) Observed->ObserveSlide(f);
        }
        else Move(f,air,dt);
    }

    Sunbeam Filter(const Flake& f,Sunbeam beam) const
    {
        if (Site && beam.Strength>0. && f.State==Phase::Air &&
            (f.Type==Kind::Pollen || f.Type==Kind::Dust || f.Type==Kind::Tuft || f.Type==Kind::Drop))
            beam.Strength*=Site->Transmission(f.P,beam.Toward);
        return beam;
    }
};
}
