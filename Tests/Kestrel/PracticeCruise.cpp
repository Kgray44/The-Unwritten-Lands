#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include "../../Source/UnwrittenLands/Kestrel/PracticeLaunch.h"
#include <cstdio>
int main(){
    auto R=Kestrel::Derive(Kestrel::Example(Kestrel::Archetype::Sparrow)).R;R.OpenSeconds=.45;
    for(double input:{-1.,0.,1.}){
        const auto Flight=Kestrel::Fly(R,{45,{7.6,0,0},{},0,0,true},120,60,Kestrel::NoTrace{},Kestrel::ConstantAir{},[input](double,Kestrel::Vec,Kestrel::Vec,Kestrel::Controls C){C.Pitch=Kestrel::PracticePitch(input);return C;});
        std::printf("practice pitch %.1f loaded %.2fs range %.2fm\n",input,Flight.LoadedSeconds,Flight.Position.x);
        if(!Flight.Valid||!Flight.Landed||Flight.LoadedSeconds<5||Flight.Position.x<60)return 1;
    }
}
