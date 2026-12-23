#include "PrivateAirProbe.h"
#include <iostream>
int main(){
 using Kestrel::PrivateAirArm;
 for(auto mode:{"LivingCalm","LivingSwoop","LivingHighDive","FlareCalm"})
   for(int a=-1;a<=8;++a)if(PrivateAirArm(mode,a)!=(a==7))return 1;
 for(auto mode:{"LivingStallStraight","LivingStallBank","LivingSustain"})
   for(int a=-1;a<=8;++a)if(PrivateAirArm(mode,a)!=(a==1))return 2;
 for(int a=-1;a<=8;++a){
   if(PrivateAirArm("LivingSoar",a)!=(a>=0&&a<=3))return 3;
   if(PrivateAirArm("LivingThermal",a)!=(a>=4&&a<=6))return 4;
   if(PrivateAirArm("LivingThermalOrbit",a)!=(a==6))return 5;
   if(PrivateAirArm("Flare",a)||PrivateAirArm("Unknown",a)||PrivateAirArm("",a))return 6;
 }
 std::cout<<"private atmosphere modes exact: 130 bounded decisions PASS\n";
}
