#include "WildwoodStudio/StudioWaveActionPreview.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio;
using namespace WaveAction;
static Snapshot WindAt(const Domain& D,double T,double U,double Fetch,WaveActionPreview::SeedMode Mode){
    const auto C=WaveActionPreview::PriorCalibration(Mode);Snapshot S;S.Owner={D.World,D.Terrain,33,0};S.Seconds=T;S.CalibrationId=C.Identity();S.DomainId=D.GeometryIdentity();S.Winds.resize(D.Cells.size());
    for(std::size_t I=0;I<D.Cells.size();++I)if(D.Cells[I].Wet){
        auto& W=S.Winds[I];W.Valid=true;W.WX=U;W.FetchM=Fetch;
        if(Mode==WaveActionPreview::SeedMode::PublishedLinearPressurePrior)W.SeedEnergyRate=WaveActionLinearSeed::FromWind(W).value();
    }
    return S;
}
int main(){
    const auto D=BuildDomain(11,22,9,0.,0.,1.,[](double,double){return Hydro{true,true,3.,10.};}).value();
    using Mode=WaveActionPreview::SeedMode;const auto M=Mode::PublishedLinearPressurePrior;
    const auto U=FrictionVelocity(3.162277660168379).value(),V=FrictionVelocity(5.692099788303083).value();
    assert(WaveActionLinearSeed::DensityRate(4,V,5.692,0.)==0.);
    const double A=WaveActionLinearSeed::PhysicalSeedRate(0,U,3.162,0.),B=WaveActionLinearSeed::PhysicalSeedRate(0,V,5.692,0.);
    assert(A>0.&&B>A&&WaveActionLinearSeed::PhysicalSeedRate(0,0.,0.,0.)==0.);
    double SumA=0.,SumB=0.;for(int I=0;I<Bins;++I){SumA+=WaveActionLinearSeed::PhysicalSeedRate(I,U,3.162,0.);SumB+=WaveActionLinearSeed::PhysicalSeedRate(I,V,5.692,0.);}
    // SI magnitudes from the independent published-action conversion.
    assert(SumA>.00016&&SumA<.00017&&SumB>.0029&&SumB<.0031&&SumB<RhoA*V*V*5.692);
    WaveActionPreview::Session Calm,Start,NoSeed,NoFetch;
    assert(Calm.Begin(D,WindAt(D,0.,0.,12.,M),M)&&Start.Begin(D,WindAt(D,0.,0.,12.,M),M)&&NoSeed.Begin(D,WindAt(D,0.,0.,12.,Mode::None))&&NoFetch.Begin(D,WindAt(D,0.,0.,0.,M),M));
    assert(Start.Read()->InitialJ==0.&&Start.Read()->LinearPressurePrior&&!Start.Read()->MeasuredInland);
    assert(Start.Observe(WindAt(D,.25,5.692,12.,M))&&Start.Read()->CurrentJ==0.); // new wind cannot change elapsed calm
    assert(Start.Observe(WindAt(D,.50,5.692,12.,M)));
    const auto P=Start.Read().value();assert(P.CurrentJ>0.&&P.LinearSeedJ>0.&&P.ExponentialWindJ<1.e-12&&P.InitialJ==0.);
    assert(Start.Observe(WindAt(D,.75,5.692,12.,M)));
    const auto Q=Start.Read().value();assert(Q.ExponentialWindJ>0.&&Q.CurrentJ>P.CurrentJ&&std::abs(Q.WindJ-Q.LinearSeedJ-Q.ExponentialWindJ)<1.e-9);
    assert(Q.LinearSeedJ<Q.WindJ&&Q.CurrentJ>0.&&Q.LiteraturePriorOnly&&!Q.VisualCueQualified);
    assert(Calm.Observe(WindAt(D,.25,0.,12.,M))&&Calm.Observe(WindAt(D,.50,0.,12.,M))&&Calm.Read()->CurrentJ==0.);
    assert(NoSeed.Observe(WindAt(D,.25,5.692,12.,Mode::None))&&NoSeed.Observe(WindAt(D,.50,5.692,12.,Mode::None))&&NoSeed.Read()->CurrentJ==0.);
    assert(NoFetch.Observe(WindAt(D,.25,5.692,0.,M))&&NoFetch.Observe(WindAt(D,.50,5.692,0.,M))&&NoFetch.Read()->CurrentJ==0.);
    auto Wrong=WindAt(D,1.,5.692,12.,M);Wrong.Winds[0].SeedEnergyRate[0]*=2.;assert(!Start.Observe(Wrong)&&Start.Failed());
    std::puts("PASS linear-pressure wave initiation: published SI source, causal calm transition, stress-bounded separate energy ledger and no default seed");
}
