#pragma once

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace Hearth::Tea
{
// Elapsed game-state seconds. The hand carries no food, heat or entitlement.
constexpr int Stop=211,Clear=212;
inline int Minute(double X,double Y,double Z)
{
    // Pick the real 30 cm kettle top. The bail is 5 x 18 cm, with a small
    // tolerance for remapped controller aim. Contact is on the handle.
    if (!std::isfinite(X+Y+Z) || std::abs(X)>5. || std::abs(Y)>10. ||
        std::abs(Z-30.)>.25) return 0;
    return Y< -1.4 ? 1 : Y<4.2 ? 3 : 5;
}
inline int Left(double Start,double Now,int Duration)
{
    if (!std::isfinite(Start) || !std::isfinite(Now) || Start<0. || Now<Start ||
        (Duration!=60 && Duration!=180 && Duration!=300)) return -1;
    return int(std::ceil(std::max(0.,Duration-(Now-Start))));
}
// A display can rest at an end stop; malformed time never drives it outside the handle.
constexpr double Track(int Seconds){return -7.+14.*std::clamp(Seconds,0,300)/300.;}
constexpr int Position(int Seconds,bool Still)
{
    Seconds=std::clamp(Seconds,0,300);
    return Still && Seconds>0 ? ((Seconds+59)/60)*60 : Seconds;
}

// Flush copper work on the existing wooden grip. All z values relative to
// the top at 29 cm. A separate, sliding leaf fits below the 30 cm envelope.
struct V {double X,Y,Z;};
enum class Tone {Blue,Brass,Ivory,Ember};
template<class Emit>
void Dial(bool Hand,Emit Put)
{
    using T=Tone;
    auto Quad=[&](T Colour,V A,V B,V C,V D){
        Put(Colour,A,B,C);
        Put(Colour,A,C,D);
    };
    auto Rect=[&](T Colour,double X,double Y,double Z,double W,double L){
        Quad(Colour,{X-W,Y-L,Z},{X+W,Y-L,Z},{X+W,Y+L,Z},{X-W,Y+L,Z});
    };
    if (Hand)
    {
        // Four angled faces meet the midrib. The bright vein is visible
        // from either long side without a second light or billboard.
        const V A{-.94,0.,.31},B{0.,-.46,.36},C{.94,0.,.31},D{0.,.46,.36},Hub{0.,0.,.78};
        Put(T::Brass,A,B,Hub); Put(T::Ember,B,C,Hub);
        Put(T::Ivory,C,D,Hub); Put(T::Brass,D,A,Hub);
        Put(T::Blue,C,B,A); Put(T::Blue,A,D,C);
        const V P{-.12,-.1,.035},Q{.12,-.1,.035},R{.12,.1,.035},S{-.12,.1,.035};
        auto High=[](V P0){return V{P0.X,P0.Y,.39};};
        auto Side=[&](V U,V W){Quad(T::Brass,U,W,High(W),High(U));};
        Side(P,Q); Side(Q,R); Side(R,S); Side(S,P);
        return;
    }
    Rect(T::Blue,0.,0.,.035,2.26,8.61);
    for (double Sign:{-1.,1.})
    {
        Rect(T::Brass,Sign*2.19,0.,.07,.055,8.52);
        Rect(T::Brass,0.,Sign*8.49,.07,2.13,.06);
        Rect(T::Brass,Sign*.44,0.,.095,.055,7.62);
        for (int I=0;I<=20;++I)
        {
            const bool Major=I%4==0;
            Rect(Major ? T::Ivory : T::Brass,Sign*.94,Track(I*15),.1,Major ? .27 : .12,Major ? .055 : .035);
        }
        for (int N:{1,3,5})
        {
            const double Y=Track(60*N);
            for (int I=0;I<N;++I)
            {
                const double Vary=Y+(I-(N-1)*.5)*.44;
                const double X=Sign*1.67;
                Quad(T::Ember,{X-.26,Vary,.13},{X,Vary-.15,.13},{X+.26,Vary,.13},{X,Vary+.15,.13});
            }
        }
    }
    // A dark centre groove for the slider and the foot of the release.
    Rect(T::Brass,0.,-7.,.18,.24,.24);
    Rect(T::Ivory,0.,7.68,.18,.23,.1);
}
}
