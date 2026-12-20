// Unattended editor cinematography only. The study has no resident, path grant,
// perception target or collision. Keep its lifetime shorter than the survey.
#include "../Wildlife/WildRigStudy.h"
#include "../Wildlife/WildWindfall.h"
#include "../Wildlife/LivingWilds.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "UObject/StrongObjectPtr.h"

#include "PineListen.inl"
#include "PineReturn.inl"

struct FPinePreview
{
    FPineListen Attention;
    FPineReturn Return;
    int32 Landing=0;
    struct FSample { uint32 Role; float Time,X,Y,Z,FX,FY,FZ,NX,NY,NZ; };
    static_assert(sizeof(FSample)==44);
    int32 Count=0;
    TArray<FSample> Samples;
    TStrongObjectPtr<UWildRigStudy> Draft;
    TWeakObjectPtr<USkeletalMeshComponent> Display;
    uint64 Ticket=0,First=0;

    bool Choice=false;
    int32 Cursor=0;
    Wilds::Windfall::Decision Mind;

    // Root coordinates in these samples are 6.4 cm beneath the torso.
    FVector Body(const FTransform& Log,int32 I) const
    {
        const auto& Q=Samples[I];
        return Log.TransformPosition(FVector(Q.X,Q.Y,Q.Z)+6.4*FVector(Q.NX,Q.NY,Q.NZ));
    }

    bool ClearLeg(AIsland& A,const FTransform& Log,int32 Begin,int32 End,double Now) const
    {
        FCollisionObjectQueryParams Objects;
        Objects.AddObjectTypesToQuery(ECC_WorldStatic);
        Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
        Objects.AddObjectTypesToQuery(ECC_Pawn);
        // Check moving obstructions at the decision points. The original
        // continuous ground, wood, gravity and approach checks still apply.
        for (int32 I=Begin;I<End;++I)
        {
            if (A.GetWorld()->SweepTestByObjectType(Body(Log,I),Body(Log,I+1),FQuat::Identity,Objects,
                FCollisionShape::MakeSphere(5.f))) return false;
        }
        for (int32 I:{0,Landing})
        {
            const auto P=Body(Log,I)-FVector(0.,0.,6.4);
            double H;
            if (!A.FloorAt(P,H) || !FMath::IsFinite(H) || A.WaterAt(P,Now).Valid ||
                FMath::Abs(A.GetActorTransform().InverseTransformPosition(P).Z-H)>.1) return false;
        }
        return true;
    }

    bool Choose(AIsland& A,const FTransform& Log,int32& Step)
    {
        // Fixed 24 Hz editor review. Sample 12 is the last supported brace.
        if (Cursor>=Count) {Step=Cursor++;return true;}
        auto* Wildlife=A.GetWorld()->GetSubsystem<UWildlifeWorld>();
        double Range=0.,Speed=0.,Now=0.;
        int32 Cue=0;
        const auto Here=Body(Log,FMath::Max(Cursor-1,0));
        if (!Wildlife || !Wildlife->WindfallCue(A,Ticket,Here,Mind.Wary(),Cue,Range,Speed,Now) ||
            !Mind.Listen(4065573845u,Now,Cue!=0)) return false;
        const double Rain=A.RainAt(Here,Now);
        const bool Supported=Cursor==0 || Cursor==13;
        const bool Try=Supported && Mind.MayLeave(Rain,true);
        const bool Open=Try && ClearLeg(A,Log,Cursor==0?0:12,Cursor==0?12:Landing,Now);
        const bool Wait=Supported && !Mind.MayLeave(Rain,Open);
        UE_LOG(LogTemp,Display,TEXT("PINE_CHOICE ticket=%llu time=%.5f cursor=%d range=%.4f speed=%.4f cue=%d until=%.5f rain=%.4f checked=%d open=%d wait=%d"),
            Ticket,Now,Cursor,Range,Speed,Cue,Mind.QuietUntil,Rain,int(Try),int(Open),int(Wait));
        if (Supported && Attention.Enabled && !Attention.Apply(*Display.Get(),Cursor,Ticket,Mind)) return false;
        if (Wait) {Step=-1;return true;}
        Step=Cursor++;
        return true;
    }

