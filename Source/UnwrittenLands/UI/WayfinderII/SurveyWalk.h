#pragma once
#include "../../Verdant/Terra/ProvinceSurveyGrid.h"
#include "SurveyForest.h"
#include "../../Verdant/Terra/ProvinceGround.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "../../Horizon.h"

namespace WayfinderII::SurveyHost
{
// The survey stays in the menu. The journey pawn never leaves its own ground.
namespace Land=Terra::Province;
struct FSurveyRelief
{
    Land::Survey::Grid Grid;
    FProcMeshSection Rock,Water;
    FSurveyGrove Grove,UpperGrove;
    TArray<double> Stage;

    template<class Keep>
    bool Prepare(const Verdant::Province::Chart& Layout,const Land::Ground& Ground,const Keep& Current)
    {
        Grid.Select(Ground,Layout);
        const int32 Budget=Grid.Fine*289+33400;
        if (!Current() || Budget>420000) return false;
        Rock.ProcVertexBuffer.Reserve(Budget);
        Rock.ProcIndexBuffer.Reserve(6*Budget);
        TArray<int32> Vertex,WaterIndex;
        Vertex.Init(INDEX_NONE,2049*2049);
        TArray<uint8> Flooded;
        Stage.Reserve(Budget);
        Flooded.Reserve(Budget);
        const auto Node=[&](int X,int Y)->int32
        {
            int32& Slot=Vertex[(Y+1024)*2049+X+1024];
            if (Slot!=INDEX_NONE) return Slot;
            const auto S=Ground.At(X,Y);
            if (!S) return INDEX_NONE;
            auto& P=Rock.ProcVertexBuffer.AddDefaulted_GetRef();
            P.Position=FVector(100.*S->X,100.*S->Y,float(100.*S->ElevationM));
            P.Normal=FVector(S->SmoothX,S->SmoothY,S->SmoothZ);
            P.Tangent=FProcMeshTangent(FVector(P.Normal.Z,0.,-P.Normal.X).GetSafeNormal(),false);
            P.UV0=FVector2D(S->X*.25,S->Y*.25);
            P.UV1=FVector2D(-S->ElevationM,0.);
            const float Cliff=float(FMath::Clamp((1.-S->SmoothZ)*3.5+.48*S->Bedrock,0.,1.));
            const auto Heath=FMath::Lerp(FLinearColor(.245f,.181f,.064f),FLinearColor(.038f,.102f,.037f),
                float(FMath::Clamp(.21+.75*S->Moisture+.17*S->Soil-.18*S->Exposure,0.,1.)));
            const auto Stone=FMath::Lerp(FLinearColor(.175f,.144f,.114f),FLinearColor(.077f,.082f,.086f),float(S->Hardness));
            const float Sand=float(FMath::Clamp(1.-FMath::Min(S->CoastM*.22,S->BankM*.32),0.,1.))*(1.f-Cliff);
            auto Tint=FMath::Lerp(FMath::Lerp(Heath,Stone,Cliff),FLinearColor(.33f,.254f,.154f),Sand);
            Tint.A=Sand;
            P.Color=Tint.ToFColor(false);
            Rock.SectionLocalBox+=P.Position;
            // Static stage from the retained network. It never authorizes a step.
            const double Level=S->BankM<=0. ? FMath::Max(0.,S->StageM)*100. : 0.;
            Flooded.Add(Level>P.Position.Z);
            Stage.Add(Level>P.Position.Z ? Level : FMath::Max(0.,P.Position.Z-4.));
            Slot=Stage.Num()-1;
            return Slot;
        };
        const auto Wet=[&](int32 I){return Flooded[I]!=0;};
        const auto Edge=[&](int32 A,int32 B)
        {
            if (!Wet(A) && Wet(B)) Stage[A]=FMath::Min(Stage[A],Stage[B]);
            if (!Wet(B) && Wet(A)) Stage[B]=FMath::Min(Stage[B],Stage[A]);
        };
        if (!Grid.Build([&](int X,int Y,int U,int V,int M,int N){
            const int32 A=Node(X,Y),B=Node(U,V),C=Node(M,N);
            if (A<0 || B<0 || C<0) return false;
            Rock.ProcIndexBuffer.Add(A); Rock.ProcIndexBuffer.Add(B); Rock.ProcIndexBuffer.Add(C);
            Edge(A,B); Edge(B,C); Edge(C,A);
            return true;
        },Current)) return false;
        Vertex.Empty();
        WaterIndex.Init(INDEX_NONE,Stage.Num());
        const auto Pool=[&](int32 I)
        {
            if (WaterIndex[I]!=INDEX_NONE) return WaterIndex[I];
            FProcMeshVertex V;
            V.Position=Rock.ProcVertexBuffer[I].Position;
            const double Depth=Stage[I]-V.Position.Z;
            V.Position.Z=Stage[I];
            V.UV0=FVector2D(V.Position)*.0025;
            V.UV1=FVector2D(Depth*.01,0.);
            V.Normal=FVector::UpVector;
            V.Color=FLinearColor(float(FMath::Clamp(Depth/800.,0.,1.)),.28f,0.f,1.f).ToFColor(false);
            Water.SectionLocalBox+=V.Position;
            return WaterIndex[I]=Water.ProcVertexBuffer.Add(V);
        };
        const auto& Index=Rock.ProcIndexBuffer;
        for (int32 I=0;I<Index.Num();I+=3)
        {
            const int32 A=Index[I],B=Index[I+1],C=Index[I+2];
            if (Wet(A) || Wet(B) || Wet(C))
            {
                Water.ProcIndexBuffer.Add(Pool(A)); Water.ProcIndexBuffer.Add(Pool(B)); Water.ProcIndexBuffer.Add(Pool(C));
            }
        }
        Rock.bEnableCollision=false;
        Water.bEnableCollision=false;
        return Current() && !Water.ProcIndexBuffer.IsEmpty();
    }
};

struct FSurveyWalk
{
    TWeakObjectPtr<ACameraActor> Eye;
    TWeakObjectPtr<UProceduralMeshComponent> Floor;
    TWeakObjectPtr<AActor> Previous;
    TWeakObjectPtr<APlayerController> Player;
    FVector Feet{};
    FRotator Look=FRotator::ZeroRotator;
    double Distance=0.;
    int32 Steps=0,Frames=0;
    uint64 LastMove=MAX_uint64;
    bool Raised=false;
    static FVector Origin(){return FVector(500000.,0.,0.);}

