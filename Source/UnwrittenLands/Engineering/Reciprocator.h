#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Ingenuity
{
// Dry work unit. A governed motor drives an open 2:1 belt and a horizontal
// slider-crank against a constant cutting resistance on both strokes.
// Quasi-static output train, no stored inertia downstream of the motor.
struct Reciprocator
{
    static constexpr double Radius=.08, Rod=.30, CuttingN=85., DragNm=2.;
    static constexpr double BeltEfficiency=.90, Ratio=2., MaxRadS=10.;
    static constexpr double Pi=std::numbers::pi;
    double Angle=0.;

    // Metres from shaft centre toward the guide. Radial datum is +Y.
    static double Position(double Theta)
    {
        const double Z=Radius*std::sin(Theta);
        return Radius*std::cos(Theta)+std::sqrt(Rod*Rod-Z*Z);
    }
    static double Distance(double Theta)
    {
        const double HalfTurns=std::floor(Theta/Pi);
        const double Start=Rod+(std::fmod(HalfTurns,2.)==0. ? Radius : -Radius);
        return 2.*Radius*HalfTurns+std::abs(Position(Theta)-Start);
    }
    double WorkJ() const { return CuttingN*Distance(Angle); }

    // Integrate the absolute travel, including a reversal within this step.
    // Brake any work above the speed cap or below solver resolution.
    double Advance(double MotorJ,double Dt)
    {
        if (!(MotorJ>0. && MotorJ<=100.*Dt && Dt>0. && Dt<=1.)) return 0.;
        const double Before=WorkJ(), Budget=MotorJ*BeltEfficiency;
        double Low=Angle, High=Angle+MaxRadS*Dt;
        for (int I=0;I<36;++I)
        {
            const double Trial=.5*(Low+High);
            const double Cost=DragNm*(Trial-Angle)+CuttingN*Distance(Trial)-Before;
            if (Cost<=Budget) Low=Trial;
            else High=Trial;
        }
        Angle=Low;
        return WorkJ()-Before;
    }
};
}
