#pragma once
#include "WaterLanding.h"
#include "../../Radiance/AirLight.h"

namespace Verdant::Zephyr::GoldenAir
{
inline bool Eligible(const Flake& f)
{
    return f.State==Phase::Air &&
        (f.Type==Kind::Dust || f.Type==Kind::Pollen || f.Type==Kind::Tuft);
}

struct Sample
{
    double Sun=-1.;
    double Amount{};

    double Scale(const Flake& f,Sunbeam beam) const
    {
        if (!(Sun>=0. && Amount>0.) || !Eligible(f) || !(f.Length>0.)) return 1.;
        // Size of a loose clump of fibres in metres, independent of view
        // distance and resolution. Do not enlarge the seed head or grains
        // in the dark. The original lifetime and near fade still apply.
        const double cap=f.Type==Kind::Pollen ? .014 : f.Type==Kind::Dust ? .009 : 0.;
        const double extra=std::clamp(cap/f.Length-1.,0.,f.Type==Kind::Pollen ? 1.6 : 1.25);
        return 1.+extra*Amount*Coast::Ramp(.20,.87,beam.Strength*Sun);
    }

    auto Draw(const Flake& f,double scale,Sunbeam beam,V eye) const
    {
        if (!(Sun>=0. && Amount>0.) || !Eligible(f))
            return WaterLanding::Draw(f,scale,beam);
        auto local=f;
        local.SunAccess=Sun;
        auto fan=Blade(local,scale*Scale(f,beam),beam);
        using E=Radiance::EAirKind;
        const auto type=f.Type==Kind::Dust ? E::Dust : f.Type==Kind::Pollen ? E::Pollen : E::Tuft;
        const auto ray=(f.P-eye).Unit();
        const double toward=ray.X*beam.Toward.X+ray.Y*beam.Toward.Y+ray.Z*beam.Toward.Z;
        const double access=beam.Scatter(local);
        for (int i=type==E::Tuft ? 1 : 0;i<Stride;++i)
            fan[i].RGB=Radiance::AirLight(type,fan[i].RGB,access,toward,Amount);
        return fan;
    }
};

template<class Read>
Sample At(const Flake& f,unsigned budget,Read&& read)
{
    if (!budget || !Eligible(f)) return {};
    const auto floor=read(f.P.X,f.P.Y);
    if (!floor || !std::isfinite(floor->Sun)) return {};
    return {std::clamp(double(floor->Sun),0.,1.),std::min(1.,double(budget)/Pool::Budget)};
}
}
