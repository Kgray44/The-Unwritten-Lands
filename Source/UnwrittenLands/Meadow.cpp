#include "Horizon.h"
#include "Habitat.h"
#include "CoastLandform.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PhysicsEngine/BodySetup.h"

namespace
{
constexpr int32 TileMetres=12;
constexpr double TileCm=TileMetres*100.;
FIntPoint StoneCell(double X,double Y)
{
    return FIntPoint(FMath::FloorToInt(X/TileCm),FMath::FloorToInt(Y/TileCm));
}

void BoxCorners(const FBox& Box,FVector (&Points)[8])
{
    for (int32 I=0;I<8;++I)
        Points[I]=FVector(I&1 ? Box.Max.X : Box.Min.X,I&2 ? Box.Max.Y : Box.Min.Y,I&4 ? Box.Max.Z : Box.Min.Z);
}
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

void AIsland::CacheGrassBounds()
{
    GrassFitBox.Init();
    if (!Grass) return;
    GrassFitBox=Grass->GetBoundingBox();
    // Marram includes extra XY culling padding, separate from the actual
    // blade envelope. Keep the full gust budget and leave render bounds alone.
    if (Grass->GetFName()!=TEXT("SM_Marram")) return;
    const FVector Lo=Grass->GetNegativeBoundsExtension(), Hi=Grass->GetPositiveBoundsExtension();
    if (Lo.X<0. || Lo.Y<0. || Hi.X<0. || Hi.Y<0.) return;
    const FVector A=GrassFitBox.Min+FVector(Lo.X,Lo.Y,0.);
    const FVector B=GrassFitBox.Max-FVector(Hi.X,Hi.Y,0.);
    if (A.X<0. && A.Y<0. && B.X>0. && B.Y>0.) GrassFitBox=FBox(A,B);
}

void AIsland::IndexBank(FVector2D StartCm,FVector2D EndCm,double RadiusCm)
{
    // Share the same local exclusion tiles and gust margin as the rocks.
    // Short capsules let the meadow reach a curving bank without long bare strips.
    const FVector2D Delta=EndCm-StartCm;
    const int32 Parts=FMath::Max(1,FMath::CeilToInt(Delta.Size()/180.));
    const FVector2D Step=Delta/Parts;
    for (int32 I=0;I<Parts;++I)
    {
        const FVector2D A=StartCm+Step*double(I),B=A+Step,C=(A+B)*.5;
        auto& Outline=StoneTiles.FindOrAdd(StoneCell(C.X,C.Y)).AddDefaulted_GetRef();
        Outline.Bank=true;
        Outline.Include(A.X,A.Y);
        Outline.Include(B.X,B.Y);
        for (double& Limit:Outline.Limits) Limit+=RadiusCm;
    }
    StoneRadius=FMath::Max(StoneRadius,.5*Step.Size()+RadiusCm);
}

void AIsland::IndexStones(const TArray<FTransform>& Instances)
{
    TArray<FVector> Hull;
    if (const auto* Body=Boulder->GetBodySetup(); Body && Boulder->GetFName()==TEXT("SM_BoulderFit"))
        for (const auto& Shape:Body->AggGeom.ConvexElems)
            for (const FVector& P:Shape.VertexData)
                Hull.Add(Shape.GetTransform().TransformPosition(P));
    if (Hull.IsEmpty())
    {
        FVector Corners[8];
        BoxCorners(Boulder->GetBoundingBox(),Corners);
        Hull.Append(Corners,8);
    }
    for (const FTransform& Stone:Instances)
    {
        const FVector P=Stone.GetLocation();
        auto& Outline=StoneTiles.FindOrAdd(StoneCell(P.X,P.Y)).AddDefaulted_GetRef();
        for (const FVector& Point:Hull)
        {
            const FVector D=Stone.TransformVector(Point);
            Outline.Include(P.X+D.X,P.Y+D.Y);
            StoneRadius=FMath::Max(StoneRadius,FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y)));
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("MeadowAudit")))
        UE_LOG(LogTemp,Display,TEXT("GENESIS_STONES count=%d vertices=%d tiles=%d radius_cm=%.1f"),
               Instances.Num(),Hull.Num(),StoneTiles.Num(),StoneRadius);
}

bool AIsland::FitGrass(FTransform& Plant,bool& NearStone) const
{
    if (StoneTiles.IsEmpty()) return true;
    const FVector P=Plant.GetLocation();
    const double Gust=FMath::Clamp(GrassWindClearance,0.f,150.f);
    const FBox& Box=GrassFitBox;
    // M_FieldGrass normalizes a perpendicular bend. Its offset never
    // exceeds sqrt(2) times the height from the anchored base at -6 cm.
    static const FName FieldGrass(TEXT("M_FieldGrass"));
    const double Travel=GrassOverride && GrassOverride->GetFName()==FieldGrass &&
        Grass->GetFName()==TEXT("SM_Marram") ? 1.415*(Box.Max.Z+6.)*Plant.GetScale3D().Z : 1.e30;
    const double Reach=FMath::Max(Box.Min.GetAbsMax(),Box.Max.GetAbsMax())*
        Plant.GetScale3D().GetAbsMax()*1.733;
    const double Range=Reach+Gust+StoneRadius+1.;
    const FIntPoint Lo=StoneCell(P.X-Range,P.Y-Range), Hi=StoneCell(P.X+Range,P.Y+Range);
    Coast::StoneOutline Patch;
    bool Projected=false;
    double Scale=1.;
    for (int32 Y=Lo.Y;Y<=Hi.Y;++Y)
    for (int32 X=Lo.X;X<=Hi.X;++X)
    {
        const auto* Group=StoneTiles.Find(FIntPoint(X,Y));
        if (!Group) continue;
        for (const auto& Stone:*Group)
        {
            const double Edge=Reach+Gust+1.;
            if (P.X>Stone.Limits[0]+Edge || P.Y>Stone.Limits[2]+Edge ||
                -P.X>Stone.Limits[4]+Edge || -P.Y>Stone.Limits[6]+Edge) continue;
            if (!Projected)
            {
                FVector Corners[8];
                BoxCorners(Box,Corners);
                for (const auto& Corner:Corners)
                {
                    const FVector V=Plant.TransformVector(Corner);
                    Patch.Include(V.X,V.Y);
                }
                Projected=true;
            }
            const double Fit=Stone.Fit(Patch,P.X,P.Y,Gust,Travel);
            if (!Stone.Bank && Fit<.98) NearStone=true;
            Scale=FMath::Min(Scale,Fit);
            if (Fit<(Stone.Bank ? .32 : .14)) return false;
        }
    }
    if (Scale<1.) Plant.SetScale3D(Plant.GetScale3D()*Scale);
    return true;
}

