#pragma once
#include "Biosphere/Thicket.h"
#include "WoodlandDisplay.h"
#include "LanternPalette.h"
#include "LanternMaterialAdmission.h"
#include "Biosphere/AdvanceGrowth.h"
#include "Nurse.h"
#include "Biosphere/WoodlandRights.h"
#include "Biosphere/CanopyLayer.h"
#include "Arbor/Layered.h"
#include "Arbor/Brushwood.h"
#include "Biosphere/RiparianStand.h"
#include "../Wildlife/LivingWilds.h"
#include "Engine/World.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Arbor/Bristle.h"
#include "Relics/Windthrow.h"
#include "Relics/FirstGrowth.h"
#include "Relics/SurveyStamp.h"
#include "Relics/TrialHostUE.h"
#include "Biosphere/Recovery.h"
#include "Misc/Base64.h"
#endif
#include "Arbor/Wetland.h"
#include "Arbor/Underspray.h"
#include "Arbor/LowCrown.h"
#include "WoodlandBank.h"
#include "../Hydrology/WaterQuery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"

namespace Verdant::Underwood
{
using Batch=UHierarchicalInstancedStaticMeshComponent;
inline constexpr int GroundSlots=17, BrushEnd=GroundSlots+int(std::size(Biosphere::Copse::Forms));
inline constexpr int FirEnd=BrushEnd+int(std::size(Arbor::Juvenile::Forms));
inline constexpr int BankEnd=FirEnd+int(std::size(Arbor::Wetland::Forms));
// The last four ground models (414, 503, 504, 518) can be reused without
// mutating the earlier registrations or changing their ordered receipts.
inline constexpr int ShadeSlots=4, ShadeEnd=BankEnd+ShadeSlots;
inline constexpr int ColonyModels[]={BrushEnd,GroundSlots,14,15,
    BrushEnd+1,BrushEnd+2,BrushEnd+3,GroundSlots+1,GroundSlots+2,GroundSlots+3};
inline constexpr int Slots=ShadeEnd+int(std::size(ColonyModels));
inline constexpr int Model(int K)
{
    if (K>=ShadeEnd) return ColonyModels[K-ShadeEnd];
    return K<BankEnd ? K : GroundSlots-ShadeSlots+K-BankEnd;
}
inline unsigned Code(int K)
{
    K=Model(K);
    if (K>=FirEnd) return Arbor::Wetland::Forms[K-FirEnd].Code;
    if (K>=BrushEnd) return Arbor::Juvenile::Forms[K-BrushEnd].Code;
    return K>=GroundSlots ? unsigned(K-GroundSlots+521) : K<14 ? unsigned(K+401) : K==16 ? 518u : unsigned(K+489);
}
inline int Class(int K)
{
    K=Model(K);
    if (K>=FirEnd) return Arbor::Wetland::Forms[K-FirEnd].StemClass;
    if (K>=BrushEnd) return Arbor::Juvenile::Forms[K-BrushEnd].StemClass;
    if (K>=GroundSlots) return Biosphere::Copse::Find(Code(K))->StemClass;
    if (K<10) return 0;
    if (K<14) return Arbor::Nursery::Forms[K-10].StemClass;
    return Biosphere::Vale::Find(Code(K))->StemClass;
}
// All shoot variants keep the original placement, contact and motion profiles.
inline bool DenseShoots()
{
    return Wildwood::YoungForest() || Wildwood::ReviewLayer(TEXT("WildwoodUnderspray"));
}
inline FString Name(int K)
{
    K=Model(K);
    if (K>=FirEnd) return FString::Printf(TEXT("Wetland_%s"),UTF8_TO_TCHAR(Arbor::Wetland::Forms[K-FirEnd].Name));
    if (K>=BrushEnd) return FString::Printf(TEXT("%s_%s"),DenseShoots() ? TEXT("Underspray") : TEXT("Juvenile"),
        UTF8_TO_TCHAR(Arbor::Juvenile::Forms[K-BrushEnd].Name));
    if (K>=GroundSlots) return FString::Printf(TEXT("Copse_%s"),UTF8_TO_TCHAR(Biosphere::Copse::Find(Code(K))->Name));
    if (K<10) return FString::Printf(TEXT("Litter_%s"),UTF8_TO_TCHAR(Arbor::Litter::Forms[K].Name));
    if (K<14) return FString::Printf(TEXT("Nursery_%s"),UTF8_TO_TCHAR(Arbor::Nursery::Forms[K-10].Name));
    return FString::Printf(TEXT("Young_%s"),UTF8_TO_TCHAR(Biosphere::Vale::Find(Code(K))->Name));
}

// Each job belongs to one unedited, standalone stand. Read the actual prior
// groups before DetailPass consumes them. Decorations never provide support.
struct FLayer
{
    enum class Result { Pending, Failed, Done };
#include "YoungTrial.inl"
#include "Nursery.inl"
    TArray<FSoftObjectPath> Paths;
    TArray<FVector> Flowers,Large;
    static uint64 NewTicket()
    {
        static uint64 Serial=0;
        return ++Serial;
    }

    TSharedRef<FForestPlan> Prepared=MakeShared<FForestPlan>();
    W::Regeneration& Work=Prepared->Prior;
    TFuture<bool> Preparation;
    const W::Canopy* PlannedTrees=nullptr;
    const W::World* PlannedTerrain=nullptr;
    int PlanningTicks=0;

    ~FLayer() { Prepared->Cancelled.Store(true); }
    TArray<FSoftObjectPath> LowCrown;
    bool LowChecked=false;

    void RequestLowCrown(TArray<FSoftObjectPath>& Assets)
    {
        for (const auto& P:Arbor::LowCrown::Forms)
        {
            const FString Leaf=FString(TEXT("SM_LowCrown_"))+UTF8_TO_TCHAR(P.Name);
            const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Arbor/")+Leaf;
            if (!FPackageName::DoesPackageExist(Package)) { LowCrown.Reset(); return; }
            LowCrown.Emplace(Package+TEXT(".")+Leaf);
        }
        Assets.Append(LowCrown);
    }

    bool LowValid(const UMaterialInterface* Base) const
    {
        if (LowCrown.Num()!=int(std::size(Arbor::LowCrown::Forms))) return false;
        for (int I=0;I<LowCrown.Num();++I)
        {
            auto* Mesh=Cast<UStaticMesh>(LowCrown[I].ResolveObject());
            if (!Mesh || Mesh->GetPathName()!=LowCrown[I].ToString() || Mesh->IsCompiling() ||
                !Mesh->HasValidRenderData(true) || Mesh->GetNumLODs()!=4 ||
                Mesh->GetStaticMaterials().Num()!=1 || Mesh->GetMaterial(0)!=Base) return false;
            for (int L=0;L<4;++L)
                if (Mesh->GetNumSections(L)!=1 ||
                    unsigned(Mesh->GetNumTriangles(L))!=Arbor::LowCrown::Forms[I].Triangles[L]) return false;
        }
        return true;
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Freeze real host footprints before the first regeneration step.
    struct FSurveyDisc { double X,Y,R; };
    std::vector<FSurveyDisc> Initial;
    TUniquePtr<W::CanopyLayer> Early;
    bool FirstSurvey=false;
    // This is an isolated editor experiment. All original holds are copied
    // first. Only a complete post-growth physical installation may grant shelter.
    std::optional<Relics::FirstGrowth::Candidates> Sites;
    TUniquePtr<W::Recovery::Capture> Survivors;
    TUniquePtr<W::Regeneration> Replant;
    size_t Copied=0;
    int EarlyTicks=0;
    uint64 NextToken=0;

    template<class State,class Time>
    Result ReserveYoung(State& S,const W::Canopy& Trees,const W::World& Terrain,const Time& Left)
    {
        using G=W::GapSaplings;
        if (++EarlyTicks>384 || !YoungTrial || !Early || !Sites || Sites->Token!=Token ||
            !YoungTrial->Stand || YoungTrial->Stand!=S.Owner->MidstoryStand ||
            !S.Owner->MidstoryNeedles.IsValid() || YoungTrial->Paths.Num()!=3 ||
            !YoungTrial->Layered || S.Owner->Recipe.ForestVersion!=2) return Result::Failed;

        const auto& Parts=Sites->Parts;
        const auto Contact=[&](const G::Row& Row,double Edge)
        {
            for (const auto& D:Parts)
                if (std::hypot(Row.Plant.X-D.X,Row.Plant.Y-D.Y)<=Edge+D.RadiusM) return G::Right::Closed;
            return FYoungTrial::Check(S,*this,Row,Edge);
        };
        while (!Early->Ready() && Left())
            if (!Early->Step(Token,Contact,1)) return Result::Failed;
        if (!Early->Ready() || !Left()) return Result::Pending;
        const auto Rows=Early->Resolve(Token);
        if (!Rows || Rows->empty()) return Result::Failed;
        const size_t Base=Initial.size()+Parts.size(),TotalHolds=Base+Rows->size();
        if (!Replant)
        {
            if (!NextToken) NextToken=NewTicket();
            Replant=MakeUnique<W::Regeneration>();
            if (!Replant->Begin(Trees,Terrain,NextToken,TotalHolds)) return Result::Failed;
        }
        if (!Replant->Current(Trees,Terrain,NextToken)) return Result::Failed;
        while (Copied<TotalHolds && Left())
        {
            const size_t Stop=FMath::Min(Copied+64,TotalHolds);
            for (;Copied<Stop;++Copied)
            {
                if (Copied<Initial.size())
                {
                    const auto& D=Initial[Copied];
                    if (!Replant->Keep(D.X,D.Y,D.R)) return Result::Failed;
                }
                else if (Copied<Base)
                {
                    const auto& D=Parts[Copied-Initial.size()];
                    if (!Replant->Keep(D.X,D.Y,D.RadiusM)) return Result::Failed;
                }
                else
                {
                    const auto& D=(*Rows)[Copied-Base];
                    if (!Replant->Keep(D.Plant.X,D.Plant.Y,D.Crown+G::Gap)) return Result::Failed;
                }
            }
        }
        if (Copied!=TotalHolds || !Left()) return Result::Pending;
        if (!YoungTrial->Prepare(*Rows,Early->Stats().Closed)) return Result::Failed;
        Early.Reset();
        Work=MoveTemp(*Replant);
        Token=NextToken;
        YoungTrial->Reserved=true;
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_EARLY count=%d ids=%016llx parts=%u stamp=%016llx holds=%u ticks=%d"),
            YoungTrial->Count,YoungTrial->Ids,unsigned(Parts.size()),uint64(Sites->Frame.Expected),unsigned(Copied),EarlyTicks);
        return Result::Done;
    }


