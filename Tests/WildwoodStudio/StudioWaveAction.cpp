#include "WildwoodStudio/StudioWaveAction.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::WaveAction;
static bool Near(double A,double B,double T=1.e-8){return std::abs(A-B)<=T*std::max(1.,std::abs(A));}
static auto Basin(){
    return BuildDomain(11,22,9,0.,0.,1.,[](double,double){return Hydro{true,true,3.,10.};}).value();
}
static Snapshot WindAt(const Domain& D,const Calibration& C,double T,double U,double Fetch=12.){
    Snapshot S;S.Owner={D.World,D.Terrain,33,0};S.Seconds=T;S.CalibrationId=C.Identity();S.DomainId=D.GeometryIdentity();S.Winds.resize(D.Cells.size());
    for(std::size_t I=0;I<D.Cells.size();++I)if(D.Cells[I].Wet){auto& W=S.Winds[I];W.Valid=true;W.WX=U;W.FetchM=Fetch;}
    return S;
}
static void CheckBudget(const Ledger& L){
    assert(Near(L.FinalJ,L.InitialJ-L.BoundaryJ-L.ShoreJ-L.ViscousJ+L.WindJ-L.SaturationJ));
}
int main(){
    const auto D=Basin();const Calibration C{19,CalibrationAuthority::ResearchPrior,.008,true};
    assert(C.Valid()&&D.Valid());
    const auto U=FrictionVelocity(3.162277660168379),V=FrictionVelocity(5.692099788303083);
    assert(U&&V&&*V>*U&&*U>0.&&*V<1.);
    assert(FrictionVelocity(0.).value()==0.&&!FrictionVelocity(11.));
    assert(WindGrowth(0,*V,5.692099788303083,0.)>WindGrowth(0,*U,3.162277660168379,0.));
    assert(WindGrowth(4,*V,5.692099788303083,0.)==0.);
    assert(ViscousRate(0)>ViscousRate(Bins-1)&&Group(0)<Group(Bins-1)&&!Deep(Bins-1,.2)&&Deep(0,.2));
    std::vector<Spectrum> Initial(D.Cells.size());
    auto S=Initialize(D,C,0.,Initial).value();
    auto L=Advance(D,C,S,WindAt(D,C,0.,5.692099788303083),.25).value();
    assert(L.InitialJ==0.&&L.FinalJ==0.&&L.WindJ==0.); // no fabricated seed
    Initial[D.Index(4,4)][0]=.000001;
    auto Q=Initialize(D,C,0.,Initial).value();
    L=Advance(D,C,Q,WindAt(D,C,0.,0.),.25).value();CheckBudget(L);
    assert(L.BoundaryJ==0.&&L.ShoreJ==0.&&L.WindJ==0.&&L.ViscousJ>0.);
    assert(Near(L.FinalJ,L.InitialJ*std::exp(-ViscousRate(0)*.25)));
    assert(Q.Action[D.Index(5,4)][0]>0.&&Q.Action[D.Index(4,5)][0]>0.);
    assert(Q.Action[D.Index(6,4)][0]==0.&&Q.Action[D.Index(3,4)][0]==0.); // causal transport
    auto Detailed=Initialize(D,C,0.,Initial).value();CellBandGrid Detail;
    auto DL=Advance(D,C,Detailed,WindAt(D,C,0.,0.),.25,&Detail).value();CheckBudget(DL);
    assert(Detailed.Action==Q.Action&&Detail.size()==D.Cells.size());
    double InJ=0.,OutJ=0.,FinalJ=0.;for(const auto& Rows:Detail)for(const auto& Row:Rows){assert(Row.Valid());InJ+=Row.IncomingJ;OutJ+=Row.OutgoingJ;FinalJ+=Row.FinalJ;}
    assert(Near(InJ,OutJ)&&Near(FinalJ,DL.FinalJ)&&InJ>0.);
    assert(Detail[D.Index(4,4)][0].OutgoingJ>0.&&Detail[D.Index(5,4)][0].IncomingJ>0.);
    assert(Detail[D.Index(4,4)][1].InitialJ==0.&&Detail[D.Index(4,4)][1].FinalJ==0.);

    auto Gentle=Initialize(D,C,0.,Initial).value(),Strong=Gentle;
    for(int Step=0;Step<16;++Step){
        auto G0=Advance(D,C,Gentle,WindAt(D,C,Gentle.Seconds,3.162277660168379),.25).value();
        auto G1=Advance(D,C,Strong,WindAt(D,C,Strong.Seconds,5.692099788303083),.25).value();
        CheckBudget(G0);CheckBudget(G1);assert(G1.WindJ>=G0.WindJ);
    }
    assert(TotalEnergy(D,Strong.Action)>TotalEnergy(D,Gentle.Action));
    auto Pre=Strong.Action;const auto T=Strong.Seconds;
    assert(!Advance(D,C,Strong,WindAt(D,C,T-.25,5.),.25)&&Strong.Action==Pre&&Strong.Seconds==T);
    assert(!Advance(D,C,Strong,WindAt(D,C,T,5.),.5)&&Strong.Action==Pre);
    auto Shift=D;Shift.OriginX+=1.;assert(!Advance(Shift,C,Strong,WindAt(Shift,C,T,5.),.25));
    auto ChangedC=C;ChangedC.SaturationB=.009;assert(!Advance(D,ChangedC,Strong,WindAt(D,ChangedC,T,5.),.25));
    auto Barrier=D;Barrier.Cells[Barrier.Index(4,4)].EastOpen=false;
    auto Block=Initialize(Barrier,C,0.,Initial).value();
    L=Advance(Barrier,C,Block,WindAt(Barrier,C,0.,0.),.25).value();CheckBudget(L);
    assert(L.ShoreJ>0.&&Block.Action[Barrier.Index(5,4)][0]==0.);
    auto NoFetch=Initialize(D,C,0.,Initial).value();
    L=Advance(D,C,NoFetch,WindAt(D,C,0.,5.,0.),.25).value();assert(L.WindJ==0.);
    const Calibration Seeded{20,CalibrationAuthority::ResearchPrior,.008,false};
    auto New=Initialize(D,Seeded,0.,std::vector<Spectrum>(D.Cells.size())).value();
    auto Winds=WindAt(D,Seeded,0.,5.692099788303083);Winds.Winds[D.Index(4,4)].SeedEnergyRate[0]=100.;
    L=Advance(D,Seeded,New,Winds,.25).value();CheckBudget(L);assert(L.WindJ>0.&&L.WindJ<=L.MaxStressWorkWm2*.25*D.Dx*D.Dx+1.e-10);
    auto Huge=Initial;Huge[D.Index(4,4)][0]=.1;auto Cap=Initialize(D,C,0.,Huge).value();
    L=Advance(D,C,Cap,WindAt(D,C,0.,0.),.25).value();assert(L.SaturationJ>0.);CheckBudget(L);
    const auto A=Slopes(D,Cap,4,4);assert(A&&(*A)[0]>=0.&&.5*(*A)[0]*(*A)[0]<=C.SaturationB*LogBandWidth(0)+1.e-9);
    const auto Fine=Partition(*A,.0001,0.,0.,.0001),Coarse=Partition(*A,1.,0.,0.,1.);
    assert(Fine&&Coarse&&Fine->ResolvedVariance>Coarse->ResolvedVariance&&Fine->UnresolvedVariance<Coarse->UnresolvedVariance);
    assert(Near(Fine->ResolvedVariance+Fine->UnresolvedVariance,Coarse->ResolvedVariance+Coarse->UnresolvedVariance));

    const auto Edge=BuildDomain(11,22,9,0.,0.,1.,[](double X,double){return Hydro{true,X<5.,X<5.?3.:0.,10.};}).value();
    assert(Edge.Valid()&&!Edge.Cells[Edge.Index(4,4)].Wet&&!Edge.Cells[Edge.Index(3,4)].EastOpen);
    WildwoodStudio::SurfaceWind::Field Air;assert(Air.Build(4.,4.,12.,[](double X,double Y,double T){return WildwoodStudio::SurfaceWind::Node{true,true,{11,22,33,0},T,X,Y,3.,1.,0.,12.};},4.));
    const auto Read=[](double,double){return Hydro{true,true,3.,10.};};
    const auto Never=[](double,double,const Wind&)->std::optional<Spectrum>{return {};};
    const auto Actual=FromOwner(D,Air,C,Read,Never);assert(Actual&&Actual->Seconds==12.&&Actual->Winds[D.Index(4,4)].WX==3.&&Actual->Winds[D.Index(4,4)].FetchM==24.);
    assert(!FromOwner(D,Air,Seeded,Read,Never)); // missing seed calibration cannot masquerade as zero
    std::puts("PASS short-wave action: transport, owner stress, causal growth, decay, fetch, shore, provenance and ledger");
}
