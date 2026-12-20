#pragma once
#include "../Wildwood.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <bit>
#include <cstdint>
#include <optional>
#include <vector>

namespace Verdant::Biosphere::Woodland
{
using World=Terra::Valley::World;
using Site=Terra::Valley::Site;
using Stem=Wildwood::Stem;
namespace TreeArt=Arbor::Stand;
inline constexpr double InfluenceM=8.;
inline constexpr int TextureSide=513;

struct Floor
{
    // Unitless ecological masks, independent of weather, view and display.
    // Leaves is all broadleaf litter. Maple and Birch preserve the split.
    double Shade{},Needles{},Leaves{},Moss{},Duff{},Disturbance{};
    double Maple{},Birch{},Breakage{},Regrowth{},Sun{},Drainage{},Lichen{};
    bool operator==(const Floor&) const=default;
};

inline double Unit(double x) {return std::clamp(x,0.,1.);}
inline bool Usable(const Site& p)
{
    const auto unit=[](double v){return v>=0. && v<=1.;};
    return unit(p.Soil) && unit(p.Bedrock) && unit(p.Exposure) && unit(p.Moisture) &&
        p.NormalZ>0. && p.NormalZ<=1. && p.CoastM>=0. && p.ChannelM>=0. &&
        std::isfinite(p.NormalX+p.NormalY+p.NormalZ+p.ElevationM+p.TemperatureC+p.CurvaturePerM+
                      p.CoastM+p.ChannelM+p.SedimentM+p.ScourM+p.TalusM+p.AreaM2);
}

// RGBA8 linear. Map texel (i,j) to (-512+2*i,-512+2*j) in local metres.
// A missing field must not be converted to a zero pixel.
inline std::array<std::uint8_t,4> Channels(const Floor& f)
{
    const auto byte=[](double v){return std::uint8_t(Unit(v)*255.+.5);};
    return {byte(f.Needles),byte(f.Leaves),byte(f.Moss),byte(f.Disturbance)};
}

// Caller owns the snapshot, including accepted tree count, exclusions and
// lifetime token. Add the exact outputs of Wildwood::Grow after vetoes.
// Neither transforms nor the source World are retained by reference.
class Canopy
{
    friend struct Rights; // read the frozen padded crowns
    static constexpr int Side=128;
    struct Source
    {
        Stem Tree;
        double Crown,Age;
        int Next=-1;
    };
    std::vector<Source> Parents;
    std::vector<int> Heads;
    Coast::U32 Digest{},Producer{},Seed{};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    std::weak_ptr<const Terra::Valley::Terrain::Contacts> Trial;
    bool Refined=false;
#endif
    std::uint64_t Signature=14695981039346656037ull;
    bool Failed=false;
    static int Cell(double x)
    {
        return std::min(Side-1,int((x+512.)/InfluenceM));
    }
    bool Stop() {Failed=true;return false;}
public:
    std::size_t Count() const {return Parents.size();}
    // Local identity of the accepted population, never a save or network key.
    std::uint64_t Snapshot() const {return Signature;}
    // Immutable signed order, including decorative saplings. No pointers
    // into the owner's transient transforms or the index escape.
    std::optional<Stem> Parent(std::size_t index) const
    {
        if (!Digest || Failed || index>=Count()) return {};
        return Parents[index].Tree;
    }
    std::size_t Bytes() const
    {
        return sizeof(*this)+Parents.capacity()*sizeof(Source)+Heads.capacity()*sizeof(int);
    }
    bool Add(const Stem& p)
    {
        if (Digest || Failed) return false;
        const auto* a=TreeArt::Find(p.Form);
        if (!a || a->Intent==TreeArt::Collision::RequiresAuthority || !p.Id ||
            !(p.X>=-512. && p.X<512. && p.Y>=-512. && p.Y<512. && std::isfinite(p.Z+p.Yaw)) ||
            !(p.Scale>=a->MinScale && p.Scale<=a->MaxScale) ||
            Count()>=std::size_t(4*Wildwood::Limit*Wildwood::Limit)) return Stop();
        const double age=a->Class==TreeArt::Age::Sapling ? .19 : a->Class==TreeArt::Age::Young ? .73 : 1.;
        Parents.push_back({p,p.Scale*a->CrownM,age});
        return true;
    }
    template<bool Independent=false>
    bool Freeze(const World& w)
    {
        return Seal<Independent>(w,[](const Stem&){return false;});
    }
private:
    friend class BankStand;
    template<bool Independent,class Fitted>
    bool Seal(const World& w,const Fitted& onBed)
    {
        if constexpr (Independent) if (!Lineage::Eligible(w)) return Stop();
        const auto domain=Independent ? Lineage::EcologyField(w).Seed : w.Field.Seed;
        if (Digest || Failed || !w.Valid() || !w.Producer || w.Field.Radius!=512. || w.Field.Relief!=84.)
            return false;
        std::sort(Parents.begin(),Parents.end(),[](const auto& a,const auto& b){return a.Tree.Id<b.Tree.Id;});
        Heads.assign(Side*Side,-1);
        for (int k=int(Count())-1;k>=0;--k)
        {
            auto& node=Parents[k];
            const auto& p=node.Tree;
            if ((k && p.Id==Parents[k-1].Tree.Id) || (p.Id>>32)!=w.Field.Seed) return Stop();
            const int u=int(p.Id&65535u)-Wildwood::Limit-1;
            const int v=int((p.Id>>16)&65535u)-Wildwood::Limit-1;
            if (u< -Wildwood::Limit || u>=Wildwood::Limit || v< -Wildwood::Limit || v>=Wildwood::Limit)
                return Stop();
            const auto anchor=Wildwood::Scatter(domain,u,v);
            if (std::abs(anchor.X-p.X)>.00001 || std::abs(anchor.Y-p.Y)>.00001) return Stop();
            const auto ground=w.At(p.X,p.Y);
            if (!ground || (std::abs(ground->ElevationM-p.Z)>.00001 && !onBed(p))) return Stop();
            const auto fold=[&](std::uint64_t n){Signature=(Signature^n)*1099511628211ull;};
            fold(p.Id);
            fold(p.Form);
            for (double value:{p.X,p.Y,p.Z,p.Scale,p.Yaw}) fold(std::bit_cast<std::uint64_t>(value));
            int& first=Heads[Side*Cell(p.Y)+Cell(p.X)];
            node.Next=first;
            first=k;
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Trial=w.TrialFloor;
        Refined=bool(w.TrialFloor);
#endif
        Producer=w.Producer;
        Seed=w.Field.Seed;
        Digest=w.Digest;
        return true;
    }
public:
    bool Current(const World& w) const
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Refined!=bool(w.TrialFloor) || (Refined && Trial.lock()!=w.TrialFloor)) return false;
#endif
        return !Failed && Digest && w.Valid() && w.Producer==Producer && w.Digest==Digest &&
            w.Field.Seed==Seed && w.Field.Radius==512. && w.Field.Relief==84.;
    }