    template<class State,class Time>
    bool InspectWood(State& S,const W::Canopy& Trees,const W::World& Terrain,const Time& Left)
    {
        using Mouth=Wilds::Warren::Mouth;
        auto* Land=S.Owner.Get();
        if (!Land->MidstoryStand || Initial.size()!=size_t(ExpectedFootprints)) return true;
        if (!Early)
        {
            if (YoungTrial) YoungTrial->Stand=Land->MidstoryStand;
            Early=MakeUnique<W::CanopyLayer>(Trees,Terrain,Work);
            if (!Early->Begin(*Land->MidstoryStand,Token,true)) return true;
        }
        while (!Early->Inspected(Token))
        {
            if (!Left()) return false;
            if (!Early->Inspect(Token,64)) return true;
        }
        if (!Left()) return false;
        TArray<Mouth> Offers;
        const auto* Registry=Land->GetWorld()->template GetSubsystem<UWildlifeWorld>();
        if (!Registry || !Registry->ReadWarrens(*Land,Offers)) return true;
        const double Start=FPlatformTime::Seconds();
        int Tested=0,Lanes=0,Veto=0;
        const auto Ground=[&](double X,double Y,double Radius)
        {
            if (S.OnStone(X,Y,Radius))
            {
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_HOLD stone=1 x=%.5f y=%.5f r=%.5f"),X,Y,Radius);
                return false;
            }
            for (const auto& Disc:Large)
                if (FMath::Square(Disc.X-X)+FMath::Square(Disc.Y-Y)<=FMath::Square(Disc.Z+Radius)) return false;
            return true;
        };
        const auto Dry=[&](double X,double Y)->std::optional<bool>
        {
            const double Z=S.Ground(X,Y);
            if (!FMath::IsFinite(Z)) return {};
            const auto Sample=Confluence::At(*Land,S.Origin.TransformPosition(100.*FVector(X,Y,Z)));
            if (Sample.World!=S.World || Sample.Body==Confluence::EBody::Outside) return {};
            return Z>1.20 && !S.Floodplain(X,Y,Z) && Sample.Body==Confluence::EBody::Dry;
        };
        const auto Lane=[&](const Mouth& M)->std::optional<bool>
        {
            // Original full-width lane already surveyed by Wilds. Check
            // the current dry path through the three metres again.
            for (int I=0;I<=24;++I)
            {
                const double D=Wilds::Warren::Reach-3.*I/24.;
                const double X=M.X+M.OutX*D,Y=M.Y+M.OutY*D;
                const auto LandClear=Dry(X,Y);
                if (!LandClear) return {};
                if (!Ground(X,Y,.15) || !*LandClear)
                {
                    UE_LOG(LogTemp,Display,TEXT("WOODLAND_LANE key=%u station=%d x=%.5f y=%.5f z=%.5f dry=%d flood=%d"),
                        M.Key,I,X,Y,S.Ground(X,Y),int(*LandClear),int(S.Floodplain(X,Y,S.Ground(X,Y))));
                    return false;
                }
            }
            ++Lanes;
            return true;
        };
        const auto External=[&](const W::EventRights::Part& P)->std::optional<bool>
        {
            ++Tested;
            const auto LandClear=Dry(P.X,P.Y);
            if (!LandClear) return {};
            const bool Free=Ground(P.X,P.Y,P.RadiusM) && *LandClear;
            if (!Free) ++Veto;
            return Free;
        };
        const Relics::FirstGrowth::Request Next{3,Token,true,true,
            std::span<const Mouth>(Offers.GetData(),size_t(Offers.Num()))};
        auto Candidates=Wildwood::ReviewLayer(TEXT("WoodlandFreshSurvey")) ?
            Relics::FirstGrowth::ResolveFresh(Terrain,Trees,*Early,Next,Initial,Ground,Lane,External) :
            Relics::FirstGrowth::Resolve(Terrain,Trees,*Early,Next,Initial,Ground,Lane,External);
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_FIRST preview=%d offers=%d lanes=%d logs=%d arches=%d tested=%d veto=%d stamp=%016llx granted=0 ms=%.3f"),
            int(bool(Candidates)),Offers.Num(),Lanes,Candidates ? int(Candidates->Logs.size()) : 0,
            Candidates ? int(Candidates->Arches.size()) : 0,Tested,Veto,
            Candidates ? uint64(Candidates->Frame.Expected) : uint64(0),1000.*(FPlatformTime::Seconds()-Start));
        if (Wildwood::ReviewLayer(TEXT("WoodlandFreshSurvey"))) Sites=MoveTemp(Candidates);
        if (S.WoodTrial.Requested && Sites && Relics::Survivor::Detail::Exact(*Sites))
        {
            const uint64 Reserved=NewTicket();
            auto Items=Relics::Bodies::Prepare(Terrain,Trees,*Early,Next,Initial,Ground,Lane,External,*Sites,Reserved);
            if (Items)
            {
                NextToken=Reserved;
                S.WoodTrial.Ticket=Reserved;
                S.WoodTrial.OwnerId=S.World;
                S.WoodTrial.Stage=MoveTemp(*Items);
                S.WoodTrial.Sites=*Sites;
                if (Wildwood::ReviewLayer(TEXT("WoodlandRecovery")))
                {
                    Survivors=MakeUnique<W::Recovery::Capture>();
                    const auto Event=Relics::Bodies::FTrial::PineStudy() ?
                        Relics::Survivor::SpruceLog : Relics::Survivor::StormLog;
                    if (!Survivors->Begin(*Sites,Reserved,Event)) Survivors.Reset();
                }
            }
            else UE_LOG(LogTemp,Warning,TEXT("WOODLAND_BODY rejected=refit"));
        }
        return true;
    }

    Relics::FSurveyStamp Footprints;
    int Observed=0,ExpectedFootprints=0;
    bool ExportInventory=false;
    // Capture the actual doubles handed to Keep. No reconstruction from
    // rounded logs and no gameplay dependency on the capture.
    double SurveyBlock[16*3]{};
    void RecordDisc(double X,double Y,double R)
    {
        const int Offset=Observed%16;
        SurveyBlock[3*Offset]=X;
        SurveyBlock[3*Offset+1]=Y;
        SurveyBlock[3*Offset+2]=R;
        if (Offset==15 || Observed+1==ExpectedFootprints)
        {
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_DISCS start=%d raw=%s"),Observed-Offset,
                *FBase64::Encode(reinterpret_cast<const uint8*>(SurveyBlock),uint32(3*(Offset+1)*sizeof(double))));
        }
    }
