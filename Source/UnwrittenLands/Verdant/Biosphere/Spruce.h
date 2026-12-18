#pragma once
#include "Ecology.h"
#include "../Arbor/RedSpruce.h"

namespace Verdant::Biosphere
{
// Suitability on an already accepted trunk. Arbor/Core choose the actual
// asset and own the unaltered stock collision. Use the approved form, not
// a local LOD's measured silhouette, for understorey shade in every view.
inline double SpruceSuitability(const Site& site,const Arbor::FForm& form)
{
    const auto& p=site.Patch;
    if (!site.Valid() || p.Grade>Arbor::MaxGrade || site.Salt>Arbor::MaxSalt ||
        p.Water<Arbor::MinWater || p.Water>Arbor::MaxWater || p.Drainage<Arbor::MinDrainage ||
        site.Sun<Arbor::MinSun || site.Sun>Arbor::MaxSun ||
        p.Wind<form.ExposureMin || p.Wind>form.ExposureMax) return 0.;
    const double exposure=Ramp(form.ExposureMin,form.ExposureMin+.08,p.Wind)*
        (1.-Ramp(form.ExposureMax-.08,form.ExposureMax,p.Wind));
    return exposure*Ramp(Arbor::MinWater,Arbor::MinWater+.14,p.Water)*
        (1.-Ramp(Arbor::MaxWater-.14,Arbor::MaxWater,p.Water))*(.55+.45*p.Soil);
}

inline std::optional<double> CrownShade(const Arbor::FForm& form,double scale,double distanceM)
{
    if (!(distanceM>=0. && scale>0. && form.CrownRadiusCm>0.) ||
        !std::isfinite(distanceM+scale+form.CrownRadiusCm)) return {};
    const double radius=form.CrownRadiusCm*.01*scale;
    return .56*(1.-Ramp(.32*radius,1.7*radius,distanceM));
}
}
