#include "Horizon.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Performance/Ground/BedLayout.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "CoastRill.h"
#include "CoastDischarge.h"
#include "Hydrology/Section.h"
#include "Hydrology/RunOfRiver.h"
#include "Hydrology/WaterQuery.h"
#include "Engine/World.h"
#include "CoastShingle.h"
#include "CoastEstuary.h"
#include "Verdant/StoneFilter.h"
#include "Verdant/CoveSelection.h"
#include "Verdant/WoodlandDisplay.h"
#include "Verdant/WoodlandBank.h"
#include "Misc/PackageName.h"
#include "Verdant/Terra/Valley.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Async/ParallelFor.h"
#include "Verdant/StreamPatch.h"
#include "Verdant/Terra/RavinesStudy.h"
#include "Verdant/Terra/CorriesFloor.h"
#include "Verdant/Terra/Seepage.h"
#include "Verdant/Terra/Fells.h"
#endif
#include "Verdant/CoveSelection.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

void AIsland::BuildCreek(const TArray<FVector>& Terrain,TArray<FVector>& Bed,TArray<int32>& BedIndices,
        TArray<FVector>& Normals,TArray<FVector2D>& UV,TArray<FVector2D>& Banks,
        TArray<FLinearColor>& Colours,TArray<FProcMeshTangent>& Tangents)
{
    const int32 SurfaceRecipe=Recipe.SurfaceVersion();
    if (!CreekMaterial || !Coast::HasCoves(SurfaceRecipe) || Terrain.Num()!=257*257) return;
    const double Start=FPlatformTime::Seconds();
    const Coast::Field Field{uint32(Recipe.Seed),FMath::Clamp(Recipe.Radius,256.f,1024.f),
                             FMath::Clamp(Recipe.Relief,10.f,150.f)};
    const auto Z=[&](int K){return Terrain[K].Z;};
    Coast::Rill Course;
    // The v8 grid already traced the course over these same signed heights.
    // Share that exact course with the fitted bed and water budget.
    const bool FromGrid=Recipe.Version==Terra::Valley::Recipe && ValleyWorld && ValleyWorld->Valid() &&
        ValleyWorld->Digest==Digest && ValleyOwnerId==WorldId;
    const auto Drainage=FromGrid ? ValleyWorld->Course : Coast::TraceCreek(Field,SurfaceRecipe,true,Z);
#if !UE_BUILD_SHIPPING
    const double Traced=FPlatformTime::Seconds();
#endif
    Course.Build(Field,Drainage,Z,Recipe.Version>=4,Recipe.Version>=5,Coast::HasJoinedBed(SurfaceRecipe));
#if !UE_BUILD_SHIPPING
    const double Fitted=FPlatformTime::Seconds();
    int64 Candidates=0;
#endif
    if (!Course.Count)
    {
        if (Recipe.Version==Terra::Valley::Recipe)
            UE_LOG(LogTemp,Error,TEXT("VALLEY_CHANNEL rejected source=%d points=%d terrain=%08x"),int(FromGrid),Drainage.Count,Digest);
        return;
    }
    float AuthoredDrift=1.f;
    const bool HasDrift=CreekMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Drift")),AuthoredDrift);
    // Hydrology must agree across peers even with a different material.
    const bool Rapids=SurfaceRecipe==7
#if !UE_BUILD_SHIPPING
        && !(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("CalmCreek")))
#endif
        ;
    if (Rapids) Course.FocusRapids();
    Coast::Discharge Budget;
    Coast::Catchment Basin;
    bool OpenChannelFallback=false;
    if (Rapids) Basin.Gather(Drainage,Z);
    TArray<Coast::ChannelRock> Obstacles;
    if (Recipe.Version>=5)
    {
        const auto Ground=[&](double X,double Y)
        {
            const auto Q=Coast::RillFace(X/Course.Cell,Y/Course.Cell);
            const int K=(Q.Y+128)*257+Q.X+128;
            return Q.At(Z(K),Z(K+Q.Step),Z(K+257*Q.Step))*.01;
        };
        if (Boulder)
        {
            // Visit the same placement cells as Populate, once near the channel.
            TSet<FIntPoint> Seen;
            const bool CheckStones=Verdant::CheckStoneSupport(Recipe.Version,Boulder.Get());
            const int Cells=FMath::FloorToInt(Field.Radius/5.5);
            const FBox Bounds=Boulder->GetBoundingBox();
            const FVector Span=Bounds.GetExtent();
            for (int I=0;I<Course.Count;++I)
            {
                const auto& Node=Course.Path[I];
                const int Col=FMath::FloorToInt(Node.X/5.5),Row=FMath::FloorToInt(Node.Y/5.5);
                for (int Y=Row-2;Y<=Row+2;++Y)
                for (int X=Col-2;X<=Col+2;++X)
                {
                    if (X< -Cells || X>=Cells || Y< -Cells || Y>=Cells) continue;
                    bool Visited=false;
                    Seen.Add(FIntPoint(X,Y),&Visited);
                    Coast::StoneSite Site;
                    if (Visited || !Coast::BoulderAt(Field,X,Y,true,Z,Site)) continue;
                    if (CheckStones && !Terra::Valley::BoulderSupported(Recipe.Version,Site,Z)) continue;
                    const auto Base=Course.Vertex(Field,Site.X,Site.Y,Site.GroundCm*.01);
                    const FTransform Pose(FRotator(0.,Site.Yaw,Site.Roll),
                        FVector(100.*Site.X,100.*Site.Y,100.*Base.Bed-15.*Site.Scale),
                        FVector(Site.Scale,Site.ScaleY,Site.ScaleZ));
                    const FVector Axis=Pose.GetUnitAxis(EAxis::X);
                    const FVector Centre=Pose.TransformPosition(Bounds.GetCenter())*.01;
                    const double A=.01*Span.X*Site.Scale;
                    const double B=.01*Pose.TransformVector(FVector(0.,Span.Y,0.)).Size2D();
                    if (FMath::Min(A,B)<.12) continue;
                    const double Top=Bounds.TransformBy(Pose).Max.Z*.01;
                    if (Base.Depth<=0. && Base.Gravel<=0.) continue;
                    Obstacles.Add(Coast::ChannelRock{Centre.X,Centre.Y,Axis.X,Axis.Y,A,B,Top});
                }
            }
            Course.Rocks={Obstacles.GetData(),size_t(Obstacles.Num())};
        }
        Budget.Build(Field,Course,Ground,Rapids,&Drainage,&Basin);
        // A rock can span an entire narrow cross-section. Do not let a
        // failed fit disable the whole estuary. Keep local deflection.
        if (!Budget.End && !Obstacles.IsEmpty())
        {
            Course.Rocks={};
            OpenChannelFallback=true;
            Budget.Build(Field,Course,Ground,Rapids,&Drainage,&Basin);
            Course.Rocks={Obstacles.GetData(),size_t(Obstacles.Num())};
            UE_LOG(LogTemp,Display,TEXT("GENESIS_ROCK_FLOW blocked section, using open-channel supply"));
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("ReachAudit")))
        {
            UE_LOG(LogTemp,Display,TEXT("GENESIS_ROCK_FLOW candidates=%d rate=%.5f"),Obstacles.Num(),Budget.Rate);
#if !UE_BUILD_SHIPPING
            UE_LOG(LogTemp,Display,TEXT("GENESIS_RAPIDS active=%d unit=%.4f drift=%.4f"),
                int(Rapids),Budget.VelocityUnit,HasDrift ? AuthoredDrift : 0.f);
            UE_LOG(LogTemp,Display,TEXT("GENESIS_BASIN area_m2=%.2f spring=%.6f mid=%.6f outlet=%.6f lateral=%.6f"),
                Budget.AreaM2,Budget.Spring,Budget.Target(.5*Budget.End),Budget.Rate,Budget.Rate-Budget.Spring);
            const double FitMs=(FPlatformTime::Seconds()-Fitted)*1000.;
            for (const auto& Rock:Obstacles)
                UE_LOG(LogTemp,Display,TEXT("GENESIS_CHANNEL_ROCK x=%.12f y=%.12f u=%.12f v=%.12f a=%.12f b=%.12f top=%.12f"),
                    Rock.X,Rock.Y,Rock.U,Rock.V,Rock.A,Rock.B,Rock.Top);
            UE_LOG(LogTemp,Display,TEXT("GENESIS_DISCHARGE rate_m3_s=%.5f sections=%d fit_ms=%.4f"),
                Budget.Rate,Budget.End*Coast::Discharge::Subdivisions,FitMs);
#endif
        }
    }
    // Check both new valleys against the real channel obstacle before the
    // tidal extension. Preserve the original route and older recipes.
    bool CheckPassage=FromGrid && GetNetMode()==NM_Standalone &&
        ValleyWorld->Producer==Terra::Valley::CoveRevision &&
        Recipe.Seed!=int32(Verdant::CoveSelection::Published.Seed) &&
        Verdant::CoveSelection::Matches(Recipe.Seed,Digest);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    CheckPassage|=FromGrid && GetNetMode()==NM_Standalone && FApp::IsUnattended() &&
        FParse::Param(FCommandLine::Get(),TEXT("CovePassage")) &&
        FParse::Param(FCommandLine::Get(),TEXT("VerdantGenesis")) &&
        FParse::Param(FCommandLine::Get(),TEXT("ValleyCove"));
