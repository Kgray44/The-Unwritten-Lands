#include "Atmosphere/LivingField.h"
#include "WildwoodStudio/StudioControlledGustFront.h"
#include <cassert>
#include <cmath>
#include <optional>
int main(){
    namespace Front=WildwoodStudio::ControlledGustFront;
    Atmosphere::Query Q;Q.Id={1,2,3,0};Q.Seed=17;Q.Seconds=12.;
    Q.Horizontal={3.,1.,0.};Q.Prevailing=Q.Horizontal;Q.Position={0.,0.,50.5};
    const auto Flat=[](double,double)->std::optional<double>{return 50.;};
    const auto Same=[](double A,double B){return std::abs(A-B)<1.e-9;};
    const double U=std::sqrt(10.);
    assert(Q.GustFractionMax==.12);
    for(double Envelope : {0.,.25,.65,1.}){
        Q.Gust=Envelope;Q.GustFractionMax=.12;
        const auto Gentle=Atmosphere::Sample(Q,Flat);
        Q.GustFractionMax=Front::StrongFraction;
        const auto Strong=Atmosphere::Sample(Q,Flat);
        assert(Gentle.Valid&&Strong.Valid);
        assert(Same(Gentle.Wind.Length(),U*(1.+.12*Envelope)));
        assert(Same(Strong.Wind.Length(),U*(1.+Front::StrongFraction*Envelope)));
        assert(Same(Strong.GustMs,U*Front::StrongFraction*Envelope));
        assert(Same(Strong.ReferenceWind.Length(),U));
    }
    Q.CanopyKnown=true;Q.CanopyShade=.7;Q.CanopyHeightM=18.;
    const auto Sheltered=Atmosphere::Sample(Q,Flat);
    assert(Sheltered.Valid&&Sheltered.Wind.Length()<U*(1.+Front::StrongFraction));
    Q.Horizontal={0.,0.,0.};Q.Prevailing=Q.Horizontal;
    const auto Calm=Atmosphere::Sample(Q,Flat);
    assert(Calm.Valid&&Same(Calm.Wind.Length(),0.)&&Same(Calm.GustMs,0.));
    Q.GustFractionMax=1.01;assert(!Atmosphere::Sample(Q,Flat).Valid);
    Q.GustFractionMax=-.001;assert(!Atmosphere::Sample(Q,Flat).Valid);
}
