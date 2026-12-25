#include "PveWoodCrossSectionAudit.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/NaniteAssemblyData.h"
#include "SkeletalMeshAttributes.h"
#include "MeshDescription.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/NaniteResources.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
namespace {
enum class Surface:uint8{Unknown,Wood,Leaf};
Surface Classify(const UMaterialInterface* Mat)
{
    if(!Mat)return Surface::Unknown;
    const FString P=Mat->GetPathName();
    if(P==TEXT("/ProceduralVegetationEditor/SampleAssets/StarterContent/DeciduousTree_01/Materials/MI_PVE_Tree_01_Bark.MI_PVE_Tree_01_Bark")||
       P==TEXT("/ProceduralVegetationEditor/SampleAssets/StarterContent/DeciduousTree_01/Materials/MI_LeafTree_01_Bark.MI_LeafTree_01_Bark"))return Surface::Wood;
    if(P==TEXT("/ProceduralVegetationEditor/SampleAssets/StarterContent/DeciduousTree_01/Materials/MI_LeafTree_01_Foliage.MI_LeafTree_01_Foliage"))return Surface::Leaf;
    return Surface::Unknown;
}
int32 SlotIndex(const USkeletalMesh& Mesh,FName Slot)
{
    int32 Match=INDEX_NONE;
    const auto& Mats=Mesh.GetMaterials();
    for(int32 I=0;I<Mats.Num();++I)
        if(Mats[I].MaterialSlotName==Slot||Mats[I].ImportedMaterialSlotName==Slot){if(Match!=INDEX_NONE)return INDEX_NONE;Match=I;}
    return Match;
}
bool Finite(const FVector& V){return FMath::IsFinite(V.X)&&FMath::IsFinite(V.Y)&&FMath::IsFinite(V.Z);}
struct FCounts{int64 Wood=0,Leaf=0,Retained=0,Outside=0;};
}
bool WritePveWoodCrossSectionAudit(const USkeletalMesh& Mesh,const FString& Folder,FString& Error)
{
#if WITH_EDITOR
    const auto Reject=[&](const TCHAR* Why){Error=Why;return false;};
    if(!IsInGameThread()||Mesh.IsCompiling()||!Mesh.HasCachedNaniteAssemblyReferences()||Mesh.HasAnyDependenciesCompiling())return Reject(TEXT("assembly source not settled"));
    const FBox Bounds=Mesh.GetBounds().GetBox();const auto* Render=Mesh.GetResourceForRendering();
    if(!Bounds.IsValid||!Render||!Render->HasValidNaniteData()||!Render->NaniteResourcesPtr||
       !FMath::IsNearlyEqual(Bounds.Min.Z,-1.769531,.01)||!FMath::IsNearlyEqual(Bounds.GetSize().Z,1216.997925,.1))return Reject(TEXT("exact assembled source bounds mismatch"));
    const auto& A=Mesh.GetNaniteSettings().NaniteAssemblyData;const auto& Cached=Mesh.GetCachedNaniteAssemblyReferences();
    if(!A.IsValid()||Cached.Num()!=A.Parts.Num())return Reject(TEXT("actual assembly part closure mismatch"));
    const auto& Ref=Mesh.GetRefSkeleton();const auto& Local=Ref.GetRefBonePose();
    if(Ref.GetRawBoneNum()!=1564||Local.Num()!=Ref.GetNum())return Reject(TEXT("exact source skeleton mismatch"));
    // Compute ordinary component-space bind transforms in parent order. Each
    // bone-relative part location is the normalized weighted reference
    // transform of its actual transformed local vertex, not its bone centre.
    TArray<FTransform> Bind;Bind.SetNum(Local.Num());
    for(int32 Bone=0;Bone<Local.Num();++Bone)
    {
        const int32 Parent=Ref.GetParentIndex(Bone);
        if(Parent>=Bone||Parent<INDEX_NONE||!Local[Bone].IsValid())return Reject(TEXT("invalid reference hierarchy"));
        Bind[Bone]=Parent==INDEX_NONE?Local[Bone]:Local[Bone]*Bind[Parent];
    }
    const FString Output=Folder/TEXT("PveWoodyTriangles.tsv");
    if(IFileManager::Get().FileExists(*Output)||!IFileManager::Get().DirectoryExists(*Folder))return Reject(TEXT("fresh private output required"));
    FString Text=TEXT("node\tpart\ttriangle\tmaterial\tax_cm\tay_cm\taz_cm\tbx_cm\tby_cm\tbz_cm\tcx_cm\tcy_cm\tcz_cm\n");
    FCounts All;
    const auto Read=[&](const USkeletalMesh& Part,int32 NodeIndex,int32 PartIndex,const FNaniteAssemblyNode* Node)->bool
    {
        if(Part.IsCompiling()||Part.HasAnyDependenciesCompiling()||!Part.GetMeshDescription(0))return Reject(TEXT("part LOD0 source absent or compiling"));
        if(Node&&Part.GetNaniteSettings().NaniteAssemblyData.IsValid())return Reject(TEXT("nested assembly not supported in this bounded source audit"));
        const FMeshDescription& Desc=*Part.GetMeshDescription(0);const FSkeletalMeshConstAttributes Attr(Desc);
        const auto Positions=Attr.GetVertexPositions();const auto Slots=Attr.GetPolygonGroupMaterialSlotNames();
        if(!Positions.IsValid()||!Slots.IsValid()||Desc.Triangles().Num()<=0)return Reject(TEXT("actual source vertices/material groups missing"));
        const auto MapPoint=[&](const FVector3f& In,FVector& Out)->bool
        {
            if(!Node){Out=FVector(In);return Finite(Out);}
            const FVector P(Node->Transform.TransformPosition(In));if(!Finite(P))return false;
            if(Node->TransformSpace==ENaniteAssemblyNodeTransformSpace::Local){Out=P;return true;}
            if(Node->TransformSpace!=ENaniteAssemblyNodeTransformSpace::BoneRelative)return false;
            double Total=0.;FVector Sum=FVector::ZeroVector;
            for(const auto& I:Node->BoneInfluences)
            {
                if(!FMath::IsFinite(I.BoneWeight)||I.BoneWeight<0.f||!Bind.IsValidIndex(I.BoneIndex))return false;
                if(I.BoneWeight==0.f)continue;
                Sum+=Bind[I.BoneIndex].TransformPosition(P)*double(I.BoneWeight);Total+=I.BoneWeight;
            }
            if(Total<=UE_KINDA_SMALL_NUMBER)return false;
            Out=Sum/Total;return Finite(Out);
        };
        FCounts Count;
        for(const FTriangleID Id:Desc.Triangles().GetElementIDs())
        {
            const FPolygonGroupID Group=Desc.GetTrianglePolygonGroup(Id);const FName Slot=Slots[Group];
            const int32 LocalSlot=SlotIndex(Part,Slot);if(!Part.GetMaterials().IsValidIndex(LocalSlot))return Reject(TEXT("source triangle material group not uniquely resolved"));
            const auto* PartMat=Part.GetMaterials()[LocalSlot].MaterialInterface.Get();const auto PartType=Classify(PartMat);
            if(PartType==Surface::Unknown)return Reject(TEXT("unverified part material role"));
            const UMaterialInterface* FinalMat=PartMat;
            if(Node)
            {
                const auto& Remap=A.Parts[PartIndex].MaterialRemap;
                if(!Remap.IsEmpty()&&!Remap.IsValidIndex(LocalSlot))return Reject(TEXT("assembly material remap absent"));
                const int32 FinalSlot=Remap.IsEmpty()?LocalSlot:Remap[LocalSlot];
                if(!Mesh.GetMaterials().IsValidIndex(FinalSlot))return Reject(TEXT("assembly final material slot invalid"));
                FinalMat=Mesh.GetMaterials()[FinalSlot].MaterialInterface.Get();
                if(Classify(FinalMat)!=PartType)return Reject(TEXT("assembly material remap changed wood/leaf identity"));
            }
            if(PartType==Surface::Leaf){++Count.Leaf;continue;}
            ++Count.Wood;
            const auto V=Desc.GetTriangleVertices(Id);FVector P[3];
            if(V.Num()!=3||!MapPoint(Positions[V[0]],P[0])||!MapPoint(Positions[V[1]],P[1])||!MapPoint(Positions[V[2]],P[2]))return Reject(TEXT("actual source wood triangle transform invalid"));
            const double Low=FMath::Min3(P[0].Z,P[1].Z,P[2].Z),High=FMath::Max3(P[0].Z,P[1].Z,P[2].Z);
            if(Low>Bounds.Min.Z+410.||High<Bounds.Min.Z){++Count.Outside;continue;}
            if(++Count.Retained+All.Retained>250000)return Reject(TEXT("bounded private wood export exceeded"));
            Text+=FString::Printf(TEXT("%d\t%d\t%d\t%s\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\n"),NodeIndex,PartIndex,Id.GetValue(),*FinalMat->GetPathName(),P[0].X,P[0].Y,P[0].Z,P[1].X,P[1].Y,P[1].Z,P[2].X,P[2].Y,P[2].Z);
        }
        UE_LOG(LogTemp,Display,TEXT("PVE_WOOD_PART node=%d part=%d source=%s actual_triangles=%d wood=%lld leaf=%lld retained=%lld outside=%lld"),NodeIndex,PartIndex,*Part.GetPathName(),Desc.Triangles().Num(),Count.Wood,Count.Leaf,Count.Retained,Count.Outside);
        All.Wood+=Count.Wood;All.Leaf+=Count.Leaf;All.Retained+=Count.Retained;All.Outside+=Count.Outside;return true;
    };
    if(!Read(Mesh,INDEX_NONE,INDEX_NONE,nullptr))return false;
    for(int32 NodeIndex=0;NodeIndex<A.Nodes.Num();++NodeIndex)
    {
        const auto& Node=A.Nodes[NodeIndex];
        if(!Cached.IsValidIndex(Node.PartIndex)||!Cached[Node.PartIndex]||!Node.Transform.IsValid()||
           Cached[Node.PartIndex]->GetPathName()!=A.Parts[Node.PartIndex].MeshObjectPath.ToString())return Reject(TEXT("native assembly node/part exact path mismatch"));
        if(!Read(*Cached[Node.PartIndex],NodeIndex,Node.PartIndex,&Node))return false;
    }
    if(All.Wood<=0||All.Leaf<=0||All.Retained<=0||All.Wood!=All.Retained+All.Outside||Text.Len()>60000000)return Reject(TEXT("native wood triangle inventory incomplete"));
    if(!FFileHelper::SaveStringToFile(Text,*Output,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))return Reject(TEXT("private audit evidence write failed"));
    UE_LOG(LogTemp,Display,TEXT("PVE_WOOD_SOURCE_PASS source=%s parts=%d nodes=%d wood=%lld leaf=%lld retained=%lld outside=%lld native_min_z_cm=%.9f native_height_cm=%.9f actual_triangles=1 asset_mutation=0 release=0"),*Mesh.GetPathName(),A.Parts.Num(),A.Nodes.Num(),All.Wood,All.Leaf,All.Retained,All.Outside,Bounds.Min.Z,Bounds.GetSize().Z);
    return true;
#else
    (void)Mesh;(void)Folder;Error=TEXT("Editor source mesh description required");return false;
#endif
}