void AIsland::UpdateMeadow(const FProcMeshSection& Grid,FVector Eye,FVector Look,bool PreviewOnly)
{
    if (Grid.ProcVertexBuffer.Num()<257*257) return;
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
    int32 Removed=0, Trimmed=0, Fringe=0;
    Plants.Reserve(TileMetres*TileMetres);
    const double Cell=Field.Radius/128.;
    for (int32 J=0;J<TileMetres;++J)
    for (int32 I=0;I<TileMetres;++I)
    {
        const int32 U=Key.X*TileMetres+I, V=Key.Y*TileMetres+J;
        // Retry only cells clipped by rock. Partition the same square
        // metre into four independently rooted tufts, each fitted again
        // against all stones, gust travel and protected river margins.
        int32 Attempts=1;
        for (int32 Part=0;Part<Attempts;++Part)
        {
            auto Rand=[&](uint32 Salt){return Coast::Unit(Field.Seed,U,V,114+Salt+Part*401);};
            const double X=U+(Part ? .05+.5*((Part-1)%2)+.4*Rand(0) : .04+.92*Rand(0));
            const double Y=V+(Part ? .05+.5*((Part-1)/2)+.4*Rand(1) : .04+.92*Rand(1));
            if (X*X+Y*Y>.85*Field.Radius*Field.Radius) continue;
            const double GX=X/Cell+128., GY=Y/Cell+128.;
            const int32 K=int32(GY)*257+int32(GX);
            const double A=GX-int32(GX), B=GY-int32(GY);
            const bool Upper=A+B>1.;
            const FVector P=Grid.ProcVertexBuffer[K+(Upper ? 258 : 0)].Position;
            const FVector DX=Grid.ProcVertexBuffer[K+(Upper ? 257 : 1)].Position-P;
            const FVector DY=Grid.ProcVertexBuffer[K+(Upper ? 1 : 257)].Position-P;
            double Z=P.Z+DX.Z*(Upper ? 1.-A : A)+DY.Z*(Upper ? 1.-B : B);
            if (CreekPitch>0.) BedAt(FVector(X*100.,Y*100.,0.),Z);
            if (Z<=105.) continue;
            if (Coast::HasCoves(Recipe.Version) && Z<480. && Rand(12)<Coast::LandformAt(Field,X,Y,Z*.01).Sand) continue;
            const FVector Normal=(DX^DY).GetSafeNormal();
            const double Grade=FMath::Max(FMath::Abs(DX.Z),FMath::Abs(DY.Z))/(100.*Cell);
            const auto Habitat=Coast::HabitatAt(Field,X,Y,Z*.01,Grade);
            if (Rand(2)>=GrassCover*.52*Habitat.Cover*Coast::PathCover(X,Y)) continue;
            const double Width=Part ? .24+.20*Rand(3) : .84+.62*Rand(3);
            const double Height=Habitat.Height*(Part ? .38+.28*Rand(4) : .74+.52*Rand(4));
            FRotator Rot(0.,360.*Rand(5),0.);
            if (FollowGrassSlope) Rot=FRotationMatrix::MakeFromZX(Normal,Rot.Vector()).Rotator();
            Plants.Emplace(Rot,FVector(X*100.,Y*100.,Z-1.),FVector(Width,Width*(.78+.4*Rand(6)),Height));
            bool NearStone=false;
            const bool Fits=FitGrass(Plants.Last(),NearStone);
            if (!Part && NearStone && (!Fits || Plants.Last().GetScale3D().X<Width*.74)) Attempts=5;
            if (!Fits || (Part && Plants.Last().GetScale3D().X<.095))
            {
                Plants.Pop(EAllowShrinking::No);
                ++Removed;
            }
            else if (Part) ++Fringe;
            else if (Plants.Last().GetScale3D().X<Width) ++Trimmed;
        }
    }
    static const bool AuditFit=FParse::Param(FCommandLine::Get(),TEXT("StoneAudit"));
    if (AuditFit && (Removed || Trimmed))
        UE_LOG(LogTemp,Display,TEXT("GENESIS_GRASS_FIT tile=%d/%d kept=%d trimmed=%d removed=%d fringe=%d"),
               Key.X,Key.Y,Plants.Num(),Trimmed,Removed,Fringe);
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
