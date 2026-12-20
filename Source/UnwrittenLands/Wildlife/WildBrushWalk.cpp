#include "WildBrushWalk.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "LivingWilds.h"
#include "WildShapes.h"
#include "WildRigStudy.h"
#include "../Horizon.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimCurveTypes.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Animation/AttributesContainer.h"
#include "BonePose.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Rendering/ColorVertexBuffer.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"

namespace Wilds::BrushWalk
{
constexpr const TCHAR* Folder=TEXT("/Game/UnwrittenLands/Wildlife/Staging/BrushWalk147/");
constexpr const TCHAR* Digest=TEXT("8341b08fa9e0a8f6f3a773ea7f129371a46673aadb8ca0516587c3d912a913ac");

struct Sample
{
    const TCHAR* Role=nullptr;
    double Phase=0.;
};

// Units are cm and seconds. Infer the clip from the actual host leg,
// never the visit number, a camera position or a recorded wall clock.
static Sample Select(const FWildSite& Site,const FTransform& Lane,double Now)
{
    using Warren::Step;
    if (Site.RabbitLeg.Num()!=1) return {};
    const auto& L=Site.RabbitLeg[0];
    const double Age=Now-L.Start;
    if (!L.bLow || L.bFeeding || !FMath::IsFinite(Age+L.InitialDuck+L.InitialLift+L.StartYaw+L.Duration) ||
        FMath::Abs(L.InitialLift)>.0001 || L.From.ContainsNaN() || L.To.ContainsNaN()) return {};
    const auto In=Lane.GetUnitAxis(EAxis::X).GetSafeNormal2D();
    const auto A=L.From-Lane.GetLocation(),B=L.To-Lane.GetLocation();
    if (FMath::Max(FMath::Abs((A^In).Z),FMath::Abs((B^In).Z))>.01) return {};
    const double From=A|In,To=B|In;
    const double Start=FMath::FindDeltaAngleDegrees(In.Rotation().Yaw,double(L.StartYaw));
    const double Pivot=L.PivotLead();
    const auto State=Site.Den.Phase;
    const auto Near=[](double X,double Y){return FMath::Abs(X-Y)<.01;};
    // An interrupted pivot freezes at the previous accepted angle.
    constexpr double Cut=43.62008799878622; // 180 * smoothstep((2/24)/.26)
    if (Near(From,52.) && Near(To,52.) && L.From.Equals(L.To,.0001) &&
        (State==Step::Retry || State==Step::Wait) && !L.bLeaving &&
        L.InitialDuck==1.f && Near(FMath::Abs(Start),Cut) && FMath::Abs(L.Duration-.12)<.00001 && Age>=0.)
        return Age<.12 ? Sample{Start>0.?TEXT("BraceRight"):TEXT("BraceLeft"),Age/.12} :
            Sample{TEXT("LowHold"),0.};
    if (FMath::Abs(L.Duration-.43)>.00001) return {};
    if (Near(From,-55.) && Near(To,52.) && !L.bLeaving && L.InitialDuck==0.f &&
        (State==Step::Enter || State==Step::Wait) && Near(Start,22.781436367754726))
    {
        const double Lead=L.FoldLead()+Pivot;
        if (Age < -Lead-.00001 || FMath::Abs(Lead-.15290652)>.00002) return {};
        if (Age<0.) return {TEXT("EnterFold"),FMath::Max(0.,1.+Age/Lead)};
        return Age<L.Duration ? Sample{TEXT("LowIn"),Age/L.Duration} : Sample{TEXT("LowHold"),0.};
    }
    if (!Near(From,52.) || !Near(To,-55.) || State!=Step::Leave || !L.bLeaving ||
        L.InitialDuck!=1.f || Age < -Pivot-.00001 || FMath::Abs(Pivot-.26)>.00001) return {};
    // Resolve the half-turn ambiguity exactly as RabbitYaw does. At
    // +180 and -180 the sign is otherwise lost by normalising headings.
    const double Delta=FMath::FindDeltaAngleDegrees(double(L.StartYaw),(L.To-L.From).Rotation().Yaw);
    const bool Right=Delta>0.;
    const bool First=Near(Start,0.) && Near(FMath::Abs(Delta),180.);
    if (!First && !(Near(Start,Right?Cut:-Cut) && Near(FMath::Abs(Delta),180.-Cut))) return {};
    if (Age<0.)
    {
        const auto* Role=First ? (Right?TEXT("PivotRight"):TEXT("PivotLeft")) :
                                 (Right?TEXT("FinishRight"):TEXT("FinishLeft"));
        return {Role,FMath::Max(0.,1.+Age/Pivot)};
    }
    if (Age<L.Duration) return {TEXT("LowOut"),Age/L.Duration};
    if (Age<=L.Duration+1./24.) return {TEXT("Recover"),0.};
    return {};
}

static bool Ready(const UWildRigStudy& Study,const UAnimSequence* Clip)
{
    const auto* Model=Study.AuthorBody.Get();
    if (!Study.bApprovedForBrushWalk || Study.Animal!=TEXT("BrushWalk") ||
        Study.SourceDigest!=Digest || Study.ReviewSource!=TEXT("BrushWalk-147.glb") ||
        Study.ReviewedRoles.Num()!=21 || !Study.MissingRoles.IsEmpty() ||
        !IsValid(Model) || Model->IsCompiling() || !Model->GetPathName().StartsWith(Folder) ||
        !IsValid(Model->GetSkeleton()) || !Model->GetSkeleton()->GetPathName().StartsWith(Folder) ||
        Model->GetMaterials().Num()!=1 || !IsValid(Model->GetMaterials()[0].MaterialInterface.Get()) ||
        !IsValid(Clip) || !Clip->GetPathName().StartsWith(Folder) ||
        Clip->GetSkeleton()!=Model->GetSkeleton() || Clip->HasRootMotion() || Clip->IsValidAdditive() ||
        !Clip->IsCompressedDataValid() || Clip->GetNumberOfSampledKeys()!=241 ||
        FMath::Abs(Clip->GetPlayLength()-1.f)>.00001f) return false;
    const auto& Ref=Model->GetRefSkeleton();
    if (Ref.GetNum()<27 || Ref.GetNum()>29) return false;
    for (const TCHAR* Name:{TEXT("nose"),TEXT("ear_left"),TEXT("ear_right"),TEXT("tail"),
                            TEXT("front_left"),TEXT("front_right"),TEXT("rear_left"),TEXT("rear_right")})
        if (Ref.FindBoneIndex(Name)==INDEX_NONE) return false;
    const auto* Render=Model->GetResourceForRendering();
    if (!Render || !Render->IsInitialized() || Render->LODRenderData.Num()!=1) return false;
    const auto& L=Render->LODRenderData[0];
    const auto& P=L.StaticVertexBuffers.PositionVertexBuffer;
    const auto& C=L.StaticVertexBuffers.ColorVertexBuffer;
    const auto* Weights=L.GetSkinWeightVertexBuffer();
    return L.GetTotalFaces()==3228 && L.GetNumVertices()>=1660 && L.GetNumVertices()<=3228*3 &&
        L.RenderSections.Num()==1 && L.RenderSections[0].BaseVertexIndex==0 &&
        L.RenderSections[0].NumVertices==L.GetNumVertices() &&
        P.GetAllowCPUAccess() && P.GetVertexData() && P.GetNumVertices()==L.GetNumVertices() &&
        C.GetNumVertices()==L.GetNumVertices() && Weights && Weights->GetNeedsCPUAccess() &&
        Weights->GetNumVertices()==L.GetNumVertices() && Weights->GetDataVertexBuffer()->GetWeightData();
}

// One bounded editor check before hiding the incumbent on this visit. Compare
// colour *at* each reference vertex, independent of order and seam splits.
// See BrushPigment.py for the grid, quantization and negative controls.
static bool Coat(const USkeletalMesh& Model,uint64 Generation)
{
    if (Model.GetMaterials()[0].MaterialInterface->GetPathName()!=
        FString(Folder)+TEXT("M_BrushShortCoat.M_BrushShortCoat")) return false;
    const auto& Buffers=Model.GetResourceForRendering()->LODRenderData[0].StaticVertexBuffers;
    const auto& Colours=Buffers.ColorVertexBuffer;
    if (!Colours.GetAllowCPUAccess() || !Colours.GetVertexData()) return false;
    const FColor Palette[]={
        {5,3,3,255},{6,4,3,255},{27,21,18,255},{35,23,17,255},
        {49,25,16,255},{80,43,26,255},{103,44,34,255},{163,131,95,255}};
    TArray<uint64> Rows;
    Rows.Reserve(int32(Colours.GetNumVertices()));
    int32 Rounded=0;
    for (uint32 I=0; I<Colours.GetNumVertices(); ++I)
    {
        const auto V=Buffers.PositionVertexBuffer.VertexPosition(I);
        const FColor C=Colours.VertexColor(I);
        if (V.ContainsNaN() || V.GetAbsMax()>40.f || C.A!=255) return false;
        // Preserve both wet pigments exactly. Only separated matte colours
        // tolerate one code point of linear/sRGB round trip error.
        const FColor* Match=nullptr;
        for (const FColor& P:Palette)
        {
            const int32 E=P.R<9 ? 0 : 1;
            if (FMath::Abs(int32(P.R)-int32(C.R))<=E && FMath::Abs(int32(P.G)-int32(C.G))<=E &&
                FMath::Abs(int32(P.B)-int32(C.B))<=E)
            {
                Match=&P;
                break;
            }
        }
        if (!Match) return false;
        Rounded+=int32(C!=*Match);
        const auto Cell=[](double X,double Offset) -> uint64
        {
            return uint64(4096+FMath::FloorToInt((X-Offset)*100.));
        };
        Rows.Add((Cell(V.X,.007962)<<50)|(Cell(V.Y,.005854)<<37)|(Cell(V.Z,.009917)<<24)|
                 (uint64(Match->R)<<16)|(uint64(Match->G)<<8)|uint64(Match->B));
    }
    Rows.Sort();
    uint64 Stamp=14695981039346656037ull;
    int32 Unique=0,Wet=0;
    for (int32 I=0; I<Rows.Num(); ++I)
    {
        if (I && Rows[I]==Rows[I-1]) continue;
        if (I && (Rows[I]>>24)==(Rows[I-1]>>24)) return false;
        ++Unique;
        Wet+=int32(((Rows[I]>>16)&255ull)<9);
        Stamp=(Stamp^Rows[I])*1099511628211ull;
    }
    UE_LOG(LogTemp,Display,TEXT("WILDS_COAT generation=%llu vertices=%d unique=%d wet=%d rounded=%d stamp=%llu"),
        Generation,Rows.Num(),Unique,Wet,Rounded,Stamp);
    return Unique==1660 && Wet==120 && Stamp==6353926943150300019ull;
}

static bool PoseBody(UPoseableMeshComponent& Body,const UAnimSequence& Clip,double Phase)
{
    auto& Bones=Body.RequiredBones;
    auto& Local=Body.BoneSpaceTransforms;
    if (!Bones.IsValid() || Bones.GetCompactPoseNumBones()!=Local.Num() ||
        Bones.GetSkeletonAsset()!=Clip.GetSkeleton() || Local.Num()<27 ||
        !(Phase>=0. && Phase<=1.)) return false;
    FMemMark Mark(FMemStack::Get());
    FCompactPose Pose;
    Pose.SetBoneContainer(&Bones);
    FBlendedCurve Curves;
    Curves.InitFrom(Bones);
    UE::Anim::FStackAttributeContainer Attributes;
    FAnimationPoseData Data(Pose,Curves,Attributes);
    Pose.ResetToRefPose();
    Clip.GetAnimationPose(Data,FAnimExtractContext(Phase*Clip.GetPlayLength(),false));
    for (const auto Bone:Pose.ForEachBoneIndex())
    {
        const auto& T=Pose[Bone];
        const int32 Index=Bones.MakeMeshPoseIndex(Bone).GetInt();
        if (!Local.IsValidIndex(Index) || !T.IsValid() ||
            !T.GetScale3D().Equals(FVector::OneVector,.0001)) return false;
        Local[Index]=T;
    }
    Body.RefreshBoneTransforms();
    return true;
}

// Mirror TestBrushWalk.envelope on the actual imported CPU weights,
// including the vertical projection of each vertex onto the bed.
static bool Clearance(const FTransform& Map,const FTransform& Lane,const FTransform& World,
                      TConstArrayView<FVector3f> Vertices,double& Ground,double& Other)
{
    Ground=Other=100.;
    const FVector Down=Lane.InverseTransformVectorNoScale(-FVector::UpVector);
    if (!(Down.Z<-.99) || Vertices.IsEmpty()) return false;
    for (const auto& Position:Vertices)
    {
        const auto P=World.TransformPosition(FVector(Position));
        if (P.ContainsNaN()) return false;
        const auto V=Lane.InverseTransformPosition(P);
        const auto Q=Map.InverseTransformPosition(P);
        const auto Foot=V-Down*(V.Z/Down.Z);
        const double East=Q.X+30000.,North=Q.Y-23600.;
        Ground=FMath::Min(Ground,V.Z);
        Other=FMath::Min(Other,FMath::Min(50.-V.Z,24.-FMath::Abs(V.Y)));
        Other=FMath::Min(Other,FMath::Min3(81.-FMath::Abs(V.X-6.),East,North));
        Other=FMath::Min(Other,(400.-East-North)/FMath::Sqrt(2.));
        const double FX=Down.X/Down.Z,FY=Down.Y/Down.Z;
        Other=FMath::Min3(Other,(81.-FMath::Abs(Foot.X-6.))/FMath::Sqrt(1.+FX*FX),
                          (24.-FMath::Abs(Foot.Y))/FMath::Sqrt(1.+FY*FY));
    }
    return Ground>=.05 && Other>=1.;
}
}