    std::optional<Floor> At(const World& w,double x,double y) const
    {
        if (!Current(w)) return {};
        const auto site=w.At(x,y);
        if (!site || !Usable(*site)) return {};
        return Read(w.Field,*site,x,y);
    }

private:
    Floor Read(const Coast::Field& field,const Site& p,double x,double y) const
    {
        using Coast::Ramp;
        Floor f;
        if (p.ElevationM<=0.) return f;
        const double grade=std::sqrt(std::max(0.,1.-p.NormalZ*p.NormalZ))/p.NormalZ;
        const double land=Ramp(.32,2.5,p.ElevationM)*Ramp(.25,5.,p.CoastM);
        const double hollow=Ramp(-.04,.06,p.CurvaturePerM);
        const double pocket=field.Noise(x,y,5.8,19101);
        const double wind=field.Noise(x,y,81.,19102);
        // Sheltered lee, slight prevailing easterly drift and downhill
        // collection. These are long-term proxies, never a live gust.
        const double dx=.34+.52*p.Exposure+.82*p.NormalX;
        const double dy=.48*wind+.82*p.NormalY;
        double light=1.,maple=0.,birch=0.,needles=0.,fallen=0.,juvenile=0.;
        const int i=Cell(x),j=Cell(y);
        for (int b=std::max(0,j-1);b<=std::min(Side-1,j+1);++b)
        for (int a=std::max(0,i-1);a<=std::min(Side-1,i+1);++a)
        for (int k=Heads[b*Side+a];k!=-1;k=Parents[k].Next)
        {
            const auto& n=Parents[k];
            const auto& tree=n.Tree;
            const double u=x-tree.X,v=y-tree.Y,d2=u*u+v*v;
            if (d2>=InfluenceM*InfluenceM) continue;
            const double r=n.Crown;
            const bool spruce=tree.Form/100==1;
            const bool broken=tree.Form==103;
            const double canopy=1.-Ramp(.04*r*r,1.56*r*r,d2);
            light*=1.-canopy*n.Age*(broken ? .49 : spruce ? .89 : tree.Form==302 ? .69 : .81);
            // Fine needles stay near the parent, leaves travel farther.
            const double drift=spruce ? .49 : 1.;
            const double l=u-drift*dx,m=v-drift*dy;
            const double spread=r*(spruce ? 1.13 : 1.27)+1.21;
            const double deposited=n.Age*(1.-Ramp(.08*spread*spread,spread*spread,l*l+m*m))*
                                   (1.-Ramp(36.,64.,d2));
            if (spruce) needles+=deposited;
            else if (tree.Form/100==2) maple+=deposited;
            else birch+=deposited;
            fallen+=deposited*(broken ? .98 : .06+.13*p.Exposure);
            juvenile+=canopy*double(n.Age<.3);
        }
        const double wet=p.Moisture;
        const double wash=Ramp(.008,.15,p.ScourM)*(1.-Ramp(2.,11.,p.ChannelM));
        const double retention=land*(1.-Ramp(.32,.86,grade))*(1.-.76*wash)*
            Unit(.82+.21*hollow+.3*pocket-.21*p.Exposure);
        const double total=maple+birch+needles;
        const double mass=retention*1.76/(1.+1.76*total);
        f.Shade=1.-light;
        f.Needles=needles*mass;
        f.Maple=maple*mass;
        f.Birch=birch*mass;
        f.Leaves=f.Maple+f.Birch;
        f.Breakage=Unit(fallen)*retention;
        f.Sun=Unit(light*(.81+.17*p.NormalY+.12*p.Exposure));
        f.Drainage=Unit(.28+.47*Ramp(.04,.47,grade)+.21*p.Exposure+.16*p.Bedrock+
                        .18*(1.-hollow)-.27*wet-.15*Ramp(.2,1.2,p.SedimentM));
        f.Disturbance=land*Unit(.67*f.Breakage+.61*wash+.52*Ramp(.04,.57,p.TalusM)+
                                 .43*Ramp(.48,.94,p.Exposure)*Ramp(.18,.68,grade));
        f.Duff=Unit((f.Needles+f.Leaves)*(.76+.24*p.Soil)+retention*.17*f.Shade);
        const double shade=Unit(.78*f.Shade+.31*(1.-f.Sun)+.13*hollow-.18*p.Exposure);
        f.Moss=land*Ramp(.19,.59,wet)*Unit(.16+.84*shade+.3*pocket)*
               (1.-.62*wash)*(1.-.46*Ramp(.57,1.2,grade));
        f.Lichen=land*p.Bedrock*(1.-.71*f.Moss)*Unit(.3+.44*p.Exposure+.23*hollow-.24*wash);
        f.Regrowth=Unit(.33*juvenile+2.75*light*f.Shade+.38*f.Breakage)*land*
                   p.Soil*(1.-.78*wash);
        return f;
    }
};
}
