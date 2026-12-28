#pragma once
#include "Measurements.h"

// Paper dividers for a measured straight reference length. No saw kerf,
// grain path, installed load, physical marking, fit or permission is inferred.
namespace Keystone::Dividers
{
struct Step
{
    int Parts=0,Mark=1;
    bool Open() const { return Parts>=2 && Parts<=8 && Mark>0 && Mark<Parts; }
    Step Divide() const { return {Open() && Parts<8 ? Parts+1 : 2,1}; }
    Step Advance() const { return Open() ? Step{Parts,Mark%(Parts-1)+1} : Step{}; }
};

struct Strip
{
    Step Focus;
    Microns Length=0,Error=0;
    Unit Scale=Unit::Millimetres;
    // Positions in 1/32 micrometres. One 1/32 inch tick is exactly
    // 25400 of these. The ideal point is a rational with denominator Parts.
    Microns Tick=0,Pitch=0,Direct=0,Walked=0;
    bool Valid() const
    {
        if (!Focus.Open() || Length<=0 || Length>MaxLength || Error<0 || Error>=Length ||
            (Scale!=Unit::Inches && Scale!=Unit::Millimetres) || Tick!=(Scale==Unit::Inches ? Inch : 32000)) return false;
        const Microns span=Tick*Focus.Parts;
        const auto nearest=[&](int mark){return ((32*Length*mark+span/2)/span)*Tick;};
        return Pitch==nearest(1) && Direct==nearest(Focus.Mark) && Walked==Pitch*Focus.Mark;
    }
    static bool PositionValid(Microns position) {return position>=0 && position<=64*MaxLength;}
    Microns Centre() const { return Valid() ? 32*Length*Focus.Mark : 0; }
    Microns Band() const { return Valid() ? 32*Error*Focus.Mark : 0; }
    Microns Offset(Microns position) const { return Valid() && PositionValid(position) ? position*Focus.Parts-Centre() : 0; }
    bool Inside(Microns position) const { return Valid() && PositionValid(position) && std::abs(Offset(position))<=Band(); }
    bool Crowded() const { return Valid() && 32*Length<Focus.Parts*Tick; }
};

inline std::optional<Strip> Lay(Microns length,Microns error,Unit unit,Step step)
{
    if (!step.Open() || length<=0 || length>MaxLength || error<0 || error>=length ||
        (unit!=Unit::Inches && unit!=Unit::Millimetres)) return {};
    const Microns tick=unit==Unit::Inches ? Inch : 32000;
    const Microns span=tick*step.Parts;
    const auto nearest=[&](int mark){return ((32*length*mark+span/2)/span)*tick;};
    // Compare a single rounded pitch walked n times to a fresh reading
    // from the datum. The second never inherits an earlier tick error.
    const auto pitch=nearest(1);
    return Strip{step,length,error,unit,tick,pitch,nearest(step.Mark),pitch*step.Mark};
}

inline std::string TickLabel(const Strip& strip,Microns position)
{
    if (!strip.Valid() || !Strip::PositionValid(position) || position%strip.Tick) return {};
    const auto n=position/strip.Tick;
    if (strip.Scale!=Unit::Inches) return std::to_string(n)+" mm";
    const auto whole=n/32,part=n%32;
    if (!part) return std::to_string(whole)+" in";
    const auto g=std::gcd(part,32);
    return (whole ? std::to_string(whole)+" " : "")+std::to_string(part/g)+"/"+std::to_string(32/g)+" in";
}

// Difference from the ideal mark, retaining sign even below display
// resolution. Round the stated bound outward. All comparisons use integers.
inline std::string Distance(const Strip& strip,Microns numerator,bool bound=false)
{
    // Bound caller-provided rational numerators before abs or scaling.
    constexpr Microns limit=64*MaxLength*8;
    if (!strip.Valid() || numerator< -limit || numerator>limit || (bound && numerator<0)) return {};
    const bool inches=strip.Scale==Unit::Inches;
    const Microns base=inches ? 100000 : 1000;
    const Microns den=32*strip.Focus.Parts*(inches ? Inch : 1000);
    const auto n=std::abs(numerator)*base;
    const auto digits=(n+(bound ? den-1 : den/2))/den;
    const auto unit=inches ? " in" : " mm";
    if (!numerator) return std::string("0")+unit;
    const auto sign=bound ? "" : numerator<0 ? "short " : "past ";
    if (!digits) return std::string(sign)+(inches ? "<0.00001 in" : "<0.001 mm");
    return std::string(sign)+(n%den ? (bound ? "<" : "~") : "")+std::to_string(digits/base)+"."+
        std::to_string(base+digits%base).substr(1)+unit;
}

inline std::string Describe(const Strip& strip)
{
    if (!strip.Valid()) return {};
    const auto& f=strip.Focus;
    const auto title="Mark "+std::to_string(f.Mark)+" / "+std::to_string(f.Parts)+
        (strip.Scale==Unit::Inches ? "    1/32 in rule" : "    1 mm rule");
    if (strip.Crowded()) return title+"\nMarks can share a tick. Use fewer spaces.";
    const auto line=[&](Microns at){
        return TickLabel(strip,at)+"   "+Distance(strip,strip.Offset(at))+
            (!strip.Offset(at) ? "   exact" : std::abs(strip.Offset(at))==strip.Band() ?
                "   at edge" : strip.Inside(at) ? "   in band" : "   outside");
    };
    return title+"    Half-band "+Distance(strip,strip.Band(),true)+
        "\nFrom zero    "+line(strip.Direct)+
        "\nRepeat "+TickLabel(strip,strip.Pitch)+"    "+line(strip.Walked);
}
}
