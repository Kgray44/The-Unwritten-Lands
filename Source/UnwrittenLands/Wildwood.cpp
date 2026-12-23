#include "Verdant/Wildwood.h"
#include "Verdant/LanternPalette.h"
#include "Radiance/HighwoodMeter.h"
#include "Verdant/Journey.h"
#include "Horizon.h"
#include "Verdant/Biosphere/BeltMix.h"
#include "Verdant/Biosphere/BankBed.h"
#include "Verdant/WoodlandBank.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Verdant/Arbor/Bankwood.h"
#include "Verdant/Arbor/Hillwood.h"
#include "Verdant/Arbor/Canopy.h"
#include "Verdant/Arbor/ShedPoints.h"
#include "Verdant/Ecoregions/EcoregionPalette.h"
#include "Verdant/Biosphere/Colonies.h"
#include "Verdant/ForestAssets.h"
#include "Verdant/Ecoregions/LivingCanopyResponse.h"
#include "Misc/Paths.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "MaterialShared.h"
#include "SceneInterface.h"
#include "PhysicsEngine/BodySetup.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#include "DistanceFieldAtlas.h"
#include "Components/SkyLightComponent.h"
#if UE_BUILD_DEVELOPMENT
#include "Verdant/Biosphere/RidgeCoverage.h"
#include "Verdant/Biosphere/MantleStand.h"
#include "Verdant/Biosphere/SugarStand.h"
#include "Verdant/Biosphere/ShoulderStand.h"
#include "Verdant/MaplePhase.h"
#include "Verdant/UpperInputs.h"
#include <string_view>
#include "Misc/Crc.h"
#include "Verdant/BankReadback.inl"
#include "Verdant/MapleReadback.inl"
#endif
#endif

const Verdant::Ecoregions::Profiles& AIsland::RegionalProfiles() const
{
    return RegionalSnapshot ? *RegionalSnapshot : Verdant::Ecoregions::Defaults;
}

UHierarchicalInstancedStaticMeshComponent* AIsland::WildwoodCarrier() const
{
    return IsWildwood() ? WildwoodTrunks.Get() : nullptr;
}

const Verdant::Biosphere::Woodland::Canopy* AIsland::ReadyCanopy() const
{
    const auto* SourceWorld=ReadyValley();
    if (!SourceWorld || !IsWildwood() || !WoodlandParents || !WoodlandParents->Current(*SourceWorld) ||
        !WildwoodTrunks.IsValid() || WildwoodTrunks->GetInstanceCount()!=StandingTrunks) return nullptr;
    return WoodlandParents.Get();
}

bool AIsland::PlantWildwood()
{
    namespace Art=Verdant::Arbor::Stand;
    namespace Forest=Verdant::Wildwood;
    using FBatch=UHierarchicalInstancedStaticMeshComponent;
    if (!IsWildwood() || !Spruce || !Spruce->GetBodySetup() || !Boulder ||
        Spruce->GetFName()!=TEXT("SM_FirNanite") || GetNetMode()!=NM_Standalone ||
        !Spruce->GetBodySetup()->AggGeom.GetElementCount() || ChannelPath.IsEmpty()) return false;
    const double Start=FPlatformTime::Seconds();
    // Only rocks and the fitted watercourse exist at this point. Keep the
    // whole root system clear of carved ground and the permanent shoreline.
    namespace Wood=Verdant::Biosphere::Woodland;
    const bool River=Recipe.BankEdition==1;
    TMap<FIntPoint,TArray<FVector>> Masks,RockMasks;
    const auto Cell=[](double X,double Y){return FIntPoint(FMath::FloorToInt(X/16.),FMath::FloorToInt(Y/16.));};
    for (const auto& P:ChannelPath)
        Masks.FindOrAdd(Cell(P.X*.01,P.Y*.01)).Emplace(P.X*.01,P.Y*.01,13.);
    TArray<FBatch*> Stones;
    GetComponents(Stones);
    const FBox Bounds=Boulder->GetBoundingBox();
    for (auto* Group:Stones)
    {
        if (Group->GetStaticMesh()!=Boulder || !Group->HasAnyFlags(RF_Transient) || Group->ComponentHasTag(TEXT("LanternVisual"))) continue;
        for (int32 K=0;K<Group->GetInstanceCount();++K)
        {
            FTransform Pose;
            if (!Group->GetInstanceTransform(K,Pose)) return false;
            const auto Center=Pose.TransformPosition(Bounds.GetCenter())*.01;
            const double Radius=Bounds.GetExtent().Size()*Pose.GetMaximumAxisScale()*.01;
            if (!(Radius<14.)) return false;
            Masks.FindOrAdd(Cell(Center.X,Center.Y)).Emplace(Center.X,Center.Y,Radius);
            if (River) RockMasks.FindOrAdd(Cell(Center.X,Center.Y)).Emplace(Center.X,Center.Y,Radius);
        }
    }
    auto Vacant=[&](const auto& BoundsByCell,double X,double Y,double R)
    {
        const FIntPoint Key=Cell(X,Y);
        for (int J=-1;J<=1;++J)
        for (int I=-1;I<=1;++I)
            if (const auto* Group=BoundsByCell.Find(Key+FIntPoint(I,J)))
                for (const auto& P:*Group)
                    if (FMath::Square(X-P.X)+FMath::Square(Y-P.Y)<FMath::Square(P.Z+R)) return false;
        return true;
    };
    auto Clear=[&](double X,double Y,double R){return Vacant(Masks,X,Y,R);};
    struct FForm
    {
        unsigned Code=0;
        const Art::CrownMesh* Crown=nullptr;
        TArray<FTransform> Poses;
    };
    auto Parents=MakeShared<Verdant::Biosphere::Woodland::Canopy>();
    TMap<unsigned,FForm> Forms;
    // Split drawing lists only. The form, masks and physical order stay canonical.
    const bool Spires=Forest::DisplayLayer(TEXT("WildwoodSpire"));
    TArray<FTransform> Shapes[3];
    TArray<FTransform> Physical;
    uint64 Identity=14695981039346656037ull;
    int32 Total=0,Outer=0;
    namespace Hill=Verdant::Arbor::Hillside;
    const bool MixedWoods=Recipe.ForestVersion==2;
    // Canonical physical order and keys include every hillside tree. Split
    // only the draw lists, using a single material per bank species.
    TArray<FTransform> Hills[3];
    TMap<unsigned,TArray<FTransform>> Banks;
    unsigned OnSlopes=0;
    // These keys live only during assembly. Keep a single byte per parent
    // afterwards and never feed a display decision into physical placement.
    namespace Seats=Verdant::Arbor::ShedPoints;
    static_assert(std::size(Seats::Forms)<255);
    TArray<TPair<uint64,uint32>> DisplayOrder;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Isolated geometry comparison. The physical roster, permissions, leaf
    // seats and saved generation are never derived from a study transform.
    const bool Measure=Forest::ReviewLayer(TEXT("HeightStudy"));
    int32 AgeArm=0;
    if (Measure && (!FParse::Value(FCommandLine::Get(),TEXT("AgeArm="),AgeArm) ||
        AgeArm<0 || AgeArm>5 || River || !MixedWoods || !Forest::FieldVault() ||
        Recipe.ForestVersion!=2 || Digest!=0x845b1ddbu ||
        Forest::ReviewLayer(TEXT("LivingCanopyClearance")))) return false;
#else
    constexpr bool Measure=false;
    constexpr int32 AgeArm=0;
#endif
    // A new, isolated profile. Never change an existing world's contacts.
    FString HighwoodDirectory;
    const bool Highwood=AgeArm==5 || (!Measure && !River && MixedWoods && Digest==0x845b1ddbu &&
        Forest::FieldVault() && FParse::Param(FCommandLine::Get(),TEXT("HighwoodOne")) &&
        FParse::Param(FCommandLine::Get(),TEXT("SaveToUserDir")) &&
        FParse::Value(FCommandLine::Get(),TEXT("UserDir="),HighwoodDirectory) &&
        (FPaths::GetCleanFilename(HighwoodDirectory)==TEXT("Highwood1") ||
         (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("GenesisPackageSmoke")) &&
          FPaths::GetCleanFilename(HighwoodDirectory).StartsWith(TEXT("BookRoute-Wildwood")))));
    // The comparison preserves every existing parent and ground contact, but
    // inherits the proven deterministic Highwood upper-canopy stature.
    const bool HighCanopy=Highwood || LanternComparison;
    int32 LanternTallCount=0; double LanternTallTotal=0.,LanternTallMax=0.;
    struct FCanopyAge { uint64 Id; uint32 Form; double Exposure,Maturity; FVector Root; };
    TMap<unsigned,TArray<FCanopyAge>> AgeInputs;
    TMap<uint32,uint8> Profiles;
    auto HillKey=[](unsigned Slot) { return Slot ? 10000u+Slot : 101u*4+3u; };
    Wood::BankStand RiverPlan;
    struct FBankIndex { int32 Body,Visual; unsigned Group; const Wood::BankStand::Offer* Site; };
    TArray<FBankIndex> RiverRows;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    TSharedPtr<RiverSurvey::FStand> Check;
    if (River && Forest::ReviewLayer(TEXT("WoodlandBankGPU"))) Check=MakeShared<RiverSurvey::FStand>();
