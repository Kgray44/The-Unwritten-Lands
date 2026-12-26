#include "WildwoodStudio/BermudaSharedSeatFollow.h"
#include <cassert>
#include <cstdio>
namespace F=WildwoodStudio::Ecology::BermudaSharedSeatFollow;
namespace G=WildwoodStudio::Ecology::BermudaSharedSeatAtlas;
int main(){
    std::array<G::Cell,G::MaxCells> Cells{};
    for(unsigned I=0;I<G::MaxCells;++I){
        auto& C=Cells[I];C.Valid=true;C.Row=I;C.Generation=I+1;C.Place.Id=100+I;C.Place.X=1.+.12*double(I);C.Place.Variant=I%2;
        C.SubmittedTriangles=G::Exact[C.Place.Variant].Triangles;C.SubmittedSourceRoots=G::Exact[C.Place.Variant].Roots;
    }
    assert(F::Select(Cells,0.,0.).Row==G::MaxCells); // stationary close beds retained
    const auto V=F::Select(Cells,10.,0.);assert(V.Row==0&&V.Id==100&&V.Generation==1);
    G::Candidate New;New.Id=900;New.X=9.;New.Variant=1;New.TileX=1;
    assert(F::StillValid(V,Cells,New,10.,0.));
    assert(!F::StillValid(V,Cells,New,0.,0.)); // walk back before GPU completion
    auto Wrong=Cells;Wrong[0].Generation=999;assert(!F::StillValid(V,Wrong,New,10.,0.));
    Wrong=Cells;Wrong[0].Valid=false;assert(!F::StillValid(V,Wrong,New,10.,0.));
    auto FarNew=New;FarNew.X=6.;assert(!F::StillValid(V,Cells,FarNew,10.,0.));
    assert(!F::Fits(Cells,V,New,{},0));
    G::TileTriangleMap Broad{{{1,0},0}};
    assert(F::Fits(Cells,V,New,Broad,0));
    assert(!F::Fits(Cells,V,New,Broad,G::BroadNearBudget-100));
    // Old resident roster must be unchanged by selection/staging. Only after
    // actual GPU/root/registered-instance gates is replacement allowed.
    assert(Cells[0].Place.Id==100&&Cells[0].Generation==1);
    Cells[0].Place=New;Cells[0].Generation=25;
    assert(!F::StillValid(V,Cells,New,10.,0.)); // stale lease cannot commit again
    G::Budget Used;for(const auto& C:Cells)assert(G::Spend(Used,G::Residual(0),C.Place.Variant));
    assert(Used.Cells==24&&Used.SourceTriangles<=G::MaxTriangles&&Used.SourceRoots<=G::MaxSourceRoots);
    std::printf("PASS stationary retention, signed travel, stale/cancel, exact next visible stock %u/%u/%u (native GPU NOT_RUN)\n",Used.Cells,Used.SourceTriangles,Used.SourceRoots);
}