    static bool Requested(AIsland& A)
    {
        return Verdant::Wildwood::ReviewLayer(TEXT("PineGladeMotion")) &&
            Verdant::Wildwood::ReviewLayer(TEXT("PineGlade")) && A.GetNetMode()==NM_Standalone &&
            FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
            FParse::Param(FCommandLine::Get(),TEXT("BookRoute")) &&
            FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest"));
    }
    static FName Action(uint32 I)
    {
        static const FName Roles[]={TEXT("WindfallLeap"),TEXT("WindfallBrace"),TEXT("SpruceSpring"),
            TEXT("SpruceDrop"),TEXT("DryCatch"),TEXT("ForestReady"),TEXT("BankTurn"),TEXT("Bound"),
            TEXT("SpireCatch"),TEXT("SpireAttendLeft"),TEXT("SpireAttendRight")};
        return Roles[I];
    }
    void Clear()
    {
        Attention.Clear();
        Return=FPineReturn{};
        if (auto* Mesh=Display.Get()) Mesh->DestroyComponent();
        Display.Reset();
        Draft.Reset();
        Samples.Reset();
        Ticket=First=0;
        Choice=false;
        Cursor=0;
        Mind={};
    }
    void Start(uint64 Generation)
    {
        Clear();
        const bool Slow=Verdant::Wildwood::ReviewLayer(TEXT("PineGladeDetail"));
        Choice=Verdant::Wildwood::ReviewLayer(TEXT("PineChoice"));
        if (Choice && Slow) return;
        Attention.Enabled=Choice && Verdant::Wildwood::ReviewLayer(TEXT("PineListen"));
        Landing=Slow ? 94 : 37;
        Return.Active=Verdant::Wildwood::ReviewLayer(TEXT("PineReturn"));
        Count=Return.Active ? (Slow ? 190 : 77) : Landing+1;
        const TCHAR* File=Slow ? TEXT("Local/Fauna/PineWindfall-147.frames") : TEXT("Local/Fauna/PineWindfall-147.24frames");
        const TCHAR* Expected=Slow ? TEXT("647E882DF7DADED2FEBC10365B5A85FEF4B93694") : TEXT("6D3BDFE61C9CEC3ADCDE23C0CE2B29522374BDBA");
        if (Return.Active)
        {
            File=Slow ? TEXT("Local/Fauna/PineReturn-147.60frames") : TEXT("Local/Fauna/PineReturn-147.24frames");
            Expected=Slow ? TEXT("CA8AEAC011BDE4D947320924A1313790262E6842") : TEXT("D51508C3B569CB835E4918F1BD37D7F1CFDD5D88");
        }
        TArray<uint8> Bytes;
        if (!Generation || !FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectDir()/File)) ||
            Bytes.Num()!=Count*int32(sizeof(FSample))) return;
        FSHAHash Digest;
        FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest.Hash);
        if (!Digest.ToString().Equals(Expected,ESearchCase::IgnoreCase)) return;
        const FString Name=Return.Active ? TEXT("PineReturn") : TEXT("PineWindfall");
        const uint32 Roles=Return.Active ? 11 : 6;
        const auto* Hash=Return.Active ? TEXT("8f1ee32f199ee5c936f3cb60a12fda7f998d65ade6d190114eba2acd53cc5a67") :
            TEXT("d21dd70e5b7edd7ea15e19953033f4284ac1ed951b280b1ddbb71407c15a8c7b");
        const FString Root=TEXT("/Game/UnwrittenLands/Wildlife/Staging/")+Name+TEXT("147/");
        auto* Study=LoadObject<UWildRigStudy>(nullptr,*(Root+TEXT("DA_")+Name+TEXT(".DA_")+Name));
        if (!Study || Study->bApprovedForBrushWalk || Study->Animal!=FName(*Name) ||
            Study->ReviewSource!=Name+TEXT("-147.glb") || Study->SourceDigest!=Hash ||
            !Study->AuthorBody || !Study->AuthorBody->GetPathName().StartsWith(Root) ||
            !Study->AuthorBody->GetSkeleton() || Study->ReviewedRoles.Num()!=int32(Roles)) return;
        for (uint32 I=0;I<Roles;++I)
        {
            const auto Clip=Study->ReviewedRoles.FindRef(Action(I));
            if (!Clip || !Clip->GetPathName().StartsWith(Root) || Clip->GetSkeleton()!=Study->AuthorBody->GetSkeleton() ||
                FMath::Abs(Clip->GetPlayLength()-1.)>.001) return;
        }
        Samples.SetNumUninitialized(Count);
        FMemory::Memcpy(Samples.GetData(),Bytes.GetData(),Bytes.Num());
        if (Return.Active)
            UE_LOG(LogTemp,Display,TEXT("PINE_DRAFT_BIND generation=%llu source=%s frames=%d"),Generation,Hash,Count);
        Draft.Reset(Study);
        Ticket=Generation;
        First=GFrameCounter+(Choice ? 240 : 510);
        UE_LOG(LogTemp,Display,TEXT("PINE_READY generation=%llu start=%llu"),Ticket,First);
    }

    template<class StandType>
    void Tick(const StandType& S)
    {
        if (!Ticket || GFrameCounter+120<First) return;
        auto* Island=S.Owner.Get();
        const auto& Trial=S.WoodTrial;
        const auto& Survey=S.RecoverySurvey;
        // Hold the starting stance while the renderer prepares this private material.
        int32 Step=int32(int64(GFrameCounter)-int64(First));
        if ((Choice ? Cursor>=Count+24 : Step>=Count+24) || !Island || !Draft.IsValid() || !IsValid(Draft->AuthorBody.Get()) ||
            !Survey.Complete || Survey.Ticket!=Ticket || !Survey.Current(S,*Island) ||
            !Trial.PineStudy() || Trial.Storm->Fallen.Id!=Verdant::Relics::Survivor::SpruceLog)
        {
            Clear();
            return;
        }
        if (Step==-120)
        {
            auto* Part=NewObject<USkeletalMeshComponent>(Island,NAME_None,RF_Transient);
            Part->SetVisibility(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            Part->SetSkeletalMeshAsset(Draft->AuthorBody.Get());
            Part->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            Part->RegisterComponent();
            Display=Part;
        }
        auto* Part=Display.Get();
        if (!Part || !Part->IsRegistered() || Part->GetOwner()!=Island || Part->IsCollisionEnabled()) { Clear(); return; }
        const auto Log=Verdant::Relics::Bodies::Local(Trial.Storm->Fallen.Bed.Pose)*Island->GetActorTransform();
        if (Choice && Step>=0 && !Choose(*Island,Log,Step)) {Clear();return;}
        if ((Step<0 && Step!=-120) || Step>=Count) return;
        const int32 Index=FMath::Max(Step,0);
        const FSample& Q=Samples[Index];
        const FTransform Pose(FRotationMatrix::MakeFromXZ(FVector(Q.FX,Q.FY,Q.FZ),FVector(Q.NX,Q.NY,Q.NZ)).ToQuat(),
            FVector(Q.X,Q.Y,Q.Z));
        if (Return.Active)
        {
            if (!Return.Current(*Island,Trial,Step==-120))
            {
                UE_LOG(LogTemp,Warning,TEXT("PINE_RETURN stale_spire frame=%d"),Step);
                Clear();
                return;
            }
            // Sweep the actual next displacement. A changed obstacle
            // cancels the review even during the final approach.
            if (Index>Landing && !ClearLeg(*Island,Log,Index-1,Index,Island->GetWorld()->GetTimeSeconds()))
            {
                UE_LOG(LogTemp,Warning,TEXT("PINE_RETURN obstruction frame=%d"),Step);
                Clear();
                return;
            }
        }
        Part->SetWorldTransform(Pose*Log);
        if (Step==-120 || (Index>0 && Samples[Index-1].Role!=Q.Role))
        {
            Part->SetAnimation(Draft->ReviewedRoles.FindRef(Action(Q.Role)).Get());
            Part->SetPlayRate(0.f);
        }
        Part->SetPosition(Q.Time,false);
        Part->TickAnimation(0.f,false);
        Part->RefreshBoneTransforms();
        Part->SetVisibility(true);
        if (Step<0) return;
        if (Return.Active && Index>Landing && !Return.Read(*Island,*Part,Index,Q.Role,Ticket))
        {
            UE_LOG(LogTemp,Warning,TEXT("PINE_RETURN skin_unavailable frame=%d"),Step);
            Clear();
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("PINE_PREVIEW generation=%llu event=%llu frame=%d action=%u phase=%.6f plants=%d"),
            Ticket,uint64(Trial.Storm->Fallen.Id),int32(Index),Q.Role,Part->GetPosition(),Survey.Plants.Num());
    }
};
