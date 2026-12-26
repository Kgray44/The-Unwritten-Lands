#pragma once
#include "HanamiTravelGrassStock.h"
#include "HanamiTerrainSubstrate.h"
namespace WildwoodStudio::HanamiWideHabitatReadback {
namespace A=ForestArt;namespace H=HanamiHorizonEcology;namespace T=HanamiTravelGrassStock;
enum Reason:unsigned{Invalid=1,Wet=2,Drainage=4,Steep=8,Rock=16,Unmapped=32,DrySoil=64,Shade=128,Patch=256,NoOpenOrEdge=512};
struct Sample{
 double X=0.,Y=0.,Z=0.,Slope=0.,RockPotential=0.,Moisture=0.,DrainageM=0.,Canopy=0.,Light=0.,MapGrass=0.,Open=0.,Edge=0.;
 unsigned Rejections=0;bool RootOpportunity=false,ResidentBroad=false,ResidentHorizon=false,ExactResidentStock=false;
};
// Caller obtains actual physical XY from fixed wide camera/depth unprojection
// and independently validates actual terrain collision, not from screenshot color.
// Actual mapped sample and actual crown/midstory halo must be from same generation.
// Classify is readback only; no habitat thresholds, geometry or owner mutation.
inline Sample Classify(double X,double Y,const A::Site& S,double Light,double Broad,double Fine,bool NearCrown,
                       const T::Roster& ActualResident,bool ExactResidentStock){
 Sample Out;Out.X=X;Out.Y=Y;Out.Z=S.HeightM;Out.Slope=S.Slope;Out.RockPotential=S.RockPotential;Out.Moisture=S.Moisture;
 Out.DrainageM=S.DrainageDistanceM;Out.Canopy=S.CanopyPotential;Out.Light=Light;Out.MapGrass=S.Biome.Grass;Out.ExactResidentStock=ExactResidentStock;
 if(!S.Valid||!std::isfinite(X+Y+S.HeightM+S.WaterDepthM+S.NormalZ+S.Slope+S.RockPotential+S.Moisture+S.Exposure+S.DrainageDistanceM+S.Biome.Grass+Light+Broad+Fine)){Out.Rejections=Invalid;return Out;}
 if(S.Wet||S.Channel||S.WaterDepthM>.001)Out.Rejections|=Wet;
 if(S.DrainageDistanceM<1.4)Out.Rejections|=Drainage;
 if(S.Slope>.50||S.NormalZ<.89)Out.Rejections|=Steep;
 if(S.RockPotential>=.60)Out.Rejections|=Rock;
 if(!S.Biome.Active||S.Biome.Grass<=0.)Out.Rejections|=Unmapped;
 if(S.Moisture<=.18)Out.Rejections|=DrySoil;
 if(Light<.56)Out.Rejections|=Shade;
 if(Broad<=.20)Out.Rejections|=Patch;
 const auto O=H::Habitat(S,Light,Broad,Fine,NearCrown);Out.Open=O.Open;Out.Edge=O.Edge;Out.RootOpportunity=O.Total()>0.;
 if(!Out.RootOpportunity&&Out.Rejections==0)Out.Rejections|=NoOpenOrEdge;
 if(ExactResidentStock){
  const int TX=int(std::floor(X/A::TileM)),TY=int(std::floor(Y/A::TileM));
  Out.ResidentBroad=ActualResident.count(T::Key{TX,TY,T::Role::Broad})!=0;
  Out.ResidentHorizon=ActualResident.count(T::Key{TX,TY,T::Role::Horizon})!=0;
 }
 return Out;
}
}
