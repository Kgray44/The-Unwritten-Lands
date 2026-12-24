#include "Horizon.h"
#include "Habitat.h"
#include "Wildlife/MarramCuts.h"
#include "Verdant/Wildwood.h"
#include "Verdant/LanternPalette.h"
#include "Verdant/LanternRules.h"
#include "Verdant/LanternEcology.h"
#include "Verdant/LanternFloorRelief.h"
#include "Landscape/BankTuft.h"
#include "Misc/Crc.h"
#include "Verdant/WoodlandGrass.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Verdant/Terra/CorriesFloor.h"
#include "Verdant/Biosphere/Sward.h"
#include "StaticMeshCompiler.h"
#include "Engine/StaticMeshSourceData.h"
#endif
#include "Verdant/WoodlandDisplay.h"
#include "CoastLandform.h"
#include "CoastRill.h"
#include "CoastRoots.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PhysicsEngine/BodySetup.h"
#include "Performance/Perception/MeadowResidency.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Performance/Perception/TurnWorkUE.h"
#endif

namespace
{
constexpr int32 TileMetres=12;
constexpr double TileCm=TileMetres*100.;

// Adjacent root hulls repeatedly cross the same fine triangles. Keep borrowed
// node pointers (including misses) for one synchronous tile placement only.
// A slot collision always rechecks the full signed grid coordinate.
struct FRootBed
{
    struct FSlot
    {
        FIntPoint Key{MIN_int32,MIN_int32};
        const FVector4f* Node=nullptr;
    };
    FSlot Slots[16*16];

    const FVector4f* Find(const TMap<FIntPoint,FVector4f>& Nodes,int32 X,int32 Y)
    {
        auto& Slot=Slots[(uint32(Y)&15u)*16u+(uint32(X)&15u)];
        const FIntPoint Key{X,Y};
        if (Slot.Key!=Key) Slot={Key,Nodes.Find(Key)};
        return Slot.Node;
    }

    bool Sample(const TMap<FIntPoint,FVector4f>& Nodes,const Coast::RillTriangle& F,double& Height)
    {
        const auto* A=Find(Nodes,F.X,F.Y);
        if (!A) return false;
        const auto* B=Find(Nodes,F.X+F.Step,F.Y);
        if (!B) return false;
        const auto* C=Find(Nodes,F.X,F.Y+F.Step);
        if (!C) return false;
        // Same float subtraction, double interpolation and missing-face
        // fallback as BedAt. No normal, runoff or surface current required.
        Height=F.At(A->W-A->X,B->W-B->X,C->W-C->X);
        return true;
    }
};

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

bool AIsland::FitGrass(FTransform& Plant,bool Fringe) const
{
    if (StoneTiles.IsEmpty()) return true;
    const FVector P=Plant.GetLocation();
    const double Padding=FMath::Clamp(double(GrassWindClearance),0.,150.);
    const FBox& Box=GrassFitBox;
    // M_FieldGrass normalizes a perpendicular bend. Its offset never
    // exceeds sqrt(2) times the height from the anchored base at -6 cm.
    static const FName FieldGrass(TEXT("M_FieldGrass"));
    static const FName StoneGrass(TEXT("M_StoneGrass"));
    const bool Marram=GrassOverride && Grass->GetFName()==TEXT("SM_Marram");
    const bool Shelter=Marram && GrassOverride->GetFName()==StoneGrass;
    const FVector Size=Plant.GetScale3D();
    // M_StoneGrass distinguishes narrow strips by their aspect ratio.
    // Allow extra room for transform quantization. Respect extra authored
    // padding and never relax a custom material's clearance.
    const double Gust=Shelter ? FMath::Max(Padding,43.) : Padding;
    const double WallGust=Shelter && Size.Y>=1.55*Size.X && Gust==43.
        ? FMath::Min(Gust,30.*Size.X+1.) : Gust;
    const double Travel=Marram && (Shelter || GrassOverride->GetFName()==FieldGrass)
        ? 1.415*(Box.Max.Z+6.)*Size.Z : 1.e30;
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
            const double Fit=Stone.Fit(Patch,P.X,P.Y,Stone.Bank ? Gust : WallGust,Travel);
            // Prefer a narrow, upright tuft to a shrunken carpet. Refit
            // the actual tilted envelope from scratch, including all banks.
            if (Fringe && !Stone.Bank && Fit<.8)
            {
                Plant.SetScale3D(Plant.GetScale3D()*FVector(.53,.53,1.));
                return FitGrass(Plant,false);
            }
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
    // Stock remains explicit for paired replay and rollback. The camera
    // still owns the same priority order, range and per-update work cap.
    static const bool Reuse=!FParse::Param(FCommandLine::Get(),TEXT("MeadowStock")) &&
        (!FParse::Param(FCommandLine::Get(),TEXT("TurnSurvey")) ||
          FParse::Param(FCommandLine::Get(),TEXT("MeadowReuse")));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    using Unwritten::Perception::FTurnScope;
    FTurnScope TurnScope(!PreviewOnly && FTurnScope::Enabled() && GetWorld() &&
        GetWorld()->WorldType==EWorldType::PIE && GetNetMode()==NM_Standalone &&
        Ready && Recipe.Version==7 && Digest==0x84a44bd3u);
    auto* Work=FTurnScope::Get();
#endif
    Eye.Z=0.;
    if (Reuse && !PreviewOnly && Ready && WorldId.IsValid() && GetNetMode()==NM_Standalone)
    {
        if (!MeadowResidency) MeadowResidency=MakeShared<FMeadowResidency>();
        MeadowResidency->Begin(FPlatformTime::Seconds(),
            {WorldId,FObjectKey(Grass.Get()),FObjectKey(GrassOverride.Get()),Recipe.Seed,Recipe.Version,
             Recipe.Radius,Recipe.Relief,GrassCover,GrassWindClearance,FollowGrassSlope});
    }
    else MeadowResidency.Reset();
    Look=Look.GetSafeNormal2D();
    const double Range=FMath::Clamp(MeadowRange,20.f,62.f)*100.;
    const double Admission=Range+900.;
    if (MeadowSettled && FVector::DistSquared(Eye,LastMeadowEye)<10000. &&
        FVector::DistSquared(Look,LastMeadowLook)<.008 &&
        (!MeadowResidency || !MeadowResidency->Entered(Eye,Look,Admission)))
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Work) TurnScope.Emit(GetWorld()->GetTimeSeconds(),MeadowTiles.Num(),Eye,Look,0,[](int32){ return FIntPoint(0,0); });
#endif
        return;
    }
    const double Start=FPlatformTime::Seconds();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Work) Work->Clock.Scan();
#endif
    LastMeadowEye=Eye;
    LastMeadowLook=Look;
    const FIntPoint Center(FMath::FloorToInt(Eye.X/TileCm),FMath::FloorToInt(Eye.Y/TileCm));
    // Keep the turn buffer around the viewer and remove outlying tiles
    // with hysteresis. A quick pan should not discard and regrow a meadow.
    for (auto It=MeadowTiles.CreateIterator();It;++It)
    {
        const FVector D=TileCenter(It.Key())-Eye;
        if (D.Size()<=Range+1900. && (D.Size()<3700. || (D|Look)>-.58*D.Size())) continue;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        bool DestroyedBatch=false;
        if (Work) Work->Removing(It.Key().X,It.Key().Y,FPlatformTime::Seconds());
#endif
        if (auto* Old=It.Value().Get())
        {
            Generated.RemoveSingleSwap(Old);
            Old->DestroyComponent();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            DestroyedBatch=true;
#endif
        }
        RetireLanternCoverTile(It.Key());
        if (MeadowResidency) MeadowResidency->Retire(It.Key());
        It.RemoveCurrent();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Work) Work->Clock.Removed(FPlatformTime::Seconds(),DestroyedBatch);
#endif
    }
    struct FCandidate { FIntPoint Key; double Priority; };
    TArray<FCandidate,TInlineAllocator<160>> Pending;
    if (MeadowResidency) MeadowResidency->BeginEdge(Admission);
    const int32 Extent=FMath::CeilToInt((Admission+(MeadowResidency ? 100. : 0.))/TileCm);
    for (int32 Y=-Extent; Y<=Extent; ++Y)
    for (int32 X=-Extent; X<=Extent; ++X)
    {
        const FIntPoint Key=Center+FIntPoint(X,Y);
        if (MeadowTiles.Contains(Key)) continue;
        const FVector Tile=TileCenter(Key);
        const FVector D=Tile-Eye;
        const double Distance=D.Size();
        if (Distance>Admission)
        {
            if (MeadowResidency && Distance<=Admission+100.) MeadowResidency->NoteEdge(Tile);
            continue;
        }
        const double Ahead=D|Look;
        if (Distance>2750. && Ahead<-.15*Distance) continue;
        Pending.Add({Key,Distance-.46*Ahead});
    }
    Pending.Sort([](const FCandidate& A,const FCandidate& B){ return A.Priority<B.Priority; });
    int32 Added=0;
    for (const auto& Item : Pending)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Work) Work->Generating(FPlatformTime::Seconds());
#endif
        AddMeadowTile(Grid,Item.Key);
        ++Added;
        if (!PreviewOnly && (Added>=4 || FPlatformTime::Seconds()-Start>.0015)) break;
    }
    MeadowSettled=Added==Pending.Num();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Work) TurnScope.Emit(GetWorld()->GetTimeSeconds(),MeadowTiles.Num(),Eye,Look,Pending.Num()-Added,
        [&Pending,Added](int32 I){ return Pending[Added+I].Key; });
#endif
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("MeadowAudit"));
    if (Audit && MeadowResidency && Added)
        UE_LOG(LogTemp,Display,TEXT("GENESIS_REUSE hits=%d plants=%d payload=%llu map=%llu retired=%d"),
            MeadowResidency->Hits,MeadowResidency->Reused,uint64(MeadowResidency->Bytes),
            uint64(MeadowResidency->Arrays.GetAllocatedSize()),MeadowResidency->Retired.Num());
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

