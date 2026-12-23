#pragma once
#include "Aero.h"
namespace Kestrel {
// A survey is only a terrain-screened candidate, never a clearance or
// landing promise. The native walker and wing collision remain authoritative.
struct LaunchGround{bool Valid=false,Dry=false,Walkable=false;double Height=0.;};
struct LaunchCandidate{
    bool Valid=false;
    Vec Start{},Jump{},Heading{};
    double Drop10=0.,Drop25=0.,Score=0.;
};
template<class Sample>
LaunchCandidate SurveyLaunch(Vec Origin,double Yaw,Vec Wind,Sample At){
    if(!Origin.Finite()||!Wind.Finite(100.)||!std::isfinite(Yaw))return {};
    const Vec Forward{std::cos(Yaw),std::sin(Yaw),0.},Across{-Forward.y,Forward.x,0.};
    const auto Good=[](LaunchGround G){return G.Valid&&G.Dry&&std::isfinite(G.Height)&&std::abs(G.Height)<10000.;};
    const auto First=At(Origin),Jump=At(Origin+Forward*8.);
    if(!Good(First)||!Good(Jump)||!First.Walkable||!Jump.Walkable)return {};
    double Prior=First.Height;
    for(int I=0;I<=4;++I){
        const Vec Here=Origin+Forward*(I*2.);
        const auto Center=At(Here);
        const auto Left=At(Here+Across),Right=At(Here-Across);
        if(!Good(Center)||!Good(Left)||!Good(Right)||!Center.Walkable||!Left.Walkable||!Right.Walkable||
           std::abs(Center.Height-Prior)>1.2||std::abs(Left.Height-Center.Height)>.7||std::abs(Right.Height-Center.Height)>.7)return {};
        Prior=Center.Height;
    }
    for(int I=2;I<=40;I+=2){
        const Vec Here=Origin+Forward*(8.+I);
        const auto Base=At(Here),Left=At(Here+Across*2.),Right=At(Here-Across*2.);
        if(!Good(Base)||!Good(Left)||!Good(Right)||std::max({Base.Height,Left.Height,Right.Height})>Jump.Height+.5)return {};
        // Require a substantial early drop; avoid a shallow hill whose
        // apparent far valley hides the immediately rising near ground.
        if(I>=8&&I<=20&&Base.Height>Jump.Height-2.)return {};
    }
    const auto Ten=At(Origin+Forward*18.),TwentyFive=At(Origin+Forward*33.);
    if(!Good(Ten)||!Good(TwentyFive))return {};
    const double D10=Jump.Height-Ten.Height,D25=Jump.Height-TwentyFive.Height;
    if(D10<3.||D25<8.)return {};
    Vec Start=Origin;Start.z=First.Height;Vec Departure=Origin+Forward*8.;Departure.z=Jump.Height;
    return {true,Start,Departure,Forward,D10,D25,2.*D10+D25-.8*Wind.Dot(Forward)};
}
}
