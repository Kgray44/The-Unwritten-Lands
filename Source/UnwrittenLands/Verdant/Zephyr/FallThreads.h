#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Appearance of the sheet after it clears the brink. Adjacent packets
// inherit the same irregular flow at release. No water or bed authority.
namespace Verdant::Zephyr::FallThreads
{
inline double Ease(double x)
{
    const double t=std::clamp(x,0.,1.);
    return t*t*(3.-2.*t);
}

struct Profile
{
    std::uint32_t Seed=0;
    // Optical variation travels with emission time, in seconds. A full
    // knot interval is several ticks at the 24 Hz comparison rate.
    double Knot(double x,double time,std::uint32_t salt) const
    {
        const double left=std::floor(x),start=std::floor(time);
        const auto i=std::uint32_t(std::int64_t(left)),j=std::uint32_t(std::int64_t(start));
        const auto value=[&](std::uint32_t a,std::uint32_t b)
        {
            auto n=Seed^salt^(a*0x9e3779b9u)^(b*0x85ebca6bu);
            n=(n^(n>>16))*0x7feb352du;
            n=(n^(n>>15))*0x846ca68bu;
            return double((n^(n>>16))>>8)*(2./16777215.)-1.;
        };
        const double u=Ease(x-left),v=Ease(time-start);
        const double a=(1.-u)*value(i,j)+u*value(i+1,j);
        const double b=(1.-u)*value(i,j+1)+u*value(i+1,j+1);
        return a+(b-a)*v;
    }
    struct Flow
    {
        double Thick,Drift;
    };
    Flow Read(double column,double released) const
    {
        const double group=Knot(column*.151,released*2.66,0x321u);
        const double fine=Knot(column*.391+.74*group,released*5.17+.085*column,0x72bu);
        return {Ease(.49+.56*group+.52*fine),.74*group-.26*fine};
    }
    // One slot per airborne streak. Recover a canonical release time from
    // its phase and cycle, even if the eye was away for multiple cycles.
    struct Launch
    {
        double Born=-1.e20;
        Flow Body{};
        Flow Sample(const Profile& field,double column,double released,double phase,double period)
        {
            if (std::abs(released-Born)>period*.5)
            {
                const double cycle=std::round((released-.30)/period+phase);
                Born=(cycle-phase)*period+.30;
                Body=field.Read(column,Born);
            }
            return Body;
        }
    };
    struct Sheet
    {
        double Coverage,White;
    };
    static Sheet Shade(Flow flow,double t,double core,double edge,double ripple)
    {
        // Hold the connected sheet across the top, then open irregular
        // windows in thinner lanes as the flow accelerates.
        const double body=std::clamp(.54*flow.Thick+.46*(.5+.5*core),0.,1.);
        const double split=Ease((t-.42-.08*body)/.22);
        const double open=Ease(.04+.94*flow.Thick+.18*core+.10*edge);
        const double alpha=1.-split*(.88-.74*open+.04*edge);
        const double white=.42+.45*body+.15*edge+.09*ripple+split*(.54*flow.Thick-.31);
        return {alpha,std::clamp(white,.06,1.27)};
    }
};
}
