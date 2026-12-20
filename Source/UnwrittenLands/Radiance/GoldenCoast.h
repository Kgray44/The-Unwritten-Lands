#pragma once
#include <algorithm>
#include <cmath>

namespace Radiance
{
// Presentation only. Sample the existing sky clock even when a second
// selection interrupts the first. No edits to the weather snapshot.
class FGoldenCoast
{
    double Epoch=0.;
    float Duration=0.f,From=0.f,To=0.f;

    static float Smooth(float T)
    {
        T=std::clamp(T,0.f,1.f);
        return T*T*(3.f-2.f*T);
    }
    float Offset(double Time) const
    {
        if (!(Duration>0.f) || !std::isfinite(Time)) return 0.f;
        const float T=Smooth(float((Time-Epoch)/Duration)/.85f);
        return From+(To-From)*T;
    }

public:
    void Reset(){ *this=FGoldenCoast{}; }

    // Call on every accepted selection, including transitions away. Caller
    // admits only the stock Wildwood face, its existing temperature-enabled
    // primary key and a fixed solo review arm. Reset on loss of eligibility.
    template<class Transition>
    void Select(const Transition& Next,bool StockGolden,float WoodlandWarmth)
    {
        if (!std::isfinite(Next.Epoch) || !std::isfinite(Next.Duration) ||
            Next.Duration<=0.f || !std::isfinite(WoodlandWarmth) || Next.Epoch<Epoch)
        {
            Reset();
            return;
        }
        From=Offset(Next.Epoch);
        Epoch=Next.Epoch;
        Duration=Next.Duration;
        const auto& Target=Next.To;
        const bool Match=StockGolden && Next.Slot==1 && Target.Kelvin==5300.f &&
            Target.Elevation==9.f && Target.Yaw==157.f && Target.Light==8.f &&
            Target.Rain==0.f && Target.Moon==0.f && Target.CloudCover==-.2f &&
            Target.CloudDensity==.008f;
        To=Match ? 950.f*std::clamp(WoodlandWarmth,0.f,1.f) : 0.f;
    }

    // Feed the unmodified ClimateAt result, never the last light readback.
    float Kelvin(double Time,float Authored,float Rain,float Moon) const
    {
        if (!(Authored>4350.f && Authored<=10000.f && Rain>=0.f && Rain<=1.f &&
              Moon>=0.f && Moon<=1.f) || Time<Epoch) return Authored;
        const float Dry=1.f-Smooth((Rain-.05f)/.45f);
        const float Day=1.f-Smooth(Moon/.5f);
        return std::max(4350.f,Authored-Offset(Time)*Dry*Day);
    }
};
}