    ~FSurveyWalk()
    {
        if (auto* Camera=Eye.Get())
        {
            if (auto* PC=Player.Get();PC && PC->GetViewTarget()==Camera)
            {
                PC->SetViewTarget(Previous.IsValid() ? Previous.Get() : PC->GetPawn());
                if (PC->PlayerCameraManager) PC->PlayerCameraManager->UpdateCamera(0.f);
            }
            Camera->Destroy();
        }
    }

    // A single 2 km primitive cannot be relied on in the immediate Chaos
    // scene query. Cook only the detailed surface, in 64 metre groups.
    struct FBed
    {
        TArray<TWeakObjectPtr<UProceduralMeshComponent>> Pieces;
        TArray<int32> Owner,LocalBase;
        bool Register(AActor& Host,const FSurveyRelief& Shape)
        {
            using GridType=Land::Survey::Grid;
            Owner.Init(INDEX_NONE,GridType::N*GridType::N);
            LocalBase=Owner;
            TArray<FVector> P;
            TArray<int32> F;
            P.Reserve(16*289);
            F.Reserve(16*1536);
            for (int Y=0;Y<GridType::N;Y+=4) for (int X=0;X<GridType::N;X+=4)
            {
                P.Reset(); F.Reset();
                for (int J=Y;J<Y+4;++J) for (int I=X;I<X+4;++I)
                {
                    if (!Shape.Grid.Dense(I,J)) continue;
                    const int Cell=J*GridType::N+I;
                    Owner[Cell]=Pieces.Num();
                    LocalBase[Cell]=F.Num();
                    const int Offset=Shape.Grid.Base[Cell];
                    const int First=P.Num();
                    for (int V=0;V<=16;++V) for (int U=0;U<=16;++U)
                    {
                        const int K=Offset+6*(16*FMath::Min(V,15)+FMath::Min(U,15));
                        const int Corner=U==16 ? (V==16 ? 3 : 2) : (V==16 ? 1 : 0);
                        const auto Source=Shape.Rock.ProcIndexBuffer[K+Corner];
                        P.Add(Shape.Rock.ProcVertexBuffer[Source].Position);
                    }
                    for (int V=0;V<16;++V) for (int U=0;U<16;++U)
                    {
                        const int K=First+V*17+U;
                        F.Append({K,K+17,K+1,K+18,K+1,K+17});
                    }
                }
                if (!F.Num()) continue;
                auto* Piece=NewObject<UProceduralMeshComponent>(&Host,NAME_None,RF_Transient);
                Piece->SetAbsolute(true,true,true);
                Piece->SetWorldLocation(Origin());
                Piece->SetCanEverAffectNavigation(false);
                Piece->SetVisibility(false);
                Piece->SetCollisionObjectType(ECC_WorldStatic);
                Piece->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Piece->SetCollisionResponseToAllChannels(ECR_Ignore);
                Piece->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
                Piece->SetGenerateOverlapEvents(false);
                Piece->bUseAsyncCooking=false;
                Piece->bUseComplexAsSimpleCollision=true;
                Piece->CreateMeshSection_LinearColor(0,P,F,{},{},{},{},true);
                Piece->RegisterComponent();
                if (!Piece->IsRegistered() || !Piece->IsPhysicsStateCreated() ||
                    !Piece->GetComponentLocation().Equals(Origin(),.001)) return false;
                Pieces.Add(Piece);
            }
            return Pieces.Num()>0;
        }
        const FProcMeshSection* Locate(int X,int Y,int Step,int& Index) const
        {
            const int U=X+1024-(Step<0),V=Y+1024-(Step<0);
            if (U<0 || U>=2048 || V<0 || V>=2048) return nullptr;
            const int Cell=V/16*128+U/16;
            if (!Owner.IsValidIndex(Cell) || !Pieces.IsValidIndex(Owner[Cell])) return nullptr;
            auto* Piece=Pieces[Owner[Cell]].Get();
            if (!Piece || !Piece->IsRegistered() || !Piece->IsPhysicsStateCreated() ||
                Piece->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
                !Piece->GetComponentLocation().Equals(Origin(),.001)) return nullptr;
            Index=LocalBase[Cell]+6*(16*(V%16)+U%16)+3*(Step<0);
            return Piece->GetProcMeshSection(0);
        }
        bool Contains(const UPrimitiveComponent* Hit) const
        {
            return Hit && Pieces.ContainsByPredicate([Hit](const auto& P){return P.Get()==Hit;});
        }
    } Bed;