#endif
    const bool Ridge=FromGrid && ValleyWorld->Producer==Terra::Valley::Aretes::Producer;
    const bool Corries=FromGrid && ValleyWorld->Producer==Terra::Valley::Corries::Producer;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const bool TorsTrial=FromGrid && ValleyWorld->Producer==Terra::Valley::Tors::Producer;
    if (TorsTrial && !ReliefJob) return;
    if (ReliefJob && ((!Corries && !TorsTrial && !Ridge) || !Verdant::CheckStoneSupport(Recipe.Version,Boulder.Get()))) return;
    const bool FellTrial=FromGrid && ValleyWorld->Producer==Terra::Valley::Fells::Producer;
    const bool ShelfTrial=FromGrid && ValleyWorld->Producer==Terra::Valley::Cuesta::Producer;
    const bool SeepageTrial=FromGrid && ValleyWorld->Producer==Terra::Valley::Seepage::Producer;
    const bool StormTrial=FromGrid && ValleyWorld->Producer==Terra::Valley::Storm::Producer;
    const bool TillTrial=FromGrid && ValleyWorld->Producer==Terra::Valley::Till::Producer;
    const bool SpursTrial=FromGrid && ValleyWorld->Producer==Terra::Valley::Spurs::Producer;
    const bool RavinesTrial=FromGrid && ValleyWorld->Producer==Terra::Valley::Ravines::Producer;
#else
    constexpr bool FellTrial=false,ShelfTrial=false,TorsTrial=false,RavinesTrial=false,SeepageTrial=false,SpursTrial=false,TillTrial=false,StormTrial=false;
#endif
    if (Ridge || Corries || FellTrial || ShelfTrial || TorsTrial || SeepageTrial || StormTrial || TillTrial || SpursTrial || RavinesTrial || (FromGrid && (ValleyWorld->Producer==Terra::Valley::Uplands::Producer ||
        ValleyWorld->Producer==Terra::Valley::Drumlins::Producer)))
    {
        // Inspect the real stock obstacles before the tidal extension. Include
        // the unobstructed rivers in the same signed cross-section checks.
        const double CheckStart=FPlatformTime::Seconds();
        const auto Study=
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            FellTrial ? Terra::Valley::Fells::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget) :
            ShelfTrial ? Terra::Valley::Cuesta::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget) :
            SeepageTrial ? Terra::Valley::Seepage::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget) :
            ReliefJob ? ReliefJob->Capture(*ValleyWorld,Course,Budget) :
#endif
            Ridge ? Terra::Valley::Aretes::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget) :
            Corries ? Terra::Valley::Corries::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget) :
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            StormTrial ? Terra::Valley::Storm::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget) :
            TillTrial ? Terra::Valley::Till::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget) :
            SpursTrial ? Terra::Valley::Spurs::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget) :
            RavinesTrial ? Terra::Valley::Ravines::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget) :