bool FWildBrushWalk::Draws(const UProceduralMeshComponent* Original) const
{
    // USceneComponent::IsVisible() is false on the hidden fallback.
    // Preserve exactly one subject while the replacement is submitted.
    return Original && Fallback.Get()==Original && Body.IsValid() && Body->IsVisible();
}

void FWildBrushWalk::ReleaseBody()
{
    if (auto* Old=Fallback.Get()) Old->SetHiddenInGame(false);
    Fallback.Reset();
    if (auto* Component=Body.Get()) Component->DestroyComponent();
    Body.Reset();
    if (Load && Load->IsActive())
    {
        if (Load->HasLoadCompleted()) Load->ReleaseHandle();
        else Load->CancelHandle();
    }
    Load.Reset();
}

void FWildBrushWalk::Clear()
{
    ReleaseBody();
    if (Generation)
        UE_LOG(LogTemp,Display,TEXT("WILDS_BRUSH end=%llu sampled=%d rejected=%d"),
            Generation,int32(Last>=0.),int32(Rejected));
    Generation=0;
    Last=-1.;
    Rejected=false;
}

void FWildBrushWalk::Present(ALivingWilds& Owner,const AIsland& Island,const FWildSite& Site,
                             const Wilds::Pose& Animal,double Now,UProceduralMeshComponent& Original)
{
    namespace B=Wilds::BrushWalk;
    using Step=Wilds::Warren::Step;
    const auto& Home=Site.Den.Home;
    const uint32 Id=Wilds::Member(Site.Key,0);
    const auto& Map=Island.GetActorTransform();
    if (Owner.GetNetMode()!=NM_Standalone || !Owner.HasAuthority() || !Site.ShelterGeneration ||
        Site.Key!=2712963596u || Id!=2218310907u || Home.Key!=Site.Key || Home.TreeId!=876188467258ull ||
        Home.Id!=10167019767438754ull || Island.Digest!=0x845b1ddbu ||
        Animal.Position.ContainsNaN() || !FMath::IsFinite(Now) ||
        !Map.GetScale3D().Equals(FVector::OneVector,.000001) ||
        !Map.GetUnitAxis(EAxis::Z).Equals(FVector::UpVector,.000001))
    {
        Clear();
        return;
    }
    if (Generation!=Site.ShelterGeneration)
    {
        Clear();
        Generation=Site.ShelterGeneration;
        const FSoftObjectPath Name(FString(B::Folder)+TEXT("DA_BrushWalk.DA_BrushWalk"));
        Load=UAssetManager::GetStreamableManager().RequestAsyncLoad(Name);
        UE_LOG(LogTemp,Display,TEXT("WILDS_BRUSH begin=%llu key=%u id=%u world=%s event=%llu"),
            Generation,Site.Key,Id,*Island.WorldId.ToString(EGuidFormats::Digits),uint64(Home.Id));
    }
    if (Rejected) return;
    auto Fail=[&](const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("WILDS_BRUSH fallback=%s generation=%llu t=%.6f"),Why,Generation,Now);
        Rejected=true;
        ReleaseBody();
    };
    if (Last<0. && (Site.Den.Phase==Step::Free || Site.Den.Phase==Step::Approach)) return;
    if (!Animal.Valid || !Load || !Load->IsActive() || !Load->HasLoadCompleted()) return Fail(TEXT("pending"));
    auto* Study=Cast<UWildRigStudy>(Load->GetLoadedAsset());
    if (!IsValid(Study)) return Fail(TEXT("asset"));

    // Same installed tangent and floor as the support preflight. Only
    // heading is taken from the horizontal flight. Never add procedural bob.
    const FVector Lip=Map.TransformPosition(100.*FVector(Home.X,Home.Y,Home.Z));
    const FVector Up=Map.TransformVectorNoScale(FVector(.020,-.095,1.).GetSafeNormal());
    const FVector In=Map.TransformVectorNoScale(FVector(-Home.OutX,-Home.OutY,0.).GetSafeNormal());
    const auto Frame=FRotationMatrix::MakeFromXZ(In-FVector::UpVector*((In|Up)/Up.Z),Up).ToQuat();
    const FTransform Lane(Frame,Lip);
    if (!Lane.IsValid()) return Fail(TEXT("mount"));
    const auto Part=B::Select(Site,Lane,Now);
    if (!Part.Role || (Last<0. && (FCString::Strcmp(Part.Role,TEXT("EnterFold"))!=0 || Part.Phase>.001)) ||
        (Last>=0. && !FMath::IsNearlyEqual(Now-Last,1./24.,.0001))) return Fail(TEXT("leg"));
    const FName Role(Part.Role);
    const auto* Clip=Study->ReviewedRoles.FindRef(Role).Get();
    if (!B::Ready(*Study,Clip) ||
        !(Clip->GetFName()==Role || Clip->GetName().EndsWith(FString(TEXT("_"))+Part.Role,
          ESearchCase::IgnoreCase))) return Fail(TEXT("binding"));
    if (Last<0. && FParse::Param(FCommandLine::Get(),TEXT("WarrenCoatAudit")) &&
        !B::Coat(*Study->AuthorBody.Get(),Generation)) return Fail(TEXT("coat"));
    const double Yaw=FMath::FindDeltaAngleDegrees(In.Rotation().Yaw,Site.RabbitYaw(Now));
    const double Size=.94+.12*Wilds::Unit(Id);
    const FVector Origin=Animal.Position-FVector::UpVector*(11.82*Size);
    const FTransform Placement(Frame*FQuat(FVector::UpVector,FMath::DegreesToRadians(Yaw)),Origin,FVector(Size));
    if (!Placement.IsValid()) return Fail(TEXT("transform"));
    auto* Current=Body.Get();
    if (!Current)
    {
        if (Last>=0. || Original.bHiddenInGame) return Fail(TEXT("lost"));
        Current=NewObject<UPoseableMeshComponent>(&Owner,NAME_None,RF_Transient);
        Body=Current;
        Current->SetHiddenInGame(true);
        Current->SetCastShadow(true);
        Current->SetCanEverAffectNavigation(false);
        Current->SetGenerateOverlapEvents(false);
        Current->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Current->SetMobility(EComponentMobility::Movable);
        Current->SetSkinnedAssetAndUpdate(Study->AuthorBody.Get());
        Current->SetupAttachment(Owner.GetRootComponent());
        Current->SetWorldTransform(Placement);
        Current->RegisterComponent();
        Current->SetComponentTickEnabled(false);
    }
    if (Current->GetSkinnedAsset()!=Study->AuthorBody.Get() || !Current->IsRegistered() ||
        !Current->IsRenderStateCreated() || (Last>=0. && !Current->IsVisible()) ||
        (Last>=0. && Fallback.Get()!=&Original)) return Fail(TEXT("component"));
    Current->SetWorldTransform(Placement);
    Current->UpdateLODStatus();
    if (!B::PoseBody(*Current,*Clip,Part.Phase)) return Fail(TEXT("pose"));
    const auto& L=Study->AuthorBody->GetResourceForRendering()->LODRenderData[0];
    auto* Weights=Current->GetSkinWeightBuffer(0);
    if (Weights!=L.GetSkinWeightVertexBuffer()) return Fail(TEXT("weights"));
    Matrices.Reset();
    Current->GetCurrentRefToLocalMatrices(Matrices,0);
    if (Matrices.Num()!=Study->AuthorBody->GetRefSkeleton().GetNum()) return Fail(TEXT("matrices"));
    USkinnedMeshComponent::ComputeSkinnedPositions(Current,Skin,Matrices,L,*Weights);
    double Ground=0.,Other=0.;
    if (Skin.Num()!=int32(L.GetNumVertices()) ||
        !B::Clearance(Map,Lane,Current->GetComponentTransform(),Skin,Ground,Other))
    {
        UE_LOG(LogTemp,Display,TEXT("WILDS_BRUSH outside=%.5f other=%.5f role=%s"),Ground,Other,Part.Role);
        return Fail(TEXT("contact"));
    }
    if (Current->bHiddenInGame!=(Last<0.) || Original.bHiddenInGame!=(Last>=0.)) return Fail(TEXT("visibility"));
    if (Last<0.)
    {
        Current->SetHiddenInGame(false);
        if (!Current->IsVisible()) return Fail(TEXT("unseen"));
        Fallback=&Original;
        Original.SetHiddenInGame(true);
    }
    Last=Now;
    UE_LOG(LogTemp,Display,TEXT("WILDS_BRUSH role=%s u=%.7f yaw=%.5f time=%.6f generation=%llu vertices=%d ground=%.6f other=%.6f origin=%.4f,%.4f,%.4f"),
        Part.Role,Part.Phase,Yaw,Now,Generation,Skin.Num(),Ground,Other,Origin.X,Origin.Y,Origin.Z);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBrushWalkClock,"Genesis.Wilds.BrushWalkClock",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBrushWalkClock::RunTest(const FString&)
{
    using Step=Wilds::Warren::Step;
    FWildSite Site;
    auto& L=Site.RabbitLeg.AddDefaulted_GetRef();
    const auto Lane=FTransform::Identity;
    const auto Check=[&](double T,const TCHAR* Expected,double Phase)
    {
        auto S=Wilds::BrushWalk::Select(Site,Lane,T);
        return S.Role && FCString::Strcmp(S.Role,Expected)==0 && FMath::Abs(S.Phase-Phase)<.00001;
    };
    L.From=FVector(-55.,0.,0.);
    L.To=FVector(52.,0.,0.);
    L.bLow=true;
    L.Duration=.43f;
    L.StartYaw=22.781436f;
    L.Start=L.FoldLead()+L.PivotLead();
    Site.Den.Phase=Step::Enter;
    TestTrue(TEXT("first fold"),Check(0.,TEXT("EnterFold"),0.));
    TestTrue(TEXT("moving"),Check(L.Start+.215,TEXT("LowIn"),.5));
    Site.Den.Phase=Step::Wait;
    TestTrue(TEXT("hold"),Check(5.,TEXT("LowHold"),0.));
    L.From.Y=.11;
    TestFalse(TEXT("lateral"),Wilds::BrushWalk::Select(Site,Lane,5.).Role!=nullptr);
    L.From.Y=0.;
    L.StartYaw=-22.781436f;
    TestFalse(TEXT("wrong grip"),Wilds::BrushWalk::Select(Site,Lane,5.).Role!=nullptr);
    L.From=FVector(52.,0.,0.);
    L.InitialDuck=1.f;
    for (const double Sign:{-1.,1.})
    {
        L.To=FVector(-55.,Sign*.0001,0.);
        L.bLeaving=true;
        L.Duration=.43f;
        L.StartYaw=0.f;
        L.Start=.26;
        Site.Den.Phase=Step::Leave;
        TestTrue(TEXT("actual half turn"),Check(.13,Sign>0.?TEXT("PivotRight"):TEXT("PivotLeft"),.5));
        L.StartYaw=float(Site.RabbitYaw(2./24.));
        L.To=L.From;
        L.bLeaving=false;
        L.Start=3./24.;
        L.Duration=.12f;
        Site.Den.Phase=Step::Retry;
        TestTrue(TEXT("planted brace"),Check(L.Start+.06,Sign>0.?TEXT("BraceRight"):TEXT("BraceLeft"),.5));
        const auto Stopped=L.StartYaw;
        L.StartYaw+=2.f;
        TestFalse(TEXT("other stop"),Wilds::BrushWalk::Select(Site,Lane,L.Start).Role!=nullptr);
        L.StartYaw=Stopped;
        L.To=FVector(-55.,0.,0.);
        L.bLeaving=true;
        L.Duration=.43f;
        L.Start=.26;
        Site.Den.Phase=Step::Leave;
        TestTrue(TEXT("resume"),Check(.13,Sign>0.?TEXT("FinishRight"):TEXT("FinishLeft"),.5));
        TestTrue(TEXT("move out"),Check(.475,TEXT("LowOut"),.5));
        TestTrue(TEXT("last sample"),Check(.71,TEXT("Recover"),0.));
        L.InitialLift=1.f;
        TestFalse(TEXT("unsupported lift"),Wilds::BrushWalk::Select(Site,Lane,.13).Role!=nullptr);
        L.InitialLift=0.f;
    }
    return true;
}
#endif
#endif
