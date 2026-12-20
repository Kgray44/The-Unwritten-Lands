// Private editor measurement. Keep the registered collision tree separate
// from the visible Spire, and look at the loaded LOD0 skin on that display.
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"
#include "StaticMeshResources.h"

struct FPineReturn
{
    using Group=UHierarchicalInstancedStaticMeshComponent;
    TWeakObjectPtr<Group> Trees;
    int32 Item=INDEX_NONE;
    FTransform Trunk;
    TArray<FMatrix44f> Matrices;
    TArray<FVector3f> Skin;
    bool Active=false;

    template<class Host>
    bool Current(AIsland& A,const Host& H,bool Find)
    {
        if (!H.StandingCurrent(A)) return false;
        const auto Match=[&](const Group& G){
            const UStaticMesh* M=G.GetStaticMesh();
            // WildwoodMixed, non-slope 101, replayed SpireFor split
            // 399 / 396 / 388. Parent 876185976927 is Saddle row 255.
            return G.IsVisible() && !G.bHiddenInGame && G.IsRegistered() && G.GetOwner()==&A &&
                G.GetInstanceCount()==388 && G.GetCollisionEnabled()==ECollisionEnabled::NoCollision &&
                M && M->GetPathName()==TEXT("/Game/UnwrittenLands/Verdant/Arbor/SM_Canopy_Saddle.SM_Canopy_Saddle") &&
                M->GetNumLODs()==4;
        };
        if (Find)
        {
            TInlineComponentArray<Group*> All(&A);
            for (auto* G:All)
            {
                if (!G || !Match(*G)) continue;
                Item=255;
                if (Trees.IsValid() || !G->GetInstanceTransform(Item,Trunk,true) || !Trunk.IsValid() ||
                    !Trunk.Equals(H.PinePose,.001)) return false;
                Trees=G;
                UE_LOG(LogTemp,Display,TEXT("PINE_TREE generation=%llu parent=%llu item=%d display=SM_Canopy_Saddle"),
                    H.Ticket,H.Storm->Standing.Id,Item);
            }
        }
        const auto* G=Trees.Get();
        FTransform Check;
        return G && Match(*G) && G->GetInstanceTransform(Item,Check,true) && Trunk.Equals(Check,.00001);
    }

    bool Read(AIsland& A,USkeletalMeshComponent& Part,int32 Frame,uint32 Role,uint64 Ticket)
    {
        const auto* Body=Part.GetSkeletalMeshAsset();
        const auto* Data=Body?Body->GetResourceForRendering():nullptr;
        if (!Data || Data->LODRenderData.IsEmpty()) return false;
        const auto& L=Data->LODRenderData[0];
        auto* Weights=Part.GetSkinWeightBuffer(0);
        if (!Weights || Weights!=L.GetSkinWeightVertexBuffer() || !L.GetNumVertices() ||
            !L.StaticVertexBuffers.PositionVertexBuffer.GetVertexData() ||
            L.GetNumVertices()>16000 || !Weights->GetNeedsCPUAccess()) return false;
        Matrices.Reset();
        Part.GetCurrentRefToLocalMatrices(Matrices,0);
        if (Matrices.Num()!=Body->GetRefSkeleton().GetNum()) return false;
        USkinnedMeshComponent::ComputeSkinnedPositions(&Part,Skin,Matrices,L,*Weights);
        if (Skin.Num()!=int32(L.GetNumVertices())) return false;
        const auto Origin=A.GetActorTransform();
        double FloorGap=1.e6;
        for (const auto& V:Skin)
        {
            const auto W=Part.GetComponentTransform().TransformPosition(FVector(V));
            double Z;
            if (W.ContainsNaN() || !A.FloorAt(W,Z) || !FMath::IsFinite(Z)) return false;
            FloorGap=FMath::Min(FloorGap,Origin.InverseTransformPosition(W).Z-Z);
        }
        UE_LOG(LogTemp,Display,TEXT("PINE_SKIN generation=%llu frame=%d count=%d floor_mm=%.6f"),
            Ticket,Frame,Skin.Num(),10.*FloorGap);
        if (Role<9) return true;
        // Search the surface around each paw joint on both settled clips.
        // Measure vertices against real triangles. A distance by itself
        // cannot establish which side of the bark every face occupies.
        const FName Feet[]={TEXT("front_left"),TEXT("front_right"),TEXT("rear_left"),TEXT("rear_right")};
        FVector Paw[4];
        for (int32 K=0;K<4;++K)
        {
            if (Part.GetBoneIndex(Feet[K])<0) return false;
            Paw[K]=Part.GetBoneLocation(Feet[K],EBoneSpaces::ComponentSpace);
        }
        const auto* Mesh=Trees->GetStaticMesh()->GetRenderData();
        if (!Mesh || Mesh->LODResources.IsEmpty()) return false;
        const auto& Wood=Mesh->LODResources[0];
        const auto& P=Wood.VertexBuffers.PositionVertexBuffer;
        if (!P.GetNumVertices() || !P.GetVertexData() || Wood.GetNumTriangles()!=25176) return false;
        const auto Index=Wood.IndexBuffer.GetArrayView();
        if (Index.Num()!=25176*3) return false;
        double Gap[]={1.e4,1.e4,1.e4,1.e4};
        TArray<FVector> Tips;
        TArray<int32> Labels;
        for (const auto& V:Skin)
        {
            int32 Nearest=INDEX_NONE;
            double D2=16.;
            for (int32 K=0;K<4;++K)
            {
                const double D=FVector::DistSquared(FVector(V),Paw[K]);
                if (D<D2) {Nearest=K;D2=D;}
            }
            if (Nearest==INDEX_NONE) continue;
            Labels.Add(Nearest);
            Tips.Add(Trunk.InverseTransformPosition(Part.GetComponentTransform().TransformPosition(FVector(V))));
        }
        for (int32 I=0;I<Index.Num();I+=3)
        {
            FVector V[3];
            for (int32 J=0;J<3;++J)
            {
                const uint32 N=Index[I+J];
                if (N>=P.GetNumVertices()) return false;
                V[J]=FVector(P.VertexPosition(N));
            }
            if (FMath::Min3(V[0].Z,V[1].Z,V[2].Z)>90. || FMath::Max3(V[0].Z,V[1].Z,V[2].Z)<20.) continue;
            if (FVector::CrossProduct(V[1]-V[0],V[2]-V[0]).IsNearlyZero()) continue;
            for (int32 J=0;J<Tips.Num();++J)
            {
                const auto Q=FMath::ClosestPointOnTriangleToPoint(Tips[J],V[0],V[1],V[2]);
                auto& Best=Gap[Labels[J]];
                Best=FMath::Min(Best,Trunk.TransformVector(Tips[J]-Q).Size());
            }
        }
        UE_LOG(LogTemp,Display,TEXT("PINE_GRIP generation=%llu frame=%d item=%d near=%d paw_mm=%.5f,%.5f,%.5f,%.5f"),
            Ticket,Frame,Item,Tips.Num(),Gap[0]*10.,Gap[1]*10.,Gap[2]*10.,Gap[3]*10.);
        return true;
    }
};
