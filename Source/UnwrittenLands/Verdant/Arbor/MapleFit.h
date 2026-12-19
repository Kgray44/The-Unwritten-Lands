#pragma once
#include <cmath>

namespace Verdant::Arbor::Grove
{
// Test only existing, admitted poses. Inputs are island metres. Match the
// three support rings of Biosphere's Windward survey, including stock burial.
struct Foot
{
    double X,Y,PivotZ,SX,SY;
    double Radius() const { return SX>SY ? SX : SY; }

    template<class Floor>
    bool Supported(Floor&& Read) const
    {
        double Base=0.;
        if (!std::isfinite(X+Y+PivotZ+SX+SY) || SX<=0. || SY<=0. ||
            !Read(X,Y,Base) || !std::isfinite(Base) || std::abs(PivotZ+.02*SX-Base)>.005)
            return false;
        const double Rings[]={.5,1.,Radius()};
        for (double D:Rings)
        for (int I=0;I<32;++I)
        {
            const double Angle=I*6.283185307179586/32.;
            double Height=0.;
            if (!Read(X+D*std::cos(Angle),Y+D*std::sin(Angle),Height) ||
                !std::isfinite(Height) || std::abs(Height-Base)>.20) return false;
        }
        return true;
    }

    bool Clear(double U,double V,double R) const
    {
        const double D=Radius()+R;
        return std::isfinite(U+V+R) && R>0. && R<=12. &&
               (X-U)*(X-U)+(Y-V)*(Y-V)>=D*D;
    }
};
}
