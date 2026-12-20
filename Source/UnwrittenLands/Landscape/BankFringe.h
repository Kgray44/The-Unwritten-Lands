#pragma once
#include <algorithm>
#include <cmath>

namespace Verdant::BankFringe
{
// A final family on the inland side of a settled bank. The community
// favours sheltered runs. The ground, adult and older claims decide seats.
// ChannelM only describes the original route. Never infer dry land from it.
inline double Pulse(double riparian,double meadow,double clearing,double shrub,
                    double shelter,double wet,double patch)
{
    for (double value:{riparian,meadow,clearing,shrub,shelter,wet})
        if (!(value>=0. && value<=1.)) return 0.;
    if (!(patch>=-1. && patch<=1.) || meadow+clearing>=.50) return 0.;
    const double margin=std::clamp((riparian-.025)/.17,0.,1.);
    const double cover=.17+.46*shrub+.29*shelter+.19*wet+.57*patch-.69*(meadow+clearing);
    return margin*std::clamp(cover,0.,1.);
}

// Reuse one empty late arc after both original late surveys. Zero is
// available, three means stop. Candidate keys and spacing remain the
// nursery's, including every retained but ultimately invisible sibling.
inline unsigned FirstVacancy(unsigned occupied)
{
    for (unsigned i=0;i<3;++i) if (!(occupied&(1u<<i))) return i;
    return 3;
}

inline bool Shoulder(double routeM,double edge,double shelter,double draw)
{
    if (!(edge>0. && edge<.75 && routeM>=13.+edge && routeM<22. &&
          shelter>=0. && shelter<=1. && draw>=0. && draw<1.)) return false;
    // Stagger both limits. Keep patch interiors together and let the
    // landward side mix with the old nursery beyond its 18 m limit.
    const double bank=std::clamp((routeM-13.-edge)/1.9,0.,1.);
    const double inland=std::clamp((22.-routeM)/4.5,0.,1.);
    return draw<bank*inland*(.66+.34*shelter);
}
}
