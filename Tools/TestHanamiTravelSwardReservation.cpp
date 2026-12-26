#include "HanamiTravelSwardReservation.h"
#include <cassert>
#include <iostream>
namespace X=WildwoodStudio::HanamiTravelSwardReservation;
int main(){
 using namespace X;
 A::CrownMetrics M{};
 const auto* Source=B::Find(3);assert(Source);
 M.Scans[unsigned(A::Role::Grass)][3]={Source->WidthM,Source->DepthM,Source->HeightM};
 A::TilePlan Plan;Plan.X=0;Plan.Y=0;Plan.HanamiFieldRoots=96;Plan.HanamiFieldPatches=1;Plan.HanamiFieldNearTriangles=96*Source->Triangles;
 for(unsigned I=0;I<96;++I){A::Placement P{};P.Id=1000+I;P.AssemblyId=1;P.ParentId=2;P.Kind=A::Role::Grass;P.Group=A::Assembly::GrassField;P.Interaction=A::Contact::Rooted;P.Scale=1.;P.HeelRadiusM=.09;P.Variant=3;P.X=1.+double(I%12)*.2;P.Y=1.+double(I/12)*.2;Plan.Items.push_back(P);}
 T::ReadyPlan P{{0,0,T::Role::Broad},1,1,{96,Plan.HanamiFieldNearTriangles,0,1},1.,true,true,true,true};
 std::array<G::Cell,G::MaxCells> Cells{};auto& C=Cells[0];C.Valid=true;C.Place.Id=999;C.Place.Variant=0;C.Place.TileX=0;C.Place.TileY=0;C.Generation=1;C.SubmittedTriangles=G::Exact[0].Triangles;C.SubmittedSourceRoots=G::Exact[0].Roots;
 for(unsigned I=0;I<1000;++I)C.Accepted.push_back({I,10.+.01*double(I%40),10.+.01*double(I/40),10.+.01*double(I%40),10.+.01*double(I/40),0.,0.});
 const G::TileTriangleMap Stock{{{0,0},0}};AtlasReadback Read{7,true,true,true,true};
 const auto Grant=Check(P,Plan,M,Read,Cells,Stock);assert(Grant.Valid);
 Ledger L;auto Pending=Read;Pending.NoPendingCell=false;assert(!L.Reserve(Grant,Pending));assert(L.Reserve(Grant,Read));
 auto Stale=Read;Stale.Revision++;assert(!L.Commit(Grant,Stale,true));assert(!L.Abort(Grant,false));assert(L.Commit(Grant,Read,true));assert(!L.Release(P,false)&&L.Release(P,true));
 auto TooFull=Stock;TooFull[{0,0}]=B::NearTriangleCap-Plan.HanamiFieldNearTriangles;assert(!Check(P,Plan,M,Read,Cells,TooFull).Valid);
 C.Accepted[0].NominalX=C.Accepted[0].BottomX=1.;C.Accepted[0].NominalY=C.Accepted[0].BottomY=1.;assert(!Check(P,Plan,M,Read,Cells,Stock).Valid);
 assert(!Check(P,Plan,M,Pending,Cells,Stock).Valid);
 std::cout<<"TRAVEL_SWARD_RESERVATION synthetic owner fence stock and root clearance PASS no_native=1\n";
}