#endif
            Terra::Valley::Uplands::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget);
        if (!Study)
        {
            UE_LOG(LogTemp,Error,TEXT("UPLANDS rejected digest=%08x fitted=%d rocks=%d"),
                Digest,Course.Count,Obstacles.Num());
            return;
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (SeepageTrial)
            UE_LOG(LogTemp,Display,TEXT("VALLEY_SEEPAGE digest=%08x field=%08x"),
                Digest,Terra::Valley::Seepage::FieldStamp(*ValleyWorld));
#endif
        const auto& Route=Study->Route;
        UE_LOG(LogTemp,Display,TEXT("UPLANDS digest=%08x raw=%d fitted=%d ground=%.3f end=%.3f grade=%.6f bank=%.3f rocks=%d outlet=%.9f residual=%.9f check_ms=%.4f"),
            Digest,Drainage.Count,Course.Count,Route.OriginM,Route.WalkEndM,Route.MaxGrade,Route.BankClearanceM,
            Obstacles.Num(),Route.OutletM3s,Study->MaxFluxErrorM3s,(FPlatformTime::Seconds()-CheckStart)*1000.);
    }
    if (CheckPassage)
    {
        const double CheckStart=FPlatformTime::Seconds();
        const auto Passage=Terra::Valley::Arrival::Inspect(Field,Recipe.Version,*ValleyWorld,Course,Budget);
        if (!Passage)
        {
            UE_LOG(LogTemp,Error,TEXT("COVE_PASSAGE rejected digest=%08x"),Digest);
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("COVE_PASSAGE digest=%08x raw=%d fitted=%d ground=%.3f end=%.3f grade=%.6f bank=%.3f rocks=%d outlet=%.8f check_ms=%.4f"),
            Digest,Drainage.Count,Course.Count,Passage->OriginM,Passage->WalkEndM,Passage->MaxGrade,
            Passage->BankClearanceM,Obstacles.Num(),Passage->OutletM3s,(FPlatformTime::Seconds()-CheckStart)*1000.);
    }
    CreekPitch=Course.Pitch*100.;
    const bool Render=GetNetMode()!=NM_DedicatedServer;
    // The submerged boundary belongs to the shared water query, even without a renderer.
    FlowRocks=Obstacles;
    if (Render) RockLips.SetNum(Obstacles.Num());
    float Gain=0.f;
    const bool Tidal=CreekMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("SwashReach")),Gain);
    const int Mouth=Course.Count-1;
    // Keep the final physical fit even when an authored material lacks
    // tidal shading. Legacy and unfitted channels have no section rates.
    if (Budget.Rate>0. && Budget.End>0 && Budget.Supply.size()==size_t(Budget.End*Coast::Discharge::Subdivisions))
        ChannelSupply.Append(Budget.Supply.data(),int32(Budget.Supply.size()));
    if (!OpenChannelFallback && Rapids && Budget.AreaM2>0. && Budget.Spring>0. && !ChannelSupply.IsEmpty())
        ChannelRunner=MakeShared<Confluence::RunOfRiver>(Budget);
    if (Tidal && Budget.Rate>0.)
    {
        const auto& Tip=Course.Path[Mouth];
        const auto& Upstream=Course.Path[FMath::Max(0,Mouth-3)];
        const FVector Heading=FVector(Tip.X-Upstream.X,Tip.Y-Upstream.Y,0.).GetSafeNormal();
        const FVector Origin=GetActorTransform().TransformPosition(FVector(Tip.X,Tip.Y,0.)*100.);
        const FVector Jet=GetActorTransform().TransformVectorNoScale(Heading);
        Outflow={Origin.X*.01,Origin.Y*.01,Jet.X,Jet.Y,Budget.Rate};
        // Carry the excavated thread past the mean waterline. Stop in
        // permanent water or before meeting a different piece of land.
        for (int J=1;J<=24 && Course.Count<Coast::BendCapacity;++J)
        {
            const double Run=1.25*J;
            const double X=Tip.X+Heading.X*Run,Y=Tip.Y+Heading.Y*Run;
            if (FMath::Max(FMath::Abs(X),FMath::Abs(Y))>=119.*Course.Cell) break;
            const auto Q=Coast::RillFace(X/Course.Cell,Y/Course.Cell);
            const int K=(Q.Y+128)*257+Q.X+128;
            const double Ground=Q.At(Z(K),Z(K+Q.Step),Z(K+257*Q.Step))*.01;
            if (Ground>.02 || Ground< -1.65) break;
            const int I=Course.Count++;
            Course.Path[I]={X,Y,-.012*Run,Tip.Along+Run};
            Course.Width[I]=FMath::Min(Coast::Rill::MaxWidth-.09,Course.Width[Mouth]+.042*Run);
            Course.Stone[I]=Course.Stone[Mouth];
            Course.Apron[I]=Course.Apron[Mouth];
        }
        for (int I=Mouth-1;I>=0 && Course.Path[I].Z<.69;--I)
            Course.Path[I].Z=FMath::Max(Course.Path[I].Z,Course.Path[I+1].Z+.002);
    }
    Bed=Terrain;
    Banks.Init(FVector2D::ZeroVector,Bed.Num());
    // Only refine coarse cells touched by the banks. The range is also
    // a compact spatial index for the closest-point projection.
    const int D=Course.Divisions;
    TMap<int32,FIntPoint> Region;
    TArray<uint8> Cells;
    Cells.Init(0,Unwritten::Ground::FBedLayout::Size);
    Unwritten::Ground::FBedLayout Layout({Cells.GetData(),size_t(Cells.Num())});
    for (int I=0;I<Course.Count;++I)
    {
        const auto& B=Course.Path[I];
        if (I<=Mouth) ChannelPath.Emplace(B.X*100.,B.Y*100.,B.Z*100.);
        if (!I) continue;
        const auto& A=Course.Path[I-1];
        const double Half=FMath::Max(Course.Width[I-1],Course.Width[I]);
        const double Apron=FMath::Max(Course.Apron[I-1],Course.Apron[I]);
        if (Render && Grass && GrassCover>0.f)
            IndexBank(FVector2D(A.X,A.Y)*100.,FVector2D(B.X,B.Y)*100.,
                FMath::Max(10.,100.*Half-78.+55.*Apron));
        const double Pad=Half+.09+FMath::Min(3.,1.54*Apron+.11)+1.36+Course.Pitch;
        for (int Y=FMath::FloorToInt((FMath::Min(A.Y,B.Y)-Pad)/Course.Cell);
                 Y<=FMath::FloorToInt((FMath::Max(A.Y,B.Y)+Pad)/Course.Cell);++Y)
        for (int X=FMath::FloorToInt((FMath::Min(A.X,B.X)-Pad)/Course.Cell);
                 X<=FMath::FloorToInt((FMath::Max(A.X,B.X)+Pad)/Course.Cell);++X)
        {
            auto& Range=Region.FindOrAdd((Y+128)*257+X+128,FIntPoint(I,I));
            Range.Y=I;
            Layout.Include(X,Y);
        }
    }
    // Only patch boundaries are shared with another patch or the stitch fan.
    // Reuse one local grid for interiors. The persistent CreekNodes still
    // covers every point for water, terrain and movement queries.
    TMap<FIntPoint,int32> Index;
    const int Stride=D+1;
    TArray<int32> PatchIds;
    PatchIds.SetNumUninitialized(Stride*Stride);
    TArray<FVector> P,N;
    TArray<FVector2D> WaterUV,WaterArea,OpticalBed;
    // Keep physical fitting, the tidal tail and world displacement on the
    // original channel. Only expose additional pixel inputs to the new film.
    UMaterialInterface* Film=CreekMaterial.Get();
    if (Render && Tidal && HasDrift && IsWildwood() && Outflow.Rate>0. &&
        Film->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/M_RiverOutlet.M_RiverOutlet"))
    {
        UMaterialInterface* Fresh=nullptr;
        // Physical channel, tide and query inputs remain owned by the outlet.
        // Restrict the new film to signed solo valleys and the original grants.
        if (FromGrid && AuthoredRevision==1 && GetNetMode()==NM_Standalone &&
            Verdant::Wildwood::RunningWater() &&
            Verdant::CoveSelection::MatchesProducer(Field,Recipe.Version,ValleyWorld->Producer,Digest) &&
            FPackageName::DoesPackageExist(Verdant::Wildwood::RunPackage))
        {
            Fresh=LoadObject<UMaterialInterface>(nullptr,Verdant::Wildwood::RunObject);
            if (Fresh && Fresh->GetPathName()!=Verdant::Wildwood::RunObject) Fresh=nullptr;
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // The glide comparison inherits the accepted film and can only
        // substitute on the same fresh, solo channel. Leave normal play alone.
        if (Fresh && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandRunCheck")))
        {
            const bool Spray=Verdant::Wildwood::ReviewLayer(TEXT("SpindriftWater"));
            const bool Crests=Verdant::Wildwood::ReviewLayer(TEXT("CrestWater"));
            if (Spray!=Crests)
            {
                const FString Package=Crests ? TEXT("/Game/UnwrittenLands/Verdant/Water/M_RiffleCrests") :
                    TEXT("/Game/UnwrittenLands/Verdant/Water/M_RiffleSpray");
                const FString Path=Package+TEXT(".")+FPackageName::GetShortName(Package);
                auto* Alternative=FPackageName::DoesPackageExist(Package) ?
                    LoadObject<UMaterialInterface>(nullptr,*Path) : nullptr;
                float CrestMinimum=0.f;
                if (Alternative && Alternative->GetPathName()==Path && (!Crests ||
                    (Alternative->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("CrestFill")),CrestMinimum) && CrestMinimum==.25f)))
                    Fresh=Alternative;
            }
        }
        if (Fresh && Fresh->GetPathName()==Verdant::Wildwood::RunObject && Recipe.BankEdition==1 &&
            Verdant::Wildwood::ReviewLayer(TEXT("ZephyrLeafRing")) &&
            !Verdant::Wildwood::ReviewLayer(TEXT("WoodlandRunCheck")))
        {
            const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Water/M_LeafRing");
            const FString Path=Package+TEXT(".M_LeafRing");
            auto* Trial=FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr,*Path) : nullptr;
            FLinearColor Arrival,Carry;
            if (Trial && Trial->GetPathName()==Path &&
                Trial->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("LeafArrival")),Arrival) &&
                Trial->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("LeafCarry")),Carry) &&
                Arrival.B==-10.f && Carry.B==0.f) Fresh=Trial;
        }
        if (Verdant::Wildwood::ReviewLayer(TEXT("WildwoodWater")))
        {
            const TCHAR* ReviewLine=FCommandLine::Get();
            const bool Riffles=FParse::Param(ReviewLine,TEXT("BrokenCurrent"));
            const bool Irregular=FParse::Param(ReviewLine,TEXT("RiffleWater"));
            const bool Shoals=FParse::Param(ReviewLine,TEXT("ShoalWater"));
            const bool Brook=FParse::Param(ReviewLine,TEXT("BrookWater"));
            const bool WhiteRun=FParse::Param(ReviewLine,TEXT("WhiteRunWater"));
            const bool Capillary=FParse::Param(ReviewLine,TEXT("CapillaryWater"));
            Fresh=(int(WhiteRun)+int(Capillary)+int(Brook)+int(Shoals)+int(Irregular)+int(Riffles)>1) ? nullptr :
                LoadObject<UMaterialInterface>(nullptr,WhiteRun ?
                Verdant::Wildwood::RunObject : Capillary ?
                TEXT("/Game/UnwrittenLands/Verdant/Water/M_Capillary.M_Capillary") : Brook ?
                TEXT("/Game/UnwrittenLands/Verdant/Water/M_Brook.M_Brook") : Shoals ?
                TEXT("/Game/UnwrittenLands/Verdant/Water/M_Shoals.M_Shoals") : Irregular ?
                TEXT("/Game/UnwrittenLands/Verdant/Water/M_Riffle.M_Riffle") : Riffles ?
                TEXT("/Game/UnwrittenLands/Verdant/Water/M_BrokenCurrent.M_BrokenCurrent") :
                TEXT("/Game/UnwrittenLands/Verdant/Water/M_Freshwater.M_Freshwater"));
        }
