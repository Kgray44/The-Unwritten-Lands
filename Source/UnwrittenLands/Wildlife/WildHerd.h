#pragma once
#include "WildTravel.h"
#include "RabbitFlight.h"
#include "WildLimbs.h"

namespace Wilds::Herd
{
// One family. Positions are measured in world metres, independent of
// the renderer. The youngest stays within the two adults' envelope.
using Vector=Hare::XY;
using Family=std::array<Vector,3>;
constexpr int Size=3;
static_assert(Catalogue[Deer].Group==Size);
constexpr double Circle=6.283185307179586;
inline Vector Add(Vector a,Vector b) {return {a.X+b.X,a.Y+b.Y};}
inline Vector Delta(Vector a,Vector b) {return {a.X-b.X,a.Y-b.Y};}
inline Vector Center(const Family& p) {return Add(Add(p[0],p[1]),p[2]).Scale(1./3.);}
inline Vector Direction(double yaw) {return {std::cos(yaw),std::sin(yaw)};}
inline double SizeOf(Vector a) {return std::sqrt(a.Size2());}
inline double Lag(int i,bool flight)
{
    return flight ? .064*i : .23*i;
}
inline double Fraction(double age,double seconds)
{
    // Cruise with a brief gathering and landing phase. Position and
    // speed match at both joins, including a stationary end.
    constexpr double inset=.18,scale=1./(1.-inset);
    const double t=std::clamp(age/std::max(seconds,.01),0.,1.);
    if (t<inset) return scale*.5*t*t/inset;
    if (t>1.-inset) return 1.-scale*.5*(1.-t)*(1.-t)/inset;
    return scale*(t-.5*inset);
}
struct Plan
{
    Family To;
    double Seconds=0.;
    int Probes=0;
};
inline Family Locations(const Family& from,const Plan& plan,double age,bool flight)
{
    Family result{};
    for (int i=0;i<Size;++i)
        result[i]=Add(from[i],Delta(plan.To[i],from[i]).Scale(Fraction(age-Lag(i,flight),plan.Seconds)));
    return result;
}
inline bool Together(const Family& p)
{
    const Vector center=Center(p);
    for (int i=0;i<Size;++i)
    {
        if (Delta(p[i],center).Size2()>4.5*4.5) return false;
        for (int j=0;j<i;++j) if (Delta(p[i],p[j]).Size2()<2.05*2.05) return false;
    }
    return true;
}
struct Clearing {Vector Location; double Heading;};
inline Clearing Glade(uint32_t seed,int i)
{
    const double azimuth=i*2.399963+Coast::Unit(seed,i,0,760)*.41;
    const double range=(i<48?36.:53.)+Coast::Unit(seed,i,0,761)*12.;
    return {Direction(azimuth).Scale(range),azimuth+1.37};
}
inline Family AtGlade(Vector center,double yaw)
{
    const auto f=Direction(yaw),s=Vector{-f.Y,f.X};
    return {Add(center,f.Scale(2.05)),Add(center,Add(s.Scale(2.18),f.Scale(-.5))),
            Add(center,Add(s.Scale(-1.68),f.Scale(-1.42)))};
}

// The most exposed member sends the alert. All three must have a dry
// corridor. Reject crossing routes even with staggered reaction times.
template<class Visitors,class Clear>
Plan Choose(uint32_t key,uint32_t decision,const Family& at,Vector settled,
            Vector previous,const Visitors& visitors,bool flight,Clear clear,bool retry=false,bool dense=false)
{
    const auto seed=Scramble(key^Scramble(decision));
    const auto center=Center(at);
    double nearest=1.e9;
    Vector out{};
    if (flight)
        for (const auto& person:visitors)
            for (auto p:at)
            {
                const auto delta=Delta(p,person);
                const double d=delta.Size2();
                if (d<nearest || (d==nearest && (delta.X>out.X || (delta.X==out.X && delta.Y>out.Y))))
                {nearest=d;out=delta;}
            }
    const double heading=flight && nearest>.01 ? std::atan2(out.Y,out.X) : Circle*Unit(seed);
    // Only after the normal escape search has failed. Between
    // close trunks a shorter bound can open another angle for the family.
    const bool weave=dense && flight && retry;
    Plan plan{at};
    for (int n=0;n<12;++n)
    {
        const bool shortLeg=weave || n>=6;
        // If all four probes failed, repeating forward and the same
        // flank at two lengths can pin the family behind one trunk.
        // Split the retries across both sides. Keep the first escape,
        // close-range separation rules and quiet browsing unchanged.
        const bool opposite=retry && nearest>=4.*4. && (shortLeg!=(decision%2==0));
        double turn=flight?(.16*(Unit(seed+1u)-.5)+(opposite?-.43:.43)*((n%6+1)/2)*(n%2?1.:-1.)):n*2.399963;
        if (weave)
        {
            constexpr double fan[]={0.,.84,-.84,.43,-.43,1.09,-1.09,.23,-.23,.66,-.66,0.};
            turn=fan[n]*(decision%2?1.:-1.)+.27*(PathUnit(seed,n,26u)-.5);
        }
        const Vector axis=Direction(heading+turn),side{-axis.Y,axis.X};
        double length=(flight?6.1:1.45)+PathUnit(seed,n,7u)*(flight?1.3:2.4);
        if (weave) length=1.14+.57*PathUnit(seed,n,7u);
        else if (shortLeg) length*=.52;
        Family end{};
        double longest=0.;
        bool safe=true;
        for (int i=0;i<Size;++i)
        {
            const auto radial=Delta(at[i],center);
            auto correction=radial.Unit().Scale((2.33-SizeOf(radial))*.31);
            for (int j=0;j<Size;++j)
            {
                if (i==j) continue;
                const auto gap=Delta(at[i],at[j]);
                const double space=std::max(0.,3.1-SizeOf(gap));
                correction=Add(correction,gap.Unit().Scale(.32*space));
            }
            const auto shift=side.Scale((PathUnit(seed,n,71u+i)-.5)*.64);
            auto step=Add(axis.Scale(length),Add(correction,shift).Scale(weave?.42:1.));
            // A visitor between the adults rules out every parallel
            // translation. Let the nearer side peel around them on a
            // short leg, then check all visitors and family spacing again.
            if (flight && shortLeg && nearest<4.*4.)
            {
                Vector block{};
                double score=0.;
                for (const auto& person:visitors)
                {
                    const auto toward=Delta(person,at[i]);
                    const auto unit=toward.Unit();
                    const double approach=unit.Dot(step);
                    if (toward.Size2()<6.*6. && (approach>score || (approach==score &&
                        (unit.X>block.X || (unit.X==block.X && unit.Y>block.Y)))))
                    {
                        block=unit;
                        score=approach;
                    }
                }
                if (score>0.) step=Delta(step,block.Scale(score+.38));
            }
            end[i]=Add(at[i],step);
            longest=std::max(longest,SizeOf(step));
            for (const auto& person:visitors)
            {
                const auto toward=Delta(person,at[i]);
                if ((flight && toward.Dot(step)>1.e-7) ||
                    (!flight && Delta(end[i],person).Size2()<14.*14.)) safe=false;
            }
        }
        const auto goal=Center(end);
        if (!safe || Delta(goal,previous).Size2()<1. ||
            (!flight && Delta(goal,settled).Size2()>11.*11.)) continue;
        // Allow the head and body turn to finish before the short
        // bound lands. Stagger and family spacing use this same clock.
        const double duration=weave?std::max(.44,longest/4.95):longest/(flight?4.95:1.04);
        const Plan trial{end,duration};
        for (int k=1;k<=12 && safe;++k)
            safe=Together(Locations(at,trial,(duration+Lag(2,flight))*k/12.,flight));
        if (!safe) continue;
        if (!shortLeg && plan.Probes>=2) continue;
        if (++plan.Probes>4) break;
        for (int i=0;i<Size && safe;++i) safe=clear(i,end[i]);
        if (safe) return {end,duration,plan.Probes};
    }
    return {at,0.,std::min(plan.Probes,4)};
}

// A planted diagonal pair carries the quiet walk. In flight the hind
// pair gathers and pushes, then the leading forelegs catch the body.
// Allow the shoulder or hip to sink within the torso on a downhill
// plant. Resolve the two fixed bones from the hoof upward.
inline bool Leg(bool hind,double hoofX,double hoofZ,double rootZ,Articulation& pose)
{
    const auto bones=Bones(Deer,hind);
    const double rootX=hind?-.384:.384;
    const double ankleX=hoofX-std::sin(bones.RestAngle)*bones.Distal;
    const double ankleZ=hoofZ+std::cos(bones.RestAngle)*bones.Distal;
    const double span=bones.Upper+bones.Lower-.002;
    const double dx=ankleX-rootX;
    if (std::abs(dx)>=span) return false;
    const double ceiling=ankleZ+std::sqrt(span*span-dx*dx);
    const double root=std::clamp(rootZ,ankleZ+.12,std::max(ankleZ+.12,ceiling));
    return Plant(Deer,hind,{rootX,root},{hoofX,hoofZ},bones.RestAngle,pose);
}
struct Step {double Reach,Lift;};
inline Step Hoof(double phase,bool gallop,int leg)
{
    constexpr double walk[]={0.,.5,.5,0.},run[]={.43,.56,.0,.13};
    double t=phase+(gallop?run:walk)[leg];
    t-=std::floor(t);
    const double stance=gallop?.29:.60;
    if (t<stance) return {.5-t/stance,0.};
    const double u=(t-stance)/(1.-stance);
    return {Ramp(0.,1.,u)-.5,4.*u*(1.-u)};
}

inline Step Contact(double beat,double effort,bool running,int leg,Step previous,double seconds)
{
    const auto next=Hoof(beat,running,leg);
    const double transition=Ramp(0.,.18,seconds);
    return {Coast::Mix(previous.Reach,next.Reach*(running?51.:43.)*effort,transition),
            Coast::Mix(previous.Lift,next.Lift*(running?19.:8.3)*effort,transition)};
}
}
