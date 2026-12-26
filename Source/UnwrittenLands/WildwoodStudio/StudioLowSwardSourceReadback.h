#pragma once
// Actual editor-only original source geometry; no authored derivative or
// invented root probe. Select a point on a connected native triangle edge
// exactly 5.5cm above each independently verified blade bottom.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Engine/StaticMesh.h"
#include "HanamiWildGrassPlan.h"
namespace WildwoodStudio::HanamiWildGrass {
inline bool ReadConnectedLowEmergence(UStaticMesh& Mesh,Source& Out){
 const auto* Desc=Mesh.GetMeshDescription(0);if(!Desc||unsigned(Desc->Triangles().Num())!=Out.Data.NativeTriangles||Out.Data.Roots.empty())return false;
 const FStaticMeshConstAttributes Attr(*Desc);const auto Positions=Attr.GetVertexPositions();if(!Positions.IsValid())return false;
 TMap<FIntVector,int32> Weld;TMap<int32,int32> Map;TArray<FVector> Points;TArray<int32> Parent;
 for(const FVertexID V:Desc->Vertices().GetElementIDs()){const FVector P(Positions[V]);if(P.ContainsNaN()||P.GetAbsMax()>1000.)return false;
  const FIntVector Key(int32(FMath::RoundToInt(P.X*10000.)),int32(FMath::RoundToInt(P.Y*10000.)),int32(FMath::RoundToInt(P.Z*10000.)));
  if(const auto* Existing=Weld.Find(Key)){if(FVector::Distance(Points[*Existing],P)>.0002)return false;Map.Add(V.GetValue(),*Existing);}
  else{const int32 Index=Points.Add(P);Parent.Add(Index);Weld.Add(Key,Index);Map.Add(V.GetValue(),Index);}
 }
 const auto Find=[&](int32 I){while(Parent[I]!=I){Parent[I]=Parent[Parent[I]];I=Parent[I];}return I;};
 const auto Join=[&](int32 A,int32 B){A=Find(A);B=Find(B);if(A!=B)Parent[B]=A;};
 TArray<FIntVector> Tris;
 for(const FTriangleID T:Desc->Triangles().GetElementIDs()){const auto V=Desc->GetTriangleVertices(T);if(V.Num()!=3)return false;FIntVector I;for(int32 J=0;J<3;++J){const auto* K=Map.Find(V[J].GetValue());if(!K)return false;I[J]=*K;}if(I.X==I.Y||I.Y==I.Z||I.Z==I.X)return false;Join(I.X,I.Y);Join(I.X,I.Z);Tris.Add(I);}
 TMap<int32,FVector> Lowest;for(int32 I=0;I<Points.Num();++I){const int32 K=Find(I);const auto& P=Points[I];auto* Old=Lowest.Find(K);if(!Old||P.Z<Old->Z||(P.Z==Old->Z&&(P.X<Old->X||(P.X==Old->X&&P.Y<Old->Y))))Lowest.Add(K,P);}
 if(unsigned(Lowest.Num())!=Out.Data.Roots.size())return false;
 TMap<int32,unsigned> ByComponent;std::vector<double> Best(Out.Data.Roots.size(),1.e20);Out.Emergence.assign(Out.Data.Roots.size(),G::Root{});
 for(const auto& Row:Lowest){double Minimum=1.e20;unsigned Index=0;for(unsigned I=0;I<Out.Data.Roots.size();++I){const auto R=Out.Data.Roots[I];const double D=FVector::Distance(Row.Value,FVector(R.X*100.,R.Y*100.,R.Z*100.));if(D<Minimum){Minimum=D;Index=I;}}
  if(Minimum>.002)return false;for(const auto& Existing:ByComponent)if(Existing.Value==Index)return false;ByComponent.Add(Row.Key,Index);
 }
 for(const auto& T:Tris){const auto* I=ByComponent.Find(Find(T.X));if(!I)return false;const auto Root=Out.Data.Roots[*I];const double Target=Root.Z*100.+5.5;
  for(int32 J=0;J<3;++J){const auto A=Points[T[J]],B=Points[T[(J+1)%3]];if(Target<FMath::Min(A.Z,B.Z)||Target>FMath::Max(A.Z,B.Z)||FMath::Abs(A.Z-B.Z)<1.e-12)continue;
   const double U=(Target-A.Z)/(B.Z-A.Z);const FVector P=A+(B-A)*U;const double D=std::hypot(P.X-Root.X*100.,P.Y-Root.Y*100.);
   if(D<Best[*I]){Best[*I]=D;Out.Emergence[*I]={P.X*.01,P.Y*.01,Target*.01};}
  }
 }
 return std::all_of(Best.begin(),Best.end(),[](double V){return std::isfinite(V)&&V<1.e10;})&&Valid(Out);
}
}
#endif
