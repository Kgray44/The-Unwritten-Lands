#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Compass::Units {
enum class Dimension { Length, Area, Volume, Mass, Density, Speed, Acceleration, AbsoluteTemperature, TemperatureDelta, Pressure, Force, Torque, Energy, Power, AngularSpeed, Angle, Time, Frequency, Flow, Resistance, Voltage, Current, Ratio, Pixel, FrameRate, Viscosity, SpringRate };
struct Unit {std::string_view Key,Symbol;Dimension Dim;double Scale,Offset;};
constexpr double Pi=3.14159265358979323846,Inch=.0254,Foot=.3048,Pound=.45359237,StandardGravity=9.80665;
constexpr Unit Table[]={
    {"mm","mm",Dimension::Length,.001,0},{"cm","cm",Dimension::Length,.01,0},{"m","m",Dimension::Length,1,0},
    {"km","km",Dimension::Length,1000,0},{"in","in",Dimension::Length,Inch,0},{"ft","ft",Dimension::Length,Foot,0},
    {"mi","mi",Dimension::Length,1609.344,0},{"nmi","nmi",Dimension::Length,1852,0},
    {"mm2","mm2",Dimension::Area,1e-6,0},{"m2","m2",Dimension::Area,1,0},{"ft2","ft2",Dimension::Area,Foot*Foot,0},
    {"m3","m3",Dimension::Volume,1,0},{"L","L",Dimension::Volume,.001,0},{"mL","mL",Dimension::Volume,1e-6,0},
    {"ft3","ft3",Dimension::Volume,Foot*Foot*Foot,0},{"yd3","yd3",Dimension::Volume,27*Foot*Foot*Foot,0},
    {"gal_us","US gal",Dimension::Volume,.003785411784,0},{"gal_uk","imp gal",Dimension::Volume,.00454609,0},
    {"g","g",Dimension::Mass,.001,0},{"kg","kg",Dimension::Mass,1,0},{"t","t",Dimension::Mass,1000,0},
    {"oz","oz",Dimension::Mass,Pound/16,0},{"lb","lb",Dimension::Mass,Pound,0},
    {"kg/m3","kg/m3",Dimension::Density,1,0},{"lb/ft3","lb/ft3",Dimension::Density,Pound/(Foot*Foot*Foot),0},
    {"m/s","m/s",Dimension::Speed,1,0},{"km/h","km/h",Dimension::Speed,1./3.6,0},{"mph","mph",Dimension::Speed,.44704,0},
    {"kn","kn",Dimension::Speed,1852./3600.,0},{"ft/min","ft/min",Dimension::Speed,Foot/60,0},
    {"m/s2","m/s2",Dimension::Acceleration,1,0},{"ft/s2","ft/s2",Dimension::Acceleration,Foot,0},{"g_earth","g",Dimension::Acceleration,StandardGravity,0},
    {"K","K",Dimension::AbsoluteTemperature,1,0},{"C","deg C",Dimension::AbsoluteTemperature,1,273.15},
    {"F","deg F",Dimension::AbsoluteTemperature,5./9.,273.15-32*5./9.},
    {"dK","delta K",Dimension::TemperatureDelta,1,0},{"dC","delta C",Dimension::TemperatureDelta,1,0},{"dF","delta F",Dimension::TemperatureDelta,5./9.,0},
    {"Pa","Pa",Dimension::Pressure,1,0},{"hPa","hPa",Dimension::Pressure,100,0},{"kPa","kPa",Dimension::Pressure,1000,0},
    {"MPa","MPa",Dimension::Pressure,1e6,0},{"bar","bar",Dimension::Pressure,1e5,0},{"psi","psi",Dimension::Pressure,Pound*StandardGravity/(Inch*Inch),0},{"inHg","inHg",Dimension::Pressure,3386.389,0},
    {"N","N",Dimension::Force,1,0},{"lbf","lbf",Dimension::Force,Pound*StandardGravity,0},
    {"Nm","N m",Dimension::Torque,1,0},{"lbfft","lbf ft",Dimension::Torque,Pound*StandardGravity*Foot,0},
    {"J","J",Dimension::Energy,1,0},{"kJ","kJ",Dimension::Energy,1000,0},{"Wh","Wh",Dimension::Energy,3600,0},{"kWh","kWh",Dimension::Energy,3.6e6,0},
    {"W","W",Dimension::Power,1,0},{"kW","kW",Dimension::Power,1000,0},{"hp_mech","hp (mechanical)",Dimension::Power,745.6998715822702,0},
    {"rad/s","rad/s",Dimension::AngularSpeed,1,0},{"rpm","rpm",Dimension::AngularSpeed,2*Pi/60,0},{"RPM","RPM",Dimension::AngularSpeed,2*Pi/60,0},
    {"rad","rad",Dimension::Angle,1,0},{"deg","deg",Dimension::Angle,Pi/180,0},{"degrees","degrees",Dimension::Angle,Pi/180,0},
    {"s","s",Dimension::Time,1,0},{"ms","ms",Dimension::Time,.001,0},{"min","min",Dimension::Time,60,0},{"h","h",Dimension::Time,3600,0},
    {"Hz","Hz",Dimension::Frequency,1,0},{"m3/s","m3/s",Dimension::Flow,1,0},{"L/s","L/s",Dimension::Flow,.001,0},
    {"gpm_us","US gal/min",Dimension::Flow,.003785411784/60.,0},{"gpm_uk","imp gal/min",Dimension::Flow,.00454609/60.,0},
    {"ohm","ohm",Dimension::Resistance,1,0},{"V","V",Dimension::Voltage,1,0},{"A","A",Dimension::Current,1,0},
    {"ratio","ratio",Dimension::Ratio,1,0},{"%","%",Dimension::Ratio,.01,0},{"percent","percent",Dimension::Ratio,.01,0},
    {"px","px",Dimension::Pixel,1,0},{"fps","fps",Dimension::FrameRate,1,0},{"Pa s","Pa s",Dimension::Viscosity,1,0},
    {"N/m","N/m",Dimension::SpringRate,1,0},{"N/mm","N/mm",Dimension::SpringRate,1000,0}
};
inline const Unit* Find(std::string_view key) {
    for(const auto& u:Table)if(u.Key==key)return &u;
    return nullptr;
}
inline bool Compatible(std::string_view a,std::string_view b){
    const auto* x=Find(a);const auto* y=Find(b);
    return x&&y&&x->Dim==y->Dim;
}
inline std::optional<double> Convert(double value,std::string_view from,std::string_view to){
    const auto* a=Find(from);const auto* b=Find(to);
    if(!a||!b||a->Dim!=b->Dim||!std::isfinite(value))return std::nullopt;
    const double canonical=value*a->Scale+a->Offset;
    if(!std::isfinite(canonical)||(a->Dim==Dimension::AbsoluteTemperature&&canonical<0))return std::nullopt;
    const double v=(canonical-b->Offset)/b->Scale;
    return std::isfinite(v)?std::optional<double>(v):std::nullopt;
}
inline std::string_view Trim(std::string_view s){while(!s.empty()&&(s.front()==' '||s.front()=='\t'))s.remove_prefix(1);while(!s.empty()&&(s.back()==' '||s.back()=='\t'))s.remove_suffix(1);return s;}
inline std::optional<double> Decimal(std::string_view s){
    s=Trim(s);if(s.empty()||s.size()>80)return std::nullopt;
    if(s.front()=='+')s.remove_prefix(1);
    double v=0;const auto r=std::from_chars(s.data(),s.data()+s.size(),v,std::chars_format::general);
    if(r.ec!=std::errc()||r.ptr!=s.data()+s.size()||!std::isfinite(v))return std::nullopt;
    return v;
}
inline std::optional<double> Number(std::string_view s){
    s=Trim(s);
    const auto slash=s.find('/');
    if(slash==std::string_view::npos)return Decimal(s);
    if(s.find('/',slash+1)!=std::string_view::npos)return std::nullopt;
    auto lhs=Trim(s.substr(0,slash)),rhs=Trim(s.substr(slash+1));
    auto den=Decimal(rhs);if(!den||*den<=0||std::floor(*den)!=*den)return std::nullopt;
    const auto space=lhs.find_last_of(' ');
    if(space==std::string_view::npos){auto a=Decimal(lhs);if(!a||std::floor(*a)!=*a)return std::nullopt;return *a / *den;}
    auto whole=Decimal(lhs.substr(0,space)),num=Decimal(lhs.substr(space+1));
    if(!whole||!num||*num<0||std::floor(*num)!=*num||*num>=*den||std::floor(*whole)!=*whole)return std::nullopt;
    return *whole+(*whole<0?-1.:1.)*(*num / *den);
}
// Unit preference at edit start. Rounded displayed text is never fed into an unchanged draft.
struct QuantityEdit {
    std::string StorageUnit, InputUnit;
    double Original=0;
    std::string Buffer;
    bool Changed=false;
    std::optional<double> Interpret()const {
        if(!Changed)return Original;
        auto s=Trim(Buffer);if(s.empty()||s.size()>128||!Compatible(StorageUnit,InputUnit))return std::nullopt;
        // Explicit feet-and-inches: never interpret ambiguous mixed signs.
        if(auto ft=s.find(" ft ");ft!=std::string_view::npos){
            auto f=Number(s.substr(0,ft));auto inches=Trim(s.substr(ft+4));
            if(!f||*f<0||inches.size()<3||inches.substr(inches.size()-3)!=" in")return std::nullopt;
            auto i=Number(inches.substr(0,inches.size()-3));
            if(!i||*i<0||*i>=12)return std::nullopt;
            return Convert(*f*12+*i,"in",StorageUnit);
        }
        // Longest exact suffix first, including fully qualified gallon types.
        const Unit* best=nullptr;std::size_t count=0;
        for(const auto& u:Table){
            for(auto suffix:{u.Key,u.Symbol}){
                if(suffix.size()<=count||s.size()<=suffix.size()||s.substr(s.size()-suffix.size())!=suffix)continue;
                if(s[s.size()-suffix.size()-1]!=' ')continue;
                best=&u;count=suffix.size();
            }
        }
        auto number=Number(best?Trim(s.substr(0,s.size()-count)):s);
        if(!number)return std::nullopt;
        return Convert(*number,best?best->Key:std::string_view(InputUnit),StorageUnit);
    }
};
enum class Preset { Metric, US, UK, Nautical, Mixed };
struct Preference {std::string UnitKey,Secondary;unsigned Precision=2;bool Fractional=false;unsigned Denominator=16;};
struct MeasurementProfile {
    Preset Base=Preset::Metric;
    std::map<std::string,Preference> Overrides;
    std::string DefaultUnit(Dimension dim,bool marine=false,bool small=false)const{
        const bool imperial=Base==Preset::US||Base==Preset::UK;
        switch(dim){
        case Dimension::Length:return marine&&Base==Preset::Nautical?"nmi":imperial?(small?"in":"ft"):(small?"mm":"m");
        case Dimension::Speed:return marine&&Base==Preset::Nautical?"kn":imperial?"mph":"m/s";
        case Dimension::Mass:return imperial?"lb":"kg";
        case Dimension::Volume:return Base==Preset::US?"gal_us":Base==Preset::UK?"gal_uk":"L";
        case Dimension::AbsoluteTemperature:return Base==Preset::US?"F":"C";
        case Dimension::TemperatureDelta:return Base==Preset::US?"dF":"dC";
        case Dimension::Pressure:return imperial?"psi":"hPa";
        case Dimension::Area:return imperial?"ft2":"m2";
        case Dimension::Force:return imperial?"lbf":"N";
        case Dimension::Torque:return imperial?"lbfft":"Nm";
        default:for(const auto& u:Table)if(u.Dim==dim&&u.Scale==1&&u.Offset==0)return std::string(u.Key);
        }
        return {};
    }
    bool Set(std::string key,Dimension dim,Preference p){
        const auto* u=Find(p.UnitKey);const auto* v=p.Secondary.empty()?nullptr:Find(p.Secondary);
        if(key.empty()||key.size()>96||(!Overrides.count(key)&&Overrides.size()>=256)||!u||u->Dim!=dim||
            (!p.Secondary.empty()&&(!v||v->Dim!=dim))||p.Precision>9||
            (p.Fractional&&(p.UnitKey!="in"||!(p.Denominator==2||p.Denominator==4||p.Denominator==8||p.Denominator==16||p.Denominator==32||p.Denominator==64))))return false;
        Overrides[std::move(key)]=std::move(p);return true;
    }
};
}
