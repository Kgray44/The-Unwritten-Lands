#include "../../Source/UnwrittenLands/Kestrel/Tow.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
namespace L=Ingenuity::LineV1;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
struct LaunchResult {bool Lifted=false;double Speed=0,Travel=0,Height=0,InputJ=0;Vec Velocity{};};
static LaunchResult Launch(const Ingenuity::Transmission& T,double Budget)
{
    const auto R=StockRig();
    const double Ratio=std::abs(T.Ratio(2));
    L::Profile motor{.15,120./Ratio,100.*Ratio,3500,T.Efficiency(2),3200,450,4,3,.1};
    L::Line line;L::Drive drive;L::Body A{},B{};
    A.Mount={1,1,1,{},{}};A.Motion=L::Mobility::Free;A.InverseKg=1./R.MassKg;
    B.Mount={2,2,1,{},{10000,0,0}};B.Motion=L::Mobility::Fixed;
    L::Sample sample{{{1,2,3,4,5},1,1},A.Mount,B.Mount,100.};
    Check(line.Create(sample,120).Ok,"create actual shared line");
    ++sample.Tag.Step;Check(line.Latch(sample).Ok&&drive.Attach(line,motor).Ok,"attach actual drive");
    bool Grounded=true;double start=Budget;
    for(int i=0;i<1200;++i){
        auto F=Forces(R,{A.VelocityMs.X,A.VelocityMs.Y,A.VelocityMs.Z},{},1.2,{0,.20,0},1);
        Check(F.Valid,"aerodynamic force");
        A.AccelerationMs2={F.Acceleration.x,F.Acceleration.y,F.Acceleration.z-Gravity};
        L::Frame frame{line.Read().Current.Tag,A,B,L::MaxStepS,Budget,L::Command::Wind,true};
        ++frame.Tag.Step;
        if(Grounded)frame.GroundNormal={0,0,1};
        auto p=drive.Propose(line,frame);
        if(p.GroundLifted){
            Check(!p.Ticket,"ground transition cannot apply without fresh sweep");
            frame.GroundNormal={};
            p=drive.Propose(line,frame);
            if(!p.Ticket||p.A.TravelM.Z<=0)break;
            // Synthetic unobstructed plane, first free step actually leaves
            // support. Core must provide the equivalent swept clearance.
            Grounded=false;
        }
        if(!p.Ticket||p.EndsLine()){std::printf("terminal %s at step %d lift %.1f speed %.2f z %.4f\n",p.Why,i,F.LiftN,A.VelocityMs.Size(),A.Mount.WorldCm.Z);break;}
        Check(p.InputJ<=Budget+1e-8,"available input cap");
        Check(drive.Commit(line,{p.Tag,p.Ticket,p.A,p.B,p.InputJ}).Ok,"one actual motion acceptance");
        Check(std::abs(drive.Read().BalanceJ())<1e-5,"shared drive conserves work");
        A.VelocityMs=A.VelocityMs+A.AccelerationMs2*p.Seconds+(p.A.ImpulseNs+p.A.GroundNs)*A.InverseKg;
        A.Mount.WorldCm=A.Mount.WorldCm+p.A.TravelM*100.;
        A.OffsetM=p.A.OffsetAfterM;
        Budget-=p.InputJ;
        if(p.GroundLifted&&A.VelocityMs.Z>0)Grounded=false;
        if(!Grounded&&A.Mount.WorldCm.Z>200.)break;
    }
    const auto Ledger=drive.Read();
    Check(std::abs(start-Budget-Ledger.InputJ)<1e-5,"no duplicated energy");
    const auto pre=A.VelocityMs;
    auto tag=line.Read().Current.Tag;++tag.Step;
    if(line.Read().Live())Check(drive.Release(line,tag).Ok,"release existing constraint");
    Check(A.VelocityMs==pre,"no release impulse");
    return {!Grounded,A.VelocityMs.Size(),A.Mount.WorldCm.X*.01,A.Mount.WorldCm.Z*.01,Ledger.InputJ,{pre.X,pre.Y,pre.Z}};
}
int main(){
    const std::array<Ingenuity::ShaftSpec,2> shafts{{{1,1},{2,1}}};
    const std::array<Ingenuity::ShaftLink,1> low{{{1,2,Ingenuity::Coupling::Chain,10,50,.8,true}}},high{{{1,2,Ingenuity::Coupling::Chain,20,20,.8,true}}};
    const auto a=Launch(Ingenuity::Transmission(shafts,low),30000);
    const auto b=Launch(Ingenuity::Transmission(shafts,high),30000);
    const auto c=Launch(Ingenuity::Transmission(shafts,high),0);
    std::printf("weak %.2f m/s %.2f m %.2f J; strong %.2f m/s %.2f m %.3f m height %.2f J; zero %.2f m/s\n",a.Speed,a.Travel,a.InputJ,b.Speed,b.Travel,b.Height,b.InputJ,c.Speed);
    Check(!a.Lifted&&b.Lifted&&b.Speed>a.Speed,"gearing change enables physically loaded liftoff in synthetic fixture");
    Check(!c.Lifted&&c.Speed<1e-6&&c.InputJ==0,"zero power no launch");
    Scenario glide{b.Height,b.Velocity,{},0,0,false};
    glide.InitiallyLoaded=true;glide.InitialWing={0,.20,0};
    const auto free=Fly(StockRig(),glide);
    Check(free.Valid&&free.LoadedSeconds>0&&free.Position.x>1.,"actual released velocity enters free glide without renewed deployment");
    std::printf("released free glide %.3f s %.2f m\n",free.Time,free.Position.x);
    std::puts("PASS Kestrel actual shared-line powered launch fixture");
}
