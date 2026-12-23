#include "../../Source/UnwrittenLands/Kestrel/Tow.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    const std::array<Ingenuity::ShaftSpec,2> shafts{{{1,1},{2,1}}};
    const std::array<Ingenuity::ShaftLink,1> low{{{1,2,Ingenuity::Coupling::Chain,10,30,.8,true}}};
    const std::array<Ingenuity::ShaftLink,1> high{{{1,2,Ingenuity::Coupling::Chain,30,10,.8,true}}};
    Ingenuity::Transmission slow(shafts,low),fast(shafts,high);
    auto weak=EvaluateTowDrive(slow,2,60,40,.12,100,8,1,2400);
    auto strong=EvaluateTowDrive(fast,2,60,40,.12,100,8,1,2400);
    Check(weak.Valid&&!weak.SpeedReady&&strong.Valid&&strong.SpeedReady,"actual gearing speed difference");
    Check(strong.Work.UsefulJ<=strong.Work.InputJ&&strong.Work.InputJ<=2400,"mechanical work conserved");
    Check(!EvaluateTowDrive(fast,2,0,40,.12,100,8,1,0).Valid,"no power no work");
    namespace L=Ingenuity::LineV1;
    L::Key key{1,2,3,4,5};
    L::Ledger book;book.Tag={key,10,1};book.InputJ=500;book.BodyJ=400;book.HeatJ=100;
    auto s=TowReadback{key,0,0,false};
    auto n=ObserveTow(s,book,true,true);
    Check(n.Valid&&n.State.LastStep==10&&n.BodyWorkJ==400,"one observed shared line receipt");
    Check(ObserveTow(n.State,book,true,true).Replay,"same work not repeated");
    L::State line;line.Current.Tag={key,11,1};line.Mode=L::Phase::Released;
    auto released=ReleaseTow(n.State,line,{8,0,-2},true);
    Check(released.Valid&&released.Velocity==Vec{8,0,-2}&&released.State.Released,"release preserves actual momentum");
    Check(!ReleaseTow(released.State,line,{8,0,-2},true).Valid,"no duplicate release");
    std::puts("PASS Kestrel tow: shared transmission, insufficient speed, corrected gearing and exact release readback");
}
