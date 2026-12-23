#pragma once
#include "../Biosphere/Woodland.h"
#include "../Arbor/ShedPoints.h"
#include <span>

namespace Verdant::Zephyr
{
// All distances are island-local metres. Only the native adapter touches UObjects.
struct V
{
    double X{},Y{},Z{};
    V operator+(V b) const {return {X+b.X,Y+b.Y,Z+b.Z};}
    V operator-(V b) const {return {X-b.X,Y-b.Y,Z-b.Z};}
    V operator*(double s) const {return {X*s,Y*s,Z*s};}
    double Squared() const {return X*X+Y*Y+Z*Z;}
    V Cross(V b) const {return {Y*b.Z-Z*b.Y,Z*b.X-X*b.Z,X*b.Y-Y*b.X};}
    V Unit() const {return *this*(1./std::sqrt(std::max(1.e-16,Squared())));}
};

struct Surface
{
    double Height{};
    V Normal{0.,0.,1.},Current{};
    bool Water{};
    double Gust=-1.,Rain=-1.;
    bool Creek{};
    double Depth{};
    bool WoodedBank{};
    V BedNormal{0.,0.,1.};
};

struct Breeze
{
    V Wind{};
    double Gust{},Rain{},Wet{};
    // Local shared atmospheric vertical velocity, sampled once for this
    // visible particle batch. Zero preserves the legacy path when unavailable.
    double VerticalMs{};
    V VerticalOrigin{};
};

enum class Kind { Maple, Birch, Needle, Samara, Twig, Drop, Tuft, Pollen, Dust, Grit, Gnat, Bee };
enum class Phase { Air, Rest, Float };
struct Flake
{
    std::uint64_t Parent{};
    Kind Type{};
    Phase State{};
    V P{},Velocity{},Up{0.,0.,1.};
    double Age{},Life{},PhaseRad{},Angle{},Length{},Tint{},Landed{};
    bool Lifted{};
    double LocalGust=-1.,LocalRain=-1.;
    double SunAccess{};
    bool ArrivedByWater{};
    // Only a release by Pool at an occupied crown sets a one-based seat.
    // Washed-in litter, throughfall and foot scatter also call Shed.
    std::uint8_t CrownSeat{};
    bool WetFold{};
    unsigned CrownRow{};
    V Anchor{};
    double Shelter{};
    double Turn{},Cling{};
    unsigned Bloom{};
    bool Active() const {return Life>0.;}
};

inline double Reach(Kind type)
{
    if (type==Kind::Twig) return 12.;
    if (type>=Kind::Drop) return type==Kind::Tuft ? 8. : 5.;
    return type==Kind::Needle ? 4. : type==Kind::Samara ? 10. : 20.;
}

inline constexpr double Tau=6.283185307179586;
inline double Draw(unsigned key,unsigned lane)
{
    return (Coast::Scramble(key^((lane+1)*0x91e10da5u))>>8)/16777216.;
}

// Borrow the exact per-parent display table for this update only. Profile
// numbers are transient, never serialized or inferred from the species.
using Profiles=std::span<const std::uint8_t>;
static_assert(std::size(Arbor::ShedPoints::Forms)<=255);
struct Branch
{
    Wildwood::Stem Tree;
    std::uint8_t Profile;
    std::size_t Index{};
    bool Matched() const
    {
        return Profile<std::size(Arbor::ShedPoints::Forms) &&
               Arbor::ShedPoints::Forms[Profile].Code==Tree.Form;
    }
};

inline V RestPoint(const Wildwood::Stem& tree,const Arbor::ShedPoints::Point& seat)
{
    // UE positive yaw rotates local +X toward +Y, after uniform scale.
    const double yaw=Tau*tree.Yaw/360.,c=std::cos(yaw),s=std::sin(yaw);
    return {tree.X+tree.Scale*(c*seat.X-s*seat.Y),
            tree.Y+tree.Scale*(s*seat.X+c*seat.Y),tree.Z+tree.Scale*seat.Z};
}

struct AnyTree
{
    bool operator()(const Wildwood::Stem&) const {return true;}
};

// Parent() returns immutable copies in signed cell order. Binary search just
// the nearby rows, including saplings absent from the collision carrier.
// Never regenerate a proposal or infer a tree from a floor texture.
template<class Eligible=AnyTree>
inline std::optional<Branch> Select(const Biosphere::Woodland::Canopy& stand,Profiles profiles,
                                    V eye,unsigned key,unsigned& reads,double radius=12.,Eligible eligible={})
{
    constexpr auto limit=Wildwood::Limit;
    if (profiles.size()!=stand.Count()) return {};
    if (!(std::abs(eye.X)<512. && std::abs(eye.Y)<512.) || !stand.Count()) return {};
    const int cx=int(std::floor(eye.X/3.08)),cy=int(std::floor(eye.Y/3.08));
    std::optional<Branch> winner;
    double best=0.;
    // Scatter stays inside its 3.08 m cell. A fourth neighbour
    // cannot contribute to an 8 m bank search, even across a seam.
    const int reach=radius==8. ? 3 : 4;
    for (int y=std::max(-limit,cy-reach);y<=std::min(limit-1,cy+reach);++y)
    {
        const unsigned row=unsigned(y+limit+1)<<16;
        const unsigned first=row+unsigned(std::max(-limit,cx-reach)+limit+1);
        const unsigned last=row+unsigned(std::min(limit-1,cx+reach)+limit+1);
        if (last<first) continue;
        std::size_t lo=0,hi=stand.Count();
        while (lo<hi)
        {
            const auto mid=(lo+hi)/2;
            const auto p=stand.Parent(mid);
            ++reads;
            if (!p) return {};
            if (unsigned(p->Id)<first) lo=mid+1;
            else hi=mid;
        }
        for (;lo<stand.Count();++lo)
        {
            const auto p=stand.Parent(lo);
            ++reads;
            if (!p || unsigned(p->Id)>last) break;
            const Branch source{*p,profiles[lo],lo};
            if (!source.Matched() || !eligible(*p)) continue;
            const double d2=(V{p->X,p->Y,p->Z+2.}-eye).Squared();
            if (d2>=radius*radius) continue;
            const double weight=(1.-d2/(radius*radius))/(4.+d2)*(p->Form/100==1 ? .48 : 1.);
            // Weighted reservoir, independent of the world's placement RNG.
            if (Draw(key,unsigned(p->Id))*(best+weight)<weight) winner=source;
            best+=weight;
        }
    }
    return winner;
}

inline unsigned SeatIndex(unsigned key) {return unsigned(4.*Draw(key,1));}

inline Flake Shed(const Branch& source,unsigned key)
{
    if (!source.Matched()) return {};
    const auto& stem=source.Tree;
    const auto* art=Arbor::Stand::Find(stem.Form);
    if (!art || art->Intent==Arbor::Stand::Collision::RequiresAuthority || stem.Form>=400) return {};
    const bool small=art->Class==Arbor::Stand::Age::Sapling;
    const double theta=Tau*(stem.Yaw/360.+Draw(key,0));
    const auto& model=Arbor::ShedPoints::Forms[source.Profile];
    const auto& seat=model.Seats[SeatIndex(key)];
    Flake f;
    f.Parent=stem.Id;
    f.P=RestPoint(stem,seat);
    f.Type=stem.Form/100==1 ? Kind::Needle : stem.Form/100==3 ? Kind::Birch :
           (!small && Draw(key,3)<.24 ? Kind::Samara : Kind::Maple);
    const double a=Draw(key,4);
    f.Length=f.Type==Kind::Needle ? .010+.007*a : f.Type==Kind::Birch ? .05+.04*a :
             f.Type==Kind::Samara ? .025+.015*a : .07+.06*a;
    f.PhaseRad=Tau*Draw(key,5);
    f.Angle=theta;
    f.Tint=Draw(key,6);
    f.Life=9.+6.*Draw(key,7);
    return f;
}

inline Flake FromCrown(const Branch& source,unsigned key)
{
    auto f=Shed(source,key);
    if (f.Active())
    {
        f.CrownSeat=std::uint8_t(1+SeatIndex(key));
        f.CrownRow=unsigned(source.Index);
        f.Anchor=f.P;
    }
    return f;
}

inline void Lift(Flake& f,V horizontal,double speed)
{
    f.Lifted=true;
    f.State=Phase::Air;
    f.Velocity=horizontal+V{0.,0.,speed};
    f.Up={0.,0.,1.};
}

// Use the same wind reduction for fine-material release and flight.
inline double LeeWind(double speed,double shelter)
{
    return speed*(1.-.72*std::clamp(shelter,0.,1.));
}

inline double SharedVerticalDrift(const Flake& f,const Breeze& air)
{
    if(f.State!=Phase::Air||!std::isfinite(air.VerticalMs))return 0.;
    double response=0.;
    switch(f.Type){case Kind::Dust:case Kind::Pollen:response=1.;break;
        case Kind::Tuft:response=.95;break;case Kind::Samara:response=.82;break;
        case Kind::Maple:case Kind::Birch:response=.65;break;case Kind::Needle:response=.35;break;
        default:return 0.;}
    // Avoid pretending the camera's sample describes a distant core. Only
    // cue nearby real material; farther particles retain their own dynamics.
    const double distance=(f.P-air.VerticalOrigin).Squared();
    if(!std::isfinite(distance)||distance>=100.)return 0.;
    return std::clamp(air.VerticalMs,-4.5,4.5)*response*(1.-Coast::Ramp(25.,100.,distance));
}

inline void Move(Flake& f,Breeze air,double dt)
{
    f.Age+=dt;
    // Use the last support query at this particle, not the moving lens.
    if (f.LocalGust>=0.) air.Gust=f.LocalGust;
    if (f.LocalRain>=0.) air.Rain=f.LocalRain;
    const double push=std::sqrt(air.Wind.Squared());
    if (f.State==Phase::Rest && f.Cling>0. && air.Rain<.1)
        f.Cling=std::max(0.,f.Cling-dt*(1.-air.Wet));
    if (f.State==Phase::Rest && f.Cling<=0. && f.Type!=Kind::Twig && !f.Lifted && f.Age-f.Landed>.35 &&
        air.Gust>.64 && push>3. && air.Wet<.35 && air.Rain<.1)
        Lift(f,air.Wind*.21,1.45+air.Gust);
    if (f.State==Phase::Air && f.Type==Kind::Twig)
    {
        // Preserve current momentum over a lip. A stick cannot glide.
        f.Velocity.Z-=9.81*dt;
        f.Angle+=dt*.32;
    }
    else if (f.State==Phase::Air && f.Type>=Kind::Drop)
    {
        const double a=f.PhaseRad+f.Age*7.;
        if (f.Type==Kind::Drop)
        {
            f.Velocity=f.Velocity+(air.Wind*.11-f.Velocity)*(1.-std::exp(-dt*1.8));
            f.Velocity.Z-=9.81*dt;
        }
        else if (f.Type==Kind::Bee)
        {
            const double lee=1.-.73*f.Shelter;
            const bool leave=f.Lifted || air.Rain>.01 || push*lee>6.;
            if (leave) f.Life=std::min(f.Life,f.Age+.82);
            const double approach=1.-Coast::Ramp(.12,1.72,f.Age);
            const double away=leave ? 1. : Coast::Ramp(3.04,f.Life,f.Age);
            const double turn=f.PhaseRad+.48*std::sin(2.4*f.Age)+2.1*away;
            const double offset=.68*approach+1.24*away;
            const V goal=f.Anchor+V{offset*std::cos(turn),offset*std::sin(turn),
                                    .013+.42*approach+.73*away+.041*offset*std::sin(a)};
            const V desired=leave ? V{0.,0.,.94}+air.Wind*.12 :
                            (goal-f.P)*8.+air.Wind*(.07*offset*lee);
            f.Velocity=f.Velocity+(desired-f.Velocity)*(1.-std::exp(-dt*(leave ? 3. : 15.)));
            if (f.Velocity.Squared()>.008) f.Angle=std::atan2(f.Velocity.Y,f.Velocity.X);
        }
        else if (f.Type==Kind::Gnat)
        {
            // A loose, stationary feeding patch. Scatter breaks the tether.
            const double lee=1.-.8*f.Shelter;
            const V dart{.71*std::sin(a),.51*std::cos(.71*a),.31*std::sin(1.37*a)};
            const V home=f.Lifted ? V{0.,0.,.38} : (f.Anchor-f.P)*2.1;
            if (air.Rain>.1 || push*lee>5. || f.Lifted) f.Life=std::min(f.Life,f.Age+.75);
            f.Velocity=f.Velocity+(home+dart+air.Wind*(.065*lee)-f.Velocity)*(1.-std::exp(-dt*9.));
        }
        else
        {
            const bool grit=f.Type==Kind::Grit;
            const bool tuft=f.Type==Kind::Tuft;
            const double drive=LeeWind(push,f.Shelter);
            const double loft=tuft ? std::min(1.,drive*.46)*(.78+.74*air.Gust)*std::exp(-f.Age*.86) : 0.;
            if ((grit || f.Type==Kind::Dust) && (air.Rain>.005 || air.Wet>.08)) {f={};return;}
            if (!grit && air.Rain>.11) f.Life=std::min(f.Life,f.Age+.65);
            // Sway across a moving gust. Wind speed scales both horizontal
            // components, so the same plume can settle in a lull.
            const double phase=f.PhaseRad+f.Age*(tuft ? 3.6 : 2.1+f.Tint);
            const double pulse=grit ? 0. : std::min(1.,drive*.32)*(.4+.6*air.Gust);
            const double lift=grit ? -.23 : loft-(tuft ? .14 : .064)+pulse*.19*std::sin(phase);
            const double carry=grit ? .23 : tuft ? .21 : f.Type==Kind::Dust ? .15 : .24;
            const double cross=grit ? 0. : (.028+.049*air.Gust)*std::cos(phase*.79+f.PhaseRad);
            const V side{-air.Wind.Y,air.Wind.X,0.};
            const V target=(air.Wind*(carry*(.65+air.Gust))+side*cross)*LeeWind(1.,f.Shelter)+V{0.,0.,lift+SharedVerticalDrift(f,air)};
            f.Velocity=f.Velocity+(target-f.Velocity)*(1.-std::exp(-dt*(tuft ? 3.8 : 5.)));
        }
        if (f.Type!=Kind::Bee) f.Angle+=dt*(1.+f.Tint*3.);
    }
    else if (f.State==Phase::Air)
    {
        const bool seed=f.Type==Kind::Samara,needle=f.Type==Kind::Needle;
        const double phase=f.PhaseRad+f.Age*(5.+2.*f.Tint);
        const double swing=std::sin(phase);
        const double fall=(needle ? 1.98 : seed ? .81 : 1.21+.22*swing)*(1.+.3*air.Rain);
        const double carry=(needle ? .14 : seed ? .41 : .24)*(.58+.81*air.Gust);
        const V across{-air.Wind.Y,air.Wind.X,0.};
        const V target=air.Wind*carry+across*(.087*swing)+V{0.,0.,-fall+SharedVerticalDrift(f,air)};
        f.Velocity=f.Velocity+(target-f.Velocity)*(1.-std::exp(-dt*(f.Lifted ? 4. : 6.)));
        f.Angle+=dt*(seed ? 19. : 1.6+2.5*swing)*(f.Tint>.5 ? 1. : -1.);
    }
    else if (f.State==Phase::Float)
    {
        const double speed=std::sqrt(f.Velocity.Squared());
        if (f.Type==Kind::Twig)
        {
            // An elongated fragment turns broadside into alignment with a bend.
            const double flow=std::atan2(f.Velocity.Y,f.Velocity.X);
            f.Angle+=dt*std::min(speed,2.)*std::sin(2.*(flow-f.Angle));
        }
        else if (speed>.02)
        {
            // Let the blade lag the bend slightly. The water query still
            // supplies all translation including the stop in a quiet pool.
            const double yaw=f.Turn*(1.-std::exp(-dt*6.));
            f.Turn-=yaw;
            f.Angle+=yaw+dt*(.09+.23*f.Tint)*speed*(f.Tint<.5 ? -1. : 1.);
        }
    }
    f.P=f.P+f.Velocity*dt;
}

inline void Touch(Flake& f,const Surface& s)
{
    f.LocalGust=s.Gust;
    f.LocalRain=s.Rain;
    const double z=s.Height+(s.Water ? .005 : .0025);
    if (f.State==Phase::Float && !s.Water && f.P.Z>z+.025)
    {
        f.State=Phase::Air;
        f.Up={0.,0.,1.};
    }
    if (f.State==Phase::Air && f.P.Z>z) return;
    if (f.Type>=Kind::Drop) {f={};return;}
    if (f.State==Phase::Air || (f.State==Phase::Float && !s.Water)) f.Landed=f.Age;
    const V drift{s.Current.X,s.Current.Y,0.};
    if (s.Water) f.Cling=1.2+1.8*f.Tint;
    if (s.Water && f.State==Phase::Float && f.Type!=Kind::Twig &&
        drift.Squared()>.01 && f.Velocity.Squared()>.01)
    {
        const auto u=f.Velocity;
        const double bend=std::atan2(u.X*drift.Y-u.Y*drift.X,u.X*drift.X+u.Y*drift.Y);
        f.Turn=std::clamp(f.Turn+.73*bend,-1.2,1.2);
    }
    else f.Turn=0.;
    f.P.Z=z;
    f.Up=s.Normal;
    f.State=s.Water ? Phase::Float : Phase::Rest;
    f.Velocity=s.Water ? drift : V{};
}

struct Frame
{
    unsigned Reads{},Emitted{},Queries{},Alive{},Resting{},Floating{};
    unsigned Drips{},Impacts{},Settled{},Released{},WaterEntries{};
    std::uint64_t IncomingParent{};
};

struct Response
{
    unsigned Leaves{},Insects{};
};

struct Pool
{
    static constexpr unsigned Budget=24;
    std::array<Flake,Budget> Slots{};
    unsigned Sequence{};
    double Delay{};

