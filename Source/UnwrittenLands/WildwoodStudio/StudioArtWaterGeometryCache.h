#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "StudioSurfaceWindField.h"
#include <map>
#include <optional>
#include <tuple>
class AIsland;
namespace WildwoodStudio::SurfaceWind {
// Only the fixed, immutable StudioGround fixture grants this cache. No
// dynamic weather, atmospheric result, texture or UObjects enter the maps.
class FArtWaterGeometryCache {
    const AIsland* Owner=nullptr;FTransform Pose;FVector Center=FVector::ZeroVector;bool CenterBound=false;uint64 World=0,Terrain=0;
    std::map<std::pair<double,double>,double> Heights;
    std::map<std::tuple<double,double,double>,FetchContact> Contacts;
    static constexpr size_t HeightCap=8192,ContactCap=16384;
public:
    unsigned HeightHits=0,HeightMisses=0,FetchHits=0,FetchMisses=0;
    void Begin(const FVector& FixedCenter){
        if(!CenterBound||!Center.Equals(FixedCenter,0.)){Reset();Center=FixedCenter;CenterBound=true;}
        HeightHits=HeightMisses=FetchHits=FetchMisses=0;
    }
    void Reset(){Owner=nullptr;World=Terrain=0;Heights.clear();Contacts.clear();}
    void Bind(const AIsland* InOwner,const FTransform& InPose,uint64 InWorld,uint64 InTerrain){
        if(!InOwner||!InWorld||!InTerrain){Reset();return;}
        if(Owner!=InOwner||World!=InWorld||Terrain!=InTerrain||!Pose.Equals(InPose,0.)){
            Reset();Owner=InOwner;World=InWorld;Terrain=InTerrain;Pose=InPose;
        }
    }
    bool Matches(const AIsland* InOwner,uint64 InWorld,uint64 InTerrain)const{
        return Owner==InOwner&&World==InWorld&&Terrain==InTerrain&&Owner;
    }
    template<class Read> std::optional<double> Height(double X,double Y,Read ReadActual){
        if(!Owner||!Finite(X)||!Finite(Y))return ReadActual();
        const auto Key=std::make_pair(X,Y);
        if(const auto It=Heights.find(Key);It!=Heights.end()){++HeightHits;return It->second;}
        ++HeightMisses;auto Result=ReadActual();
        if(Result&&Finite(*Result)&&Heights.size()<HeightCap)Heights.emplace(Key,*Result);
        return Result;
    }
    template<class Read> FetchContact Fetch(double X,double Y,double Z,Read ReadActual){
        if(!Owner||!Finite(X)||!Finite(Y)||!Finite(Z))return ReadActual();
        const auto Key=std::make_tuple(X,Y,Z);
        if(const auto It=Contacts.find(Key);It!=Contacts.end()){++FetchHits;return It->second;}
        ++FetchMisses;const auto Result=ReadActual();
        if(Finite(Result.StageM)&&Contacts.size()<ContactCap)Contacts.emplace(Key,Result);
        return Result;
    }
};
inline thread_local FArtWaterGeometryCache* ActiveArtGeometry=nullptr;
class FArtWaterGeometryScope {
    FArtWaterGeometryCache* Prior;
public:
    explicit FArtWaterGeometryScope(FArtWaterGeometryCache* Cache,const FVector& FixedCenter):Prior(ActiveArtGeometry){
        ActiveArtGeometry=Cache;if(Cache)Cache->Begin(FixedCenter);
    }
    ~FArtWaterGeometryScope(){ActiveArtGeometry=Prior;}
    FArtWaterGeometryScope(const FArtWaterGeometryScope&)=delete;
    FArtWaterGeometryScope& operator=(const FArtWaterGeometryScope&)=delete;
};
}
#endif