#endif
    TArray<FSoftObjectPath> BrushPaths;
    // A display substitution across both ordinary and regrowth groups.
    // Keep the stock meshes resident and validate the complete set first.
    TArray<FSoftObjectPath> Bower;
    bool BowerChecked=false;
    void RequestBower(TArray<FSoftObjectPath>& Assets)
    {
        for (const auto& P:Biosphere::Copse::Forms)
        {
            const FString Leaf=FString(TEXT("SM_Bower_"))+UTF8_TO_TCHAR(P.Name);
            const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Biosphere/")+Leaf;
            if (!FPackageName::DoesPackageExist(Package)) { Bower.Reset(); return; }
            Bower.Emplace(Package+TEXT(".")+Leaf);
        }
        Assets.Append(Bower);
    }

    bool BowerValid(const UMaterialInterface* Base) const
    {
        static constexpr int Counts[][4]={{11232,5800,2471,1602},{8920,4488,1788,1386},
            {7460,4104,2017,1314},{6100,3368,1646,1281}};
        static_assert(UE_ARRAY_COUNT(Counts)==BrushEnd-GroundSlots);
        if (Bower.Num()!=BrushEnd-GroundSlots) return false;
        for (int I=0;I<Bower.Num();++I)
        {
            auto* Mesh=Cast<UStaticMesh>(Bower[I].ResolveObject());
            if (!Mesh || Mesh->GetPathName()!=Bower[I].ToString()) return false;
            if (Mesh->IsCompiling() || !Mesh->HasValidRenderData(true) || Mesh->GetNumLODs()!=4 ||
                Mesh->GetStaticMaterials().Num()!=1 || Mesh->GetMaterial(0)!=Base) return false;
            for (int L=0;L<4;++L)
                if (Mesh->GetNumSections(L)!=1 || Mesh->GetNumTriangles(L)!=Counts[I][L]) return false;
        }
        return true;
    }
    TSharedPtr<W::Thicket> Thicket;
    int BrushCheck=0,BrushUpload=GroundSlots,BrushWaiting=0,BrushCount=0;
    uint64 BrushHash=14695981039346656037ull;
    struct FSection
    {
        TArray<FSoftObjectPath> Meshes;
        int Checked=0,Sent=0,Wait=0,Count=0;
        uint64 Ids=14695981039346656037ull;
        bool Finished=false;

        void Request(TArray<FSoftObjectPath>& Assets,int First,int End)
        {
            for (int I=First;I<End;++I)
            {
                const FString Leaf=TEXT("SM_")+Name(I);
                const FString Path=TEXT("/Game/UnwrittenLands/Verdant/Arbor/")+Leaf;
                if (!FPackageName::DoesPackageExist(Path))
                {
                    UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_EXTRA unavailable=%s"),*Leaf);
                    Meshes.Reset();
                    return;
                }
                Meshes.Emplace(Path+TEXT(".")+Leaf);
            }
            Assets.Append(Meshes);
        }
    };
    FSection Juveniles,Wetland;
    int ExtraCount=0;
    TSharedPtr<W::AdvanceGrowth> Growth;
    TSharedPtr<FWoodlandBank> River;
#include "BankTrees.inl"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FSoftObjectPath Bristle;
#endif
    TSharedPtr<W::DryShade> Drifts;
    TSharedPtr<W::Brakes> Colonies;
    FSection Shade,Ferns;
    int ShadeTicks=0,FernTicks=0;
    bool BrushReady=false,GroundVisible=false;
    // Keep ownership here through the final handoff. Retire still removes
    // every group if the stand, terrain revision or registration goes stale.
    void Reveal(int First,int End)
    {
        int Shown=0;
        for (int K=First;K<End;++K)
        {
            if (auto* B=Pending[K].Get())
            {
                B->SetVisibility(true);
                if (auto* Skin=PendingSkin[K].Get()) Skin->SetVisibility(true);
                Shown+=B->GetInstanceCount();
            }
        }
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_REVEAL first=%d end=%d count=%d"),First,End,Shown);
    }
    TArray<FTransform> Poses[Slots];
    TWeakObjectPtr<Batch> Pending[Slots];
    TWeakObjectPtr<UPrimitiveComponent> PendingSkin[Slots];
    TWeakObjectPtr<UMaterialInstanceDynamic> Rigid;
    uint64 Token=0,Hash=14695981039346656037ull;
    int PriorKind=0,PriorSlot=0,Check=0,Upload=0,Total=0,Waiting=0;
    double WorkMs=0.,PeakMs=0.;

    bool Request(TArray<FSoftObjectPath>& Assets, bool Mixed)
    {
        const TCHAR* Cmd=FCommandLine::Get();
        if (FParse::Param(Cmd,TEXT("HomesteadTrial")) ||
            FParse::Param(Cmd,TEXT("IngenuityField")) || FParse::Param(Cmd,TEXT("LoadWaymark"))) return false;
        for (int I=0;I<14;++I)
        {
            const FString Leaf=TEXT("SM_")+Name(I);
            const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Arbor/")+Leaf;
            if (!FPackageName::DoesPackageExist(Package)) return false;
            Paths.Emplace(Package+TEXT(".")+Leaf);
        }
        Assets.Append(Paths);
        if (Wildwood::DisplayLayer(TEXT("WildwoodCopse")))
        {
            for (int I=GroundSlots;I<BrushEnd;++I)
            {
                const FString Leaf=TEXT("SM_")+Name(I);
                const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Biosphere/")+Leaf;
                if (!FPackageName::DoesPackageExist(Package))
                {
                    UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_COPSE fallback=packages"));
                    BrushPaths.Reset();
                    return true;
                }
                BrushPaths.Emplace(Package+TEXT(".")+Leaf);
            }
            Assets.Append(BrushPaths);
            if (Wildwood::YoungForest()) Juveniles.Request(Assets,BrushEnd,FirEnd);
            if (Mixed && !Wildwood::ReviewLayer(TEXT("WoodlandCopseControl"))) RequestBower(Assets);
            if (Mixed && Wildwood::FullShoots()) RequestLowCrown(Assets);
            if (Mixed && Wildwood::ShowMidstory())
            {
                YoungTrial=MakeUnique<FYoungTrial>();
                YoungTrial->Request(Assets);
                if (YoungTrial->Layered && !Wildwood::ReviewLayer(TEXT("WoodlandRefuges")) &&
                    !Wildwood::ReviewLayer(TEXT("WoodlandBare")))
                    Nursery.Request(Assets);
            }
            if (Mixed && Nursery.Models.Num()==FNursePlan::Kinds && Wildwood::WoodyBanks())
                BankTrees.Request(Assets);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Wildwood::YoungForest() && Wildwood::ReviewLayer(TEXT("WoodlandShade")) &&
                Wildwood::ReviewLayer(TEXT("WoodlandSample")) && Wildwood::ReviewLayer(TEXT("WoodlandBristle")))
            {
                const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Arbor/SM_Bristle_SpruceSeedling");
                if (FPackageName::DoesPackageExist(Package))
                {
                    Bristle=FSoftObjectPath(Package+TEXT(".SM_Bristle_SpruceSeedling"));
                    Assets.Add(Bristle);
                }
            }
            if (!Wildwood::YoungForest() && Wildwood::ReviewLayer(TEXT("WildwoodStudy")))
            {
                if (Wildwood::ReviewLayer(TEXT("WildwoodJuvenile"))) Juveniles.Request(Assets,BrushEnd,FirEnd);
                if (Wildwood::ReviewLayer(TEXT("WildwoodWetland"))) Wetland.Request(Assets,FirEnd,BankEnd);
            }
#endif
        }
        return true;
    }

    void Retire()
    {
        if (YoungTrial) YoungTrial->Retire();
        for (auto& Ref:Pending)
            if (auto* B=Ref.Get()) B->DestroyComponent();
        for (auto& Ref:PendingSkin)
            if (auto* B=Ref.Get()) B->DestroyComponent();
    }

    template<class Stand>
    bool Fit(const Stand& S,const W::World& Terrain,const W::Bud& B,int ExtraSlot=INDEX_NONE)
    {
        for (const auto& V:Large)
            if (FMath::Square(B.X-V.X)+FMath::Square(B.Y-V.Y)<=FMath::Square(B.RadiusM+V.Z)) return true;
        if (S.OnStone(B.X,B.Y,B.RadiusM)) return true;
        const double Z=S.Ground(B.X,B.Y);
        if (Z<=1.20+B.MaxGrade*B.SupportM*1.415+B.ReliefM || S.Floodplain(B.X,B.Y,Z)) return true;
        const FVector Local=FVector(B.X,B.Y,Z)*100.;
        // Reject refined cells and cuts using the live triangle index. The
        // clipped-face residual then bounds every buried point of the model.
        if (!S.Owner->SupportsRootCone(FTransform(Local-FVector(0.,0.,.1)),100.*B.RadiusM,1.)) return true;
        const auto Hit=W::DryContact(Terrain,B,Z,true);
        if (!Hit) return true;
        const auto Sample=Confluence::At(*S.Owner.Get(),S.Origin.TransformPosition(Local));
        if (Sample.World!=S.World || Sample.Body!=Confluence::EBody::Dry) return true;
        if (ExtraSlot!=INDEX_NONE) return StoreExtra(ExtraSlot<ShadeEnd ? Shade : Ferns,ExtraSlot,B,*Hit);
        if (Arbor::Juvenile::Find(B.Code))
            return StoreExtra(Juveniles,BrushEnd+int(B.Code)-441,B,*Hit);
        const int K=B.Code>=521 ? GroundSlots+int(B.Code)-521 : B.Code<501 ? int(B.Code)-401 : B.Code==518 ? 16 : int(B.Code)-489;
        if (K<0 || K>=BrushEnd || Code(K)!=B.Code || Class(K)!=B.StemClass) return false;
        const auto Q=FRotationMatrix::MakeFromZX(FVector(-Hit->East,-Hit->North,1.).GetSafeNormal(),
            FRotator(0.,B.Yaw,0.).Vector()).ToQuat();
        Poses[K].Emplace(Q,Local,FVector(B.Size));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Survivors && !Survivors->Record(Token,unsigned(K),unsigned(Poses[K].Num()-1),B,*Hit))
            Survivors.Reset();
