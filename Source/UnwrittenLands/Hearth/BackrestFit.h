#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace Hearth::Cushion
{
// Chair coordinates in centimetres relative to the seated mount. The
// front of the 6 cm panel is 20 cm behind the hips. Keep the measured
// spine inside its 53 cm width with a conservative 12 cm rear allowance.
// This limits a small change in torso angle, not a full-body lie-down.
struct Point {double X,Y,Z;};
inline double Fit(Point Hip,Point Low,Point High)
{
    if (!std::isfinite(Hip.X+Hip.Y+Hip.Z+Low.X+Low.Y+Low.Z+High.X+High.Y+High.Z) ||
        std::abs(Hip.X)>2. || std::abs(Hip.Y)>2. || std::abs(Hip.Z-14.5)>2. ||
        Low.Z<14. || Low.Z>32. || High.Z<Low.Z+4. || High.Z>46.5 ||
        std::abs(Low.Y)>7. || std::abs(High.Y)>7. || Low.X>10. || High.X>12.) return 0.;
    double Angle=11.;
    for (const auto P:{Low,High})
    {
        const double Radius=std::hypot(P.Z-Hip.Z,P.X-Hip.X)+3.;
        const double Space=P.X+20.-12.;
        if (Space<=0.) return 0.;
        // Arc length bounds the rearward movement of either point.
        Angle=std::min(Angle,Space/Radius*57.29577951308232);
    }
    return Angle>=7. ? Angle : 0.;
}

// The measured back already includes the local sitting style. If the
// player previews a more upright style, spend the extra rear travel out
// of the same safe arc. Never make the chosen posture lean farther.
inline double Remaining(double Degrees,double Fitted,double Current)
{
    if (!std::isfinite(Degrees+Fitted+Current) || Degrees<0. || Degrees>11.) return 0.;
    return std::max(0.,Degrees-std::max(0.,Fitted-Current));
}

inline bool Settled(double Now,double Start,bool Returning,double PriorBegin)
{
    return std::isfinite(Now+Start+PriorBegin) && Start>=0. && Now>=Start+1.18 &&
        (PriorBegin<0. || Now>=PriorBegin+(Returning ? 0. : .78));
}

inline double Ease(double Now,double Begin,double From,double To)
{
    if (!std::isfinite(Now+Begin+From+To) || Now<Begin || From<0. || From>11. || To<0. || To>11.) return 0.;
    const double T=std::min(1.,(Now-Begin)/(To>From ? 1.15 : .78));
    return From+(To-From)*T*T*(3.-2.*T);
}

// Keep the entire leg footprint blocked through the upholstered seat.
// Above it only the back and posts are solid. Reach checks still sweep
// the physical chair, including the reverse of the stitching.
template<class Emit>
void ChairSolids(Emit&& Box)
{
    Box(0.,23.,54.,54.,46.);
    Box(-22.5,69.25,8.,53.,46.5);
}

// Cut from the same four 7 cm square blanks. Leave full square ends,
// and a solid square through the stretcher joint at z=19. The fox has
// low acorn feet. Pines catch firelight on opposing swept facets.
struct LegCut {double Top,Width,Angle; bool EndGrain;};
inline constexpr LegCut FoxLeg[]={
    {2.,7.,0.,false},{3.4,6.3,0.,true},{6.,4.8,18.,false},{8.8,5.9,10.,false},
    {10.,6.3,0.,true},{16.,4.6,24.,false},{22.,7.,0.,false},{24.,6.4,0.,true},
    {33.,5.,14.,false},{35.,6.6,0.,true},{42.,7.,0.,false}
};
inline constexpr LegCut PineLeg[]={
    {3.,7.,0.,false},{5.,5.6,12.,true},{10.,4.9,30.,false},{14.,4.7,45.,false},
    {16.,5.6,12.,true},{22.,7.,0.,false},{24.,5.6,-12.,true},{28.,4.7,-45.,false},
    {33.,4.9,-30.,false},{35.,5.6,-12.,true},{42.,7.,0.,false}
};
template<class Emit>
bool CutLegs(int Style,Emit&& Block)
{
    if (Style!=1 && Style!=2) return false;
    for (double X:{-20.,20.}) for (double Y:{-20.,20.})
    {
        double Base=0.;
        const auto& Pattern=Style==1 ? FoxLeg : PineLeg;
        for (const auto& Cut:Pattern)
        {
            Block(Cut.EndGrain,X,Y,(Base+Cut.Top)*.5,Cut.Width,Cut.Top-Base,
                X*Y<0. ? -Cut.Angle : Cut.Angle);
            Base=Cut.Top;
        }
    }
    return true;
}

// A stitched rising sun framed by the existing chair posts. Draw into
// the assembly's instanced groups. Preserve both planes and every joint.
enum class Thread { Binding,Honey,Water,Light };
template<class Put>
void Embroider(Put&& Add,int Style=0)
{
    if (Style<0 || Style>2) return;
    for (double Face:{-1.,1.})
    {
        const double X=-23.+Face*3.08;
        for (double Z:{57.,91.}) Add(Thread::Binding,X,0.,Z,34.,1.3,0.);
        for (double Side:{-1.,1.})
        {
            Add(Thread::Binding,X,Side*16.5,74.,1.,33.,0.);
            for (double Z:{57.,91.}) Add(Thread::Honey,X+Face*.08,Side*16.5,Z,1.2,1.2,45.);
        }
        // Stitch the same picture on the reverse of the panel. The small
        // change of depth keeps crossing threads out of each other's plane.
        auto Sew=[&](Thread C,double Y,double Height,double W,double H,double Roll,int Layer=0){
            Add(C,X+Face*.085*Layer,Y,Height,W,H,Roll);
        };
        if (Style==1)
        {
            // A little red fox curled around its brush under two stars.
            for (int I=0;I<10;++I)
            {
                const double A=(-.96+I*.16)*3.141592653589793;
                Sew(I<3 ? Thread::Light : Thread::Honey,-1.+10.*std::cos(A),72.+6.8*std::sin(A),
                    2.7,3.3,-A*57.29577951308232,I%2);
            }
            for (double S:{-1.,1.})
            {
                Sew(Thread::Honey,4.+S*3.7,80.,1.8,5.9,S*18.);
                Sew(Thread::Light,4.+S*3.1,75.4,1.6,7.,-S*40.,2);
                Sew(Thread::Binding,4.+S*2.3,76.6,2.1,.95,S*15.,3);
                Sew(Thread::Light,-8.+S*3.,83.+S*2.5,1.7,1.7,45.);
            }
            Sew(Thread::Binding,4.,72.8,1.7,1.7,45.,3);
            Sew(Thread::Light,-3.,64.,10.,1.1,0.,2);
            continue;
        }
        if (Style==2)
        {
            // Moon through a pair of pine boughs, reflected in a still tarn.
            Sew(Thread::Light,-2.,83.,6.,6.,45.);
            Sew(Thread::Water,-3.4,84.,4.2,4.2,45.,1);
            for (double S:{-1.,1.})
            {
                Sew(Thread::Honey,S*9.5,73.,.86,14.,0.);
                for (int I=0;I<3;++I)
                    for (double D:{-1.,1.})
                        Sew(I==1 ? Thread::Water : Thread::Light,S*9.5+D*(1.4+I*.5),
                            78.-I*3.,3.9+I*1.15,1.05,D*32.,1);
            }
            for (int I=0;I<4;++I)
                Sew(I%2 ? Thread::Water : Thread::Light,I%2 ? -1.5 : 1.,66.-1.85*I,15.-I*2.8,.8,0.);
            continue;
        }
        for (int I=0;I<9;++I)
        {
            const double A=(I+.5)*3.141592653589793/9.;
            Add(Thread::Honey,X,6.1*std::cos(A),74.+6.1*std::sin(A),.95,2.25,-A*57.29577951308232);
            if (!(I%2)) Add(Thread::Light,X,9.*std::cos(A),74.+9.*std::sin(A),2.4,.64,-A*57.29577951308232);
        }
        for (int I=0;I<4;++I)
        {
            const double Phase=I%2 ? -.7 : .7;
            for (double Side:{-1.,1.})
                Add(I%2 ? Thread::Light : Thread::Water,X,Side*(5.8-I)+Phase,72.-I*2.2,10.-I*2.,.78,Side*4.);
        }
    }
}
}