#endif
        float Mix=0.f,CurrentDrift=0.f,CandidateReach=0.f,OriginalSwash=0.f;
        if (Fresh &&
            Fresh->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("ClearReach")),Mix) && Mix==1.f &&
            Fresh->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Drift")),CurrentDrift) &&
            CurrentDrift==AuthoredDrift &&
            Fresh->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("SwashReach")),CandidateReach) &&
            Film->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("SwashReach")),OriginalSwash) &&
            CandidateReach==OriginalSwash) Film=Fresh;
    }
    const bool UseDepth=Film!=CreekMaterial.Get();
    TArray<FLinearColor> Color;
    TArray<FProcMeshTangent> Tangent;
    TArray<int32> Tri;
    const int Offset=Terrain.Num();
    // All payloads stay in original vertex order. Only uncut triangles
    // touching a refined edge need deferred slots in the final output.
    const bool Planned=Layout.Finish(D);
    TArray<Unwritten::Ground::FSeam> Seams;
    if (Planned)
    {
        const int Total=Offset+Layout.Nodes+Layout.Fans;
        Bed.Reserve(Total); Banks.Reserve(Total); UV.Reserve(Total);
        Normals.Reserve(Total); Colours.Reserve(Total); Tangents.Reserve(Total);
        P.Reserve(Layout.Nodes); Index.Reserve(Layout.Shared);
        BedIndices.Reserve(Layout.Indices); Seams.Reserve(Layout.Fans);
        if (Render)
        {
            WaterUV.Reserve(Layout.Nodes); Color.Reserve(Layout.Nodes); N.Reserve(Layout.Nodes);
            if (Outflow.Rate>0.) WaterArea.Reserve(Layout.Nodes);
            if (UseDepth) OpticalBed.Reserve(Layout.Nodes);
        }
    }
    // Keep the reach table local to this finished course. It never enters
    // the save, replication state or steady-state water query path.
    using FReachRow=Unwritten::Reach::FTerms;
    TArray<FReachRow> Rows;
#if !UE_BUILD_SHIPPING
    const bool Verify=FParse::Param(FCommandLine::Get(),TEXT("ReachVerify"));
    const bool Prepared=Verify || !FParse::Param(FCommandLine::Get(),TEXT("ReachImmediate"));
    int Mismatches=0;
    const double WalkStart=FPlatformTime::Seconds();
#else
    constexpr bool Prepared=true;
#endif
    if (Prepared)
    {
        Rows.Reserve(Course.Count-1);
        for (int I=1;I<Course.Count;++I) Rows.Add(FReachRow::Read(Course,I));
    }
    const std::span<const FReachRow> Reaches(Rows.GetData(),size_t(Rows.Num()));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Only first-use interiors are independent. Shared corners/edges, index
    // ownership, discharge, rock lips and normal addition keep their old order.
    using FPoolCell=Verdant::StreamPatch::Cell;
    using FPoolPoint=Verdant::StreamPatch::Point;
    using Verdant::StreamPatch::InnerSide;
    using Verdant::StreamPatch::PerCell;
    using Verdant::StreamPatch::BatchSize;
    TArray<FPoolCell> Jobs;
    TArray<FPoolPoint> Buffer;
    const FPoolPoint* Interior=nullptr;
    int32 Job=0, Used=0, BaseX=0, BaseY=0;
    if (Planned && Prepared && D==InnerSide+1 && FromGrid && IsWildwood() && Render &&
        GetNetMode()==NM_Standalone && Verdant::Wildwood::ReviewLayer(TEXT("CreekInteriors")))
    {
        Jobs.Reserve(Region.Num());
        for (const auto& It:Region) Jobs.Add(FPoolCell{It.Key,It.Value.X,It.Value.Y});
        Jobs.Sort([](const FPoolCell& A,const FPoolCell& B){return A.Key<B.Key;});
        Buffer.SetNum(BatchSize*PerCell);
    }
    auto BeginInterior=[&](int32 Key)
    {
        Interior=nullptr;
        if (!Jobs.IsValidIndex(Job) || Jobs[Job].Key!=Key) return;
        const int32 Slot=Job%BatchSize;
        if (!Slot)
        {
            const int32 Count=FMath::Min(BatchSize,Jobs.Num()-Job);
            ParallelFor(Count,[&Course,Field,Reaches,In=Jobs.GetData()+Job,Out=Buffer.GetData(),
                               LandPoints=Terrain.GetData()](int32 L)
            {
                Verdant::StreamPatch::Project(Course,Field,Reaches,LandPoints,In[L],Out+L*PerCell);
            });
        }
        BaseX=(Key%257-128)*D;
        BaseY=(Key/257-128)*D;
        Interior=Buffer.GetData()+Slot*PerCell;
        ++Job;
    };
#endif
    int Reverse=0;
    auto Node=[&](int I,int J,const FIntPoint& Range,bool Shared)
    {
        const FIntPoint Key(I,J);
        if (Shared)
        {
            if (const int32* Existing=Index.Find(Key)) return *Existing;
        }
        const double X=I*Course.Pitch,Y=J*Course.Pitch;
        auto F=Coast::RillFace(double(I)/Course.Divisions,double(J)/Course.Divisions);
        const int K=(F.Y+128)*257+128+F.X;
        const double H=F.At(Z(K),Z(K+F.Step),Z(K+257*F.Step));
        Coast::RockStrike Strike;
        Coast::RillVertex V;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Interior && !Shared)
        {
            const auto& Point=Interior[(J-BaseY-1)*InnerSide+I-BaseX-1];
            V=Point.V;
            Strike=Point.Strike;
            ++Used;
        }
        else
#endif
            V=Course.Vertex(Field,X,Y,H*.01,Range.X,Range.Y,Reaches,Render ? &Strike : nullptr);
#if !UE_BUILD_SHIPPING
        Candidates+=Range.Y-Range.X+1;
        if (Verify)
        {
            Coast::RockStrike Direct;
            const auto Ref=Course.Vertex(Field,X,Y,H*.01,Range.X,Range.Y,{},Render ? &Direct : nullptr);
            if (!Unwritten::Reach::Same(V,Ref) || Strike.Index!=Direct.Index || Strike.Energy!=Direct.Energy ||
                Strike.NX!=Direct.NX || Strike.NY!=Direct.NY)
            {
                ++Mismatches;
                V=Ref;
                Strike=Direct;
            }
        }
