#include "ExplorerBook.h"
#include "Components/SkeletalMeshComponent.h"
#include "ExplorerCutterArt.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"

namespace
{
// Reuse the toolmaker's vertex-colour triangles and FieldFinish material.
void Edge(ExplorerCutterArt::FForge& Mesh,FVector Centre,FVector Radius,FLinearColor Colour)
{
    for (int32 I=0;I<3;++I)
    {
        FVector U=FVector::ZeroVector,V=U;
        U[(I+1)%3]=Radius[(I+1)%3];
        V[(I+2)%3]=Radius[(I+2)%3];
        for (double Sign:{-1.,1.})
        {
            FVector N=FVector::ZeroVector;
            N[I]=Sign;
            const FVector P=Centre+N*Radius[I];
            Mesh.Quad(P-U-V,P+U-V,P+U+V,P-U+V,N,Colour);
        }
    }
}
}

bool FExplorerBook::Ready() const
{
    for (const auto& Part:Parts)
        if (!Part.IsValid() || !Part->IsRegistered()) return false;
    return true;
}

bool FExplorerBook::Build(ACharacter& Walker)
{
    if (Ready()) return true;
    Remove();
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
    if (!Finish || !Walker.GetMesh()) return false;
    constexpr double W=ExplorerReading::Width,H=ExplorerReading::Height*.5;
    for (int32 I=0;I<3;++I)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(&Walker,NAME_None,RF_Transient);
        Parts[I]=Part;
        Part->SetupAttachment(Walker.GetMesh());
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetVisibility(false);
        Part->SetMaterial(0,Finish);
        ExplorerCutterArt::FForge Mesh;
        if (I==2)
            Edge(Mesh,{0.,W*.5,0.},{H-.35,W*.5-.20,.052},{.92f,.81f,.56f,.85f});
        else
        {
            const double S=I ? 1. : -1.;
            Edge(Mesh,{0.,S*W*.5,-1.18},{H,W*.5,.17},{.059f,.104f,.081f,.70f});
            Edge(Mesh,{0.,S*W*.5,-.54},{H-.27,W*.5-.14,.48},{.74f,.62f,.41f,.83f});
            Edge(Mesh,{0.,S*.44,-.03},{H,.38,.063},Mesh.Walnut);
            for (double End:{-1.,1.})
                Edge(Mesh,{End*(H-.6),S*(W-.57),-1.18},{.67,.63,.21},Mesh.Brass);
        }
        Part->CreateMeshSection_LinearColor(0,Mesh.Points,Mesh.Indices,Mesh.Normals,
            {},{},{},{},Mesh.Colour,{},false,false);
        Part->RegisterComponent();
    }
    if (Ready()) return true;
    Remove();
    return false;
}

void FExplorerBook::Place(const FQuat& Surface,const FVector& Palm,const ExplorerReading::Book& Book,double Blend,double Page)
{
    const auto Offset=Book.HingeOffset();
    const FVector Spine=Palm+Surface.RotateVector(FVector(Offset.X,Offset.Y,Offset.Z));
    const FQuat Tilt=Surface*FQuat(FVector::RightVector,-Book.Pitch)*FQuat(FVector::ForwardVector,Book.Roll);
    const double Angles[]={-Book.Cover,Book.Cover,Book.Leaf};
    for (int32 I=0;I<3;++I)
    {
        const FVector Pivot=I==2 ? Spine+Tilt.GetAxisZ()*.24 : Spine;
        Parts[I]->SetRelativeTransform(FTransform(Tilt*FQuat(FVector::ForwardVector,Angles[I]),Pivot));
        if (Turn<0.f) Parts[I]->SetVisibility(true);
    }
    Reach=Blend;
    Turn=float(Page);
}

#if WITH_EDITOR
double FExplorerBook::ContactGap(int32 Side,double Pinch,const FVector& Centre) const
{
    // Probe the submitted part, including its actual pivot and rotation.
    // Right hand is intentionally free in transit to or from the paper.
    if (Side && (Reach<.999999 || (Pinch>0. && Pinch<.999999))) return -1.;
    const int32 Part=Side && Pinch>=.999999 ? 2 : Side;
    const auto Mark=Part==2 ? ExplorerReading::Book::Corner() : ExplorerReading::Book::Hold(Side);
    const FVector P=Parts[Part]->GetRelativeTransform().TransformPosition(FVector(Mark.X,Mark.Y,Mark.Z));
    return FVector::Distance(P,Centre);
}
#endif

void FExplorerBook::Hide()
{
    if (Turn<0.f) return;
    for (auto& Part:Parts) if (Part.IsValid()) Part->SetVisibility(false);
    Turn=-1.f;
    Reach=0.;
}

void FExplorerBook::Remove()
{
    Hide();
    for (auto& Part:Parts)
    {
        if (Part.IsValid()) Part->DestroyComponent();
        Part.Reset();
    }
}
