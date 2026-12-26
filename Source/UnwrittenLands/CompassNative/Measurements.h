#pragma once
#include "../Compass/Units.h"
#include <charconv>
#include <string>
#include <string_view>

namespace CompassNative::Measurement
{
// These are presentation preferences, never physical simulation units.
enum class Altitude : unsigned { Dual, Metres, Feet };
enum class Length : unsigned { Metric, Imperial };
enum class Speed : unsigned { MetresPerSecond, KilometresPerHour, MilesPerHour, Knots };
enum class Vertical : unsigned { MetresPerSecond, FeetPerMinute };
enum class Force : unsigned { Newtons, PoundsForce };
inline std::string Format(double Value,std::string_view Source,std::string_view Destination,int Digits,bool Signed=false)
{
    const auto Converted=Compass::Units::Convert(Value,Source,Destination);
    const auto* Unit=Compass::Units::Find(Destination);
    if(!Converted||!Unit||Digits<0||Digits>3)return "unavailable";
    char Buffer[128]{};
    const auto Result=std::to_chars(Buffer,Buffer+sizeof(Buffer),*Converted,std::chars_format::fixed,Digits);
    if(Result.ec!=std::errc{})return "unavailable";
    std::string Out;
    if(Signed&&!std::signbit(*Converted))Out+='+';
    Out.append(Buffer,Result.ptr);Out+=' ';Out+=Unit->Symbol;
    return Out;
}
inline std::string_view SpeedUnit(Speed S)
{
    switch(S){case Speed::MetresPerSecond:return "m/s";case Speed::KilometresPerHour:return "km/h";
    case Speed::MilesPerHour:return "mph";case Speed::Knots:return "kn";}
    return {};
}
struct Profile
{
    Altitude Alt=Altitude::Dual;
    Length FieldLength=Length::Metric;
    Speed FieldSpeed=Speed::MetresPerSecond,FlightSpeed=Speed::MetresPerSecond;
    Vertical FlightVertical=Vertical::MetresPerSecond;
    Force FlightForce=Force::Newtons;
    bool operator==(const Profile&)const=default;
    bool Valid()const{return unsigned(Alt)<=2&&unsigned(FieldLength)<=1&&unsigned(FieldSpeed)<=3&&
        unsigned(FlightSpeed)<=3&&unsigned(FlightVertical)<=1&&unsigned(FlightForce)<=1;}
    static constexpr std::string_view Prefix="measurements-v1:";
    std::string Encode()const
    {
        if(!Valid())return {};
        std::string Out(Prefix);
        for(unsigned Value:{unsigned(Alt),unsigned(FieldLength),unsigned(FieldSpeed),unsigned(FlightSpeed),unsigned(FlightVertical),unsigned(FlightForce)})
        {if(Out.size()>Prefix.size())Out+=',';Out+=char('0'+Value);}
        return Out;
    }
    static std::optional<Profile> Decode(std::string_view Record)
    {
        if(!Record.starts_with(Prefix)||Record.size()!=Prefix.size()+11)return std::nullopt;
        Record.remove_prefix(Prefix.size()); unsigned V[6]{};
        for(unsigned I=0;I<6;++I)
        {
            const char C=Record[I*2];if(C<'0'||C>'9'||(I<5&&Record[I*2+1]!=','))return std::nullopt;
            V[I]=unsigned(C-'0');
        }
        Profile P{Altitude(V[0]),Length(V[1]),Speed(V[2]),Speed(V[3]),Vertical(V[4]),Force(V[5])};
        return P.Valid()?std::optional<Profile>(P):std::nullopt;
    }
    std::string AltitudeText(double Metres)const
    {
        if(!std::isfinite(Metres))return "unavailable";
        const auto Metric=Format(Metres,"m","m",1),Imperial=Format(Metres,"m","ft",0);
        return (Alt==Altitude::Dual?Metric+"  /  "+Imperial:Alt==Altitude::Feet?Imperial:Metric)+" ASL";
    }
    std::string DistanceText(double Metres,int Digits,bool Signed=false)const
    {return Format(Metres,"m",FieldLength==Length::Metric?"m":"ft",Digits,Signed);}
    std::string SmallDepthText(double Centimetres)const
    {return Format(Centimetres,"cm",FieldLength==Length::Metric?"cm":"in",0);}
    std::string FieldSpeedText(double MetresPerSecond,int Digits)const
    {return Format(MetresPerSecond,"m/s",SpeedUnit(FieldSpeed),Digits);}
    std::string FlightSpeedText(double MetresPerSecond)const
    {return Format(MetresPerSecond,"m/s",SpeedUnit(FlightSpeed),1);}
    std::string VerticalText(double MetresPerSecond)const
    {return Format(MetresPerSecond,"m/s",FlightVertical==Vertical::FeetPerMinute?"ft/min":"m/s",FlightVertical==Vertical::FeetPerMinute?0:1,true);}
    std::string LiftText(double Newtons)const
    {return Format(Newtons,"N",FlightForce==Force::Newtons?"N":"lbf",0);}
};
}
