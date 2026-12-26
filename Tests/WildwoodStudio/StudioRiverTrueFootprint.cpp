#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverDryPopulation.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <string>
namespace R=WildwoodStudio::RiverSuccession;
int main(int argc,char** argv){
 assert(argc==2);
 // Actual native source reference bounds (centres/extents cm -> m), verified
 // separately by the existing private native scope; no inferred pivot.
 const double Info[3][6]={{1.4409217834472656,-21.843914031982422,.035495758056640625,242.7208480834961,209.04773712158203,6.468685150146484},{-16.19394302368164,-6.761497497558594,.15401053428649902,211.9677505493164,174.85079956054688,5.1239800453186035},{18.911468505859375,4.364036560058594,.731534481048584,295.78997802734375,240.96156311035156,9.69046688079834}};
 const unsigned Counts[3]={265,295,281};unsigned Improved=0;
 for(unsigned I=0;I<3;++I){
  R::QualifiedForm F;F.Id=I+1;F.Kind=R::Form::GravelSheet;const auto& B=Info[I];
  F.Envelope={B[3]*.01,B[4]*.01,B[5]*.01,true};
  F.MinX=(B[0]-.5*B[3])*.01;F.MaxX=(B[0]+.5*B[3])*.01;F.MinY=(B[1]-.5*B[4])*.01;F.MaxY=(B[1]+.5*B[4])*.01;F.MaxZ=(B[2]+.5*B[5])*.01;
  F.OwnerReview=F.OpticalReview=F.FullNativeGeometry=F.DrySupportReview=F.OpenSheetReview=true;
  std::ifstream In(std::string(argv[1])+"/SM_gravel_00"+std::to_string(I+1)+"-columns.tsv");assert(In.good());std::string Header;std::getline(In,Header);R::OccupiedColumn C;
  while(In>>C.X>>C.Y>>C.Lower>>C.Upper)F.Columns.push_back(C);
  assert(F.Columns.size()==Counts[I]&&F.Valid());
  const double X=-F.MinX+.35+.04,Y=8.;
  const auto Foot=R::SourceFootprint(F,X,Y,0.);
  assert(Foot.InsideTile(0,0));assert(X<Foot.Radius);++Improved;
  assert(Foot.DistanceSquared(X,Y)==0.);
  // Every true source column lies within the conservative rectangle;
  // test four orientations and explicit protected in-foot obstacles.
  for(unsigned J=0;J<4;++J){
   const double Yaw=J*3.141592653589793/4.;const auto P=R::SourceFootprint(F,8.,8.,Yaw);assert(P.InsideTile(0,0));
   for(const auto& Q:F.Columns){
    const double A=8.+std::cos(Yaw)*Q.X-std::sin(Yaw)*Q.Y,D=8.+std::sin(Yaw)*Q.X+std::cos(Yaw)*Q.Y;
    assert(P.DistanceSquared(A,D)<1.e-16);
   }
   assert(P.DistanceSquared(8.,8.)==0.&&P.DistanceSquared(0.,0.)>1.);
  }
  std::cout<<"SHORE_FOOTPRINT_ACTUAL_SOURCE form="<<F.Id<<" original_circle_edge_rejected=1 oriented_source_box_fits=1 occupied_columns="<<F.Columns.size()<<"\n";
 }
 assert(Improved==3);
 std::cout<<"SHORE_TRUE_FOOTPRINT_SOURCE_PASS actual_source_forms="<<Improved<<" native_overlap_pending=1 terrain_fit_pending=1\n";
}
