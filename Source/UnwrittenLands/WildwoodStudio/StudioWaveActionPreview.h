#pragma once
#include "StudioWaveAction.h"
#include "StudioWaveActionLinearSeed.h"
#include <utility>
namespace WildwoodStudio::WaveActionPreview {
using namespace WaveAction;
// Hwang & Wang (2001), JPO 31, 1346-1360, equilibrium/saturation
// directional spectra, and Phillips (1985), JFM 156, 505-531.
// Explicit theoretical initialization only; never a measured inland spectrum.
inline constexpr double EquilibriumB=.052,SaturationB=.0046;
inline constexpr std::uint64_t PriorsId=0x4857504831393835ull; // explicit model identity
enum class SeedMode {None,PublishedLinearPressurePrior};
inline Calibration PriorCalibration(SeedMode M=SeedMode::None){
    return {M==SeedMode::None?PriorsId:WaveActionLinearSeed::ResearchId,CalibrationAuthority::ResearchPrior,.008,M==SeedMode::None};
}
inline bool SeedMatches(const Domain& D,const Snapshot& W,SeedMode Mode){
    if(W.Winds.size()!=D.Cells.size())return false;
    for(std::size_t J=0;J<D.Cells.size();++J){
        Spectrum Want{};
        if(D.Cells[J].Wet&&Mode==SeedMode::PublishedLinearPressurePrior){const auto A=WaveActionLinearSeed::FromWind(W.Winds[J]);if(!A)return false;Want=*A;}
        if(W.Winds[J].SeedEnergyRate!=Want)return false;
    }
    return true;
}
inline std::optional<std::vector<Spectrum>> InitialPrior(const Domain& D,const Snapshot& W,SeedMode Mode=SeedMode::None){
    const auto C=PriorCalibration(Mode);
    if(!D.Valid()||!W.Owner.Valid()||W.Owner.World!=D.World||W.Owner.Terrain!=D.Terrain||
       W.DomainId!=D.GeometryIdentity()||W.CalibrationId!=C.Identity()||!SeedMatches(D,W,Mode))return {};
    std::vector<Spectrum> Out(D.Cells.size());
    for(std::size_t J=0;J<D.Cells.size();++J){
        if(!D.Cells[J].Wet)continue;
        const auto& Air=W.Winds[J];const double Speed=std::hypot(Air.WX,Air.WY);
        if(!Air.Valid||!In(Speed,0.,10.)||!In(Air.FetchM,0.,24.)||(C.ZeroSeedDeclared&&std::any_of(Air.SeedEnergyRate.begin(),Air.SeedEnergyRate.end(),[](double V){return V!=0.;})))return {};
        if(Speed<.01||Air.FetchM<.5)continue;
        const auto U=FrictionVelocity(Speed);if(!U)return {};
        std::array<double,Directions> weights{};double Sum=0.;
        // Phillips cos^(1/2) directional prior, normalized once; no added gain.
        for(int Dn=0;Dn<Directions;++Dn){
            const double Cos=(Air.WX*std::cos(Angle(Dn))+Air.WY*std::sin(Angle(Dn)))/Speed;
            weights[std::size_t(Dn)]=std::sqrt(std::max(0.,Cos));Sum+=weights[std::size_t(Dn)];
        }
        if(!(Sum>0.))return {};
        for(int I=0;I<Bins;++I){
            if(!Deep(I,D.Cells[J].DepthM))continue;
            const double Bk=std::min(SaturationB,EquilibriumB*(*U)*std::sqrt(K(I)/G));
            const double TargetVariance=Bk*LogBandWidth(Band(I))*weights[std::size_t(I%Directions)]/Sum;
            // The equilibrium spectrum is an upper initial-state prior.
            // Finite actual known fetch supplies a conservative group travel
            // time; net growth rate defines a one-time exponential fill.
            // This is not a measured fetch-law nor a repeated source term.
            const double Net=std::max(0.,WindGrowth(I,*U,Air.WX,Air.WY)-ViscousRate(I));
            const double Fill=-std::expm1(-Net*Air.FetchM/Group(I));
            Out[J][std::size_t(I)]=TargetVariance*Fill*EnergyPerSlopeVariance(I)/Omega(I);
        }
    }
    return Out;
}
struct Output {
    int Side=0,Width=0,Height=0;double Seconds=0.,InitialJ=0.,CurrentJ=0.;
    double WindJ=0.,LinearSeedJ=0.,ExponentialWindJ=0.,ViscousJ=0.,SaturationJ=0.,ShoreJ=0.,BoundaryJ=0.;
    // 10 RGBA texels per cell, 40 directional peak slopes. Separate wet
    // mask provides the validity authority; not a fabricated shader output.
    std::vector<float> SpectralRGBA, WetMask;
    std::uint64_t DomainId=0,PriorId=0;
    bool LiteraturePriorOnly=true,MeasuredInland=false,FlowSolved=false,VisualCueQualified=false,LinearPressurePrior=false;
};
class Session {
    Domain Fixed;
    Snapshot Previous;
    State Current;
    Ledger Total;
    bool TrackLocal=false;CellBandGrid Interval;Snapshot IntervalForce;
    double LastForcingSeconds=0.;
    bool Started=false,Held=false;
    SeedMode Mode=SeedMode::None;
public:
    bool Begin(const Domain& D,const Snapshot& At,SeedMode Selection=SeedMode::None,bool LocalReadback=false){
        if(Started||Held)return false;
        const auto C=PriorCalibration(Selection);auto Prior=InitialPrior(D,At,Selection);if(!Prior)return false;
        auto S=Initialize(D,C,At.Seconds,*Prior);if(!S||!Compatible(D,C,*S,At,.25))return false;
        Fixed=D;Previous=At;Current=std::move(*S);Total.InitialJ=Total.FinalJ=TotalEnergy(Fixed,Current.Action);LastForcingSeconds=At.Seconds;Mode=Selection;TrackLocal=LocalReadback;Started=true;return true;
    }
    bool Observe(const Snapshot& At){
        if(!Started||Held)return false;
        const auto C=PriorCalibration(Mode);const double Gap=At.Seconds-Current.Seconds;
        auto Candidate=Current;Candidate.Seconds=At.Seconds;
        if(!In(Gap,1.e-5,1.)||!SeedMatches(Fixed,At,Mode)||!Compatible(Fixed,C,Candidate,At,.25)){Held=true;return false;}
        Candidate.Seconds=Current.Seconds;
        const int N=static_cast<int>(std::ceil(Gap/.25));const double Dt=Gap/double(N);
        auto Acc=Total;CellBandGrid LocalAcc;
        // Integrate elapsed accepted interval using only the previous owner
        // sample (zero-order hold). New sample never drives past action.
        // Numerical substep clock is distinct from the actual forcing time.
        for(int J=0;J<N;++J){
            auto Force=Previous;Force.Seconds=Candidate.Seconds;
            CellBandGrid LocalStep;
            const auto L=Advance(Fixed,C,Candidate,Force,Dt,TrackLocal?&LocalStep:nullptr);if(!L){Held=true;return false;}
            if(TrackLocal){
                if(J==0)LocalAcc=std::move(LocalStep);
                else for(std::size_t CellIndex=0;CellIndex<LocalStep.size();++CellIndex)for(int B=0;B<Bands;++B){
                    auto& A=LocalAcc[CellIndex][std::size_t(B)];const auto& Z=LocalStep[CellIndex][std::size_t(B)];
                    A.FinalJ=Z.FinalJ;A.IncomingJ+=Z.IncomingJ;A.OutgoingJ+=Z.OutgoingJ;A.BoundaryJ+=Z.BoundaryJ;A.ShoreJ+=Z.ShoreJ;A.ViscousJ+=Z.ViscousJ;A.LinearJ+=Z.LinearJ;A.ExponentialJ+=Z.ExponentialJ;A.SaturationJ+=Z.SaturationJ;
                }
            }
            Acc.WindJ+=L->WindJ;Acc.LinearSeedJ+=L->LinearSeedJ;Acc.ExponentialWindJ+=L->ExponentialWindJ;Acc.ViscousJ+=L->ViscousJ;Acc.SaturationJ+=L->SaturationJ;Acc.ShoreJ+=L->ShoreJ;Acc.BoundaryJ+=L->BoundaryJ;
            Acc.FinalJ=L->FinalJ;Acc.MaxStressWorkWm2=std::max(Acc.MaxStressWorkWm2,L->MaxStressWorkWm2);
        }
        const double Want=Acc.InitialJ+Acc.WindJ-Acc.ViscousJ-Acc.SaturationJ-Acc.ShoreJ-Acc.BoundaryJ;
        if(!Finite(Acc.FinalJ)||std::abs(Acc.FinalJ-Want)>1.e-8*std::max(1.,Acc.InitialJ+Acc.WindJ)){Held=true;return false;}
        if(TrackLocal){
            for(const auto& CellRows:LocalAcc)for(const auto& Row:CellRows)if(!Row.Valid()){Held=true;return false;}
            Interval=std::move(LocalAcc);IntervalForce=Previous;
        }
        Candidate.Seconds=At.Seconds;Current=std::move(Candidate);Total=Acc;LastForcingSeconds=Previous.Seconds;Previous=At;return true;
    }
    bool Ready()const{return Started&&!Held;}
    bool Failed()const{return Held;}
    double ForceTime()const{return LastForcingSeconds;}
    const Domain& Geometry()const{return Fixed;}
    const CellBandGrid* LocalInterval()const{return Ready()&&TrackLocal&&!Interval.empty()?&Interval:nullptr;}
    const Snapshot* LocalForcing()const{return LocalInterval()?&IntervalForce:nullptr;}
    std::optional<Output> Read()const{
        if(!Ready())return {};
        Output O;O.Side=Fixed.Side;O.Width=Fixed.Side*10;O.Height=Fixed.Side;O.Seconds=Current.Seconds;
        O.DomainId=Current.DomainId;O.PriorId=PriorCalibration(Mode).Id;O.LinearPressurePrior=Mode==SeedMode::PublishedLinearPressurePrior;O.InitialJ=Total.InitialJ;O.CurrentJ=Total.FinalJ;O.WindJ=Total.WindJ;O.LinearSeedJ=Total.LinearSeedJ;O.ExponentialWindJ=Total.ExponentialWindJ;O.ViscousJ=Total.ViscousJ;O.SaturationJ=Total.SaturationJ;O.ShoreJ=Total.ShoreJ;O.BoundaryJ=Total.BoundaryJ;
        O.WetMask.resize(Fixed.Cells.size());O.SpectralRGBA.resize(Fixed.Cells.size()*Bins);
        for(std::size_t J=0;J<Fixed.Cells.size();++J){
            if(!Fixed.Cells[J].Wet)continue;
            O.WetMask[J]=1.f;
            for(int I=0;I<Bins;++I){const double A=AmplitudeForPhase(I,Current.Action[J][std::size_t(I)]);if(!Finite(A)||A<0.)return {};O.SpectralRGBA[J*Bins+std::size_t(I)]=static_cast<float>(A);}
        }
        return O;
    }
    std::optional<OpticalPartition> Pixel(int X,int Y,double DxX,double DxY,double DyX,double DyY)const{
        if(!Ready())return {};const auto S=Slopes(Fixed,Current,X,Y);if(!S)return {};
        return Partition(*S,DxX,DxY,DyX,DyY);
    }
};
}