    // Read the registered section at the same source ordinals used to cook
    // it. Water is static in this survey, so each face has an affine upper.
    struct FContact
    {
        const FSurveyRelief& Map;
        UProceduralMeshComponent& Mesh;
        const Land::Ground& Ground;
        Land::Upper::Key Key;
        const FBed& Support;
        bool Current(Land::Upper::Key K) const
        {
            return K==Key && Mesh.IsRegistered() && Support.Pieces.Num() &&
                Mesh.GetComponentLocation().Equals(Origin(),.001) && Mesh.GetProcMeshSection(0) &&
                Mesh.GetProcMeshSection(1);
        }
        std::optional<Land::Passage::Registered> Read(Land::Upper::Key K,const Land::Passage::Address& A) const
        {
            if (K!=Key) return {};
            const int D=A.Primitive%2;
            const int X=A.U*64+A.Primitive/2%64+D,Y=A.V*64+A.Primitive/128+D;
            const int Step=D ? -1 : 1;
            const int I=Map.Grid.Offset(X,Y,Step);
            const auto* Rock=Mesh.GetProcMeshSection(0);
            if (I<0 || !Rock || !Rock->ProcIndexBuffer.IsValidIndex(I+2)) return {};
            int Local=0;
            const auto* Piece=Support.Locate(X,Y,Step,Local);
            if (!Piece || !Piece->ProcIndexBuffer.IsValidIndex(Local+2)) return {};
            Land::Passage::Registered Result{K,A,{}};
            for (int J=0;J<3;++J)
            {
                const uint32 N=Rock->ProcIndexBuffer[I+J];
                if (!Rock->ProcVertexBuffer.IsValidIndex(N)) return {};
                const auto& V=Rock->ProcVertexBuffer[N].Position;
                if (V.X!=100.*(X+(J==2 ? Step : 0)) || V.Y!=100.*(Y+(J==1 ? Step : 0))) return {};
                const auto Actual=Piece->ProcIndexBuffer[Local+J];
                if (!Piece->ProcVertexBuffer.IsValidIndex(Actual) ||
                    Piece->ProcVertexBuffer[Actual].Position!=V) return {};
                Result.HeightCm[J]=float(V.Z);
            }
            return Result;
        }
        std::optional<Land::Upper::Envelope> Bound(Land::Upper::Key K,const Land::Triangle& T) const
        {
            const int I=Map.Grid.Offset(T.X,T.Y,T.Step);
            if (I<0 || K!=Key) return {};
            const auto& Indices=Map.Rock.ProcIndexBuffer;
            const auto Level=[&](int J){return Map.Stage[Indices[J]]*.01;};
            return Land::Upper::Envelope{K,T,{Level(I),Level(I+2),Level(I+1)}};
        }
        bool Dry(FVector2D A,FVector2D B) const
        {
            const auto Limit=Land::Passage::Check(Ground,Key,A.X,A.Y,B.X,B.Y,.44,
                [&](auto K,const auto& Face){return Read(K,Face);},
                [&](auto K,const auto& T){return Bound(K,T);},
                [&](auto K){return Current(K);});
            return Limit && Limit->Dry(Key,.01) && Limit->MaxGrade<=.65;
        }
        bool Approach(const Verdant::Province::Chart& Layout) const
        {
            const auto& Site=Map.Grid.Fall;
            if (!Site) return false;
            return Land::Landing::Check(Ground,Layout,Site->Reach,Site->Hand,1.61,Key,
                {Site->Look.X,Site->Look.Y},80.,.01,
                [&](auto K,const auto& Face){return Read(K,Face);},
                [&](auto K,const auto& T){return Bound(K,T);},
                [&](auto K){return Current(K);}).has_value();
        }
    };
    Land::Upper::Key Contact{};
    bool HasFalls=false,AtFalls=false;
    FVector HomeFeet{};
    FRotator HomeLook=FRotator::ZeroRotator;
    void SwapSite(const Land::Ground& Ground,const FSurveyRelief& Shape)
    {
        if (!HasFalls || !Shape.Grid.Fall) return;
        const auto& Site=*Shape.Grid.Fall;
        const auto& P=Site.Entry;
        const auto To=AtFalls ? FVector2D(HomeFeet)*.01 : FVector2D(P.X,P.Y);
        const FVector Before=Feet;
        if (!Stand(Ground,Shape,To,true)) return;
        if (!AtFalls)
        {
            HomeFeet=Before;
            HomeLook=Look;
            Look=FRotator(-6.,FMath::RadiansToDegrees(FMath::Atan2(Site.Look.Y-P.Y,Site.Look.X-P.X)),0.);
        }
        else Look=HomeLook;
        AtFalls=!AtFalls;
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_SITE falls=%d reach=%d drop_m=%.3f walk_m=%.3f x_cm=%.2f y_cm=%.2f"),
            int(AtFalls),Site.Reach,Site.StageFallM,Site.WalkM,Feet.X,Feet.Y);
    }

