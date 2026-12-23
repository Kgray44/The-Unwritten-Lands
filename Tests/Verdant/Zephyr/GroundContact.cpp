#include "Verdant/Zephyr/GroundContact.h"
#include <cassert>
#include <limits>
#include <iostream>
using namespace Verdant::Zephyr::GroundContact;
int main()
{
    const auto walk=Plan(401,250.,0.,0.,0.,0.,.3);
    const auto run=Plan(401,650.,0.,0.,0.,0.,.3);
    const auto wet=Plan(401,650.,0.,.8,.5,0.,.3);
    const auto stick=Plan(407,650.,0.,0.,0.,0.,.3);
    assert(walk.Distance>0. && walk.Height>0. && run.Distance>walk.Distance);
    assert(wet.Distance<walk.Distance && wet.Height<walk.Height);
    assert(stick.Brittle && stick.Distance<run.Distance && stick.Height<run.Height);
    assert(!Plan(407,650.,0.,.4,0.,0.,.3).Brittle);
    assert(!Plan(401,0.,0.,0.,0.,0.,.3).Duration);
    assert(!Plan(401,250.,0.,0.,0.,1.,.3).Duration);
    assert(!Plan(411,250.,0.,0.,0.,0.,.3).Duration);
    assert(!Plan(401,std::numeric_limits<double>::quiet_NaN(),0.,0.,0.,0.,.3).Duration);
    assert(Plan(401,0.,300.,0.,0.,0.,.3).Duration>0.);
    assert(Arc(0.)==0. && Arc(1.)==0. && Arc(.5)==1.);
    assert(Ease(0.)==0. && Ease(1.)==1. && Ease(.5)>.5);
    const auto fern=RootedPlan(340.,0.,0.,0.,0.);
    const auto dampFern=RootedPlan(340.,0.,.9,.8,0.);
    assert(fern.Duration>0. && fern.Turn>0. && fern.Distance==0. && fern.Height==0. && !fern.Brittle);
    assert(dampFern.Turn<fern.Turn && dampFern.Duration>fern.Duration);
    assert(Bend(0.)==0. && Bend(.24)==1. && Bend(1.)==0.);
    assert(!RootedPlan(0.,0.,0.,0.,0.).Duration && !RootedPlan(300.,0.,0.,0.,1.).Duration);
    assert(MaxMoving==8 && MaxPerPlant==2);
    std::cout<<"Ground contact: walking, landing, wet damping, brittle contact, zero standing/flooded/invalid, trajectory and limits pass\n";
}