#endif
    int32 ConfirmedRiverRows=0;
    auto Admit=[&](const Forest::Stem* P,const Forest::DisplayGrowth& Growth,bool Slope)
    {
        if (!River && !Parents->Add(*P)) return false;
        const auto* Crown=Art::CrownFor(P->Form,P->Id);
        const auto Key=P->Form*4+(Crown ? Crown->Slot : 0u);
        unsigned Display=Key;
        auto& F=Forms.FindOrAdd(Key);
        F.Code=P->Form;
        F.Crown=Crown;
        const FTransform Pose(FRotator(0.,P->Yaw,0.),FVector(P->X,P->Y,P->Z)*100.,FVector(P->Scale));
        if (Slope)
        {
            ++OnSlopes;
            if (P->Form==101)
            {
                const auto* Tip=MixedWoods ? Art::SpireFor(P->Form,P->Id,Growth.Exposure,Growth.Maturity) : nullptr;
                Hills[Tip ? Tip->Slot : 0u].Add(Pose);
                Display=HillKey(Tip ? Tip->Slot : 0u);
            }
            else if (MixedWoods && Hill::BankFor(P->Form))
            {
                Banks.FindOrAdd(P->Form).Add(Pose);
                Display=11000u+P->Form;
            }
            else return false;
        }
        else F.Poses.Add(Pose);
        if (!Slope && Spires && P->Form==101)
        {
            const auto* Shape=Art::SpireFor(P->Form,P->Id,Growth.Exposure,Growth.Maturity);
            Shapes[Shape ? Shape->Slot : 0u].Add(Pose);
            Display+=Shape ? Shape->Slot : 0u;
        }
        if (River && Slope)
            if (const auto* Site=RiverPlan.Find(P->Id))
            {
                const int32 Instance=P->Form==101 ? Hills[Display==HillKey(0) ? 0 : Display-10000].Num()-1 :
                    Banks.FindChecked(P->Form).Num()-1;
                RiverRows.Add(FBankIndex{Physical.Num(),Instance,Display,Site});
            }
        if (MixedWoods) DisplayOrder.Emplace(P->Id,Display);
        if (Measure || HighCanopy) AgeInputs.FindOrAdd(Display).Add(FCanopyAge{P->Id,P->Form,Growth.Exposure,Growth.Maturity,FVector(P->X,P->Y,P->Z)});
        if (Art::Find(P->Form)->Intent==Art::Collision::ExistingProxy) Physical.Add(Pose);
        Identity=((Identity^P->Id)*1099511628211ull^Key)*1099511628211ull;
        ++Total;
        if (P->X<0. || P->X>=144. || FMath::Abs(P->Y)>=48.) ++Outer;
        return true;
    };
    TSharedPtr<const Verdant::Biosphere::Woodland::BeltMix> Midstory;
    bool Certified=false;
    auto Establish=[&]<class FBelt>()
    {
        static_assert(FBelt::SlopeLimit==Hill::Spire.MaxGrade);
        static_assert(FBelt::MaxRows<=Verdant::Biosphere::Woodland::Colonies::MaxParents);
        FBelt Plan;
        const bool Built=Plan.Build(*ValleyWorld,TreeCover,Clear,true);
        const auto& N=Plan.Stats();
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_SURVEY ok=%d original=%u added=%u slopes=%u physical=%u unsuitable=%u open=%u masks=%u"),
            int(Built),N.Original,N.Added,N.Slopes,N.Physical,N.SiteVeto,N.OpeningVeto,N.MaskVeto);
        if (!Built) return false;
        if constexpr (std::is_same_v<FBelt,Wood::BeltMix>)
        {
            if (River)
            {
                if (!BankDraft || !Forest::ShowMidstory() || BankDraft->Id!=WorldId ||
                    BankDraft->Field.Pin().Get()!=ValleyWorld.Get() || BankDraft->AdultPath.Num()!=ChannelPath.Num() ||
                    !Surface || !Surface->IsQueryCollisionEnabled() || CreekPitch!=25. ||
                    BankDraft->Offset!=66049 || BankDraft->Nodes!=CreekNodes.Num()) return false;
                const auto* Section=Surface->GetProcMeshSection(0);
                if (!Section || !Section->bEnableCollision ||
                    Section->ProcVertexBuffer.Num()<BankDraft->Offset+BankDraft->Nodes) return false;
                // Bind actual post-carve vertices to the exact float queries used by BedAt.
                TMap<FIntPoint,int32> Index;
                Index.Reserve(BankDraft->Nodes);
                for (int32 K=BankDraft->Offset;K<BankDraft->Offset+BankDraft->Nodes;++K)
                {
                    const auto& V=Section->ProcVertexBuffer[K].Position;
                    const FIntPoint At(FMath::RoundToInt(V.X/25.),FMath::RoundToInt(V.Y/25.));
                    if (!CreekNodes.Contains(At) || FMath::Abs(V.X-25.*At.X)>.001 ||
                        FMath::Abs(V.Y-25.*At.Y)>.001) return false;
                    Index.Add(At,K);
                }
                if (Index.Num()!=BankDraft->Nodes) return false;
                const auto Patch=[&](int I,int J){return Index.Contains(FIntPoint(I*16+8,J*16+8));};
                const auto Base=[&](int I,int J){return .01*Section->ProcVertexBuffer[(J+128)*257+I+128].Position.Z;};
                const auto Fine=[&](int I,int J)->std::optional<Wood::BankBed::Vertex>{
                    const FIntPoint At(I,J);
                    const auto* K=Index.Find(At);
                    if (!K) return {};
                    const auto& V=Section->ProcVertexBuffer[*K];
                    const auto& P=CreekNodes.FindChecked(At);
                    const auto Node=Wood::FreshBank::Packed(P.W,P.X,V.UV1.X,V.UV1.Y,MouthDepth.Contains(At));
                    if (!Node || !Node->Valid()) return Wood::BankBed::Vertex{};
                    return Wood::BankBed::Vertex{V.Position.Z*.01,Node->Z,Node->Upper};
                };
                const auto& LandGrid=*ValleyWorld;
                const auto& Course=BankDraft->AdultPath;
                const Wood::BankStand::Permit Permit{BankDraft->Ticket,Wood::BankStand::ParentStamp(Plan.Rows()),
                    LandGrid.Field.Seed,LandGrid.Producer,Digest,LandGrid.Field.Seed,Wood::BankStand::Revision,true,true,true};
                const auto Seat=[&](double X,double Y,double R,double Crown,unsigned Code,double Scale)
                    ->std::optional<Wood::BankStand::Seat>{
                    if (!Vacant(RockMasks,X,Y,R)) return Wood::BankStand::Seat{};
                    const auto Q=Wood::BankBed::Inspect(X,Y,R,Crown,Code,Scale,Patch,Fine,Base);
                    if (!Q.Dry) return Q;
                    if (Wood::BankBed::Flood({Course.GetData(),size_t(Course.Num())},X,Y,Q.Z-Q.Below,R))
                        return Wood::BankStand::Seat{};
                    return Q;
                };
                const bool Begun=RiverPlan.Begin(Permit,LandGrid,Plan,{Course.GetData(),size_t(Course.Num())});
                if (!Begun || !RiverPlan.Step(Permit,LandGrid,Seat,Wood::BankStand::MaxTrials))
                {
                    UE_LOG(LogTemp,Error,TEXT("WOODLAND_RIVER rejected stage=%s trials=%u base=%016llx"),
                        Begun ? TEXT("fit") : TEXT("parents"),RiverPlan.Stats().Trials,uint64(Permit.Parents));
                    return false;
                }
                const auto Rows=RiverPlan.Resolve(Permit,LandGrid);
                if (!Rows) return false;
                unsigned Mature[2]={};
                for (const auto& Q:*Rows)
                    if (Q.Section.Distance<13. && Art::Find(Q.Row.Tree.Form)->Class==Art::Age::Mature)
                        ++Mature[Q.Section.Side>0];
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_RIVER proposal=%d mature_inside13=%u,%u base=%016llx"),
                    int(Rows->size()),Mature[0],Mature[1],uint64(Permit.Parents));
                if (!Mature[0] || !Mature[1] || !RiverPlan.Merge(Permit,LandGrid,Plan,*Parents)) return false;
            }
        }
        uint64 Control=14695981039346656037ull;
        for (const auto& Row:Plan.Rows())
        {
            if (River && !RiverPlan.Find(Row.Tree.Id))
            {
                const auto* Crown=Art::CrownFor(Row.Tree.Form,Row.Tree.Id);
                const auto Key=Row.Tree.Form*4+(Crown ? Crown->Slot : 0u);
                Control=((Control^Row.Tree.Id)*1099511628211ull^Key)*1099511628211ull;
            }
            if (!Admit(&Row.Tree,Row.Growth,Row.Slope))
            {
                UE_LOG(LogTemp,Error,TEXT("WOODLAND_ROW rejected=%llu form=%u"),uint64(Row.Tree.Id),Row.Tree.Form);
                return false;
            }
        }
        if (N.Physical!=unsigned(Physical.Num()) || !N.Slopes || OnSlopes!=N.Slopes ||
            N.Original+N.Added!=unsigned(Total)) return false;
        const uint64 SignedStand=MixedWoods ?
            (Digest==0x845b1ddbu ? 0x2f28620e5b94821dull :
             Digest==0x996ef6ceu ? 0xbd81ec3a3c469280ull : 0x0e1d287073a85e52ull) :
            Digest==0x845b1ddbu ? 0x31ed407bb990c6e7ull :
            Digest==0x996ef6ceu ? 0x152a9ba990d7c5c1ull : 0x9df10d92daf25f0bull;
        // A bank edition fixes both the existing upland IDs and the
        // merged form/slot sequence. A different roster needs a new edition.
        if ((River ? Control : Identity)!=SignedStand ||
            (River && (Identity!=0xc3ac4f2452d0c2f1ull || RiverRows.Num()!=108)))
        {
            UE_LOG(LogTemp,Error,TEXT("WILDWOOD_BELT rejected digest=%08x trees=%d ids=%016llx"),Digest,Total,Identity);
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_BELT version=%d original=%u added=%u hillside=%u bodies=%u ids=%016llx"),
            Recipe.ForestVersion,N.Original,N.Added,N.Slopes,N.Physical,Identity);
        if constexpr (std::is_same_v<FBelt,Verdant::Biosphere::Woodland::BeltMix>)
            if (Forest::ShowMidstory() && GetNetMode()==NM_Standalone) Midstory=MakeShared<FBelt>(MoveTemp(Plan));
        return true;
    };
    UStaticMesh* HillMesh=nullptr;
    if (Recipe.ForestVersion)
    {
        if (!(MixedWoods ? Establish.operator()<Wood::BeltMix>() : Establish.operator()<Wood::Belt>())) return false;
        // Slope placements depend on deeper wood at every LOD. Never use
        // the original shallow roots or publish invisible collision here.
        HillMesh=LoadObject<UStaticMesh>(nullptr,*Forest::ForestPath(UTF8_TO_TCHAR(Hill::Mesh)));
#if WITH_EDITOR
        if (HillMesh && HillMesh->IsCompiling())
            FStaticMeshCompilingManager::Get().FinishCompilation(MakeArrayView(&HillMesh,1));
#endif
        if (!HillMesh || HillMesh->IsCompiling() || !HillMesh->HasValidRenderData(true) ||
            HillMesh->GetNumLODs()!=4 || HillMesh->GetStaticMaterials().Num()!=1 ||
            !HillMesh->GetMaterial(0) || HillMesh->GetMaterial(0)->GetName()!=UTF8_TO_TCHAR(Hill::Material)) return false;
        for (int L=0;L<4;++L)
            if (HillMesh->GetNumSections(L)!=1 || HillMesh->GetNumTriangles(L)!=int32(Hill::Triangles[L])) return false;
    }
    else
    {
        for (int J=-Forest::Limit;J<Forest::Limit;++J)
        for (int I=-Forest::Limit;I<Forest::Limit;++I)
        {
            Forest::DisplayGrowth Growth;
            const auto P=Forest::Grow(*ValleyWorld,I,J,TreeCover,Clear,Spires ? &Growth : nullptr);
            if (P && !Admit(&*P,Growth,false)) return false;
        }
    }
    if (!(River ? Parents->Current(*ValleyWorld) : Parents->Freeze(*ValleyWorld)) ||
        Parents->Count()!=size_t(Total)) return false;
    TSharedPtr<Verdant::Ecoregions::LivingCanopy::Index> LocalRegions;
    if (MixedWoods && !River && Recipe.ForestVersion==2 && GetNetMode()==NM_Standalone &&
        Digest==0x845b1ddbu && (HighCanopy || Measure || Forest::ReviewLayer(TEXT("LivingCanopyRegions"))))
    {
#if WITH_EDITOR
        constexpr uint64 StockParents=0x7a44f0a524e30890ull;
#else
        constexpr uint64 StockParents=0x37f8dcdcd38c090eull;
#endif
        auto ProbeIndex=MakeShared<Verdant::Ecoregions::LivingCanopy::Index>();
        if (Total==8922 && ProbeIndex->Begin(*ValleyWorld,*Parents,StockParents) &&
            ProbeIndex->Step(*ValleyWorld,*Parents,8922) && ProbeIndex->Ready())
            LocalRegions=MoveTemp(ProbeIndex);
        UE_LOG(LogTemp,Display,TEXT("CANOPY_REGIONS enabled=%d snapshot=%016llx total=%d"),
            int(LocalRegions.IsValid()),uint64(Parents->Snapshot()),Total);
    }
    if (HighCanopy && (!LocalRegions || Physical.Num()!=8594 || Identity!=0x2f28620e5b94821dull)) return false;
    TSet<uint64> LanternGiants;
    if (LanternComparison)
    {
        struct FQualified { uint64 Id; double Rank; };
        TArray<FQualified> Eligible;
        for (const auto& Group:AgeInputs) for (const auto& G:Group.Value)
        {
            if (G.Form!=101 && Group.Key!=11202 && Group.Key!=11203) continue;
            const auto Site=LocalRegions->At(*ValleyWorld,*Parents,G.Root.X,G.Root.Y,RegionalProfiles());
            if (!Site || Site->Opening>=.40 || Site->RecentGap>.24) continue;
            const double U=double(Coast::Scramble(uint32(G.Id)^uint32(G.Id>>32)^0xad71a3u))/4294967296.;
            const double Room=Verdant::Ecoregions::LivingCanopy::Release(*Site)*
                (1.-Coast::Ramp(.37,.76,G.Exposure))*(1.-Coast::Ramp(35.,66.,G.Root.Z));
            const double Rank=.66*U+.19*G.Maturity+.15*Room;
            if (Room>=.40 && Rank>=.43 && G.Maturity>=.24) Eligible.Add({G.Id,Rank});
        }
        // Twelve percent of authoritative mature stems; prioritize actual
        // native Highwood growth rank and stable ID tie-break, not new RNG.
        Eligible.Sort([](const FQualified& A,const FQualified& B){ return A.Rank!=B.Rank?A.Rank>B.Rank:A.Id<B.Id; });
        const int32 Target=FMath::RoundToInt(double(Physical.Num())*.12);
        if (Eligible.Num()<Target) return false;
        for (int32 I=0;I<Target;++I) LanternGiants.Add(Eligible[I].Id);
        if (LanternGiants.Num()!=Target) return false;
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    namespace Study=Verdant::Biosphere::Lineage;
    if (MixedWoods && Forest::ReviewLayer(TEXT("RidgeMeasure")) && Study::Eligible(*ValleyWorld))
    {
        Study::Receipt Probe{};
        Study::Coverage Stock,Fresh;
        const bool Ok=Stock.Measure(*ValleyWorld,*Parents) &&
            Study::Rehearse(*ValleyWorld,TreeCover,Clear,Probe,Fresh);
        UE_LOG(LogTemp,Display,TEXT("RIDGE_MEASURE ok=%d stock=%016llx original=%u total=%u physical=%u slopes=%u display=%016llx canopy=%016llx"),
            int(Ok),uint64(Parents->Snapshot()),Probe.Original,Probe.Total,Probe.Physical,Probe.Slopes,
            uint64(Probe.Display),uint64(Probe.Canopy));
        if (Ok)
        {
            auto Compare=[](const TCHAR* Name,const Study::Band& A,const Study::Band& B)
            {
                UE_LOG(LogTemp,Display,TEXT("RIDGE_COVER band=%s sites=%u/%u bare=%u/%u sheltered=%u/%u mean=%.6f/%.6f"),
                    Name,A.Sites,B.Sites,A.Bare,B.Bare,A.Sheltered,B.Sheltered,A.Mean(),B.Mean());
            };
            Compare(TEXT("approach"),Stock.Approach,Fresh.Approach);
            Compare(TEXT("shoulders"),Stock.Shoulders,Fresh.Shoulders);
            Compare(TEXT("steep"),Stock.Steep,Fresh.Steep);
        }
    }
#endif
    const double Placed=FPlatformTime::Seconds();
    if (Physical.IsEmpty() || Physical.Num()>32768) return false;
    // The shared trunk mesh carries queries only. Its transform is taken
    // from the new tree, never from a previously scattered stand.
    auto Make=[&](UStaticMesh* Mesh)
    {
        auto* Batch=NewObject<FBatch>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Batch);
        Batch->SetupAttachment(Land);
        Batch->SetStaticMesh(Mesh);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetGenerateOverlapEvents(false);
        return Batch;
    };
    auto* Trunks=Make(Spruce);
    Trunks->SetHiddenInGame(true);
    Trunks->SetVisibleInRayTracing(false);
    Trunks->SetCastShadow(false);
    Trunks->SetCollisionProfileName(TEXT("BlockAll"));
    Trunks->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Trunks->AddInstances(Physical,false,false,false);
    Trunks->RegisterComponent();
    if (!Trunks->IsRegistered() || Trunks->GetInstanceCount()!=Physical.Num()) return false;
    for (int32 K=0;K<Physical.Num();++K)
        if (!Trunks->GetBodyInstance(NAME_None,false,K)) return false;
    const double Registered=FPlatformTime::Seconds();
    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_DISPLAY generation=%s"),MixedWoods ? (Forest::WideCanopy() ? TEXT("8") : TEXT("7")) : Recipe.ForestVersion==1 ? TEXT("6") : Forest::Comparison() ? TEXT("study") : Forest::PreviousGround() ? TEXT("3") : Forest::YoungForest() ? TEXT("5") : TEXT("4"));
    UStaticMesh* HighArt[2]={};
    TArray<FTransform> HighContacts;
    // The Lantern twin uses the same canonical canopy locations and independently taller native art.
    // It needs its own canopy meter for the optional hardware eye control; ordinary Wildwood stays unchanged.
    auto* Meter=HighCanopy ? NewObject<UHighwoodMeter>(Trunks,NAME_None,RF_Transient) : nullptr;
    if (HighCanopy)
    {
        const auto& Geo=Spruce->GetBodySetup()->AggGeom;
        if (Geo.SphylElems.Num()!=1 || Geo.GetElementCount()!=1 ||
            Geo.SphylElems[0].Radius<=0 || Geo.SphylElems[0].Length<=0) return false;
    }
    if (Highwood)
    {
        HighArt[0]=LoadObject<UStaticMesh>(nullptr,*Forest::ForestPath(TEXT("SM_Highwood_Spire")));
        HighArt[1]=LoadObject<UStaticMesh>(nullptr,*Forest::ForestPath(TEXT("SM_Highwood_Vault")));
        constexpr int32 Cost[2][4]={{43287,11568,3875,2317},{19949,9420,2921,1443}};
        for (int32 J=0;J<2;++J)
        {
            auto* Crown=HighArt[J];
            if (!Crown) return false;
#if WITH_EDITOR
            if (Crown->IsCompiling()) FStaticMeshCompilingManager::Get().FinishCompilation(MakeArrayView(&Crown,1));
#endif
            if (Crown->GetNumLODs()!=4 || !Crown->GetMaterial(0)) return false;
            for (int32 Level=0;Level<4;++Level)
                if (Crown->GetNumSections(Level)!=1 || Crown->GetNumTriangles(Level)!=Cost[J][Level]) return false;
        }
    }
    double AssetSeconds=0.;
    auto* Needles=LoadObject<UMaterialInterface>(nullptr,*Forest::ForestPath(TEXT("M_RedSpruceCove")));
    if (!Needles) return false;
    // Retain the existing three species as a unit if any optional master is
    // unavailable. These are only for mature trees in the mixed population.
    UMaterial* WindMasters[3]={};
    int32 MovingGroups[3]={};
    const auto LoadMasters=[&](bool Leaves)
    {
        for (int I=0;I<3;++I)
        {
            const auto Path=Forest::BoughPath(I,Leaves);
            if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))
                WindMasters[I]=LoadObject<UMaterial>(nullptr,*Path);
            const auto* ViewScene=GetWorld()->Scene;
            const auto* Resource=WindMasters[I] && ViewScene
                ? WindMasters[I]->GetMaterialResource(ViewScene->GetShaderPlatform()) : nullptr;
            const auto* Shader=Resource ? Resource->GetGameThreadShaderMap() : nullptr;
            const bool Drawable=Shader && Shader->IsValidForRendering() &&