void AIsland::PlaceMeadow(const FProcMeshSection& Grid,FIntPoint Key,TArray<FTransform>& Plants)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    auto* Stats=Unwritten::Perception::FTurnScope::Placement();
#endif
    static const bool AuditFit=FParse::Param(FCommandLine::Get(),TEXT("StoneAudit"));
    static const bool AuditRoots=FParse::Param(FCommandLine::Get(),TEXT("RootAudit"));
    const double Start=AuditFit ? FPlatformTime::Seconds() : 0.;
    const Coast::Field Field{uint32(Recipe.Seed),FMath::Clamp(Recipe.Radius,256.f,1024.f),
                             FMath::Clamp(Recipe.Relief,10.f,150.f)};
    const auto* Woodland=IsWildwood() ? ReadyValley() : nullptr;
    const auto* Parents=Woodland && Verdant::Wildwood::DisplayLayer(TEXT("WildwoodSward")) ? ReadyCanopy() : nullptr;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const bool FillGaps=Parents && Verdant::Wildwood::ReviewLayer(TEXT("WildwoodGap"));
    int32 Additional=0;
#endif
    int32 GroundReads=0;
    int32 Removed=0, Trimmed=0, Fringe=0;
    Plants.Reserve(TileMetres*TileMetres);
    const double Cell=Field.Radius/128.;
    const double Pitch=Cell*100.;
    const bool Marram=Grass && Grass->GetFName()==TEXT("SM_Marram");
    static const bool Stock=FParse::Param(FCommandLine::Get(),TEXT("MeadowStock"));
    const bool LocalBed=!Stock && Ready && GetWorld() && GetWorld()->IsGameWorld() && GetNetMode()==NM_Standalone;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    namespace BT=Living::BankTuft;
    const bool Study=Parents && !FillGaps && Recipe.ForestVersion==2 && BT::Supported(Digest) &&
        GetNetMode()==NM_Standalone && AuthoredRevision==1 && GrassCover>0.f && GrassCover<=2.35f &&
        !ReliefJob && !Woodland->TrialFloor && CreekPitch==25. && ChannelPath.Num()>1 &&
        !StoneTiles.IsEmpty() && GrassFitBox.IsValid && Grass && !MeadowStudyGrass &&
        GrassOverride && MeadowWind && GrassWindClearance==43.f &&
        Verdant::Wildwood::NewStand() && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandBanks")) &&
        Grass->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/SM_Marram.SM_Marram") &&
        GrassOverride->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/M_StoneGrass.M_StoneGrass");
    // Borrow only the nearby fitted capsules during this synchronous tile.
    // A cardinal support plane bounds both coordinates even on a bend.
    TArray<const Coast::StoneOutline*,TInlineAllocator<64>> Banks;
    if (Study)
    {
        const double Radius=100.*BT::Reach+StoneRadius+1.;
        const auto Low=StoneCell(Key.X*TileCm-Radius,Key.Y*TileCm-Radius);
        const auto High=StoneCell((Key.X+1)*TileCm+Radius,(Key.Y+1)*TileCm+Radius);
        for (int YCell=Low.Y;YCell<=High.Y;++YCell)
        for (int XCell=Low.X;XCell<=High.X;++XCell)
            if (const auto* Group=StoneTiles.Find(FIntPoint(XCell,YCell)))
                for (const auto& Shape:*Group)
                    if (Shape.Bank) Banks.Add(&Shape);
    }
    const auto BankGap=[&](double X,double Y)
    {
        double Best=100.*BT::Reach;
        for (const auto* Shape:Banks) Best=FMath::Min(Best,Shape->EdgeGap(X,Y));
        return .01*Best;
    };
    TArray<FTransform,TInlineAllocator<16>> Margins;
    int32 Shoulders=0,Offered=0,Held=0;
#endif
    TOptional<FRootBed> RootBed;
    int32 Seated=0,Narrowed=0;
    double Worst=0.,Residual=0.;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    bool BadSeat=false;
#endif
    auto Seat=[&](FTransform& Plant)
    {
        // FitGrass already accounts for the tilted envelope and gusts. Only
        // lower or contract it here, keeping its XY centre and aspect ratio.
        const FVector Base=Plant.TransformPosition(FVector(0.,0.,-6.));
        const FVector Size=Plant.GetScale3D();
        const double Radius=88.*FMath::Max(Size.X,Size.Y);
        bool Fine=false;
        if (CreekPitch>0. && CreekBounds.ExpandBy(Radius).IsInside(FVector2D(Base)))
        {
            // A refined cell always owns its first interior node. Outside
            // these cells the boundary fans leave the coarse planes intact.
            const int32 D=FMath::RoundToInt(Pitch/CreekPitch);
            const int32 Right=FMath::FloorToInt((Base.X+Radius)/Pitch);
            const int32 Top=FMath::FloorToInt((Base.Y+Radius)/Pitch);
            for (int32 Row=FMath::FloorToInt((Base.Y-Radius)/Pitch);!Fine && Row<=Top;++Row)
            for (int32 Col=FMath::FloorToInt((Base.X-Radius)/Pitch);!Fine && Col<=Right;++Col)
                Fine=CreekNodes.Contains(FIntPoint(Col*D+1,Row*D+1));
        }
        if (Fine && LocalBed && !RootBed) RootBed.Emplace();
        auto Floor=[&](double X,double Y)
        {
            double Z=0.;
            if (Fine)
            {
                if (LocalBed)
                {
                    const bool Hit=CreekBounds.IsInside(FVector2D(X,Y)) &&
                        RootBed->Sample(CreekNodes,Coast::RillFace(X/CreekPitch,Y/CreekPitch),Z);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (Stats)
                    {
                        ++Stats->BedChecks;
                        double Reference;
                        const bool Expected=BedAt(FVector(X,Y,0.),Reference);
                        if (Expected!=Hit || (Hit && FMemory::Memcmp(&Z,&Reference,sizeof(Z))))
                            Unwritten::Perception::FTurnScope::Get()->Valid=false;
                    }
#endif
                    if (Hit) return Z;
                }
                else if (BedAt(FVector(X,Y,0.),Z)) return Z;
            }
            const auto Face=Coast::RillFace(X/Pitch,Y/Pitch);
            const int32 K=(Face.Y+128)*257+Face.X+128;
            const auto& Vertices=Grid.ProcVertexBuffer;
            return Face.At(Vertices[K].Position.Z,Vertices[K+Face.Step].Position.Z,
                           Vertices[K+257*Face.Step].Position.Z);
        };
        const FVector Across=Plant.TransformVector(FVector::ForwardVector);
        const FVector Along=Plant.TransformVector(FVector::RightVector);
        auto Gap=[&](double Scale,double Sink)
        {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (ReliefJob && !ReliefJob->Ready->Preserved(.01*Base.X,.01*Base.Y,.01*Radius))
            {
                const auto Needed=ReliefJob->Ready->Seat(Base-FVector(0.,0.,Sink),Across*Scale,Along*Scale);
                if (!Needed) BadSeat=true;
                return Needed.value_or(0.);
            }
#endif
            return Coast::MarramSeat(Base-FVector(0.,0.,Sink),Across*Scale,Along*Scale,
                                     Fine ? CreekPitch : Pitch,Floor);
        };
        double Sink=Gap(1.,0.);
        if (Sink<=0.) return;
        ++Seated;
        Worst=FMath::Max(Worst,Sink);
        double Scale=1.;
        if (Sink>4.*Size.Z)
        {
            // Keep central blades above a sharp ridge. Check again because
            // the smaller footprint may cross a different set of faces.
            Scale=FMath::Clamp((1.+9.*Size.Z)/(1.+6.*Size.Z+Sink),.24,.9);
            Plant.SetScale3D(Size*FVector(Scale,Scale,1.));
            Sink=Gap(Scale,0.);
            ++Narrowed;
        }
        Plant.AddToTranslation(FVector(0.,0.,-Sink));
        if (AuditRoots) Residual=FMath::Max(Residual,Gap(Scale,Sink));
    };
    // Mark only the square metres touched by the apron around a stone.
    // Do this before sampling the main patch so its density roll and
    // random centre cannot erase all of the smaller plants in a cell.
    const Coast::StoneOutline* Rim[TileMetres][TileMetres]={};
    const double Left=Key.X*TileCm,Bottom=Key.Y*TileCm;
    constexpr double Margin=152.;
    const int32 Range=FMath::CeilToInt((StoneRadius+Margin)/TileCm);
    for (int32 Y=-Range;Y<=Range;++Y)
    for (int32 X=-Range;X<=Range;++X)
    {
        const auto* Group=StoneTiles.Find(Key+FIntPoint(X,Y));
        if (!Group) continue;
        for (const auto& Stone:*Group)
        {
            if (Stone.Bank) continue;
            const int32 X0=FMath::Max(0,FMath::FloorToInt((-Stone.Limits[4]-Margin-Left)/100.));
            const int32 Y0=FMath::Max(0,FMath::FloorToInt((-Stone.Limits[6]-Margin-Bottom)/100.));
            const int32 X1=FMath::Min(TileMetres-1,FMath::FloorToInt((Stone.Limits[0]+Margin-Left)/100.));
            const int32 Y1=FMath::Min(TileMetres-1,FMath::FloorToInt((Stone.Limits[2]+Margin-Bottom)/100.));
            for (int32 J=Y0;J<=Y1;++J)
            for (int32 I=X0;I<=X1;++I)
            {
                const double A=Left+I*100.+50.,B=Bottom+J*100.+50.;
                const double Gap=Stone.EdgeGap(A,B);
                auto& Closest=Rim[J][I];
                if (Gap>=-71. && Gap<Margin && (!Closest || Gap<Closest->EdgeGap(A,B))) Closest=&Stone;
            }
        }
    }
    for (int32 J=0;J<TileMetres;++J)
    for (int32 I=0;I<TileMetres;++I)
    {
        const int32 U=Key.X*TileMetres+I, V=Key.Y*TileMetres+J;
        const auto* Rock=Rim[J][I];
        const int32 Attempts=Rock ? 10 : 1;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Stats) Stats->Candidates+=Attempts;
