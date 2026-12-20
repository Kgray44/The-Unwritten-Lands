// C++20 standalone, assertions enabled. cm, s, m/s.
#include "Verdant/Zephyr/Billow.h"
#include <cassert>
#ifdef NDEBUG
#error Enable assertions
#endif
namespace B=Verdant::Zephyr::Billow;
int main()
{
    const auto pool=[](B::Point p){return p.Z;};
    for (double head:{10.14493,9.33162,8.97512})
    for (bool mist:{true,false})
    {
        B::Point reference{};
        for (int hz:{24,60,120})
        {
            B::Flight f;
            f.Start({10.,20.,0.},{1.,0.,0.},head,.5,1.,.4,mist ? 2.15 : .96,mist);
            const double dt=1./hz;
            B::Shape shape{};
            for (int i=0;i<=hz/4;++i)
                shape=f.Step(i*dt,dt,{6.,2.,0.},.5,pool);
            assert(shape.Density>0. && shape.P.Z>0.);
            if (hz==24) reference=shape.P;
            else assert((reference-shape.P).Length2()<1.e-12);
            const auto last=f.P;
            f.Step(.25+dt,dt,{-6.,-2.,0.},.5,pool);
            assert((f.P-last).Length2()<30.*30.);
            assert(f.Step(.25+2*dt,dt,{},0.,[](B::Point){return 0.;}).Density==0.);
            assert(f.Step(.25+3*dt,dt,{},0.,pool).Density==0.);
        }
        B::Flight f;
        f.Start({},{1.,0.,0.},head,.9,1.,.4,2.,mist);
        assert(f.Step(.24,.04,{},0.,pool).Density==0. && f.Age<0.);
        f.Start({},{1.,0.,0.},head,.9,1.,.4,2.,mist);
        f.Step(.02,.04,{},0.,pool);
        assert(f.Step(.14,.04,{},0.,pool).Density==0. && f.Age<0.);
    }
}