#endif
        const double FlowScale=Budget.Apply(Course,V,Range.X,Range.Y);
        const int32 Id=P.Emplace(X*100.,Y*100.,100.*(V.Bed+V.Depth));
        if (Shared) Index.Add(Key,Id);
        CreekBounds+=FVector2D(X*100.,Y*100.);
        if (Tidal && H<69.) MouthDepth.Add(Key,float(-H*.01));
        Bed.Emplace(X*100.,Y*100.,V.Bed*100.);
        Banks.Emplace(V.Gravel,V.Wet);
        UV.Emplace(X/4.,Y/4.);
        Normals.Add(FVector::ZeroVector);
        Tangents.Emplace(FVector::ForwardVector,false);
        Colours.Add(Colours[K]*float(1.-F.U-F.V)+Colours[K+F.Step]*float(F.U)+Colours[K+257*F.Step]*float(F.V));
        if (V.Depth>0.)
        {
            const auto& A=Course.Path[Range.X-1];
            const auto& B=Course.Path[Range.Y];
            if (V.VX*(B.X-A.X)+V.VY*(B.Y-A.Y)<-.01) ++Reverse;
        }
        CreekNodes.Add(Key,FVector4f(float(V.Depth*100.),float(V.VX*100.),float(V.VY*100.),float(P[Id].Z)));
        if (Render)
        {
            if (Tidal)
            {
                // Keep original height in UVs and CreekNodes. The shader
                // still evaluates the same displacement from this datum.
                WaterUV.Emplace(-H*.01,P[Id].Z*.01);
                if (Outflow.Rate>0. && H< -46.)
                    P[Id].Z-=100.*Coast::SwellClearance(-H*.01);
            }
            else WaterUV.Emplace(V.Along,V.Cross);
            if (UseDepth) OpticalBed.Emplace(FMath::Max(0.,V.Depth),V.Gravel);
            const double Impact=Coast::Whitewater(V.Impact,FlowScale);
            if (Outflow.Rate>0.) WaterArea.Emplace(Coast::WetAreaGain(V.Depth),1.+Impact);
            Color.Emplace(float(.5+.25*V.VX/Budget.VelocityUnit),float(.5+.25*V.VY/Budget.VelocityUnit),float(FMath::Max(0.,V.Depth)/.11),float(FMath::Max(V.Eddy,Impact)));
            if (Strike.Index>=0 && V.Depth>.03)
            {
                auto& Lip=RockLips[Strike.Index];
                const double Energy=Strike.Energy*FlowScale*FlowScale*Coast::Ramp(.03,.15,V.Depth);
                if (Energy>Lip.Energy)
                    Lip={P[Id],FVector(Strike.NX,Strike.NY,0.),Energy,100.*Obstacles[Strike.Index].Top};
            }
            N.Add(FVector::ZeroVector);
        }
        return Id;
    };
    auto Face=[&](int A,int B,int C)
    {
        BedIndices.Append({A+Offset,B+Offset,C+Offset});
        const FVector Up=(Bed[C+Offset]-Bed[A+Offset])^(Bed[B+Offset]-Bed[A+Offset]);
        Normals[A+Offset]+=Up; Normals[B+Offset]+=Up; Normals[C+Offset]+=Up;
        if (!Render) return;
        if (Color[A].B<=0.f && Color[B].B<=0.f && Color[C].B<=0.f) return;
        Tri.Append({A,B,C});
        const FVector Normal=(P[C]-P[A])^(P[B]-P[A]);
        N[A]+=Normal; N[B]+=Normal; N[C]+=Normal;
    };
    for (int Y=-128;Y<128;++Y)
    for (int X=-128;X<128;++X)
    {
        const int K=(Y+128)*257+X+128;
        if (const auto* Range=Planned && !Layout.IsPatch(K) ? nullptr : Region.Find(K))
        {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (!Jobs.IsEmpty()) BeginInterior(K);
#endif
            Coast::RillPatch(X,Y,D,PatchIds.GetData(),*Range,Node,Face);
        }
        else if (Planned && Layout.NeedsFan(K)) Layout.Defer(K,D,BedIndices,Seams);
        else BedIndices.Append({K,K+257,K+1,K+1,K+257,K+258});
    }
#if !UE_BUILD_SHIPPING
    const double WalkMs=(FPlatformTime::Seconds()-WalkStart)*1000.;
    const uint64 ReachBytes=Rows.GetAllocatedSize();
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (!Jobs.IsEmpty())
    {
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_INTERIORS cells=%d used=%d total=%d bytes=%llu verify=%d mismatches=%d"),
            Job,Used,Layout.Nodes,static_cast<unsigned long long>(Buffer.GetAllocatedSize()+Jobs.GetAllocatedSize()),int(Verify),Mismatches);
        Buffer.Empty();
        Jobs.Empty();
    }
#endif
    Rows.Empty();
    RockLips.RemoveAll([](const FRockLip& Lip){return Lip.Energy<=0.;});
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("RockSprayAudit")))
        for (const auto& Lip:RockLips)
            UE_LOG(LogTemp,Display,TEXT("GENESIS_ROCK_LIP x=%.2f y=%.2f z=%.2f nx=%.3f ny=%.3f energy=%.6f"),
                Lip.Local.X,Lip.Local.Y,Lip.Local.Z,Lip.Normal.X,Lip.Normal.Y,Lip.Energy);
