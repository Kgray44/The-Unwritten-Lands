#include "ArtisanBasketPreview.h"
#include "../Horizon.h"
#include "../Quartermaster/QuartermasterPracticeBank.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AArtisanBasketPreview::AArtisanBasketPreview()
{
    PrimaryActorTick.bCanEverTick=false;SetReplicates(false);
    Mesh=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("WovenStudy"));SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/UnwrittenLands/Characters/M_TrailCanvas.M_TrailCanvas"));Canvas=Mat.Object;
}
bool AArtisanBasketPreview::Show(ACharacter& Player,AIsland& Island,const Quartermaster::ItemHistory& Basket,std::span<const Quartermaster::ItemHistory> History)
{
    if(!IsInGameThread()||!Player.HasAuthority()||Player.GetNetMode()!=NM_Standalone||Island.GetWorld()!=Player.GetWorld()||!Island.Ready||!Player.IsLocallyControlled()||!Player.GetCharacterMovement()||!Player.GetCharacterMovement()->IsMovingOnGround())return false;
    const auto Weave=Artisan::PresentBasket(Basket,History);if(!Weave.Valid)return false;
    auto* World=Player.GetWorld();const FVector Candidate=Player.GetActorLocation()+Player.GetActorForwardVector().GetSafeNormal2D()*195.+Player.GetActorRightVector().GetSafeNormal2D()*55.;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(ArtisanBasketPreview),false,&Player);FHitResult H;
    if(!World->LineTraceSingleByChannel(H,Candidate+FVector(0,0,80),Candidate-FVector(0,0,160),ECC_Visibility,Q)||H.ImpactNormal.Z<.87)return false;
    const auto Sample=Island.SampleEnvironment(H.ImpactPoint);if(!Sample.bValid||(Sample.Water.Valid&&Sample.Water.SurfaceZ>H.ImpactPoint.Z+2.))return false;
    const FVector At=H.ImpactPoint+FVector(0,0,2);const double Half=Weave.HeightCm*.5;
    if(World->OverlapBlockingTestByChannel(At+FVector(0,0,Half+2),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeBox(FVector(Weave.DiameterCm*.55,Weave.DiameterCm*.55,Half)),Q))return false;
    FActorSpawnParameters P;P.ObjectFlags|=RF_Transient;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Preview=World->SpawnActor<AArtisanBasketPreview>(At,FRotator(0,Player.GetActorRotation().Yaw,0),P);
    if(!Preview)return false;if(!Preview->Build(Weave)){Preview->Destroy();return false;}
    Preview->Walker=&Player;Preview->StudyItem=Weave.Item;Preview->StudyTwig=Weave.Twig;Preview->StudySource=Weave.Source;Preview->SetLifeSpan(120.f);
    for(TActorIterator<AArtisanBasketPreview> It(World);It;++It)if(*It!=Preview&&It->Walker.Get()==&Player)It->Destroy();
    if(GEngine)GEngine->AddOnScreenDebugMessage(-1,7.f,FColor(226,192,134),FString::Printf(TEXT("Basket #%llu | twig #%llu from tree #%llu | %.1f cm | temporary woven study"),Weave.Item,Weave.Twig,Weave.Source,Weave.DiameterCm));
    return true;
}
void AArtisanBasketPreview::ClearForPlayer(ACharacter& Player)
{
    if(auto* World=Player.GetWorld())for(TActorIterator<AArtisanBasketPreview> It(World);It;++It)if(It->Walker.Get()==&Player)It->Destroy();
}
bool AArtisanBasketPreview::ShowOnBench(ACharacter& Player,AQuartermasterPracticeBank& Bank,const Quartermaster::ItemHistory& Basket,std::span<const Quartermaster::ItemHistory> History)
{
    if(!IsInGameThread()||Bank.GetWorld()!=Player.GetWorld()||!Bank.CanUseCrafting(Player))return false;
    const auto Weave=Artisan::PresentBasket(Basket,History);if(!Weave.Valid)return false;
    auto* World=Player.GetWorld();const FVector At=Bank.CraftingOutputLocation();
    FActorSpawnParameters P;P.ObjectFlags|=RF_Transient;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Preview=World->SpawnActor<AArtisanBasketPreview>(At,Bank.GetActorRotation(),P);
    if(!Preview)return false;if(!Preview->Build(Weave)){Preview->Destroy();return false;}
    Preview->Walker=&Player;Preview->StudyItem=Weave.Item;Preview->StudyTwig=Weave.Twig;Preview->StudySource=Weave.Source;Preview->SetLifeSpan(180.f);
    for(TActorIterator<AArtisanBasketPreview> It(World);It;++It)if(*It!=Preview&&It->Walker.Get()==&Player)It->Destroy();
    return true;
}
bool AArtisanBasketPreview::Build(const Artisan::BasketWeave& Weave)
{
    if(!Weave.Valid||!Mesh||!Canvas)return false;
    TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Tri;TArray<FLinearColor> Colors;TArray<FProcMeshTangent> Tangents;constexpr int32 Sides=6;
    const auto Point=[](const Artisan::WeavePoint& P){return FVector(P.X,P.Y,P.Z);};
    for(const auto& Strand:Weave.Strands){
        const int32 Offset=V.Num();const auto Hue=Strand.Role==Artisan::WeaveRole::Fiber?FColor(166,125,71):Strand.Role==Artisan::WeaveRole::Rim?FColor(112,76,41):FColor(138,95,49);
        const float Variation=.92f+float(Weave.Source%9)*.015f;const auto Color=FLinearColor::FromSRGBColor(Hue)*Variation;
        for(std::size_t I=0;I<Strand.Points.size();++I){
            const FVector P=Point(Strand.Points[I]),Dir=(Point(Strand.Points[FMath::Min(I+1,Strand.Points.size()-1)])-Point(Strand.Points[I?I-1:0])).GetSafeNormal();
            const FVector Ref=FMath::Abs(Dir.Z)>.9?FVector::RightVector:FVector::UpVector,U=FVector::CrossProduct(Dir,Ref).GetSafeNormal(),W=FVector::CrossProduct(Dir,U).GetSafeNormal();
            for(int32 J=0;J<Sides;++J){const double A=2.*PI*J/Sides;const FVector Normal=U*FMath::Cos(A)+W*FMath::Sin(A);V.Add(P+Normal*Strand.RadiusCm);N.Add(Normal);UV.Add({double(I)*.05,double(J)/Sides});Colors.Add(Color);Tangents.Emplace(Dir,false);}
            if(I){const int32 Base=Offset+int32(I)*Sides;for(int32 J=0;J<Sides;++J){const int32 K=(J+1)%Sides;Tri.Append({Base-Sides+J,Base+K,Base-Sides+K,Base-Sides+J,Base+J,Base+K});}}
        }
    }
    if(V.IsEmpty()||V.Num()>40000)return false;Mesh->CreateMeshSection_LinearColor(0,V,Tri,N,UV,Colors,Tangents,false,false);Mesh->SetMaterial(0,Canvas);return true;
}
