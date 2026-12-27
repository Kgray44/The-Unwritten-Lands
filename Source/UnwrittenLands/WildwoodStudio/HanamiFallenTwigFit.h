#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
namespace WildwoodStudio::HanamiFallenTwig {
struct Point{double X=0,Y=0,Z=0;};
struct Source{unsigned Form=0;std::vector<Point> Vertices;std::vector<unsigned> TubeVertices;bool ExactSource=false,OpaqueWoodUVVerified=false;};
struct TerrainPoint{bool Valid=false,Dry=false,Protected=false;double Z=0,NX=0,NY=0,NZ=1,Moisture=0,Exposure=1;};
struct Parent{std::uint64_t Id=0;Point Heel;double CrownRadius=0,RootRadius=0;bool ActualRegistered=false,Flowering=false;};
struct Result{bool Accepted=false;Point Pivot,Normal;double Yaw=0,MaxTubeBury=0,MaxCardBury=0;unsigned Contacts=0;std::array<unsigned,3> Three{};};
inline Point Add(Point A,Point B){return {A.X+B.X,A.Y+B.Y,A.Z+B.Z};}
inline Point Mul(Point A,double S){return {A.X*S,A.Y*S,A.Z*S};}
inline double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
inline Point Cross(Point A,Point B){return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};}
inline Point Unit(Point A){const double L=std::sqrt(Dot(A,A));return L>1.e-9?Mul(A,1./L):Point{};}
inline bool Finite(Point A){return std::isfinite(A.X)&&std::isfinite(A.Y)&&std::isfinite(A.Z);}
inline bool Habitat(const TerrainPoint& T){return T.Valid&&T.Dry&&!T.Protected&&std::isfinite(T.Z)&&T.NZ>=.95&&T.Moisture>=.2&&T.Moisture<=.88&&T.Exposure<=.6;}
// No new harvested wood, no stock injection. For native use parent must be exact
// registered flowering structural identity, and actual wood UV must be verified.
// The source-only terrain fixture uses explicitly labelled geometric opportunity.
template<class Sample,class Clear>
Result Fit(const Source& S,const Parent& P,Point XY,double Yaw,const Sample& At,const Clear& Free,bool Native){
 Result R;if(!S.ExactSource||S.Form>2||S.Vertices.empty()||S.TubeVertices.size()<3||!P.Id||!P.Flowering||(Native&&(!P.ActualRegistered||!S.OpaqueWoodUVVerified))||!Finite(XY)||!std::isfinite(Yaw)||P.CrownRadius<=0.||P.RootRadius<=0.)return R;
 const double D=std::hypot(XY.X-P.Heel.X,XY.Y-P.Heel.Y);if(D<P.RootRadius+.18||D>P.CrownRadius*.85||!Free(XY.X,XY.Y))return R;
 const auto C=At(XY.X,XY.Y);if(!Habitat(C))return R;
 const Point N=Unit({C.NX,C.NY,C.NZ}),Side=Unit(Cross(N,{std::cos(Yaw),std::sin(Yaw),0})),Fwd=Cross(Side,N);if(!Finite(N)||N.Z<.95||Dot(Side,Side)<.99)return R;
 std::vector<Point> World;std::vector<double> Gap;World.reserve(S.Vertices.size());Gap.reserve(S.Vertices.size());
 for(auto V:S.Vertices){if(!Finite(V))return R;const Point Q=Add(XY,Add(Mul(Fwd,V.X),Add(Mul(Side,V.Y),Mul(N,V.Z))));const auto T=At(Q.X,Q.Y);if(!Habitat(T)||!Free(Q.X,Q.Y))return R;World.push_back(Q);Gap.push_back(T.Z-Q.Z);}
 // All source tubular positions must remain above actual terrain; authored
 // lower cards may seat into litter by <=15mm, not disappear under the soil.
 double Lift=-1.e9;for(unsigned I:S.TubeVertices){if(I>=Gap.size())return R;Lift=std::max(Lift,Gap[I]);}
 for(unsigned I:S.TubeVertices){const double G=Lift-Gap[I];if(G<-.001)return R;R.MaxTubeBury=std::max(R.MaxTubeBury,-G);if(G<=.010)++R.Contacts;}
 for(double G:Gap)R.MaxCardBury=std::max(R.MaxCardBury,G-Lift);if(R.MaxCardBury>.015||R.Contacts<3)return R;
 // Three actual noncollinear contacts, not merely duplicate vertices on one
 // tube ring; area and edge spacing represent physically distributed support.
 bool Stable=false;for(unsigned A:S.TubeVertices)if(Lift-Gap[A]<=.010)for(unsigned B:S.TubeVertices)if(B>A&&Lift-Gap[B]<=.010){const Point U=Add(World[B],Mul(World[A],-1.));if(std::hypot(U.X,U.Y)<.045)continue;for(unsigned K:S.TubeVertices)if(K>B&&Lift-Gap[K]<=.010){const Point V=Add(World[K],Mul(World[A],-1.));if(std::hypot(V.X,V.Y)<.025||std::hypot(V.X-U.X,V.Y-U.Y)<.025||std::abs(U.X*V.Y-U.Y*V.X)<.0002)continue;R.Three={A,B,K};Stable=true;break;}if(Stable)break;}
 if(!Stable)return R;R.Accepted=true;R.Pivot={XY.X,XY.Y,XY.Z+Lift};R.Normal=N;R.Yaw=Yaw;return R;
}
}