#endif
        if ((B.Code==409 || B.Code==411 || B.Code==413) &&
            (FMath::Square(B.X-13.02)+FMath::Square(B.Y-1.93)<1.44 ||
             FMath::Square(B.X-26.171)+FMath::Square(B.Y+10.673)<.04) &&
            FParse::Param(FCommandLine::Get(),TEXT("WildwoodCloseReview")))
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_DETAIL id=%llu code=%u xy=%.3f,%.3f z=%.5f"),
                   uint64(B.Id),unsigned(B.Code),B.X,B.Y,Z);
        auto& Key=K>=GroundSlots ? BrushHash : Hash;
        Key=((Key^B.Id)*1099511628211ull^B.Code)*1099511628211ull;
        if (K>=GroundSlots) ++BrushCount;
        else ++Total;
        return true;
    }

    bool StoreExtra(FSection& Part,int K,const W::Bud& B,const W::Fit& Contact)
    {
        if (K<BrushEnd || K>=Slots || Code(K)!=B.Code || Class(K)!=B.StemClass) return false;
        const auto Q=FRotationMatrix::MakeFromZX(FVector(-Contact.East,-Contact.North,1.).GetSafeNormal(),
            FRotator(0.,B.Yaw,0.).Vector()).ToQuat();
        if (Poses[K].IsEmpty())
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_SITE code=%u id=%llu xy=%.5f,%.5f z=%.5f"),
                unsigned(B.Code),uint64(B.Id),B.X,B.Y,Contact.Z);
        Poses[K].Emplace(Q,FVector(B.X,B.Y,Contact.Z)*100.,FVector(B.Size));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Survivors && !Survivors->Record(Token,unsigned(K),unsigned(Poses[K].Num()-1),B,Contact))
            Survivors.Reset();
#endif
        Part.Ids=((Part.Ids^B.Id)*1099511628211ull^B.Code)*1099511628211ull;
        ++Part.Count;
        return true;
    }

    template<class Stand>
    bool Send(Stand& S,int Slot,int Original)
    {
        if (Poses[Slot].IsEmpty()) return true;
        const int K=Model(Slot);
        const auto Reject=[&](const TCHAR* Reason)
        {
            if (S.Owner->LanternComparison) UE_LOG(LogTemp,Warning,TEXT("LANTERN_UNDERWOOD_REJECT slot=%d code=%u reason=%s"),Slot,Code(K),Reason);
            return false;
        };
        auto* Mesh=K>=FirEnd ? Cast<UStaticMesh>(Wetland.Meshes[K-FirEnd].ResolveObject()) :
            K>=BrushEnd ? Cast<UStaticMesh>(Juveniles.Meshes[K-BrushEnd].ResolveObject()) :
            K>=GroundSlots ? Cast<UStaticMesh>(BrushPaths[K-GroundSlots].ResolveObject()) :
            K<14 ? Cast<UStaticMesh>(Paths[K].ResolveObject()) : S.ArtFor(Original+int(Code(K))-501);
        if (!Mesh || Mesh->IsCompiling() || !Mesh->HasValidRenderData(true) || Mesh->GetNumLODs()!=4 ||
            Mesh->GetStaticMaterials().Num()!=1 || Mesh->GetMaterial(0)!=S.HerbBase.Get()) return Reject(TEXT("stock_mesh_contract"));
        for (int L=0;L<4;++L) if (Mesh->GetNumSections(L)!=1 || Mesh->GetNumTriangles(L)<=0) return Reject(TEXT("stock_lod_contract"));
        if (K>=GroundSlots)
        {
            const auto* Counts=K>=FirEnd ? Arbor::Wetland::Forms[K-FirEnd].Triangles :
                K>=BrushEnd ? (DenseShoots() ? Arbor::Underspray::Forms[K-BrushEnd].Triangles :
                    Arbor::Juvenile::Forms[K-BrushEnd].Triangles) : Biosphere::Copse::Find(Code(K))->Triangles;
            for (int L=0;L<4;++L) if (unsigned(Mesh->GetNumTriangles(L))!=Counts[L]) return false;
        }
        if (K>=GroundSlots && K<BrushEnd && S.Owner->Recipe.ForestVersion==2 && Bower.Num())
        {
            if (!BowerChecked)
            {
                BowerChecked=true;
                if (!BowerValid(S.HerbBase.Get())) Bower.Reset();
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_BOWER models=%d"),Bower.Num());
            }
            if (Bower.Num())
            {
                Mesh=Cast<UStaticMesh>(Bower[K-GroundSlots].ResolveObject());
                if (!Mesh) return false;
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_COPSE_MESH code=%u mesh=%s slot=%d count=%d"),
                    Code(K),*Mesh->GetName(),Slot,Poses[Slot].Num());
            }
        }
        if (K>=BrushEnd && K<FirEnd && LowCrown.Num())
        {
            if (!LowChecked)
            {
                LowChecked=true;
                if (!LowValid(S.HerbBase.Get())) LowCrown.Reset();
            }
            if (LowCrown.Num())
            {
                if (const auto* Profile=Arbor::LowCrown::Find(Code(K)))
                {
                    Mesh=Cast<UStaticMesh>(LowCrown[int(Profile-Arbor::LowCrown::Forms)].ResolveObject());
                    if (!Mesh) return false;
                }
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_LOWER code=%u mesh=%s slot=%d count=%d"),
                    Code(K),*Mesh->GetName(),Slot,Poses[Slot].Num());
            }
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // Replace only the extra nursery layer. The original 414 batch
        // remains the fallback and the control for all its own sites.
        if (Slot==BankEnd && Arbor::Bristle::Find(Code(K)) && !Bristle.IsNull())
        {
            auto* Tip=Cast<UStaticMesh>(Bristle.ResolveObject());
            bool Valid=Tip && !Tip->IsCompiling() && Tip->HasValidRenderData(true) &&
                Tip->GetPathName()==Bristle.ToString() && Tip->GetNumLODs()==4 &&
                Tip->GetStaticMaterials().Num()==1 && Tip->GetMaterial(0)==S.HerbBase.Get();
            for (int L=0;Valid && L<4;++L)
                Valid=Tip->GetNumSections(L)==1 && Tip->GetNumTriangles(L)==Arbor::Bristle::Triangles[L];
            if (Valid) Mesh=Tip;
        }
#endif
        const auto LanternRole=Verdant::Lantern::ForUnderwood(Code(K));
        const bool AspenYoung=S.Owner->LanternComparison && LanternRole==Verdant::Lantern::Kind::Sapling && Verdant::Lantern::CanUseAspenYoung(Mesh->GetBoundingBox().GetSize().Z);
        auto* LanternArt=S.Owner->LanternComparison && !AspenYoung ? (LanternRole==Verdant::Lantern::Kind::Sapling ? Verdant::Lantern::StaticYoung(Mesh->GetBoundingBox().GetSize().Z,uint64(S.Field.Seed)^Code(K)) : Verdant::Lantern::Static(LanternRole,uint64(S.Field.Seed)^Code(K))) : nullptr;
        if (S.Owner->LanternComparison && LanternRole==Verdant::Lantern::Kind::Twig && !Poses[Slot].IsEmpty())
        {
            double MeanLength=0.;
            for (const auto& Pose:Poses[Slot]) MeanLength+=Mesh->GetBoundingBox().GetSize().X*Pose.GetScale3D().X;
            LanternArt=Verdant::Lantern::StaticGroundTwig(MeanLength/Poses[Slot].Num(),uint64(S.Field.Seed)^Code(K));
        }
        const int Stem=Class(K);
        auto* Mat=Stem ? S.Stems[Stem-1].Get() : Rigid.Get();
        if (LanternArt && !Mat) UE_LOG(LogTemp,Display,TEXT("LANTERN_UNDERWOOD_MATERIAL code=%u stem=%d source=1 stock_available=0"),Code(K),Stem);
        if (Lantern::MaterialAdmission::NeedsStock(LanternArt!=nullptr) && !Mat)
        {
            // The entire earlier scanned fern palette may have no stock MID
            // for StemClass 3. A true stock fallback still needs the same
            // shared herb weather/brush parent as ordinary landscape batches.
            UMaterialInterface* Parent=S.HerbBase.Get();
            if (Stem && S.Brush.Active.IsValid()) Parent=S.Brush.Active.Get();
            Mat=UMaterialInstanceDynamic::Create(Parent,S.Owner.Get());
            if (!Mat) return Reject(TEXT("stock_material_unavailable"));
            Mat->SetScalarParameterValue(TEXT("StemClass"),float(Stem));
            if (Stem) S.Stems[Stem-1]=Mat;
            else {Mat->SetScalarParameterValue(TEXT("Response"),0.f); Rigid=Mat;}
            S.Weather(true);
        }
        if (!Lantern::MaterialAdmission::Accept(LanternArt!=nullptr,LanternArt ? LanternArt->GetMaterial(0)!=nullptr : Mat!=nullptr,
            LanternArt!=nullptr,Mat!=nullptr)) return Reject(TEXT("resolved_material_unavailable"));
        auto* Group=NewObject<Batch>(S.Owner.Get(),NAME_None,RF_Transient|RF_DuplicateTransient);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Slot>=BankEnd && Slot<ShadeEnd) Group->ComponentTags.Add(TEXT("NeedleBedReview"));
