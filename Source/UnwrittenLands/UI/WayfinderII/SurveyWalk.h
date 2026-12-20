#pragma once
#include "../../Verdant/Terra/ProvinceSurveyGrid.h"
#include "SurveyForest.h"
#include "../../Landscape/SurveyFloorUE.h"
#include "SurveyFoam.h"
#include "SurveyCliff.h"
#include "Misc/App.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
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
    FProcMeshSection Rock;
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
        TArray<int32> Vertex;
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
        return Divide(Flooded,Current);
    }

    // Partition the completed island, after bank levels have propagated
    // across the entire connected mesh. Neighbours copy the same vertex,
    // including normals and signed depth. A fan never crosses a 16 m cell.
    struct FPatch
    {
        FProcMeshSection Surface,Pool,Wall;
    };
    struct FFaceRef {int32 Patch,First; bool Cliff;};
    bool HasStone=false;
    TArray<FPatch> Patches;
    TArray<FFaceRef> Faces;
    TArray<FVector> Points;

    template<class Keep>
    bool Divide(const TArray<uint8>& Flooded,const Keep& Current)
    {
        constexpr int32 Side=128, Across=2048/Side;
        TArray<TArray<int32>> Groups;
        Groups.SetNum(Across*Across);
        Points.Reserve(Rock.ProcVertexBuffer.Num());
        for (const auto& P:Rock.ProcVertexBuffer) Points.Add(P.Position);
        auto& Indices=Rock.ProcIndexBuffer;
        Faces.SetNumUninitialized(Indices.Num()/3);
        for (int I=0;I<Indices.Num();I+=3)
        {
            const auto& A=Points[Indices[I]];
            const auto& B=Points[Indices[I+1]];
            const auto& C=Points[Indices[I+2]];
            const int X=(1024+int(FMath::Min3(A.X,B.X,C.X)/100.))/Side;
            const int Y=(1024+int(FMath::Min3(A.Y,B.Y,C.Y)/100.))/Side;
            if (X<0 || X>=Across || Y<0 || Y>=Across) return false;
            Groups[X+Across*Y].Add(I);
        }
        FSurveyCliff StoneLayer;
        if (!FParse::Param(FCommandLine::Get(),TEXT("NoProvinceCliff")) &&
            !StoneLayer.Select(Rock,Flooded,Current,Grid.Fall)) return false;
        HasStone=StoneLayer.Faces>0;
        TArray<int32> WallIndex;
        if (HasStone) WallIndex.Init(INDEX_NONE,Points.Num());
        TArray<int32> RockIndex,WaterIndex;
        RockIndex.Init(INDEX_NONE,Points.Num());
        WaterIndex.Init(INDEX_NONE,Points.Num());
        int WetFaces=0;
        Patches.Reserve(Groups.Num());
        for (const auto& Group:Groups)
        {
            if (!Current() || Group.IsEmpty()) return false;
            const int32 Number=Patches.Num();
            auto& Patch=Patches.AddDefaulted_GetRef();
            auto& Surface=Patch.Surface;
            auto& Water=Patch.Pool;
            Patch.Wall.bEnableCollision=Surface.bEnableCollision=Water.bEnableCollision=false;
            Surface.ProcIndexBuffer.Reserve(Group.Num()*3);
            Surface.ProcVertexBuffer.Reserve(Group.Num()/2+128);
            for (int I:Group)
            {
                const bool Cliff=StoneLayer.Uses(I);
                auto& Part=Cliff ? Patch.Wall : Surface;
                auto& Remap=Cliff ? WallIndex : RockIndex;
                Faces[I/3]={Number,Part.ProcIndexBuffer.Num(),Cliff};
                const bool Wet=Flooded[Indices[I]] || Flooded[Indices[I+1]] || Flooded[Indices[I+2]];
                WetFaces+=int(Wet);
                for (int J=I;J<I+3;++J)
                {
                    const int K=Indices[J];
                    if (Remap[K]==INDEX_NONE)
                    {
                        Part.SectionLocalBox+=Points[K];
                        auto V=Rock.ProcVertexBuffer[K];
                        if (Cliff) V.UV1=FVector2D(0.,StoneLayer.Rim[K]);
                        Remap[K]=Part.ProcVertexBuffer.Add(V);
                    }
                    Part.ProcIndexBuffer.Add(Remap[K]);
                    if (!Wet) continue;
                    if (WaterIndex[K]==INDEX_NONE)
                    {
                        FProcMeshVertex V;
                        V.Position=Points[K];
                        const double Depth=Stage[K]-V.Position.Z;
                        V.Position.Z=Stage[K];
                        V.UV0=FVector2D(V.Position)*.0025;
                        V.UV1=FVector2D(Depth*.01,0.);
                        V.Normal=FVector::UpVector;
                        V.Color=FLinearColor(float(FMath::Clamp(Depth/800.,0.,1.)),.28f,0.f,1.f).ToFColor(false);
                        Water.SectionLocalBox+=V.Position;
                        WaterIndex[K]=Water.ProcVertexBuffer.Add(V);
                    }
                    Water.ProcIndexBuffer.Add(WaterIndex[K]);
                }
            }
            for (int I:Group) for (int J=I;J<I+3;++J)
            {
                RockIndex[Indices[J]]=WaterIndex[Indices[J]]=INDEX_NONE;
                if (HasStone) WallIndex[Indices[J]]=INDEX_NONE;
            }
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")))
        {
            // Prove every indexed corner survived partition, including mixed
            // resolution fans at the edge of the detailed survey strip.
            TArray<int32> TerrainNext,WaterNext,WallNext;
            WallNext.Init(0,Patches.Num());
            TerrainNext.Init(0,Patches.Num());
            WaterNext.Init(0,Patches.Num());
            for (int I=0;I<Indices.Num();++I)
            {
                if ((I&16383)==0 && !Current()) return false;
                const auto R=Faces[I/3];
                if (!Patches.IsValidIndex(R.Patch) ||
                    R.First+I%3!=(R.Cliff ? WallNext : TerrainNext)[R.Patch]++) return false;
                const auto& S=R.Cliff ? Patches[R.Patch].Wall : Patches[R.Patch].Surface;
                const int K=Indices[I];
                const auto& V=S.ProcVertexBuffer[S.ProcIndexBuffer[R.First+I%3]];
                if (V.Position!=Points[K] || V.Normal!=Rock.ProcVertexBuffer[K].Normal ||
                    V.Color!=Rock.ProcVertexBuffer[K].Color) return false;
                const int First=I-I%3;
                if (!Flooded[Indices[First]] && !Flooded[Indices[First+1]] && !Flooded[Indices[First+2]]) continue;
                const auto& W=Patches[R.Patch].Pool;
                const int32 J=WaterNext[R.Patch]++;
                if (!W.ProcIndexBuffer.IsValidIndex(J)) return false;
                const auto& Z=W.ProcVertexBuffer[W.ProcIndexBuffer[J]];
                if (Z.Position!=FVector(V.Position.X,V.Position.Y,Stage[K]) ||
                    Z.UV1.X!=(Stage[K]-V.Position.Z)*.01) return false;
            }
            for (int I=0;I<Patches.Num();++I)
                if (WallNext[I]!=Patches[I].Wall.ProcIndexBuffer.Num() ||
                    TerrainNext[I]!=Patches[I].Surface.ProcIndexBuffer.Num() ||
                    WaterNext[I]!=Patches[I].Pool.ProcIndexBuffer.Num()) return false;
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_TILES groups=%d ground=%d water=%d"),
                Patches.Num(),Faces.Num(),WetFaces);
        }
#endif
        Rock.ProcVertexBuffer.Empty();
        return Current() && WetFaces>0;
    }

};