    bool Stand(const Terra::Province::Ground& Ground,const FSurveyRelief& Shape,const FVector2D& XY,bool First)
    {
        const FVector2D From=First ? XY : FVector2D(Feet)*.01;
        if (!Floor.IsValid()) return false;
        const auto Mid=(From+XY)*.5;
        // Circumscribe the entire swept foot, including sub-frame motion.
        const auto Deny=[&](const TCHAR* Reason){
            if (First) UE_LOG(LogTemp,Warning,TEXT("PROVINCE_STEP reason=%s x=%.4f y=%.4f"),Reason,XY.X,XY.Y);
            return false;
        };
        const auto Site=Ground.Footprint(Mid.X,Mid.Y,.44+(XY-From).Size()*.5);
        const auto Face=Ground.Face(XY.X,XY.Y);
        if (!Site || !Face || Shape.Grid.Offset(Face->X,Face->Y,Face->Step)<0 || Site->MinBankM<1.42 || Site->MinCoastM<1. ||
            Site->MaxGrade>.65 || Site->ElevationM-Site->DropM<.15) return Deny(TEXT("grade"));
        if (!FContact{Shape,*Floor.Get(),Ground,Contact,Bed}.Dry(From,XY)) return Deny(TEXT("surface"));
        const FVector Next(100.*XY.X,100.*XY.Y,100.*Face->Height(XY.X,XY.Y));
        auto* World=Floor->GetWorld();
        const FVector Up=FVector::UpVector;
        FHitResult Hit;
        if (!World || !World->LineTraceSingleByChannel(Hit,Origin()+Next+Up*120.,Origin()+Next-Up*90.,ECC_Pawn) ||
            !Bed.Contains(Hit.GetComponent()) || FMath::Abs(Hit.ImpactPoint.Z-Next.Z)>.08)
        {
            if (First) UE_LOG(LogTemp,Warning,TEXT("PROVINCE_LINE floor=%d error=%.5f"),int(Bed.Contains(Hit.GetComponent())),Hit.ImpactPoint.Z-Next.Z);
            return Deny(TEXT("floor"));
        }
        const FVector A=Origin()+(First ? Next : Feet)+Up*103.,B=Origin()+Next+Up*103.;
        const auto Body=FCollisionShape::MakeCapsule(44.f,90.f);
        if (World->OverlapBlockingTestByChannel(B,FQuat::Identity,ECC_Pawn,Body) ||
            (!First && World->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Body))) return Deny(TEXT("room"));
        if (!First) {Distance+=(Next-Feet).Size()*.01; ++Steps;}
        Feet=Next;
        return true;
    }

    void View()
    {
        const FRotator Facing=Raised ? FRotator(-62.,Look.Yaw,0.) : Look;
        Eye->SetActorLocationAndRotation(Origin()+Feet+FVector::UpVector*(Raised ? 4900. : 161.),Facing);
        if (Player->GetViewTarget()==Eye.Get() && Player->PlayerCameraManager)
            Player->PlayerCameraManager->UpdateCamera(0.f);
    }
    bool Open(APlayerController& PC,AIsland& Island,const Verdant::Province::Chart& Layout,
              const Terra::Province::Ground& Ground,const FSurveyRelief& Shape)
    {
        UWorld* World=PC.GetWorld();
        if (!World || !World->IsGameWorld() || World->GetNetMode()!=NM_Standalone ||
            Island.GetWorld()!=World || !Island.TerrainMaterial || !Island.OceanMaterial ||
            !PC.IsLocalController() || !PC.PlayerCameraManager || !PC.GetViewTarget()) return false;
        const auto Begin=FPlatformTime::Seconds();
        Previous=PC.GetViewTarget();
        Player=&PC;
        FActorSpawnParameters Spawn;
        Spawn.ObjectFlags|=RF_Transient;
        Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Camera=World->SpawnActor<ACameraActor>(Spawn);
        if (!Camera) return false;
        Eye=Camera;
        Camera->Tags.Add(TEXT("WayfinderTerrainSurvey"));
        Camera->SetActorHiddenInGame(false);
        Camera->SetActorEnableCollision(true);
        Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
        Camera->GetCameraComponent()->SetFieldOfView(83.f);
        auto* Mesh=NewObject<UProceduralMeshComponent>(Camera,NAME_None,RF_Transient);
        Floor=Mesh;
        Mesh->SetAbsolute(true,true,true);
        Mesh->SetWorldLocation(Origin());
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCollisionObjectType(ECC_WorldStatic);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->bUseAsyncCooking=false;
        Mesh->bUseComplexAsSimpleCollision=true;
        Mesh->SetMaterial(0,Island.TerrainMaterial.Get());
        auto* Pool=UMaterialInstanceDynamic::Create(Island.OceanMaterial.Get(),Mesh);
        if (!Pool) return false;
        Pool->SetScalarParameterValue(TEXT("SwellGain"),0.f);
        Pool->SetScalarParameterValue(TEXT("Choppiness"),0.f);
        Mesh->SetMaterial(1,Pool);
        Mesh->SetProcMeshSection(1,Shape.Water);
        Mesh->SetProcMeshSection(0,Shape.Rock);
        Mesh->RegisterComponent();
        if (!Bed.Register(*Camera,Shape)) return false;
        const auto Cooked=FPlatformTime::Seconds();
        const auto P=Layout.Start;
        Contact={Layout.Signature(),Ground.Digest(),Shape.Grove.Fingerprint*1099511628211ull+Shape.UpperGrove.Fingerprint,Forest::StaticWater};
        HasFalls=FContact{Shape,*Mesh,Ground,Contact,Bed}.Approach(Layout);
        if (!Shape.Grove.Install(*Camera,Island,Origin()) ||
            (HasFalls && !Shape.UpperGrove.Install(*Camera,Island,Origin()))) return false;
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_COST terrain_ms=%.3f install_ms=%.3f"),
            (Cooked-Begin)*1000.,(FPlatformTime::Seconds()-Cooked)*1000.);
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_GRID seed=%u blocks=%d falls=%d open=%d"),
            Layout.Seed,Shape.Grid.Fine,int(Shape.Grid.Fall.has_value()),int(HasFalls));
        if (!Mesh->IsRegistered() || !Stand(Ground,Shape,{P.X,P.Y},true)) return false;
        Look=FRotator(-9.,FMath::RadiansToDegrees(FMath::Atan2(Layout.Main[5].Y-P.Y,Layout.Main[5].X-P.X)),0.);
        View();
        PC.SetViewTarget(Camera);
        PC.PlayerCameraManager->UpdateCamera(0.f);
        if (PC.GetViewTarget()!=Camera)
        {
            UE_LOG(LogTemp,Warning,TEXT("PROVINCE_STEP reason=camera target=%s"),*GetNameSafe(PC.GetViewTarget()));
            return false;
        }
        return true;
    }
    bool Move(const Terra::Province::Ground& Ground,const FSurveyRelief& Shape,
              FVector2D Travel,FVector2D Turn,float Seconds,bool High,bool Jump,FString& Info)
    {
        if (!Player.IsValid() || !Eye.IsValid() || Player->GetViewTarget()!=Eye.Get() ||
            !Floor.IsValid() || !Floor->IsRegistered() || Bed.Pieces.IsEmpty()) return false;
        // Slate can paint the viewport twice for an in-game screenshot.
        // Only one simulation advance belongs to a game frame.
        if (LastMove==GFrameCounter && !Jump && High==Raised) return true;
        LastMove=GFrameCounter;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")) && (++Frames%24==0 || Raised!=High))
        {
            const auto EyeCm=Player->PlayerCameraManager->GetCameraLocation()-Origin();
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_EYE frame=%d high=%d distance_m=%.3f feet=%.3f,%.3f,%.3f eye=%.3f,%.3f,%.3f yaw=%.3f pitch=%.3f"),
                Frames,int(Raised),Distance,Feet.X,Feet.Y,Feet.Z,EyeCm.X,EyeCm.Y,EyeCm.Z,Look.Yaw,Look.Pitch);
        }