#endif
        Pending[Slot]=Group;
        if (Code(K)>=401 && Code(K)<=410)
        {
            Group->ComponentTags.Add(TEXT("GroundContactLitter"));
            Group->ComponentTags.Add(FName(*FString::Printf(TEXT("GroundContactCode%u"),Code(K))));
        }
        Group->SetupAttachment(S.Owner->GetRootComponent());
        Group->SetVisibility(false);
        if (LanternArt) Verdant::Lantern::ConfigureStaticRendering(*Group,LanternArt);
        Group->SetStaticMesh(LanternArt ? LanternArt : Mesh);
        if (LanternArt && !Verdant::Lantern::BindStaticSourceMaterials(*Group)) return Reject(TEXT("source_material_mapping"));
        if (LanternArt && LanternRole==Verdant::Lantern::Kind::Fern)
            Group->ComponentTags.Add(TEXT("GroundContactRooted"));
        if (!LanternArt) Group->SetMaterial(0,Mat);
        if (S.Owner->LanternComparison && !LanternArt && LanternRole!=Verdant::Lantern::Kind::SpruceSapling && !AspenYoung)
        {
            if (LanternRole==Verdant::Lantern::Kind::Unsupported) { UE_LOG(LogTemp,Display,TEXT("LANTERN_LEGACY underwood=%s count=%d"),*Name(Slot),Poses[Slot].Num()); }
            else { UE_LOG(LogTemp,Warning,TEXT("LANTERN_GAP underwood=%s count=%d"),*Name(Slot),Poses[Slot].Num()); }
        }
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);
        Group->SetCastShadow(LanternArt && LanternRole!=Verdant::Lantern::Kind::Grass);
        Group->SetEvaluateWorldPositionOffset(Stem!=0);
        Group->SetCullDistances(Stem ? 2600 : 1450,Stem ? 3700 : 2300);
        Group->InstancingRandomSeed=int32(Coast::Scramble(S.Field.Seed^Code(K))&0x7ffffffeu)+1;
        if constexpr (requires { S.Brush.Shape(*Group); })
        {
            if (Stem) S.Brush.Shape(*Group);
        }
        if (LanternArt)
        {
            TArray<FTransform> ArtPoses; ArtPoses.Reserve(Poses[Slot].Num());
            for (const auto& Pose:Poses[Slot])
            {
                if (LanternRole==Verdant::Lantern::Kind::Sapling) { auto Native=Pose; Native.SetScale3D(FVector::OneVector); ArtPoses.Add(Native); }
                else if (LanternRole==Verdant::Lantern::Kind::Twig)
                {
                    FTransform Fitted;
                    if (!Verdant::Lantern::TryFitGroundTwig(Pose,Mesh->GetBoundingBox(),LanternArt->GetBoundingBox(),Fitted)) return false;
                    ArtPoses.Add(Fitted);
                }
                else ArtPoses.Add(Verdant::Lantern::Fit(Pose,Mesh->GetBoundingBox(),LanternArt->GetBoundingBox(),false));
            }
            Group->AddInstances(ArtPoses,false,false,false);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_UNDERWOOD role=%s mesh=%s count=%d"),*Name(Slot),*LanternArt->GetPathName(),ArtPoses.Num());
            Verdant::Lantern::Record(Name(Slot),LanternArt->GetPathName(),ArtPoses);
        }
        else Group->AddInstances(Poses[Slot],false,false,false);
        Group->RegisterComponent();
        if (S.Owner->LanternComparison && (LanternRole==Verdant::Lantern::Kind::SpruceSapling || AspenYoung))
        {
            PendingSkin[Slot]=S.Owner->LanternYoungBatch(*Group,uint64(S.Field.Seed)^Code(K),!AspenYoung);
            if (!PendingSkin[Slot].IsValid()) UE_LOG(LogTemp,Warning,TEXT("LANTERN_GAP spruce sapling count=%d"),Poses[Slot].Num());
        }
        if (!Group->IsRegistered() || Group->GetInstanceCount()!=Poses[Slot].Num()) return Reject(TEXT("registration_count"));
        return Lantern::MaterialAdmission::Accept(LanternArt!=nullptr,Group->GetMaterial(0)!=nullptr,
            LanternArt && Verdant::Lantern::StaticSourceMaterialsMatch(*Group),Group->GetMaterial(0)==Mat) || Reject(TEXT("bound_material_contract"));
    }

    template<class Stand>
    Result Advance(Stand& S,int First,int Original,int End,double Start)
    {
        const auto* Trees=S.Owner->ReadyCanopy();
        const auto* Terrain=S.Owner->ReadyValley();
        if (!Trees || !Terrain || !S.ValeReady || !S.HerbBase.IsValid() || S.World!=S.Owner->WorldId ||
            S.Digest!=Terrain->Digest || S.Revision!=1 || S.Owner->AuthoredRevision!=1 ||
            S.Owner->GetNetMode()!=NM_Standalone || S.Spikes!=Flowers.Num() || Paths.Num()!=14)
            return Result::Failed;
        const auto TimeLeft=[&](){return FPlatformTime::Seconds()-Start<(S.Owner->Recipe.ForestVersion ? .0024 : .00085);};
        const auto Group=[&](int K)->const TArray<FTransform>&
        {
            return K<Original ? S.Plants[K] : S.ValePlants[K-Original];
        };
        if (!Token)
        {
            Token=NewTicket();
            PriorKind=First;
            int Expected=Flowers.Num();
            for (int K=First;K<End;++K) Expected+=Group(K).Num();
            if (Expected<S.Flowers || !Work.Begin(*Trees,*Terrain,Token,Expected)) return Result::Failed;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (S.Owner->Recipe.ForestVersion==2 && Wildwood::ReviewLayer(TEXT("WoodlandRefuges")))
            {
                ExpectedFootprints=Expected;
                ExportInventory=Wildwood::ReviewLayer(TEXT("WoodlandInventory"));
                Footprints.Word(Expected);
                FirstSurvey=Wildwood::ReviewLayer(TEXT("WoodlandFirst")) && S.Owner->MidstoryStand.IsValid();
                if (FirstSurvey) Initial.reserve(Expected);
            }
#endif
        }
        // A return or rebuild can retire this owner before the job ends.
        // Never inspect the prefix while its worker still owns it.
        if (PlannedTrees && (Trees!=PlannedTrees || Terrain!=PlannedTerrain ||
            S.Owner->Recipe.ForestVersion!=2)) return Result::Failed;
        if (Preparation.IsValid())
        {
            if (!Preparation.IsReady()) return ++PlanningTicks<600 ? Result::Pending : Result::Failed;
            const bool Complete=Preparation.Get();
            Preparation=TFuture<bool>();
            if (!Complete) return Result::Failed;
            // Keep the four completed predecessors at their original addresses.
            // The worker only reads their sealed buffers while the game thread
            // validates real ground contacts and submits the earlier cohorts.
            if (Prepared->Ferns && Nursery.Models.Num()==FNursePlan::Kinds && S.Owner->MidstoryStand)
            {
                if (YoungTrial && !Wildwood::ReviewLayer(TEXT("WoodlandSerialOffers")))
                {
                    YoungTrial->Stand=S.Owner->MidstoryStand;
                    YoungTrial->Offers=Async(EAsyncExecution::ThreadPool,
                        [Job=Prepared,Canopy=S.Owner->WoodlandParents,World=S.Owner->ValleyWorld,
                         Mixed=S.Owner->MidstoryStand,Ticket=Token]()->TSharedPtr<FYoungTrial::FOffers>
                        {
                            const double Began=FPlatformTime::Seconds();
                            auto Draft=MakeShared<FYoungTrial::FOffers>();
                            Draft->Rights=MakeUnique<W::Rights>(W::Rights{*Canopy,*World,Ticket,Job->Prior,
                                *Job->Brush,*Job->Young,*Job->Shade,*Job->Ferns});
                            Draft->Layer=MakeUnique<W::CanopyLayer>(*Draft->Rights);
                            if (!Draft->Layer->Begin(*Mixed,Ticket,true) ||
                                !Draft->Layer->PrepareContacts(Ticket,[&]{return Job->Cancelled.Load();})) return {};
                            Draft->Ms=1000.*(FPlatformTime::Seconds()-Began);
                            return Draft;
                        });
                }
                bool OfferSlopes=S.Owner->Recipe.BankEdition==1 && Wildwood::ReviewLayer(TEXT("WoodlandHillside"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                // Measure a final pass on the original inland stand independently
                // of the riverbank edition. Never derive placements from the walk.
                Nursery.GroveStudy=Nursery.Extend && S.Owner->Recipe.BankEdition==0 &&
                    S.Owner->Recipe.ForestVersion==2 && S.Digest==0x845b1ddbu &&
                    Trees->Snapshot()==0x7a44f0a524e30890ull &&
                    Wildwood::ReviewLayer(TEXT("LivingCanopyGroves")) &&
                    Wildwood::ReviewLayer(TEXT("LivingCanopyWalk")) &&
                    !Wildwood::ReviewLayer(TEXT("WoodlandShoulderControl"));
                if (Nursery.GroveStudy)
                {
                    Nursery.AddGroves=!Wildwood::ReviewLayer(TEXT("LivingCanopyGrovesControl"));
                    OfferSlopes=Nursery.AddGroves;
                }
#endif
                Nursery.Task=Async(EAsyncExecution::ThreadPool,
                    [Job=Prepared,Canopy=S.Owner->WoodlandParents,World=S.Owner->ValleyWorld,
                     Mixed=S.Owner->MidstoryStand,Ticket=Token,Extend=Nursery.Extend,
                     Shoulder=!Wildwood::ReviewLayer(TEXT("WoodlandShoulderControl")),
                     Banks=S.Owner->Recipe.BankEdition==1 && Wildwood::ReviewLayer(TEXT("WoodlandBankFringe")),
                     Contour=Wildwood::ReviewLayer(TEXT("WoodlandBankContour")),
                     Hills=OfferSlopes]()->TSharedPtr<FNursePlan>
                    {
                        const W::Rights Prior{*Canopy,*World,Ticket,Job->Prior,*Job->Brush,
                            *Job->Young,*Job->Shade,*Job->Ferns};
                        auto Plan=MakeShared<FNursePlan>();
                        if (!Plan->Build(*Job,Prior,*Mixed,Extend,Shoulder,Banks,Contour,Hills)) return {};
                        return Plan;
                    });
            }
            else Prepared->Stones.Empty();
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_PLAN ready=1 complete=%d ticks=%d worker_ms=%.3f"),
                Prepared->Ferns ? 1 : 0,PlanningTicks,Prepared->DurationMs);
        }
        if (!Work.Current(*Trees,*Terrain,Token)) return Result::Failed;
        while (PriorKind<=End && TimeLeft())
        {
            const int K=PriorKind;
            const int N=K==End ? Flowers.Num() : Group(K).Num();
            const int Stop=FMath::Min(N,PriorSlot+64);
            auto* Mesh=K<Original && N ? S.ArtFor(K) : nullptr;
            if (K<Original && N && !Mesh) return Result::Failed;
            const auto Bounds=Mesh ? Mesh->GetBoundingBox() : FBox(ForceInit);
            for (;PriorSlot<Stop;++PriorSlot)
            {
                FVector Disk;
                if (K==End) Disk=Flowers[PriorSlot];
                else
                {
                    const auto& Pose=Group(K)[PriorSlot];
                    const auto P=Pose.GetLocation()*.01;
                    const auto Scale=Pose.GetScale3D();
                    double R;
                    if (K>=Original)
                        R=Scale.X*Biosphere::Vale::Forms[K-Original].TiltedRadiusM;
                    else
                    {
                        const auto Box=Bounds.TransformBy(Pose);
                        R=.01*((Box.GetCenter()-Pose.GetLocation()).Size2D()+Box.GetExtent().Size2D());
                        if (S.Motion[K]) R+=.36;
                    }
                    Disk=FVector(P.X,P.Y,R);
                }
                if (Disk.Z>3.) Large.Add(Disk);
                const double Radius=FMath::Min(Disk.Z,3.);
                if (!Work.Keep(Disk.X,Disk.Y,Radius)) return Result::Failed;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (ExpectedFootprints)
                {
                    if (FirstSurvey) Initial.push_back({Disk.X,Disk.Y,Radius});
                    if (ExportInventory) RecordDisc(Disk.X,Disk.Y,Radius);
                    Footprints.Disc(Disk.X,Disk.Y,Radius);
                    if (++Observed==ExpectedFootprints)
                        UE_LOG(LogTemp,Display,TEXT("WOODLAND_PRIOR digest=%08x canopy=%016llx count=%d stamp=%016llx"),
                            Terrain->Digest,uint64(Trees->Snapshot()),Observed,uint64(Footprints.Value));
                }
#endif
            }
            if (PriorSlot==N) {++PriorKind;PriorSlot=0;}
        }
        if (PriorKind<=End) return Result::Pending;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FirstSurvey)
        {
            if (!Sites && !InspectWood(S,*Trees,*Terrain,TimeLeft)) return Result::Pending;
            if (Wildwood::ReviewLayer(TEXT("WoodlandEarly")))
            {
                const auto Step=ReserveYoung(S,*Trees,*Terrain,TimeLeft);
                if (Step==Result::Pending) return Step;
                if (Step==Result::Failed)
                {
                    UE_LOG(LogTemp,Warning,TEXT("WOODLAND_EARLY rejected=1 prior retained"));
                    YoungTrial.Reset();
                }
                Replant.Reset();
            }
            Sites.reset();
            Early.Reset();
            FirstSurvey=false;
            Initial.clear();
        }
        // Only the fresh experiment has a complete sapling cohort now.
        // Register one hidden batch per tick and expose all three together
        // before starting the derived floor. Do not need that floor's rights.
        if (YoungTrial && YoungTrial->Reserved)
        {
            if (!TimeLeft()) return Result::Pending;
            const auto Ready=YoungTrial->Advance(S,*this,*Trees,*Terrain,TimeLeft);
            if (Ready==Result::Pending) return Ready;
            if (Ready==Result::Failed) return Ready;
            YoungTrial->Show(S.YoungBatches);
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_FIRST_REVEAL count=%d groups=3"),YoungTrial->Count);
            YoungTrial.Reset();
        }
#endif
        if (!PlannedTrees && S.Owner->Recipe.ForestVersion==2 && YoungTrial &&
            !BrushPaths.IsEmpty() && Juveniles.Meshes.Num() && !Wetland.Meshes.Num() &&
            !Wildwood::ReviewLayer(TEXT("WoodlandRefuges")) && !Wildwood::ReviewLayer(TEXT("WoodlandSerial")))
        {
            if (!TimeLeft()) return Result::Pending;
            PlannedTrees=Trees;
            PlannedTerrain=Terrain;
            Prepared->Stones=S.RockCells;
            Preparation=Async(EAsyncExecution::ThreadPool,
                [Job=Prepared,Canopy=S.Owner->WoodlandParents,World=S.Owner->ValleyWorld,Ticket=Token]()
                {
                    const double Began=FPlatformTime::Seconds();
                    const bool Complete=Job->Generate(*Canopy,*World,Ticket);
                    Job->DurationMs=(FPlatformTime::Seconds()-Began)*1000.;
                    return Complete;
                });
            return Result::Pending;
        }
        while (!Work.Ready() && TimeLeft())
            if (!Work.Step(*Trees,*Terrain,Token,16)) return Result::Failed;
        if (!Work.Ready()) return Result::Pending;
        const auto Rows=Work.Resolve(*Trees,*Terrain,Token);
        if (!Rows) return Result::Failed;
        while (Check<int(Rows->size()) && TimeLeft())
        {
            const int Stop=FMath::Min(Check+8,int(Rows->size()));
            for (;Check<Stop;++Check)
                if (!Fit(S,*Terrain,(*Rows)[Check])) return Result::Failed;
        }
        if (Check<int(Rows->size()) || !TimeLeft()) return Result::Pending;
        if (Upload<GroundSlots)
        {
            const int K=Upload++;
            return Send(S,K,Original) ? Result::Pending : Result::Failed;
        }
        for (int K=0;K<GroundSlots;++K)
        {
            if (Poses[K].IsEmpty()) continue;
            const auto* B=Pending[K].Get();
            if (!B || !B->IsRegistered() || B->GetInstanceCount()!=Poses[K].Num()) return Result::Failed;
            if (B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() || B->IsPSOPrecaching())
                return ++Waiting<240 ? Result::Pending : Result::Failed;
        }
        if (!Total) return Result::Failed;
        if (!GroundVisible && S.Owner->Recipe.ForestVersion==2)
        {
            Reveal(0,GroundSlots);
            GroundVisible=true;
            return Result::Pending;
        }
        if (BrushPaths.IsEmpty()) return Result::Done;
        // Keep the original plan frozen. If this optional last pass fails,
        // release only its own hidden groups and publish the prior layer.
        if (BrushReady) return AdvanceExtra(S,*Trees,*Terrain,Original,TimeLeft);
        const auto Brush=AdvanceBrush(S,*Trees,*Terrain,Original,TimeLeft);
        if (Brush==Result::Pending) return Brush;
        if (Brush==Result::Failed)
        {
            for (int K=GroundSlots;K<BrushEnd;++K)
            {
                if (auto* B=Pending[K].Get()) B->DestroyComponent();
                Pending[K].Reset();
                if (auto* B=PendingSkin[K].Get()) B->DestroyComponent();
                PendingSkin[K].Reset();
            }
            BrushCount=0;
            UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_COPSE fallback=prior"));
        }
        else UE_LOG(LogTemp,Display,TEXT("WILDWOOD_COPSE proposed=%d added=%d ids=%016llx"),
                    BrushCheck,BrushCount,BrushHash);
        if (Brush==Result::Done && (Juveniles.Meshes.Num() || Wetland.Meshes.Num()))
        {
            BrushReady=true;
            return Result::Pending;
        }
        return Result::Done;
    }

    template<class Stand,class Time>
    Result AdvanceBrush(Stand& S,const W::Canopy& Trees,const W::World& Terrain,int Original,const Time& Left)
    {
        if (!Left()) return Result::Pending;
        if (!Thicket) Thicket=Prepared->Brush;
        if (!Thicket)
        {
            Thicket=MakeShared<W::Thicket>();
            if (!Thicket->Begin(Trees,Terrain,Token,Work)) return Result::Failed;
        }
        while (!Thicket->Ready() && Left())
            if (!Thicket->Step(Trees,Terrain,Token,Work,16)) return Result::Failed;
        if (!Thicket->Ready()) return Result::Pending;
        const auto Rows=Thicket->Resolve(Trees,Terrain,Token,Work);
        if (!Rows) return Result::Failed;
        while (BrushCheck<int(Rows->size()) && Left())
        {
            const auto& Bud=(*Rows)[BrushCheck++];
            if (!Biosphere::Copse::Find(Bud.Code) || !Fit(S,Terrain,Bud)) return Result::Failed;
        }
        if (!Left() || BrushCheck<int(Rows->size())) return Result::Pending;
        if (BrushUpload<BrushEnd)
            return Send(S,BrushUpload++,Original) ? Result::Pending : Result::Failed;
        for (int K=GroundSlots;K<BrushEnd;++K)
        {
            if (Poses[K].IsEmpty()) continue;
            const auto* B=Pending[K].Get();
            if (!B || !B->IsRegistered() || B->GetInstanceCount()!=Poses[K].Num()) return Result::Failed;
            if (B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() || B->IsPSOPrecaching())
                return ++BrushWaiting<240 ? Result::Pending : Result::Failed;
        }
        if (!BrushCount) return Result::Failed;
        if (S.Owner->Recipe.ForestVersion==2) Reveal(GroundSlots,BrushEnd);
        return Result::Done;
    }

    // Reused forms own no additional asset requests. Their hidden batches
    // still require separate publication, readiness checks and rollback.
    static int SectionSize(const FSection& Part,int First)
    {
        if (First==BankEnd) return ShadeSlots;
        if (First==ShadeEnd) return Slots-ShadeEnd;
        return Part.Meshes.Num();
    }
    template<class Stand>
    Result PublishSection(Stand& S,int Original,FSection& Part,int First)
    {
        if (!Part.Count) return Result::Failed;
        const int Groups=SectionSize(Part,First);
        while (Part.Sent<Groups && Poses[First+Part.Sent].IsEmpty()) ++Part.Sent;
        if (Part.Sent<Groups)
            return Send(S,First+Part.Sent++,Original) ? Result::Pending : Result::Failed;
        for (int K=First;K<First+Part.Sent;++K)
        {
            if (Poses[K].IsEmpty()) continue;
            const auto* B=Pending[K].Get();
            if (!B || !B->IsRegistered() || B->GetInstanceCount()!=Poses[K].Num()) return Result::Failed;
            if (B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() || B->IsPSOPrecaching())
                return ++Part.Wait<240 ? Result::Pending : Result::Failed;
        }
        if (S.Owner->Recipe.ForestVersion==2) Reveal(First,First+Part.Sent);
        return Result::Done;
    }

    void FinishSection(FSection& Part,int First,const TCHAR* Kind,Result Status)
    {
        Part.Finished=true;
        if (Status==Result::Done)
        {
            ExtraCount+=Part.Count;
            if (First==ShadeEnd)
            {
                UE_LOG(LogTemp,Display,TEXT("WILDWOOD_BRAKES proposed=%d added=%d ids=%016llx bytes=%llu ticks=%d"),
                    Part.Checked,Part.Count,Part.Ids,uint64(Colonies->Bytes()),FernTicks);
                return;
            }
            if (First==BankEnd)
            {
                UE_LOG(LogTemp,Display,TEXT("WILDWOOD_DRIFTS proposed=%d added=%d ids=%016llx bytes=%llu ticks=%d"),
                    Part.Checked,Part.Count,Part.Ids,uint64(Drifts->Bytes()),ShadeTicks);
                return;
            }
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_EXTRA layer=%s proposed=%d added=%d ids=%016llx"),
                Kind,Part.Checked,Part.Count,Part.Ids);
            return;
        }
        for (int K=First;K<First+SectionSize(Part,First);++K)
        {
            if (auto* B=Pending[K].Get()) B->DestroyComponent();
            Pending[K].Reset();
            if (auto* B=PendingSkin[K].Get()) B->DestroyComponent();
            PendingSkin[K].Reset();
            Poses[K].Reset();
        }
        UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_EXTRA layer=%s fallback=prior"),Kind);
    }

    template<class Stand,class Time>
    Result GrowYoung(Stand& S,const W::Canopy& Trees,const W::World& Terrain,int Original,const Time& Left)
    {
        if (!Growth) Growth=Prepared->Young;
        if (!Growth)
        {
            Growth=MakeShared<W::AdvanceGrowth>();
            if (!Growth->Begin(Trees,Terrain,Token,Work,*Thicket)) return Result::Failed;
        }
        while (!Growth->Ready() && Left())
            if (!Growth->Step(Trees,Terrain,Token,Work,*Thicket,16)) return Result::Failed;
        if (!Growth->Ready()) return Result::Pending;
        const auto Rows=Growth->Resolve(Trees,Terrain,Token,Work,*Thicket);
        if (!Rows) return Result::Failed;
        while (Juveniles.Checked<int(Rows->size()) && Left())
        {
            const auto& B=(*Rows)[Juveniles.Checked++];
            if (!Arbor::Juvenile::Find(B.Code) || !Fit(S,Terrain,B)) return Result::Failed;
        }
        if (Juveniles.Checked<int(Rows->size()) || !Left()) return Result::Pending;
        return PublishSection(S,Original,Juveniles,BrushEnd);
    }

    template<class Stand,class Time>
    Result GrowShade(Stand& S,const W::Canopy& Trees,const W::World& Terrain,int Original,const Time& Left)
    {
        if (!Growth || !Growth->Ready() || !Drifts) return Result::Failed;
        while (!Drifts->Ready() && Left())
            if (!Drifts->Step(Trees,Terrain,Token,Work,*Thicket,*Growth,1)) return Result::Failed;
        if (!Drifts->Ready()) return Result::Pending;
        const auto Rows=Drifts->Resolve(Trees,Terrain,Token,Work,*Thicket,*Growth);
        if (!Rows) return Result::Failed;
        return FitSection(S,Terrain,Original,Left,Shade,BankEnd,*Rows);
    }

    template<class Stand,class Time>
    Result GrowBrakes(Stand& S,const W::Canopy& Trees,const W::World& Terrain,int Original,const Time& Left)
    {
        if (!Growth || !Drifts || !Colonies) return Result::Failed;
        while (!Colonies->Ready() && Left())
            if (!Colonies->Step(Trees,Terrain,Token,Work,*Thicket,*Growth,*Drifts,S,1)) return Result::Failed;
        if (!Colonies->Ready()) return Result::Pending;
        const auto Rows=Colonies->Resolve(Trees,Terrain,Token,Work,*Thicket,*Growth,*Drifts);
        if (!Rows) return Result::Failed;
        return FitSection(S,Terrain,Original,Left,Ferns,ShadeEnd,*Rows);
    }

    template<class Stand,class Time>
    Result FitSection(Stand& S,const W::World& Terrain,int Original,const Time& Left,
                      FSection& Part,int First,std::span<const W::Bud> Rows)
    {
        const int End=First+SectionSize(Part,First);
        while (Part.Checked<int(Rows.size()) && Left())
        {
            const auto& B=Rows[Part.Checked++];
            int K=First;
            while (K<End && Code(K)!=B.Code) ++K;
            if (K==End || !Fit(S,Terrain,B,K)) return Result::Failed;
        }
        if (Part.Checked<int(Rows.size()) || !Left()) return Result::Pending;
        return PublishSection(S,Original,Part,First);
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    template<class Stand,class Time>
    Result GrowMargin(Stand& S,const W::Canopy& Trees,const W::World& Terrain,int Original,const Time& Left)
    {
        auto& Island=*S.Owner.Get();
        if (!River || !River->Current(Island,Terrain)) return Result::Failed;
        while (River->Masks.Num()<River->Nodes && Left())
            if (!River->IndexMore(Island)) return Result::Failed;
        if (River->Masks.Num()!=River->Nodes || !Left()) return Result::Pending;
        const auto Read=[&](int I,int J){return River->Read(Island,I,J);};
        const auto Clear=[&](double X,double Y,double R)
        {
            const double Edge=R+.04;
            if (!Thicket->ClearMargin(Work,X,Y,Edge) || S.OnStone(X,Y,R) ||
                S.Floodplain(X,Y,S.Ground(X,Y))) return false;
            double Gap;
            S.Cover(X,Y,Gap);
            if (Gap<Edge+.25) return false;
            for (const auto& V:Large)
                if (FMath::Square(X-V.X)+FMath::Square(Y-V.Y)<=FMath::Square(Edge+V.Z)) return false;
            // A fern, shrub or tree already occupies its full swept disc.
            for (int K=BrushEnd;K<FirEnd;++K)
                for (const auto& T:Poses[K])
                {
                    const auto P=T.GetLocation()*.01;
                    const auto& Form=Arbor::Juvenile::Forms[K-BrushEnd];
                    if (FMath::Square(X-P.X)+FMath::Square(Y-P.Y)<=
                        FMath::Square(Edge+Form.TiltedRadiusM*T.GetScale3D().X)) return false;
                }
            return true;
        };
        auto& Plan=River->Plan;
        while (!Plan.Ready() && Left())
            if (!Plan.Step(Terrain,Trees,River->Ticket,1,Read,Clear)) return Result::Failed;
        if (!Plan.Ready()) return Result::Pending;
        const auto N=Plan.Count(Terrain,Trees,River->Ticket);
        if (!N) return Result::Failed;
        while (Wetland.Checked<int(*N) && Left())
        {
            const auto Row=Plan.Get(Terrain,Trees,River->Ticket,Wetland.Checked++);
            if (!Row) return Result::Failed;
            const auto& B=Row->Plant;
            const auto* Art=Arbor::Wetland::Find(B.Code);
            if (!Art || !Clear(B.X,B.Y,B.RadiusM) ||
                W::FreshBank::Seat(Read,B.X,B.Y,*Art,B.Size)!=Row->Plane) return Result::Failed;
            // Neither an estuary sample nor a dry gap can replace the same
            // live, supplied freshwater reach used to select this margin.
            const auto ToWorld=[&](double X,double Y,double Z)
            {
                return S.Origin.TransformPosition(FVector(X,Y,Z)*100.);
            };
            const auto Water=Confluence::AtReach(Island,ToWorld(Row->WitnessX,Row->WitnessY,Row->Plane.Z));
            const auto Root=Confluence::At(Island,ToWorld(B.X,B.Y,Row->Plane.Z));
            const double ErrorM=FMath::Abs(S.Ground(B.X,B.Y)-Row->Plane.Z);
            if (Water.World!=S.World || Root.World!=S.World || Water.Body!=Confluence::EBody::Channel ||
                !Water.DischargeM3s.IsSet() || !(Water.DischargeM3s.GetValue()>0.) ||
                Root.Body!=Confluence::EBody::Dry || !(ErrorM<=.00001))
            {
                UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_MARGIN rejected=%llu xy=%.5f,%.5f error_m=%.8f water=%d root=%d"),
                    uint64(B.Id),B.X,B.Y,ErrorM,int(Water.Body),int(Root.Body));
                return Result::Failed;
            }
            if (!StoreExtra(Wetland,FirEnd+int(B.Code)-431,B,Row->Plane)) return Result::Failed;
        }
        if (Wetland.Checked<int(*N) || !Left()) return Result::Pending;
        return PublishSection(S,Original,Wetland,FirEnd);
    }

