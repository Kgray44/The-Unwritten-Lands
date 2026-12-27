#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace Tailor
{
using Key = std::uint64_t;
enum class Grain { WarpDown, WeftDown };
enum class Use { Jacket, Curtain };
enum class Part { Back, LeftFront, RightFront, LeftArm, RightArm, LeftPocket, RightPocket, Drop };

// Resolved by the material owner, never inferred from a color or a mesh.
// Material is the world's Quartermaster code for this exact Keystone pin.
// Warp runs along stock length. Integer mm and micrograms throughout.
struct Fabric
{
    Key Material{}, Revision{};
    int Gsm{}, WarpStretchPermille{}, WeftStretchPermille{}, AbsorptionPermille{};
    int ThicknessMicrons{};
    bool operator==(const Fabric&) const = default;

    bool Valid() const
    {
        return Material && Revision && Gsm>=20 && Gsm<=2000 && ThicknessMicrons>0 &&
            ThicknessMicrons<=10000 && WarpStretchPermille>=0 && WarpStretchPermille<=500 &&
            WeftStretchPermille>=0 && WeftStretchPermille<=500 && AbsorptionPermille>=0 && AbsorptionPermille<=3000;
    }
};

// Pin is Keystone::Pin. The registry owner supplies a resolved mapping and
// an approved textile pin, never an inferred alias from a stock label.
template<class Pin>
std::optional<Fabric> ResolveFabric(const Pin& Resolved,const Pin& Approved,const Fabric& F)
{
    if (Resolved.Id.empty() || Resolved!=Approved || Resolved.Revision!=F.Revision || !F.Valid()) return {};
    return F;
}

struct PanelProperties
{
    Grain Down;
    int DownStretchPermille, AcrossStretchPermille;
    Key DryUg, WetUg;
};

// Also usable by the sail loft. Water is measured against dry mass, not a
// force multiplier. An unknown sample is distinct from a dry one.
inline std::optional<PanelProperties> Describe(const Fabric& F, Grain G, Key AreaMm2, int WaterPermille)
{
    if (!F.Valid() || (G!=Grain::WarpDown && G!=Grain::WeftDown) || !AreaMm2 ||
        AreaMm2>1000000000 || WaterPermille<0 || WaterPermille>F.AbsorptionPermille) return {};
    const bool Warp=G==Grain::WarpDown;
    const Key Dry=AreaMm2*F.Gsm;
    return PanelProperties{G,Warp ? F.WarpStretchPermille : F.WeftStretchPermille,
        Warp ? F.WeftStretchPermille : F.WarpStretchPermille,Dry,Dry+(Dry*WaterPermille+500)/1000};
}

struct Rect
{
    int X{},Y{},Width{},Length{};
    Key Area() const { return Key(Width)*Length; }
    bool operator==(const Rect&) const = default;
};

struct Pattern
{
    Use Product=Use::Jacket;
    Grain Down=Grain::WarpDown;
    int Width=560, Length=720; // finished flat jacket width or finished curtain width
    int Sleeve=600, Armhole=210, Allowance=12;
    bool Pockets=false, Lined=false;
    bool operator==(const Pattern&) const = default;
};

struct Panel
{
    Part Name{};
    Rect Cut{};
    bool Lining=false;
    bool operator==(const Panel&) const = default;
};

enum class Problem { None, Stock, Seam, GrainDirection, Width, Yardage, Dye, Changed, Access, Fit, Mount };
struct Layout
{
    Problem Error=Problem::Stock;
    Part At{};
    std::array<Panel,12> Panels{};
    std::array<Rect,12> Offcuts{};
    int Count{}, Returned{};
    Key Sewn{}, Usable{}, Waste{};
    bool operator==(const Layout&) const = default;
};

// Rectangular drop-shoulder construction. Each crosscut makes one strip.
// Paired parts share a strip and grain. Never rotate a sleeve to force a fit.
// Left/right are complementary (front opening and pocket placement mirror).
inline Layout Cut(const Pattern& P, int RollWidth, int Length)
{
    Layout L;
    if (RollWidth<=0 || RollWidth>10000 || Length<=0 || Length>100000) return L;
    const auto Reject=[](Problem Why,Part Where=Part::Back) { return Layout{Why,Where}; };
    if (P.Allowance<5 || P.Allowance>30 || P.Length<200 || P.Length>5000 ||
        P.Width<200 || P.Width>5000) return Reject(Problem::Seam);
    const int A=2*P.Allowance;
    int Y=0;
    auto Remnant=[&](Rect R)
    {
        if (R.Width<100 || R.Length<100) L.Waste+=R.Area();
        else { L.Offcuts[L.Returned++]=R; L.Usable+=R.Area(); }
    };
    auto Strip=[&](Part Left, int Width, int Drop, bool Lining=false, std::optional<Part> Right={})
    {
        const int Span=Right ? Width*2 : Width;
        if (Span>RollWidth || Y+Drop>Length)
        {
            L=Reject(Span>RollWidth ? Problem::Width : Problem::Yardage,Left);
            return false;
        }
        L.Panels[L.Count++]={Left,{0,Y,Width,Drop},Lining};
        if (Right) L.Panels[L.Count++]={*Right,{Width,Y,Width,Drop},Lining};
        L.Sewn+=Key(Span)*Drop;
        Remnant({Span,Y,RollWidth-Span,Drop});
        Y+=Drop;
        return true;
    };
    if (P.Product==Use::Jacket)
    {
        if (P.Down!=Grain::WarpDown) return Reject(Problem::GrainDirection);
        if (P.Width%2 || P.Width<400 || P.Width>800 || P.Length<500 || P.Length>1000 ||
            P.Sleeve<400 || P.Sleeve>850 || P.Armhole<150 || P.Armhole>300)
            return Reject(Problem::Seam,Part::LeftArm);
        for (int Layer=0; Layer<=(P.Lined ? 1 : 0); ++Layer)
        {
            if (!Strip(Part::Back,P.Width+A,P.Length+A,Layer!=0) ||
                !Strip(Part::LeftFront,P.Width/2+A,P.Length+A,Layer!=0,Part::RightFront) ||
                !Strip(Part::LeftArm,2*P.Armhole+A,P.Sleeve+A,Layer!=0,Part::RightArm)) return L;
        }
        if (P.Pockets && !Strip(Part::LeftPocket,150+A,170+A,false,Part::RightPocket)) return L;
    }
    else
    {
        if (P.Product!=Use::Curtain || P.Pockets || P.Lined ||
            P.Sleeve!=Pattern{}.Sleeve || P.Armhole!=Pattern{}.Armhole) return Reject(Problem::Seam,Part::Drop);
        if (P.Down!=Grain::WarpDown && P.Down!=Grain::WeftDown) return Reject(Problem::GrainDirection,Part::Drop);
        int W=P.Width+A, H=P.Length+A+60; // rod pocket
        if (P.Down==Grain::WeftDown) std::swap(W,H);
        if (!Strip(Part::Drop,W,H)) return L;
    }
    Remnant({0,Y,RollWidth,Length-Y});
    L.Error=Problem::None;
    return L;
}

// A dose is an individually traceable sachet, including the dye solids
// returned in the spent bath. No coloration of uncut remnants.
struct Bath
{
    Key Material{}, Lot{}, SolidsUg{}, CapacityMm2{};
    std::uint32_t Rgb{}; // sRGB, resolved for this lot
    int UptakePermille{};
    bool operator==(const Bath&) const = default;
    bool Covers(Key Area) const
    {
        return Material && Lot && SolidsUg && SolidsUg<=1000000000 && Rgb<=0xffffff &&
            CapacityMm2>=Area && UptakePermille>0 && UptakePermille<=1000;
    }
    Key BoundUg() const { return SolidsUg*UptakePermille/1000; }
};
}