struct FSurveyWalk
{
    TWeakObjectPtr<ACameraActor> Eye;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Floor;
    TStrongObjectPtr<UMaterialInstanceDynamic> Pool;
    TStrongObjectPtr<UMaterialInterface> Bedrock;
    TWeakObjectPtr<AActor> Previous;
    TWeakObjectPtr<APlayerController> Player;
    FVector Feet{};
    FRotator Look=FRotator::ZeroRotator;
    double Distance=0.;
    int32 Steps=0,Frames=0;
    uint64 LastMove=MAX_uint64;
    bool Raised=false;
    static FVector Origin(){return FVector(500000.,0.,0.);}

    Living::SurveyFloor::FDisplay Lower[2];
    int32 NextLayer=0;
    TSharedPtr<FStreamableHandle> Foliage;
    TArray<FSoftObjectPath> PlantsToLoad;
    double GraceUntil=0.;
    void Prefetch(const FSurveyRelief& Shape)
    {
        for (const auto* ForestArea:{&Shape.Grove,&Shape.UpperGrove})
        {
            if (!ForestArea->Lower) continue;
            const auto Rows=Living::SurveyFloor::Group(ForestArea->Lower->Read());
            if (!Rows) continue;
            for (unsigned I=0;I<Living::SurveyFloor::Kinds;++I)
                if (Rows->Counts[I]) PlantsToLoad.AddUnique(FSoftObjectPath(Living::SurveyFloor::Path(I)));
        }
        if (PlantsToLoad.Num())
            Foliage=UAssetManager::GetStreamableManager().RequestAsyncLoad(PlantsToLoad);
    }
    bool Growing() const
    {
        if (!Foliage) return false;
        if (!Foliage->HasLoadCompleted()) return true;
        for (const auto& Path:PlantsToLoad)
            if (auto* Mesh=Cast<UStaticMesh>(Path.ResolveObject()); Mesh && Mesh->IsCompiling()) return true;
        return false;
    }