#endif
        const double Bend=Woodland ? .42*Field.Noise(U,V,6.4,15701) : 0.;
        for (int32 Part=0;Part<Attempts;++Part)
        {
            auto Rand=[&](uint32 Salt){return Coast::Unit(Field.Seed,U,V,(Woodland ? 15670 : 114)+Salt+Part*401);};
            // Grow broken streamers across metre boundaries. The same root
            // always belongs to the tile that contains its original cell.
            const double X=U+(Part ? ((Part-1)%3+.05+.9*Rand(0))/3. : Woodland ? .5+.29*(Rand(0)-.5)+.72*Bend : .04+.92*Rand(0));
            const double Y=V+(Part ? ((Part-1)/3+.05+.9*Rand(1))/3. : Woodland ? .5+.61*(Rand(1)-.5)-.37*Bend : .04+.92*Rand(1));
            int Face=0;
            const double Gap=Part ? Rock->EdgeGap(X*100.,Y*100.,&Face) : 0.;
            if (Part && (Gap<13. || Gap>29.+103.*Rand(7))) continue;
            if (X*X+Y*Y>.85*Field.Radius*Field.Radius) continue;
            const double GX=X/Cell+128., GY=Y/Cell+128.;
            const int32 K=int32(GY)*257+int32(GX);
            const double A=GX-int32(GX), B=GY-int32(GY);
            const bool Upper=A+B>1.;
            const FVector P=Grid.ProcVertexBuffer[K+(Upper ? 258 : 0)].Position;
            const FVector DX=Grid.ProcVertexBuffer[K+(Upper ? 257 : 1)].Position-P;
            const FVector DY=Grid.ProcVertexBuffer[K+(Upper ? 1 : 257)].Position-P;
            double Z=P.Z+DX.Z*(Upper ? 1.-A : A)+DY.Z*(Upper ? 1.-B : B);
            FVector Normal=(DX^DY).GetSafeNormal();
            if (CreekPitch>0.) BedAt(FVector(X*100.,Y*100.,0.),Z,0.,nullptr,&Normal);
            double Grade=FMath::Max(FMath::Abs(DX.Z),FMath::Abs(DY.Z))/(100.*Cell);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (ReliefJob)
            {
                if (!ReliefJob->Ready) continue;
                const auto Hit=ReliefJob->Ready->SampleCm(X*100.,Y*100.);
                if (!Hit) continue;
                if (Hit->Refined)
                {
                    Z=Hit->HeightCm;
                    Normal=FVector(Hit->NX,Hit->NY,Hit->NZ);
                    Grade=FMath::Max(FMath::Abs(Hit->NX),FMath::Abs(Hit->NY))/Hit->NZ;
                }
            }
#endif
            if (Z<=105.) continue;
            if (Coast::HasCoves(Recipe.SurfaceVersion()) && Z<480. && Rand(12)<Coast::LandformAt(Field,X,Y,Z*.01).Sand) continue;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Stats) ++Stats->Habitat;
#endif
            const double Roll=Rand(2);
            const bool Glade=Parents && !Part && Recipe.ForestVersion!=0;
            if (Parents && !Glade && Roll>=GrassCover*(Part ? .78 : .52)*Verdant::Wildwood::MaxGrass(Z*.01,Grade))
                continue;
            const auto SoilSample=Woodland ? Woodland->MaterialAt(X,Y) : std::nullopt;
            if (Woodland && (!SoilSample || SoilSample->Bedrock>.72 || Z<130.)) continue;
            const auto Habitat=Woodland ? Verdant::Wildwood::Habitat(Field,X,Y,Z*.01,Grade,SoilSample->Moisture)
                                         : Coast::HabitatAt(Field,X,Y,Z*.01,Grade);
            // The same soil pocket can continue across several cells.
            // Leave breaks around the stone rather than tracing its outline.
            const double Pocket=Part ? Coast::Ramp(-.48,.38,Field.Noise(X,Y,1.25,413)) : 1.;
            const double PatchChance=Part ? (.12+.66*Pocket)*(1.-.63*Coast::Ramp(24.,70.,Gap)) : .52;
            double Chance=GrassCover*PatchChance*Habitat.Cover;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            const double OriginalChance=Chance;
#endif
            double Growth=1.;
            double GrassChance=Woodland ? .12+.88*Coast::Ramp(.47,1.88,X>0. && X<65. ? std::abs(Y) : std::hypot(X,Y)) : Coast::PathCover(X,Y);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            BT::Patch Extra;
            double BankDistance=0.;
#endif
            if (Parents)
            {
                // Only the original primary root can use the cross-grain tuft field.
                // The canopy density bound applies before the exact shade test.
                double ExtraCover=0.;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (FillGaps && !Part)
                    ExtraCover=Verdant::Biosphere::Sward::Gap(Field,X,Y,Z*.01,Grade,
                        SoilSample->Moisture,Bend,GrassCover,Chance,Roll);
#endif
                if (!Glade && Roll>=1.26*(Chance+ExtraCover)) continue;
                if (const auto Sample=Parents->At(*Woodland,X,Y))
                {
                    ++GroundReads;
                    const auto Site=Verdant::Wildwood::Swale(Field,X,Y,*Sample);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (ExtraCover>0.)
                        Chance+=Verdant::Biosphere::Sward::Lit(ExtraCover,Sample->Shade,Site.Stature);
#endif
                    GrassChance=Site.Density;
                    Growth=Site.Stature;
                    if (Glade && Roll>=Chance*GrassChance)
                    {
                        const auto Tuft=Verdant::Wildwood::GroundTuft(Field,Digest,X,Y,Z*.01,Grade,
                            SoilSample->Bedrock,SoilSample->Moisture,*Sample);
                        Chance=GrassCover*Tuft.Chance;
                        GrassChance=1.;
                        Growth=Tuft.Height;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                        // Reuse only the remaining interval of the primary metre roll.
                        const double Prior=FMath::Max(OriginalChance*Site.Density,Chance);
                        if (Study && Roll>=Prior && Prior<1. && (Banks.Num() || Normal.Z<.971) && Normal.Z>.795 && Z>155. && Z<8300.)
                        {
                            const double ResidualRoll=(Roll-Prior)/(1.-Prior);
                            if (ResidualRoll<FMath::Min(.62,.32*GrassCover))
                            {
                                BankDistance=BankGap(100.*X,100.*Y);
                                const double Tilt=Normal.Size2D()/Normal.Z;
                                if (BankDistance>BT::Keep && (BankDistance<BT::Reach || Tilt>.25))
                                    if (const auto SiteData=Woodland->At(X,Y))
                                        Extra=BT::Try(Field,Digest,X,Y,Z*.01,Tilt,BankDistance,
                                            ResidualRoll,GrassCover,*SiteData,*Sample);
                            }
                        }
                        if (Extra.Width>0.)
                        {
                            ++Offered;
                            Chance=1.;
                            Growth=Extra.Height;
                        }
#endif
                    }
                }
            }
            if (Roll>=Chance*GrassChance) continue;
            const double Width=Part ? FMath::Clamp((Gap-3.)*(.005+.00148*Rand(3)),.10,.56) : .84+.62*Rand(3);
            const double Breadth=Part ? FMath::Max(.26+.17*Rand(6),Width*1.65) : Width*(.78+.4*Rand(6));
            const double Height=Growth*Habitat.Height*(Part ? .31+.32*Rand(4)+.18*Pocket : .74+.52*Rand(4));
            FRotator Rot(0.,Part ? Coast::StoneOutline::Yaw(Face) : 360.*Rand(5),0.);
            if (FollowGrassSlope)
            {
                // On sloping ground, match the grade along the face. Grow
                // upright across the narrow axis to keep tips off the rock.
                const FVector Axis=Rot.Vector();
                const FVector Up=Part ? (Normal-Axis*(Normal|Axis)).GetSafeNormal() : Normal;
                Rot=FRotationMatrix::MakeFromZX(Up,Axis).Rotator();
            }
            FVector TuftSize(Width,Breadth,Height);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Extra.Width>0.)
            {
                TuftSize.X*=Extra.Width;
                TuftSize.Y*=Extra.Width;
                TuftSize.Z=FMath::Min(TuftSize.Z,.69);
                // Conservative 3D bounds survive the stock tilt, subsequent
                // narrowing and vertical seating. Keep the full gust cap.
                const FVector Reach=GrassFitBox.Min.GetAbs().ComponentMax(GrassFitBox.Max.GetAbs())*TuftSize;
                const double R=.01*(Reach.Size()+44.);
                if (BankDistance<=BT::Keep+R || BT::Lane(X,Y,R) || !BT::RootFree(*Parents,*Woodland,X,Y,R))
                {
                    ++Held;
                    continue;
                }
            }
#endif
            Plants.Emplace(Rot,FVector(X*100.,Y*100.,Z-1.),TuftSize);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            const double FitStart=Stats ? FPlatformTime::Seconds() : 0.;
#endif
            const bool Fits=FitGrass(Plants.Last(),Part!=0);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Stats)
            {
                Stats->FitSeconds+=FPlatformTime::Seconds()-FitStart;
                ++Stats->Fits;
            }
