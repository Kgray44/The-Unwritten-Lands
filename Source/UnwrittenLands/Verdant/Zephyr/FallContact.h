#pragma once
#include "Plunge.h"
#include "../Terra/ProvinceGround.h"
#include <optional>

namespace Verdant::Zephyr::Plunge
{
// Geometry identifies the falling segment only. Never infer a wet impact,
// speed, atmospheric humidity or discharge from the baked river profile.
// Use island-local metres at the station interface. Transform the resulting
// Feed from island cm into world cm once before the native call.
struct Strike
{
    std::uint64_t Terrain,Frame;
    int Reach,Upper,Lower;
    Point LipM,HitM,IncomingMps;
    double RateM3s,Humidity,SurfaceM;
    Point Normal,CurrentMps;
    bool WetLip,WetImpact,Inland;
};

inline std::optional<Feed> FromFall(const Terra::Province::Ground& g,
                                     std::uint64_t frame,const Strike& s)
{
    if (!g.Valid() || s.Terrain!=g.Digest() || s.Frame!=frame ||
        !s.WetLip || !s.WetImpact || !s.Inland ||
        !s.LipM.Finite() || !s.HitM.Finite() || !s.IncomingMps.Finite() ||
        !(s.RateM3s>0. && std::isfinite(s.RateM3s) && s.Humidity>=0. && s.Humidity<=1.)) return {};
    const auto f=g.Drop(s.Reach);
    if (!f || f->Upper!=s.Upper || f->Lower!=s.Lower) return {};
    const auto line=g.Course(s.Reach);
    if (!(0<f->Upper && f->Upper+1==f->Lower && f->Lower<f->Pool &&
          f->Pool<f->Tail && f->Tail<int(line.size()))) return {};
    const auto& lip=line[f->Upper];
    const auto& foot=line[f->Lower];
    const auto& pool=line[f->Pool];
    const auto& tail=line[f->Tail];
    if (!(lip.AlongM<foot.AlongM && foot.AlongM<pool.AlongM && pool.AlongM<tail.AlongM)) return {};
    // Validate offsets in the same signed transverse frame as the survey.
    // The scour pool widens downstream. It is not another impact point.
    const Point span{foot.X-lip.X,foot.Y-lip.Y,0.};
    const double run=std::sqrt(span.Length2());
    if (!(run>.01)) return {};
    const Point along=span*(1./run);
    const auto matches=[&](int index,Point p,double limit)
    {
        const auto& station=line[index];
        const Point axis{line[index+1].X-line[index-1].X,line[index+1].Y-line[index-1].Y,0.};
        const double length=std::sqrt(axis.Length2());
        if (!(length>.001)) return false;
        const Point left{-axis.Y/length,axis.X/length,0.};
        const Point d{p.X-station.X,p.Y-station.Y,0.};
        const double across=d.Dot(left);
        return std::abs(d.Dot(axis))/length<=limit && across<=station.LeftM && across>=-station.RightM;
    };
    if (!matches(f->Upper,s.LipM,.25*run) ||
        !matches(f->Lower,s.HitM,std::min(.5*run,.5*(pool.AlongM-foot.AlongM))) ||
        !(s.IncomingMps.Z<0. && s.IncomingMps.Dot(along)>=0. && s.LipM.Z-s.SurfaceM>.35)) return {};
    const Wading::Water water{true,100.*s.SurfaceM,s.Normal,s.CurrentMps*100.};
    if (!water.Usable() || !(std::abs(s.HitM.Z-s.SurfaceM)<=.02) ||
        !((s.CurrentMps-s.IncomingMps).Dot(s.Normal)>.85)) return {};
    return Feed{s.LipM*100.,s.HitM*100.,s.IncomingMps*100.,s.RateM3s,s.Humidity,water,true};
}
}