#if WITH_EDITOR
                Resource->GetCompileErrors().IsEmpty() && !WindMasters[I]->IsCompiling();
#else
                Resource->IsGameThreadShaderMapComplete();
#endif
            float Strength=0.f;
            if (!(Drawable && WindMasters[I]->GetPathName()==Path &&
                WindMasters[I]->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("BoughSway")),Strength) &&
                FMath::IsFinite(Strength) && Strength>0.f)) return false;
            if (Leaves && (!WindMasters[I]->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("LeafChroma")),Strength) ||
                           !FMath::IsFinite(Strength) || Strength<=0.f)) return false;
        }
        return true;
    };
    const bool UseWind=MixedWoods && Forest::MovingBoughs();
    const bool Sunleaf=UseWind && !Forest::ReviewLayer(TEXT("WoodlandOriginalLeaves")) && LoadMasters(true);
    const bool Bend=UseWind && (Sunleaf || LoadMasters(false));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    namespace Proof=Wood::MantleStand;
    Proof::Confirmation MantleRead;
    bool MantleActive=false;
    const bool MantleRequest=Forest::ReviewLayer(TEXT("MantleCanopy"));
    namespace Sugar=Wood::SugarStand;
    const bool PalmateRequest=Forest::ReviewLayer(TEXT("PalmateCanopy"));
    const bool SugarRequest=PalmateRequest || Forest::ReviewLayer(TEXT("SugarLiftCanopy"));
    bool SugarBound=false,SugarRead=false;
    TArray<TPair<int32,int32>> SugarIndex;
    namespace Shoulder=Wood::ShoulderStand;
    const bool ShoulderRequest=Forest::ReviewLayer(TEXT("ShoulderCanopy"));
    const bool OrdinalRequest=Forest::ReviewLayer(TEXT("OrdinalMaple"));
    Forest::FMapleCalibration Calibration;
    TSharedPtr<Forest::FUpperInputs> SurveyInputs;
    if (Forest::ReviewLayer(TEXT("MapleGrowth")) && Forest::ReviewLayer(TEXT("LivingCanopyClearance")) &&
        PalmateRequest && !ShoulderRequest && !OrdinalRequest && LocalRegions &&
        Forest::ReviewLayer(TEXT("O11CanopyAudit")) && Recipe.BankEdition==0 && Recipe.ForestVersion==2 &&
        Recipe.Seed==204 && Digest==0x845b1ddbu)
        SurveyInputs=MakeShared<Forest::FUpperInputs>();
    TSharedPtr<Forest::FMapleReadback> PhaseAudit;
    if (Forest::ReviewLayer(TEXT("MaplePhaseGPU")) && PalmateRequest && !ShoulderRequest &&
        Forest::ReviewLayer(TEXT("LivingCanopyWalk")) && Forest::ReviewLayer(TEXT("O11CanopyAudit")) &&
        Forest::ReviewLayer(TEXT("CanopyDepth")) && Forest::ReviewLayer(TEXT("CanopyWind")) &&
        GetNetMode()==NM_Standalone && Recipe.BankEdition==0 && Recipe.ForestVersion==2 && Recipe.Seed==204)
    {
        PhaseAudit=MakeShared<Forest::FMapleReadback>();
        PhaseAudit->Custom=OrdinalRequest;
    }
    if (OrdinalRequest && (!PalmateRequest || ShoulderRequest || !Forest::SugarReview() ||
        !Forest::ReviewLayer(TEXT("LivingCanopyWalk")) || !Forest::ReviewLayer(TEXT("CanopyWind")) ||
        !Forest::ReviewLayer(TEXT("CanopyDepth")) || !Sunleaf || Recipe.Seed!=204 ||
        Recipe.ForestVersion!=2 || Recipe.BankEdition!=0)) return false;
    bool ShoulderBound=false,ShoulderRead=false;
    TArray<TPair<int32,int32>> ShoulderIndex;
    if (ShoulderRequest)
    {
        if (!Forest::ShoulderReview() || !MixedWoods || Recipe.BankEdition!=0 ||
            !Midstory || !Sunleaf || CrownFlex!=1.f || CanopyMotionDistance!=145.f ||
            (SugarRequest && !Forest::SugarReview())) return false;
        const auto* Reach=Banks.Find(203u);
        const auto* Vault=Banks.Find(202u);
        if (!Reach || Reach->Num()!=int32(Shoulder::Count) ||
            !Vault || Vault->Num()!=int32(Sugar::Count)) return false;
        const auto MatchMaples=[&](unsigned I,uint64 Id,unsigned Key)
        {
            return DisplayOrder.IsValidIndex(int32(I)) && DisplayOrder[I].Key==Id && DisplayOrder[I].Value==Key;
        };
        // Map physical carrier ordinals independently of mesh instance order.
        // No camera, registration index or transient transform selects a tree.
        const auto StageMaple=[&](const Wood::Stem& P,unsigned I,unsigned Carrier,unsigned Ordinal)
        {
            if ((P.Form!=202 && P.Form!=203) || !Physical.IsValidIndex(int32(Carrier))) return false;
            auto& Index=P.Form==203 ? ShoulderIndex : SugarIndex;
            const auto& Poses=P.Form==203 ? *Reach : *Vault;
            if (Ordinal!=unsigned(Index.Num()) || !Poses.IsValidIndex(int32(Ordinal))) return false;
            const FTransform Expected(FRotator(0.,P.Yaw,0.),FVector(P.X,P.Y,P.Z)*100.,FVector(P.Scale));
            const auto Equal=[&](const FTransform& T)
            {
                return !T.ContainsNaN() && T.GetTranslation()==Expected.GetTranslation() &&
                    T.GetRotation()==Expected.GetRotation() && T.GetScale3D()==Expected.GetScale3D();
            };
            if (!Equal(Physical[Carrier]) || !Equal(Poses[Ordinal])) return false;
            Index.Emplace(int32(I),int32(Carrier));
            return true;
        };
        ShoulderIndex.Reserve(int32(Shoulder::Count));
        SugarIndex.Reserve(int32(Sugar::Count));
        if (!Shoulder::Bind(*ValleyWorld,*Parents,*Midstory,Recipe.ForestVersion,Identity,
            unsigned(DisplayOrder.Num()),unsigned(Physical.Num()),MatchMaples,StageMaple)) return false;
    }
