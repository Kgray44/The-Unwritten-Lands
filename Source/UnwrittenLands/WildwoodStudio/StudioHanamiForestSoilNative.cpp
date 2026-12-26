#include "StudioHanamiForestSoilNative.h"
#include "HanamiForestSoilMicrorelief.h"
#include "Components/PrimitiveComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/EngineTypes.h"
#include <set>
#include <tuple>
namespace WildwoodStudio::HanamiForestSoilNative {
namespace G=HanamiTerrainGeomorphology;namespace Soil=HanamiForestSoilMicrorelief;namespace H=HanamiHumanLandforms;
bool Prepare(AdaptiveMesh& M,const G::RouteProtection& Route,std::uint64_t Seed,Witness& W){
 if(W.Prepared||!Route.Valid)return false;
 // One startup source snapshot, no secondary surface and no per-frame work.
 const auto Prior=M.Vertices();const auto Design=Soil::Prepare(M,Route,Seed);G::Stats S;
 if(!Soil::Apply(M,Seed,Design,S)||Prior.size()!=M.Vertices().size())return false;
 std::size_t Protected=0,RouteProtected=0,Changed=0,Above=0;double Squares=0.;
 std::array<std::array<unsigned,4>,2> ContactPerSignQuadrant{};std::set<std::tuple<int,int,unsigned>> ContactTiles;
 for(std::size_t I=0;I<Prior.size();++I){const auto& A=Prior[I];const auto& B=M.Vertices()[I];const double X=M.X(A),Y=M.Y(A),Dz=double(B.HeightM)-A.HeightM;
   bool InRoute=false;for(const auto& Strip:Route.Strips)if(G::Distance({X,Y},Strip.A,Strip.B)<=Strip.Radius){InRoute=true;break;}
   const bool Frozen=Seed==H::FrozenFieldSeed&&G::Distance({X,Y},H::FrozenFieldStart,H::FrozenFieldOpen)<=4.;
   if(A.DrainageM<Soil::ProtectedDrainage||InRoute||Frozen){if(A.HeightM!=B.HeightM||A.WaterM!=B.WaterM||A.NX!=B.NX||A.NY!=B.NY||A.NZ!=B.NZ)return false;
      Protected+=A.DrainageM<Soil::ProtectedDrainage;RouteProtected+=InRoute||Frozen;}
   if(Dz>Soil::MaxRise+.00002||Dz< -Soil::MaxCut-.00002)return false;
   Changed+=std::abs(Dz)>.001;Squares+=Dz*Dz;Above+=std::abs(Dz)>=.05;
   if(std::abs(Dz)>=.05){const unsigned Q=unsigned(X>=0.)+2u*unsigned(Y>=0.);const unsigned Sign=unsigned(Dz>0.);const auto Tile=std::make_tuple(int(std::floor(X/16.)),int(std::floor(Y/16.)),Sign);
      if(ContactPerSignQuadrant[Sign][Q]<4&&ContactTiles.insert(Tile).second){const auto Site=M.Query(X,Y);if(!Site.Valid||Site.Wet||Site.Channel)return false;
         W.Contacts.push_back({X,Y,Site.HeightM,Site.WaterM,Dz});++ContactPerSignQuadrant[Sign][Q];}}
 }
 const double Rms=std::sqrt(Squares/double(std::max<std::size_t>(Changed,1)));
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FOREST_SOIL_SOURCE fields=%llu protected_drainage=%llu protected_route=%llu changed=%llu above5cm=%llu rms_m=%.6f rise=%.6f cut=%.6f added_grade=%.6f final_grade=%.6f exact_wet=1 original_mesh=1 actual_contact_pending=1 release=0"),uint64(Design.Admitted),uint64(Protected),uint64(RouteProtected),uint64(Changed),uint64(Above),Rms,S.MaxRise,S.MaxDepth,S.AddedGrade,S.FinalGrade);
 if(Design.Admitted<=100||Protected<=1000||RouteProtected<=100||Changed<=10000||Above<1000||Rms<.025||S.MaxRise<.08||S.MaxDepth<.05||S.FinalGrade>.5502||W.Contacts.size()<12)return false;
 W.Prepared=true;return true;
}
bool Validate(const AdaptiveMesh& M,UPrimitiveComponent& Surface,const Witness& W){
 if(!W.Prepared||!Surface.IsRegistered()||!Surface.IsQueryCollisionEnabled())return false;
 const auto Frame=Surface.GetComponentTransform();double MaxError=0.;unsigned Positive=0,Negative=0;
 for(const auto& C:W.Contacts){const auto Q=M.Query(C.X,C.Y);if(!Q.Valid||Q.Wet||Q.Channel||Q.WaterM!=C.Water||std::abs(Q.HeightM-C.After)>.001)return false;
   const FVector P(C.X*100.,C.Y*100.,Q.HeightM*100.);FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioForestSoil),true);
   if(!Surface.LineTraceComponent(Hit,Frame.TransformPosition(P+FVector(0,0,100.)),Frame.TransformPosition(P-FVector(0,0,100.)),Params)||Hit.GetComponent()!=&Surface)return false;
   const double Error=FMath::Abs(Frame.InverseTransformPosition(Hit.ImpactPoint).Z-P.Z);if(Error>.2)return false;MaxError=FMath::Max(MaxError,Error);Positive+=C.Delta>0.;Negative+=C.Delta<0.;
 }
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FOREST_SOIL_NATIVE positive_contacts=%u negative_contacts=%u max_error_cm=%.6f exact_final_source=1 same_shared_collision=1 same_water_stage=1 optical=0 release=0"),Positive,Negative,MaxError);
 return Positive>0&&Negative>0&&Positive+Negative>=12;
}
}
