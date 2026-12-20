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
#include "Components/BoxComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "UObject/UObjectGlobals.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Rendering/ColorVertexBuffer.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"
#include "CollisionQueryParams.h"
#include "WildBrushArrival.h"
#include "WildBrushSkin.h"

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
static Sample Select(const FWildSite& Site,const FTransform& Lane,double Now,bool Trial=false,bool Barrier=false)
{
    using Warren::Step;
    if (Site.RabbitLeg.Num()!=1) return {};
    const auto& L=Site.RabbitLeg[0];
    const double Age=Now-L.Start;
    if (!L.bLow || L.bFeeding || !FMath::IsFinite(Age+L.InitialDuck+L.InitialLift+L.StartYaw+L.Duration) ||
        L.From.ContainsNaN() || L.To.ContainsNaN()) return {};
    const auto In=Lane.GetUnitAxis(EAxis::X).GetSafeNormal2D();
    const auto A=L.From-Lane.GetLocation(),B=L.To-Lane.GetLocation();
    if (FMath::Max(FMath::Abs((A^In).Z),FMath::Abs((B^In).Z))>.01) return {};
    const double From=A|In,To=B|In;
    const double Start=FMath::FindDeltaAngleDegrees(In.Rotation().Yaw,double(L.StartYaw));
    const double Pivot=L.PivotLead();
    const auto State=Site.Den.Phase;
    const auto Near=[](double X,double Y){return FMath::Abs(X-Y)<.01;};
    // This cut belongs to a single reviewed exit. Preserve the previous
    // accepted lift and fold on the first stationary frame. Never stretch a
    // full-length hop or play a planted turn on a different interruption.
    constexpr double Stop=(15./24.-.26)/.43;
    constexpr double At=52.-107.*Stop*Stop*(3.-2.*Stop);
    if (Trial && Near(From,At) && !L.bLeaving && Near(FMath::Abs(Start),180.))
    {
        if (State==Step::Retry && Barrier && L.From.Equals(L.To,.0001) && Age>=0. &&
            FMath::Abs(L.Duration-.12)<.00001 &&
            FMath::Abs(L.InitialLift-Warren::LowLift(Stop,1.,0.))<.0001 &&
            FMath::Abs(L.InitialDuck-Warren::Duck(Stop,1.,1.,true,true))<.0001)
            return Age<L.Duration ? Sample{TEXT("Brake"),Age/L.Duration} : Sample{TEXT("LowHold"),0.};
        if (!Near(To,52.) || L.InitialDuck!=1.f || FMath::Abs(L.InitialLift)>.0001 ||
            FMath::Abs(L.Duration-.43)>.00001 || FMath::Abs(Pivot-.26)>.00001 ||
            Age < -Pivot-.00001 || !(State==Step::Enter || State==Step::Wait)) return {};
        // The box is removed only after a second refused departure. The
        // stationary pocket remains on this leg until a real new exit.
        if (Age>=L.Duration) return Barrier || State==Step::Wait ? Sample{TEXT("LowHold"),0.} : Sample{};
        if (!Barrier || State!=Step::Enter) return {};
        const double Delta=FMath::FindDeltaAngleDegrees(double(L.StartYaw),(L.To-L.From).Rotation().Yaw);
        if (Age<0.) return {Delta>0.?TEXT("PivotRight"):TEXT("PivotLeft"),FMath::Max(0.,1.+Age/Pivot)};
        return {TEXT("Retreat"),Age/L.Duration};
    }
    if (FMath::Abs(L.InitialLift)>.0001) return {};
    if (Barrier && !(Trial && State==Step::Leave && Near(From,52.) && Near(Start,0.) &&
        FMath::Abs(Age-Stop*.43)<.00001)) return {};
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

static bool Resources(const UWildRigStudy& Study,const UAnimSequence* Clip)
{
    const auto* Model=Study.AuthorBody.Get();
    if (Study.Animal!=TEXT("BrushWalk") ||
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
    if (Unique!=1660 || Wet!=120 || Stamp!=6353926943150300019ull) return false;
    return !FParse::Param(FCommandLine::Get(),TEXT("WarrenWeightAudit")) ||
           SkinAssignments(Model,Generation);
}

// Inspect only the transient draft from this editor import, before
// any actor sees it. Gameplay still checks approval on every pose.
static bool Draft()
{
    if (!IsInGameThread() || !FParse::Param(FCommandLine::Get(),TEXT("OriginalStudy147"))) return false;
    const FString Path=FString(Folder)+TEXT("DA_BrushWalk.DA_BrushWalk");
    const auto* Study=FindObject<UWildRigStudy>(nullptr,*Path);
    if (!IsValid(Study) || Study->bApprovedForBrushWalk || Study->GetPathName()!=Path ||
        Study->ReviewedRoles.Num()!=21) return false;
    for (const auto& Entry:Study->ReviewedRoles)
    {
        const auto* Clip=Entry.Value.Get();
        if (!Resources(*Study,Clip) || !(Clip->GetFName()==Entry.Key ||
            Clip->GetName().EndsWith(FString(TEXT("_"))+Entry.Key.ToString(),ESearchCase::IgnoreCase)))
        {
            UE_LOG(LogTemp,Display,TEXT("WILDS_DRAFT invalid_role=%s"),*Entry.Key.ToString());
            return false;
        }
    }
    return Coat(*Study->AuthorBody.Get(),0);
}

static FAutoConsoleCommand InspectDraft(TEXT("Genesis.CheckBrushDraft"),
    TEXT("Inspect a loaded, unapproved BrushWalk study without changing it."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        const bool Pass=Draft();
        UE_LOG(LogTemp,Display,TEXT("WILDS_DRAFT resources=%d"),int32(Pass));
    }));

// A parked rabbit samples the air only as the existing host's quiet
// deadline approaches. Reapproach pushes the deadline out again. There
// is no camera input, extra perception query, new AI clock or exit vote.
static bool ListenStep(double (&Pitch)[4],double Remaining,bool Waiting)
{
    if (!FMath::IsFinite(Remaining)) return false;
    const auto Ease=[](double X)
    {
        X=FMath::Clamp(X,0.,1.);
        return X*X*(3.-2.*X);
    };
    const double T=3.-Remaining;
    const auto Check=[&](double Begin,double Peak,double End)
    {
        return Ease((T-Begin)/(Peak-Begin))*Ease((End-T)/(End-Peak));
    };
    const double Sniff=Check(.41,.85,2.16);
    const double Wanted[]={
        -.061*Sniff,
        .254*Check(0.,.34,1.26),
        .207*Check(.67,1.03,1.94),
        -.088*Sniff*FMath::Sin((T-.41)*17.)
    };
    // Max local change per accepted 24 Hz frame. A resumed disturbance
    // settles even at maximum extension in four samples.
    constexpr double Limit[]={.016,.064,.052,.052};
    for (int32 Index=0; Index<4; ++Index)
    {
        double& P=Pitch[Index];
        if (!FMath::IsFinite(P) || !FMath::IsFinite(Wanted[Index])) return false;
        if (!Waiting)
        {
            // Any real exit should have reached the unmodified LowHold
            // well before the pivot. Never carry an edit into a moving leg.
            if (P!=0.) return false;
            continue;
        }
        const double Delta=Wanted[Index]-P;
        P=FMath::Abs(Delta)<=Limit[Index] ? Wanted[Index] :
            P+FMath::Clamp(Delta,-Limit[Index],Limit[Index]);
    }
    return true;
}

static bool ApplyListen(UPoseableMeshComponent& Body,const USkeletalMesh& Model,const double (&Pitch)[4])
{
    const auto& Ref=Model.GetRefSkeleton();
    auto& Local=Body.BoneSpaceTransforms;
    if (Ref.GetNum()!=Local.Num()) return false;
    static const FName Names[]={TEXT("neck"),TEXT("ear_left"),TEXT("ear_right"),TEXT("nose")};
    for (int32 I=0; I<4; ++I)
    {
        if (Pitch[I]==0.) continue;
        const int32 J=Ref.FindBoneIndex(Names[I]);
        if (!Local.IsValidIndex(J)) return false;
        const int32 Parent=Ref.GetParentIndex(J);
        if (!Local.IsValidIndex(Parent)) return false;
        // A native import can reorient joint axes. The source bind is
        // translation-only. Express component lateral in parent bind space.
        const auto Axis=Ref.GetBoneAbsoluteTransform(Parent).GetRotation().UnrotateVector(FVector::RightVector);
        if (!Axis.IsNormalized()) return false;
        Local[J].SetRotation(FQuat(Axis,Pitch[I])*Local[J].GetRotation());
        if (!Local[J].IsValid()) return false;
    }
    return true;
}

static bool PoseBody(UPoseableMeshComponent& Body,const UAnimSequence& Clip,double Phase,
                     const USkeletalMesh& Model,const double (&Pitch)[4],bool Apply)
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
    if (Apply && !ApplyListen(Body,Model,Pitch)) return false;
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
    Rejected=false;
    RunIn=false;
    Listening=false;
    for (double& V:ListeningPitch) V=0.;
    OutsideLeg=INDEX_NONE;
    Last=-1.;
}