#endif
    AssetSeconds+=FPlatformTime::Seconds()-Registered;
    UStaticMesh* FieldVault=nullptr;
    for (const auto& Entry:Forms)
    {
        const auto& F=Entry.Value;
        FString MeshName=Forest::TreeMesh(F.Code,F.Crown);
        const double Loading=FPlatformTime::Seconds();
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Forest::ForestPath(MeshName));
        if (!Mesh || !Mesh->GetMaterial(0)) return false;
        auto* Base=Mesh->GetMaterial(0);
        auto Checked=[&](const FString& Alternative,const uint32* Expected,bool& Building) -> UStaticMesh*
        {
            auto* Test=LoadObject<UStaticMesh>(nullptr,*Forest::ForestPath(Alternative));
#if WITH_EDITOR
            Building=Test && Test->IsCompiling();
            if (Building)
                FStaticMeshCompilingManager::Get().FinishCompilation(MakeArrayView(&Test,1));
#endif
            bool Valid=Test && !Test->IsCompiling() && Test->HasValidRenderData(true) &&
                Test->GetNumLODs()==4 && Test->GetStaticMaterials().Num()==1 && Test->GetMaterial(0)==Base;
            for (int32 L=0;Valid && L<4;++L)
                Valid=Test->GetNumSections(L)==1 && Test->GetNumTriangles(L)==int32(Expected[L]);
            return Valid ? Test : nullptr;
        };
        FString Alternative;
        UStaticMesh* Split[3]={};
        if (const auto* Expected=Forest::DisplayMesh(F.Code,F.Crown,Alternative))
        {
            bool Building=false;
            if (auto* Test=Checked(Alternative,Expected,Building))
            {
                UE_LOG(LogTemp,Display,TEXT("WILDWOOD_ART approved=%s building=%d"),*Alternative,int(Building));
                Mesh=Test;
                MeshName=Alternative;
                if (Spires && F.Code==101)
                {
                    Split[0]=Mesh;
                    for (const auto& Shape:Art::SpireCrowns)
                        Split[Shape.Slot]=Checked(UTF8_TO_TCHAR(Shape.Mesh),Shape.Triangles,Building);
                    if (Split[1] && Split[2] && Forest::DisplayLayer(TEXT("WildwoodSpruceFlush")))
                    {
                        UStaticMesh* Flush[3]={};
                        for (const auto& Shape:Art::SpruceFlush)
                            Flush[Shape.Slot]=Checked(UTF8_TO_TCHAR(Shape.Mesh),Shape.Triangles,Building);
                        if (Flush[0] && Flush[1] && Flush[2])
                        {
                            for (int Slot=0;Slot<3;++Slot) Split[Slot]=Flush[Slot];
                        }
                        else UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_FLUSH fallback=Spire"));
                    }
                }
            }
            else UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_ART rejected=%s fallback=%s"),*Alternative,*MeshName);
        }
        // One complete replacement set on the same six draw lists. Keep the
        // signed species, transforms, lower support and physical carrier.
        bool FullCanopy=false;
        if (MixedWoods && HillMesh && Spires && F.Code==101 && Forest::WideCanopy())
        {
            UStaticMesh* Full[3]={};
            bool Building=false;
            for (const auto& Shape:Art::Canopy101)
                Full[Shape.Slot]=Checked(UTF8_TO_TCHAR(Shape.Mesh),Shape.Triangles,Building);
            FullCanopy=Full[0] && Full[1] && Full[2] &&
                Shapes[0].Num()+Shapes[1].Num()+Shapes[2].Num()==F.Poses.Num();
            if (FullCanopy)
                for (int Slot=0;Slot<3;++Slot) Split[Slot]=Full[Slot];
            if (FullCanopy && Digest==Verdant::CoveSelection::Wildwood.Digest &&
                Forest::ReviewLayer(TEXT("WoodlandCompetition")))
            {
                UStaticMesh* Trial[3]={};
                if (Forest::CompetitionAvailable())
                    for (const auto& Shape:Art::Competition101)
                    {
                        auto* Tree=Checked(UTF8_TO_TCHAR(Shape.Mesh),Shape.Triangles,Building);
                        if (Tree && Tree->GetPathName()==Forest::ForestPath(UTF8_TO_TCHAR(Shape.Mesh)))
                            Trial[Shape.Slot]=Tree;
                    }
                const bool CompleteSet=Trial[0] && Trial[1] && Trial[2];
                if (CompleteSet)
                    for (int Slot=0;Slot<3;++Slot) Split[Slot]=Trial[Slot];
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_COMPETITION active=%d"),int(CompleteSet));
            }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (FullCanopy && !River && Recipe.ForestVersion==2 && Digest==Verdant::CoveSelection::Wildwood.Digest &&
                Forest::ReviewLayer(TEXT("LivingCanopy")))
            {
                UStaticMesh* LivingSet[3]={};
                if (Forest::LivingAvailable())
                    for (const auto& Shape:Art::Living101)
                    {
                        auto* Tree=Checked(UTF8_TO_TCHAR(Shape.Mesh),Shape.Triangles,Building);
                        if (Tree && Tree->GetPathName()==Forest::ForestPath(UTF8_TO_TCHAR(Shape.Mesh)) &&
                            Seats::Find(Art::LivingParent(Shape.Mesh)))
                            LivingSet[Shape.Slot]=Tree;
                    }
                const bool AllLiving=LivingSet[0] && LivingSet[1] && LivingSet[2];
                if (AllLiving)
                    for (int Slot=0;Slot<3;++Slot) Split[Slot]=LivingSet[Slot];
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_LIVING active=%d"),int(AllLiving));
            }
            if (MantleRequest && FullCanopy && !River && Recipe.ForestVersion==2 &&
                Midstory && Sunleaf && CanopyMotionDistance==145.f && CrownFlex==1.f &&
                Parents->Snapshot()==Proof::Snapshot && Forest::MantleAvailable())
            {
                // Transaction on the original six groups. Do not alter admission,
                // random phase, branch seats or any pose, even on a failure.
                const auto Matches=[&](unsigned Index,uint64 Id,unsigned Key)
                {
                    return DisplayOrder.IsValidIndex(int32(Index)) && DisplayOrder[Index].Key==Id &&
                        DisplayOrder[Index].Value==Key;
                };
                const auto Exact=[&](const Wood::LivingCanopy::Entry& Item,unsigned Carrier)
                {
                    const auto& List=Item.Slope ? Hills[Item.Slot] : Shapes[Item.Slot];
                    if (!List.IsValidIndex(int32(Item.Ordinal)) ||
                        !Physical.IsValidIndex(int32(Carrier))) return false;
                    const auto& P=Item.Tree;
                    const FTransform ExpectedPose(FRotator(0.,P.Yaw,0.),
                        FVector(P.X,P.Y,P.Z)*100.,FVector(P.Scale));
                    const auto Equal=[&](const FTransform& Actual)
                    {
                        return !Actual.ContainsNaN() &&
                            Actual.GetTranslation()==ExpectedPose.GetTranslation() &&
                            Actual.GetRotation()==ExpectedPose.GetRotation() &&
                            Actual.GetScale3D()==ExpectedPose.GetScale3D();
                    };
                    const auto* ActualBody=Trunks->GetBodyInstance(NAME_None,false,int32(Carrier));
                    return ActualBody && ActualBody->IsValidBodyInstance() &&
                        Equal(List[Item.Ordinal]) && Equal(Physical[Carrier]);
                };
                const auto CompleteMantle=[&]()
                {
                    if (!Proof::Verify(*ValleyWorld,*Parents,*Midstory,Recipe.ForestVersion,
                        Identity,unsigned(DisplayOrder.Num()),unsigned(Physical.Num()),Matches,Exact)) return false;
                    UStaticMesh* Candidate[3]={};
                    static_assert(std::size(Art::Mantle101)==3);
                    for (unsigned I=0;I<3;++I)
                    {
                        const auto& Part=Art::Mantle101[I];
                        const auto& Stock=Art::Canopy101[I];
                        const auto* ParentName=Art::MantleParent(Part.Mesh);
                        if (Part.Slot!=I || Stock.Slot!=I || !ParentName ||
                            std::string_view(ParentName)!=Stock.Mesh || !Seats::Find(ParentName) || Seats::Find(ParentName)->Code!=101 ||
                            Full[I]->GetPathName()!=Forest::ForestPath(UTF8_TO_TCHAR(Stock.Mesh)) ||
                            Shapes[I].Num()!=int32(Proof::Signed[I].Count) ||
                            Hills[I].Num()!=int32(Proof::Signed[I+3].Count)) return false;
                        UStaticMesh* Model=Checked(UTF8_TO_TCHAR(Part.Mesh),Part.Triangles,Building);
                        if (!Model || Model->GetPathName()!=Forest::ForestPath(UTF8_TO_TCHAR(Part.Mesh)) ||
                            Model->IsNaniteEnabled() || Full[I]->IsNaniteEnabled() ||
                            Model->GetNegativeBoundsExtension()!=Full[I]->GetNegativeBoundsExtension() ||
                            Model->GetPositiveBoundsExtension()!=Full[I]->GetPositiveBoundsExtension() ||
                            !Model->GetRenderData() || !Full[I]->GetRenderData()) return false;
                        for (int32 L=0;L<4;++L)
                            if (Part.Triangles[L]!=Stock.Triangles[L] ||
                                Model->GetNumVertices(L)>Full[I]->GetNumVertices(L) ||
                                Model->GetRenderData()->ScreenSize[L].GetValue()!=
                                Full[I]->GetRenderData()->ScreenSize[L].GetValue()) return false;
                        Candidate[I]=Model;
                    }
                    for (int32 I=0;I<3;++I) Split[I]=Candidate[I];
                    return true;
                };
                MantleActive=CompleteMantle();
            }
#endif
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_CANOPY complete=%d ordinary=%d hillside=%d"),
                int(FullCanopy),F.Poses.Num(),Hills[0].Num()+Hills[1].Num()+Hills[2].Num());
        }
        AssetSeconds+=FPlatformTime::Seconds()-Loading;
        const int Family=F.Code<200 ? 0 : F.Code<300 ? 1 : 2;
        const bool Moving=Bend && F.Code!=201 && F.Code!=301;
        UMaterialInterface* TreeParent=F.Code<200 ? Needles : Base;
        if (Moving) TreeParent=WindMasters[Family];
        auto* Mat=UMaterialInstanceDynamic::Create(TreeParent,this);
        if (!Mat) return false;
        if (F.Code<200 || Moving) Mat->CopyMaterialUniformParameters(Base);
        if (Moving) ++MovingGroups[Family];
        Mat->SetScalarParameterValue(TEXT("Response"),1.f);
        WoodlandWind.Add(Mat);
        auto Submit=[&](UStaticMesh* Display,const TArray<FTransform>& SourceRows,unsigned DisplayKey)
        {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            TArray<FTransform> StudyRows;
            if (Measure)
            {
                if (!LocalRegions || !AgeInputs.Contains(DisplayKey) ||
                    AgeInputs[DisplayKey].Num()!=SourceRows.Num() || !Display->GetRenderData()) return false;
                const auto& Positions=Display->GetRenderData()->LODResources[0].VertexBuffers.PositionVertexBuffer;
                double Tip=0.,Width=0.;
                if (!Positions.GetNumVertices() || !Positions.GetVertexData()) return false;
                for (uint32 K=0;K<Positions.GetNumVertices();++K)
                {
                    const auto V=Positions.VertexPosition(K);
                    Tip=FMath::Max(Tip,double(V.Z));
                    Width=FMath::Max(Width,double(V.Size2D()));
                }
                if (!(Tip>100. && Tip<3000.)) return false;
                StudyRows=SourceRows;
                for (int32 K=0;K<StudyRows.Num();++K)
                {
                    const auto& G=AgeInputs[DisplayKey][K];
                    auto& Pose=StudyRows[K];
                    const auto Pos=Pose.GetLocation()*.01;
                    const auto Patch=LocalRegions->At(*ValleyWorld,*Parents,Pos.X,Pos.Y,RegionalProfiles());
                    if (!Patch || FVector::Dist(Pos,G.Root)>.001) return false;
                    const double U=double(Coast::Scramble(uint32(G.Id)^uint32(G.Id>>32)^0xad71a3u))/4294967296.;
                    const double Room=Verdant::Ecoregions::LivingCanopy::Release(*Patch);
                    const double Weight=Room*(1.-Coast::Ramp(.37,.76,G.Exposure))*
                        (1.-Coast::Ramp(35.,66.,Pos.Z));
                    const bool CanRise=F.Code==101 || F.Code==202 || F.Code==203 || F.Code==302;
                    double H=1.,R=1.;
                    if (AgeArm>0 && AgeArm<5 && CanRise && Patch->Opening<.48 && Weight>.34)
                    {
                        const double Rank=.66*U+.19*G.Maturity+.15*Weight;
                        if (AgeArm<=2)
                        {
                            if (Rank>.46) R=H=AgeArm==1 ? 1.5 : 2.;
                        }
                        else if (Rank>.29)
                        {
                            const bool Elder=Rank>.82;
                            const double Strength=Coast::Ramp(.31,.78,Weight);
                            const double Rise=Rank<.47 ? .28 : Elder ? 1.94 : .96;
                            const double Extra=AgeArm==4 ? (Elder ? .58 : .42) : 0.;
                            H=1.+Strength*(Rise+Extra+.23*(G.Maturity-.5));
                            R=1.+Strength*((Rise+Extra)*(F.Code==101 ? 1.26 : 1.08)+.12*U);
                        }
                    }
                    const double Old=Pose.GetScale3D().Z;
                    Pose.SetScale3D(FVector(Old*R,Old*R,Old*H));
                    UE_LOG(LogTemp,Display,TEXT("AGE_ROW arm=%d key=%u id=%llu form=%u mesh=%s xy=%.2f,%.2f base=%.4f scale=%.5f top=%.4f radius=%.4f m=%.3f exp=%.3f room=%.3f"),
                        AgeArm,DisplayKey,G.Id,F.Code,*Display->GetName(),Pos.X,Pos.Y,Tip*.01,Old,
                        Tip*.01*Old*H,Width*.01*Old*R,G.Maturity,G.Exposure,Weight);
                }
            }
            const auto& Rows=Measure ? StudyRows : SourceRows;
#else
            const auto& Rows=SourceRows;
#endif
            TArray<double> LanternHeights;
            if (LanternComparison) LanternHeights.Init(0.,Rows.Num());
            if (HighCanopy && (F.Code==101 || DisplayKey==11202 || DisplayKey==11203))
            {
                const auto* Ages=AgeInputs.Find(DisplayKey);
                if (!Moving || !Ages || Ages->Num()!=Rows.Num()) return false;
                const bool Evergreen=F.Code==101;
                const auto& Shape=Spruce->GetBodySetup()->AggGeom.SphylElems[0];
                TArray<FTransform> Crowns;
                for (int32 K=0;K<Rows.Num();++K)
                {
                    const auto& G=(*Ages)[K];
                    const auto& StemPose=Rows[K];
                    const auto Site=LocalRegions->At(*ValleyWorld,*Parents,G.Root.X,G.Root.Y,RegionalProfiles());
                    if (!Site || Site->Opening>=.40 || Site->RecentGap>.24) continue;
                    const double U=double(Coast::Scramble(uint32(G.Id)^uint32(G.Id>>32)^0xad71a3u))/4294967296.;
                    const double Room=Verdant::Ecoregions::LivingCanopy::Release(*Site)*
                        (1.-Coast::Ramp(.37,.76,G.Exposure))*(1.-Coast::Ramp(35.,66.,G.Root.Z));
                    const double Rank=.66*U+.19*G.Maturity+.15*Room;
                    if (Room<.40 || Rank<.43 || G.Maturity<.24 || (LanternComparison && !LanternGiants.Contains(G.Id))) continue;
                    const double Strength=Coast::Ramp(.31,.80,Room);
                    const double H=.74+Strength*(.18+.24*U+(Rank>.82 ? .28 : 0.));
                    const double R=.82+Strength*(.19+.15*U);
                    // The shared joint remains fixed when the tip grows.
                    const FVector Socket(4.,-2.,303.);
                    const FVector Scale=StemPose.GetScale3D()*FVector(R,R,H);
                    const auto Q=StemPose.GetRotation();
                    const FTransform Leader(Q,StemPose.TransformPosition(Socket)-Q.RotateVector(Scale*Socket),Scale);
                    double TargetCm=Leader.TransformPosition(FVector(0.,0.,Evergreen?2273.57:2223.80)).Z-StemPose.GetLocation().Z;
                    if (LanternComparison)
                    {
                        TargetCm=2900.+400.*Coast::Ramp(.68,.96,Rank);
                        if (!FMath::IsFinite(TargetCm) || TargetCm<=0.) return false;
                        LanternHeights[K]=TargetCm;
                        ++LanternTallCount; LanternTallTotal+=TargetCm; LanternTallMax=FMath::Max(LanternTallMax,TargetCm);
                    }
                    if (Highwood) Crowns.Add(Leader);
                    // Query only the central wood. Leaves never block a walker or catch a hook.
                    const FVector Bottom=StemPose.TransformPosition(FVector(4.,-2.,418.));
                    const FVector Top=LanternComparison ? FVector(Bottom.X,Bottom.Y,StemPose.GetLocation().Z+TargetCm*(Evergreen?.64:.59)) : Leader.TransformPosition(FVector(4.,-2.,Evergreen?1480.:1310.));
                    const double Width=10.*Scale.X/Shape.Radius;
                    const FVector ProxyScale(Width,Width,(Top.Z-Bottom.Z)/(Shape.Length+2.*Shape.Radius));
                    HighContacts.Emplace(Q,(Bottom+Top)*.5-Q.RotateVector(ProxyScale*Shape.Center),ProxyScale);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (Measure) UE_LOG(LogTemp,Display,TEXT("HIGHWOOD_ROW id=%llu key=%u top=%.4f rank=%.3f"),
                        G.Id,DisplayKey,(Leader.TransformPosition(FVector(0.,0.,Evergreen?2273.57:2223.80)).Z-StemPose.GetLocation().Z)*.01,Rank);
#endif
                }
                if (Crowns.Num())
                {
                    auto* Tips=Make(HighArt[Evergreen ? 0 : 1]);
                    Tips->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Tips->SetMaterial(0,Mat);
                    Tips->SetCastShadow(true);
                    Tips->SetEvaluateWorldPositionOffset(true);
                    Tips->SetLODDistanceScale(1.15f);
                    Tips->SetBoundsScale(1.08f);
                    Tips->SetCullDistances(33000,41000);
                    Tips->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt(CanopyMotionDistance*100.f));
                    Tips->InstancingRandomSeed=int32(Coast::Scramble(DisplayKey^0x713ab53u)&0x7ffffffeu)+1;
                    Meter->Grow(Crowns,true);
                    Tips->AddInstances(Crowns,false,false,false);
                    Tips->ComponentTags.AddUnique(FName(TEXT("HighwoodDisplay")));
                    Tips->RegisterComponent();
                    if (!Tips->IsRegistered() || Tips->GetInstanceCount()!=Crowns.Num()) return false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (Measure)
                    {
                        const auto& Levels=Tips->GetStaticMesh()->GetRenderData()->LODResources;
                        for (int32 L=0;L<Levels.Num();++L)
                        {
                            const auto& Level=Levels[L];
                            const auto* Sdf=Level.DistanceFieldData;
                            int32 Shadow=0;
                            for (const auto& Section:Level.Sections) Shadow+=int32(Section.bCastShadow);
                            UE_LOG(LogTemp,Display,TEXT("WOOD_LIGHT mesh=%s lod=%d cast=%d dynamic=%d df=%d indirect=%d far=%d sdf=%d cards=%d sections=%d shadow=%d"),
                                *GetNameSafe(Tips->GetStaticMesh()),L,int(Tips->CastShadow),int(Tips->bCastDynamicShadow),
                                int(Tips->bAffectDistanceFieldLighting),int(Tips->bAffectDynamicIndirectLighting),int(Tips->bCastFarShadow),
                                int(Sdf && Sdf->IsValid()),int(Level.CardRepresentationData!=nullptr),Level.Sections.Num(),Shadow);
                        }
                    }
#endif
                    UE_LOG(LogTemp,Display,TEXT("HIGHWOOD_GROUP key=%u n=%d"),DisplayKey,Crowns.Num());
                }
            }
            if (Meter) Meter->Grow(Rows,false);
            auto* Group=Make(Display);
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetMaterial(0,Mat);
            Group->SetCastShadow(true);
            Group->SetEvaluateWorldPositionOffset(true);
            Group->SetLODDistanceScale(.72f);
            Group->SetBoundsScale(1.08f);
            Group->SetCullDistances(28000,35000);
            Group->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt(100.f*FMath::Clamp(CanopyMotionDistance,0.f,350.f)));
            Group->InstancingRandomSeed=int32(Coast::Scramble(uint32(Recipe.Seed)^DisplayKey)&0x7ffffffeu)+1;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            const int32 SourceSeed=Group->InstancingRandomSeed;
            const bool PhaseGroup=OrdinalRequest && Moving && Family==1;
            if (PhaseGroup)
            {
                if (!Forest::FMapleCalibration::Populate(*Group,Rows)) return false;
            }
            else
