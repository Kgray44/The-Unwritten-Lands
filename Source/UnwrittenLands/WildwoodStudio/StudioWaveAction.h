#pragma once
// Experimental portable short-wave action owner. No renderer, current, boat load,
// weather writes, or implicit calibration. SI units throughout.
#include "StudioSurfaceWindField.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>
namespace WildwoodStudio::WaveAction {
inline constexpr double Pi=3.14159265358979323846,G=9.80665,Sigma=.072,RhoW=998.,RhoA=1.2,NuW=1.04e-6,NuA=1.5e-5;
inline constexpr double ZSample=.5,Kappa=.4,Charnock=.0185,ViscousRoughness=.11;
inline constexpr int Bands=5,Directions=8,Bins=Bands*Directions,MaxSide=33;
inline constexpr std::array<double,Bands> Wavelength{.078,.155,.29,.46,.68};
using Spectrum=std::array<double,Bins>;
inline bool Finite(double V){return std::isfinite(V);}
inline bool In(double V,double A,double B){return Finite(V)&&V>=A&&V<=B;}
inline int Band(int I){return I/Directions;}
inline double Angle(int I){return 2.*Pi*(double(I%Directions)+.5)/Directions;}
inline double K(int I){return 2.*Pi/Wavelength[std::size_t(Band(I))];}
inline double Omega(int I){const double Q=K(I);return std::sqrt(G*Q+Sigma/RhoW*Q*Q*Q);}
inline double Group(int I){const double Q=K(I);return (G+3.*Sigma/RhoW*Q*Q)/(2.*Omega(I));}
// Deep-water only: independent bands cease at shallow cells instead of fake
// refraction, bottom stress, breaking waves or unknown current transport.
inline bool Deep(int I,double DepthM){return In(DepthM,0.,1000.)&&K(I)*DepthM>=3.;}
inline double EnergyPerSlopeVariance(int I){const double Q=K(I);return (RhoW*G+Sigma*Q*Q)/(Q*Q);}
inline double SlopeVariance(int I,double Action){return Omega(I)*Action/EnergyPerSlopeVariance(I);}
inline double AmplitudeForPhase(int I,double Action){return std::sqrt(2.*std::max(0.,SlopeVariance(I,Action)));} // peak slope, not height
inline double ViscousRate(int I){return 4.*NuW*K(I)*K(I);} // energy decay, amplitude is half
inline std::optional<double> FrictionVelocity(double Speed){
    if(!In(Speed,0.,10.))return {};
    if(Speed<.01)return 0.; // below finite neutral-law inversion resolution
    const auto Velocity=[](double U){
        const double Z=Charnock*U*U/G+ViscousRoughness*NuA/U;
        if(!(Z>0.&&Z<ZSample))return -1.;
        return U/Kappa*std::log(ZSample/Z);
    };
    // Neutral logarithmic profile, nearshore Charnock research prior.
    // Not a measured local stress or stability correction.
    double Lo=1.e-5,Hi=1.;
    if(Velocity(Lo)>Speed||Velocity(Hi)<Speed)return {};
    for(int J=0;J<60;++J){const double Mid=.5*(Lo+Hi);if(Velocity(Mid)<Speed)Lo=Mid;else Hi=Mid;}
    return .5*(Lo+Hi);
}
// Published WAM3 directional input as research prior, not validated for this
// inland gravity-capillary range. No 4.5 m/s optical saturation.
inline double WindGrowth(int I,double Ustar,double WX,double WY){
    const double U=std::hypot(WX,WY);if(U<=0.||Ustar<=0.)return 0.;
    const double Along=(WX*std::cos(Angle(I))+WY*std::sin(Angle(I)))/U;
    const double C=Omega(I)/K(I);
    return .25*RhoA/RhoW*std::max(0.,28.*Ustar*Along/C-1.)*Omega(I);
}
inline double LogBandWidth(int B){
    // Midpoint edges in log k; end half-width extrapolated only for
    // the bounded represented frequency bins.
    const auto L=[](int I){return std::log(2.*Pi/Wavelength[std::size_t(I)]);};
    const double Hi=B==0?L(0)+.5*(L(0)-L(1)):.5*(L(B-1)+L(B));
    const double Lo=B==Bands-1?L(Bands-1)-.5*(L(Bands-2)-L(Bands-1)):.5*(L(B)+L(B+1));
    return Hi-Lo;
}
struct Hydro {bool Valid=false,Wet=false;double DepthM=0.,StageM=0.;};
inline bool HydroKnown(const Hydro& H){return H.Valid&&Finite(H.StageM)&&In(H.DepthM,0.,1000.);}
inline bool FullyWet(const Hydro& H){return HydroKnown(H)&&H.Wet&&H.DepthM>=.05;}
struct Cell {bool Wet=false,EastOpen=false,NorthOpen=false;double DepthM=0.,StageM=0.;};
struct Domain {
    std::uint64_t World=0,Terrain=0;int Side=0;double OriginX=0.,OriginY=0.,Dx=1.;
    std::vector<Cell> Cells;
    std::size_t Index(int X,int Y)const{return std::size_t(Y*Side+X);}
    bool Bounds(int X,int Y)const{return X>=0&&Y>=0&&X<Side&&Y<Side;}
    bool Valid()const{
        if(!World||!Terrain||Side<2||Side>MaxSide||!In(Dx,.5,2.)||!Finite(OriginX)||!Finite(OriginY)||Cells.size()!=std::size_t(Side*Side))return false;
        bool Wet=false;
        for(int Y=0;Y<Side;++Y)for(int X=0;X<Side;++X){
            const auto& C=Cells[Index(X,Y)];if(!In(C.DepthM,0.,1000.)||!Finite(C.StageM))return false;
            if(C.Wet){if(C.DepthM<.05)return false;Wet=true;}
            if(C.EastOpen&&(!C.Wet||!Bounds(X+1,Y)||!Cells[Index(X+1,Y)].Wet))return false;
            if(C.NorthOpen&&(!C.Wet||!Bounds(X,Y+1)||!Cells[Index(X,Y+1)].Wet))return false;
        }
        return Wet;
    }
    std::uint64_t GeometryIdentity()const{
        if(!Valid())return 0;
        std::uint64_t H=14695981039346656037ull;
        const auto Mix=[&](std::uint64_t X){H=(H^X)*1099511628211ull;};
        Mix(World);Mix(Terrain);Mix(static_cast<std::uint64_t>(Side));Mix(std::bit_cast<std::uint64_t>(OriginX));Mix(std::bit_cast<std::uint64_t>(OriginY));Mix(std::bit_cast<std::uint64_t>(Dx));
        for(const auto& C:Cells){Mix(static_cast<std::uint64_t>(C.Wet));Mix(static_cast<std::uint64_t>(C.EastOpen));Mix(static_cast<std::uint64_t>(C.NorthOpen));Mix(std::bit_cast<std::uint64_t>(C.DepthM));Mix(std::bit_cast<std::uint64_t>(C.StageM));}
        return H?H:1ull;
    }
    bool Face(int X,int Y,int NX,int NY)const{
        if(!Bounds(X,Y)||!Bounds(NX,NY))return false;
        if(NY==Y&&NX==X+1)return Cells[Index(X,Y)].EastOpen;
        if(NY==Y&&NX==X-1)return Cells[Index(NX,NY)].EastOpen;
        if(NX==X&&NY==Y+1)return Cells[Index(X,Y)].NorthOpen;
        if(NX==X&&NY==Y-1)return Cells[Index(NX,NY)].NorthOpen;
        return false;
    }
};
template<class ReadHydro>
std::optional<Domain> BuildDomain(std::uint64_t World,std::uint64_t Terrain,int Side,double X0,double Y0,double Dx,const ReadHydro& Read){
    if(!World||!Terrain||Side<2||Side>MaxSide||!In(Dx,.5,2.)||!Finite(X0)||!Finite(Y0))return {};
    Domain D;D.World=World;D.Terrain=Terrain;D.Side=Side;D.OriginX=X0;D.OriginY=Y0;D.Dx=Dx;D.Cells.resize(std::size_t(Side*Side));
    for(int Y=0;Y<Side;++Y)for(int X=0;X<Side;++X){
        const double P=X0+(double(X)+.5)*Dx,Q=Y0+(double(Y)+.5)*Dx;
        const auto H=Read(P,Q);if(!HydroKnown(H))return {};auto& C=D.Cells[D.Index(X,Y)];C.StageM=H.StageM;C.DepthM=H.DepthM;C.Wet=FullyWet(H);
        // Conservative fully wet raster: sample centre, corners and edge
        // quarter positions. Partial cells are excluded/absorbing, not flooded.
        for(int J=-2;J<=2;++J)for(int I=-2;I<=2;++I){
            const auto V=Read(P+double(I)*Dx*.25,Q+double(J)*Dx*.25);if(!HydroKnown(V))return {};
            if(!FullyWet(V)||std::abs(V.StageM-H.StageM)>.05)C.Wet=false;
            C.DepthM=std::min(C.DepthM,V.DepthM);
        }
    }
    for(int Y=0;Y<Side;++Y)for(int X=0;X<Side;++X){
        auto& C=D.Cells[D.Index(X,Y)];if(!C.Wet)continue;
        if(D.Bounds(X+1,Y)){const auto& A=D.Cells[D.Index(X+1,Y)];C.EastOpen=A.Wet&&std::abs(A.StageM-C.StageM)<=.05;}
        if(D.Bounds(X,Y+1)){const auto& A=D.Cells[D.Index(X,Y+1)];C.NorthOpen=A.Wet&&std::abs(A.StageM-C.StageM)<=.05;}
    }
    if(!D.Valid())return {};
    return D;
}
enum class CalibrationAuthority {None,ResearchPrior,MeasuredInland};
struct Calibration {
    std::uint64_t Id=0;
    CalibrationAuthority Authority=CalibrationAuthority::None;
    // Explicit user of the research model must supply spectral saturation
    // and seed provenance. No silent amplitude or initial-wave invention.
    double SaturationB=0.;
    bool ZeroSeedDeclared=false; // preserve/decay existing measured or declared seed only
    bool Valid()const{return Id&&((Authority==CalibrationAuthority::ResearchPrior&&In(SaturationB,.006,.010))||(Authority==CalibrationAuthority::MeasuredInland&&In(SaturationB,.00001,.010)));}
    std::uint64_t Identity()const{
        if(!Valid())return 0;
        std::uint64_t H=Id;
        H=(H^static_cast<std::uint64_t>(Authority))*1099511628211ull;
        H=(H^std::bit_cast<std::uint64_t>(SaturationB))*1099511628211ull;
        H=(H^static_cast<std::uint64_t>(ZeroSeedDeclared))*1099511628211ull;
        return H?H:1ull;
    }
};
struct Wind {
    bool Valid=false;
    double WX=0.,WY=0.,FetchM=0.;
    Spectrum SeedEnergyRate{}; // W/mÃ‚Â² per bin, separately calibrated, not a shader gain
};
struct Snapshot {
    SurfaceWind::Identity Owner{};double Seconds=0.;
    std::uint64_t CalibrationId=0,DomainId=0;
    std::vector<Wind> Winds;
};
template<class ReadHydro,class SeedInput>
std::optional<Snapshot> FromOwner(const Domain& D,const SurfaceWind::Field& Air,const Calibration& C,const ReadHydro& Read,const SeedInput& Seed){
    if(!D.Valid()||!C.Valid()||!Air.Valid||Air.Id.World!=D.World||Air.Id.Terrain!=D.Terrain||!Air.Id.Weather)return {};
    Snapshot S;S.Owner=Air.Id;S.Seconds=Air.Seconds;S.CalibrationId=C.Identity();S.DomainId=D.GeometryIdentity();S.Winds.resize(D.Cells.size());
    for(int Y=0;Y<D.Side;++Y)for(int X=0;X<D.Side;++X){
        const auto I=D.Index(X,Y);const auto& CellValue=D.Cells[I];if(!CellValue.Wet)continue;
        const double PX=D.OriginX+(double(X)+.5)*D.Dx,PY=D.OriginY+(double(Y)+.5)*D.Dx;
        const auto V=Air.Query(PX,PY,Air.Seconds,Air.Id);const auto H=Read(PX,PY);
        if(!V.Valid||!V.Wet||!FullyWet(H)||H.DepthM+.001<CellValue.DepthM||std::abs(H.StageM-CellValue.StageM)>.001||!In(std::hypot(V.WindX,V.WindY),0.,10.))return {};
        bool ContactKnown=true;
        const double Fetch=SurfaceWind::UpwindFetch(PX,PY,V.WindX,V.WindY,{true,H.StageM},[&](double FX,double FY){
            const auto HV=Read(FX,FY);ContactKnown=ContactKnown&&HydroKnown(HV);return SurfaceWind::FetchContact{HydroKnown(HV)&&HV.Wet,HV.StageM};
        });
        if(!ContactKnown)return {};
        Wind W;W.Valid=true;W.WX=V.WindX;W.WY=V.WindY;W.FetchM=Fetch;
        // Actual velocity and re-probed connected fetch. Seed calibration may
        // consume these, but cannot invent unknown data or owner state.
        if(!C.ZeroSeedDeclared){const auto A=Seed(PX,PY,W);if(!A)return {};W.SeedEnergyRate=*A;}
        S.Winds[I]=W;
    }
    return S;
}
struct Ledger {double InitialJ=0.,BoundaryJ=0.,ShoreJ=0.,ViscousJ=0.,WindJ=0.,LinearSeedJ=0.,ExponentialWindJ=0.,SaturationJ=0.,FinalJ=0.,MaxStressWorkWm2=0.;};
// Optional exact per-cell/band interval ledger; no change to physics.
struct CellBandLedger {
    double InitialJ=0.,FinalJ=0.,IncomingJ=0.,OutgoingJ=0.,BoundaryJ=0.,ShoreJ=0.,ViscousJ=0.,LinearJ=0.,ExponentialJ=0.,SaturationJ=0.;
    bool Valid()const{
        const double Expected=InitialJ+IncomingJ-OutgoingJ-BoundaryJ-ShoreJ-ViscousJ+LinearJ+ExponentialJ-SaturationJ;
        return Finite(FinalJ)&&std::abs(FinalJ-Expected)<=1.e-8*std::max(1.,InitialJ+IncomingJ+LinearJ+ExponentialJ);
    }
};
using CellBandGrid=std::vector<std::array<CellBandLedger,Bands>>;
struct State {
    bool Valid=false;double Seconds=0.;std::uint64_t World=0,Terrain=0,CalibrationId=0,DomainId=0;
    std::vector<Spectrum> Action; // J s/mÃ‚Â² per represented directional-frequency bin
};
inline double TotalEnergy(const Domain& D,const std::vector<Spectrum>& A){
    double J=0.;for(const auto& CellValue:A)for(int I=0;I<Bins;++I)J+=CellValue[std::size_t(I)]*Omega(I);
    return J*D.Dx*D.Dx;
}
inline std::optional<State> Initialize(const Domain& D,const Calibration& C,double Clock,const std::vector<Spectrum>& ExplicitInitial){
    if(!D.Valid()||!C.Valid()||!In(Clock,0.,1.e9)||ExplicitInitial.size()!=D.Cells.size())return {};
    for(std::size_t J=0;J<D.Cells.size();++J)for(int I=0;I<Bins;++I){
        const auto N=ExplicitInitial[J][std::size_t(I)];if(!In(N,0.,1000.)||((!D.Cells[J].Wet||!Deep(I,D.Cells[J].DepthM))&&N!=0.))return {};
    }
    State S;S.Valid=true;S.Seconds=Clock;S.World=D.World;S.Terrain=D.Terrain;S.CalibrationId=C.Identity();S.DomainId=D.GeometryIdentity();S.Action=ExplicitInitial;return S;
}
inline bool Compatible(const Domain& D,const Calibration& C,const State& S,const Snapshot& W,double Dt){
    if(!D.Valid()||!C.Valid()||!S.Valid||D.World!=S.World||D.Terrain!=S.Terrain||C.Identity()!=S.CalibrationId||C.Identity()!=W.CalibrationId||S.DomainId!=D.GeometryIdentity()||W.DomainId!=S.DomainId||
       !W.Owner.Valid()||W.Owner.World!=D.World||W.Owner.Terrain!=D.Terrain||!In(W.Seconds,0.,1.e9)||std::abs(W.Seconds-S.Seconds)>1.e-6||!In(Dt,1.e-5,.25)||
       S.Action.size()!=D.Cells.size()||W.Winds.size()!=D.Cells.size())return false;
    for(std::size_t J=0;J<D.Cells.size();++J){
        const auto& A=W.Winds[J];if(D.Cells[J].Wet&&(!A.Valid||!In(std::hypot(A.WX,A.WY),0.,10.)||!In(A.FetchM,0.,24.)))return false;
        for(int I=0;I<Bins;++I){
            const auto N=S.Action[J][std::size_t(I)];const auto P=A.SeedEnergyRate[std::size_t(I)];
            if(!In(N,0.,1000.)||!In(P,0.,1000.)||((!D.Cells[J].Wet||!Deep(I,D.Cells[J].DepthM))&&N!=0.)||(C.ZeroSeedDeclared&&P!=0.))return false;
        }
    }
    return true;
}
inline std::optional<Ledger> Advance(const Domain& D,const Calibration& C,State& S,const Snapshot& W,double Dt,CellBandGrid* Detail=nullptr){
    if(!Compatible(D,C,S,W,Dt))return {};
    const double Area=D.Dx*D.Dx;Ledger L;L.InitialJ=TotalEnergy(D,S.Action);
    CellBandGrid Local;if(Detail)Local.resize(D.Cells.size());
    std::vector<Spectrum> Next(D.Cells.size()); // explicit finite volume transported action
    for(int Y=0;Y<D.Side;++Y)for(int X=0;X<D.Side;++X){
        const auto J=D.Index(X,Y);if(!D.Cells[J].Wet)continue;
        for(int I=0;I<Bins;++I){
            const auto Kx=std::size_t(I);const double N=S.Action[J][Kx];if(N<=0.)continue;
            const auto Bx=std::size_t(Band(I));if(Detail)Local[J][Bx].InitialJ+=N*Omega(I)*Area;
            const double CX=Group(I)*std::cos(Angle(I)),CY=Group(I)*std::sin(Angle(I));
            const double AX=std::abs(CX)*Dt/D.Dx,AY=std::abs(CY)*Dt/D.Dx;
            if(AX+AY>1.)return {}; // CFL, no hidden time correction
            Next[J][Kx]+=N*(1.-AX-AY);
            const auto Transfer=[&](int NX,int NY,double F){
                const double V=N*F;if(V==0.)return;
                const double EJ=V*Omega(I)*Area;
                if(!D.Bounds(NX,NY)){L.BoundaryJ+=EJ;if(Detail)Local[J][Bx].BoundaryJ+=EJ;return;} // zero incoming action only
                const auto KJ=D.Index(NX,NY);
                if(!D.Face(X,Y,NX,NY)||!Deep(I,D.Cells[KJ].DepthM)){L.ShoreJ+=EJ;if(Detail)Local[J][Bx].ShoreJ+=EJ;return;}
                Next[KJ][Kx]+=V;if(Detail){Local[J][Bx].OutgoingJ+=EJ;Local[KJ][Bx].IncomingJ+=EJ;}
            };
            Transfer(X+(CX>=0.?1:-1),Y,AX);Transfer(X,Y+(CY>=0.?1:-1),AY);
        }
    }
    for(std::size_t J=0;J<D.Cells.size();++J){
        if(!D.Cells[J].Wet)continue;
        const auto& A=W.Winds[J];const double Speed=std::hypot(A.WX,A.WY);const auto U=FrictionVelocity(Speed);if(!U)return {};
        // Upper bound on work available from local neutral wind stress, not
        // a claim all stress actually transfers to waves. No positive source
        // without a resolved minimum 0.5m connected upwind wet path.
        const double Power=A.FetchM>=.5?RhoA*(*U)*(*U)*Speed:0.;
        L.MaxStressWorkWm2=std::max(L.MaxStressWorkWm2,Power);Spectrum Input{},LinearPart{};double Sum=0.;
        for(int I=0;I<Bins;++I){
            const auto Kx=std::size_t(I);if(!Deep(I,D.Cells[J].DepthM))continue;
            const double W0=Next[J][Kx]*Omega(I),W1=W0*std::exp(-ViscousRate(I)*Dt);
            L.ViscousJ+=(W0-W1)*Area;if(Detail)Local[J][std::size_t(Band(I))].ViscousJ+=(W0-W1)*Area;Next[J][Kx]=W1/Omega(I);
            const double Beta=WindGrowth(I,*U,A.WX,A.WY);
            // Linear pressure seed is independent of exponential growth;
            // physical wind-work bound below still makes calm exactly zero.
            const double Seed=A.SeedEnergyRate[Kx]*Dt;
            LinearPart[Kx]=Seed;Input[Kx]=W1*std::expm1(Beta*Dt)+Seed;Sum+=Input[Kx];
        }
        const double Budget=Power*Dt;
        const double Factor=Sum>Budget&&Sum>0.?Budget/Sum:1.;
        for(int I=0;I<Bins;++I){const auto Kx=std::size_t(I);const double EI=Input[Kx]*Factor;Next[J][Kx]+=EI/Omega(I);L.WindJ+=EI*Area;L.LinearSeedJ+=LinearPart[Kx]*Factor*Area;L.ExponentialWindJ+=(Input[Kx]-LinearPart[Kx])*Factor*Area;if(Detail){auto& Bx=Local[J][std::size_t(Band(I))];Bx.LinearJ+=LinearPart[Kx]*Factor*Area;Bx.ExponentialJ+=(Input[Kx]-LinearPart[Kx])*Factor*Area;}}
        // Explicit research cap from published dimensionless spectral
        // saturation range, not tuned for this pond. Sum directions once.
        // Excess recorded as an unresolved dissipation ledger, not foam.
        for(int B=0;B<Bands;++B){
            double M=0.;for(int I=B*Directions;I<(B+1)*Directions;++I)M+=SlopeVariance(I,Next[J][std::size_t(I)]);
            const double Cap=C.SaturationB*LogBandWidth(B);
            if(M>Cap){const double F=Cap/M;for(int I=B*Directions;I<(B+1)*Directions;++I){
                auto& N=Next[J][std::size_t(I)];const double V=N*(1.-F);N*=F;L.SaturationJ+=V*Omega(I)*Area;if(Detail)Local[J][std::size_t(B)].SaturationJ+=V*Omega(I)*Area;
            }}
        }
    }
    L.FinalJ=TotalEnergy(D,Next);
    const double Expected=L.InitialJ-L.BoundaryJ-L.ShoreJ-L.ViscousJ+L.WindJ-L.SaturationJ;
    if(!Finite(L.FinalJ)||std::abs(L.FinalJ-Expected)>1.e-8*std::max(1.,L.InitialJ+L.WindJ)||std::abs(L.WindJ-L.LinearSeedJ-L.ExponentialWindJ)>1.e-8*std::max(1.,L.WindJ))return {};
    if(Detail){
        for(std::size_t J=0;J<D.Cells.size();++J)for(int I=0;I<Bins;++I)Local[J][std::size_t(Band(I))].FinalJ+=Next[J][std::size_t(I)]*Omega(I)*Area;
        for(const auto& CellRows:Local)for(const auto& Row:CellRows)if(!Row.Valid())return {};
        *Detail=std::move(Local);
    }
    S.Action.swap(Next);S.Seconds+=Dt;return L;
}
// Render handoff only: fixed phase synthesis and footprint filter must use these
// per-direction slope energies, never an additional instantaneous wind gain.
// Bounded consumer partition using the existing V6 primary-lobe sinc idea.
// The new state grid is a physical envelope, not the old packet lattice.
// Do not sum unresolved variance into normals or apply wind a second time.
inline double PixelCarrier(double Cycles){
    if(!Finite(Cycles)||Cycles<0.)return 0.;
    const double V=std::min(1.,Cycles),Sinc=V<1.e-8?1.:std::sin(Pi*V)/(Pi*V);
    const double T=std::clamp((Cycles-.5)/.5,0.,1.);
    return std::clamp(Sinc,0.,1.)*(1.-T*T*(3.-2.*T));
}
struct OpticalPartition {Spectrum ResolvedPeakSlope{};double ResolvedVariance=0.,UnresolvedVariance=0.;};
inline std::optional<OpticalPartition> Partition(const Spectrum& PeakSlope,double DxX,double DxY,double DyX,double DyY){
    if(!Finite(DxX)||!Finite(DxY)||!Finite(DyX)||!Finite(DyY))return {};
    OpticalPartition P;
    for(int I=0;I<Bins;++I){
        const auto J=std::size_t(I);if(!Finite(PeakSlope[J])||PeakSlope[J]<0.)return {};
        const double X=std::cos(Angle(I)),Y=std::sin(Angle(I)),Lambda=Wavelength[std::size_t(Band(I))];
        const double F=PixelCarrier(std::abs(DxX*X+DxY*Y)/Lambda)*PixelCarrier(std::abs(DyX*X+DyY*Y)/Lambda);
        const double V=.5*PeakSlope[J]*PeakSlope[J];
        P.ResolvedPeakSlope[J]=PeakSlope[J]*F;P.ResolvedVariance+=V*F*F;P.UnresolvedVariance+=V*(1.-F*F);
    }
    return P;
}
inline std::optional<Spectrum> Slopes(const Domain& D,const State& S,int X,int Y){
    if(!D.Valid()||!S.Valid||S.Action.size()!=D.Cells.size()||S.World!=D.World||S.Terrain!=D.Terrain||S.DomainId!=D.GeometryIdentity()||!D.Bounds(X,Y)||!D.Cells[D.Index(X,Y)].Wet)return {};
    Spectrum Out{};for(int I=0;I<Bins;++I)Out[std::size_t(I)]=AmplitudeForPhase(I,S.Action[D.Index(X,Y)][std::size_t(I)]);return Out;
}
}
