#pragma once
#include <algorithm>
#include <cmath>
namespace Kestrel::Mechanical {
// A presentation budget, not an integrator. Real per-frame simulation time
// avoids irregular wall-clock sampling and makes deterministic captures valid.
// Never catch up by resubmitting several expensive meshes in one GPU frame.
struct PresentationCadence {
    double Accrued=0.;
    void Reset(){Accrued=0.;}
    bool Due(double Dt,double Hertz,bool Active,bool Force=false){
        if(Force){Reset();return true;}
        if(!Active){Reset();return false;}
        if(!(std::isfinite(Dt)&&Dt>=0.&&std::isfinite(Hertz)&&Hertz>0.))return false;
        const double Period=1./std::clamp(Hertz,1.,120.);
        Accrued+=std::min(Dt,.25);
        if(Accrued+1.e-9<Period)return false;
        // Preserve sub-frame phase to avoid 60 Hz becoming 55 Hz at 165 FPS.
        // Long hitches are collapsed; no duplicate mesh submission.
        Accrued=std::max(0.,std::fmod(Accrued+1.e-9,Period)-1.e-9);
        return true;
    }
};
}
