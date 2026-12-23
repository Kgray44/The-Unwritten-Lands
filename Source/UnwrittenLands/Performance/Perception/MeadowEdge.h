#pragma once
#include <cmath>
#include <cstdint>

namespace Unwritten::Perception
{
// One island, one settled scan. No components, allocation or forecasting
// across a reset. The caller owns all skip gates and the original predicate.
class FMeadowEdge
{
    struct FKey { std::int32_t X,Y; };
    static constexpr unsigned Capacity=16;
    FKey Keys[Capacity]{};
    double Range{};
    unsigned Used{};
    bool Complete{};

public:
    void Begin(double RangeCm)
    {
        Range=RangeCm;
        Used=0;
        Complete=Range>=2000. && Range<=6200.;
    }

    // Called only for absent, rejected keys inside the existing square.
    // The closest center outside that square is at least Range+900+600
    // away, well beyond a suppressed movement of less than 100 cm.
    void Reject(std::int32_t X,std::int32_t Y,double Distance,double Ahead)
    {
        if (!Complete) return;
        if (!(Distance>=0.) || !std::isfinite(Distance) || !std::isfinite(Ahead))
        {
            Complete=false;
            return;
        }
        // A unit look can rotate by a chord < sqrt(.008) < .09. The
        // maximum change of Ahead+.15*Distance is .09*Distance+115.
        if (Distance>Range+1000.001 ||
            (Distance>2850.001 && Ahead+.15*Distance < -115.001-.09*Distance)) return;
        if (Used==Capacity) { Complete=false; return; }
        Keys[Used++]={X,Y};
    }

    // Wake the ordinary budgeted scan. Never admit or retire a key here.
    // Call only when the original code would skip a settled update.
    template<class Predicate>
    bool Wake(double RangeCm,const Predicate& Eligible) const
    {
        if (!Complete || Range!=RangeCm) return true;
        for (unsigned I=0;I<Used;++I)
            if (Eligible(Keys[I].X,Keys[I].Y)) return true;
        return false;
    }
    unsigned Count() const { return Used; }
};
}