#endif
            {
                Group->AddInstances(Rows,false,false,false);
            }
            Group->RegisterComponent();
            if (!Group->IsRegistered() || Group->GetInstanceCount()!=Rows.Num()) return false;
            Verdant::Lantern::Record(FString::Printf(TEXT("canonical_form%u"),F.Code),Display->GetPathName(),Rows);
            if (LanternComparison)
            {
                const auto* Ages=AgeInputs.Find(DisplayKey);
                if (!Ages || Ages->Num()!=Rows.Num()) return false;
                TArray<uint64> ParentIds; ParentIds.Reserve(Ages->Num());
                for (const auto& Age:*Ages) ParentIds.Add(Age.Id);
                if (!ReplaceLanternBatch(*Group,F.Code,LanternHeights,ParentIds)) return false;
            }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Forest::ReviewLayer(TEXT("CanopyDepth")))
                Group->ComponentTags.AddUnique(FName(TEXT("MainStandDisplay")));
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            // Diagnostic only. The aggregate timer includes these reads. No flush or forced LOD.
            static const bool PriceCanopy=Verdant::Wildwood::ReviewLayer(TEXT("O11CanopyAudit"));
            if (PriceCanopy)
            {
                const bool ReadReach=ShoulderRequest && DisplayKey==Shoulder::Group;
                const bool ReadVault=(ShoulderRequest || SugarBound) && DisplayKey==Sugar::Group;
                if ((ReadReach && (!ShoulderBound || F.Code!=203)) ||
                    (ReadVault && (SugarBound!=SugarRequest || F.Code!=202))) return false;
                uint32 PoseCrc=0;
                int32 ReadCount=0;
                for (int32 Index=0;Index<Rows.Num();++Index)
                {
                    FTransform ActualPose;
                    if (!Group->GetInstanceTransform(Index,ActualPose,false) || ActualPose.ContainsNaN()) break;
                    if (ReadReach || ReadVault)
                    {
                        const auto& Indices=ReadReach ? ShoulderIndex : SugarIndex;
                        if (!Indices.IsValidIndex(Index) || !Spruce->GetBodySetup() ||
                            (ShoulderRequest && (Trunks->GetStaticMesh()!=Spruce.Get() || !Trunks->IsRegistered()))) return false;
                        const auto& Geo=Spruce->GetBodySetup()->AggGeom;
                        if (Geo.SphylElems.Num()!=1 || Geo.GetElementCount()!=1 ||
                            !Trunks->IsQueryCollisionEnabled() || Trunks->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
                            !GetActorScale3D().Equals(FVector::OneVector,.00001)) return false;
                        const auto& Ref=Indices[Index];
                        const auto P=Parents->Parent(Ref.Key);
                        const auto* Body=Trunks->GetBodyInstance(NAME_None,false,Ref.Value);
                        if (!P || !Body || !Body->IsValidBodyInstance() || P->Form!=F.Code ||
                            !Body->Scale3D.Equals(FVector(P->Scale),.00001)) return false;
                        const auto& Shape=Geo.SphylElems[0];
                        const auto Local=(ActualPose*Group->GetComponentTransform()).GetRelativeTransform(GetActorTransform());
                        auto Actual=Body->GetUnrealWorldTransform().GetRelativeTransform(GetActorTransform());
                        Actual.SetScale3D(Body->Scale3D);
                        const auto Axis=Actual.TransformVectorNoScale(Shape.Rotation.RotateVector(FVector::UpVector));
                        const auto Vec=[](const FVector& V)->Wood::PlantContact::Vector{return {V.X,V.Y,V.Z};};
                        const Wood::BankStand::Mounted Mount{
                            {P->Id,P->Form,Vec(Local.GetLocation()*.01),Vec(Local.GetScaledAxis(EAxis::X)),
                             Vec(Local.GetScaledAxis(EAxis::Y)),Vec(Local.GetScaledAxis(EAxis::Z))},
                            Vec(Actual.TransformPosition(Shape.Center)*.01),Vec(Axis),
                            .01*Shape.Radius*Body->Scale3D.X,.01*(Shape.Length+2.*Shape.Radius)*Body->Scale3D.Z};
                        if (!Wood::BankStand::Aligned(*P,Mount)) return false;
                    }
                    const FMatrix ActualMatrix=ActualPose.ToMatrixWithScale();
                    PoseCrc=FCrc::MemCrc32(ActualMatrix.M,int32(sizeof(ActualMatrix.M)),PoseCrc);
                    ++ReadCount;
                }
                int32 BeginFade=0,EndFade=0;
                Group->GetCullDistances(BeginFade,EndFade);
                const bool Same=Group->GetStaticMesh()==Display && Group->GetMaterial(0)==Mat;
                if (PhaseGroup && (!Same || TreeParent!=WindMasters[1] || ReadCount!=Rows.Num() ||
                    !Calibration.Read(*Group,DisplayKey,PoseCrc,SourceSeed))) return false;
                if (SurveyInputs && Same && ReadCount==Rows.Num() && !SurveyInputs->Draws.Contains(DisplayKey))
                    SurveyInputs->Draws.Add(DisplayKey,Forest::FUpperInputs::FSource{Group,Display,Mat});
                if (PhaseAudit && Moving && Family==1)
                    PhaseAudit->Draws.Add(Forest::FMapleReadback::FDraw{
                        Group,Display,Mat,DisplayKey,SourceSeed,Rows.Num(),{},{}});
                if (MantleActive && F.Code==101)
                {
                    unsigned Slot=3;
                    for (const auto& Part:Art::Mantle101)
                        if (Part.Slot<3 && Display==Split[Part.Slot] && Display->GetName()==UTF8_TO_TCHAR(Part.Mesh))
                            Slot=Part.Slot;
                    if (!MantleRead.Accept(DisplayKey,unsigned(Rows.Num()),unsigned(ReadCount),PoseCrc,Slot,
                        Same && TreeParent==WindMasters[0] && Group->CastShadow &&
                        Group->GetCollisionEnabled()==ECollisionEnabled::NoCollision &&
                        Group->bEvaluateWorldPositionOffset && Group->GetWorldPositionOffsetDisableDistance()==14500 &&
                        BeginFade==28000 && EndFade==35000 && Group->GetLODDistanceScale()==.72f &&
                        Group->BoundsScale==1.08f)) return false;
                }
                if (ReadReach || ReadVault)
                {
                    bool& Confirmed=ReadReach ? ShoulderRead : SugarRead;
                    const auto Count=ReadReach ? Shoulder::Count : Sugar::Count;
                    const auto Pose=ReadReach ? Shoulder::Pose : Sugar::Pose;
                    if (Confirmed || !Same || Rows.Num()!=int32(Count) || ReadCount!=Rows.Num() ||
                        PoseCrc!=Pose || TreeParent!=WindMasters[1] || !Group->CastShadow ||
                        Group->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
                        !Group->bEvaluateWorldPositionOffset || Group->GetWorldPositionOffsetDisableDistance()!=14500 ||
                        BeginFade!=28000 || EndFade!=35000 || Group->GetLODDistanceScale()!=.72f ||
                        Group->BoundsScale!=1.08f) return false;
                    Confirmed=true;
                }
                const auto* Render=Display->IsCompiling() ? nullptr : Display->GetRenderData();
                const int32 Tiers=Render ? Render->LODResources.Num() : 0;
                FString Geometry;
                for (int32 Tier=0;Tier<Tiers && Tier<4;++Tier)
                    Geometry+=FString::Printf(TEXT("%s%d,%d,%d,%.8f"),Tier ? TEXT("|") : TEXT(""),
                        Display->GetNumVertices(Tier),Display->GetNumTriangles(Tier),Display->GetNumSections(Tier),
                        double(Render->ScreenSize[Tier].GetValue()));
                const auto Extent=Display->GetExtendedBounds().BoxExtent;
                const auto PadLo=Display->GetNegativeBoundsExtension();
                const auto PadHi=Display->GetPositiveBoundsExtension();
                UE_LOG(LogTemp,Display,TEXT("O11_CANOPY seed=%d version=%d key=%u code=%u mesh=%s parent=%s n=%d read=%d pose=%08x same=%d shadow=%d collision=%d wpo=%d stop=%d fade=%d,%d scale=%.6f bounds=%.6f extent=%.4f,%.4f,%.4f lo=%.4f,%.4f,%.4f hi=%.4f,%.4f,%.4f nanite=%d tiers=%d geometry=%s"),
                    int32(Recipe.Seed),int32(Recipe.ForestVersion),DisplayKey,unsigned(F.Code),
                    *Display->GetName(),*TreeParent->GetName(),Rows.Num(),ReadCount,PoseCrc,int32(Same),
                    int32(Group->CastShadow),int32(Group->GetCollisionEnabled()!=ECollisionEnabled::NoCollision),
                    int32(Group->bEvaluateWorldPositionOffset),Group->GetWorldPositionOffsetDisableDistance(),
                    BeginFade,EndFade,double(Group->GetLODDistanceScale()),double(Group->BoundsScale),
                    Extent.X,Extent.Y,Extent.Z,PadLo.X,PadLo.Y,PadLo.Z,PadHi.X,PadHi.Y,PadHi.Z,
                    int32(Display->IsNaniteEnabled()),Tiers,*Geometry);
            }
