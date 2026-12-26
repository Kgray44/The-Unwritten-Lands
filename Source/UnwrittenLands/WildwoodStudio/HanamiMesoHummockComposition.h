#pragma once
#include "HanamiForestHummocks.h"
#include "HanamiPhysicalMeso.h"
namespace WildwoodStudio::MesoHummockComposition {
// Optional source-relative relief AFTER exact authored macro and signed soil
// hummocks. Never change existing protected water, hillslope or source mesh
// topology. Current 0.55 traversal and 0.10 additional source-grade gates
// remain; existing raw macro+hummock slope budget is not silently widened.
inline constexpr double MaxCombinedAddedGrade=.52;
struct Stats {
 PhysicalMeso::Stats Meso;
 std::size_t ProtectedFaces=0,GradeLimitedFaces=0,ChangedFaces=0;
 double MaxFinalGrade=0.,MaxTotalAddedGrade=0.,MaxExistingAddedGrade=0.;
};
inline bool Apply(AdaptiveMesh& M,const std::vector<float>& Raw,std::vector<double> Target,Stats& Out){
 const auto& V=M.Vertices();const auto& I=M.Indices();
 if(V.empty()||I.empty()||I.size()%3||Raw.size()!=V.size()||Target.size()!=V.size())return false;
 std::vector<unsigned char> Locked(V.size());Stats S;
 const auto G=[&](std::size_t K,double A,double B,double C){return ForestHummocks::FaceGrade(M,V[I[K]],V[I[K+1]],V[I[K+2]],A,B,C);};
 const auto Diff=[](ForestHummocks::Grade A,ForestHummocks::Grade B){return ForestHummocks::Grade{A.X-B.X,A.Y-B.Y};};
 std::vector<double> Existing(I.size()/3),Inherited(I.size()/3);
 for(std::size_t K=0;K<I.size();K+=3){
  const auto a=I[K],b=I[K+1],c=I[K+2];
  const auto Old=G(K,V[a].HeightM,V[b].HeightM,V[c].HeightM),Base=G(K,Raw[a],Raw[b],Raw[c]);
  Existing[K/3]=Old.Magnitude();Inherited[K/3]=Diff(Old,Base).Magnitude();
  S.MaxExistingAddedGrade=std::max(S.MaxExistingAddedGrade,Inherited[K/3]);
  bool Protected=false;for(unsigned j=0;j<3;++j){const auto& Q=V[I[K+j]];Protected|=Q.Channel||double(Q.HeightM)-Q.WaterM<2.5||Q.DrainageM<10.f;}
  S.ProtectedFaces+=Protected;
  const bool Steep=Existing[K/3]>=ForestHummocks::MaxTraversableGrade||Inherited[K/3]>=MaxCombinedAddedGrade;
  if(Protected||Steep)for(unsigned j=0;j<3;++j)Locked[I[K+j]]=1;
 }
 for(std::size_t K=0;K<Target.size();++K){
  if(!std::isfinite(Target[K])||Target[K]<0.||Target[K]>PhysicalMeso::MaxM)return false;
  if(Locked[K])Target[K]=0.;
 }
 const auto Actual=[&](std::size_t K){return double(float(double(V[K].HeightM)+Target[K]))-V[K].HeightM;};
 const auto Safe=[&](std::size_t K,double A,double B,double C){
  if(A==0.&&B==0.&&C==0.)return true;
  const auto a=I[K],b=I[K+1],c=I[K+2];
  const auto Old=G(K,V[a].HeightM,V[b].HeightM,V[c].HeightM);
  const auto Base=G(K,Raw[a],Raw[b],Raw[c]);
  const auto New=G(K,V[a].HeightM+A,V[b].HeightM+B,V[c].HeightM+C);
  return New.Magnitude()<=ForestHummocks::MaxTraversableGrade+.0002&&
   Diff(New,Old).Magnitude()<=PhysicalMeso::MaxGrade+.0002&&
   Diff(New,Base).Magnitude()<=MaxCombinedAddedGrade+.0002;
 };
 // Every iteration only reduces source relief. Exact quantized final checks
 // fail closed if adjacent faces cannot agree; no hidden increase or fake height.
 for(unsigned Sweep=0;Sweep<32;++Sweep){
  bool Change=false;for(std::size_t K=0;K<I.size();K+=3){
   if(Safe(K,Actual(I[K]),Actual(I[K+1]),Actual(I[K+2])))continue;
   ++S.GradeLimitedFaces;
   for(unsigned j=0;j<3;++j){const auto a=I[K+j];if(Target[a]>0.){Target[a]*=.5;if(Target[a]<.000001)Target[a]=0.;Change=true;}}
  }if(!Change)break;
 }
 for(std::size_t K=0;K<V.size();++K){const double Z=Actual(K);if(Z<0.||Z>PhysicalMeso::MaxM+.00002||(Locked[K]&&Z!=0.))return false;
  S.Meso.Raised+=Z>.0001;S.Meso.OneCm+=Z>=.01;S.Meso.TwoCm+=Z>=.02;S.Meso.Maximum=std::max(S.Meso.Maximum,Z);S.Meso.Rms+=Z*Z;}
 for(std::size_t K=0;K<I.size();K+=3){const auto a=I[K],b=I[K+1],c=I[K+2];const double A=Actual(a),B=Actual(b),C=Actual(c);
  if(!Safe(K,A,B,C))return false;if(A==0.&&B==0.&&C==0.)continue;++S.ChangedFaces;
  const auto Old=G(K,V[a].HeightM,V[b].HeightM,V[c].HeightM),Base=G(K,Raw[a],Raw[b],Raw[c]),New=G(K,V[a].HeightM+A,V[b].HeightM+B,V[c].HeightM+C);
  S.Meso.AddedGrade=std::max(S.Meso.AddedGrade,Diff(New,Old).Magnitude());S.MaxFinalGrade=std::max(S.MaxFinalGrade,New.Magnitude());S.MaxTotalAddedGrade=std::max(S.MaxTotalAddedGrade,Diff(New,Base).Magnitude());
 }
 if(!S.Meso.Raised||!S.ChangedFaces||!S.ProtectedFaces)return false;S.Meso.Rms=std::sqrt(S.Meso.Rms/double(V.size()));
 if(!M.ApplyDryRockRelief([&](const AdaptiveVertex& Q){return Target[std::size_t(&Q-V.data())];},false,true))return false;
 Out=S;return true;
}
}