    ~FSurveyWalk()
    {
        for (auto& Display:Lower) Display.Clear();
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
        static constexpr int Side=Land::Survey::Grid::N/4;
        int Next=0;
        bool Complete() const {return Next==Side*Side && Pieces.Num()>0;}
        bool Register(AActor& Host,const FSurveyRelief& Shape,double Until)
        {
            using GridType=Land::Survey::Grid;
            if (!Next)
            {
                Owner.Init(INDEX_NONE,GridType::N*GridType::N);
                LocalBase=Owner;
            }
            TArray<FVector> P;
            TArray<int32> F;
            P.Reserve(16*289);
            F.Reserve(16*1536);
            while (Next<Side*Side)
            {
                if (FPlatformTime::Seconds()>=Until) return true;
                const int X=4*(Next%Side),Y=4*(Next/Side);
                ++Next;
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
                        const auto NodeIndex=Shape.Rock.ProcIndexBuffer[K+Corner];
                        P.Add(Shape.Points[NodeIndex]);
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
        const TArray<TWeakObjectPtr<UProceduralMeshComponent>>& Surfaces;
        const Land::Ground& Ground;
        Land::Upper::Key Key;
        const FBed& Support;
        bool Current(Land::Upper::Key K) const
        {
            return K==Key && Support.Complete() && Surfaces.Num()==Map.Patches.Num();
        }
        std::optional<Land::Passage::Registered> Read(Land::Upper::Key K,const Land::Passage::Address& A) const
        {
            if (K!=Key) return {};
            const int D=A.Primitive%2;
            const int X=A.U*64+A.Primitive/2%64+D,Y=A.V*64+A.Primitive/128+D;
            const int Step=D ? -1 : 1;
            const int SourceIndex=Map.Grid.Offset(X,Y,Step);
            if (SourceIndex<0 || !Map.Faces.IsValidIndex(SourceIndex/3)) return {};
            const auto& Ref=Map.Faces[SourceIndex/3];
            const int I=Ref.First;
            if (!Surfaces.IsValidIndex(Ref.Patch)) return {};
            auto* Registered=Surfaces[Ref.Patch].Get();
            if (!Registered || !Registered->IsRegistered() ||
                !Registered->GetComponentLocation().Equals(Origin(),.001)) return {};
            const auto* Rock=Registered->GetProcMeshSection(Ref.Cliff ? 2 : 0);
            if (!Rock || !Rock->ProcIndexBuffer.IsValidIndex(I+2)) return {};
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
    FSurveyFoam Foam;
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
        if (Floor.Num()!=Shape.Patches.Num() || !Eye.IsValid()) return false;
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
        if (!FContact{Shape,Floor,Ground,Contact,Bed}.Dry(From,XY)) return Deny(TEXT("surface"));
        const FVector Next(100.*XY.X,100.*XY.Y,100.*Face->Height(XY.X,XY.Y));
        auto* World=Eye->GetWorld();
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
    TWeakObjectPtr<AIsland> Source;
    FSurveyGrove::FInstall StartTrees,BankTrees;
    uint64 LastPrepare=MAX_uint64;
    bool Ready=false,CheckedApproach=false;
    int32 Batches=0;
    double PeakMs=0.,SpentMs=0.;
    bool Open(APlayerController& PC,AIsland& Island)
    {
        UWorld* World=PC.GetWorld();
        if (!World || !World->IsGameWorld() || World->GetNetMode()!=NM_Standalone ||
            Island.GetWorld()!=World || !Island.TerrainMaterial || !Island.OceanMaterial ||
            !PC.IsLocalController() || !PC.PlayerCameraManager || !PC.GetViewTarget()) return false;
        Source=&Island;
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
        return true;
    }

    // Batch at component boundaries. A single Chaos cook or render section
    // can exceed the time slice. Publish the view only on final success.
    bool Prepare(const Verdant::Province::Chart& Layout,const Land::Ground& Ground,
                 const FSurveyRelief& Shape,const std::atomic_bool& Cancelled,uint64 Ticket,uint32 Recipe,FString& Info)
    {
        auto* Camera=Eye.Get();
        if (!Camera || !Source.IsValid() || !Player.IsValid() || !Previous.IsValid()) return false;
        auto& PC=*Player.Get();
        auto& Island=*Source.Get();
        if (!PC.PlayerCameraManager || PC.GetViewTarget()!=Previous.Get() ||
            PC.GetWorld()!=Camera->GetWorld() || PC.GetWorld()!=Island.GetWorld() ||
            !Island.TerrainMaterial || !Island.OceanMaterial) return false;
        if (LastPrepare==GFrameCounter) return true;
        LastPrepare=GFrameCounter;
        const double Begin=FPlatformTime::Seconds(),Until=Begin+.008;
        const auto Account=[&]{
            const double Ms=1000.*(FPlatformTime::Seconds()-Begin);
            PeakMs=FMath::Max(PeakMs,Ms);
            SpentMs+=Ms;
            ++Batches;
        };
        if (Batches==0) Prefetch(Shape);
        if (!Bed.Complete())
        {
            if (!Bed.Register(*Camera,Shape,Until)) return false;
            Info=FString::Printf(TEXT("Checking footing   ·   %d terrain sections"),Bed.Pieces.Num());
            Account();
            return true;
        }
        if (Floor.Num()<Shape.Patches.Num())
        {
            if (!Pool.IsValid())
            {
                if (Shape.HasStone)
                {
                    if (Island.TerrainMaterial->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/MI_Afterwash.MI_Afterwash"))
                        Bedrock.Reset(FSurveyCliff::Material());
                    UE_LOG(LogTemp,Display,TEXT("PROVINCE_STONE bedrock=%d"),int(Bedrock.IsValid()));
                }
                Pool.Reset(UMaterialInstanceDynamic::Create(Island.OceanMaterial.Get(),Camera));
                if (!Pool.IsValid()) return false;
                Pool->SetScalarParameterValue(TEXT("SwellGain"),0.f);
                Pool->SetScalarParameterValue(TEXT("Choppiness"),0.f);
            }
            while (Floor.Num()<Shape.Patches.Num() && FPlatformTime::Seconds()<Until)
            {
                const auto& Patch=Shape.Patches[Floor.Num()];
                auto* Mesh=NewObject<UProceduralMeshComponent>(Camera,NAME_None,RF_Transient);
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
                Mesh->SetProcMeshSection(0,Patch.Surface);
                const bool Wet=!Patch.Pool.ProcIndexBuffer.IsEmpty();
                if (Wet)
                {
                    Mesh->SetMaterial(1,Pool.Get());
                    Mesh->SetProcMeshSection(1,Patch.Pool);
                }
                const bool Wall=!Patch.Wall.ProcIndexBuffer.IsEmpty();
                if (Wall)
                {
                    Mesh->SetMaterial(2,Bedrock.IsValid() ? Bedrock.Get() : Island.TerrainMaterial.Get());
                    if (Bedrock.IsValid()) Mesh->SetProcMeshSection(2,Patch.Wall);
                    else
                    {
                        FProcMeshSection Original=Patch.Wall;
                        for (auto& V:Original.ProcVertexBuffer) V.UV1=FVector2D(-V.Position.Z*.01,0.);
                        Mesh->SetProcMeshSection(2,Original);
                    }
                }
                Mesh->RegisterComponent();
                if (!Mesh->IsRegistered() || !Mesh->GetProcMeshSection(0) ||
                    (Wall && (!Mesh->GetProcMeshSection(2) || Mesh->GetMaterial(2)!=(Bedrock.IsValid() ? Bedrock.Get() : Island.TerrainMaterial.Get()))) ||
                    (Wet && !Mesh->GetProcMeshSection(1))) return false;
                Floor.Add(Mesh);
            }
            Info=FString::Printf(TEXT("Preparing the landscape   ·   %d of %d sections"),Floor.Num(),Shape.Patches.Num());
            Account();
            return true;
        }
        if (!CheckedApproach)
        {
            CheckedApproach=true;
            Contact={Layout.Signature(),Ground.Digest(),Shape.Grove.Fingerprint*1099511628211ull+Shape.UpperGrove.Fingerprint,Forest::StaticWater};
            HasFalls=FContact{Shape,Floor,Ground,Contact,Bed}.Approach(Layout);
            if (HasFalls && !FParse::Param(FCommandLine::Get(),TEXT("NoProvinceFoam")))
                Foam.Prepare(Shape,Ground);
            Info=TEXT("Preparing the forest");
            Account();
            return true;
        }
        if (!StartTrees.Done || (HasFalls && !BankTrees.Done))
        {
            if (!StartTrees.Done)
            {
                if (!Shape.Grove.Install(*Camera,Island,Origin(),StartTrees,Until)) return false;
            }
            else if (!Shape.UpperGrove.Install(*Camera,Island,Origin(),BankTrees,Until)) return false;
            Info=FString::Printf(TEXT("Preparing the forest   ·   %d of %d trees"),
                StartTrees.Tree+BankTrees.Tree,Shape.Grove.Trees.Num()+(HasFalls ? Shape.UpperGrove.Trees.Num() : 0));
            Account();
            return true;
        }
        if (NextLayer==0 && Growing())
        {
            if (GraceUntil==0.) GraceUntil=Begin+1.;
            if (Begin<GraceUntil)
            {
                Info=TEXT("Preparing the forest floor");
                Account();
                return true;
            }
            NextLayer=2;
            UE_LOG(LogTemp,Warning,TEXT("PROVINCE_LOWER assets pending"));
        }
        while (NextLayer<(HasFalls ? 2 : 1))
        {
            const int32 Index=NextLayer++;
            const auto& Grove=Index ? Shape.UpperGrove : Shape.Grove;
            if (!Grove.Lower) continue;
            const auto& Run=Index ? BankTrees : StartTrees;
            const auto Gate=FSurveyGrove::Access(Layout,Ground,Cancelled,Ticket,Recipe,Shape.Grid.Fall);
            const FContact Map{Shape,Floor,Ground,Contact,Bed};
            const bool Shown=Lower[Index].Install(*Camera,Island,Origin(),Map,*Grove.Lower,Grove.Fingerprint,[&]{
                auto* G=Run.GrassHost.Get();
                if (!G || G->GetOwner()!=Camera || !G->IsRegistered() || !Run.Done ||
                    G->GetInstanceCount()!=Grove.Field.Num() || G->GetStaticMesh()!=Island.Grass.Get() ||
                    !G->GetComponentTransform().Equals(FTransform(Origin()),.001)) return false;
                for (int32 I=0;I<Grove.Field.Num();++I)
                {
                    FTransform Actual;
                    if (!G->GetInstanceTransform(I,Actual,false) || !Actual.Equals(Grove.Field[I],.002))
                    {
                        UE_LOG(LogTemp,Warning,TEXT("PROVINCE_GRASS item=%d error_cm=%.6f"),I,
                            FVector::Distance(Actual.GetLocation(),Grove.Field[I].GetLocation()));
                        return false;
                    }
                }
                return Grove.Lower->Recheck(*Grove.Owners,Gate,Shape.Grid,*Grove.Meadow);
            });
            if (!Shown) UE_LOG(LogTemp,Warning,TEXT("PROVINCE_LOWER omitted=%d"),Index);
            Info=TEXT("Preparing the forest floor");
            Account();
            return true;
        }
        const auto P=Layout.Start;
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_GRID seed=%u blocks=%d falls=%d open=%d"),
            Layout.Seed,Shape.Grid.Fine,int(Shape.Grid.Fall.has_value()),int(HasFalls));
        for (const auto& Registered:Floor)
            if (!Registered.IsValid() || !Registered->IsRegistered()) return false;
        if (!Stand(Ground,Shape,{P.X,P.Y},true)) return false;
        Look=FRotator(-9.,FMath::RadiansToDegrees(FMath::Atan2(Layout.Main[5].Y-P.Y,Layout.Main[5].X-P.X)),0.);
        View();
        PC.SetViewTarget(Camera);
        PC.PlayerCameraManager->UpdateCamera(0.f);
        if (PC.GetViewTarget()!=Camera)
        {
            UE_LOG(LogTemp,Warning,TEXT("PROVINCE_STEP reason=camera target=%s"),*GetNameSafe(PC.GetViewTarget()));
            return false;
        }
        Ready=true;
        Account();
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_BATCH frames=%d peak_ms=%.3f work_ms=%.3f pieces=%d"),
            Batches,PeakMs,SpentMs,Bed.Pieces.Num());
        return true;
    }
    bool Move(const Terra::Province::Ground& Ground,const FSurveyRelief& Shape,
              FVector2D Travel,FVector2D Turn,float Seconds,bool High,bool Jump,FString& Info)
    {
        if (!Source.IsValid() || !Player.IsValid() || !Eye.IsValid() || Player->GetViewTarget()!=Eye.Get() ||
            Floor.Num()!=Shape.Patches.Num() || !Bed.Complete()) return false;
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
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Frames>=24 && FParse::Param(FCommandLine::Get(),TEXT("ProvinceFloorAudit")))
        {
            const FContact Map{Shape,Floor,Ground,Contact,Bed};
            if (Shape.Grove.Lower) Lower[0].Audit(*Shape.Grove.Lower,Map);
            if (HasFalls && Shape.UpperGrove.Lower) Lower[1].Audit(*Shape.UpperGrove.Lower,Map);
        }
#endif
        if (Jump) SwapSite(Ground,Shape);
        Raised=High;
        // In a deterministic replay Slate supplies wall time even though
        // the game and camera advance with the fixed simulation step.
        const double Dt=FMath::Clamp(FApp::UseFixedTimeStep() ? FApp::GetDeltaTime() : double(Seconds),0.,.10);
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
        Foam.Draw(*Eye.Get(),*Source.Get(),Origin(),Dt,AtFalls);
        Info=FString::Printf(TEXT("%s   ·   %.0f m elevation   ·   %.0f m walked%s%s"),
            High ? TEXT("Above the valley") : TEXT("Terrain survey"),Feet.Z*.01,Distance,
            Blocked ? TEXT("   ·   Walk limit reached") : TEXT(""),
            HasFalls ? (AtFalls ? TEXT("   ·   F / X   Return to grove") : TEXT("   ·   F / X   Survey falls")) : TEXT(""));
        return true;
    }
};
}
