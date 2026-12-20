#pragma once
#include "Wrack.h"
#include "Nectar.h"

namespace Verdant::Zephyr
{
// Weather and site are borrowed at emission. No second weather or placement map.
struct Patch
{
    double Shade{},Sun{},Meadow{},Moisture{},Temperature{},Exposure{},Bedrock{},WaterDistance{};
    double Insects{.5},Shelter{},GrassHeight{};
};

inline std::optional<Kind> Activity(const Patch& site,Breeze air,bool daylight,bool water,double draw,double windDraw=.5)
{
    const double wind2=air.Wind.Squared();
    if (air.Rain>.08 || site.Temperature<5.) return {};
    const double lee=std::clamp(site.Shelter+.12*site.Shade,0.,1.);
    const double localWind2=wind2*std::pow(1.-.8*lee,2.);
    const bool humid=site.Moisture>.63 || site.WaterDistance<2.5 || water ||
        (lee>.35 && site.Moisture+.17*air.Wet>.48 && site.Insects>.19);
    if (humid && daylight && site.Temperature>9. && localWind2<18. &&
        draw<.24+.64*site.Insects+.15*lee)
        return Kind::Gnat;
    if (water || !daylight || air.Wet>.36) return {};
    // Limit new material in violent wind without erasing an existing
    // flight. Keep the species draw independent of the wind threshold.
    const double speed=LeeWind(std::sqrt(wind2),site.Shelter);
    if (!(speed>=.5 && speed<18.) || windDraw<Coast::Ramp(12.,18.,speed)) return {};
    if (air.Wet<.08 && air.Rain<.005 && site.Bedrock>.36 && site.Exposure>.56 && speed>7. && air.Gust>.55)
        return Kind::Grit;
    if (site.Sun<.35) return {};
    if (site.Meadow>.24 && site.Shade<.44)
        return draw>.48 ? Kind::Tuft : Kind::Pollen;
    if (air.Wet<.08 && air.Rain<.005 && site.Shade>.18 && site.Shade<.69 && site.Moisture<.59 && draw<.35)
        return Kind::Dust;
    return {};
}

// Existing stands have a wide setback. Riverbank has closer sources.
// Represent material already carried in from upstream. Try one bank per
// opportunity and never release a new airborne particle over water.
inline Flake WashIn(const Biosphere::Woodland::Canopy& stand,Profiles profiles,V point,const Surface& hit,
                    unsigned key,unsigned& reads)
{
    const V drift{hit.Current.X,hit.Current.Y,0.};
    if (!Wrack::CanSupply(hit)) return {};
    const V along=drift.Unit();
    const V across{-along.Y,along.X,0.};
    const bool left=Draw(key,23)<.5;
    const Wrack::Reach reach{point,along,across*(left ? -1. : 1.)};
    const auto stem=hit.WoodedBank ?
        Select(stand,profiles,reach.Focus(),key,reads,8.,reach) :
        Select(stand,profiles,point-along*10.+across*(left ? -17. : 17.),key,reads);
    if (!stem) return {};
    const double dx=stem->Tree.X-point.X,dy=stem->Tree.Y-point.Y;
    if (dx*along.X+dy*along.Y> -1. || dx*dx+dy*dy>30.*30.) return {};
    auto f=Shed(*stem,key);
    if (!f.Parent) return {};
    if (f.Type==Kind::Needle || Draw(key,24)<.25)
    {
        f.Type=Kind::Twig;
        f.Length=.074+.082*Draw(key,25);
    }
    f.P=point;
    f.P.Z=hit.Height;
    f.ArrivedByWater=true;
    f.Life=5.+4.*f.Tint;
    Touch(f,hit);
    return f;
}

inline bool EntryOpen(const Pool& pool,V point,V eye,V current)
{
    const V approach=eye-point;
    if (approach.X*approach.X+approach.Y*approach.Y<2.6*2.6 ||
        approach.X*current.X+approach.Y*current.Y<=0.) return false;
    unsigned count=0;
    for (const auto& slot:pool.Slots)
        if (slot.ArrivedByWater && (++count>=3 || (slot.P-point).Squared()<.36)) return false;
    return true;
}

// Hectare-scale fields select habitat. A jittered grid selects a small
// stationary patch within it. The eye selects cells, never their position.
inline V Pocket(V eye,unsigned digest,unsigned key)
{
    constexpr double step=1.32;
    const int x=int(std::floor(eye.X/step))+int(7.*Draw(key,15))-3;
    const int y=int(std::floor(eye.Y/step))+int(7.*Draw(key,16))-3;
    return {step*(x+.08+.84*Coast::Unit(digest,x,y,27410)),
            step*(y+.08+.84*Coast::Unit(digest,x,y,27411)),0.};
}

// At most one nearby environmental probe per emission opportunity.
// Camera defines the budget area only, never an attachment or a moving origin.
template<class Contact>
inline Flake Nearby(const Terra::Valley::World& world,const Biosphere::Woodland::Canopy& stand,
                    Profiles profiles,const Pool& pool,V eye,Breeze air,bool daylight,unsigned key,Contact&& sample,Frame& result,
                    const Ecoregions::Profiles& regions=Ecoregions::Defaults)
{
    if (!(std::abs(eye.X)<512. && std::abs(eye.Y)<512.)) return {};
    const V point=Pocket(eye,world.Digest,key);
    const double x=point.X,y=point.Y;
    const double r2=(x-eye.X)*(x-eye.X)+(y-eye.Y)*(y-eye.Y);
    if (r2<.64 || r2>27.) return {};
    const auto site=world.At(x,y);
    if (!site || !Biosphere::Woodland::Usable(*site) || std::abs(site->ElevationM-eye.Z)>6.) return {};
    const auto cover=stand.At(world,x,y);
    if (!cover) return {};
    const auto plants=Wildwood::Habitat(world.Field,x,y,site->ElevationM,std::tan(site->SlopeRad),site->Moisture);
    Patch patch{cover->Shade,cover->Sun,plants.Meadow,site->Moisture,site->TemperatureC,
                      site->Exposure,site->Bedrock,site->WaterM};
    if (const auto region=Ecoregions::Sample(world,x,y,*site,cover->Shade,regions))
    {
        patch.Meadow=std::lerp(patch.Meadow,double(region->Grass),.45);
        patch.Temperature=region->TemperatureC;
        patch.Exposure=region->Exposure;
        patch.Moisture=std::lerp(patch.Moisture,double(region->Humidity),.45);
        patch.Insects=region->Insects;
        patch.Shelter=region->Shelter;
        patch.GrassHeight=region->TuftHeight;
    }
    ++result.Queries;
    const auto hit=sample(V{x,y,site->ElevationM});
    if (!hit) return {};
    if (hit->Creek && EntryOpen(pool,{x,y,hit->Height},eye,hit->Current))
    {
        const auto debris=WashIn(stand,profiles,{x,y,hit->Height},*hit,key,result.Reads);
        if (debris.Active()) return debris;
    }
    if (hit->Rain>=0.) air.Rain=hit->Rain;
    if (hit->Gust>=0.) air.Gust=hit->Gust;
    const auto kind=Activity(patch,air,daylight,hit->Water,Draw(key,17),Draw(key,50));
    if (!kind) return {};
    Flake f;
    f.Type=*kind;
    f.Tint=Draw(key,18);
    f.Angle=Tau*Draw(key,19);
    f.PhaseRad=Tau*Draw(key,20);
    f.Life=f.Type==Kind::Grit ? 1.8 : 3.+3.*f.Tint;
    f.Shelter=patch.Shelter;
    f.LocalRain=air.Rain;
    f.LocalGust=air.Gust;
    // Pollen and dust stand for small clusters of grains and dry fibres.
    // Keep them below seed scale, and leave open space between releases.
    const bool fine=f.Type==Kind::Dust || f.Type==Kind::Pollen;
    if (fine || f.Type==Kind::Tuft)
    {
        unsigned live=0;
        for (const auto& other:pool.Slots)
        {
            if (!other.Active() || (other.Type!=Kind::Dust && other.Type!=Kind::Pollen && other.Type!=Kind::Tuft)) continue;
            V d=other.Anchor-point;
            d.Z=0.;
            if (++live>=4 || d.Squared()<.16) return {};
        }
        f.SunAccess=std::clamp(patch.Sun,0.,1.);
    }
    f.Length=f.Type==Kind::Tuft ? .021+.008*f.Tint : f.Type==Kind::Gnat ? .006+.002*f.Tint :
             f.Type==Kind::Pollen ? .004+.002*f.Tint : f.Type==Kind::Dust ? .003+.002*f.Tint : .0035;
    const double height=f.Type==Kind::Grit ? .11 : f.Type==Kind::Gnat ? .89+.86*Draw(key,21) :
                        f.Type==Kind::Tuft ? .44+.59*patch.GrassHeight : .72+1.04*Draw(key,21);
    f.P=f.Anchor={x,y,hit->Height+height};
    if (f.Type==Kind::Tuft)
        f.Velocity.Z=.24*std::min(1.,air.Wind.Squared())*(1.+air.Gust);
    if (f.Type==Kind::Gnat)
    {
        unsigned nearby=0;
        for (const auto& other:pool.Slots)
            if (other.Active() && other.Type==Kind::Gnat &&
                (++nearby>=4 || (other.Anchor-f.Anchor).Squared()<.08)) return {};
    }
    return f;
}

inline void Drip(Flake& f)
{
    f.Type=Kind::Drop;
    f.Length=.006+.005*f.Tint;
    f.Life=2.4;
}

// Small, observer-local film on real occupied leaf points. A wet floor alone
// cannot supply it. Each release spends part of the intercepted shower.
struct Interception
{
    struct Tip
    {
        Flake Bead{};
        std::size_t Index{};
        std::uint8_t Profile{};
        double Water{},Drying{},Wait{};
    };
    std::array<Tip,6> Tips{};
    unsigned Cursor{};

