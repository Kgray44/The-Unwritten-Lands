#include "WildwoodStudio/StudioWaveActionPreview.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio;
using namespace WaveAction;
static Snapshot WindAt(const Domain& D,double T,double WX,double Fetch){
    const auto C=WaveActionPreview::PriorCalibration();Snapshot S;S.Owner={D.World,D.Terrain,33,0};S.Seconds=T;S.CalibrationId=C.Identity();S.DomainId=D.GeometryIdentity();S.Winds.resize(D.Cells.size());
    for(std::size_t I=0;I<D.Cells.size();++I)if(D.Cells[I].Wet){auto& W=S.Winds[I];W.Valid=true;W.WX=WX;W.FetchM=Fetch;}
    return S;
}
int main(){
    const auto D=BuildDomain(11,22,9,0.,0.,1.,[](double,double){return Hydro{true,true,3.,10.};}).value();
    const auto C=WaveActionPreview::PriorCalibration();
    const auto Still=WaveActionPreview::InitialPrior(D,WindAt(D,0.,0.,12.)).value();
    const auto Bank=WaveActionPreview::InitialPrior(D,WindAt(D,0.,3.162,0.)).value();
    const auto Short=WaveActionPreview::InitialPrior(D,WindAt(D,0.,3.162,.5)).value();
    const auto Long=WaveActionPreview::InitialPrior(D,WindAt(D,0.,3.162,12.)).value();
    const auto Strong=WaveActionPreview::InitialPrior(D,WindAt(D,0.,5.692,12.)).value();
    assert(TotalEnergy(D,Still)==0.&&TotalEnergy(D,Bank)==0.);
    assert(TotalEnergy(D,Long)>TotalEnergy(D,Short)&&TotalEnergy(D,Strong)>TotalEnergy(D,Long));
    WaveActionPreview::Session X,Y,Z;
    assert(X.Begin(D,WindAt(D,0.,3.162,12.))&&Y.Begin(D,WindAt(D,0.,3.162,12.))&&Z.Begin(D,WindAt(D,0.,0.,12.)));
    const auto Initial=X.Read().value();assert(Initial.LiteraturePriorOnly&&!Initial.MeasuredInland&&!Initial.VisualCueQualified&&Initial.SpectralRGBA.size()==D.Cells.size()*Bins&&Initial.Width==90&&Initial.Height==9);
    assert(X.Observe(WindAt(D,.25,5.692,12.))&&Y.Observe(WindAt(D,.25,3.162,12.)));
    // Prior owner alone drives elapsed interval. New stronger field cannot
    // change action before the owner sample actually arrives.
    assert(X.Read()->SpectralRGBA==Y.Read()->SpectralRGBA&&X.ForceTime()==0.);
    assert(X.Observe(WindAt(D,.50,5.692,12.))&&Y.Observe(WindAt(D,.50,3.162,12.)));
    const auto SX=X.Read().value(),SY=Y.Read().value();
    assert(SX.WindJ>SY.WindJ&&SX.InitialJ==SY.InitialJ&&SX.CurrentJ>SY.CurrentJ&&X.ForceTime()==.25);
    assert(Z.Observe(WindAt(D,.25,5.692,12.))&&Z.Observe(WindAt(D,.50,5.692,12.))&&Z.Read()->CurrentJ==0.); // no fabricated ongoing seeding
    const auto Fine=X.Pixel(4,4,.0001,0.,0.,.0001),Coarse=X.Pixel(4,4,1.,0.,0.,1.);
    assert(Fine&&Coarse&&Fine->ResolvedVariance>Coarse->ResolvedVariance&&Fine->UnresolvedVariance<Coarse->UnresolvedVariance);
    assert(std::abs((Fine->ResolvedVariance+Fine->UnresolvedVariance)-(Coarse->ResolvedVariance+Coarse->UnresolvedVariance))<1.e-10);
    assert(!X.Observe(WindAt(D,2.,5.692,12.))&&X.Failed()&&!X.Read()); // no gap catch-up or reseed
    auto Invalid=WindAt(D,0.,3.162,12.);Invalid.Winds[0].SeedEnergyRate[0]=.01;assert(!WaveActionPreview::InitialPrior(D,Invalid));
    assert(C.ZeroSeedDeclared&&C.Authority==CalibrationAuthority::ResearchPrior);
    std::puts("PASS wave-action prior preview: finite fetch, causal owner, no reseed, directional energy and explicit hold");
}
