#include "../../Source/UnwrittenLands/Compass/FolioMotion.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Compass::Folio;
int main(){
    const Drawing source{{{0,0},{3,0},{3,4}},{{10,10},{10,12}}};
    assert(Trace(source,0).empty());
    auto partial=Trace(source,5./9.);assert(partial.size()==1&&partial[0].size()==3);
    assert(partial[0][0]==source[0][0]&&partial[0][1]==source[0][1]);
    assert(std::abs(partial[0][2].X-3)<1.e-9&&std::abs(partial[0][2].Y-2)<1.e-9);
    auto second=Trace(source,8./9.);assert(second.size()==2);assert(second[0]==source[0]);assert(std::abs(second[1].back().Y-11)<1.e-9);
    assert(Trace(source,1)==source);assert(Trace(source,4)==source);
    assert(Trace(Drawing{{{1,1},{1,1}}},.5).empty());
    Envelope feedback;feedback.Retarget(1.,2.,.1);const auto before=feedback.Value(2.04);
    feedback.Retarget(0.,2.04,.1);assert(std::abs(feedback.Value(2.04)-before)<1.e-12);
    assert(feedback.Value(2.09)<before&&feedback.Value(2.14)<1.e-9&&feedback.Settled(2.15));
    feedback.Retarget(1.,3.,.1,true);assert(feedback.Value(3.)==1.&&feedback.Settled(3.));
    const auto start=Opening(1000.,0.),mid=Opening(1000.,.14),end=Opening(1000.,.28),reduced=Opening(1000.,0.,true);
    assert(start.Left==500.&&start.Right==500.&&mid.Left<start.Left&&mid.Right>start.Right&&mid.Opacity<start.Opacity);
    assert(end.Left==0.&&end.Right==1000.&&end.Opacity==0.&&reduced.Opacity==0.);
    assert(Opening(-1.,0.).Opacity==0.);
    std::cout<<"Folio arc-length ink, reversible hover, finite roll and reduced motion passed.\n";
}