    void Dry(V eye,double dt)
    {
        for (auto& t:Tips) if (t.Water>0.)
        {
            const V d=t.Bead.P-eye;
            if (d.Squared()>400. || d.X*d.X+d.Y*d.Y>36.) {t={};continue;}
            t.Water-=t.Drying*dt;
            t.Wait-=dt;
        }
    }

    template<class Contact>
    void Catch(const Terra::Valley::World& world,const Biosphere::Woodland::Canopy& stand,
               Profiles profiles,V eye,unsigned key,Contact& sample,Frame& result,
               const Ecoregions::Profiles& regions,Pool& pool)
    {
        const auto parent=Select(stand,profiles,eye,key,result.Reads,6.);
        if (!parent) return;
        auto f=Shed(*parent,key);
        if (!f.Parent) return;
        const auto& tree=parent->Tree;
        // Favor branches within a few metres horizontally. Height does not
        // exclude HighFork and other tall sources above the standing viewer.
        double best=4.6*4.6;
        bool found=false;
        unsigned lane=30;
        for (const auto& seat:Arbor::ShedPoints::Forms[parent->Profile].Seats)
        {
            const V p=RestPoint(tree,seat),d=p-eye;
            const double score=(d.X*d.X+d.Y*d.Y)*(1.+.55*Draw(key,lane++));
            if (score>=best || d.Z<-.35) continue;
            f.P=p;
            best=score;
            found=true;
        }
        if (!found) return;
        ++result.Queries;
        const auto hit=sample(f.P);
        if (!hit || hit->Height+.35>=f.P.Z) return;
        const double rain=hit->Rain<0. ? 0. : hit->Rain;
        if (rain<.05) return;
        const auto floor=stand.At(world,f.P.X,f.P.Y);
        if (!floor) return;
        const auto place=Ecoregions::Sample(world,f.P.X,f.P.Y,floor->Shade,regions);
        if (!place || place->TemperatureC<=0.) return;
        const double hold=.32+.41*place->Shelter+.27*place->Humidity;
        Drip(f);
        f.LocalRain=rain;
        f.LocalGust=hit->Gust;
        Tip* target=nullptr;
        for (auto& t:Tips)
        {
            if (t.Water>0. && (t.Bead.P-f.P).Squared()<.0001) {target=&t;break;}
            if (!target || t.Water<target->Water) target=&t;
        }
        const double retained=std::min(1.,(.33+.67*rain)*(.56+.64*hold));
        *target={f,parent->Index,parent->Profile,retained,.024+.023*(1.-hold),.4+Draw(key,36)};
        if (pool.Admit(f)) {++result.Emitted;++result.Drips;}
    }