#endif
            if (River)
            {
                const auto& ShapesOnBody=Spruce->GetBodySetup()->AggGeom.SphylElems;
                if (ShapesOnBody.Num()!=1 || Spruce->GetBodySetup()->AggGeom.GetElementCount()!=1 ||
                    !Trunks->IsQueryCollisionEnabled() || Trunks->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
                    !GetActorScale3D().Equals(FVector::OneVector,.00001)) return false;
                const auto& Shape=ShapesOnBody[0];
                const auto Vec=[](const FVector& V)->Wood::PlantContact::Vector{return {V.X,V.Y,V.Z};};
                for (const auto& At:RiverRows)
                {
                    if (At.Group!=DisplayKey) continue;
                    const auto& P=At.Site->Row.Tree;
                    FTransform Shown;
                    const auto* Body=Trunks->GetBodyInstance(NAME_None,false,At.Body);
                    if (!Body || !Body->IsValidBodyInstance() || !Group->GetInstanceTransform(At.Visual,Shown,true) ||
                        !Body->Scale3D.Equals(FVector(P.Scale),.00001)) return false;
                    const auto Local=Shown.GetRelativeTransform(GetActorTransform());
                    auto Actual=Body->GetUnrealWorldTransform().GetRelativeTransform(GetActorTransform());
                    Actual.SetScale3D(Body->Scale3D);
                    const auto Axis=Actual.TransformVectorNoScale(Shape.Rotation.RotateVector(FVector::UpVector));
                    const Wood::BankStand::Mounted Mount{
                        {P.Id,P.Form,Vec(Local.GetLocation()*.01),Vec(Local.GetScaledAxis(EAxis::X)),
                         Vec(Local.GetScaledAxis(EAxis::Y)),Vec(Local.GetScaledAxis(EAxis::Z))},
                        Vec(Actual.TransformPosition(Shape.Center)*.01),Vec(Axis),
                        .01*Shape.Radius*Body->Scale3D.X,.01*(Shape.Length+2.*Shape.Radius)*Body->Scale3D.Z};
                    if (!Wood::BankStand::Aligned(P,Mount)) return false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (Check) Check->Rows.Add(RiverSurvey::FRow{P,Group,Display,At.Body,At.Visual,{}});
#endif
                    ++ConfirmedRiverRows;
                    UE_LOG(LogTemp,Display,TEXT("WOODLAND_RIVER_SITE id=%llu form=%u side=%d xyz=%.4f,%.4f,%.4f axis_m=%.4f along_m=%.4f grade=%.4f"),
                        uint64(P.Id),P.Form,At.Site->Section.Side,P.X,P.Y,P.Z,At.Site->Section.Distance,
                        At.Site->Section.Along,At.Site->Ground.Grade);
                }
            }
            if (MixedWoods)
            {
                const auto* Profile=Seats::Find(TCHAR_TO_UTF8(*Display->GetName()));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (MantleActive && F.Code==101)
                {
                    const auto* Old=Art::MantleParent(TCHAR_TO_UTF8(*Display->GetName()));
                    if (!Old) return false;
                    Profile=Seats::Find(Old);
                    if (!Profile || Profile->Code!=101) return false;
                }
                if (SugarBound && DisplayKey==Sugar::Group)
                {
                    const auto* Original=Hill::BankFor(202);
                    const auto* Name=PalmateRequest ? Hill::PalmateParent(TCHAR_TO_UTF8(*Display->GetName())) :
                        Hill::SugarLiftParent(TCHAR_TO_UTF8(*Display->GetName()));
                    if (!SugarRead || !Name || !Original || std::string_view(Name)!=Original->Mesh) return false;
                    Profile=Seats::Find(Name);
                    if (!Profile || Profile->Code!=202) return false;
                }
                if (ShoulderBound && DisplayKey==Shoulder::Group)
                {
                    const auto* Original=Hill::ShoulderParent(TCHAR_TO_UTF8(*Display->GetName()));
                    if (!ShoulderRead || !Original || std::string_view(Original)!=Hill::ScaffoldReach.Mesh) return false;
                    Profile=Seats::Find(Original);
                    if (!Profile || Profile->Code!=203) return false;
                }
                if (!Profile && F.Code==101 && Forest::ReviewLayer(TEXT("LivingCanopy")))
                    if (const char* ParentName=Art::LivingParent(TCHAR_TO_UTF8(*Display->GetName())))
                        Profile=Seats::Find(ParentName);
#endif
                if (FieldVault && Display==FieldVault && DisplayKey==11202u && F.Code==202)
                    Profile=Seats::Find(Hill::BankFor(202)->Mesh);
                Profiles.Add(DisplayKey,Profile && Profile->Code==F.Code ? uint8(Profile-Seats::Forms) : uint8(255));
            }
            return true;
        };
        if (F.Code==101 && HillMesh)
        {
            if (HillMesh->GetMaterial(0)!=Base) return false;
            for (int I=0;I<3;++I)
            {
                if (Hills[I].IsEmpty()) continue;
                bool Building=false;
                auto* Tree=FullCanopy ? Split[I] : I==0 ? HillMesh : Checked(UTF8_TO_TCHAR(Hill::Hillwood[I-1].Mesh),
                    Hill::Hillwood[I-1].Triangles,Building);
                if (!Tree || !Submit(Tree,Hills[I],HillKey(I))) return false;
                UE_LOG(LogTemp,Display,TEXT("WILDWOOD_HILLSIDE mesh=%s count=%d"),*Tree->GetName(),Hills[I].Num());
            }
        }
        if (const auto* Poses=Banks.Find(F.Code))
        {
            const auto* Profile=Hill::BankFor(F.Code);
            if (!Profile || Base->GetName()!=UTF8_TO_TCHAR(Profile->Material)) return false;
            bool Building=false;
            auto* Tree=Checked(UTF8_TO_TCHAR(Profile->Mesh),Profile->Triangles,Building);
            const bool UseField=F.Code==202 && Forest::FieldVault() && Digest==0x845b1ddbu &&
                Recipe.BankEdition==0 && Identity==0x2f28620e5b94821dull &&
                Parents->Count()==8922 && Physical.Num()==8594 &&
#if WITH_EDITOR
                Parents->Snapshot()==0x7a44f0a524e30890ull;
#else
                Parents->Snapshot()==0x37f8dcdcd38c090eull;
#endif
            bool SelectVault=UseField;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            SelectVault=SelectVault || (SugarRequest && Forest::SugarReview());
#endif
            if (SelectVault && F.Code==202 && MixedWoods && !River && Midstory && Sunleaf &&
                Tree && Moving && CrownFlex==1.f && CanopyMotionDistance==145.f)
            {
                // Compare one complete hillside display only. Do not alter the
                // per-family ordinary variants, registration order or random seed.
                const auto PrepareSugar=[&]() -> UStaticMesh*
                {
                    const auto* Replacement=&Hill::Palmate;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (SugarBound) return nullptr;
                    if (!UseField && !PalmateRequest) Replacement=&Hill::SugarLift;
#endif
                    const auto& Next=*Replacement;
                    const auto UsesNanite=[](const UStaticMesh* Mesh)
                    {
#if WITH_EDITOR
                        return Mesh->IsNaniteEnabled();
#else
                        // Cooked builds retain the render resources, not the editor build settings.
                        return Mesh->HasValidNaniteData();
#endif
                    };
                    const bool LowShoot=Replacement==&Hill::Palmate;
                    if (Poses->Num()!=955 ||
                        std::string_view(Profile->Mesh)!="SM_Bankwood_Vault" || UsesNanite(Tree) ||
                        Tree->GetPathName()!=Forest::ForestPath(UTF8_TO_TCHAR(Profile->Mesh)) ||
                        !Seats::Find(Profile->Mesh) || Seats::Find(Profile->Mesh)->Code!=202 ||
                        TreeParent!=WindMasters[1] || !Tree->GetRenderData()) return nullptr;
                    const auto* Alias=Hill::PalmateParent(Next.Mesh);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (!LowShoot) Alias=Hill::SugarLiftParent(Next.Mesh);
#endif
                    if (!Alias || std::string_view(Alias)!=Profile->Mesh ||
                        std::string_view(Next.Mesh)!=(LowShoot ? "SM_Palmate_Vault" : "SM_SugarLift_Vault") ||
                        Next.Limits.Code!=202 ||
                        std::string_view(Next.Material)!=Profile->Material) return nullptr;
                    const FString Name=UTF8_TO_TCHAR(Next.Mesh);
                    const auto Path=Forest::ForestPath(Name);
                    if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path))) return nullptr;
                    auto* Selected=Checked(Name,Next.Triangles,Building);
                    if (!Selected || Selected->GetPathName()!=Path || UsesNanite(Selected) ||
                        Selected->GetNegativeBoundsExtension()!=Tree->GetNegativeBoundsExtension() ||
                        Selected->GetPositiveBoundsExtension()!=Tree->GetPositiveBoundsExtension() ||
                        !Selected->GetRenderData()) return nullptr;
                    if (LowShoot)
                    {
                        // An unchanged pad alone does not preserve culling or LOD decisions.
                        const auto BeforeBounds=Tree->GetExtendedBounds();
                        const auto AfterBounds=Selected->GetExtendedBounds();
                        if (!AfterBounds.Origin.Equals(BeforeBounds.Origin,.0001) ||
                            !AfterBounds.BoxExtent.Equals(BeforeBounds.BoxExtent,.0001) ||
                            !FMath::IsNearlyEqual(double(AfterBounds.SphereRadius),double(BeforeBounds.SphereRadius),.0001))
                            return nullptr;
                    }
                    for (int32 I=0;I<4;++I)
                    {
                        // Checked already requires the exact triangle counts at every tier.
                        // Only the separately authored low shoot may exceed stock at L1.
                        if (LowShoot)
                        {
                            if (Selected->GetNumVertices(I)!=int32(Hill::PalmateVertices[I])) return nullptr;
                        }
                        else if (Next.Triangles[I]!=Profile->Triangles[I] ||
                            Selected->GetNumVertices(I)>Tree->GetNumVertices(I)) return nullptr;
                        if (Selected->GetRenderData()->ScreenSize[I].GetValue()!=
                            Tree->GetRenderData()->ScreenSize[I].GetValue()) return nullptr;
                    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (UseField) return Selected;
                    const auto Match=[&](unsigned I,uint64 Id,unsigned Key)
                    {
                        return DisplayOrder.IsValidIndex(int32(I)) && DisplayOrder[I].Key==Id &&
                            DisplayOrder[I].Value==Key;
                    };
                    const auto Stage=[&](const Wood::Stem& P,unsigned I,unsigned Carrier,unsigned Ordinal)
                    {
                        if (!Physical.IsValidIndex(int32(Carrier)) || Ordinal!=unsigned(SugarIndex.Num()) ||
                            !Poses->IsValidIndex(int32(Ordinal))) return false;
                        const FTransform Expected(FRotator(0.,P.Yaw,0.),FVector(P.X,P.Y,P.Z)*100.,FVector(P.Scale));
                        const auto Equal=[&](const FTransform& T)
                        {
                            return !T.ContainsNaN() && T.GetTranslation()==Expected.GetTranslation() &&
                                T.GetRotation()==Expected.GetRotation() && T.GetScale3D()==Expected.GetScale3D();
                        };
                        if (!Equal(Physical[Carrier]) || !Equal((*Poses)[Ordinal])) return false;
                        SugarIndex.Emplace(int32(I),int32(Carrier));
                        return true;
                    };
                    SugarIndex.Reserve(int32(Sugar::Count));
                    if (!ShoulderRequest && !Sugar::Bind(*ValleyWorld,*Parents,*Midstory,Recipe.ForestVersion,
                        Identity,unsigned(DisplayOrder.Num()),unsigned(Physical.Num()),Match,Stage)) return nullptr;
#endif
                    return Selected;
                };
                if (auto* Bound=PrepareSugar())
                {
                    Tree=Bound;
                    if (UseField) FieldVault=Bound;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    else SugarBound=true;
#endif
                }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                else SugarIndex.Reset();