#endif
        if (Jump) SwapSite(Ground,Shape);
        Raised=High;
        const double Dt=FMath::Clamp(double(Seconds),0.,.10);
        Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Turn.X*Dt*84.);
        Look.Pitch=FMath::Clamp(Look.Pitch+Turn.Y*Dt*64.,-72.,78.);
        bool Blocked=false;
        if (!Travel.IsNearlyZero())
        {
            const auto Step=(Travel.GetSafeNormal()*Dt*3.6).GetRotated(Look.Yaw);
            const int32 Count=FMath::Max(1,FMath::CeilToInt(Step.Size()/.12));
            for (int32 I=0;I<Count;++I)
                if (!Stand(Ground,Shape,FVector2D(Feet)*.01+Step/Count,false)) {Blocked=true;break;}
        }
        View();
        Info=FString::Printf(TEXT("%s   ·   %.0f m elevation   ·   %.0f m walked%s%s"),
            High ? TEXT("Above the valley") : TEXT("Terrain survey"),Feet.Z*.01,Distance,
            Blocked ? TEXT("   ·   Walk limit reached") : TEXT(""),
            HasFalls ? (AtFalls ? TEXT("   ·   F / X   Return to grove") : TEXT("   ·   F / X   Survey falls")) : TEXT(""));
        return true;
    }
};
}
