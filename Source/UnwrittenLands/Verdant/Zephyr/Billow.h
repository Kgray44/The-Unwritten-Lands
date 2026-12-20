#pragma once
#include "Wash.h"

// Survey display only. The existing packet owner supplies the exact wet
// release, elapsed time, and shared wind. Units are cm except wind in m/s.
namespace Verdant::Zephyr::Billow
{
using Wading::Point;
using Wading::Ease;

struct Shape
{
    Point P{},Rise{};
    // Width in the local across / downstream basis.
    Point Width{};
    double Density{},Light{};
};

struct Flight
{
    Point P{},V{};
    double Age=-1.,Life{},Size{},Twist{},Phase{},Power{},Fringe{};
    bool Cloud=false;

    void Start(Point hit,Point axis,double headM,double across,double born,double phase,
               double period,bool cloud)
    {
        *this={};
        if (!hit.Finite() || !axis.Finite() || !(headM>.35 && period>0.)) return;
        const Point side{-axis.Y,axis.X,0.};
        // A broad lobe spans neighbouring streams. Smaller curls belong to
        // individual births, including subsequent strikes on the same path.
        const double pulse=std::sin(15.*across-3.7*born+1.2*std::sin(27.*across+born));
        Phase=phase*41.+born*7.3;
        Twist=std::sin(Phase);
        const double spread=.5+.5*std::cos(2.37*Phase);
        const double fringe=Ease(.24,.5,std::abs(across-.5));
        Power=.54+.46*Ease(.35,11.,headM);
        Cloud=cloud;
        Age=0.;
        P=hit+Point{0.,0.,cloud ? 8. : 4.};
        if (cloud)
        {
            Life=period*(.81+.12*spread);
            // The margins have less water to sustain a high, dense cap.
            // Mix low spreading wisps into the rising core, keeping the
            // wind response and wet strike identical at every width.
            Fringe=fringe;
            const double low=.5+.5*std::sin(1.71*Phase+.4*born);
            Size=(61.+19.*spread+9.*pulse)*Power*(.96-.12*fringe);
            V=(axis*(168.+59.*spread)+side*(65.*Twist+fringe*125.*(across-.5))+
                Point{0.,0.,260.+64.*pulse+48.*spread})*Power;
            V.Z*=1.-.16*low-fringe*(.16+.39*low);
        }
        else
        {
            Life=period*(.67+.26*spread);
            Size=1.45+1.42*spread;
            V=axis*(84.+146.*spread)+side*(184.*Twist+fringe*148.*(across-.5))+
                Point{0.,0.,(232.+126.*spread+48.*pulse)*Power};
        }
    }

    // Integrate the new wind into velocity, never multiply the entire
    // elapsed age by a retargeted vector. No replay after a hidden gap.
    template<class Check>
    Shape Step(double age,double dt,Point wind,double gust,Check&& clear)
    {
        if (!(Age>=0. && dt>0. && dt<=.125 && age>=Age && age<Life &&
              ((Age==0. && age<=dt+.000001) || std::abs(Age+dt-age)<.002) &&
              wind.Finite() && std::isfinite(gust)))
        {
            Age=-1.;
            return {};
        }
        wind.Z=0.;
        const double t=age/Life;
        const double attack=Cloud ? 17.+7.*Twist : 28.;
        const double drag=Cloud ? 2.32 : 1.38;
        const double lift=Cloud ? 1.76 : 1.12;
        const double terminal=Cloud ? 22. : 980.665/lift;
        const auto target=wind*(attack*(.82+.32*std::clamp(gust,0.,1.))*
            std::min(1.,10./std::max(.01,std::hypot(wind.X,wind.Y))));
        const double delta=age-Age;
        const int steps=std::clamp(int(std::ceil(delta*20.)),1,3);
        const double h=delta/steps;
        const double xy=-std::expm1(-drag*h),z=-std::expm1(-lift*h);
        double gap=0.;
        for (int i=0;i<steps;++i)
        {
            Point rel=V-target;
            rel.Z=0.;
            const double vz=V.Z+terminal;
            P=P+target*h+rel*(xy/drag);
            P.Z+=vz*z/lift-terminal*h;
            V=V-rel*xy;
            V.Z-=vz*z;
            gap=clear(P);
            if (!(gap>0.))
            {
                Age=-1.;
                return {};
            }
        }
        Age=age;
        const double fade=Ease(0.,Cloud ? .16 : .07,t)*(1.-Ease(Cloud ? .48 : .61,1.,t));
        if (Cloud)
        {
            const double roll=std::sin(Phase+age*3.1);
            const double radius=Size*(.34+.73*Ease(0.,.61,t))*(1.+.10*roll);
            const double vertical=std::min(.81*gap,radius*(.84+.14*Twist-.19*Fringe));
            const double shear=.072+.066*Fringe;
            const Point lean{shear*V.X,shear*V.Y,vertical};
            return {P,lean,{radius,.25*radius*roll,0.},
                (.27+.058*Twist)*(.86-.39*Fringe)*Power*fade*Ease(0.,18.,gap),
                (.292+.037*roll)*(1.-.13*Fringe)};
        }
        const double streak=std::min(.011, .8*gap/std::max(1.,std::abs(V.Z)));
        const double glint=Ease(.46,1.,std::sin(Phase+age*12.));
        return {P,V*streak,{Size,0.,0.},(.41+.38*glint)*fade,.36+.49*glint};
    }
};
}