#endif
            }
            if (Tree && MixedWoods && F.Code==203 && Forest::UprightMaple())
            {
                const auto& Candidate=Hill::ScaffoldReach;
                const FString Name=UTF8_TO_TCHAR(Candidate.Mesh);
                // Identical tier counts. Only accept this model with its own leaf seats.
                if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Forest::ForestPath(Name))))
                {
                    auto* Test=Checked(Name,Candidate.Triangles,Building);
                    const auto* Points=Seats::Find(Candidate.Mesh);
                    if (Test && Test->GetPathName()==Forest::ForestPath(Name) && Points && Points->Code==F.Code)
                        Tree=Test;
                }
            }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (ShoulderRequest && F.Code==202 && (!Tree || SugarBound!=SugarRequest ||
                (!SugarRequest && Tree->GetPathName()!=Forest::ForestPath(TEXT("SM_Bankwood_Vault"))))) return false;
            if (ShoulderRequest && F.Code==203)
            {
                // A30 Reach is a different display. A111 requires the approved
                // Scaffold on this exact group before inspecting its alternative.
                const auto& Stock=Hill::ScaffoldReach;
                const auto& Next=Hill::Shoulder;
                const auto* Alias=Hill::ShoulderParent(Next.Mesh);
                const auto* Seat=Seats::Find(Stock.Mesh);
                if (!Tree || ShoulderBound || !Moving || TreeParent!=WindMasters[1] ||
                    Poses->Num()!=int32(Shoulder::Count) || !Seat || Seat->Code!=203 ||
                    std::string_view(Stock.Mesh)!="SM_Scaffold_Reach" ||
                    Tree->GetPathName()!=Forest::ForestPath(UTF8_TO_TCHAR(Stock.Mesh)) ||
                    !Alias || std::string_view(Alias)!=Stock.Mesh || Next.Limits.Code!=203 ||
                    std::string_view(Next.Mesh)!="SM_Shoulder_Reach" ||
                    std::string_view(Next.Material)!=Stock.Material || Tree->IsNaniteEnabled() ||
                    !Tree->GetRenderData()) return false;
                const FString Name=UTF8_TO_TCHAR(Next.Mesh);
                const auto Path=Forest::ForestPath(Name);
                if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path))) return false;
                auto* Selected=Checked(Name,Next.Triangles,Building);
                const FVector Pad(35.,35.,8.);
                if (!Selected || Selected->GetPathName()!=Path || Selected->IsNaniteEnabled() ||
                    !Selected->GetRenderData() || Tree->GetNegativeBoundsExtension()!=Pad ||
                    Tree->GetPositiveBoundsExtension()!=Pad || Selected->GetNegativeBoundsExtension()!=Pad ||
                    Selected->GetPositiveBoundsExtension()!=Pad) return false;
                const auto Before=Tree->GetExtendedBounds();
                const auto After=Selected->GetExtendedBounds();
                if (!After.Origin.Equals(Before.Origin,.0001) ||
                    !After.BoxExtent.Equals(Before.BoxExtent,.0001) ||
                    !FMath::IsNearlyEqual(double(After.SphereRadius),double(Before.SphereRadius),.0001)) return false;
                for (int32 I=0;I<4;++I)
                    if (Stock.Triangles[I]!=Shoulder::Triangles[I] || Next.Triangles[I]!=Stock.Triangles[I] ||
                        Tree->GetNumVertices(I)!=int32(Shoulder::Vertices[I]) ||
                        Selected->GetNumVertices(I)!=int32(Shoulder::Vertices[I]) ||
                        Tree->GetRenderData()->ScreenSize[I].GetValue()!=Shoulder::Screen[I] ||
                        Selected->GetRenderData()->ScreenSize[I].GetValue()!=Shoulder::Screen[I]) return false;
                Tree=Selected;
                ShoulderBound=true;
            }