#endif
    CreekBounds=CreekBounds.ExpandBy(CreekPitch);
    // Stitch the uncut side of every boundary to the fine lattice. A
    // centroid fan preserves the original diagonal even at L-shaped joins.
    auto Fan=[&](int A,int B,int C,bool Vertical,bool Horizontal,const auto& Emit)
    {
        const bool Lower=B-A==257;
        const int Mid=Bed.Add((Bed[A]+Bed[B]+Bed[C])/3.);
        UV.Add((UV[A]+UV[B]+UV[C])/3.);
        Colours.Add((Colours[A]+Colours[B]+Colours[C])*(1.f/3.f));
        Banks.Add(FVector2D::ZeroVector);
        Normals.Add((Normals[A]+Normals[B]+Normals[C]).GetSafeNormal());
        Tangents.Emplace(FVector::ForwardVector,false);
        auto Edge=[&](int From,int To,bool Split)
        {
            int Prev=From;
            if (Split)
            {
                const FIntPoint Start((From%257-128)*D,(From/257-128)*D);
                const FIntPoint Delta(To%257-From%257,To/257-From/257);
                for (int J=1;J<D;++J)
                {
                    int Next=Offset+Index.FindChecked(Start+Delta*J);
                    Emit(Mid,Prev,Next);
                    Prev=Next;
                }
            }
            Emit(Mid,Prev,To);
        };
        if (Lower) { Edge(A,B,Vertical); Edge(B,C,false); Edge(C,A,Horizontal); }
        else { Edge(A,B,false); Edge(B,C,Horizontal); Edge(C,A,Vertical); }
    };
    if (Planned)
    {
        check(Seams.Num()==Layout.Fans && P.Num()==Layout.Nodes && BedIndices.Num()==Layout.Indices);
        for (const auto& Work : Seams)
        {
            int Write=Work.Slot;
            Fan(Work.A,Work.B,Work.C,Work.Vertical,Work.Horizontal,[&](int A,int B,int C)
            {
                BedIndices[Write++]=A; BedIndices[Write++]=B; BedIndices[Write++]=C;
            });
            check(Write==Work.Slot+Work.Count(D));
        }
        check(Bed.Num()==Offset+Layout.Nodes+Layout.Fans);
    }
    else
    {
        TArray<int32> Stitched;
        Stitched.Reserve(BedIndices.Num());
        for (int I=0;I<BedIndices.Num();I+=3)
        {
            const int A=BedIndices[I],B=BedIndices[I+1],C=BedIndices[I+2];
            if (A>=Offset) { Stitched.Append({A,B,C}); continue; }
            const bool Lower=B-A==257;
            const int Left=Lower?A-1:A, Across=Lower?A-257:B;
            const bool Vertical=Region.Contains(Left),Horizontal=Region.Contains(Across);
            if (!Vertical && !Horizontal) { Stitched.Append({A,B,C}); continue; }
            Fan(A,B,C,Vertical,Horizontal,[&](int X,int Y,int Z){ Stitched.Append({X,Y,Z}); });
        }
        BedIndices=MoveTemp(Stitched);
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("CreekReview")) ||
        FParse::Param(FCommandLine::Get(),TEXT("PairAudit")))
    {
        UE_LOG(LogTemp,Display,TEXT("GENESIS_BED_LAYOUT planned=%d patches=%d nodes=%d fans=%d indices=%d scratch_bytes=%llu"),
            int(Planned),Region.Num(),P.Num(),Seams.Num(),BedIndices.Num(),
            static_cast<unsigned long long>(Cells.GetAllocatedSize()+Seams.GetAllocatedSize()));
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (ReliefJob)
    {
        const double SurveyStart=FPlatformTime::Seconds();
        if (!Planned || !ReliefJob->Stage(*ValleyWorld,Course,
            {BedIndices.GetData(),size_t(BedIndices.Num())},{Bed.GetData(),size_t(Bed.Num())}))
        {
            UE_LOG(LogTemp,Error,TEXT("CORRIE_RELIEF refused post-carve survey"));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("CORRIE_RELIEF survey_ms=%.3f"),1000.*(FPlatformTime::Seconds()-SurveyStart));
    }
#endif
    if (FromGrid && Planned && Tidal && IsWildwood() && ChannelSupply.Num()>0 &&
        GetNetMode()==NM_Standalone &&
        ((Verdant::Wildwood::ReviewLayer(TEXT("WildwoodStudy")) &&
          Verdant::Wildwood::ReviewLayer(TEXT("WildwoodWetland"))) ||
         (Recipe.ForestVersion==2 && Verdant::Wildwood::WoodyBanks())) &&
        P.Num()==CreekNodes.Num() && P.Num()==Layout.Nodes && Banks.Num()>=Offset+P.Num())
    {
        // P contains the signed stations' vertex positions, before tide
        // displacement. Mask indexing includes the coarse terrain prefix.
        const double CaptureStart=FPlatformTime::Seconds();
        auto Margin=MakeShared<FWoodlandBank>();
        static uint64 Serial=0;
        Margin->Ticket=++Serial;
        Margin->Id=WorldId;
        Margin->Field=ValleyWorld;
        if (Margin->Plan.Capture(*ValleyWorld,Margin->Ticket,Course,Mouth))
        {
            if (Recipe.BankEdition==1) Margin->AdultPath.Append(Course.Path.data(),Mouth+1);
            Margin->Offset=Offset;
            Margin->Nodes=P.Num();
            BankDraft=Margin;
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_MARGIN nodes=%d course=%d capture_ms=%.3f bytes=%llu"),
                P.Num(),Mouth+1,1000.*(FPlatformTime::Seconds()-CaptureStart),uint64(Margin->Plan.Bytes()));
        }
    }
    for (int I=Offset;I<Offset+P.Num();++I)
    {
        if (!Normals[I].Normalize()) Normals[I]=FVector::UpVector;
        Tangents[I]=FProcMeshTangent((FVector::RightVector ^ Normals[I]).GetSafeNormal(),false);
    }
    if (Render && Tri.Num())
    {
        Tangent.Reserve(N.Num());
        for (FVector& Normal:N)
        {
            if (!Normal.Normalize()) Normal=FVector::UpVector;
            Tangent.Emplace((FVector::RightVector ^ Normal).GetSafeNormal(),false);
        }
        auto* Flow=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Flow);
        Flow->SetupAttachment(Land);
        Flow->SetCastShadow(false);
        Flow->SetBoundsScale(Tidal ? 1.15f : 1.02f);
        Flow->SetCanEverAffectNavigation(false);
        Flow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Flow->RegisterComponent();
        if (UseDepth && OpticalBed.Num()!=P.Num())
        {
            OpticalBed.Reset();
            Film=CreekMaterial.Get();
        }
        Flow->CreateMeshSection_LinearColor(0,P,Tri,N,WaterUV,WaterArea,OpticalBed,{},Color,Tangent,false);
        Flow->SetMaterial(0,Film);
        if (IsWildwood())
        {
            // Certify the payload handed to the mesh, independent of allocator slack.
            const uint64 Payload=uint64(OpticalBed.Num())*sizeof(FVector2D);
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_RIVER film=%s sampled=%d points=%d bytes=%llu"),
                *Film->GetName(),OpticalBed.Num(),P.Num(),Payload);
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_OPTICAL_BUFFER allocated_bytes=%llu"),
                uint64(OpticalBed.GetAllocatedSize()));
        }
        if (GetWorld()->IsGameWorld())
        {
            StreamWater=Flow->CreateDynamicMaterialInstance(0);
            if (StreamWater && HasDrift && Budget.VelocityUnit!=1.)
                StreamWater->SetScalarParameterValue(TEXT("Drift"),float(AuthoredDrift*Budget.VelocityUnit));
            if (StreamWater && Outflow.Rate>0.)
            {
                StreamWater->SetVectorParameterValue(TEXT("RiverMouth"),FLinearColor(Outflow.X,Outflow.Y,0.f));
                StreamWater->SetVectorParameterValue(TEXT("RiverJet"),FLinearColor(Outflow.U,Outflow.V,Outflow.Rate));
            }
            if (StreamWater) WindSurfaces.Add(StreamWater);
#if WITH_EDITOR
            if (FParse::Param(FCommandLine::Get(),TEXT("CreekFlowAudit")))
            {
                // The material encodes the interpolated grid. Check packing
                // separately from the final curved boundary at the same point.
                const auto* Section=Flow->GetProcMeshSection(0);
                check(Section);
                if (UseDepth)
                {
                    // Inspect the actual CPU mesh section, independently of
                    // the counts reported by the source arrays. Compare each
                    // packed depth with its authoritative 25 cm node.
                    const auto& Packed=Section->ProcVertexBuffer;
                    int32 Missing=0,Active=0;
                    double MaxError=0.,Deepest=0.;
                    for (int32 IndexUV=0;IndexUV<Packed.Num();++IndexUV)
                    {
                        const auto& Point=Packed[IndexUV];
                        const auto* UVNode=CreekNodes.Find(FIntPoint(FMath::RoundToInt(Point.Position.X/CreekPitch),
                            FMath::RoundToInt(Point.Position.Y/CreekPitch)));
                        if (!UVNode || !Banks.IsValidIndex(Offset+IndexUV) ||
                            Point.UV2.ContainsNaN() || Point.UV2.X<0. ||
                            FMath::Abs(Point.UV2.Y-Banks[Offset+IndexUV].X)>.000001)
                        { ++Missing; continue; }
                        const double Depth=FMath::Max(0.,double(UVNode->X)*.01);
                        MaxError=FMath::Max(MaxError,FMath::Abs(Depth-Point.UV2.X));
                        Deepest=FMath::Max(Deepest,Depth);
                        if (Depth>0. && Point.UV0.X< -1.45) ++Active;
                    }
                    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_OPTICS vertices=%d missing=%d inland=%d peak_m=%.5f error_m=%.9f"),
                           Packed.Num(),Missing,Active,Deepest,MaxError);
                    ensureAlways(!Missing && Active && Packed.Num()==P.Num() && MaxError<.000001);
                }
                const auto& StreamIndices=Section->ProcIndexBuffer;
                const auto& Points=Section->ProcVertexBuffer;
                constexpr double AtTime=2.;
                const double Wet=GroundWetness(AtTime);
                double Peak=0.;
                int32 WetFaces=0,Reversed=0;
                int32 Covered=0,Moving=0,Rims=0,Errors=0;
                double Before=0.,After=0.,Residual=0.;
                for (int32 I=0;I+2<StreamIndices.Num();I+=3)
                {
                    const auto& A=Points[StreamIndices[I]];
                    const auto& B=Points[StreamIndices[I+1]];
                    const auto& C=Points[StreamIndices[I+2]];
                    const FVector Center=(A.Position+B.Position+C.Position)/3.;
                    const FVector W=GetActorTransform().TransformPosition(Center);
                    const FVector Query=GetActorTransform().InverseTransformPosition(W);
                    FCoastalWater Grid;
                    double Floor=0.;
                    BedAt(Query,Floor,AtTime,&Grid,nullptr,nullptr,nullptr,ECreekCurrent::InterpolatedGrid);
                    const auto StreamSample=CreekAt(W,AtTime);
                    if (StreamSample.IsCreek!=Grid.IsCreek || StreamSample.SurfaceZ!=Grid.SurfaceZ ||
                        StreamSample.MeanDepth!=Grid.MeanDepth || StreamSample.Normal!=Grid.Normal) ++Errors;
                    if (!Grid.IsCreek) continue;
                    ++WetFaces;
                    const FVector Local=GetActorTransform().InverseTransformVectorNoScale(Grid.ParticleVelocity);
                    const double Scale=A.UV1.Y>.5 ? Coast::ChannelScale(Wet,(A.UV1.X+B.UV1.X+C.UV1.X)/3.) : 1.+.2*Wet;
                    const double X=400.*Budget.VelocityUnit*Scale*((A.Color.R+B.Color.R+C.Color.R)/765.-.5);
                    const double Y=400.*Budget.VelocityUnit*Scale*((A.Color.G+B.Color.G+C.Color.G)/765.-.5);
                    Peak=FMath::Max(Peak,FVector2D(X-Local.X,Y-Local.Y).Size());
                    if (Local.SizeSquared2D()>25. && X*Local.X+Y*Local.Y<=0.) ++Reversed;
                    const FVector Final=GetActorTransform().InverseTransformVectorNoScale(StreamSample.ParticleVelocity);
                    FVector2D Expected(Local.X,Local.Y);
                    for (const auto& Rock:FlowRocks)
                    {
                        const bool Open=Rock.Waterline(Query.X*.01,Query.Y*.01,
                            (Grid.SurfaceZ-GetActorLocation().Z)*.01,CreekPitch*.01,
                            [&](double NX,double NY,double Weight)
                            {
                                ++Rims;
                                const FVector2D Out(NX,NY);
                                Expected-=Out*(Weight*FVector2D::DotProduct(Out,Expected));
                            });
                        if (Open) continue;
                        ++Covered;
                        if (Local.Size2D()>1.e-5) ++Moving;
                        Before=FMath::Max(Before,Local.Size2D());
                        After=FMath::Max(After,Final.Size2D());
                        Expected=FVector2D::ZeroVector;
                        break;
                    }
                    Residual=FMath::Max(Residual,(Expected-FVector2D(Final)).Size());
                    if (Final.ContainsNaN() || Final.Size2D()>Local.Size2D()+1.e-5 ||
                        FMath::Abs(FVector::DotProduct(StreamSample.Normal,StreamSample.ParticleVelocity))>1.e-5) ++Errors;
                }
                UE_LOG(LogTemp,Display,TEXT("GENESIS_FLOW_AUDIT wet=%d reversed=%d peak_cm_s=%.5f"),
                    WetFaces,Reversed,Peak);
                UE_LOG(LogTemp,Display,TEXT("GENESIS_CURRENT_BOUNDARY samples=%d covered=%d moving_before=%d rims=%d peak_before_cm_s=%.5f peak_after_cm_s=%.5f error_cm_s=%.8f failures=%d"),
                    WetFaces,Covered,Moving,Rims,Before,After,Residual,Errors);
                ensureAlways(Errors==0 && After==0. && Residual<1.e-5);
            }
