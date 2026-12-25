#pragma once
#include "StudioWaveActionPreview.h"
namespace WildwoodStudio::WaveActionRender {
// One packed texel per cell for wet/East/North authority and 10 for the
// actual directional peak slopes. Point sampling only, no hardware bleed.
inline constexpr int TexelsPerCell=11;
struct Atlas {int Width=0,Height=0;double Seconds=0.;std::uint64_t Geometry=0;std::vector<float> RGBA;};
inline std::optional<Atlas> Pack(const WaveAction::Domain& D,const WaveActionPreview::Output& O){
    if(!D.Valid()||O.DomainId!=D.GeometryIdentity()||O.Side!=D.Side||O.Width!=D.Side*10||O.Height!=D.Side||!WaveAction::Finite(O.Seconds)||O.WetMask.size()!=D.Cells.size()||O.SpectralRGBA.size()!=D.Cells.size()*WaveAction::Bins)return {};
    Atlas A;A.Width=D.Side*TexelsPerCell;A.Height=D.Side;A.Seconds=O.Seconds;A.Geometry=O.DomainId;A.RGBA.resize(D.Cells.size()*TexelsPerCell*4);
    for(std::size_t I=0;I<D.Cells.size();++I){
        const auto& C=D.Cells[I];if(O.WetMask[I]!=float(C.Wet))return {};
        const auto B=I*TexelsPerCell*4;A.RGBA[B]=float(C.Wet);A.RGBA[B+1]=float(C.EastOpen);A.RGBA[B+2]=float(C.NorthOpen);
        for(int J=0;J<WaveAction::Bins;++J){float V=O.SpectralRGBA[I*WaveAction::Bins+std::size_t(J)];if(!WaveAction::Finite(V)||V<0.f||((!C.Wet||!WaveAction::Deep(J,C.DepthM))&&V!=0.f))return {};A.RGBA[B+4+std::size_t(J)]=V;}
    }
    return A;
}
// A point can blend only its actual wet containing cell and connected wet
// neighbours. Diagonal requires BOTH orthogonal paths. Blend slope variance,
// not amplitudes, so temporal and spatial interpolations conserve variance
// as a convex combination of actual states. No dry crossing or invalid extrapolation.
inline std::optional<WaveAction::Spectrum> Sample(const WaveAction::Domain& D,const Atlas& A,const Atlas& B,double X,double Y,double Seconds){
    if(!D.Valid()||A.Geometry!=D.GeometryIdentity()||B.Geometry!=A.Geometry||A.Width!=D.Side*TexelsPerCell||B.Width!=A.Width||A.Height!=D.Side||B.Height!=A.Height||
        A.RGBA.size()!=D.Cells.size()*TexelsPerCell*4||B.RGBA.size()!=A.RGBA.size()||!WaveAction::In(Seconds,A.Seconds,B.Seconds)||!WaveAction::In(B.Seconds-A.Seconds,1.e-5,1.)||!WaveAction::Finite(X)||!WaveAction::Finite(Y))return {};
    const double U=(X-D.OriginX)/D.Dx,V=(Y-D.OriginY)/D.Dx;
    if(!WaveAction::In(U,0.,double(D.Side))||!WaveAction::In(V,0.,double(D.Side)))return {};
    const int CX=int(std::floor(U)),CY=int(std::floor(V));if(!D.Bounds(CX,CY)||!D.Cells[D.Index(CX,CY)].Wet)return {};
    const int DX=U-double(CX)>=.5?1:-1,DY=V-double(CY)>=.5?1:-1;
    const double FX=std::abs(U-double(CX)-.5),FY=std::abs(V-double(CY)-.5),T=(Seconds-A.Seconds)/(B.Seconds-A.Seconds);
    const bool EX=D.Face(CX,CY,CX+DX,CY),EY=D.Face(CX,CY,CX,CY+DY);
    const bool EDiag=EX&&EY&&D.Face(CX+DX,CY,CX+DX,CY+DY)&&D.Face(CX,CY+DY,CX+DX,CY+DY);
    const std::array<double,4> Weights{(1.-FX)*(1.-FY),EX?FX*(1.-FY):0.,EY?FY*(1.-FX):0.,EDiag?FX*FY:0.};
    const std::array<int,4> Xs{CX,CX+DX,CX,CX+DX},Ys{CY,CY,CY+DY,CY+DY};
    WaveAction::Spectrum Out{};double Sum=0.;
    for(int C=0;C<4;++C){const double W=Weights[std::size_t(C)];if(W==0.)continue;Sum+=W;
        const auto I=D.Index(Xs[std::size_t(C)],Ys[std::size_t(C)])*TexelsPerCell*4;
        for(int J=0;J<WaveAction::Bins;++J){const auto K=I+4+std::size_t(J);const double P=A.RGBA[K],Q=B.RGBA[K];if(!WaveAction::Finite(P)||!WaveAction::Finite(Q)||P<0.||Q<0.)return {};Out[std::size_t(J)]+=W*std::lerp(P*P,Q*Q,T);}
    }
    for(auto& S:Out)S=std::sqrt(S/Sum);
    return Out;
}
struct Pixel {double X=0.,Y=0.,ResolvedVariance=0.,UnresolvedVariance=0.;};
// Deterministic phase reference is a theoretical random-phase realization,
// not measured phase. The stable world/time basis never restarts per upload.
inline std::optional<Pixel> Shade(const WaveAction::Spectrum& A,double X,double Y,double TimeSinceEpoch,double DxX,double DxY,double DyX,double DyY){
    if(!WaveAction::Finite(X)||!WaveAction::Finite(Y)||!WaveAction::In(TimeSinceEpoch,0.,3600.))return {};
    const auto P=WaveAction::Partition(A,DxX,DxY,DyX,DyY);if(!P)return {};
    Pixel O;O.ResolvedVariance=P->ResolvedVariance;O.UnresolvedVariance=P->UnresolvedVariance;
    for(int I=0;I<WaveAction::Bins;++I){const double CX=std::cos(WaveAction::Angle(I)),CY=std::sin(WaveAction::Angle(I));
        const double Offset=2.*WaveAction::Pi*std::fmod(double(I+1)*.6180339887498949,1.);
        const double Phase=WaveAction::K(I)*(X*CX+Y*CY)-WaveAction::Omega(I)*TimeSinceEpoch+Offset;
        const double S=P->ResolvedPeakSlope[std::size_t(I)]*std::cos(Phase);O.X+=CX*S;O.Y+=CY*S;
    }return O;
}
}