#endif
            if (!Fits || (Part && Plants.Last().GetScale3D().X<.095))
            {
                Plants.Pop(EAllowShrinking::No);
                ++Removed;
                continue;
            }
            if (Part) ++Fringe;
            else if (Plants.Last().GetScale3D().X<Width) ++Trimmed;
            if (Marram)
            {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                const double SeatStart=Stats ? FPlatformTime::Seconds() : 0.;
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                BadSeat=false;
#endif
                Seat(Plants.Last());
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (BadSeat) { Plants.Pop(EAllowShrinking::No); continue; }
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (Stats)
                {
                    Stats->SeatSeconds+=FPlatformTime::Seconds()-SeatStart;
                    ++Stats->Seats;
                }
#endif
            }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Extra.Width>0.)
            {
                // Never renumber a stock patch or change its instance random.
                const auto Added=Plants.Pop(EAllowShrinking::No);
                if (Z-Added.GetLocation().Z<=1.+4.*Added.GetScale3D().Z)
                {
                    Margins.Add(Added);
                    Shoulders+=int32(Extra.Bank);
                }
            }
            if (FillGaps && Roll>=OriginalChance*GrassChance) ++Additional;
#endif
        }
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Study)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("MeadowAudit")))
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_BANKS tile=%d/%d snapshot=%016llx base=%d offers=%d held=%d shoulder=%d slope=%d"),
                Key.X,Key.Y,uint64(Parents->Snapshot()),Plants.Num(),Offered,Held,Shoulders,Margins.Num()-Shoulders);
        Plants.Append(Margins);
    }
    if (FillGaps && Additional && FParse::Param(FCommandLine::Get(),TEXT("MeadowAudit")))
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_GAP tile=%d/%d added=%d"),Key.X,Key.Y,Additional);
#endif
    if (Parents && GroundReads && FParse::Param(FCommandLine::Get(),TEXT("MeadowAudit")))
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_SWARD tile=%d/%d snapshot=%016llx sampled=%d kept=%d"),
               Key.X,Key.Y,uint64(Parents->Snapshot()),GroundReads,Plants.Num());
    if (AuditRoots && Marram && Plants.Num())
        UE_LOG(LogTemp,Display,TEXT("GENESIS_ROOTS tile=%d/%d kept=%d seated=%d narrowed=%d initial_cm=%.3f residual_cm=%.5f"),
               Key.X,Key.Y,Plants.Num(),Seated,Narrowed,Worst,Residual);
    if (AuditFit && (Removed || Trimmed || Fringe))
        UE_LOG(LogTemp,Display,TEXT("GENESIS_GRASS_FIT tile=%d/%d kept=%d trimmed=%d removed=%d fringe=%d placement_us=%.2f"),
               Key.X,Key.Y,Plants.Num(),Trimmed,Removed,Fringe,(FPlatformTime::Seconds()-Start)*1.e6);
}

// Read the final registered poses, including root sink, local grade and
// trimming. Bound this to one search per grazing bout and 16 patches.
void AIsland::BrowseMeadow(const FTransform& Rabbit,FMarramBite& Result) const
{
    Result=FMarramBite{};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool Witness=FParse::Param(FCommandLine::Get(),TEXT("RabbitBlade")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WildsAudit"));
    if (Witness)
    {
        const bool Available=Grass && !Grass->IsCompiling();
        UE_LOG(LogTemp,Display,TEXT("WILDS_MEADOW ready=%d hidden=%d land=%d grass=%s lods=%d triangles=%d,%d,%d tiles=%d"),
            int32(Ready),int32(IsHidden()),int32(Land!=nullptr),*GetPathNameSafe(Grass.Get()),
            Available ? Grass->GetNumLODs() : -1,Available ? Grass->GetNumTriangles(0) : -1,
            Available ? Grass->GetNumTriangles(1) : -1,Available ? Grass->GetNumTriangles(2) : -1,MeadowTiles.Num());
    }
#endif
    if (!Ready || IsHidden() || !Grass || !Land ||
        Grass->GetPathName()!=TEXT("/Game/UnwrittenLands/Environment/SM_Marram.SM_Marram")) return;
#if WITH_EDITOR
    if (Grass->IsCompiling()) return;
#endif
    if (Grass->GetNumLODs()!=3 || Grass->GetNumTriangles(0)!=1140) return;
    if (Grass->GetNumTriangles(1)!=570 || Grass->GetNumTriangles(2)!=285 ||
        Grass->GetNumVertices(0)!=1596 || Grass->GetNumVertices(1)!=1026 ||
        Grass->GetNumVertices(2)!=575) return;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (!Wilds::Browse::MatchCuts(*Grass)) return;
    // The separate geometry trace is only needed for offline verification.
    static bool Recorded=false;
    if (Witness && !Recorded && FParse::Param(FCommandLine::Get(),TEXT("RabbitSward")) &&
        Grass->HasValidRenderData(true))
    {
        const auto* Render=Grass->GetRenderData();
        if (!Render || Render->LODResources.Num()!=3 || Render->GetCurrentFirstLODIdx(0)!=0) return;
        Recorded=true;
        for (int32 L=0;L<3;++L)
        {
            const auto& Tier=Render->LODResources[L];
            const auto& Positions=Tier.VertexBuffers.PositionVertexBuffer;
            const auto& Colours=Tier.VertexBuffers.ColorVertexBuffer;
            const uint32 Count=Positions.GetNumVertices();
            if (!Positions.GetAllowCPUAccess() || !Positions.GetVertexData() ||
                !Tier.IndexBuffer.GetAllowCPUAccess() || Colours.GetNumVertices()!=Count ||
                !Colours.GetVertexData() || Count>3800 || Tier.Sections.Num()!=1) continue;
            const auto Indices=Tier.IndexBuffer.GetArrayView();
            if (Indices.Num()!=Grass->GetNumTriangles(L)*3) continue;
            UE_LOG(LogTemp,Display,TEXT("WILDS_SWARD lod=%d vertices=%u indices=%d"),L,Count,Indices.Num());
            for (uint32 I=0;I<Count;++I)
            {
                const auto P=Positions.VertexPosition(I);
                const auto C=Colours.VertexColor(I);
                UE_LOG(LogTemp,Display,TEXT("WILDS_BLADE_VERTEX lod=%d i=%u p=%.8f,%.8f,%.8f rgba=%d,%d,%d,%d"),
                    L,I,P.X,P.Y,P.Z,int32(C.R),int32(C.G),int32(C.B),int32(C.A));
            }
            for (int32 I=0;I<Indices.Num();I+=3)
                UE_LOG(LogTemp,Display,TEXT("WILDS_BLADE_TRI lod=%d i=%d v=%u,%u,%u"),
                    L,I/3,uint32(Indices[I]),uint32(Indices[I+1]),uint32(Indices[I+2]));
        }
    }
#endif
    const FVector Point=Rabbit.TransformPosition(Wilds::Browse::Jaw());
    const FVector Here=Land->GetComponentTransform().InverseTransformPosition(Point);
    const auto Low=StoneCell(Here.X-240.,Here.Y-240.);
    const auto High=StoneCell(Here.X+240.,Here.Y+240.);
    int32 Budget=16;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Compare the registered patch to the current muzzle without moving
    // an animal or relaxing the bite test. This is outside timing runs.
    if (Witness)
        UE_LOG(LogTemp,Display,TEXT("WILDS_FORAGE xy_cm=%.4f,%.4f mouth_cm=%.4f,%.4f,%.4f"),
            Rabbit.GetLocation().X,Rabbit.GetLocation().Y,Point.X,Point.Y,Point.Z);
#endif
    for (int32 X=Low.X;X<=High.X;++X)
    for (int32 Y=Low.Y;Y<=High.Y;++Y)
    {
        const auto* Found=MeadowTiles.Find(FIntPoint(X,Y));
        auto* Tile=Found ? Found->Get() : nullptr;
        if (!Tile || !Tile->IsRegistered() || !Tile->IsVisible() || Tile->bHiddenInGame ||
            Tile->GetStaticMesh()!=Grass.Get()) continue;
        for (int32 Item:Tile->GetInstancesOverlappingSphere(Point,12.f,true))
        {
            FTransform Plant;
            if (!Tile->GetInstanceTransform(Item,Plant,true) || !Plant.IsValid() ||
                FVector::DistSquared(Plant.GetLocation(),Point)>240.*240.) continue;
            if (!Budget) return;
            --Budget;
            Wilds::Browse::TryCuts(Result,Rabbit,*Tile,Item,Plant);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Witness)
            {
                const auto Local=[&](const FVector& P)
                {
                    return Rabbit.InverseTransformPosition(Plant.TransformPosition(P));
                };
                const FVector O=Local(FVector::ZeroVector);
                const FVector U=Local(FVector::ForwardVector)-O;
                const FVector V=Local(FVector::RightVector)-O;
                const FVector W=Local(FVector::UpVector)-O;
                UE_LOG(LogTemp,Display,TEXT("WILDS_FORAGE_PATCH tile=%d,%d item=%d o=%.8f,%.8f,%.8f u=%.9f,%.9f,%.9f v=%.9f,%.9f,%.9f w=%.9f,%.9f,%.9f"),
                    X,Y,Item,O.X,O.Y,O.Z,U.X,U.Y,U.Z,V.X,V.Y,V.Z,W.X,W.Y,W.Z);
            }
#endif
        }
    }
}

void AIsland::ClearLanternCoverTiles()
{
    TArray<FIntPoint> Keys;
    LanternCoverTiles.GetKeys(Keys);
    for(const auto& Key:Keys)RetireLanternCoverTile(Key);
}