    bool Admit(Flake f)
    {
        if (!f.Active()) return false;
        for (auto& slot:Slots) if (!slot.Active()) {slot=f;return true;}
        return false;
    }

    double Wet{},Rain{};

    Response Plant(V point,V heading,double speed,double depth,double sole)
    {
        Response moved;
        if (!(speed>4.6 && depth<=0. && sole>=0.) || !std::isfinite(speed)) return moved;
        const double step=Coast::Ramp(4.6,7.6,speed);
        const double radius=.34+.46*step;
        const bool dry=Wet<.24 && sole<.48 && Rain<.03;
        for (auto& f:Slots)
        {
            if (!f.Active() || f.Lifted) continue;
            V d=f.P-point;
            const double h=d.Z;
            d.Z=0.;
            if ((f.Type==Kind::Gnat || f.Type==Kind::Bee) && moved.Insects<3 && h>-.15 && h<2. &&
                d.Squared()<(.85+.67*step)*(.85+.67*step))
            {
                Lift(f,d.Unit()*(1.+1.8*step)+heading*.7,.9+step);
                ++moved.Insects;
            }
            if (!dry || moved.Leaves>=2 || !f.Parent || f.Type>=Kind::Twig ||
                f.Cling>0. || f.State!=Phase::Rest || f.LocalRain>.03 ||
                std::abs(h)>.21 || d.Squared()>radius*radius) continue;
            const double kick=.76+1.62*step;
            Lift(f,(d.Unit()*.85+heading*.71)*kick,kick*(.84+.44*f.Tint));
            ++moved.Leaves;
        }
        return moved;
    }

