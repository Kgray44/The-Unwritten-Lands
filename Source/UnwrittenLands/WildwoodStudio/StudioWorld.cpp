#include "../Horizon.h"
#include "StudioTerrain.h"
#include "StudioAdaptiveField.h"
#include "StudioRoute.h"
#include "StudioGroundNative.h"
#include "ForestArtNative.h"
#include "ForestArt.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/SecureHash.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"

namespace {
constexpr int32 StudioN=512;
constexpr double StudioExtent=256.,StudioCell=1.;
constexpr uint64 StudioSeed=0x57494c44574f4f44ull;
// Dedicated world recipe. No legacy WorldId, forest recipe or save key aliases.
static_assert(StudioN*StudioCell==2.*StudioExtent);
}
struct FWildwoodStudioRun
{
    WildwoodStudio::TerrainField Field;
    WildwoodStudio::AdaptiveMesh Mesh;
    WildwoodStudio::ForestArt::CrownMetrics Crowns;
    using FTileMap=TMap<FIntPoint,TUniquePtr<WildwoodStudio::ForestArt::FNativeTile>>;
    FTileMap NearTiles,CanopyTiles;
    TSet<FIntPoint> FailedNear,FailedCanopy;
    FVector2D SpawnM=FVector2D::ZeroVector;
    double NextTile=0.;
};
namespace {
struct FStudioPlane{double H=0.,W=0.;FVector Normal=FVector::UpVector;WildwoodStudio::AdaptiveQuery Site;};
bool Query(const FWildwoodStudioRun& Run,double X,double Y,FStudioPlane& Out)
{
    if(!FMath::IsFinite(X)||!FMath::IsFinite(Y)||FMath::Abs(X)>=StudioExtent||FMath::Abs(Y)>=StudioExtent)return false;
    const auto Q=Run.Mesh.Query(X,Y);
    if(!Q.Valid)return false;
    Out.H=Q.HeightM;Out.W=Q.WaterM;Out.Normal=FVector(Q.NX,Q.NY,Q.NZ);Out.Site=Q;
    return true;
}
WildwoodStudio::ForestArt::Site ArtSite(const FWildwoodStudioRun& Run,double X,double Y)
{
    FStudioPlane P;
    if(!Query(Run,X,Y,P))return {};
    // Material habitat fields are interpolated from the exact same vertices
    // supplied to the mesh; physical normals are the real triangle planes.
    const auto& S=P.Site;
    WildwoodStudio::TerrainSample Q;Q.Valid=true;Q.HeightM=S.HeightM;Q.WaterSurfaceM=S.WaterM;
    Q.WaterDepthM=S.DepthM;Q.Wet=S.Wet;Q.Channel=S.Channel;Q.NormalX=S.NX;Q.NormalY=S.NY;Q.NormalZ=S.NZ;
    Q.Slope=FMath::Sqrt(S.NX*S.NX+S.NY*S.NY)/S.NZ;
    Q.Moisture=S.Moisture;Q.Exposure=S.Exposure;Q.CanopyPotential=S.Canopy;Q.FernPotential=S.Fern;
    Q.RockPotential=S.Rock;Q.DrainageDistanceM=S.DrainageM;
    return WildwoodStudio::ForestArt::FromTerrain(Q);
}
bool ValidateAdaptiveCollision(const FWildwoodStudioRun& Run,const WildwoodStudio::AdaptivePlan& Plan,UGenesisTerrain& Surface)
{
    if(!Surface.IsRegistered()||!Surface.IsPhysicsStateCreated()){
        UE_LOG(LogTemp,Error,TEXT("STUDIO_ADAPTIVE_COLLISION rejected actual_surface_not_ready"));return false;
    }
    int32 Samples=0,Seams=0;double MaxDelta=0.,MinDot=1.;
    std::array<std::size_t,3> Seen{},Tested{};
    std::size_t SeamSeen=0;
    const FTransform Frame=Surface.GetComponentTransform();
    const auto Trace=[&](double X,double Y,bool bSeam){
        FStudioPlane P;if(!Query(Run,X,Y,P))return false;
        FHitResult Hit;
        const FVector A=Frame.TransformPosition(FVector(X*100.,Y*100.,P.H*100.+200.));
        const FVector B=Frame.TransformPosition(FVector(X*100.,Y*100.,P.H*100.-200.));
        if(!Surface.LineTraceComponent(Hit,A,B,FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=&Surface){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_ADAPTIVE_COLLISION rejected missing actual_surface_hit x=%.3f y=%.3f"),X,Y);return false;
        }
        const FVector Local=Frame.InverseTransformPosition(Hit.ImpactPoint);
        const double Delta=FMath::Abs(Local.Z-P.H*100.);
        const double Dot=FVector::DotProduct(Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal(),P.Normal);
        MaxDelta=FMath::Max(MaxDelta,Delta);
        if(!bSeam)MinDot=FMath::Min(MinDot,Dot);
        ++Samples;if(bSeam)++Seams;
        if(Delta>1.5||(!bSeam&&Dot<.95)){
            UE_LOG(LogTemp,Error,TEXT("STUDIO_ADAPTIVE_COLLISION rejected x=%.3f y=%.3f seam=%d delta_cm=%.6f normal_dot=%.6f"),
                X,Y,int32(bSeam),Delta,Dot);return false;
        }
        return true;
    };
    for(int32 Y=0;Y<Plan.Width;++Y)for(int32 X=0;X<Plan.Width;++X)
    {
        const auto K=std::size_t(Y)*std::size_t(Plan.Width)+std::size_t(X);
        const auto Level=Plan.Cell[K];const auto Count=++Seen[Level];
        const auto Interval=FMath::Max(std::size_t(1),Plan.Levels[Level]/12);
        if(Tested[Level]<12&&Count%Interval==1%Interval){
            if(!Trace(double(X)-StudioExtent+.371,double(Y)-StudioExtent+.613,false))return false;
            ++Tested[Level];
        }
        const bool Right=X+1<Plan.Width&&Plan.Cell[K+1]!=Level;
        const bool Top=Y+1<Plan.Width&&Plan.Cell[K+std::size_t(Plan.Width)]!=Level;
        if((Right||Top)&&++SeamSeen%97==1&&Seams<16){
            const double SX=double(X)-StudioExtent,SY=double(Y)-StudioExtent;
            if(!Trace(SX+(Right?1.:.371),SY+(Right?.613:1.),true))return false;
        }
    }
    for(int32 L=0;L<3;++L)if(Plan.Levels[std::size_t(L)]>0&&Tested[std::size_t(L)]==0)return false;
    if(SeamSeen&&Seams==0)return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_ADAPTIVE_COLLISION samples=%d seams=%d max_delta_cm=%.6f min_normal_dot=%.6f"),
        Samples,Seams,MaxDelta,MinDot);
    return true;
}
bool BuildArt(AIsland& Owner,USceneComponent& Parent,FWildwoodStudioRun& Run,FIntPoint Key,bool Canopy)
{
    auto& Tiles=Canopy?Run.CanopyTiles:Run.NearTiles;
    auto& Failed=Canopy?Run.FailedCanopy:Run.FailedNear;
    if(Tiles.Contains(Key))return true;
    if(Failed.Contains(Key))return false;
    const auto Sample=[&](double X,double Y){return ArtSite(Run,X,Y);};
    const auto Clear=[&](const WildwoodStudio::ForestArt::Placement& P){
        // Keep an actual unobstructed arrival pocket (not a broad clear-cut).
        return FVector2D::DistSquared(FVector2D(P.X,P.Y),Run.SpawnM)>FMath::Square(2.+P.HeelRadiusM);
    };
    auto Plan=WildwoodStudio::ForestArt::PlanTile(StudioSeed,Key.X,Key.Y,Sample,Clear,&Run.Crowns);
    // Two disjoint residency layers share one deterministic complete plan.
    // Never reselect a variant or duplicate physical stems in the foreground.
    std::erase_if(Plan.Items,[Canopy](const auto& P){return WildwoodStudio::ForestArt::Mature(P.Kind)!=Canopy;});
    auto Tile=MakeUnique<WildwoodStudio::ForestArt::FNativeTile>();FString Error;
    if(!WildwoodStudio::ForestArt::BuildTile(Owner,Parent,Plan,*Tile,Error)){
        Failed.Add(Key);
        UE_LOG(LogTemp,Error,TEXT("STUDIO_ART failed tile=%d,%d reason=%s"),Key.X,Key.Y,*Error);
        return false;
    }
    if(Tile->MaxSeatDeltaCm>1.5){
        UE_LOG(LogTemp,Error,TEXT("STUDIO_ADAPTIVE_ART rejected tile=%d,%d actual_query_collision_delta_cm=%.6f"),Key.X,Key.Y,Tile->MaxSeatDeltaCm);
        WildwoodStudio::ForestArt::RetireTile(Owner,*Tile);Failed.Add(Key);return false;
    }
    const double MaxSeat=Tile->MaxSeatDeltaCm;
    Tiles.Add(Key,MoveTemp(Tile));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_ART tile=%d,%d canopy=%d placements=%d assemblies=%u max_seat_delta_cm=%.6f"),Key.X,Key.Y,int32(Canopy),int32(Plan.Items.size()),Plan.AcceptedAssemblies,MaxSeat);
    return true;
}
FIntPoint TileAt(const FVector2D& P){return FIntPoint(FMath::FloorToInt(P.X/16.),FMath::FloorToInt(P.Y/16.));}
}
bool AIsland::BuildStudio()
{
    if(!StudioWorld||!WildwoodStudio::Visiting(GetWorld())||!HasAuthority()||!WorldId.IsValid())return false;
    Ready=false;
    ClearGenerated();Land->ClearAllMeshSections();Sea->ClearAllMeshSections();Surface=nullptr;
    StudioRun=MakeShared<FWildwoodStudioRun>();
    auto& Run=*StudioRun;
    WildwoodStudio::TerrainRecipe Spec;Spec.Seed=StudioSeed;Spec.HalfExtentM=StudioExtent;Spec.CellM=4.;
    Spec.ReliefM=84.;Spec.MicroReliefM=.42;Spec.FineReliefM=.055;
    if(!Run.Field.Build(Spec))return false;
    // Exact scanned ground material admission. Never use the old procedural
    // floor, vertex tint or a placeholder when the private package is absent.
    auto* ForestSoil=WildwoodStudio::GroundMaterial();
    if(!ForestSoil||!CreekMaterial)return false;
    FString CrownError;
    if(!WildwoodStudio::ForestArt::MeasureNativeCrowns(Run.Crowns,CrownError)){UE_LOG(LogTemp,Error,TEXT("STUDIO_ART crown admission failed: %s"),*CrownError);return false;}
    Recipe.Seed=int32(StudioSeed&0x7fffffffu);Recipe.Radius=float(StudioExtent);Recipe.Relief=float(Spec.ReliefM);Recipe.ForestVersion=0;Recipe.BankEdition=0;
    TArray<FVector> Pos,Normals;TArray<FVector2D> UV,Metres;
    TArray<FLinearColor> Colors;TArray<int32> Triangles;TArray<FProcMeshTangent> Tangents;
    WildwoodStudio::AdaptivePlan Plan;
    if(!WildwoodStudio::BuildStudioAdaptive(Run.Field,Run.Mesh,Plan)||Plan.Levels[1]==0||Plan.Levels[2]==0){
        UE_LOG(LogTemp,Error,TEXT("STUDIO_ADAPTIVE_TERRAIN rejected invalid topology budget or missing finer levels"));return false;
    }
    const auto& MeshVertices=Run.Mesh.Vertices();const auto& MeshIndices=Run.Mesh.Indices();
    if(MeshVertices.size()>std::size_t(MAX_int32)||MeshIndices.size()>std::size_t(MAX_int32))return false;
    const int32 Count=int32(MeshVertices.size());
    Pos.Reserve(Count);Normals.Reserve(Count);UV.Reserve(Count);Metres.Reserve(Count);Colors.Reserve(Count);Tangents.Reserve(Count);
    Triangles.Reserve(int32(MeshIndices.size()));
    for(const auto& V:MeshVertices)
    {
        const double MX=Run.Mesh.X(V),MY=Run.Mesh.Y(V);
        Pos.Emplace(MX*100.,MY*100.,double(V.HeightM)*100.);
        UV.Emplace(MX*.5,MY*.5);Metres.Emplace(MX,MY);
        Colors.Emplace(V.Moisture,V.Canopy,V.Rock,V.Exposure);
        Normals.Emplace(V.NX,V.NY,V.NZ);
        Tangents.Emplace(FVector(1.,0.,-double(V.NX)/V.NZ).GetSafeNormal(),false);
    }
    for(const auto Index:MeshIndices)Triangles.Add(int32(Index));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_ADAPTIVE_TERRAIN coarse=%llu half=%llu quarter=%llu vertices=%d triangles=%d budget=%llu fine_relief_m=%.3f"),
        uint64(Plan.Levels[0]),uint64(Plan.Levels[1]),uint64(Plan.Levels[2]),Pos.Num(),Triangles.Num()/3,uint64(Plan.Budget),Spec.FineReliefM);
    // Choose a real, gentle and dry arrival before vegetation is admitted.
    bool Found=false;
    for(int32 Radius=0;Radius<=96&&!Found;Radius+=4)
        for(int32 Y=-Radius;Y<=Radius&&!Found;Y+=4)for(int32 X=-Radius;X<=Radius&&!Found;X+=4)
        {
            if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=Radius)continue;
            FStudioPlane Arrival;if(!Query(Run,X,Y,Arrival))continue;
            const auto& Q=Arrival.Site;
            if(Q.Wet||Q.Channel||Q.NZ<.92||Q.HeightM<2.||Q.DrainageM<5.)continue;
            bool Clear=true;
            for(const FVector2D& D:{FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1)}){
                FStudioPlane P;if(!Query(Run,X+D.X,Y+D.Y,P)||P.W>P.H||P.Normal.Z<.9||FMath::Abs(P.H-Q.HeightM)>.45)Clear=false;
            }
            if(Clear){Run.SpawnM=FVector2D(X,Y);Found=true;}
        }
    if(!Found)return false;
    Surface=NewObject<UGenesisTerrain>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
    Surface->SetupAttachment(Land);Surface->SetCollisionProfileName(TEXT("BlockAll"));Surface->bUseAsyncCooking=false;
    Generated.Add(Surface);
    FSHA1 Hash;Hash.Update(reinterpret_cast<const uint8*>(Pos.GetData()),Pos.Num()*sizeof(FVector));
    Hash.Update(reinterpret_cast<const uint8*>(Triangles.GetData()),Triangles.Num()*sizeof(int32));Hash.Final();
    uint8 Bytes[20];Hash.GetHash(Bytes);Surface->GeometryKey=TEXT("Studio02_")+BytesToHex(Bytes,20);
    Digest=(uint32(Bytes[0])<<24)|(uint32(Bytes[1])<<16)|(uint32(Bytes[2])<<8)|uint32(Bytes[3]);
    Surface->CreateMeshSection_LinearColor(0,Pos,Triangles,Normals,UV,Metres,{},{},Colors,Tangents,true);
    Surface->SetMaterial(0,ForestSoil);Surface->RegisterComponent();
    if(!ValidateAdaptiveCollision(Run,Plan,*Surface))return false;
    Soil=Surface->CreateDynamicMaterialInstance(0,ForestSoil);

    // Water mesh and physical contact share one per-vertex signed depth:
    // clip each triangle to wet ground; no invisible infinite plane.
    TArray<FVector> WPos,WNorm;TArray<FVector2D> WUV;TArray<FLinearColor> WTints;
    TArray<int32> WF;TArray<FProcMeshTangent> WAxis;
    struct FWaterPoint{FVector Point;double Depth;};
    for(int32 I=0;I<Triangles.Num();I+=3)
    {
        FWaterPoint Input[3];bool Wet=false;
        for(int32 J=0;J<3;++J){const int32 K=Triangles[I+J];const auto& V=MeshVertices[std::size_t(K)];Input[J]={{Pos[K].X,Pos[K].Y,double(V.WaterM)*100.},double(V.WaterM)-double(V.HeightM)};Wet|=Input[J].Depth>0.;}
        if(!Wet)continue;
        TArray<FWaterPoint,TInlineAllocator<4>> Clip;
        for(int32 J=0;J<3;++J){const auto A=Input[J],B=Input[(J+1)%3];
            if(A.Depth>=0.)Clip.Add(A);
            if((A.Depth<0.)!=(B.Depth<0.)){const double T=A.Depth/(A.Depth-B.Depth);Clip.Add({FMath::Lerp(A.Point,B.Point,T),0.});}
        }
        if(Clip.Num()<3)continue;
        const FVector N=FVector::CrossProduct(Clip[2].Point-Clip[0].Point,Clip[1].Point-Clip[0].Point).GetSafeNormal();
        if(N.Z<=0.)continue;
        const int32 Base=WPos.Num();
        for(const auto& P:Clip){WPos.Add(P.Point);WNorm.Add(N);WUV.Emplace(P.Point.X/400.,P.Point.Y/400.);WTints.Emplace(float(FMath::Clamp(P.Depth/2.,0.,1.)),.4f,0.f,1.f);WAxis.Emplace(FVector::ForwardVector,false);}
        for(int32 J=1;J+1<Clip.Num();++J)WF.Append({Base,Base+J,Base+J+1});
    }
    if(WF.IsEmpty())return false;
    Sea->CreateMeshSection_LinearColor(0,WPos,WF,WNorm,WUV,WTints,WAxis,false);
    Sea->SetMaterial(0,CreekMaterial);StreamWater=Sea->CreateDynamicMaterialInstance(0,CreekMaterial);
    const FIntPoint Key=TileAt(Run.SpawnM);
    // Native assets in the arrival's nearest tiles must all be admitted. No
    // old procedural tree appears if the private palette failed.
    for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX)
        if(!BuildArt(*this,*Surface,Run,Key+FIntPoint(DX,DY),true)||!BuildArt(*this,*Surface,Run,Key+FIntPoint(DX,DY),false))return false;
    Ready=true;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_WORLD ready=1 version=2 seed=%016llx digest=%08x mesh_vertices=%d triangles=%d water_triangles=%d arrival_m=%.1f,%.1f exact_scan=1"),
        StudioSeed,Digest,Pos.Num(),Triangles.Num()/3,WF.Num()/3,Run.SpawnM.X,Run.SpawnM.Y);
    return true;
}
bool AIsland::StudioGround(const FVector& WorldPosition,double& Height,FCoastalWater* Contact,FVector* Normal) const
{
    if(!StudioRun||!Ready)return false;
    const FVector Local=GetActorTransform().InverseTransformPosition(WorldPosition);
    FStudioPlane P;if(!Query(*StudioRun,Local.X*.01,Local.Y*.01,P))return false;
    Height=P.H*100.;if(Normal)*Normal=P.Normal;
    if(Contact&&P.W>P.H+.025){
        Contact->Valid=true;Contact->IsCreek=true;Contact->MeanDepth=(P.W-P.H)*100.;
        Contact->SurfaceZ=GetActorTransform().TransformPosition(FVector(Local.X,Local.Y,P.W*100.)).Z;
        Contact->HasSwell=false;
        // Actual rivulet transport remains a future authority; never invent a
        // current velocity from a decorative water shader.
    }
    return true;
}
float AIsland::StudioElevation(FVector2D M) const
{
    FStudioPlane P;return StudioRun&&Query(*StudioRun,M.X,M.Y,P)?float(P.H):-24.f;
}
bool AIsland::StudioLanding(FVector& Location,int32 Offset) const
{
    if(!StudioRun||!Surface||!Ready||Offset<0||Offset>=8)return false;
    const auto M=StudioRun->SpawnM+FVector2D((Offset/3)*.4,(Offset%3-1)*.4);
    FStudioPlane P;if(!Query(*StudioRun,M.X,M.Y,P)||P.Normal.Z<.85||P.W>P.H)return false;
    const FVector Center=GetActorTransform().TransformPosition(FVector(M.X*100.,M.Y*100.,P.H*100.));
    FHitResult Hit;
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Center+FVector(0,0,400),Center-FVector(0,0,100),ECC_Visibility)||
       Hit.GetComponent()!=Surface||FMath::Abs(Hit.ImpactPoint.Z-Center.Z)>3.)return false;
    Location=Hit.ImpactPoint+FVector(0,0,112);
    return !GetWorld()->OverlapBlockingTestByChannel(Location,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44.f,100.f));
}
void AIsland::AdvanceStudio(float)
{
    if(!StudioRun||!Ready)return;
    auto& Run=*StudioRun;const auto* PC=UGameplayStatics::GetPlayerController(this,0);
    const auto* Walker=PC?PC->GetPawn():nullptr;if(!Walker)return;
    const double Now=GetWorld()->GetTimeSeconds();if(Now<Run.NextTile)return;
    Run.NextTile=Now+.025;
    WildwoodStudio::ForestArt::SetStudioWind(*GetWorld(),WindAt(Now));
    const FVector Local=GetActorTransform().InverseTransformPosition(Walker->GetActorLocation());
    const FIntPoint Focus=TileAt(FVector2D(Local.X*.01,Local.Y*.01));
    constexpr int32 NearRadius=4,CanopyRadius=14,Bound=int32(StudioExtent/16.);
    const auto BuildNearest=[&](bool Canopy,int32 Radius){
        auto& Tiles=Canopy?Run.CanopyTiles:Run.NearTiles;auto& Failed=Canopy?Run.FailedCanopy:Run.FailedNear;
        for(int32 R=0;R<=Radius;++R)for(int32 DY=-R;DY<=R;++DY)for(int32 DX=-R;DX<=R;++DX)
        {
            if(FMath::Max(FMath::Abs(DX),FMath::Abs(DY))!=R)continue;
            const FIntPoint Key=Focus+FIntPoint(DX,DY);
            if(Key.X< -Bound||Key.X>=Bound||Key.Y< -Bound||Key.Y>=Bound||Tiles.Contains(Key)||Failed.Contains(Key))continue;
            BuildArt(*this,*Surface,Run,Key,Canopy);return true;
        }
        return false;
    };
    // Retire distant tiles before admitting more. Bound both rings and maintain
    // near collision coverage before incrementally revealing a wide canopy.
    const auto Trim=[&](FWildwoodStudioRun::FTileMap& Tiles,int32 Radius){
        for(auto It=Tiles.CreateIterator();It;++It)
        {
            const auto D=It.Key()-Focus;if(FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<=Radius)continue;
            WildwoodStudio::ForestArt::RetireTile(*this,*It.Value());It.RemoveCurrent();return true;
        }
        return false;
    };
    if(Trim(Run.NearTiles,NearRadius+2)||Trim(Run.CanopyTiles,CanopyRadius+2))return;
    if(BuildNearest(true,2)||BuildNearest(false,2))return;
    // Alternating far canopy and near detail, at most one new tile per slice.
    const bool CanopyFirst=(Run.CanopyTiles.Num()<Run.NearTiles.Num()*3);
    if(CanopyFirst){if(BuildNearest(true,CanopyRadius)||BuildNearest(false,NearRadius))return;}
    else if(BuildNearest(false,NearRadius)||BuildNearest(true,CanopyRadius))return;
}
void AIsland::EndStudio()
{
    if(!StudioRun)return;
    for(auto* Tiles:{&StudioRun->NearTiles,&StudioRun->CanopyTiles})
        for(auto& Pair:*Tiles)if(Pair.Value)WildwoodStudio::ForestArt::RetireTile(*this,*Pair.Value);
    StudioRun.Reset();
}
