#include "Horizon.h"
#include "Habitat.h"
#include "CoastLandform.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
constexpr int32 TileMetres=12;
constexpr double TileCm=TileMetres*100.;
FVector TileCenter(FIntPoint Key)
{
    return FVector((Key.X+.5)*TileCm,(Key.Y+.5)*TileCm,0.);
}

float MeadowLODScale(const UStaticMesh* Mesh)
{
    // SM_Marram has 19 crowns per patch. Its wide footprint keeps individual
    // blades at full detail past the point where they span about one pixel.
    // Switch to the authored wider blades earlier while retaining the same
    // patch coverage. The renderer still adapts to view FOV and instance scale.
    static const FName Marram(TEXT("SM_Marram"));
    static const bool NativeLOD=FParse::Param(FCommandLine::Get(),TEXT("MeadowNativeLOD"));
    return !NativeLOD && Mesh && Mesh->GetFName()==Marram ? .70f : 1.f;
}
}

void AIsland::UpdateMeadow(const FProcMeshSection& Grid,FVector Eye,FVector Look,bool PreviewOnly)
{
    if (Grid.ProcVertexBuffer.Num()!=257*257) return;
    Eye.Z=0.;
    Look=Look.GetSafeNormal2D();
    if (MeadowSettled && FVector::DistSquared(Eye,LastMeadowEye)<10000. &&
        FVector::DistSquared(Look,LastMeadowLook)<.008) return;
    const double Start=FPlatformTime::Seconds();
    LastMeadowEye=Eye;
    LastMeadowLook=Look;
    const double Range=FMath::Clamp(MeadowRange,20.f,62.f)*100.;
    const FIntPoint Center(FMath::FloorToInt(Eye.X/TileCm),FMath::FloorToInt(Eye.Y/TileCm));
    // Keep the turn buffer around the viewer and remove outlying tiles
    // with hysteresis. A quick pan should not discard and regrow a meadow.
    for (auto It=MeadowTiles.CreateIterator();It;++It)
    {
        const FVector D=TileCenter(It.Key())-Eye;
        if (D.Size()<=Range+1900. && (D.Size()<3700. || (D|Look)>-.58*D.Size())) continue;
        if (auto* Old=It.Value().Get())
        {
            Generated.RemoveSingleSwap(Old);
            Old->DestroyComponent();
        }
        It.RemoveCurrent();
    }
    struct FCandidate { FIntPoint Key; double Priority; };
    TArray<FCandidate,TInlineAllocator<160>> Pending;
    const int32 Extent=FMath::CeilToInt((Range+900.)/TileCm);
    for (int32 Y=-Extent; Y<=Extent; ++Y)
    for (int32 X=-Extent; X<=Extent; ++X)
    {
        const FIntPoint Key=Center+FIntPoint(X,Y);
        if (MeadowTiles.Contains(Key)) continue;
        const FVector D=TileCenter(Key)-Eye;
        const double Distance=D.Size();
        const double Ahead=D|Look;
        if (Distance>Range+900. || (Distance>2750. && Ahead<-.15*Distance)) continue;
        Pending.Add({Key,Distance-.46*Ahead});
    }
    Pending.Sort([](const FCandidate& A,const FCandidate& B){ return A.Priority<B.Priority; });
    int32 Added=0;
    for (const auto& Item : Pending)
    {
        AddMeadowTile(Grid,Item.Key);
        ++Added;
        if (!PreviewOnly && (Added>=4 || FPlatformTime::Seconds()-Start>.0015)) break;
    }
    MeadowSettled=Added==Pending.Num();
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("MeadowAudit"));
    if (Audit && MeadowSettled && !PreviewOnly && FPlatformTime::Seconds()>=NextMeadowLog)
    {
        NextMeadowLog=FPlatformTime::Seconds()+.6;
        int32 Count=0, Batches=0;
        for (const auto& Item:MeadowTiles)
            if (const auto* GrassPart=Item.Value.Get()) { Count+=GrassPart->GetInstanceCount(); ++Batches; }
        UE_LOG(LogTemp,Display,TEXT("GENESIS_MEADOW eye=%.0f/%.0f tiles=%d batches=%d patches=%d lod_scale=%.2f"),
               Eye.X,Eye.Y,MeadowTiles.Num(),Batches,Count,MeadowLODScale(Grass.Get()));
    }
}

