#include "../../Source/UnwrittenLands/Compass/MotorFixture.h"
#include <cstdio>
#include <cstdlib>
using namespace Compass::Laboratory;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"Motor fixture %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static MotorReading Run(MotorSpecimen Mode){
    MotorFixture F;
    CHECK(!F.Open(Mode,false)); CHECK(F.Open(Mode,true)); CHECK(!F.Open(Mode,true));
    CHECK(F.Latest()&&F.Latest()->Tick==0&&!F.Latest()->ContactClosed);
    CHECK(F.Advance(120)==0);CHECK(F.ToggleCrank());
    for(int i=0;i<3;++i)CHECK(F.Advance(120)==120);
    CHECK(F.Latest()->HandRadS>0&&F.Latest()->ShaftRadS==0.);
    CHECK(F.ToggleContact());CHECK(F.Advance(1)==1&&F.Latest()->ContactPending);
    CHECK(F.Advance(119)==119);CHECK(!F.Latest()->ContactPending&&F.Latest()->ContactClosed);
    for(int i=0;i<24;++i)CHECK(F.Advance(120)==120);
    const auto R=*F.Latest();CHECK(!F.Faulted()&&R.Tick==3360&&R.InputJ>0.&&R.HeatJ>0.&&R.WindingJ>0.);
    CHECK(std::abs(R.ResidualJ)<1.e-6);
    CHECK(std::abs(R.MotorV-1.2*R.ShaftRadS-8.*R.MotorA)<1.e-8);
    CHECK(R.TorqueNm*R.ShaftRadS>0.);
    CHECK(F.ToggleContact());CHECK(F.Advance(60)==60);CHECK(!F.Latest()->ContactClosed);
    CHECK(std::abs(F.Latest()->MotorA)<1.e-8);
    CHECK(!F.Reset(false)&&F.Latest()->Tick==3420);
    CHECK(F.Reset(true)&&F.Latest()->Tick==0&&F.Latest()->InputJ==0.);
    CHECK(!F.Close(false)&&F.Close(true)&&!F.Active());
    return R;
}
int main(){
    const auto Free=Run(MotorSpecimen::Free),Brake=Run(MotorSpecimen::Brake),Reverse=Run(MotorSpecimen::Reversed);
    CHECK(Brake.ShaftRadS<Free.ShaftRadS&&Brake.MotorA>Free.MotorA&&Brake.LoadJ>0.);
    CHECK(Reverse.ShaftRadS<0.&&Reverse.MotorA<0.);
    std::printf("Actual workshop fixture: free shaft %.4f rad/s; loaded %.4f rad/s; reverse %.4f rad/s; residual %.3g J\n",Free.ShaftRadS,Brake.ShaftRadS,Reverse.ShaftRadS,Free.ResidualJ);
}