    template<class Contact>
    bool Drain(const Biosphere::Woodland::Canopy& stand,Profiles profiles,Pool& pool,
               unsigned key,Contact& sample,Frame& result)
    {
        if (profiles.size()!=stand.Count()) return false;
        for (unsigned n=0;n<Tips.size();++n)
        {
            auto& t=Tips[Cursor++%Tips.size()];
            if (t.Water<.15 || t.Wait>0.) continue;
            ++result.Reads;
            const auto parent=stand.Parent(t.Index);
            if (!parent || parent->Id!=t.Bead.Parent || profiles[t.Index]!=t.Profile) {t={};return true;}
            ++result.Queries;
            const auto hit=sample(t.Bead.P);
            if (!hit || hit->Height+.35>=t.Bead.P.Z) {t={};return true;}
            auto f=t.Bead;
            f.LocalGust=hit->Gust;
            f.LocalRain=hit->Rain;
            f.Length*=.74+.26*t.Water;
            t.Wait=(.85+2.2*Draw(key,37))/(1.+std::max(0.,hit->Gust));
            t.Water-=.19+.09*Draw(key,38);
            if (pool.Admit(f)) {++result.Emitted;++result.Drips;}
            return true;
        }
        return false;
    }
};

// Shares all rendering, contact and liveness slots with the canopy.
// A dry sole can dislodge the measured deposited litter even when the
// local transient slots have just turned over. Consume one ambient chance.
struct Footfall
{
    V Point{},Heading{};
    double Speed{};

