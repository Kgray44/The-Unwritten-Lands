#pragma once
#include "PilotWork.h"

namespace Verdant::Biosphere::Regional
{
// A fresh trial requires a different producer AND a separate population
// revision. Neither seed nor a matching GUID can upgrade a published Cove.
struct RegionalGrant
{
    Ticket Base{};
    Key BuildToken{},FootprintRevision{};
    bool Fresh{},CompleteStock{},NoOtherLayers{};
    bool operator==(const RegionalGrant&) const=default;

    bool Valid() const
    {
        return Fresh && CompleteStock && NoOtherLayers && BuildToken && FootprintRevision &&
            Base.Valid() && Base.TerrainRevision==UplandProducer && Base.Rules==ConnectedRevision &&
            Base.Forms==Palette::Expanded && !Base.Tile.X && !Base.Tile.Y &&
            Base.Terrain<=std::numeric_limits<std::uint32_t>::max();
    }
};

namespace ConnectedDetail
{
// Keep the entire dependency halo of the original approach. Only the
// regional pass has this policy. Each point sees the same influences
// whether it is on a patch boundary, in a halo or deep inside a stand.
inline double Transition(double x,double y)
{
    const double distance=std::hypot(x-std::clamp(x,0.,144.),y-std::clamp(y,-48.,48.));
    return Ramp(RequiredHalo,RequiredHalo+22.,distance);
}

template<class Stand,class Owner>
struct MosaicMasks: PilotMasks<Stand,Owner,RootIndex<true>>
{
    Habitat Refine(double x,double y,Habitat h) const
    {
        const double blend=Transition(x,y);
        if (!blend || !h.Ground.Valid()) return h;
        const auto& f=this->Scene.Field;
        auto& s=h.Ground;
        auto& p=s.Patch;
        // Warped bands of sheltered regrowth, exposed seed trees and
        // open meadow. All scales are metres. No weather clock.
        const double u=x+18.*f.Noise(x,y,67.,9510);
        const double v=y+18.*f.Noise(x,y,67.,9511);
        const double shelter=(1.-p.Wind)*(1.-p.Stone);
        const double hollow=Ramp(.31,.69,p.Water)*(1.-Ramp(.27,.58,p.Grade));
        const double seep=Sat(.68*p.Bog+.67*s.Bank*hollow+.31*hollow*(1.-p.Drainage));
        const double history=Ramp(-.48,.46,.75*f.Noise(u,v,84.,9512)+.51*f.Noise(u,v,27.,9513)
                                  +.37*(p.Soil-.5)+.31*(shelter-.5));
        const double glade=Ramp(.08,.61,.63*f.Noise(u,v,39.,9514)+.48*f.Noise(u,v,13.,9515)
                                  +.23*h.Biome.Opening);
        const double land=Ramp(1.6,4.,s.Z)*(1.-h.TreeLine)*(1.-s.Salt)*(1.-Ramp(.27,.57,p.Grade));
        const double pulse=land*Ramp(.13,.51,p.Soil)*(1.-.85*p.Stone)*(1.-.91*seep)*
            (1.-.96*glade)*(.10+.90*history)*(.48+.52*Ramp(.20,.48,p.Water));
        // Three recruitment opportunities leave breaks even in fertile
        // ground. The original Plan still thins trees and grows the floor.
        const double vacancy=1.-pulse;
        const double canopy=1.-vacancy*vacancy*vacancy;
        h.Grove=Coast::Mix(h.Grove,Sat(.26*h.Grove*(1.-glade)+.92*canopy),blend);
        h.Maturity=Coast::Mix(h.Maturity,Sat(.31*h.Maturity+.76*history-.25*glade),blend);
        const double light=land*(1.-p.Canopy);
        p.Bog=Coast::Mix(p.Bog,Sat(p.Bog+seep*(1.-p.Bog)),blend);
        p.Wood=Coast::Mix(p.Wood,Sat(land*p.Canopy*p.Soil*(.64+.56*history)),blend);
        p.Glade=Coast::Mix(p.Glade,Sat(light*(.14+glade)*(.44+.56*history)),blend);
        p.Meadow=Coast::Mix(p.Meadow,Sat(light*(1.-p.Bog)*(1.-.8*p.Stone)*(.38+.72*glade)),blend);
        h.Biome=CommunityAt(f,x,y,s);
        return h;
    }

    const Profile* Cohort(const Ticket& t,int i,int j,double x,double y,const Habitat& h) const
    {
        const double blend=Transition(x,y);
        if (!blend) return Select(t,i,j,x,y,h);
        const auto& p=h.Ground.Patch;
        const double refuge=h.Maturity*(1.-p.Wind)*p.Soil;
        const double pioneer=Sat(.71*(1.-h.Maturity)+.46*h.Biome.Clearing+.27*p.Wind);
        // Bias only ecologically eligible profiles. A zero from Arbor's
        // grade, climate, salt or collision policy stays zero.
        return SelectWith(t,i,j,x,y,h,[&](const Profile& form,double fitness){
            double bias=.52+1.47*Sat(.65*h.TreeLine+p.Wind+.47*p.Stone);
            if (form.Code/100==2) bias=.55+3.2*refuge;
            if (form.Code/100==3) bias=.5+1.83*pioneer;
            if (form.Class==Age::Sapling) bias*=.51+1.5*h.Biome.Clearing;
            return fitness*Coast::Mix(1.,bias,blend);
        });
    }
};
}
}