void AIsland::RetireLanternCoverTile(FIntPoint Key)
{
    if(auto* Parts=LanternCoverTiles.Find(Key))
    {
        int32 ReliefRemoved=0;
        for(const auto& Part:*Parts)
            if(auto* Old=Part.Get())
            {
                if(Old->ComponentHasTag(TEXT("LanternFloorRelief")))++ReliefRemoved;
                Generated.RemoveSingleSwap(Old);
                Old->DestroyComponent();
            }
        const int32 Removed=Parts->Num()-ReliefRemoved;
        LanternCoverTiles.Remove(Key);
        if(FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke")))
        {
            if(Removed)UE_LOG(LogTemp,Display,TEXT("LANTERN_COVER_RETIRE tile=%d,%d batches=%d remaining=%d"),Key.X,Key.Y,Removed,int32(LanternCoverTiles.Contains(Key)));
            if(ReliefRemoved)UE_LOG(LogTemp,Display,TEXT("LANTERN_RELIEF_RETIRE tile=%d,%d batches=%d remaining=%d"),Key.X,Key.Y,ReliefRemoved,int32(LanternCoverTiles.Contains(Key)));
        }
    }
}

void AIsland::AddLanternCoverTile(FIntPoint Key,const TArray<FTransform>& CanonicalPlants)
{
    using namespace Verdant::Lantern;
    namespace R=Rules;
    namespace E=Ecology;
    namespace BT=Living::BankTuft;
    // Retain the existing candidate admission, not another hidden switch.
    // Once this destination's private candidate is qualified, the same owner
    // route should be promoted atomically with its required licensed assets.
    if(!LanternComparison || !AspenTrialRequested() ||
       !FParse::Param(FCommandLine::Get(),TEXT("LanternLivingGroundTrial")) ||
       !FParse::Param(FCommandLine::Get(),TEXT("LanternCoverageRefinement"))) return;
    const auto* Terrain=ReadyValley();
    const auto* Trees=ReadyCanopy();
    if(!Terrain || !Trees || !Surface || !Land || LanternCoverTiles.Contains(Key)) return;
    static_assert(TileMetres==R::CoverTileSide);
    if(LanternCoverTiles.Num()>=int32(E::ResidentTileLimit) || (!CanonicalPlants.IsEmpty() && !GrassFitBox.IsValid))
    {
        UE_LOG(LogTemp,Warning,TEXT("LANTERN_COVER_GAP tile=%d,%d reason=resident_or_canonical_bounds"),Key.X,Key.Y);
        return;
    }
    struct FCell { uint64 Seed; int U,V; };
    TArray<FCell,TInlineAllocator<TileMetres*TileMetres>> Offers;
    const auto Frame=Land->GetComponentTransform();
    const auto Habitat=[&](double PX,double PY,E::Site& H,double& Z)
    {
        const auto Site=Terrain->At(PX,PY);
        const auto Floor=Trees->At(*Terrain,PX,PY);
        if(!Site || !Floor || Site->ElevationM<1.5)return false;
        const double Coarse=FMath::Clamp(.5+.93*Terrain->Field.Noise(PX,PY,8.2,31921),0.,1.);
        const double Fine=FMath::Clamp(.5+.93*Terrain->Field.Noise(PX,PY,2.9,31877),0.,1.);
        H={Site->Moisture,Site->Exposure,Site->Bedrock,Site->SlopeRad,
           Site->ChannelM,Site->WaterM,Floor->Shade,E::Pocket(Coarse,Fine),
           Floor->Regrowth,Floor->Moss,Floor->Duff,Floor->Leaves,Floor->Needles,Floor->Disturbance};
        Z=Site->ElevationM;
        return E::Safe(H);
    };
    namespace FR=FloorRelief;
    TArray<FCell,TInlineAllocator<TileMetres*TileMetres>> ReliefOffers;
    unsigned CoreOffers=0;
    for(int Y=0;Y<TileMetres;++Y)for(int X=0;X<TileMetres;++X)
    {
        const int U=Key.X*TileMetres+X,V=Key.Y*TileMetres+Y;
        const uint64 Seed=R::CoverKey(U,V,uint32(Recipe.Seed));
        E::Site H{};double Z=0.;
        if(!Habitat(U+.5,V+.5,H,Z))continue;
        if(R::Unit(Seed^0x871eull)<FR::Chance(H))ReliefOffers.Add({R::Mix(Seed^0x83d9ull),U,V});
        if(R::Unit(Seed^0xa1full)>=E::Chance(H))continue;
        Offers.Add({Seed,U,V});
        if(E::Core(H))++CoreOffers;
    }
    const bool PreferredCore=E::PreferCore(CoreOffers,unsigned(Offers.Num()));
    Offers.Sort([](const FCell& A,const FCell& B){return A.Seed<B.Seed;});
    ReliefOffers.Sort([](const FCell& A,const FCell& B){return A.Seed<B.Seed;});

    // Canonical plants can have an offset authored pivot. Preserve their exact
    // ownership/poses and query the actual heel, not a guessed actor origin.
    // A tiny bounded spatial index avoids scanning every plant for every retry.
    TMap<FIntPoint,TArray<FVector,TInlineAllocator<4>>> CanonicalHeels;
    if(!CanonicalPlants.IsEmpty())
    {
        const FVector Heel(GrassFitBox.GetCenter().X,GrassFitBox.GetCenter().Y,GrassFitBox.Min.Z);
        for(const auto& Plant:CanonicalPlants)
        {
            const FVector Root=Plant.TransformPosition(Heel);
            if(Root.ContainsNaN())
            {
                UE_LOG(LogTemp,Warning,TEXT("LANTERN_COVER_GAP tile=%d,%d reason=invalid_canonical_heel"),Key.X,Key.Y);return;
            }
            CanonicalHeels.FindOrAdd(FIntPoint(FMath::FloorToInt(Root.X*.01),FMath::FloorToInt(Root.Y*.01))).Add(Root);
        }
    }
    TArray<FTransform> Poses[E::BatchLimit];
    UStaticMesh* Meshes[E::BatchLimit]={};
    E::Role Roles[E::BatchLimit]={E::Role::Grass,E::Role::Grass,E::Role::Fern,E::Role::Fern,E::Role::Bloom,E::Role::Moss};
    TMap<FIntPoint,FVector> LiveHeels;
    int32 Accepted=0,Missing=0,RootOrLane=0,RockOrGrass=0,GroundRejected=0,Attempts=0,RetryAccepted=0;
    int32 TryRoots=0,TryRock=0,TryGround=0,CoreAccepted=0,FringeAccepted=0;
    const uint64 TileSeed=R::CoverKey(Key.X,Key.Y,uint32(Recipe.Seed));
    for(const auto& Offer:Offers)
    {
        if(Accepted>=int32(R::CoverTileBudget))break;
        // One root maximum per metre cell. Alternatives preserve the exact
        // rigid trunk/lane/stone exclusions rather than accepting intersection.
        enum class Reject:uint8 {Root,Rock,Ground};
        Reject LastReject=Reject::Ground;
        bool Placed=false;
        for(unsigned Attempt=0;Attempt<E::SamplesPerCell;++Attempt)
        {
            ++Attempts;
            const auto Offset=E::RootSample(Offer.Seed,Attempt);
            const double X=Offer.U+Offset.X,Y=Offer.V+Offset.Y;
            E::Site H{};double Z=0.;
            if(!Habitat(X,Y,H,Z) || R::Unit(Offer.Seed^0xa1full)>=E::Chance(H))
            {LastReject=Reject::Ground;++TryGround;continue;}
            const uint64 Seed=R::Mix(Offer.Seed+uint64(Attempt)*0x9e3779b97f4a7c15ull);
            const auto CoverSpeciesRole=E::Species(H,R::Unit(Seed^0xd351ull));
            const auto Variant=E::Variant(CoverSpeciesRole,unsigned(Offers.Num()),PreferredCore,E::Core(H));
            const unsigned Slot=E::Batch(CoverSpeciesRole,Variant);
            const auto KindOf=CoverSpeciesRole==E::Role::Grass?Kind::Grass:CoverSpeciesRole==E::Role::Fern?Kind::Fern:
                              CoverSpeciesRole==E::Role::Bloom?Kind::Flower:Kind::Moss;
            if(!Meshes[Slot])Meshes[Slot]=CoverVariant(KindOf,TileSeed^uint64(0x823+unsigned(CoverSpeciesRole)),Variant,PreferredCore);
            auto* Mesh=Meshes[Slot];
            if(!Mesh || Mesh->IsCompiling() || !Mesh->HasValidRenderData(true))
            {++Missing;break;}
            const FBox Bounds=Mesh->GetBoundingBox();
            if(!Bounds.IsValid || Bounds.GetSize().GetMin()<=1.)
            {++Missing;break;}
            const FVector Dim=Bounds.GetSize();
            const bool CoreVariant=E::VariantCore(CoverSpeciesRole,Variant,PreferredCore);
            const double Size=E::Scale(CoverSpeciesRole,Dim.X,Dim.Y,Dim.Z,Seed^0x67eull,H.Pocket,CoreVariant);
            const double Radius=E::ClearanceM(CoverSpeciesRole,Dim.X,Dim.Y,Dim.Z,Size);
            if(!(Size>0.) || Radius>BT::RadiusLimit || BT::Lane(X,Y,Radius) || !BT::RootFree(*Trees,*Terrain,X,Y,Radius))
            {LastReject=Reject::Root;++TryRoots;continue;}
            const FVector Local(100.*X,100.*Y,100.*Z);
            bool Blocked=false;
            // The same fitted stone and river-bank outlines used previously.
            const double Reach=StoneRadius+100.*Radius;
            const auto Lo=StoneCell(Local.X-Reach,Local.Y-Reach),Hi=StoneCell(Local.X+Reach,Local.Y+Reach);
            for(int32 J=Lo.Y;!Blocked && J<=Hi.Y;++J)for(int32 I=Lo.X;!Blocked && I<=Hi.X;++I)
                if(const auto* Shapes=StoneTiles.Find(FIntPoint(I,J)))
                    for(const auto& Shape:*Shapes)
                        if(Shape.EdgeGap(Local.X,Local.Y)<Radius*100.){Blocked=true;break;}
            if(!Blocked)
            {
                // Leaves can interweave but distinct roots must not overlap.
                // This does not alter the physical canonical Meadow or forage.
                const double Gap=E::CanonicalHeelGapCm(CoverSpeciesRole);
                for(int J=Offer.V-1;!Blocked && J<=Offer.V+1;++J)for(int I=Offer.U-1;!Blocked && I<=Offer.U+1;++I)
                    if(const auto* Roots=CanonicalHeels.Find(FIntPoint(I,J)))
                        for(const auto& Root:*Roots)
                            if(FVector::DistSquared2D(Root,Local)<Gap*Gap){Blocked=true;break;}
            }
            if(Blocked){LastReject=Reject::Rock;++TryRock;continue;}
            const FVector World=Frame.TransformPosition(Local);
            FHitResult Hit;
            if(!Surface->LineTraceComponent(Hit,World+FVector(0,0,450.),World-FVector(0,0,450.),FCollisionQueryParams::DefaultQueryParam) ||
               !Hit.ImpactNormal.IsNormalized() || Hit.ImpactNormal.Z<.89)
            {LastReject=Reject::Ground;++TryGround;continue;}
            const double Ang=6.283185307179586*R::Unit(Seed^0x81ull);
            const FVector Normal=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal();
            const auto Rot=FRotationMatrix::MakeFromZX(Normal,FVector(FMath::Cos(Ang),FMath::Sin(Ang),0.)).ToQuat();
            FTransform Pose(Rot,Frame.InverseTransformPosition(Hit.ImpactPoint-FVector(0,0,1.)),FVector(Size));
            Pose.AddToTranslation(-Pose.TransformVector(FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z)));
            if(!Pose.IsValid()){LastReject=Reject::Ground;++TryGround;continue;}
            Poses[Slot].Add(Pose);LiveHeels.Add(FIntPoint(Offer.U,Offer.V),Local);++Accepted;RetryAccepted+=Attempt>0?1:0;
            if(CoverSpeciesRole==E::Role::Grass||CoverSpeciesRole==E::Role::Fern)
            {if(CoreVariant)++CoreAccepted;else ++FringeAccepted;}
            Placed=true;break;
        }
        if(Missing)break;
        if(!Placed)
        {
            if(LastReject==Reject::Root)++RootOrLane;
            else if(LastReject==Reject::Rock)++RockOrGrass;
            else ++GroundRejected;
        }
    }
    if(Missing)
    {
        UE_LOG(LogTemp,Warning,TEXT("LANTERN_COVER_GAP tile=%d,%d missing_source=%d"),Key.X,Key.Y,Missing);
        return;
    }
    TArray<TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Parts;
    for(unsigned Slot=0;Slot<E::BatchLimit;++Slot)
    {
        if(Poses[Slot].IsEmpty())continue;
        const bool Alive=E::Living(Roles[Slot]);
        const unsigned Variant=Slot<4?Slot%2:0;
        auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Batch);Parts.Add(Batch);
        Batch->SetupAttachment(Land);
        Batch->ComponentTags.Add(TEXT("LanternVisual"));
        if(Alive)Batch->ComponentTags.Add(TEXT("GroundContactRooted"));
        else Batch->ComponentTags.Add(TEXT("LanternMossDetail"));
        Batch->ComponentTags.Add(TEXT("LanternStreamCover"));
        ConfigureStaticRendering(*Batch,Meshes[Slot]);Batch->SetStaticMesh(Meshes[Slot]);
        const bool Valid=BindStaticSourceMaterials(*Batch) && LivingGroundWind(*Batch)==Alive;
        if(Valid)
        {
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCanEverAffectNavigation(false);
            Batch->SetGenerateOverlapEvents(false);Batch->SetCastShadow(true);
            Batch->SetEvaluateWorldPositionOffset(Alive);Batch->SetBoundsScale(Alive?1.55f:1.1f);
            const int32 End=FMath::Min(Alive?4800:2600,int32(FMath::Clamp(MeadowRange,20.f,62.f)*100.));
            Batch->SetCullDistances(End*4/5,End);Batch->SetWorldPositionOffsetDisableDistance(End);
            Batch->InstancingRandomSeed=int32(R::Mix(TileSeed^Slot)&0x7ffffffeull)+1;
            Batch->AddInstances(Poses[Slot],false,false,false);Batch->RegisterComponent();
        }
        bool Registered=Valid && Batch->IsRegistered() && Batch->GetInstanceCount()==Poses[Slot].Num() &&
            Batch->GetCollisionEnabled()==ECollisionEnabled::NoCollision && Batch->bEvaluateWorldPositionOffset==Alive &&
            Batch->ComponentHasTag(TEXT("GroundContactRooted"))==Alive && StaticSourceMaterialsMatch(*Batch);
        uint32 Signature=0;
        for(int32 I=0;Registered && I<Poses[Slot].Num();++I)
        {
            FTransform Actual;
            Registered=Batch->GetInstanceTransform(I,Actual,false) && Actual.Equals(Poses[Slot][I],.005);
            if(Registered)
            {
                const FMatrix44f Matrix(Actual.ToMatrixWithScale());
                Signature=FCrc::MemCrc32(&Matrix,sizeof(Matrix),Signature);
            }
        }
        if(!Registered)
        {
            UE_LOG(LogTemp,Warning,TEXT("LANTERN_COVER_GAP tile=%d,%d role=%u variant=%u"),Key.X,Key.Y,unsigned(Roles[Slot]),Variant);
            LanternCoverTiles.Add(Key,MoveTemp(Parts));RetireLanternCoverTile(Key);return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke")))
            UE_LOG(LogTemp,Display,TEXT("LANTERN_COVER_BATCH tile=%d,%d role=%u variant=%u source=%s material=%s count=%d pose=%08x collision=%d rooted=%d"),
                Key.X,Key.Y,unsigned(Roles[Slot]),Variant,*Meshes[Slot]->GetPathName(),*GetPathNameSafe(Batch->GetMaterial(0)),Poses[Slot].Num(),Signature,
                int32(Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision),int32(Batch->bEvaluateWorldPositionOffset && LivingGroundWind(*Batch)));
    }
    // Independent low-profile 3D scan layer. A second salt/stratum fills the
    // sheltered ground between living plants without changing physical IDs.
    TArray<FTransform> ReliefPoses[FR::Roles];
    UStaticMesh* ReliefMeshes[FR::Roles]={};
    TMap<FIntPoint,FVector> ReliefHeels;
    unsigned ReliefAccepted=0;
    for(const auto& O:ReliefOffers)
    {
        if(ReliefAccepted>=FR::TileBudget)break;
        const auto Offset=E::RootSample(O.Seed,1);
        const double X=O.U+Offset.X,Y=O.V+Offset.Y;
        E::Site H{};double Z=0.;
        if(!Habitat(X,Y,H,Z)||FR::Chance(H)<=0.)continue;
        const auto Art=FR::Species(H,R::Unit(O.Seed^0xf646ull));
        const unsigned Index=unsigned(Art);
        if(ReliefPoses[Index].Num()>=int32(FR::Limit(Art)))continue;
        const bool ReliefLiving=FR::Living(Art);
        const Kind ArtKind=Art==FR::Kind::Fern?Kind::Fern:Art==FR::Kind::Moss?Kind::Moss:
                           Art==FR::Kind::Stone?Kind::Stone:Art==FR::Kind::Root?Kind::Roots:Kind::Log;
        if(!ReliefMeshes[Index])ReliefMeshes[Index]=ReliefLiving?CoverVariant(ArtKind,TileSeed^0x671bull,0,true):Static(ArtKind,TileSeed^uint64(0xab00u+Index));
        auto* Mesh=ReliefMeshes[Index];
        if(!Mesh||Mesh->IsCompiling()||!Mesh->HasValidRenderData(true))
        {++Missing;break;}
        const FBox Bounds=Mesh->GetBoundingBox();
        if(!Bounds.IsValid){++Missing;break;}
        const FVector Dim=Bounds.GetSize();
        const double Size=FR::Scale(Art,Dim.X,Dim.Y,Dim.Z,O.Seed);
        const double ReliefRadius=FR::Radius(Art,Dim.X,Dim.Y,Dim.Z,Size);
        if(!(Size>0.)||ReliefRadius>BT::RadiusLimit||BT::Lane(X,Y,ReliefRadius)||!BT::RootFree(*Trees,*Terrain,X,Y,ReliefRadius))continue;
        const FVector Local(100.*X,100.*Y,100.*Z);
        bool Blocked=false;
        const double Reach=StoneRadius+100.*ReliefRadius;
        const auto Lo=StoneCell(Local.X-Reach,Local.Y-Reach),Hi=StoneCell(Local.X+Reach,Local.Y+Reach);
        for(int J=Lo.Y;!Blocked&&J<=Hi.Y;++J)for(int I=Lo.X;!Blocked&&I<=Hi.X;++I)
            if(const auto* Shapes=StoneTiles.Find(FIntPoint(I,J)))
                for(const auto& Shape:*Shapes)if(Shape.EdgeGap(Local.X,Local.Y)<100.*ReliefRadius){Blocked=true;break;}
        for(int J=O.V-1;!Blocked&&J<=O.V+1;++J)for(int I=O.U-1;!Blocked&&I<=O.U+1;++I)
        {
            const FIntPoint Cell(I,J);
            const double Gap=ReliefLiving?35.:24.;
            if(const auto* Heels=CanonicalHeels.Find(Cell))
                for(const auto& Heel:*Heels)if(FVector::DistSquared2D(Heel,Local)<Gap*Gap){Blocked=true;break;}
            if(const auto* Heel=LiveHeels.Find(Cell))if(FVector::DistSquared2D(*Heel,Local)<Gap*Gap)Blocked=true;
            if(const auto* Heel=ReliefHeels.Find(Cell))if(FVector::DistSquared2D(*Heel,Local)<Gap*Gap)Blocked=true;
        }
        if(Blocked)continue;
        const FVector World=Frame.TransformPosition(Local);
        FHitResult Hit;
        if(!Surface->LineTraceComponent(Hit,World+FVector(0,0,450.),World-FVector(0,0,450.),FCollisionQueryParams::DefaultQueryParam)||
           !Hit.ImpactNormal.IsNormalized()||Hit.ImpactNormal.Z<.94)continue;
        const double Angle=6.283185307179586*R::Unit(O.Seed^0xf281ull);
        const FVector Normal=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal();
        const auto Rot=FRotationMatrix::MakeFromZX(Normal,FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)).ToQuat();
        // Small rigid debris must hug actual terrain, not hang off a planar
        // tangent on uneven slopes. Check four footprint corners as well.
        if(!ReliefLiving)
        {
            for(int SX:{-1,1})for(int SY:{-1,1})
            {
                const FVector Delta=Rot.RotateVector(FVector(.43*Dim.X*Size*SX,.43*Dim.Y*Size*SY,0.));
                const FVector Probe=Hit.ImpactPoint+Frame.TransformVectorNoScale(Delta);
                FHitResult Seat;
                if(!Surface->LineTraceComponent(Seat,Probe+FVector(0,0,40.),Probe-FVector(0,0,40.),FCollisionQueryParams::DefaultQueryParam)||
                   FMath::Abs(Seat.ImpactPoint.Z-Probe.Z)>FR::SeatToleranceCm){Blocked=true;}
            }
        }
        if(Blocked)continue;
        const double Burial=ReliefLiving?1.:FMath::Min(2.,Dim.Z*Size*.15);
        FTransform Pose(Rot,Frame.InverseTransformPosition(Hit.ImpactPoint-FVector(0,0,Burial)),FVector(Size));
        Pose.AddToTranslation(-Pose.TransformVector(FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z)));
        if(!Pose.IsValid())continue;
        ReliefPoses[Index].Add(Pose);ReliefHeels.Add(FIntPoint(O.U,O.V),Local);++ReliefAccepted;
    }
    if(Missing)
    {UE_LOG(LogTemp,Warning,TEXT("LANTERN_RELIEF_GAP tile=%d,%d missing_source=%d"),Key.X,Key.Y,Missing);LanternCoverTiles.Add(Key,MoveTemp(Parts));RetireLanternCoverTile(Key);return;}
    for(unsigned Index=0;Index<FR::Roles;++Index)
    {
        if(ReliefPoses[Index].IsEmpty())continue;
        const bool Rooted=FR::Living(FR::Kind(Index));
        auto* ReliefBatch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(ReliefBatch);Parts.Add(ReliefBatch);ReliefBatch->SetupAttachment(Land);
        ReliefBatch->ComponentTags.Add(TEXT("LanternVisual"));ReliefBatch->ComponentTags.Add(TEXT("LanternFloorRelief"));
        if(Rooted)ReliefBatch->ComponentTags.Add(TEXT("GroundContactRooted"));
        ConfigureStaticRendering(*ReliefBatch,ReliefMeshes[Index]);ReliefBatch->SetStaticMesh(ReliefMeshes[Index]);
        const bool Valid=BindStaticSourceMaterials(*ReliefBatch)&&LivingGroundWind(*ReliefBatch)==Rooted;
        if(Valid)
        {
            ReliefBatch->SetCollisionEnabled(ECollisionEnabled::NoCollision);ReliefBatch->SetCanEverAffectNavigation(false);
            ReliefBatch->SetGenerateOverlapEvents(false);ReliefBatch->SetCastShadow(true);ReliefBatch->SetEvaluateWorldPositionOffset(Rooted);
            ReliefBatch->SetBoundsScale(Rooted?1.55f:1.1f);
            const int32 End=Rooted?4200:2400;
            ReliefBatch->SetCullDistances(End*4/5,End);ReliefBatch->SetWorldPositionOffsetDisableDistance(End);
            ReliefBatch->InstancingRandomSeed=int32(R::Mix(TileSeed^uint64(Index+0xdb00u))&0x7ffffffeull)+1;
            ReliefBatch->AddInstances(ReliefPoses[Index],false,false,false);ReliefBatch->RegisterComponent();
        }
        bool Registered=Valid&&ReliefBatch->IsRegistered()&&ReliefBatch->GetInstanceCount()==ReliefPoses[Index].Num()&&
            ReliefBatch->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&ReliefBatch->bEvaluateWorldPositionOffset==Rooted&&StaticSourceMaterialsMatch(*ReliefBatch);
        uint32 Signature=0;
        for(int I=0;Registered&&I<ReliefPoses[Index].Num();++I)
        {
            FTransform Actual;
            Registered=ReliefBatch->GetInstanceTransform(I,Actual,false)&&Actual.Equals(ReliefPoses[Index][I],.005);
            if(Registered){const FMatrix44f Matrix(Actual.ToMatrixWithScale());Signature=FCrc::MemCrc32(&Matrix,sizeof(Matrix),Signature);}
        }
        if(!Registered){UE_LOG(LogTemp,Warning,TEXT("LANTERN_RELIEF_GAP tile=%d,%d role=%u"),Key.X,Key.Y,Index);LanternCoverTiles.Add(Key,MoveTemp(Parts));RetireLanternCoverTile(Key);return;}
        if(FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke")))
            UE_LOG(LogTemp,Display,TEXT("LANTERN_RELIEF_BATCH tile=%d,%d role=%u source=%s material=%s count=%d pose=%08x collision=0 rooted=%d"),Key.X,Key.Y,Index,*ReliefMeshes[Index]->GetPathName(),*GetPathNameSafe(ReliefBatch->GetMaterial(0)),ReliefPoses[Index].Num(),Signature,int32(Rooted));
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke")))
        UE_LOG(LogTemp,Display,TEXT("LANTERN_RELIEF_TILE tile=%d,%d offers=%d added=%u budget=%u"),Key.X,Key.Y,ReliefOffers.Num(),ReliefAccepted,FR::TileBudget);
    if(!Parts.IsEmpty())LanternCoverTiles.Add(Key,MoveTemp(Parts));
    if(FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke")))
        UE_LOG(LogTemp,Display,TEXT("LANTERN_COVER_TILE tile=%d,%d canonical=%d offers=%d added=%d budget=%u root_or_lane=%d rock_or_grass=%d ground_rejected=%d attempts=%d retry_added=%d root_attempts=%d rock_attempts=%d ground_attempts=%d core_offers=%u dominant_core=%d core_accepted=%d fringe_accepted=%d"),
            Key.X,Key.Y,CanonicalPlants.Num(),Offers.Num(),Accepted,R::CoverTileBudget,RootOrLane,RockOrGrass,GroundRejected,
            Attempts,RetryAccepted,TryRoots,TryRock,TryGround,CoreOffers,int32(PreferredCore),CoreAccepted,FringeAccepted);
}

void AIsland::AddMeadowTile(const FProcMeshSection& Grid,FIntPoint Key)
{
    // Remember water and bare tiles too, until they leave the active area.
    auto& Handle=MeadowTiles.Add(Key);
    TArray<FTransform> Plants;
    if (!MeadowResidency || !MeadowResidency->Take(Key,Plants)) PlaceMeadow(Grid,Key,Plants);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    auto* Work=Unwritten::Perception::FTurnScope::Get();
    if (Work)
    {
        const double PlacedAt=FPlatformTime::Seconds();
        Work->Placed(PlacedAt,Key.X,Key.Y,uint32(Plants.Num()),uint32(Plants.Max()),
                     Plants.GetAllocatedSize(),uint32(sizeof(FTransform)));
        if (Plants.IsEmpty()) Unwritten::Perception::FTurnScope::Observe(Plants,0);
    }
#endif
    AddLanternCoverTile(Key,Plants);
    if (Plants.IsEmpty()) return;
    if (IsWildwood() && FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke")))
        UE_LOG(LogTemp,Display,TEXT("LANTERN_MEADOW_CANONICAL tile=%d,%d count=%d"),Key.X,Key.Y,Plants.Num());
    auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
    Generated.Add(Batch);
    Handle=Batch;
    Batch->SetupAttachment(Land);
    UStaticMesh* DisplayGrass=Grass.Get();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (MeadowStudyGrass) DisplayGrass=MeadowStudyGrass.Get();
#endif
    UStaticMesh* LanternGrass=LanternComparison ? Verdant::Lantern::Static(Verdant::Lantern::Kind::Grass,(uint64(uint32(Key.X))<<32)^uint32(Key.Y)) : nullptr;
    if (LanternGrass) Verdant::Lantern::ConfigureStaticRendering(*Batch,LanternGrass);
    Batch->SetStaticMesh(LanternGrass ? LanternGrass : DisplayGrass);
    // Streamed meadow batches were bypassing the same reviewed material
    // mapping used by the near-ground/underwood paths. Bind before the
    // primitive can enter rendering, so every grass tile uses the real
    // persisted opaque derivative rather than the original translucent slot.
    if (LanternGrass && !Verdant::Lantern::BindStaticSourceMaterials(*Batch))
    {
        UE_LOG(LogTemp,Warning,TEXT("LANTERN_GAP meadow_material tile=%d,%d mesh=%s"),Key.X,Key.Y,*LanternGrass->GetPathName());
        LanternGrass=nullptr;
        Batch->SetStaticMesh(DisplayGrass);
        Batch->SetMaterial(0,nullptr);
        Batch->SetForceDisableNanite(false);
    }
    Batch->SetLODDistanceScale(MeadowLODScale(Grass.Get()));
    if (!LanternGrass)
    {
        if (MeadowWind) Batch->SetMaterial(0,MeadowWind);
        else if (GrassOverride) Batch->SetMaterial(0,GrassOverride);
        if (LanternComparison) UE_LOG(LogTemp,Warning,TEXT("LANTERN_GAP meadow tile=%d,%d count=%d"),Key.X,Key.Y,Plants.Num());
    }
    Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Batch->SetCanEverAffectNavigation(false);
    Batch->SetCastShadow(LanternGrass!=nullptr); // reference grass casts real near-ground shadows
    Batch->SetEvaluateWorldPositionOffset(true);
    Batch->SetWorldPositionOffsetDisableDistance(0);
    Batch->SetBoundsScale(1.55f);
    Batch->InstancingRandomSeed=int32(Coast::Unit(uint32(Recipe.Seed),Key.X,Key.Y,133)*2147483646.)+1;
    const int32 End=int32(FMath::Clamp(MeadowRange,20.f,62.f)*100.);
    Batch->SetCullDistances(End*4/5,End);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Work) Work->Clock.Registering(FPlatformTime::Seconds());
#endif
    Batch->RegisterComponent();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Work) Work->Clock.Registered(FPlatformTime::Seconds());
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Work) Unwritten::Perception::FTurnScope::Observe(Plants,Batch->InstancingRandomSeed);
#endif
    const TArray<FTransform>* Display=&Plants;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Evaluate on admission, including cache hits. Keep the cached source
    // and the pose that passed stone and terrain fit completely unchanged.
    TArray<FTransform> Shorter;
    const bool ShadeStudy=IsWildwood() && GetNetMode()==NM_Standalone &&
        Verdant::Wildwood::YoungForest() && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandShortGrass")) &&
        Verdant::Wildwood::ReviewLayer(TEXT("WoodlandShade")) && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandSample")) &&
        DisplayGrass==Grass.Get() && GrassOverride && MeadowWind &&
        Grass->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/SM_Marram.SM_Marram") &&
        GrassOverride->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/M_StoneGrass.M_StoneGrass");
    if (ShadeStudy)
    {
        const auto* Trees=ReadyCanopy();
        const auto* Terrain=ReadyValley();
        const double Started=FPlatformTime::Seconds();
        int32 Changed=0;
        double Peak=0.;
        bool Valid=Trees && Terrain;
        const FVector Heel(0.,0.,-6.);
        for (int32 I=0;Valid && I<Plants.Num();++I)
        {
            const auto& Original=Plants[I];
            const auto P=Original.GetLocation();
            const auto Floor=Trees->At(*Terrain,.01*P.X,.01*P.Y);
            if (!Floor) { Valid=false; break; }
            FVector Size=Original.GetScale3D();
            const double Scale=Verdant::Wildwood::ForestBladeScale(*Floor,Size.Z);
            if (Scale>=1.) continue;
            if (!Changed) Shorter=Plants;
            ++Changed;
            auto& Shoot=Shorter[I];
            const FVector Anchor=Original.TransformPosition(Heel);
            Size.Z*=Scale;
            Shoot.SetScale3D(Size);
            Shoot.SetLocation(Anchor-Shoot.TransformVector(Heel));
            Peak=FMath::Max(Peak,FVector::Dist(Anchor,Shoot.TransformPosition(Heel)));
            Valid=!Shoot.ContainsNaN() && Peak<.00001;
        }
        if (Valid && Changed) Display=&Shorter;
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_SHORT tile=%d,%d n=%d shorter=%d heel_cm=%.8f valid=%d work_ms=%.4f"),
            Key.X,Key.Y,Plants.Num(),Changed,Peak,int(Valid),(FPlatformTime::Seconds()-Started)*1000.);
    }