    template<class Contact>
    Flake Scatter(const Terra::Valley::World& world,const Biosphere::Woodland::Canopy& stand,
                  Profiles profiles,V eye,Breeze air,unsigned key,Contact& sample,Frame& result) const
    {
        if (Speed<=4.6 || air.Wet>=.24 || air.Rain>=.03 || (Point-eye).Squared()>64.) return {};
        const auto cover=stand.At(world,Point.X,Point.Y);
        if (!cover || cover->Leaves+cover->Needles<.075) return {};
        const auto parent=Select(stand,profiles,Point+V{0.,0.,2.},key,result.Reads,5.);
        if (!parent) return {};
        auto leaf=Shed(*parent,key);
        if (!leaf.Active() || leaf.Type==Kind::Samara) return {};
        const double mass=leaf.Type==Kind::Maple ? cover->Maple : leaf.Type==Kind::Birch ? cover->Birch : cover->Needles;
        if (mass<.055) return {};
        ++result.Queries;
        const auto ground=sample(Point);
        if (!ground || ground->Water || ground->Rain>=.03 || std::abs(ground->Height-Point.Z)>.12) return {};
        const double step=Coast::Ramp(4.6,7.6,Speed);
        const V side{-Heading.Y,Heading.X,0.};
        leaf.P={Point.X,Point.Y,ground->Height+.003};
        leaf.LocalRain=ground->Rain;
        leaf.LocalGust=ground->Gust;
        leaf.Life=3.+leaf.Tint;
        Lift(leaf,Heading*(.9+1.34*step)+side*(3.2*Draw(key,41)-1.6),1.48+1.38*step);
        return leaf;
    }
};

struct Underlight
{
    double Delay{};
    unsigned Sequence{};
    Interception Film;
    Footfall Step;
    double Recovery{};

    void Queue(Footfall foot)
    {
        if (Recovery<=0. && foot.Speed>4.6) Step=foot;
    }

    template<class Contact,class Light>
    Frame Advance(Pool& pool,const Terra::Valley::World& world,const Biosphere::Woodland::Canopy& stand,
                  Profiles profiles,V eye,Breeze air,double delta,Contact&& sample,Light&& daylight,
                  const Ecoregions::Profiles& regions=Ecoregions::Defaults,Bud flower={})
    {
        Frame result;
        if (!(delta>0.) || !std::isfinite(delta)) return result;
        Film.Dry(eye,std::min(delta,1./15.));
        Delay-=std::min(delta,1./15.);
        Recovery-=std::min(delta,1./15.);
        if (Step.Speed>0.)
        {
            const auto foot=Step;
            Step={};
            Recovery=.36;
            const unsigned id=Coast::Scramble(world.Digest^unsigned(std::abs(foot.Point.X)*1231.)^Sequence);
            const auto leaf=foot.Scatter(world,stand,profiles,eye,air,id,sample,result);
            if (pool.Admit(leaf)) {++result.Emitted;++result.Released;}
            return result;
        }
        if (Delay>0.) return result;
        const unsigned key=Coast::Scramble(world.Digest^0xb9edbb49u^(++Sequence*0x639b653du));
        Delay=.38+.79*Draw(key,11);
        if (air.Rain>.05 && Draw(key,12)<.85)
        {
            Delay*=.65;
            Film.Catch(world,stand,profiles,eye,key,sample,result,regions,pool);
        }
        else if (Film.Drain(stand,profiles,pool,key,sample,result))
            Delay*=.46;
        else
        {
            const auto born=flower.Token && Draw(key,48)<.55 ?
                Visit(world,stand,flower,air,daylight(),key,sample,result,regions) :
                Nearby(world,stand,profiles,pool,eye,air,daylight(),key,sample,result,regions);
            if (pool.Admit(born))
            {
                ++result.Emitted;
                if (born.ArrivedByWater)
                {
                    ++result.WaterEntries;
                    result.IncomingParent=born.Parent;
                }
            }
        }
        return result;
    }
};
}
