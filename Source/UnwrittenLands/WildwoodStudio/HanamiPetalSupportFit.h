#pragma once
#include <algorithm>
#include <cmath>
#include <span>
namespace Verdant::Zephyr::HanamiGround::SpringCarpet {
struct SupportFitSample {double Xcm=0.,Ycm=0.,ResidualCm=0.;};
struct SupportFit {bool Valid=false,UseTilt=false;double GradientX=0.,GradientY=0.,BeforeSpan=0.,AfterSpan=0.;};
inline constexpr double MaximumTiltGradient=.035,MinimumPredictedImprovementCm=.02;
// Least squares tilt of the existing source rigid plane, not deformation.
// Input is already sampled against the actual adaptive terrain at each
// genuine mesh support. Native rays still independently verify ALL supports.
inline SupportFit FitPetalSupportPlane(std::span<const SupportFitSample> Input)
{
    if(Input.size()<4||Input.size()>64)return {};
    double mx=0.,my=0.,mz=0.,lo=1.e9,hi=-1.e9;
    for(const auto& P:Input) {
        if(!std::isfinite(P.Xcm+P.Ycm+P.ResidualCm)||std::abs(P.Xcm)>25.||std::abs(P.Ycm)>25.||std::abs(P.ResidualCm)>3.)return {};
        mx+=P.Xcm;my+=P.Ycm;mz+=P.ResidualCm;lo=std::min(lo,P.ResidualCm);hi=std::max(hi,P.ResidualCm);
    }
    const double N=double(Input.size());mx/=N;my/=N;mz/=N;
    double xx=0.,xy=0.,yy=0.,xz=0.,yz=0.;
    for(const auto& P:Input){
        const double x=P.Xcm-mx,y=P.Ycm-my,z=P.ResidualCm-mz;
        xx+=x*x;xy+=x*y;yy+=y*y;xz+=x*z;yz+=y*z;
    }
    SupportFit R;R.Valid=true;R.BeforeSpan=hi-lo;R.AfterSpan=R.BeforeSpan;
    const double det=xx*yy-xy*xy;
    if(det<=1.e-8*std::max(1.,xx*yy))return R;
    const double gx=(xz*yy-yz*xy)/det,gy=(yz*xx-xz*xy)/det;
    if(!std::isfinite(gx+gy)||std::hypot(gx,gy)>MaximumTiltGradient)return R;
    lo=1.e9;hi=-1.e9;
    for(const auto& P:Input){const double z=P.ResidualCm-gx*P.Xcm-gy*P.Ycm;lo=std::min(lo,z);hi=std::max(hi,z);}
    if(hi-lo+MinimumPredictedImprovementCm>=R.BeforeSpan)return R;
    R.UseTilt=true;R.GradientX=gx;R.GradientY=gy;R.AfterSpan=hi-lo;
    return R;
}
}
