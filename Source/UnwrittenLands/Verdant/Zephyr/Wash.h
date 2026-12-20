#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// Local waterline accents in world centimetres, seconds and cm/s.
// No terrain, reservoir, contact detection, water evolution or wake solver.
namespace Verdant::Zephyr::Wading
{
struct Point
{
    double X{},Y{},Z{};
    Point operator+(Point b) const {return {X+b.X,Y+b.Y,Z+b.Z};}
    Point operator-(Point b) const {return {X-b.X,Y-b.Y,Z-b.Z};}
    Point operator*(double k) const {return {X*k,Y*k,Z*k};}
    double Dot(Point b) const {return X*b.X+Y*b.Y+Z*b.Z;}
    double Length2() const {return Dot(*this);}
    bool Finite() const {return std::isfinite(X) && std::isfinite(Y) && std::isfinite(Z);}
};

struct Water
{
    bool Valid{};
    double Height{};
    Point Normal{0.,0.,1.},Flow{};
    bool Usable() const
    {
        return Valid && std::isfinite(Height) && Normal.Finite() && Normal.Z>.1 &&
               std::abs(Normal.Length2()-1.)<.05 && Flow.Finite();
    }
};

enum class Stage { Empty, Bead, Spray, Mist, Adrift };

struct Particle
{
    Point P{},Velocity{};
    double Age{},Life{},Radius{},Alpha{};
    Stage State{};
    bool Active() const {return State!=Stage::Empty;}
};

struct Report
{
    unsigned Probes{},Returned{},Dry{},Live{},Submitted{},Clipped{};
};

inline double Ease(double a,double b,double x)
{
    const double t=std::clamp((x-a)/(b-a),0.,1.);
    return t*t*(3.-2.*t);
}

struct Trail
{
    static constexpr unsigned Limit=12;
    std::array<Particle,Limit> Slots{};
    double Next[2]{},Last[2]{-1.,-1.};
    unsigned Live{};
    std::uint32_t Sequence=0x64c09173u;

    // Independent cosmetic stream. Never changes rain, plant, or world RNG.
    double Draw()
    {
        Sequence=1664525u*Sequence+1013904223u;
        return (Sequence>>8)*(1./16777216.);
    }

    unsigned Contact(double time,unsigned side,Point at,Point limb,Point body,double impactSpeed,
                     double depth,double weight,double wet,const Water& water)
    {
        if (side>1 || !std::isfinite(time) || time<0. || !water.Usable() ||
            !at.Finite() || !limb.Finite() || !body.Finite() || !std::isfinite(impactSpeed) ||
            !(depth>0. && depth<200. && weight>.03 && weight<=1. && wet>0. && wet<=1.) ||
            std::abs(at.Z-water.Height)>1.) return 0;
        if (time<Last[side]) *this=Trail{};
        if (time==Last[side]) return 0;
        Last[side]=time;
        // Do not turn a stationary ankle in a current into a particle emitter.
        // LimbVelocity.Z includes surface motion. Use only Core's measured relative normal impact speed.
        const double travel=std::hypot(body.X,body.Y);
        const bool impact=impactSpeed>60.;
        // Leave space for a hard entry even during a sustained crossing.
        if ((!impact && (travel<12. || time<Next[side] || Live>=Limit-4)) || Live>=Limit) return 0;
        const Point slip{limb.X-water.Flow.X,limb.Y-water.Flow.Y,0.};
        const double speed=std::sqrt(slip.Length2());
        const Point normal=water.Normal;
        const double strike=impact ? Ease(60.,455.,impactSpeed) : 0.;
        // The waterline already attenuates partial coverage in weight.
        // Keep that gate once for the instant of entry. A shallow strike
        // will not be sent again when the ankle sinks a few frames later.
        const double drive=Ease(15.,210.,speed)*Ease(12.,69.,travel);
        const double sustained=weight*Ease(.5,4.,depth)*drive;
        const double force=wet*std::max(sustained,std::sqrt(weight)*strike);
        if (force<.035) return 0;
        const Point ahead=speed>1. ? slip*(1./speed) : Point{1.,0.,0.};
        const Point across{-ahead.Y,ahead.X,0.};
        const double deep=Ease(12.,62.,depth);
        // Slip releases a single low bead. Only an actual impact produces a burst.
        const double burst=std::min(strike,force);
        const unsigned count=1u+unsigned(burst>.08)+unsigned(burst>.43)+unsigned(burst>.73);
        unsigned emitted=0;
        for (auto& p:Slots)
        {
            if (p.Active()) continue;
            const bool fine=emitted==1;
            const bool mist=emitted==2 && strike>.76 && force>.65;
            const double sign=((side+emitted)&1u) ? 1. : -1.;
            const double fan=sign*(.42+.53*Draw()+.38*deep);
            const Point out=ahead*(impact ? .08 : .58)+across*fan;
            const Point tangent=out-normal*out.Dot(normal);
            const double lift=(40.+force*(mist ? 124. : fine ? 148. : impact ? 85. : 41.)+18.*Draw())*(1.-.27*deep);
            const double push=32.+force*(77.+34.*Draw());
            p.P=at+normal*1.6+tangent*(4.+5.*Draw());
            // Inherit local wave velocity, with a bounded forward impulse from the boot.
            p.Velocity=water.Flow+ahead*(.16*std::min(520.,speed))+tangent*push+normal*lift;
            p.Age=0.;
            p.Life=mist ? .31+.16*Draw() : .62;
            p.Radius=mist ? 1.7+1.1*Draw() : fine ? .33+.24*Draw() : .67+.36*Draw();
            p.Alpha=(mist ? .095 : fine ? .61 : .77)*(.6+.4*force);
            p.State=mist ? Stage::Mist : fine ? Stage::Spray : Stage::Bead;
            ++Live;
            if (++emitted==count) break;
        }
        Next[side]=time+.085+.14*(1.-force)+.033*Draw();
        return emitted;
    }