#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Read the exact live offers while the complete population still owns
    // its vetoed footprints. This screen grants no body or rabbit refuge.
    template<class Stand>
    void SurveyShelter(const Stand& S,const W::Canopy& Trees,const W::World& Terrain) const
    {
        const auto* Land=S.Owner.Get();
        const auto* Registry=Land->GetWorld()->template GetSubsystem<UWildlifeWorld>();
        TArray<Wilds::Warren::Mouth> Offers;
        const W::Rights Rights{Trees,Terrain,Token,Work,*Thicket,*Growth,*Drifts,*Colonies};
        if (!Rights.Current() || !Registry || !Registry->ReadWarrens(*Land,Offers))
        {
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_REFUGES current=0"));
            return;
        }
        int32 Seated=0,Clear=0;
        for (const auto& M:Offers)
        {
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_LIP id=%llu key=%u stamp=%016llx"),
                uint64(M.Id),M.Key,uint64(Relics::FSurveyStamp::Lip(M)));
            if (ExportInventory)
            {
                const double Coords[]={M.X,M.Y,M.Z,M.OutX,M.OutY};
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_OFFER id=%llu tree=%llu key=%u raw=%s"),
                    uint64(M.Id),uint64(M.TreeId),M.Key,
                    *FBase64::Encode(reinterpret_cast<const uint8*>(Coords),sizeof(Coords)));
            }
            size_t Lo=0,Hi=Trees.Count();
            while (Lo<Hi)
            {
                const auto Mid=(Hi+Lo)/2;
                const auto Parent=Trees.Parent(Mid);
                if (!Parent) return;
                if (Parent->Id<M.TreeId) Lo=Mid+1;
                else Hi=Mid;
            }
            const auto Seat=Relics::Entrance(Terrain,Trees,Lo,M,[](double,double,double){return true;});
            if (!Seat) continue;
            ++Seated;
            bool Stone=false,Prior=false,Blocked=false;
            const auto Inspect=[&](double X,double Y,double Radius)
            {
                Stone|=S.OnStone(X,Y,Radius);
                for (const auto& V:Large)
                    if (FMath::Square(X-V.X)+FMath::Square(Y-V.Y)<=FMath::Square(Radius+V.Z)) Prior=true;
                Blocked|=!Rights.Clear(X,Y,Radius).value_or(false);
                return true;
            };
            if (!Seat->Bed.ClearAll(Inspect)) continue;
            for (const auto& Fan:Seat->Spoil) Inspect(Fan.Centre.X,Fan.Centre.Y,Fan.RadiusM);
            Clear+=int(!Stone && !Prior && !Blocked);
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_LIP key=%u id=%llu stone=%d large=%d plants=%d"),
                M.Key,uint64(M.Id),int(Stone),int(Prior),int(Blocked));
        }
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_REFUGES current=1 offers=%d seated=%d clear=%d admitted=0"),
            Offers.Num(),Seated,Clear);
    }
