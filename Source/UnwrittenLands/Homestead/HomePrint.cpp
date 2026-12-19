#include "Homestead.h"
#include "HomeFrame.h"
#include "../Horizon.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

bool UHomestead::DisplayPrint(const AHorizonController& Viewer,FGuid World,FGuid Frame,int32 Serial,
    FIntPoint Size,TConstArrayView64<uint8> BGRA)
{
    // Never accept a disk path, print ID, remote texture or replicated buffer.
    // Reject stale async completions and multi-local-view ambiguity.
    if (!IsInGameThread() || !Viewer.IsLocalController() || !Viewer.GetLocalPlayer() ||
        Viewer.GetWorld()!=GetWorld() || !GetWorld()->GetGameInstance() ||
        GetWorld()->GetGameInstance()->GetNumLocalPlayers()!=1 || !Paper ||
        !CollisionReady() || Serial!=Ledger.Serial || Ledger.World!=World ||
        Size.X<1 || Size.Y<1 || Size.X>512 || Size.Y>512 || BGRA.Num()!=4*Size.X*Size.Y) return false;
    FGuid Focus;
    int32 CurrentSerial;
    if (!HomeFrame::InReach(Viewer,Focus,CurrentSerial) || Frame!=Focus || Serial!=CurrentSerial) return false;
    AHomeAssembly* Part=Parts.FindRef(Frame).Get();
    if (!IsValid(Part) || Part->Piece.Kind!=EHomeKind::Frame ||
        (!IsValid(Part->Print.Get()) && PrintCount>=8)) return false;
    auto* Image=UTexture2D::CreateTransient(Size.X,Size.Y,PF_B8G8R8A8,NAME_None,BGRA);
    if (!Image) return false;
    Image->SRGB=true;
    Image->NeverStream=true;
    Image->UpdateResource();
    auto* Material=UMaterialInstanceDynamic::Create(Paper,Part);
    if (!Material) return false;
    Material->SetTextureParameterValue(TEXT("Texture"),Image);
    if (!IsValid(Part->Print.Get()))
    {
        Part->Print=NewObject<UProceduralMeshComponent>(Part);
        Part->Print->SetupAttachment(Part->GetRootComponent());
        Part->Print->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->Print->SetCastShadow(false);
        Part->Print->SetCanEverAffectNavigation(false);
        Part->Print->RegisterComponent();
        if (!Part->Print->IsRegistered())
        {
            Part->Print->DestroyComponent();
            Part->Print=nullptr;
            return false;
        }
        ++PrintCount;
    }
    const double Scale=FMath::Min(42./Size.X,28./Size.Y);
    const double Y=Size.X*Scale*.5,Z=Size.Y*Scale*.5;
    const TArray<FVector> V={{6,Y,21+Z},{6,-Y,21+Z},{6,-Y,21-Z},{6,Y,21-Z}};
    const TArray<FVector2D> UV={{0,0},{1,0},{1,1},{0,1}};
    const TArray<int32> Triangles={0,2,1,0,3,2};
    TArray<FVector> Normals;
    Normals.Init(FVector::ForwardVector,4);
    Part->Print->CreateMeshSection(0,V,Triangles,Normals,UV,TArray<FColor>{},TArray<FProcMeshTangent>{},false);
    Part->Print->SetMaterial(0,Material);
    SetComponentTickEnabled(true);
    return true;
}

void UHomestead::ClearPrint(FGuid Frame)
{
    if (auto* Part=Parts.FindRef(Frame).Get(); IsValid(Part) && IsValid(Part->Print.Get()))
    {
        Part->Print->DestroyComponent();
        Part->Print=nullptr;
        --PrintCount;
    }
}