void AIsland::AddMeadowTile(const FProcMeshSection& Grid,FIntPoint Key)
{
    // Remember water and bare tiles too, until they leave the active area.
    auto& Handle=MeadowTiles.Add(Key);
    const Coast::Field Field{uint32(Recipe.Seed),FMath::Clamp(Recipe.Radius,256.f,1024.f),
                             FMath::Clamp(Recipe.Relief,10.f,150.f)};
    TArray<FTransform> Plants;
    Plants.Reserve(TileMetres*TileMetres);
    const double Cell=Field.Radius/128.;
    for (int32 J=0;J<TileMetres;++J)
    for (int32 I=0;I<TileMetres;++I)
    {
        const int32 U=Key.X*TileMetres+I, V=Key.Y*TileMetres+J;
        auto Rand=[&](uint32 Salt){return Coast::Unit(Field.Seed,U,V,114+Salt);};
        const double X=U+.04+.92*Rand(0), Y=V+.04+.92*Rand(1);
        if (X*X+Y*Y>.85*Field.Radius*Field.Radius) continue;
        const double GX=X/Cell+128., GY=Y/Cell+128.;
        const int32 K=int32(GY)*257+int32(GX);
        const double A=GX-int32(GX), B=GY-int32(GY);
        const bool Upper=A+B>1.;
        const FVector P=Grid.ProcVertexBuffer[K+(Upper ? 258 : 0)].Position;
        const FVector DX=Grid.ProcVertexBuffer[K+(Upper ? 257 : 1)].Position-P;
        const FVector DY=Grid.ProcVertexBuffer[K+(Upper ? 1 : 257)].Position-P;
        const double Z=P.Z+DX.Z*(Upper ? 1.-A : A)+DY.Z*(Upper ? 1.-B : B);
        if (Z<=105.) continue;
        if (Recipe.Version==3 && Z<480. && Rand(12)<Coast::LandformAt(Field,X,Y,Z*.01).Sand) continue;
        const FVector Normal=(DX^DY).GetSafeNormal();
        const double Grade=FMath::Max(FMath::Abs(DX.Z),FMath::Abs(DY.Z))/(100.*Cell);
        const auto Habitat=Coast::HabitatAt(Field,X,Y,Z*.01,Grade);
        if (Rand(2)>=GrassCover*.52*Habitat.Cover*Coast::PathCover(X,Y)) continue;
        const double Width=.84+.62*Rand(3);
        const double Height=Habitat.Height*(.74+.52*Rand(4));
        FRotator Rot(0.,360.*Rand(5),0.);
        if (FollowGrassSlope) Rot=FRotationMatrix::MakeFromZX(Normal,Rot.Vector()).Rotator();
        Plants.Emplace(Rot,FVector(X*100.,Y*100.,Z-1.),FVector(Width,Width*(.78+.4*Rand(6)),Height));
    }
    if (Plants.IsEmpty()) return;
    auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
    Generated.Add(Batch);
    Handle=Batch;
    Batch->SetupAttachment(Land);
    Batch->SetStaticMesh(Grass);
    Batch->SetLODDistanceScale(MeadowLODScale(Grass.Get()));
    if (MeadowWind) Batch->SetMaterial(0,MeadowWind);
    else if (GrassOverride) Batch->SetMaterial(0,GrassOverride);
    Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Batch->SetCanEverAffectNavigation(false);
    Batch->SetCastShadow(false);
    Batch->SetEvaluateWorldPositionOffset(true);
    Batch->SetWorldPositionOffsetDisableDistance(0);
    Batch->SetBoundsScale(1.55f);
    Batch->InstancingRandomSeed=int32(Coast::Unit(Field.Seed,Key.X,Key.Y,133)*2147483646.)+1;
    const int32 End=int32(FMath::Clamp(MeadowRange,20.f,62.f)*100.);
    Batch->SetCullDistances(End*4/5,End);
    Batch->RegisterComponent();
    Batch->AddInstances(Plants,false,false,false);
}