    // Free droplets retain launch momentum. Closed form linear drag keeps
    // gravity and wind response stable between low and high frame rates.
    static void Fly(Particle& p,double dt,Point air)
    {
        const bool mist=p.State==Stage::Mist;
        const double drag=mist ? 7.2 : p.State==Stage::Spray ? 2.45 : 1.25;
        const double retain=std::exp(-dt*drag);
        const double carry=mist ? .58 : p.State==Stage::Spray ? .24 : .09;
        const Point target{carry*air.X,carry*air.Y,-980./drag};
        const Point relative=p.Velocity-target;
        p.P=p.P+target*dt+relative*((1.-retain)/drag);
        p.Velocity=target+relative*retain;
    }

    template<class Probe,class Submit>
    Report Advance(double dt,Point eye,Point air,Probe&& sample,Submit&& submit)
    {
        Report report;
        if (!(dt>0. && dt<=.20) || !eye.Finite() || !air.Finite())
        {
            *this=Trail{};
            return report;
        }
        for (auto& p:Slots)
        {
            if (!p.Active()) continue;
            p.Age+=dt;
            if (p.Age>=p.Life || (p.P-eye).Length2()>1800.*1800.) {p={};continue;}
            if (p.State==Stage::Adrift) p.P=p.P+p.Velocity*dt;
            else Fly(p,dt,air);
            ++report.Probes;
            const auto hit=sample(p.P);
            if (!hit.Usable()) {p={};++report.Dry;continue;}
            if (p.State!=Stage::Adrift && p.P.Z<=hit.Height+.45)
            {
                ++report.Returned;
                if (p.State!=Stage::Bead) {p={};continue;}
                p.State=Stage::Adrift;
                p.Age=0.;
                p.Life=.19+.15*Draw();
                p.Alpha*=.64;
            }
            if (p.State==Stage::Adrift)
            {
                p.P.Z=hit.Height+.55;
                p.Velocity=hit.Flow;
            }
            ++report.Live;
            const double t=p.Age/p.Life;
            const bool mist=p.State==Stage::Mist;
            const double radius=p.Radius*(mist ? 1.+1.35*t : 1.);
            const double opacity=p.Alpha*(1.-Ease(.25,1.,t))*(mist ? Ease(0.,.17,t) : 1.);
            if (submit(p,radius,opacity)) ++report.Submitted;
            else ++report.Clipped;
        }
        Live=report.Live;
        return report;
    }
};
}
