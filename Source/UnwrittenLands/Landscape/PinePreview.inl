// Unattended editor cinematography only. The study has no resident, path grant,
// perception target or collision. Keep its lifetime shorter than the survey.
#include "../Wildlife/WildRigStudy.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "UObject/StrongObjectPtr.h"

struct FPinePreview
{
    struct FSample { uint32 Role; float Time,X,Y,Z,FX,FY,FZ,NX,NY,NZ; };
    static_assert(sizeof(FSample)==44);
    int32 Count=0;
    TArray<FSample> Samples;
    TStrongObjectPtr<UWildRigStudy> Draft;
    TWeakObjectPtr<USkeletalMeshComponent> Display;
    uint64 Ticket=0,First=0;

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
            TEXT("SpruceDrop"),TEXT("DryCatch"),TEXT("ForestReady")};
        return Roles[I];
    }
    void Clear()
    {
        if (auto* Mesh=Display.Get()) Mesh->DestroyComponent();
        Display.Reset();
        Draft.Reset();
        Samples.Reset();
        Ticket=First=0;
    }
    void Start(uint64 Generation)
    {
        Clear();
        const bool Slow=Verdant::Wildwood::ReviewLayer(TEXT("PineGladeDetail"));
        Count=Slow ? 95 : 38;
        const TCHAR* File=Slow ? TEXT("Local/Fauna/PineWindfall-147.frames") : TEXT("Local/Fauna/PineWindfall-147.24frames");
        const TCHAR* Expected=Slow ? TEXT("647E882DF7DADED2FEBC10365B5A85FEF4B93694") : TEXT("6D3BDFE61C9CEC3ADCDE23C0CE2B29522374BDBA");
        TArray<uint8> Bytes;
        if (!Generation || !FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectDir()/File)) ||
            Bytes.Num()!=Count*int32(sizeof(FSample))) return;
        FSHAHash Digest;
        FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest.Hash);
        if (!Digest.ToString().Equals(Expected,ESearchCase::IgnoreCase)) return;
        const FString Root=TEXT("/Game/UnwrittenLands/Wildlife/Staging/PineWindfall147/");
        auto* Study=LoadObject<UWildRigStudy>(nullptr,*(Root+TEXT("DA_PineWindfall.DA_PineWindfall")));
        if (!Study || Study->bApprovedForBrushWalk || Study->Animal!=TEXT("PineWindfall") ||
            Study->ReviewSource!=TEXT("PineWindfall-147.glb") ||
            Study->SourceDigest!=TEXT("d21dd70e5b7edd7ea15e19953033f4284ac1ed951b280b1ddbb71407c15a8c7b") ||
            !Study->AuthorBody || !Study->AuthorBody->GetPathName().StartsWith(Root) ||
            !Study->AuthorBody->GetSkeleton() || Study->ReviewedRoles.Num()!=6) return;
        for (uint32 I=0;I<6;++I)
        {
            const auto Clip=Study->ReviewedRoles.FindRef(Action(I));
            if (!Clip || !Clip->GetPathName().StartsWith(Root) || Clip->GetSkeleton()!=Study->AuthorBody->GetSkeleton() ||
                FMath::Abs(Clip->GetPlayLength()-1.)>.001) return;
        }
        Samples.SetNumUninitialized(Count);
        FMemory::Memcpy(Samples.GetData(),Bytes.GetData(),Bytes.Num());
        Draft.Reset(Study);
        Ticket=Generation;
        First=GFrameCounter+510;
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
        const int32 Step=int32(int64(GFrameCounter)-int64(First));
        const int32 Index=FMath::Clamp(Step,0,Count-1);
        if (Step>=Count+24 || !Island || !Draft.IsValid() || !IsValid(Draft->AuthorBody.Get()) ||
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
        if ((Step<0 && Step!=-120) || Step>=Count) return;
        const FSample& Q=Samples[Index];
        const FTransform Pose(FRotationMatrix::MakeFromXZ(FVector(Q.FX,Q.FY,Q.FZ),FVector(Q.NX,Q.NY,Q.NZ)).ToQuat(),
            FVector(Q.X,Q.Y,Q.Z));
        Part->SetWorldTransform(Pose*Verdant::Relics::Bodies::Local(Trial.Storm->Fallen.Bed.Pose)*Island->GetActorTransform());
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
        UE_LOG(LogTemp,Display,TEXT("PINE_PREVIEW generation=%llu event=%llu frame=%d action=%u phase=%.6f plants=%d"),
            Ticket,uint64(Trial.Storm->Fallen.Id),int32(Index),Q.Role,Part->GetPosition(),Survey.Plants.Num());
    }
};
