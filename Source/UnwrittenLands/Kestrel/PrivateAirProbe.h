#pragma once
#include <string_view>
namespace Kestrel {
// Only the explicitly enumerated Development-only private native test modes.
// Runtime still validates unattended offscreen package and isolated profile.
inline bool PrivateAirArm(std::string_view mode,int arm){
    if(mode=="LivingSoar")return arm>=0&&arm<=3;
    if(mode=="LivingThermal")return arm>=4&&arm<=6;
    if(mode=="LivingThermalOrbit")return arm==6;
    if(mode=="LivingSustain"||mode=="LivingStallStraight"||mode=="LivingStallBank")return arm==1;
    if(mode=="LivingCalm"||mode=="LivingSwoop"||mode=="LivingHighDive"||mode=="FlareCalm")return arm==7;
    return false;
}
}