#endif

    template<class Stand,class Time>
    Result AdvanceExtra(Stand& S,const W::Canopy& Trees,const W::World& Terrain,int Original,const Time& Left)
    {
        if (!Left()) return Result::Pending;
        if (!Thicket || !Thicket->Ready() || !Thicket->Current(Trees,Terrain,Token,Work)) return Result::Failed;
        if (!Juveniles.Finished && Juveniles.Meshes.Num())
        {
            const auto Step=GrowYoung(S,Trees,Terrain,Original,Left);
            if (Step==Result::Pending) return Step;
            FinishSection(Juveniles,BrushEnd,TEXT("Juvenile"),Step);
            if (Step==Result::Done && Wildwood::YoungForest() && !Wetland.Meshes.Num() &&
                (S.Owner->Recipe.ForestVersion!=0 ||
                 (Wildwood::ReviewLayer(TEXT("WoodlandSample")) && Wildwood::ReviewLayer(TEXT("WoodlandShade")))))
            {
                Drifts=Prepared->Shade;
                if (Drifts) return Result::Pending;
                Drifts=MakeShared<W::DryShade>();
                if (Drifts->Begin(Trees,Terrain,Token,Work,*Thicket,*Growth)) return Result::Pending;
                FinishSection(Shade,BankEnd,TEXT("Shade"),Result::Failed);
                Drifts.Reset();
            }
            Growth.Reset();
            return Result::Pending;
        }
        if (Colonies)
        {
            const auto Step=++FernTicks<=(S.Owner->Recipe.ForestVersion ? 384 : 96) ? GrowBrakes(S,Trees,Terrain,Original,Left) : Result::Failed;
            if (Step==Result::Pending) return Step;
            FinishSection(Ferns,ShadeEnd,TEXT("Brakes"),Step);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Step==Result::Done && S.Owner->Recipe.ForestVersion==2 && Wildwood::ReviewLayer(TEXT("WoodlandRefuges")))
                SurveyShelter(S,Trees,Terrain);
            if (S.WoodTrial.Requested && S.WoodTrial.Sites)
            {
                bool Installed=false;
                if (Step==Result::Done && S.WoodTrial.Ticket==Token && Thicket && Growth && Drifts &&
                    !YoungTrial && !Wetland.Meshes.Num() && S.Owner.IsValid())
                {
                    const W::Rights FinalRights{Trees,Terrain,Token,Work,*Thicket,*Growth,*Drifts,*Colonies};
                    Installed=S.WoodTrial.Publish(S,FinalRights,S.Owner->Surface.Get(),Large);
                }
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_BODY installed=%d version=%u source=%llu generation=%llu stamp=%016llx"),
                    int(Installed),Relics::Bodies::Trial3303::Revision,uint64(S.WoodTrial.Sites->Token),
                    S.WoodTrial.Host.Generation,S.WoodTrial.Host.Receipt);
                if (!Installed) S.WoodTrial.Clear();
            }