#endif
            if (!Tree || !Submit(Tree,*Poses,11000u+F.Code)) return false;
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_HILLSIDE mesh=%s count=%d"),*Tree->GetName(),Poses->Num());
            Banks.Remove(F.Code);
        }
        const bool Vary=Spires && F.Code==101;
        bool Complete=Vary && Split[0] && Split[1] && Split[2] &&
            Shapes[0].Num()+Shapes[1].Num()+Shapes[2].Num()==F.Poses.Num();
        if (Complete)
        {
            const int32 Before=Generated.Num();
            for (int Slot=0;Slot<3;++Slot)
                if (!Shapes[Slot].IsEmpty() && !Submit(Split[Slot],Shapes[Slot],Entry.Key+Slot))
                {
                    Complete=false;
                    break;
                }
            if (!Complete)
            {
                for (int32 K=Before;K<Generated.Num();++K) Generated[K]->DestroyComponent();
                Generated.SetNum(Before);
            }
        }
        if (Complete)
        {
            Certified=FullCanopy;
            for (int Slot=0;Slot<3;++Slot)
                UE_LOG(LogTemp,Display,TEXT("WILDWOOD_CROWNS slot=%d mesh=%s count=%d"),Slot,*Split[Slot]->GetName(),Shapes[Slot].Num());
        }
        else
        {
            if (FullCanopy) return false;
            if (Vary) UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_CROWNS fallback=%s"),*MeshName);
            if (!Submit(Mesh,F.Poses,Entry.Key)) return false;
            if (MixedWoods && Vary)
            {
                const uint8 BaseProfile=Profiles.FindChecked(Entry.Key);
                for (uint32 Slot=1;Slot<3;++Slot) Profiles.Add(Entry.Key+Slot,BaseProfile);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_FORM code=%u mesh=%s count=%d"),F.Code,*MeshName,F.Poses.Num());
    }
    if (!Banks.IsEmpty()) return false;
    if (MixedWoods)
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_BOUGHS active=%d spruce=%d maple=%d birch=%d sunleaf=%d"),
            int(Bend),MovingGroups[0],MovingGroups[1],MovingGroups[2],int(Sunleaf));
    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_WIND flex=%.3f materials=%d distance_m=%.1f"),CrownFlex,WoodlandWind.Num(),CanopyMotionDistance);
    if (MixedWoods)
    {
        if (WoodlandPalette)
        {
            auto Regional=MakeShared<Verdant::Ecoregions::Profiles>();
            if (WoodlandPalette->TrySnapshot(*Regional)) RegionalSnapshot=Regional;
            else UE_LOG(LogTemp,Warning,TEXT("WOODLAND_PALETTE invalid, keeping regional defaults"));
        }
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_PALETTE custom=%d families=%u"),int(RegionalSnapshot.IsValid()),
            Verdant::Ecoregions::FamilyCount);
        int32 Missing=0;
        WoodlandSeats.Init(255,DisplayOrder.Num());
        for (int32 I=0;I<DisplayOrder.Num();++I)
        {
            const auto Parent=Parents->Parent(I);
            const auto& Row=DisplayOrder[I];
            const auto* Profile=Profiles.Find(Row.Value);
            if (Parent && Parent->Id==Row.Key && Profile && *Profile!=255)
                WoodlandSeats[I]=*Profile;
            else ++Missing;
        }
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_SEATS total=%d missing=%d"),WoodlandSeats.Num(),Missing);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (OrdinalRequest && (!Calibration.Complete() || !SugarBound)) return false;
        if (SugarBound && (!Certified || Missing || !SugarRead || SugarIndex.Num()!=int32(Sugar::Count))) return false;
        if (ShoulderRequest)
        {
            if (!Certified || Missing || !ShoulderBound || !ShoulderRead || !SugarRead ||
                SugarBound!=SugarRequest || ShoulderIndex.Num()!=int32(Shoulder::Count) ||
                SugarIndex.Num()!=int32(Sugar::Count) || !Parents->Current(*ValleyWorld) ||
                Parents->Snapshot()!=Sugar::Snapshot) return false;
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_SHOULDER active=1 snapshot=%016llx lists=1"),
                uint64(Parents->Snapshot()));
        }
        if (PalmateRequest)
        {
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_PALMATE active=%d snapshot=%016llx lists=%d"),
                int(SugarRead),uint64(Parents->Snapshot()),int(SugarRead));
        }
        else if (SugarRequest)
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_SUGAR active=%d snapshot=%016llx lists=%d"),
                int(SugarRead),uint64(Parents->Snapshot()),int(SugarRead));
        if (MantleActive && (!Certified || Missing || !MantleRead.Complete())) return false;
        if (MantleRequest)
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_MANTLE active=%d snapshot=%016llx lists=%d"),
                int(MantleActive),uint64(Parents->Snapshot()),MantleRead.Complete()?6:0);
#endif
        if (River && (Missing || !Certified || !Midstory || !ConfirmedRiverRows ||
            ConfirmedRiverRows!=RiverRows.Num() || Total!=8922+ConfirmedRiverRows ||
            Physical.Num()!=8594+ConfirmedRiverRows)) return false;
    }
    if (HighCanopy)
    {
        if (HighContacts.IsEmpty() || HighContacts.Num()>Physical.Num()) return false;
        auto* Shafts=Make(Spruce);
        Shafts->SetHiddenInGame(true);
        Shafts->SetVisibleInRayTracing(false);
        Shafts->SetCastShadow(false);
        Shafts->SetCollisionProfileName(TEXT("BlockAll"));
        Shafts->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Shafts->AddInstances(HighContacts,false,false,false);
        Shafts->RegisterComponent();
        if (!Shafts->IsRegistered() || Shafts->GetInstanceCount()!=HighContacts.Num()) return false;
        for (int32 J=0;J<HighContacts.Num();++J)
            if (!Shafts->GetBodyInstance(NAME_None,false,J)) return false;
        if (Meter) Trunks->AddAssetUserData(Meter);
        if (LanternComparison) UE_LOG(LogTemp,Display,TEXT("LANTERN_EYE_METER registered=%d canonical_trunks=%d"),int32(Meter!=nullptr),Physical.Num());
        if (LanternComparison)
        {
            if (LanternTallCount!=HighContacts.Num() || LanternTallCount!=LanternGiants.Num() || LanternStemVisuals.Num()!=DisplayOrder.Num()) return false;
            UE_LOG(LogTemp,Display,TEXT("LANTERN_STEM_VISUALS count=%d"),LanternStemVisuals.Num());
            UE_LOG(LogTemp,Display,TEXT("LANTERN_HIGHWOOD tops=%d base=%d mean_m=%.4f max_m=%.4f"),LanternTallCount,Physical.Num(),LanternTallTotal*.01/LanternTallCount,LanternTallMax*.01);
        }
        else { UE_LOG(LogTemp,Display,TEXT("HIGHWOOD_READY revision=1 tops=%d base=%d"),HighContacts.Num(),Physical.Num()); }
    }
    WoodlandParents=Parents;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    CanopyRegions=MoveTemp(LocalRegions);
    if (SurveyInputs && SugarRead && Certified && DisplayOrder.Num()==8922 && SurveyInputs->Draws.Num()==22)
    {
        SurveyInputs->World=WorldId;
        SurveyInputs->Identity=Identity;
        SurveyInputs->Order=MoveTemp(DisplayOrder);
        SurveyInputs->Holds=MoveTemp(Masks);
        UpperInputs=MoveTemp(SurveyInputs);
    }
#endif
    if (Midstory && Certified)
    {
        MidstoryStand=MoveTemp(Midstory);
        MidstoryNeedles=Needles;
    }
    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_CANOPY parents=%d snapshot=%016llx bytes=%llu"),Total,
        uint64(Parents->Snapshot()),uint64(Parents->Bytes()));
    WildwoodTrunks=Trunks;
    StandingTrunks=Physical.Num();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Check)
    {
        Check->Island=this;
        Check->Physics=Trunks;
        Check->Carrier=Spruce.Get();
        Check->Canopy=Parents;
        Check->World=WorldId;
        Check->Stamp=Parents->Snapshot();
        RiverSurvey::Queue(Check.ToSharedRef());
    }
    if (PhaseAudit)
    {
        PhaseAudit->Island=this;
        PhaseAudit->World=WorldId;
        PhaseAudit->Parents=Parents;
        Forest::FMapleReadback::Queue(PhaseAudit.ToSharedRef());
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_FOREST digest=%08x trees=%d bodies=%d outside=%d groups=%d ids=%016llx placement_ms=%.3f bodies_ms=%.3f assets_ms=%.3f groups_ms=%.3f"),
        Digest,Total,StandingTrunks,Outer,Forms.Num(),Identity,1000.*(Placed-Start),1000.*(Registered-Placed),
        1000.*AssetSeconds,1000.*(FPlatformTime::Seconds()-Registered-AssetSeconds));
    return true;
}