void FWildBrushWalk::Present(ALivingWilds& Owner,const AIsland& Island,const FWildSite& Site,
                             const Wilds::Pose& Animal,double Now,UProceduralMeshComponent& Original,
                             const FWildWalk* Walk)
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
        Listening=FParse::Param(FCommandLine::Get(),TEXT("WarrenListen"));
        RunIn=FParse::Param(FCommandLine::Get(),TEXT("WarrenApproach"));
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
    const bool Exterior=Site.Den.Phase==Step::Free || Site.Den.Phase==Step::Approach;
    if (Last<0. && Exterior && !RunIn) return;
    // Stream during the planted wait only. A late asset must never enter
    // halfway through either hop, even if the first bound has not lifted.
    if (RunIn && Last<0. && B::Arrival::Feeding(Site,Now)) return;
    if (RunIn && Last<0. && Site.Den.Phase==Step::Free && Load && Load->IsActive() &&
        !Load->HasLoadCompleted()) return;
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
    const double Size=.94+.12*Wilds::Unit(Id);
    B::Arrival::Hop Hop;
    FQuat Support=Frame;
    B::Sample Part;
    bool Trial=false;
    const UBoxComponent* Barrier=nullptr;
    if (!ReadBarrier(Walk,Site,Trial,Barrier) || (Exterior && Barrier)) return Fail(TEXT("barrier"));
    if (RunIn && Exterior)
    {
        if (!B::Arrival::Resolve(Site,Now,OutsideLeg,Map,In,Size,Support,Hop))
            return Fail(TEXT("approach"));
        Part={TEXT("Bound"),Hop.U};
    }
    else
    {
        Part=B::Select(Site,Lane,Now,Trial,Barrier!=nullptr);
        if (!Part.Role || (RunIn && OutsideLeg<2)) return Fail(TEXT("leg"));
        if ((Last<0. || (RunIn && OutsideLeg==2)) &&
            (FCString::Strcmp(Part.Role,TEXT("EnterFold"))!=0 || Part.Phase>.001))
            return Fail(TEXT("fold"));
    }
    if (Last>=0. && !FMath::IsNearlyEqual(Now-Last,1./24.,.0001)) return Fail(TEXT("cadence"));
    const FName Role(Part.Role);
    const auto* Clip=Study->ReviewedRoles.FindRef(Role).Get();
    if (!Study->bApprovedForBrushWalk || !B::Resources(*Study,Clip) ||
        !(Clip->GetFName()==Role || Clip->GetName().EndsWith(FString(TEXT("_"))+Part.Role,
          ESearchCase::IgnoreCase))) return Fail(TEXT("binding"));
    if (Last<0. && FParse::Param(FCommandLine::Get(),TEXT("WarrenCoatAudit")) &&
        !B::Coat(*Study->AuthorBody.Get(),Generation)) return Fail(TEXT("coat"));
    const double Yaw=FMath::FindDeltaAngleDegrees(In.Rotation().Yaw,Site.RabbitYaw(Now));
    const FVector Origin=Animal.Position-FVector::UpVector*(11.82*Size);
    const FTransform Placement(Support*FQuat(FVector::UpVector,FMath::DegreesToRadians(Yaw)),Origin,FVector(Size));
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
    const bool Holding=Listening && FCString::Strcmp(Part.Role,TEXT("LowHold"))==0;
    const bool Quiet=Holding && Site.Den.Phase==Step::Wait;
    const double Remaining=Site.Den.QuietUntil-Now;
    if (Listening && !B::ListenStep(ListeningPitch,Remaining,Quiet)) return Fail(TEXT("listening"));
    if (!B::PoseBody(*Current,*Clip,Part.Phase,*Study->AuthorBody.Get(),ListeningPitch,Quiet))
        return Fail(TEXT("pose"));
    double Slack=0.,Slip=0.;
    int32 Loaded=0;
    if (RunIn && Exterior && !B::Arrival::Plant(*Current,*Study->AuthorBody.Get(),Hop,Slack,Loaded,Slip))
        return Fail(TEXT("limb"));
    const auto& L=Study->AuthorBody->GetResourceForRendering()->LODRenderData[0];
    auto* Weights=Current->GetSkinWeightBuffer(0);
    if (Weights!=L.GetSkinWeightVertexBuffer()) return Fail(TEXT("weights"));
    Matrices.Reset();
    Current->GetCurrentRefToLocalMatrices(Matrices,0);
    if (Matrices.Num()!=Study->AuthorBody->GetRefSkeleton().GetNum()) return Fail(TEXT("matrices"));
    USkinnedMeshComponent::ComputeSkinnedPositions(Current,Skin,Matrices,L,*Weights);
    double Ground=0.,Other=0.;
    if (Skin.Num()!=int32(L.GetNumVertices()) ||
        !(RunIn && Exterior ?
            B::Arrival::Clear(*Owner.GetWorld(),Map,Lane,Current->GetComponentTransform(),Skin,Ground,Other) :
            B::Clearance(Map,Lane,Current->GetComponentTransform(),Skin,Ground,Other)))
    {
        UE_LOG(LogTemp,Display,TEXT("WILDS_BRUSH outside=%.5f other=%.5f role=%s"),Ground,Other,Part.Role);
        return Fail(TEXT("contact"));
    }
    if (Barrier)
    {
        // The entire triangulated skin must stay behind the real near
        // face. Test all vertices, including nose, toes and folded ears.
        const auto Normal=Barrier->GetForwardVector();
        const auto Face=Barrier->GetComponentLocation()-Normal*Barrier->GetScaledBoxExtent().X;
        if (Barrier->GetOwner()!=&Owner || !Normal.Equals(-In,.00001) ||
            FMath::Abs(((Face-Lip)|Normal)-69.)>.01) return Fail(TEXT("barrier_pose"));
        const auto& Transform=Current->GetComponentTransform();
        double Gap=200.;
        for (const auto& V:Skin)
            Gap=FMath::Min(Gap,(Face-Transform.TransformPosition(FVector(V)))|Normal);
        if (!(Gap>=1.)) return Fail(TEXT("barrier_contact"));
        UE_LOG(LogTemp,Display,TEXT("WILDS_BRAKE key=%u generation=%llu time=%.6f gap_cm=%.6f"),
            Site.Key,Generation,Now,Gap);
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
    if (RunIn && Exterior)
    {
        OutsideLeg=Hop.Leg;
        UE_LOG(LogTemp,Display,TEXT("WILDS_RUN leg=%d generation=%llu time=%.6f phase=%.7f yaw=%.5f listen=%.6f vertices=%d slack=%.6f loaded=%d slip=%.6f ground=%.6f other=%.6f origin=%.4f,%.4f,%.4f"),
            Hop.Leg,Generation,Now,Hop.U,Yaw,Hop.Listen,Skin.Num(),Slack,Loaded,Slip,Ground,Other,Origin.X,Origin.Y,Origin.Z);
        return;
    }
    if (RunIn) OutsideLeg=3;
    if (Holding)
    {
        UE_LOG(LogTemp,Display,TEXT("WILDS_LISTEN generation=%llu time=%.6f waiting=%d remaining=%.9f pitch=%.9f,%.9f,%.9f,%.9f"),
            Generation,Now,int32(Quiet),Remaining,ListeningPitch[0],ListeningPitch[1],ListeningPitch[2],ListeningPitch[3]);
    }
    UE_LOG(LogTemp,Display,TEXT("WILDS_BRUSH role=%s u=%.7f yaw=%.5f time=%.6f generation=%llu vertices=%d ground=%.6f other=%.6f origin=%.4f,%.4f,%.4f"),
        Part.Role,Part.Phase,Yaw,Now,Generation,Skin.Num(),Ground,Other,Origin.X,Origin.Y,Origin.Z);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBrushListenClock,"Genesis.Wilds.BrushListenClock",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBrushListenClock::RunTest(const FString&)
{
    namespace B=Wilds::BrushWalk;
    double Q[4]={};
    TestTrue(TEXT("guarded"),B::ListenStep(Q,3.5,true) && Q[1]==0.);
    double Peaks[4]={};
    for (int32 I=0; I<=72; ++I)
    {
        TestTrue(TEXT("settled"),B::ListenStep(Q,3.-I/24.,true));
        for (int32 J=0; J<4; ++J) Peaks[J]=FMath::Max(Peaks[J],FMath::Abs(Q[J]));
        double Cut[4]={Q[0],Q[1],Q[2],Q[3]};
        for (int32 J=0; J<4; ++J) TestTrue(TEXT("return"),B::ListenStep(Cut,4.,true));
        TestTrue(TEXT("neutral"),B::ListenStep(Cut,0.,false));
    }
    TestTrue(TEXT("all four joints"),Peaks[0]>.06 && Peaks[1]>.25 && Peaks[2]>.20 && Peaks[3]>.06);
    TestTrue(TEXT("leave"),B::ListenStep(Q,0.,false));
    Q[3]=.01;
    TestFalse(TEXT("stale motion"),B::ListenStep(Q,0.,false));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBrushArrivalClock,"Genesis.Wilds.BrushArrivalClock",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBrushArrivalClock::RunTest(const FString&)
{
    namespace A=Wilds::BrushWalk::Arrival;
    using Step=Wilds::Warren::Step;
    FWildSite Site;
    auto& L=Site.RabbitLeg.AddDefaulted_GetRef();
    const FVector In(.5908835846268512,-.806756834131898,0.);
    const FVector Start(-30156.214,23983.698,835.658);
    const FVector Gather(-30014.781,23898.718,842.789);
    const FVector Finish(-29964.108,23868.272,840.768);
    FQuat Frame=FQuat::Identity;
    const auto Sample=[&](int32 Previous,double Age,int32 Expected,double Phase)
    {
        A::Hop H;
        return A::Resolve(Site,Age,Previous,FTransform::Identity,In,.96189456,Frame,H) &&
            H.Leg==Expected && FMath::Abs(H.U-Phase)<.00001;
    };
    L.bFeeding=true;
    L.From=FVector(-30095.63,23923.22,840.);
    L.To=Start;
    L.Duration=.46f;
    Site.Den.Phase=Step::Free;
    TestTrue(TEXT("planted"),Sample(INDEX_NONE,1.,0,0.));
    TestFalse(TEXT("still feeding"),Sample(INDEX_NONE,.08,0,0.));
    TestTrue(TEXT("defer until planted"),A::Feeding(Site,.08) && !A::Feeding(Site,1.));
    TestTrue(TEXT("reach before loading"),A::Weight(0,.974)==0. && A::Weight(1,.974)==0.);
    const FQuat Neck(FVector::UpVector,.43);
    const FQuat AxisShift(FVector::ForwardVector,UE_DOUBLE_PI*.5);
    FTransform Ear(AxisShift,FVector(9.23,-2.08,19.45));
    TestTrue(TEXT("ear pitch on imported axes"),A::AlertTilt(Ear,Neck*AxisShift,-.15));
    const auto Expected=FQuat(FVector::RightVector,-.15)*Neck*AxisShift;
    TestTrue(TEXT("alert stays lateral"),(Neck*Ear.GetRotation()).Equals(Expected,.00001));
    TestTrue(TEXT("ear stays rooted"),Ear.GetLocation().Equals(FVector(9.23,-2.08,19.45),.00001));
    TestFalse(TEXT("invalid orientation"),A::AlertTilt(Ear,FQuat(0.,0.,0.,0.),-.15));
    TestTrue(TEXT("independent toes"),A::Weight(0,.981)>0. && A::Weight(1,.981)==0.);
    TestTrue(TEXT("loaded at fold"),A::Weight(0,.99)==1. && A::Weight(1,.992)==1.);
    L.StartYaw=float(Site.RabbitYaw(1.));
    L.From=Start;
    L.To=Gather;
    L.bFeeding=false;
    L.Duration=.26f;
    Site.Den.Phase=Step::Approach;
    TestFalse(TEXT("no feeding defer after launch"),A::Feeding(Site,0.));
    TestFalse(TEXT("late model"),Sample(INDEX_NONE,0.,1,0.));
    TestTrue(TEXT("listening"),Sample(0,-.221,1,0.));
    TestTrue(TEXT("turn"),Sample(1,.13,1,.5));
    L.InitialLift=1.f;
    TestFalse(TEXT("midair recut"),Sample(1,0.,1,0.));
    L.InitialLift=0.f;
    L.StartYaw=float(Site.RabbitYaw(.26));
    L.From=Gather;
    L.To=Finish;
    TestFalse(TEXT("skipped bound"),Sample(0,.13,2,.5));
    TestTrue(TEXT("cross ridge"),Sample(1,.13,2,.5));
    TestTrue(TEXT("land"),Sample(2,.26,2,1.));
    TestTrue(TEXT("threshold normal"),Frame.GetUpVector().Equals(FVector(.02,-.095,1.).GetSafeNormal(),.00001));
    L.To.X+=.02;
    TestFalse(TEXT("different landing"),Sample(2,.26,2,1.));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBrushBlockClock,"Genesis.Wilds.BrushBlockClock",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBrushBlockClock::RunTest(const FString&)
{
    using Step=Wilds::Warren::Step;
    FWildSite Site;
    auto& L=Site.RabbitLeg.AddDefaulted_GetRef();
    const auto Lane=FTransform::Identity;
    const auto Check=[&](double T,const TCHAR* Role,double Phase,bool Armed=true)
    {
        const auto S=Wilds::BrushWalk::Select(Site,Lane,T,true,Armed);
        if (!Role) return S.Role==nullptr;
        return S.Role && FCString::Strcmp(S.Role,Role)==0 && FMath::Abs(S.Phase-Phase)<.00001;
    };
    for (double Sign:{-1.,1.})
    {
        L.From=FVector(52.,0.,0.);
        L.To=FVector(-55.,0.,0.);
        L.InitialLift=0.f;
        L.bLow=L.bLeaving=true;
        L.StartYaw=0.f;
        L.Duration=.43f;
        L.Start=.26;
        L.InitialDuck=1.f;
        Site.Den.Phase=Step::Leave;
        constexpr double Before=15./24.;
        TestTrue(TEXT("arm"),Check(Before,TEXT("LowOut"),(Before-.26)/.43));
        TestTrue(TEXT("different clock"),Check(Before+.001,nullptr,0.));
        double Lift=0.;
        const auto Body=Site.RabbitPoint(Before,&Lift);
        L.InitialDuck=float(L.Crouch(Before));
        L.InitialLift=float(Lift);
        L.StartYaw=float(-Sign*180.);
        L.From=L.To=Body;
        L.bLeaving=false;
        L.Start=Before+1./24.;
        L.Duration=.12f;
        Site.Den.Phase=Step::Retry;
        TestTrue(TEXT("in flight"),Check(L.Start,TEXT("Brake"),0.));
        TestTrue(TEXT("settle"),Check(L.Start+.06,TEXT("Brake"),.5));
        TestTrue(TEXT("stay"),Check(L.Start+.2,TEXT("LowHold"),0.));
        TestTrue(TEXT("missing obstacle"),Check(L.Start,nullptr,0.,false));
        TestFalse(TEXT("not ordinary"),Wilds::BrushWalk::Select(Site,Lane,L.Start).Role!=nullptr);
        L.InitialLift+=.01f;
        TestTrue(TEXT("different cut"),Check(L.Start,nullptr,0.));
        L.InitialLift=0.f;
        L.InitialDuck=1.f;
        L.To=FVector(52.,0.,0.);
        L.Start+=.375+.26;
        L.Duration=.43f;
        Site.Den.Phase=Step::Enter;
        TestTrue(TEXT("planted turn"),Check(L.Start-.13,Sign>0.?TEXT("PivotRight"):TEXT("PivotLeft"),.5));
        TestTrue(TEXT("short hop"),Check(L.Start+.215,TEXT("Retreat"),.5));
        TestTrue(TEXT("early removal"),Check(L.Start+.215,nullptr,0.,false));
        Site.Den.Phase=Step::Wait;
        TestTrue(TEXT("second hold"),Check(L.Start+1.,TEXT("LowHold"),0.,false));
        L.From.Y=.1;
        TestTrue(TEXT("drift"),Check(L.Start+1.,nullptr,0.));
    }
    return true;
}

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