    void Brush(V point,V heading,double pressure)
    {
        if (!(pressure>.15)) return;
        for (auto& f:Slots)
        {
            if (!f.Active() || f.Lifted) continue;
            V delta=f.P-point;
            if ((f.Type==Kind::Gnat || f.Type==Kind::Bee) && delta.Squared()<1.6)
            {
                Lift(f,(delta.Unit()*1.7+heading*.45)*pressure,.8+pressure);
                continue;
            }
            if (!f.Parent || f.Type==Kind::Twig || f.State!=Phase::Rest) continue;
            if (delta.Squared()>.34*.34 || f.Cling>0. || Wet>=.24 || Rain>=.03 || f.LocalRain>.03) continue;
            delta.Z=0.;
            Lift(f,(delta.Unit()+heading*.65)*pressure,1.+pressure);
        }
    }

    template<class Contact,class Step=decltype(&Move),class Support=decltype(&Touch)>
    Frame Advance(const Biosphere::Woodland::Canopy& stand,Profiles profiles,V eye,Breeze air,double delta,
                  Contact&& sample,Step step=&Move,Support support=&Touch)
    {
        Frame result;
        if (!(delta>0.) || !std::isfinite(delta)) return result;
        const double dt=std::min(delta,1./15.);
        Wet=air.Wet;
        Rain=air.Rain;
        Delay-=dt;
        if (Delay<=0.)
        {
            const unsigned key=Coast::Scramble(unsigned(stand.Snapshot())^(++Sequence*0xae137d53u));
            Delay=(.45+1.38*Draw(key,10))*(1.+.7*air.Rain)/(.72+air.Gust);
            for (auto& f:Slots) if (!f.Active())
            {
                const auto stem=Select(stand,profiles,eye,key,result.Reads);
                if (stem)
                {
                    f=FromCrown(*stem,key);
                    if (f.Parent) ++result.Emitted;
                }
                break;
            }
        }
        for (auto& f:Slots) if (f.Active())
        {
            const auto prior=f.State;
            step(f,air,dt);
            if (!f.Active()) continue;
            if (prior==Phase::Rest && f.State==Phase::Air) ++result.Released;
            // A high occupied point can start outside the visible sphere and
            // descend through it. Keep the horizontal margin and hard 20 m cap.
            const double limit=std::min(20.,Reach(f.Type)+1.);
            V deltaEye=f.P-eye;
            if (f.State==Phase::Air && deltaEye.Z>0.)
                deltaEye.Z*=f.Type==Kind::Drop || f.Type==Kind::Needle ? 0. : .65;
            if (f.Age>=f.Life || deltaEye.Squared()>limit*limit || (f.P-eye).Squared()>400.)
            {f={};continue;}
            ++result.Queries;
            const auto hit=sample(f.P);
            if (!hit) {f={};continue;}
            const bool drop=f.Type==Kind::Drop;
            support(f,*hit);
            if (!f.Active()) {if (drop) ++result.Impacts;continue;}
            if (prior!=Phase::Rest && f.State==Phase::Rest) ++result.Settled;
            if (prior!=Phase::Float && f.State==Phase::Float) ++result.WaterEntries;
            ++result.Alive;
            if (f.State==Phase::Rest) ++result.Resting;
            if (f.State==Phase::Float) ++result.Floating;
        }
        return result;
    }
};
}