#endif
    TArray<FTransform> LanternPoses;
    if (LanternGrass)
    {
        LanternPoses.Reserve(Display->Num());
        for (const auto& Pose:*Display) LanternPoses.Add(Verdant::Lantern::Fit(Pose,DisplayGrass->GetBoundingBox(),LanternGrass->GetBoundingBox(),false));
        Display=&LanternPoses;
        if (FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke")))
        {
            const auto* Material=Batch->GetMaterial(0);
            const bool Correct=Batch->IsRegistered() && Batch->GetStaticMesh()==LanternGrass &&
                Verdant::Lantern::StaticSourceMaterialsMatch(*Batch);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_MEADOW_MATERIAL tile=%d,%d mesh=%s correct=%d material=%s actual_blend=%d two_sided=%d"),
                Key.X,Key.Y,*LanternGrass->GetPathName(),int32(Correct),*GetPathNameSafe(Material),Material?int32(Material->GetBlendMode()):-1,int32(Material && Material->IsTwoSided()));
            UE_LOG(LogTemp,Display,TEXT("LANTERN_MEADOW tile=%d,%d mesh=%s count=%d"),Key.X,Key.Y,*LanternGrass->GetPathName(),Display->Num());
        }
    }
    Batch->AddInstances(*Display,false,false,false);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Hash the transforms actually returned by the component, including cached
    // tiles. Keep this diagnostic out of cost trials and the residency store.
    if (MeadowWind && IsWildwood() && Verdant::Wildwood::ReviewLayer(TEXT("GrassProof")))
    {
        const int32 Count=Batch->GetInstanceCount();
        bool Match=Batch->IsRegistered() && Batch->GetStaticMesh()==DisplayGrass &&
            Batch->GetMaterial(0)==MeadowWind.Get() && Count==Plants.Num();
        uint32 Signature=0;
        for (int32 I=0;Match && I<Count;++I)
        {
            FTransform Mounted;
            Match=Batch->GetInstanceTransform(I,Mounted,false) && !Mounted.ContainsNaN();
            if (Match && ShadeStudy)
            {
                // Include the outer corners of the full root plane after
                // the instance buffer has converted the matrix to floats.
                for (double X:{-75.,75.}) for (double Y:{-75.,75.})
                {
                    const FVector Foot(X,Y,-6.);
                    if (!Plants[I].TransformPosition(Foot).Equals(Mounted.TransformPosition(Foot),.01))
                        Match=false;
                }
            }
            if (!Match) break;
            const FMatrix44f Matrix(Mounted.ToMatrixWithScale());
            Signature=FCrc::MemCrc32(&Matrix,sizeof(Matrix),Signature);
        }
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_GRASS tile=%d,%d base=%s display=%s lod=%.2f installed=%d n=%d poses=%08x"),
            Key.X,Key.Y,*GetNameSafe(Grass.Get()),*GetNameSafe(Batch->GetStaticMesh()),MeadowLODScale(Grass.Get()),
            int(Match),Count,Signature);
    }
