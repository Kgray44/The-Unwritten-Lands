#if !defined(UE_BUILD_DEVELOPMENT)
#include "../FieldPortrait.h"
#include <cassert>
#include <limits>

int main()
{
    using P=FieldKit::PortraitPlane;
    constexpr P::Eye Near{175.,1.},Far{179.,1.},Away{180.,49.};
    assert(P::Select(Near,Far,1.,105.,240.)==0);
    assert(P::Select(Far,Near,1.,105.,240.)==1);
    assert(P::Select({179.,0.},Near,1.,105.,240.)==0);
    assert(P::Select({179.,.81},Near,1.,105.,240.)==1);
    assert(P::Select(Away,Away,1.,105.,240.)==-1);
    assert(P::Select(Near,Far,.44,105.,240.)==-1);
    assert(P::Select(Near,Far,-1.,105.,240.)==-1);
    assert(P::Select(Near,Far,1.,105.,175.)==-1);
    assert(P::Select(Near,Far,1.,105.,171.)==-1);
    assert(P::Select({30.,0.},Away,1.,200.,40.)==0);
    assert(P::Select({29.99,0.},Away,1.,200.,40.)==-1);
    assert(P::Select({1000.,0.},Away,1.,24.,2000.)==-1);
    assert(P::Select({100.,1.},Away,1.,200.,200.)==-1);
    const double Invalid=std::numeric_limits<double>::quiet_NaN();
    assert(P::Select({175.,Invalid},Away,1.,105.,240.)==-1);
    assert(P::Select(Near,Far,Invalid,105.,240.)==-1);
    // Yaw and apparent spacing at three lateral scales. Aim the optical
    // axis through one pivot. Its depth must win even if the other eye
    // lies closer in camera space. Test all three supported fitted widths.
    int Cases=0;
    for (double Scale : {.935,1.,1.075})
    for (int Angle=-55; Angle<=55; ++Angle)
    for (double Depth : {55.,110.,175.,400.,750.})
    for (double Mm : {24.,50.,85.,105.,135.,200.})
    {
        const double Theta=Angle*.017453292519943295;
        const double Width=Depth*36./Mm;
        const double Gap=2.*P::Side*Scale;
        const double Spacing=Gap*std::cos(Theta);
        const P::Eye Centre{Depth,0.},Other{Depth+Gap*std::sin(Theta),Spacing*Spacing};
        assert(P::Select(Centre,Other,std::cos(Theta),Mm,Depth+15.)==(Width<=1200. ? 0 : -1));
        assert(P::Select(Other,Centre,std::cos(Theta),Mm,Depth+15.)==(Width<=1200. ? 1 : -1));
        Cases+=2;
    }
    assert(Cases==19980);
    // Three-quarter portraits centred between the two fitted eyes.
    for (double Scale : {.935,1.,1.075})
    for (int Angle=25; Angle<=45; ++Angle)
    {
        const double Theta=Angle*.017453292519943295;
        const double Offset=P::Side*Scale*std::sin(Theta);
        const double Miss=P::Side*Scale*std::cos(Theta);
        const P::Eye Front{175.-Offset,Miss*Miss},Back{175.+Offset,Miss*Miss};
        assert(P::Select(Front,Back,std::cos(Theta),55.,185.)==0);
        assert(P::Select(Back,Front,std::cos(Theta),55.,185.)==1);
        Cases+=2;
    }
    assert(Cases==20106);
}
#endif