#endif
        }
    }
    if (Render && Boulder)
    {
        // Shingle is cosmetic. Keep it small, embedded and close to the
        // observer. Larger outcrops retain the island's fitted collision.
        const FBox Box=Boulder->GetBoundingBox();
        const FVector Size=Box.GetSize();
        TArray<FTransform> Pebbles;
        Coast::ScatterShingle(Field,Course,[&](const Coast::Shingle& Stone)
        {
            FVector Pos(100.*Stone.X,100.*Stone.Y,0.);
            FVector Up;
            if (!BedAt(Pos,Pos.Z,0.,nullptr,&Up)) return;
            const FVector Scale(100.*Stone.Length/FMath::Max(Size.X,1.),
                100.*Stone.Width/FMath::Max(Size.Y,1.),100.*Stone.Height/FMath::Max(Size.Z,1.));
            // Fit the broad face to the carved triangle, then embed its
            // centre to keep the bottom of each stone below the bank.
            const FQuat Rotation=FQuat::FindBetweenNormals(FVector::UpVector,Up)*
                FQuat(FVector::UpVector,Stone.Heading);
            Pos-=Rotation.RotateVector(Box.GetCenter()*Scale);
            Pebbles.Emplace(Rotation,Pos,Scale);
        });
        if (!Pebbles.IsEmpty())
        {
            auto* Stones=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
            Generated.Add(Stones);
            Stones->SetupAttachment(Land);
            Stones->SetStaticMesh(Boulder);
            if (BoulderOverride) Stones->SetMaterial(0,BoulderOverride);
            Stones->SetCanEverAffectNavigation(false);
            Stones->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Stones->SetCastShadow(false);
            Stones->SetCullDistances(3500,5000);
            Stones->RegisterComponent();
            // A single override on the small stone batch. Respect custom
            // boulder materials and leave the island's large outcrops alone.
            const float Wear=FMath::Clamp(ShingleWear,0.f,1.f);
            if (BoulderOverride && Wear>0.f)
            {
                float Lichen,Vein,Relief,Wet;
                auto Read=[&](FName Name,float& Value)
                {
                    return BoulderOverride->GetScalarParameterValue(FHashedMaterialParameterInfo(Name),Value);
                };
                if (Read(TEXT("LichenCover"),Lichen) && Read(TEXT("VeinWidth"),Vein) &&
                    Read(TEXT("StoneRelief"),Relief) && Read(TEXT("GroundWetness"),Wet))
                {
                    WetShingle=Stones->CreateDynamicMaterialInstance(0);
                    if (WetShingle)
                    {
                        WetShingle->SetScalarParameterValue(TEXT("LichenCover"),FMath::Lerp(Lichen,.12f,Wear));
                        WetShingle->SetScalarParameterValue(TEXT("VeinWidth"),FMath::Lerp(Vein,.4f,Wear));
                        WetShingle->SetScalarParameterValue(TEXT("StoneRelief"),FMath::Lerp(Relief,.65f,Wear));
                        WetShingle->SetScalarParameterValue(TEXT("GroundWetness"),FMath::Lerp(Wet,.28f,Wear));
                    }
                }
            }
            Stones->AddInstances(Pebbles,false,false,false);
            UE_LOG(LogTemp,Display,TEXT("GENESIS_SHINGLE count=%d"),Pebbles.Num());
        }
    }
    UE_LOG(LogTemp,Display,TEXT("GENESIS_CREEK length_m=%.2f vertices=%d tris=%d reverse=%d ms=%.2f"),
           Course.Path[Course.Count-1].Along,P.Num(),Tri.Num()/3,Reverse,(FPlatformTime::Seconds()-Start)*1000.);
#if !UE_BUILD_SHIPPING
    if (Verify || FParse::Param(FCommandLine::Get(),TEXT("ReachAudit")))
    {
        UE_LOG(LogTemp,Display,TEXT("GENESIS_DRAINAGE version=%d raw_m=%.2f trace_ms=%.4f fit_ms=%.4f reaches=%d candidates=%lld"),
            Recipe.Version,Drainage.Points[Drainage.Count-1].DistanceM,(Traced-Start)*1000.,(Fitted-Traced)*1000.,Course.Count-1,Candidates);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_REACH prepared=%d verify=%d mismatches=%d vertices=%d bytes=%llu walk_ms=%.4f"),
            Prepared,Verify,Mismatches,P.Num(),ReachBytes,WalkMs);
    }
#endif
}

FCoastalWater AIsland::CreekAt(const FVector& WorldPosition,double ServerSeconds) const
{
    FCoastalWater Sample;
    if (CreekPitch<=0.) return Sample;
    double Bed;
    BedAt(GetActorTransform().InverseTransformPosition(WorldPosition),Bed,ServerSeconds,&Sample);
    return Sample;
}