#endif
    if (MeadowResidency) MeadowResidency->Remember(Key,MoveTemp(Plants));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Work)
    {
        const double SubmittedAt=FPlatformTime::Seconds();
        const auto& Instances=Batch->PerInstanceSMData;
        Work->Submitted(SubmittedAt,uint32(Instances.Num()),Instances.GetAllocatedSize(),
                        uint32(sizeof(FInstancedStaticMeshInstanceData)));
    }
#endif
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
void AIsland::SelectMeadowStudy()
{
    // The Marram footprint, root fit, tile cache and motion stay authoritative.
    MeadowStudyGrass=nullptr;
    const bool Stock=Grass && GrassOverride && MeadowWind && MeadowWind->Parent==GrassOverride &&
        Grass->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/SM_Marram.SM_Marram") &&
        GrassOverride->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/M_StoneGrass.M_StoneGrass") &&
        MeadowLODScale(Grass.Get())==.70f;
    const bool UseSunBent=Verdant::Wildwood::ReviewLayer(TEXT("WildwoodSunBent"));
    const bool Dune=Verdant::Wildwood::ReviewLayer(TEXT("WildwoodDuneBent"));
    const bool Tiller=Verdant::Wildwood::ReviewLayer(TEXT("WildwoodTillerBent"));
    const TCHAR* Path=Tiller ? TEXT("/Game/UnwrittenLands/Verdant/Biosphere/SM_TillerBent.SM_TillerBent") :
        UseSunBent ? TEXT("/Game/UnwrittenLands/Verdant/Biosphere/SM_SunBent.SM_SunBent") :
        TEXT("/Game/UnwrittenLands/Verdant/Biosphere/SM_DuneBent.SM_DuneBent");
    UStaticMesh* Candidate=Stock && int(UseSunBent)+int(Dune)+int(Tiller)==1 ? LoadObject<UStaticMesh>(nullptr,Path) : nullptr;
    if (Candidate && Candidate->IsCompiling())
        FStaticMeshCompilingManager::Get().FinishCompilation(MakeArrayView(&Candidate,1));
    bool Valid=Candidate && Candidate->GetPathName()==Path && !Candidate->IsCompiling() && !Grass->IsCompiling() &&
        Candidate->GetStaticMaterials().Num()==1 && Candidate->GetMaterial(0)==GrassOverride.Get() &&
        Candidate->GetNumLODs()==3 && Grass->GetNumLODs()==3 && Candidate->GetNumSourceModels()==3 &&
        Candidate->GetBounds().Origin.Equals(Grass->GetBounds().Origin,.001) &&
        Candidate->GetBounds().BoxExtent.Equals(Grass->GetBounds().BoxExtent,.001);
    constexpr int32 Triangles[]={1328,342,57};
    constexpr int32 TillerTriangles[]={1641,513,285};
    constexpr float Screens[]={1.f,.18f,.075f};
    for (int32 L=0;Valid && L<3;++L)
        Valid=Candidate->GetNumSections(L)==1 && Candidate->GetNumTriangles(L)==(Tiller ? TillerTriangles[L] : Triangles[L]) &&
            (!L || Candidate->GetNumTriangles(L)<=Grass->GetNumTriangles(L)) &&
            FMath::Abs(Candidate->GetSourceModel(L).ScreenSize.Default-Screens[L])<.00001f;
    if (Valid) MeadowStudyGrass=Candidate;
    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_%s selected=%d fallback=%d"),
        Tiller ? TEXT("TILLERBENT") : UseSunBent ? TEXT("SUNBENT") : TEXT("DUNEBENT"),int(Valid),int(!Valid));
}
#endif
