#include "../../Source/UnwrittenLands/Kestrel/Aero.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace Kestrel;
static void Check(bool v,const char* m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
static bool Near(double a,double b,double t=1e-7){return std::abs(a-b)<t;}
int main(){
    Rig R=StockRig();R.AreaM2=12;R.SpanM=8;R.MassKg=100;R.Curve.TotalDrag=true;
    for(std::size_t i=0;i<R.Curve.Count;++i){R.Curve.Points[i].CL=.9;R.Curve.Points[i].CD=.15;}
    const auto f=Forces(R,{10,0,0},{},1.2,{},1);
    Check(f.Valid && Near(f.PressurePa,60)&&Near(f.LiftN,648)&&Near(f.DragN,108),"guide 96 force check");
    const auto d=Forces(R,{20,0,0},{},1.2,{},1);
    Check(Near(d.LiftN,4*f.LiftN)&&Near(d.DragN,4*f.DragN),"square law");
    const auto moving=Forces(R,{17,2,1},{7,2,1},1.2,{},1);
    Check(Near(moving.Total.x,f.Total.x)&&Near(moving.Total.z,f.Total.z),"relative velocities");
    Check(Near(Forces(R,{10,0,0},{10,0,0},1.2,{},1).Total.Length(),0),"matched velocity zero force");
    Check(Near(f.Lift.Dot({10,0,0}),0)&&f.Drag.Dot({10,0,0})<0,"lift orthogonal drag dissipative");
    Check(Forces(R,{-10,0,0},{},1.2,{},1).Lift.Length()==0,"reverse flow lift suppressed");
    Check(Forces(R,{0,10,0},{},1.2,{},1).Lift.Length()==0,"spanwise flow lift suppressed");
    Check(Forces(R,{10,0,0},{},1.2,{0,0,.3},1).Total.y>0,"positive bank turns right");
    Check(Forces(R,{10,0,0},{},1.2,{0,0,-.3},1).Total.y<0,"negative bank turns left");
    Check(Forces(R,{10,0,0},{},1.2,{},0).Total.Length()==0,"folded no wing force");
    Check(!Forces(R,{NAN,0,0},{},1.2,{},1).Valid,"invalid input");
    Check(!Forces(R,{1e100,0,0},{},1.2,{},1).Valid,"out-of-envelope speed");
    auto s=StockRig();
    Check(Evaluate(s.Curve,0).CL<Evaluate(s.Curve,.2).CL,"attached lift increases");
    Check(Evaluate(s.Curve,.65).CL<Evaluate(s.Curve,.2).CL,"poststall lift falls");
    Check(Evaluate(s.Curve,-.2).CL<0,"negative incidence negative lift");
    std::puts("PASS Kestrel aerodynamic force, relative flow, stall, folding, finite boundaries");
}