// A true result means we found the refined floor, including dry banks.
// The optional stream result uses the same three nodes and triangle weights.
bool AIsland::BedAt(const FVector& P,double& Height,double ServerSeconds,FCoastalWater* Stream,
                    FVector* FloorNormal,const float* BatchWetness,FCreekFace* Previous,ECreekCurrent Current) const
{
    if (CreekPitch<=0. || !CreekBounds.IsInside(FVector2D(P))) return false;
    const auto F=Coast::RillFace(P.X/CreekPitch,P.Y/CreekPitch);
    const bool Hit=Previous && Previous->X==F.X && Previous->Y==F.Y && Previous->Step==F.Step;
    const auto* A=Hit ? &Previous->A : CreekNodes.Find(FIntPoint(F.X,F.Y));
    if (!A) return false;
    const auto* B=Hit ? &Previous->B : CreekNodes.Find(FIntPoint(F.X+F.Step,F.Y));
    const auto* C=Hit ? &Previous->C : CreekNodes.Find(FIntPoint(F.X,F.Y+F.Step));
    if (!B || !C) return false;
    const double HA=A->W-A->X,HB=B->W-B->X,HC=C->W-C->X;
    Height=F.At(HA,HB,HC);
    if (FloorNormal)
        *FloorNormal=FVector((HA-HB)*F.Step,(HA-HC)*F.Step,CreekPitch).GetSafeNormal();
    if (!Stream || (A->X<=0.f && B->X<=0.f && C->X<=0.f)) return true;
    // The shared wetness integral outlasts a shower. Match the material's
    // quantized blue vertex channel before interpolating the displaced triangle.
    const double Wet=BatchWetness ? *BatchWetness : GroundWetness(ServerSeconds);
    const auto Jet=Outflow.WithRunoff(Wet);
    double Gain=-1.;
    auto Rise=[&](const FVector4f& V,int X,int Y)
    {
        const double Rain=Wet*3.*FMath::RoundToInt(FMath::Clamp(V.X/11.f,0.f,1.f)*255.f)/255.;
        if (V.W>=69.f || MouthDepth.IsEmpty()) return Rain;
        const float* D=MouthDepth.Find(FIntPoint(X,Y));
        if (!D) return Rain;
        const FVector W=GetActorTransform().TransformPosition(FVector(X*CreekPitch,Y*CreekPitch,0.));
        if (Gain<0.) Gain=HasSwell ? FMath::Clamp(SwellAt(ServerSeconds),0.f,2.f)*SwashReach : 0.;
        const double Wave=Coast::Runup(W.X*.01,W.Y*.01,ServerSeconds,*D,Gain);
        if (Outflow.Rate>0.)
        {
            const double Crest=Jet.Crest(W.X*.01,W.Y*.01,ServerSeconds,Wave,Gain);
            return 100.*(Coast::TidalShift(*D,V.W*.01,Rain*.01,Crest)-Coast::SwellClearance(*D));
        }
        return 100.*Coast::MouthShift(*D,V.W*.01,Rain*.01,Wave);
    };
    const double RA=Hit ? Previous->RA : Rise(*A,F.X,F.Y);
    const double RB=Hit ? Previous->RB : Rise(*B,F.X+F.Step,F.Y);
    const double RC=Hit ? Previous->RC : Rise(*C,F.X,F.Y+F.Step);
    if (Previous)
    {
        if (Hit) ++Previous->Hits;
        else *Previous={F.X,F.Y,F.Step,*A,*B,*C,RA,RB,RC,Previous->Hits};
    }
    const double Depth=F.At(A->X+RA,B->X+RB,C->X+RC);
    if (Depth<=0.) return true;
    auto& Sample=*Stream;
    Sample.Valid=true;
    Sample.IsCreek=true;
    Sample.MeanDepth=Depth;
    const double Stage=F.At(A->W+RA,B->W+RB,C->W+RC);
    Sample.SurfaceZ=GetActorLocation().Z+Stage;
    const double DX=(B->W+RB-A->W-RA)*F.Step/CreekPitch, DY=(C->W+RC-A->W-RA)*F.Step/CreekPitch;
    // Interpolate the same per-vertex area ratio as the creek material.
    // Older, unfitted courses keep their original wet velocity.
    const double Speed=Outflow.Rate>0. && Wet>0. ?
        Coast::ChannelScale(Wet,F.At(Coast::WetAreaGain(A->X*.01),Coast::WetAreaGain(B->X*.01),
                                     Coast::WetAreaGain(C->X*.01))) : 1.+.2*Wet;
    double VX=Speed*F.At(A->Y,B->Y,C->Y), VY=Speed*F.At(A->Z,B->Z,C->Z);
    if (Current==ECreekCurrent::AtWaterline)
    {
        for (const auto& Rock:FlowRocks)
            if (!Rock.Constrain(P.X*.01,P.Y*.01,Stage*.01,CreekPitch*.01,VX,VY)) break;
    }
    Sample.Normal=GetActorTransform().TransformVectorNoScale(FVector(-DX,-DY,1.).GetSafeNormal());
    Sample.ParticleVelocity=GetActorTransform().TransformVectorNoScale(FVector(VX,VY,DX*VX+DY*VY));
    return true;
}

TOptional<double> AIsland::FittedSupply(const FVector& WorldCm,double Wetness,FVector2D* Direction,int32* Segment) const
{
    // A legacy authored wet profile does not apply the fitted area
    // correction. Its dry fit is valid, its wet discharge is unknown.
    if (!Ready || ChannelSupply.IsEmpty() || WorldCm.ContainsNaN() || (Wetness>0. && Outflow.Rate<=0.)) return {};
    const FVector Local=GetActorTransform().InverseTransformPosition(WorldCm);
    const auto Station=Confluence::ProjectSection<FVector>(
        {ChannelPath.GetData(),size_t(ChannelPath.Num())},
        {ChannelSupply.GetData(),size_t(ChannelSupply.Num())},
        Coast::Discharge::Subdivisions,Local.X,Local.Y,Wetness);
    if (Station.Segment<0) return {};
    if (Direction)
    {
        const FVector D=ChannelPath[Station.Segment+1]-ChannelPath[Station.Segment];
        *Direction=FVector2D(GetActorTransform().TransformVector(D)).GetSafeNormal();
    }
    if (Segment) *Segment=Station.Segment;
    return Station.RateM3s;
}

bool AIsland::ReadRunner(FGuid World,uint32 Terrain,FVector Intake,FVector Mount,bool Greatest,
    Confluence::Stroke& Best,FVector& Lip,FVector& Tail,uint64& Stamp)
{
    Best={};
    using namespace Confluence;
    if (!IsInGameThread() || !HasAuthority() || GetNetMode()!=NM_Standalone || !Ready ||
        !WorldId.IsValid() || World!=WorldId || Terrain!=Digest || !ChannelRunner ||
        !GetWorld() || Intake.ContainsNaN() || Mount.ContainsNaN() ||
        FVector::DistSquared(Mount,Intake)>350.*350.) return false;
    const auto Ledger=ChannelRunner;
    const auto In=AtReach(*this,Intake);
    if (In.World!=World || In.Body!=EBody::Channel || !In.Reach.IsSet() || !In.SurfaceM.IsSet() ||
        !In.AlongMps.IsSet() || *In.AlongMps<=0. || In.DepthM<.08 ||
        !In.DischargeM3s.IsSet() || *In.DischargeM3s*1.e6<Ledger->base() ||
        !(In.ServerSeconds>=1. && In.ServerSeconds<1.e9)) return false;
    const int32 I=*In.Reach;
    const int32 End=Ledger->sections();
    if (I<0 || I+1>=End || End>=ChannelPath.Num()) return false;
    Intake.Z=*In.SurfaceM*100.;
    FCollisionQueryParams Trace(SCENE_QUERY_STAT(StreamDrive),false);
    if (GetWorld()->LineTraceTestByChannel(Mount,Intake+FVector(0,0,10),ECC_Visibility,Trace))return false;
    // The direct runner uses the first wet fall. For the storage race
    // keep the greatest measured fall before the channel or run ends.
    // Exclude the submerged extension and any coastal overlap.
    double Run=0.;
    FVector Last=Intake;
    for (int32 J=I+1;J<End;++J)
    {
        const auto Point=GetActorTransform().TransformPosition((ChannelPath[J]+ChannelPath[J+1])*.5);
        Run+=FVector::Dist(Last,Point);
        if (Run>1200.) break;
        Last=Point;
        const auto Out=AtReach(*this,Point);
        if (Out.World!=World || Out.ServerSeconds!=In.ServerSeconds || Out.Body!=EBody::Channel ||
            !Out.Reach.IsSet() || *Out.Reach!=J || !Out.SurfaceM.IsSet() || Out.DepthM<.08 ||
            !Out.AlongMps.IsSet() || *Out.AlongMps<=0.)break;
        const auto Plan=Ledger->propose(I,J,*In.SurfaceM-*Out.SurfaceM);
        if (Plan.valid() && Plan.dropMm>Best.dropMm)
        {
            Best=Plan;
            Tail=Point;
            Tail.Z=*Out.SurfaceM*100.;
        }
        if (!Greatest && Best.valid())break;
    }
    Lip=Intake;
    Stamp=uint64(In.ServerSeconds*1000.);
    return Best.valid();
}

bool AIsland::DriveRunner(FGuid World,uint32 Terrain,FVector Intake,FVector Mount,
    TFunctionRef<bool(const Confluence::Stroke&)> Take,bool Store,bool Surveyed)
{
    using namespace Confluence;
    Stroke Best;
    FVector Lip,Tail;
    uint64 Stamp=0;
    if (!ReadRunner(World,Terrain,Intake,Mount,Store||Surveyed,Best,Lip,Tail,Stamp))return false;
    const auto Ledger=ChannelRunner;
    return Ledger && Ledger->turn(Stamp,Best,Take,
        Store?RunOfRiver::Route::Store:RunOfRiver::Route::Return);
}
