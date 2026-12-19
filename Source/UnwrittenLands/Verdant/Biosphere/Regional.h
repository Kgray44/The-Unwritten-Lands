#pragma once
#include "Understory.h"
#include "UplandOpening.h"
#include "../Arbor/Stand.h"
#include "../Terra/Valley.h"

namespace Verdant::Biosphere::Regional
{
namespace LibraryTree=Verdant::Arbor::Stand;
using LibraryTree::Age;
using LibraryTree::Collision;
using LibraryTree::Profile;
using LibraryTree::Range;

// Explicit immutable selection at world creation. No mesh-load, observer
// or graphics state enters this choice. Expanded includes preview profiles.
enum class Palette : unsigned { Spruce=1, Expanded=2 };
inline constexpr unsigned Revision=1;
inline constexpr unsigned EastCove=0x54530103u;
inline constexpr unsigned ConnectedRevision=2;
template<class World>
constexpr unsigned ProducerOf(const World& w)
{
    if constexpr (requires {w.Producer;}) return w.Producer;
    else return Terra::Valley::Revision;
}
struct Ticket
{
    std::array<std::uint32_t,4> World{};
    Key Terrain{},Edits{},Epoch{},Serial{};
    unsigned Rules{},TerrainRevision{};
    Palette Forms{};
    Request Tile{};
    bool Valid() const
    {
        const auto& r=Tile;
        return World!=std::array<std::uint32_t,4>{} && Terrain && Edits && Epoch && Serial &&
            ((Rules==Revision && (TerrainRevision==Terra::Valley::Revision || TerrainRevision==EastCove ||
                (Forms==Palette::Expanded && UplandOpening(r.Field,TerrainRevision,Terrain)))) ||
             (Rules==ConnectedRevision && TerrainRevision==UplandProducer)) &&
            (Forms==Palette::Spruce || Forms==Palette::Expanded) &&
            r.Recipe==8 && r.Library==1 && r.Profile==1 &&
            r.Field.Radius==512. && r.Field.Relief==84. &&
            r.X>=-43 && r.X<43 && r.Y>=-43 && r.Y<43;
    }
    bool operator==(const Ticket& b) const
    {
        const auto& a=Tile;
        return World==b.World && Terrain==b.Terrain && Edits==b.Edits && Epoch==b.Epoch &&
            Serial==b.Serial && Rules==b.Rules && TerrainRevision==b.TerrainRevision && Forms==b.Forms &&
            a.Uses(b.Tile.Field) && a.X==b.Tile.X && a.Y==b.Tile.Y && a.Recipe==b.Tile.Recipe &&
            a.Profile==b.Tile.Profile && a.Library==b.Tile.Library;
    }
};

// Shared field conversion for the measured Terra adapter and isolated
// fixtures. Core supplies the final carved Z. Temperature, infiltration,
// sunlight, salt and years since disturbance are artistic proxies.
struct Soil
{
    double Elevation,East,North,Curvature,Water,Wind,Rock,Loam,Hardness,Temperature;
    double Sediment,Scour,Talus,Area,CoastDistance,Channel;
    bool Valid() const
    {
        for (double v:{Water,Wind,Rock,Loam,Hardness}) if (!(v>=0. && v<=1.)) return false;
        return std::isfinite(Elevation+East+North+Curvature+Temperature+Sediment+Scour+Talus+Area+CoastDistance+Channel)
            && Area>=0. && CoastDistance>=0. && Channel>=0.;
    }
};
static_assert(Terra::Valley::Revision==0x54530101u && Terra::Valley::Recipe==8);
inline Soil FromValley(const Terra::Valley::Site& p)
{
    return {p.ElevationM,-p.NormalX/p.NormalZ,-p.NormalY/p.NormalZ,p.CurvaturePerM,
        p.Moisture,p.Exposure,p.Bedrock,p.Soil,p.Hardness,p.TemperatureC,
        p.SedimentM,p.ScourM,p.TalusM,p.AreaM2,p.CoastM,p.ChannelM};
}
struct Habitat
{
    Site Ground;
    Community Biome;
    double Maturity{},TreeLine{},Grove{};
};
inline Habitat Describe(const Coast::Field& f,double x,double y,const Soil& g,double z,double shade)
{
    if (!g.Valid() || !std::isfinite(z) || !(shade>=0. && shade<=1.)) return {};
    const double bank=1.-Ramp(1.8,14.,g.Channel);
    auto p=Mosaic::Survey(f,x,y,z,g.East,g.North,g.Curvature,bank,shade);
    const double altitude=Ramp(.27,.94,z/f.Relief);
    const double salt=std::max(1.-Ramp(.75,2.4,z),(1.-Ramp(2.,36.,g.CoastDistance))*(1.-Ramp(2.,14.,z)));
    // Terra's dominant triangle corner is a category, unsuitable for
    // weighting edges. As in V4 Watershed, retained talus is already part
    // of mobile sediment. Keep fine alluvium and coarse slides disjoint.
    const double fine=std::max(0.,g.Sediment-g.Talus);
    const double scree=Ramp(.01,.11,g.Talus)*Ramp(.10,.40,p.Grade);
    const double alluvium=Ramp(.005,.13,fine)*(1.-Ramp(.11,.32,p.Grade));
    const double coast=std::max(salt,(1.-Ramp(1.,10.,g.CoastDistance))*(1.-Ramp(1.,4.,z)));
    p.Canopy=shade;
    p.Stone=Sat(.84*g.Rock+.16*g.Hardness+.25*g.Talus+.22*scree);
    p.Soil=Sat(g.Loam+.12*fine-.19*g.Scour-.21*g.Talus);
    p.Wind=g.Wind;
    const double catchment=Ramp(32.,1200.,g.Area);
    p.Drainage=Sat(.56+.38*p.Grade+.18*p.Stone+.12*p.Crest-.24*catchment-.20*bank-.11*alluvium);
    // Use a root-zone estimate. Loam holds some of the available
    // water between rain events, exposed rock and steep ground drain.
    p.Water=Sat(.9*g.Water+.17*p.Soil*(1.-.55*p.Drainage)+.13*bank+.06*catchment-.08*p.Grade);
    p.Warmth=Sat(.65+.06*(g.Temperature-13.)-.43*altitude+.08*p.Aspect-.13*g.Wind+.09*f.Noise(x,y,149.,9101));
    const double sun=Sat(.74+.20*p.Aspect-.16*p.Grade)*(1.-.86*shade);
    const double treeLine=Ramp(.65,.94,z/f.Relief+.14*p.Wind+.09*p.Crest-.08*p.Aspect);
    const double mature=Ramp(-.61,.53,.67*f.Noise(x,y,57.,9102)+.47*f.Noise(x,y,19.,9103)-.16*p.Wind);
    const double region=Ramp(-.66,.36,f.Noise(x,y,104.,9104)+.42*f.Noise(x,y,24.,9105));
    const double low=1.-Ramp(.25,.68,p.Grade);
    p.Bog=Ramp(.58,.84,p.Water)*(1.-Ramp(.24,.59,p.Drainage))*low;
    p.Fell=Sat(treeLine+.24*altitude*p.Wind);
    p.Dune=coast*(1.-p.Stone)*Ramp(.94,2.9,z);
    p.Strand=coast*(1.-p.Stone);
    p.Bluff=Sat(p.Stone*Ramp(.28,.77,p.Grade));
    p.Gully=bank*Ramp(.16,.59,p.Grade);
    const double green=low*Ramp(.9,3.,z)*(1.-treeLine)*(1.-coast);
    p.Wood=green*shade*p.Soil*(.63+.37*mature);
    p.Glade=green*(1.-shade)*region*(.44+.56*p.Water);
    p.Meadow=green*(1.-shade)*(1.-.76*p.Stone)*(.98-.55*region);
    const Site site{p,z,bank,coast,sun,Source::Geographic};
    if (!site.Valid()) return {};
    const auto c=CommunityAt(f,x,y,site);
    // Several cohorts may have seeded this patch. The probability
    // of a surviving slot rises fastest on previously sparse margins.
    const double pulse=green*(.07+.93*region)*(.42+.58*mature)*(1.-.98*c.Opening)*
        (1.-.91*p.Bog)*Ramp(.12,.49,p.Soil)*(1.-.76*p.Stone);
    const double vacant=1.-pulse;
    const double grove=1.-vacant*vacant*vacant;
    return {site,c,mature,treeLine,grove};
}

// One pre-thinning slot per signed three-metre cell. An ID is local to
// the world and recipe. Never pack species, survivor order or asset index.
inline constexpr Key TrunkId(int i,int j) {return LocalId(i,j,0)+(3ull<<40);}
inline constexpr int Pitch=3,Side=TileM/Pitch,Slots=Side*Side;
inline constexpr int Halo=5,Width=Side+2*Halo;
inline constexpr double ShadeReach=4.7,Conflict=5.64;
static_assert(Halo*Pitch>Spread+2.*MaxScale*1.06+ShadeReach+Conflict);
inline constexpr int RequiredHalo=Halo*Pitch+2; // includes support samples

struct Tree
{
    Key Id;
    int I,J;
    std::uint32_t Form;
    Age Class;
    Collision Intent;
    double X,Y,Z,Yaw,Scale,Root,Crown,Radius,Height,Clearance,Relief,Grade;
    double Maturity,Score;
    bool operator==(const Tree&) const = default;
};
struct Candidate {Tree Value;double Rank;};
struct Result
{
    Ticket Input{};
    std::array<Tree,Slots> Trunks{};
    int Count=0,Physical=0;
    Tile Layer{};
    Habitat Center{};
    std::span<const Tree> Trees() const {return {Trunks.data(),std::size_t(Count)};}
    bool Ready(const Ticket& current) const
    {
        return Layer.Mix.Revision==1 && current.Valid() && Input==current;
    }
};

inline double Preference(Range range,double value)
{
    // The profile ranges are artistic optima. Only grade, salt,
    // geometry and support tolerances act as hard limits.
    return Ramp(range.Min-.14,range.Min,value)*(1.-Ramp(range.Max,range.Max+.14,value));
}
inline double Fitness(const Profile& form,const Habitat& h,Mosaic::Tree cohort)
{
    const auto& s=h.Ground;
    const auto& p=s.Patch;
    if (form.Intent==Collision::RequiresAuthority || form.Class==Age::Fallen ||
        p.Grade>form.MaxGrade || s.Salt>form.MaxSalt) return 0.;
    const double fit=Preference(form.Warmth,p.Warmth)*Preference(form.Moisture,p.Water)*
        Preference(form.Drainage,p.Drainage)*Preference(form.Exposure,p.Wind)*Preference(form.Sun,s.Sun);
    const double age=h.Maturity;
    const double pioneer=cohort==Mosaic::Tree::Birch || cohort==Mosaic::Tree::Alder ? 1.7 : .84;
    const double gap=h.Biome.Opening;
    switch (form.Code)
    {
        case 101:return fit*(1.20-.94*age);
        case 102:return fit*(.22+age)*(.51+p.Wind);
        case 103:return fit*(.12+.43*p.Wind+.60*gap)*(cohort==Mosaic::Tree::Snag ? 3. : .67);
        case 201:return fit*(.16+.46*gap+.38*(1.-age));
        case 202:return fit*(.18+.97*age)*(1.-.57*p.Wind);
        case 203:return fit*(.12+.87*age)*(.54+.56*p.Wind);
        case 301:return fit*pioneer*(.09+.79*gap+.35*(1.-age));
        case 302:return fit*pioneer*(1.13-.88*age);
        default:return 0.;
    }
}
template<class PreferenceFor>
inline const Profile* SelectWith(const Ticket& key,int i,int j,double x,double y,const Habitat& h,
                                 const PreferenceFor& preference)
{
    const auto& f=key.Tile.Field;
    const auto cohort=Mosaic::Succession(f,i,j,x,y,h.Ground.Patch);
    const Profile* best=nullptr;
    double top=-1.;
    for (const auto& form:LibraryTree::Forms)
    {
        if (key.Forms==Palette::Spruce && form.Code/100!=1) continue;
        const double weight=preference(form,Fitness(form,h,cohort));
        if (weight<=0.) continue;
        // Explicit code lane, independent of the palette array order.
        const double score=weight*(.08+.92*Coast::Unit(f.Seed,i,j,9300+form.Code));
        if (score>top || (score==top && best && form.Code<best->Code))
        {top=score;best=&form;}
    }
    return top>.018 ? best : nullptr;
}
inline const Profile* Select(const Ticket& key,int i,int j,double x,double y,const Habitat& h)
{
    return SelectWith(key,i,j,x,y,h,[](const Profile&,double weight){return weight;});
}
inline bool Approach(const Tree& t)
{
    // Keep low foliage and its sway outside the first-person corridor.
    const double r=t.Clearance<2.2 ? std::max(t.Root,t.Crown) : t.Root;
    return std::hypot(t.X,t.Y)>=6.+r && (t.X< -r || std::abs(t.Y)>=2.28+r);
}
inline bool Compete(const Tree& a,const Tree& b)
{
    const double d=std::max(a.Root+b.Root+.18,.52*(a.Crown+b.Crown));
    const double x=a.X-b.X,y=a.Y-b.Y;
    return x*x+y*y<d*d;
}
}