#endif
            // The landscape takes these plans intact while it completes
            // the normal floor. Reject combinations with a new bank cohort.
            if (Step==Result::Done && YoungTrial && !Wetland.Meshes.Num() && S.Owner->MidstoryStand)
                return Result::Done;
            YoungTrial.Reset();
            Colonies.Reset();
            Drifts.Reset();
            Growth.Reset();
        }
        if (Drifts)
        {
            // Include planning, fitting, registration and tree/PSO waits in
            // this deadline. A late optional layer must not hold the forest.
            const auto Step=++ShadeTicks<=(S.Owner->Recipe.ForestVersion ? 192 : 48) ? GrowShade(S,Trees,Terrain,Original,Left) : Result::Failed;
            if (Step==Result::Pending) return Step;
            FinishSection(Shade,BankEnd,TEXT("Shade"),Step);
            if (Step==Result::Done && (S.Owner->Recipe.ForestVersion!=0 || Wildwood::ReviewLayer(TEXT("WoodlandBrakes"))))
            {
                Colonies=Prepared->Ferns;
                if (Colonies) return Result::Pending;
                Colonies=MakeShared<W::Brakes>();
                if (Colonies->Begin(Trees,Terrain,Token,Work,*Thicket,*Growth,*Drifts,S.Owner->Recipe.ForestVersion==2)) return Result::Pending;
                FinishSection(Ferns,ShadeEnd,TEXT("Brakes"),Result::Failed);
                Colonies.Reset();
            }
            Drifts.Reset();
            Growth.Reset();
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (!Wetland.Finished && Wetland.Meshes.Num())
        {
            const auto Step=GrowMargin(S,Trees,Terrain,Original,Left);
            if (Step==Result::Pending) return Step;
            FinishSection(Wetland,FirEnd,TEXT("Wetland"),Step);
            River.Reset();
        }
#endif
        return Result::Done;
    }
};
}
