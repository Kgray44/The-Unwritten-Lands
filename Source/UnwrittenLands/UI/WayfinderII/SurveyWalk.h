#pragma once
#include "../../Verdant/Terra/ProvinceSurveyGrid.h"
#include "SurveyForest.h"
#include "SurveyBranchAudit.h"
#include "SurveyPlace.h"
#include "ProvinceFoot.h"
#include "Containers/Ticker.h"
#include "../../Landscape/SurveyFloorUE.h"
#include "SurveyFoam.h"
#include "SurveyLipAudit.h"
#include "SurveyBreeze.h"
#include "SurveyRoar.h"
#include "SurveyCliff.h"
#include "SurveyCrag.h"
#include "SurveyJoints.h"
#include "../../Radiance/FallSurface.h"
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
// The survey owns the ground for the full lifetime of any walk.
namespace Land=Terra::Province;
struct FSurveyRelief
{
    Land::Survey::Grid Grid;
    FProcMeshSection Rock;
    FSurveyGrove Grove,UpperGrove;
    FCragLayer Crags;
    FSurveyPlunge Jet;
    bool Shingle=false;
    TArray<double> Stage;

    template<class Keep>
    bool Prepare(const Verdant::Province::Chart& Layout,const Land::Ground& Ground,bool UsePlunge,const Keep& Current)
    {
        Grid.Select(Ground,Layout);
        return BuildSelected(Ground,UsePlunge,Current);
    }
    template<class Keep>
    bool BuildSelected(const Land::Ground& Ground,bool UsePlunge,const Keep& Current)
    {
        Shingle=!FParse::Param(FCommandLine::Get(),TEXT("NoProvinceShingle"));
        const int32 Budget=Grid.Fine*289+33400;
        if (!Current() || Budget>420000) return false;
        Rock.ProcVertexBuffer.Reserve(Budget);
        Rock.ProcIndexBuffer.Reserve(6*Budget);
        // Grid::Build visits one east-west band at a time. The two
        // adjoining bands share exactly one row. Tag recycled slots so
        // sparse coarse fans cannot accidentally pick up earlier points.
        Land::Survey::Rows Vertex;
        TArray<uint8> Flooded;
        Stage.Reserve(Budget);
        Flooded.Reserve(Budget);
        const auto Node=[&](int X,int Y)->int32
        {
            int32& Slot=Vertex.At(X,Y);
            if (Slot!=INDEX_NONE) return Slot;
            const auto S=Ground.At(X,Y);
            if (!S) return INDEX_NONE;
            auto& P=Rock.ProcVertexBuffer.AddDefaulted_GetRef();
            P.Position=FVector(100.*S->X,100.*S->Y,float(100.*S->ElevationM));
            P.Normal=FVector(S->SmoothX,S->SmoothY,S->SmoothZ);
            P.Tangent=FProcMeshTangent(FVector(P.Normal.Z,0.,-P.Normal.X).GetSafeNormal(),false);
            P.UV0=FVector2D(S->X*.25,S->Y*.25);
            P.UV1=FVector2D(-S->ElevationM,0.);
            P.UV2=FVector2D::ZeroVector;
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
        // Mark the real wet/dry triangle boundary, not the distance to
        // the design centreline. Preserve the original level and bank
        // geometry. Coarse fans and near-vertical stone never donate mud.
        const auto Margin=[&](int32 Dry,int32 Water)
        {
            auto& V=Rock.ProcVertexBuffer[Dry];
            auto& W=Rock.ProcVertexBuffer[Water];
            if (Stage[Water]<700. || V.Normal.Z<.72 || W.Normal.Z<.62 ||
                (V.Position-W.Position).SizeSquared2D()>20001.) return;
            const double Rise=FMath::Max(0.,V.Position.Z-Stage[Water]);
            const double Width=FMath::Clamp((V.Normal.Z-.72)/.20,0.,1.);
            const double Gravel=Width*FMath::Clamp(1.-Rise/85.,0.,1.);
            const double Damp=Gravel*FMath::Clamp(1.-Rise/39.,0.,1.);
            V.UV2.X=FMath::Max(V.UV2.X,Gravel);
            V.UV2.Y=FMath::Max(V.UV2.Y,Damp);
            W.UV2=FVector2D(1.,1.);
        };
        const auto Edge=[&](int32 A,int32 B)
        {
            if (Shingle && Wet(A)!=Wet(B)) Margin(Wet(A)?B:A,Wet(A)?A:B);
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
        Vertex.Free();
        if (!Divide(Flooded,Current)) return false;
        if (UsePlunge &&
            !FParse::Param(FCommandLine::Get(),TEXT("NoProvinceFoam")) && Jet.Fit(*this,Ground))
        {
            for (auto& Part:Patches)
            {
                if (!Current()) return false;
                Jet.Divide(Part.Pool,Part.PoolStart);
            }
            if (!Jet.Replaced) return false;
        }
        return Current();
    }

    // Partition the completed island, after bank levels have propagated
    // across the entire connected mesh. Neighbours copy the same vertex,
    // including normals and signed depth. A fan never crosses a 16 m cell.
    struct FPatch
    {
        FProcMeshSection Surface,Pool,Wall;
        struct FMargin {int32 Slot; FVector2D Weight;};
        TArray<FMargin> Shore,WallShore;
        int32 Gravel=0,PoolStart=INDEX_NONE;
        bool Gorge=false;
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
        const auto PatchOf=[&](int I)->int32
        {
            const auto& A=Points[Indices[I]];
            const auto& B=Points[Indices[I+1]];
            const auto& C=Points[Indices[I+2]];
            const int X=(1024+int(FMath::Min3(A.X,B.X,C.X)/100.))/Side;
            const int Y=(1024+int(FMath::Min3(A.Y,B.Y,C.Y)/100.))/Side;
            if (X<0 || X>=Across || Y<0 || Y>=Across) return INDEX_NONE;
            return X+Across*Y;
        };
        for (int I=0;I<Indices.Num();I+=3)
        {
            const int Index=PatchOf(I);
            if (Index==INDEX_NONE) return false;
            Groups[Index].Add(I);
        }
        FSurveyCliff StoneLayer;
        if (!FParse::Param(FCommandLine::Get(),TEXT("NoProvinceCliff")) &&
            !StoneLayer.Select(Rock,Flooded,Current,Grid.Fall)) return false;
        HasStone=StoneLayer.Faces>0;
        TArray<int32> WallIndex;
        if (HasStone) WallIndex.Init(INDEX_NONE,Points.Num());
        // The ocean shares vertices with the lip and pool. Smooth only
        // steep, submerged triangles, across tile boundaries, before the
        // split. Give flat neighbours their original independent frame.
        TMap<int32,FVector> FlowNormals;
        TSet<int32> Falling;
        if (Grid.Fall && !FParse::Param(FCommandLine::Get(),TEXT("NoProvinceWaterSlope")))
        {
            const auto& Bounds=*Grid.Fall;
            const auto WetPoint=[&](int32 K){return FVector(Points[K].X,Points[K].Y,Stage[K]);};
            for (int I=0;I<Indices.Num();I+=3)
            {
                if ((I&16383)==0 && !Current()) return false;
                const int A=Indices[I],B=Indices[I+1],C=Indices[I+2];
                if (!Flooded[A] || !Flooded[B] || !Flooded[C]) continue;
                const auto P=WetPoint(A);
                if (P.X<100.*(Bounds.Low.X-1.) || P.X>100.*(Bounds.High.X+1.) ||
                    P.Y<100.*(Bounds.Low.Y-1.) || P.Y>100.*(Bounds.High.Y+1.)) continue;
                const FVector Normal=FVector::CrossProduct(WetPoint(C)-P,WetPoint(B)-P);
                if (!(Normal.Z>0.) || Normal.SizeSquared2D()<=.0625*Normal.Z*Normal.Z) continue;
                Falling.Add(I);
                for (int K:{A,B,C}) FlowNormals.FindOrAdd(K,FVector::ZeroVector)+=Normal;
            }
            for (auto& Item:FlowNormals) Item.Value.Normalize();
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_SLOPE faces=%d points=%d"),Falling.Num(),FlowNormals.Num());
        }
        FSurveyJoints Joints;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("ProvinceFacets")) &&
            !Joints.Prepare(Grid,Rock,Flooded,Current)) return false;
#endif
        // Flag the actual source patches, including triangles whose first
        // corner is across the section edge from the joint.
        bool Fractured[Across*Across]{};
        for (const auto& Corner:Joints.Corners)
        {
            const int I=Corner.Key-Corner.Key%3;
            Fractured[PatchOf(I)]=true;
        }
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
            TMap<int32,int32> SlopeIndex;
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
                const bool Slope=Wet && Falling.Num() && Falling.Contains(I);
                if (Shingle && !Patch.Gorge && Grid.Fall)
                {
                    const auto& Corner=Points[Indices[I]];
                    // Use the same two stone projections on the exposed edge
                    // of the water cut and the dry wall above it.
                    Patch.Gorge=FMath::Square(Corner.X-100.*Grid.Fall->Wall.X)+
                        FMath::Square(Corner.Y-100.*Grid.Fall->Wall.Y)<3000.*3000.;
                }
                for (int J=I;J<I+3;++J)
                {
                    const int K=Indices[J];
                    const FVector* Joint=Fractured[Number] ? Joints.Corners.Find(J) : nullptr;
                    int32 Own=INDEX_NONE;
                    int32& Slot=Joint ? Own : Remap[K];
                    if (Slot==INDEX_NONE)
                    {
                        Part.SectionLocalBox+=Points[K];
                        auto V=Rock.ProcVertexBuffer[K];
                        if (Joint)
                        {
                            V.Normal=*Joint;
                            V.Tangent=FProcMeshTangent(FVector(Joint->Z,0.,-Joint->X).GetSafeNormal(),false);
                        }
                        if (Cliff) V.UV1=FVector2D(0.,StoneLayer.Rim[K]);
                        if (Shingle && V.UV2.X>0.)
                        {
                            (Cliff ? Patch.WallShore : Patch.Shore).Add(FPatch::FMargin{Part.ProcVertexBuffer.Num(),V.UV2});
                            if (!Cliff && V.UV2.X>.01) ++Patch.Gravel;
                        }
                        V.UV2=FVector2D::ZeroVector;
                        Slot=Part.ProcVertexBuffer.Add(V);
                    }
                    Part.ProcIndexBuffer.Add(Slot);
                    if (!Wet) continue;
                    auto& WaterSlot=Slope ? SlopeIndex.FindOrAdd(K,INDEX_NONE) : WaterIndex[K];
                    if (WaterSlot==INDEX_NONE)
                    {
                        FProcMeshVertex V;
                        V.Position=Points[K];
                        const double Depth=Stage[K]-V.Position.Z;
                        V.Position.Z=Stage[K];
                        V.UV0=FVector2D(V.Position)*.0025;
                        V.UV1=FVector2D(Depth*.01,0.);
                        V.Normal=Slope ? FlowNormals.FindChecked(K) : FVector::UpVector;
                        if (Slope)
                            V.Tangent=FProcMeshTangent(FVector(V.Normal.Z,0.,-V.Normal.X).GetSafeNormal(),false);
                        V.Color=FLinearColor(float(FMath::Clamp(Depth/800.,0.,1.)),.28f,0.f,1.f).ToFColor(false);
                        Water.SectionLocalBox+=V.Position;
                        WaterSlot=Water.ProcVertexBuffer.Add(V);
                    }
                    Water.ProcIndexBuffer.Add(WaterSlot);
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
                const FVector* Expected=Joints.Corners.Num() ? Joints.Corners.Find(I) : nullptr;
                if (V.Position!=Points[K] || V.Normal!=(Expected ? *Expected : Rock.ProcVertexBuffer[K].Normal) ||
                    (Expected && (!V.Normal.IsNormalized() || !V.Tangent.TangentX.IsNormalized() ||
                        FMath::Abs(FVector::DotProduct(V.Tangent.TangentX,V.Normal))>1.e-5)) ||
                    V.Color!=Rock.ProcVertexBuffer[K].Color) return false;
                const int First=I-I%3;
                if (!Flooded[Indices[First]] && !Flooded[Indices[First+1]] && !Flooded[Indices[First+2]]) continue;
                const auto& W=Patches[R.Patch].Pool;
                const int32 J=WaterNext[R.Patch]++;
                if (!W.ProcIndexBuffer.IsValidIndex(J)) return false;
                const auto& Z=W.ProcVertexBuffer[W.ProcIndexBuffer[J]];
                if (Z.Position!=FVector(V.Position.X,V.Position.Y,Stage[K]) ||
                    Z.UV1.X!=(Stage[K]-V.Position.Z)*.01) return false;
                const auto Normal=Falling.Contains(I-I%3) ? FlowNormals.FindChecked(K) : FVector::UpVector;
                if (Z.Normal!=Normal || !Normal.IsNormalized() || Normal.Z<=0. ||
                    FMath::Abs(FVector::DotProduct(Z.Tangent.TangentX,Normal))>1.e-5) return false;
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
    TStrongObjectPtr<UMaterialInterface> Sediment;
    TWeakObjectPtr<UProceduralMeshComponent> Scarp;
    // A view from the original survey keeps its original collision and soil.
    static constexpr uint32 WithRock=1u<<16,WithShore=1u<<17,WithTalus=1u<<18,WithBedding=1u<<19,WithPlunge=1u<<20;
    uint32 SurfaceArt=0;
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

    FVisitBody Visitor;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FSurveyRoar Roar;
#endif
    ~FSurveyWalk()
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Roar.Stop();
#endif
        const bool Landed=Visitor.Leave();
        for (auto& Display:Lower) Display.Clear();
        if (!Landed)
        {
            // Keep the map actor and collision registered if every home
            // option was occupied at the instant the UI went away.
            UE_LOG(LogTemp,Warning,TEXT("PROVINCE_BODY return pending"));
            FTSTicker::GetCoreTicker().AddTicker(TEXT("Survey.Return"),.5f,
                [Body=Visitor,Camera=Eye,Prior=Previous](float) mutable {
                    auto* Host=Camera.Get();
                    if (!Host || !Host->GetWorld() || Host->GetWorld()->bIsTearingDown) return false;
                    auto* PC=Body.Controller.Get();
                    if (!Body.Leave()) return true;
                    if (PC && PC->GetViewTarget()==Host)
                        PC->SetViewTarget(Prior.IsValid() ? Prior.Get() : PC->GetPawn());
                    Host->Destroy();
                    return false;
                });
            return;
        }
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
        FVector WorldOrigin=FVector::ZeroVector;
        TWeakObjectPtr<AActor> OwnerActor;
        bool Complete() const {return Next==Side*Side && Pieces.Num()>0;}
        bool Register(AActor& Host,const FSurveyRelief& Shape,double Until,FVector Anchor,bool Fence=false)
        {
            using GridType=Land::Survey::Grid;
            // Every batch of a single cook uses one origin. A normal
            // Province need not occupy the survey's displaced coordinates.
            if (Anchor.ContainsNaN() || !IsValid(&Host)) return false;
            if (Next && (OwnerActor.Get()!=&Host || Anchor!=WorldOrigin)) return false;
            if (!Next)
            {
                WorldOrigin=Anchor;
                OwnerActor=&Host;
                Owner.Init(INDEX_NONE,GridType::N*GridType::N);
                LocalBase=Owner;
            }
            TArray<FVector> P,Rim;
            TArray<int32> F,Sides;
            P.Reserve(16*289);
            F.Reserve(16*1536);
            while (Next<Side*Side)
            {
                if (FPlatformTime::Seconds()>=Until) return true;
                const int X=4*(Next%Side),Y=4*(Next/Side);
                ++Next;
                P.Reset(); F.Reset(); Rim.Reset(); Sides.Reset();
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
                    // The invisible play boundary blocks the pawn alone.
                    // Keep it out of both sight traces and terrain addresses.
                    if (Fence)
                    {
                        const auto Edge=[&](int A,int Step){
                            for (int L=0;L<16;++L)
                            {
                                const int U=A+L*Step,V=U+Step,W=Rim.Num();
                                const FVector Top(0.,0.,1800.);
                                Rim.Append({P[U],P[V],P[U]+Top,P[V]+Top});
                                Sides.Append({W,W+1,W+2,W+2,W+1,W+3});
                            }
                        };
                        if (!Shape.Grid.Dense(I-1,J)) Edge(First,17);
                        if (!Shape.Grid.Dense(I+1,J)) Edge(First+288,-17);
                        if (!Shape.Grid.Dense(I,J-1)) Edge(First+16,-1);
                        if (!Shape.Grid.Dense(I,J+1)) Edge(First+272,1);
                    }
                }
                if (!F.Num()) continue;
                auto* Piece=NewObject<UProceduralMeshComponent>(&Host,NAME_None,RF_Transient);
                Piece->SetAbsolute(true,true,true);
                Piece->SetWorldLocation(WorldOrigin);
                Piece->SetCanEverAffectNavigation(false);
                Piece->SetVisibility(false);
                Piece->SetCollisionObjectType(ECC_WorldStatic);
                Piece->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Piece->SetCollisionResponseToAllChannels(ECR_Ignore);
                Piece->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
                Piece->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
                if (Fence) Piece->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
                Piece->SetGenerateOverlapEvents(false);
                Piece->bUseAsyncCooking=false;
                Piece->bUseComplexAsSimpleCollision=true;
                Piece->CreateMeshSection_LinearColor(0,P,F,{},{},{},{},true);
                Piece->RegisterComponent();
                if (!Piece->IsRegistered() || !Piece->IsPhysicsStateCreated() ||
                    !Piece->GetComponentLocation().Equals(WorldOrigin,.001)) return false;
                Pieces.Add(Piece);
                if (!Sides.IsEmpty())
                {
                    auto* Limit=NewObject<UProceduralMeshComponent>(&Host,NAME_None,RF_Transient);
                    Limit->SetAbsolute(true,true,true);
                    Limit->SetWorldLocation(WorldOrigin);
                    Limit->SetCanEverAffectNavigation(false);
                    Limit->SetVisibility(false);
                    Limit->SetCollisionObjectType(ECC_WorldStatic);
                    Limit->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                    Limit->SetCollisionResponseToAllChannels(ECR_Ignore);
                    Limit->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
                    Limit->SetGenerateOverlapEvents(false);
                    Limit->bUseAsyncCooking=false;
                    Limit->bUseComplexAsSimpleCollision=true;
                    Limit->CreateMeshSection_LinearColor(0,Rim,Sides,{},{},{},{},true);
                    Limit->RegisterComponent();
                    if (!Limit->IsRegistered() || !Limit->IsPhysicsStateCreated()) return false;
                }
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
                !Piece->GetComponentLocation().Equals(WorldOrigin,.001)) return nullptr;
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
                !Registered->GetComponentLocation().Equals(Support.WorldOrigin,.001)) return {};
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
            const auto Level=[&](int J){
                const auto K0=Indices[J];
                return Map.Jet.Protection(Map.Points[K0],Map.Stage[K0])*.01;
            };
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
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FSurveyLipAudit LipAudit;
    FSurveyBreeze Breeze;
#endif
    int32 AboveLip=0,BelowLip=0;
    bool HasFalls=false,AtFalls=false;
    TOptional<FSurveyPlace> Requested;
    bool BySpruce=false;
    FVector BankFeet{};
    FRotator BankLook=FRotator::ZeroRotator;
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
        BySpruce=false;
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
        FCollisionQueryParams Params;
        if (Visitor.Active && Visitor.Walker.IsValid()) Params.AddIgnoredActor(Visitor.Walker.Get());
        if (!World || !World->LineTraceSingleByChannel(Hit,Origin()+Next+Up*120.,Origin()+Next-Up*90.,ECC_Pawn,Params) ||
            !Bed.Contains(Hit.GetComponent()) || FMath::Abs(Hit.ImpactPoint.Z-Next.Z)>.08)
        {
            if (First) UE_LOG(LogTemp,Warning,TEXT("PROVINCE_LINE floor=%d error=%.5f"),int(Bed.Contains(Hit.GetComponent())),Hit.ImpactPoint.Z-Next.Z);
            return Deny(TEXT("floor"));
        }
        const FVector A=Origin()+(First ? Next : Feet)+Up*103.,B=Origin()+Next+Up*103.;
        const auto Body=FCollisionShape::MakeCapsule(44.f,90.f);
        if (World->OverlapBlockingTestByChannel(B,FQuat::Identity,ECC_Pawn,Body,Params) ||
            (!First && World->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Body,Params))) return Deny(TEXT("room"));
        if (!First) {Distance+=(Next-Feet).Size()*.01; ++Steps;}
        Feet=Next;
        return true;
    }

    bool SpruceView(const Land::Ground& Ground,const FSurveyRelief& Shape)
    {
        if (!AtFalls) return false;
        if (BySpruce)
        {
            if (!Stand(Ground,Shape,FVector2D(BankFeet)*.01,true)) return false;
            Look=BankLook;
            BySpruce=false;
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_PORTRAIT back=1 x=%.3f y=%.3f z=%.3f"),Feet.X,Feet.Y,Feet.Z);
            return true;
        }
        const auto& Grove=Shape.UpperGrove;
        const auto& Pick=Grove.Portrait;
        auto* Body=BankTrees.Spruce.Get();
        if (!Body || !Body->IsRegistered() || !Body->IsPhysicsStateCreated() ||
            !Grove.Trees.IsValidIndex(BankTrees.Subject) || Body->GetOwner()!=Eye.Get()) return false;
        const auto& T=Grove.Trees[BankTrees.Subject];
        if (T.Stem.Id!=Pick.Id || T.Model!=Pick.Model || T.Level ||
            !Body->GetComponentLocation().Equals(Origin()+T.Centre,.001)) return false;
        const FVector Before=Feet;
        // A ray to the stem can miss a foreground birch by centimetres
        // even while its trunk and leaves dominate the photograph. Prefer
        // views with a clear central cone, preserving the river-side ordering
        // within each group and retaining the physical first-hit check.
        auto Obscured=[&](unsigned I)
        {
            const auto& Frame=Pick.Views[I];
            const FVector2D At(Frame.X,Frame.Y);
            const FVector2D Dir=(FVector2D(T.Stem.X,T.Stem.Y)-At).GetSafeNormal();
            for (const auto& Other:Grove.Trees)
            {
                if (Other.Stem.Id==T.Stem.Id) continue;
                const auto Offset=FVector2D(Other.Stem.X,Other.Stem.Y)-At;
                const double Along=FVector2D::DotProduct(Offset,Dir);
                if (Along<=0. || Along>5.5) continue;
                if ((Offset-Dir*Along).Size()<.38+.36*Along) return true;
            }
            return false;
        };
        for (int Pass=0;Pass<2;++Pass)
        for (unsigned I=0;I<Pick.Count;++I)
        {
            if (int(Obscured(I))!=Pass) continue;
            const auto& Frame=Pick.Views[I];
            if (!Stand(Ground,Shape,{Frame.X,Frame.Y},true)) continue;
            // Require the actual registered trunk as the first physical hit.
            // This does not test leaf occlusion or authorize a grip.
            const FVector From=Feet+FVector(0.,0.,161.);
            FHitResult Hit;
            if (!Eye->GetWorld()->LineTraceSingleByChannel(Hit,Origin()+From,Origin()+T.Centre,ECC_Pawn) ||
                Hit.GetComponent()!=Body)
            {
                Feet=Before;
                continue;
            }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (FParse::Param(FCommandLine::Get(),TEXT("ProvinceBranchAudit")) &&
                FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")) &&
                (!Shape.Grid.Fall || !Source.IsValid() || !BranchAudit::Measure(*Eye.Get(),Origin(),Grove,BankTrees,Floor,
                    Pool.Get(),Ground,Shape.Grid.Fall->Reach,Source->WindAt(Eye->GetWorld()->GetTimeSeconds()))))
                UE_LOG(LogTemp,Display,TEXT("PROVINCE_NEEDLE unavailable id=%llu"),Pick.Id);
#endif
            BankFeet=Before;
            BankLook=Look;
            BySpruce=true;
            Look=(T.Centre+FVector(0.,0.,165.)-From).Rotation();
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_PORTRAIT id=%llu model=%016llx reach=%d arms=%u view=%u hit_cm=%.3f x=%.3f y=%.3f z=%.3f from=%.3f,%.3f,%.3f"),
                T.Stem.Id,T.Model,Pick.Reach,Pick.Arms,I,Hit.Distance,Feet.X,Feet.Y,Feet.Z,Before.X,Before.Y,Before.Z);
            return true;
        }
        return false;
    }

    // This is an explicit survey bookmark, never a character spawn. Each
    // shortcut that can be used after restoration needs its own dry check.
    bool MatchesPlace(FSurveyPlace& P,const Land::Ground& Ground,const FSurveyRelief& Shape,bool Saving) const
    {
        if (P.Site>2 || (P.Site && !HasFalls)) return false;
        for (int I=0;I<2;++I)
        {
            const auto& Grove=I ? Shape.UpperGrove : Shape.Grove;
            const uint64 Adults=Grove.Owners ? Grove.Fingerprint : 0;
            if (Grove.Lower && (!I || HasFalls) && !Grove.Lower->Read().empty() &&
                !Lower[I].Registered(*Grove.Lower,FContact{Shape,Floor,Ground,Contact,Bed})) return false;
            const uint64 FloorStamp=Grove.Lower ? Grove.Lower->Stamp().Signature : 0;
            if (Saving) {P.Forest[I]=Adults; P.Plants[I]=FloorStamp;}
            if (P.Forest[I]!=Adults || P.Plants[I]!=FloorStamp) return false;
        }
        const auto& Tree=Shape.UpperGrove.Portrait;
        if (P.Site==2 && (!BankTrees.Spruce.IsValid() || !Tree.Count || Tree.Id!=P.Spruce ||
            Tree.Model!=P.Model || !BankTrees.Spruce->IsRegistered())) return false;
        return P.Valid() && P.Art==(uint32(Shape.Grove.Drawing)|SurfaceArt);
    }
    bool CheckPositions(const FSurveyPlace& P,const Land::Ground& Ground,const FSurveyRelief& Shape)
    {
        const auto Check=[&](const FSurveyPoint& Point){
            return Stand(Ground,Shape,FVector2D(Point.Feet)*.01,true) && Feet.Equals(Point.Feet,.001);
        };
        return (!P.Site || Check(P.Home)) && (P.Site!=2 || Check(P.Bank)) && Check(P.Here);
    }
    bool Expedition(bool Start)
    {
        if (!Start)
        {
            if (!Visitor.Leave()) return true;
            if (Eye.IsValid() && Player.IsValid()) View();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (AtFalls && Foam.SourceSeed==17437 && FParse::Param(FCommandLine::Get(),TEXT("ProvinceLipAudit")))
                LipAudit.Tick=1;
#endif
        }
        else if (!Raised && Ready && Player.IsValid() && Eye.IsValid() && Source.IsValid() && Bed.Complete())
            Visitor.Enter(Player.Get(),Eye.Get(),*Source.Get(),Origin()+Feet,Look,Bed);
        return Visitor.Active;
    }

    bool OnFoot(const Land::Ground& Ground,const FSurveyRelief& Shape,FVector2D Travel,double Dt,FString& Info)
    {
        auto* PC=Visitor.Controller.Get();
        auto* Pawn=Visitor.Walker.Get();
        if (!PC || !PC->IsProvinceVisit(Pawn) || PC->GetViewTarget()!=Pawn || PC->IsPaused() ||
            !PC->PlayerCameraManager || !Pawn->GetCharacterMovement() || !Pawn->GetCapsuleComponent()) return false;
        auto* Motion=Pawn->GetCharacterMovement();
        const FVector Position=Pawn->GetActorLocation();
        const FVector2D XY=FVector2D(Position-Origin())*.01;
        const auto* Base=Motion->CurrentFloor.HitResult.GetComponent();
        const bool Grounded=Motion->IsMovingOnGround() && Motion->CurrentFloor.IsWalkableFloor() && Bed.Contains(Base);
        const double Moved=(Position-Visitor.LastSafe).Size2D();
        // On the first tick after teleport CurrentFloor may still refer to
        // home. Enter verified the new support independently with FindFloor.
        const bool Settling=!Grounded && Visitor.Samples<2 && Moved<.05;
        bool Blocked=false;
        if (!Settling)
        {
            if (!Grounded || Moved>100. || (Moved>.001 && !Stand(Ground,Shape,XY,false)))
            {
                if (!FVisitBody::Clear(*Pawn,Visitor.LastSafe) ||
                    !FVisitBody::Put(*Pawn,Visitor.LastSafe,Pawn->GetActorRotation())) return false;
                Blocked=true;
            }
            else
            {
                const double Gap=Position.Z-Feet.Z-Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
                if (Gap<-.25 || Gap>18.) return false;
                Visitor.TravelCm+=Moved;
                Visitor.LastSafe=Position;
            }
        }
        PC->SetControlRotation(Look);
        if (!Blocked && Grounded && !Travel.IsNearlyZero())
        {
            const FVector2D Heading=Travel.GetSafeNormal().GetRotated(Look.Yaw);
            if (FContact{Shape,Floor,Ground,Contact,Bed}.Dry(XY,XY+Heading*.55))
                Pawn->AddMovementInput(FVector(Heading.X,Heading.Y,0.));
            else Blocked=true;
        }
        ++Visitor.Samples;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (AtFalls && Visitor.Samples==44 && FParse::Param(FCommandLine::Get(),TEXT("ProvinceRockAudit")))
            Shape.Crags.Inspect(*PC,Scarp.Get());
#endif
#if UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")) && Visitor.Samples%4==0)
        {
            const FVector Lens=PC->PlayerCameraManager->GetCameraLocation()-Position;
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_BODY sample=%d actor=%u floor=%u grounded=%d blocked=%d first=%d position=%.3f,%.3f,%.3f lens=%.3f,%.3f,%.3f"),
                Visitor.Samples,Pawn->GetUniqueID(),Base ? Base->GetUniqueID() : 0u,int(Grounded),int(Blocked),
                int(PC->FirstPersonWalk()),Position.X,Position.Y,Position.Z,Lens.X,Lens.Y,Lens.Z);
        }
#endif
        DrawWater(Dt);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Roar.Update(*PC,*Source.Get(),*Eye.Get(),Foam,Origin(),AtFalls,true,BySpruce,float(Dt));
#endif
        Info=FString::Printf(TEXT("On foot   ·   %.0f m elevation   ·   %.1f m walked%s"),Feet.Z*.01,
            Visitor.TravelCm*.01,Blocked ? TEXT("   ·   Walk limit reached") : TEXT(""));
        return true;
    }

    TOptional<FSurveyPlace> Remember(ProvinceReceipt World,const Land::Ground& Ground,const FSurveyRelief& Shape)
    {
        if (Raised || !Ready || !Player.IsValid() || !Eye.IsValid()) return {};
        if (Visitor.Active)
        {
            auto* Pawn=Visitor.Walker.Get();
            auto* Motion=Pawn ? Pawn->GetCharacterMovement() : nullptr;
            if (!Motion || !Motion->IsMovingOnGround() || !Motion->Velocity.IsNearlyZero(1.) ||
                !Bed.Contains(Motion->CurrentFloor.HitResult.GetComponent()) || Player->GetViewTarget()!=Pawn ||
                !Pawn->GetActorLocation().Equals(Visitor.LastSafe,.1)) return {};
        }
        else if (Player->GetViewTarget()!=Eye.Get()) return {};
        FSurveyPlace P;
        P.World=World;
        P.Art=uint32(Shape.Grove.Drawing)|SurfaceArt;
        P.Site=BySpruce ? 2 : AtFalls ? 1 : 0;
        P.Here={Feet,Look};
        if (AtFalls) P.Home={HomeFeet,HomeLook};
        if (BySpruce)
        {
            P.Bank={BankFeet,BankLook};
            P.Spruce=Shape.UpperGrove.Portrait.Id;
            P.Model=Shape.UpperGrove.Portrait.Model;
        }
        const bool Good=MatchesPlace(P,Ground,Shape,true) && CheckPositions(P,Ground,Shape);
        Feet=P.Here.Feet;
        if (!Good) return {};
        return P;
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
    void DrawWater(double Dt)
    {
        const FVector2D* Wind=nullptr;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Wind=Breeze.Refresh(*Eye.Get(),*Source.Get(),StartTrees,BankTrees,Lower);
#endif
        Foam.Draw(*Eye.Get(),*Source.Get(),Origin(),Dt,AtFalls,Wind);
    }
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
                 const FSurveyRelief& Shape,const std::atomic_bool& Cancelled,uint64 Ticket,uint32 Recipe,FString& Info,AIsland* Valley=nullptr)
    {
        AActor* Camera=Valley ? static_cast<AActor*>(Valley) : Eye.Get();
        const FVector Anchor=Valley ? Valley->GetActorLocation() : Origin();
        if (!Camera || !Source.IsValid() || !Player.IsValid() || (!Valley && !Previous.IsValid())) return false;
        auto& PC=*Player.Get();
        auto& Island=*Source.Get();
        if (!PC.PlayerCameraManager || (!Valley && PC.GetViewTarget()!=Previous.Get()) ||
            PC.GetWorld()!=Camera->GetWorld() || PC.GetWorld()!=Island.GetWorld() ||
            !Island.TerrainMaterial || !Island.OceanMaterial || (Shape.Jet.Active && !Island.SprayMaterial)) return false;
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
            if (!Bed.Register(*Camera,Shape,Until,Anchor,Valley!=nullptr)) return false;
            Info=FString::Printf(TEXT("Checking footing   ·   %d terrain sections"),Bed.Pieces.Num());
            Account();
            return true;
        }
        if (Floor.Num()<Shape.Patches.Num())
        {
            if (!Pool.IsValid())
            {
                if (Shape.HasStone || Shape.Crags.Left || Shape.Crags.Right)
                {
                    if (Island.TerrainMaterial->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/MI_Afterwash.MI_Afterwash"))
                        Bedrock.Reset(FSurveyCliff::Material());
                    UE_LOG(LogTemp,Display,TEXT("PROVINCE_STONE bedrock=%d"),int(Bedrock.IsValid()));
                }
                const uint32 Available=(Bedrock.IsValid() && (Shape.Crags.Left || Shape.Crags.Right) ? WithRock : 0u) |
                        (Shape.Shingle ? WithShore : 0u) |
                        (Bedrock.IsValid() && Shape.Crags.Talus && (Shape.Crags.Left || Shape.Crags.Right) ? WithTalus : 0u) |
                        (Bedrock.IsValid() && Shape.Crags.Bedding && (Shape.Crags.Left || Shape.Crags.Right) ? WithBedding : 0u) |
                        (Shape.Jet.Active ? WithPlunge : 0u);
                SurfaceArt=Requested ? Requested->Art & (WithRock|WithShore|WithTalus|WithBedding|WithPlunge) : Available;
                if (bool(SurfaceArt & WithPlunge)!=Shape.Jet.Active) return false;
                // Never restore a different collider under an old viewpoint.
                if (bool(SurfaceArt & WithTalus)!=bool((SurfaceArt & WithRock) && Shape.Crags.Talus)) return false;
                if (bool(SurfaceArt & WithBedding)!=bool((SurfaceArt & WithTalus) && Shape.Crags.Bedding)) return false;
                if ((SurfaceArt & Available)!=SurfaceArt) return false;
                if (SurfaceArt & WithShore)
                {
                    // The home valley can substitute its own watershed material.
                    // Resolve the survey bank from its authored package instead.
                    const TCHAR* BankName=TEXT("/Game/UnwrittenLands/Environment/MI_Riverbed.MI_Riverbed");
                    auto* M=FPackageName::DoesPackageExist(FSoftObjectPath(BankName).GetLongPackageName()) ?
                        LoadObject<UMaterialInstance>(nullptr,BankName) : nullptr;
                    if (Island.TerrainMaterial->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/MI_Afterwash.MI_Afterwash") &&
                        IsValid(M) && M->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/MI_Riverbed.MI_Riverbed") &&
                        IsValid(M->Parent) && M->Parent->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/M_Riverbed.M_Riverbed"))
                        Sediment.Reset(M);
                    // F4B also inherits the riverbank controls.
                    if (!Sediment.IsValid() && Bedrock.IsValid()) Sediment.Reset(Bedrock.Get());
                    if (!Sediment.IsValid())
                    {
                        if (Requested) return false;
                        SurfaceArt&=~WithShore;
                    }
                    int32 Covers=0;
                    for (const auto& Area:Shape.Patches) Covers+=Area.Gravel;
                    UE_LOG(LogTemp,Display,TEXT("PROVINCE_SHINGLE material=%d vertices=%d"),int(Sediment.IsValid()),Covers);
                }
                if ((SurfaceArt & WithRock) && !Shape.Crags.Mount(*Camera,Anchor,Bedrock.Get(),Scarp)) return false;
                UMaterialInterface* PoolParent=Island.OceanMaterial.Get();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                PoolParent=Radiance::FallSurface(*Camera->GetWorld(),PoolParent,Shape.Grid.Fall.has_value());
#endif
                Pool.Reset(UMaterialInstanceDynamic::Create(PoolParent,Camera));
                if (!Pool.IsValid()) return false;
                Pool->SetScalarParameterValue(TEXT("SwellGain"),0.f);
                Pool->SetScalarParameterValue(TEXT("Choppiness"),0.f);
            }
            while (Floor.Num()<Shape.Patches.Num() && FPlatformTime::Seconds()<Until)
            {
                const auto& Patch=Shape.Patches[Floor.Num()];
                auto* Mesh=NewObject<UProceduralMeshComponent>(Camera,NAME_None,RF_Transient);
                Mesh->SetAbsolute(true,true,true);
                Mesh->SetWorldLocation(Anchor);
                Mesh->SetCanEverAffectNavigation(false);
                Mesh->SetGenerateOverlapEvents(false);
                Mesh->SetCollisionObjectType(ECC_WorldStatic);
                Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Mesh->bUseAsyncCooking=false;
                Mesh->bUseComplexAsSimpleCollision=true;
                auto* Soil=Patch.Gravel && Sediment.IsValid() ? Sediment.Get() : Island.TerrainMaterial.Get();
                if (Patch.Gorge && Sediment.IsValid() && Bedrock.IsValid()) Soil=Bedrock.Get();
                Mesh->SetMaterial(0,Soil);
                Mesh->SetProcMeshSection(0,Patch.Surface);
                if (Soil!=Island.TerrainMaterial.Get())
                {
                    // Apply the channel mask exclusively to bank-aware materials.
                    // Bookmarks and fallback soil retain the signed elevation.
                    auto* Shore=Mesh->GetProcMeshSection(0);
                    if (!Shore) return false;
                    for (auto& V:Shore->ProcVertexBuffer) V.UV1=FVector2D::ZeroVector;
                    for (const auto& Mark:Patch.Shore) Shore->ProcVertexBuffer[Mark.Slot].UV1=Mark.Weight;
                }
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
                    Mesh->SetProcMeshSection(2,Patch.Wall);
                    if (!Bedrock.IsValid() || ((SurfaceArt & WithTalus) && Soil==Bedrock.Get()))
                    {
                        auto* Panel=Mesh->GetProcMeshSection(2);
                        if (!Panel) return false;
                        for (auto& V:Panel->ProcVertexBuffer)
                            V.UV1=Bedrock.IsValid() ? FVector2D::ZeroVector : FVector2D(-V.Position.Z*.01,0.);
                        if (Bedrock.IsValid())
                            for (const auto& Mark:Patch.WallShore) Panel->ProcVertexBuffer[Mark.Slot].UV1=Mark.Weight;
                    }
                }
                Mesh->RegisterComponent();
                if (!Mesh->IsRegistered() || !Mesh->GetProcMeshSection(0) || Mesh->GetMaterial(0)!=Soil ||
                    (Wall && (!Mesh->GetProcMeshSection(2) || Mesh->GetMaterial(2)!=(Bedrock.IsValid() ? Bedrock.Get() : Island.TerrainMaterial.Get()))) ||
                    (Wet && !Mesh->GetProcMeshSection(1))) return false;
                if (Wet && Patch.PoolStart!=INDEX_NONE &&
                    !Shape.Jet.Inspect(*Mesh->GetProcMeshSection(1),Patch.PoolStart,AboveLip,BelowLip)) return false;
                Floor.Add(Mesh);
            }
            Info=FString::Printf(TEXT("Preparing the landscape   ·   %d of %d sections"),Floor.Num(),Shape.Patches.Num());
            Account();
            return true;
        }
        if (!CheckedApproach)
        {
            CheckedApproach=true;
            if (Shape.Jet.Active)
            {
                if (!AboveLip || !BelowLip) return false;
                UE_LOG(LogTemp,Display,TEXT("PROVINCE_BRINK upper=%d lower=%d"),AboveLip,BelowLip);
            }
            Contact={Layout.Signature(),Ground.Digest(),Shape.Grove.Fingerprint*1099511628211ull+Shape.UpperGrove.Fingerprint,Forest::StaticWater};
            HasFalls=FContact{Shape,Floor,Ground,Contact,Bed}.Approach(Layout);
            if (Valley && (!HasFalls || !Shape.Jet.Active || !Shape.UpperGrove.Owners)) return false;
            if (!Valley && (HasFalls || Shape.Jet.Active) && !FParse::Param(FCommandLine::Get(),TEXT("NoProvinceFoam")))
            {
                const bool Rendered=Foam.Prepare(Shape,Ground);
                if (Shape.Jet.Active && !Rendered) return false;
                if (Foam.Rebound.Enabled() && !Foam.Jet.IndexPool(Floor,Anchor,Pool.Get(),unsigned(Ground.Seed())))
                {
                    // Keep the verified split waterfall on an unusual pool.
                    // The new mist needs a complete receiving surface.
                    Foam.Rebound.Columns.Reset();
                    Foam.Jet.PoolFaces.Reset();
                }
            }
            Info=TEXT("Preparing the forest");
            Account();
            return true;
        }
        if (!StartTrees.Done || (HasFalls && !BankTrees.Done))
        {
            if (!StartTrees.Done)
            {
                if (!Shape.Grove.Install(*Camera,Island,Anchor,StartTrees,Until)) return false;
            }
            else if (!Shape.UpperGrove.Install(*Camera,Island,Anchor,BankTrees,Until)) return false;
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
            const bool Shown=Lower[Index].Install(*Camera,Island,Anchor,Map,*Grove.Lower,Grove.Fingerprint,[&]{
                auto* G=Run.GrassHost.Get();
                if (!G || G->GetOwner()!=Camera || !G->IsRegistered() || !Run.Done ||
                    G->GetInstanceCount()!=Grove.Field.Num() || G->GetStaticMesh()!=Island.Grass.Get() ||
                    !G->GetComponentTransform().Equals(FTransform(Anchor),.001)) return false;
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
        if (Valley)
        {
            // The mode owns the first possession. No survey camera or visitor.
            Ready=StartTrees.Done && BankTrees.Done && Bed.Complete();
            Account();
            return Ready;
        }
        if (!Stand(Ground,Shape,{P.X,P.Y},true)) return false;
        Look=FRotator(-9.,FMath::RadiansToDegrees(FMath::Atan2(Layout.Main[5].Y-P.Y,Layout.Main[5].X-P.X)),0.);
        if (Requested)
        {
            auto& Pinned=Requested.GetValue();
            if (!MatchesPlace(Pinned,Ground,Shape,false) || !CheckPositions(Pinned,Ground,Shape)) return false;
            HomeFeet=Pinned.Home.Feet;
            HomeLook=Pinned.Home.Look;
            AtFalls=Pinned.Site>0;
            BankFeet=Pinned.Bank.Feet;
            BankLook=Pinned.Bank.Look;
            BySpruce=Pinned.Site==2;
            Look=Pinned.Here.Look;
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_RESTORE site=%u tree=%llu feet=%.4f,%.4f,%.4f pitch=%.5f yaw=%.5f"),
                unsigned(Pinned.Site),Pinned.Spruce,Feet.X,Feet.Y,Feet.Z,Look.Pitch,Look.Yaw);
        }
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
              FVector2D Travel,FVector2D Turn,FVector2D Drag,float Seconds,bool High,bool Jump,bool Tree,FString& Info)
    {
        if (!Source.IsValid() || !Player.IsValid() || !Eye.IsValid() || (!Visitor.Active && Player->GetViewTarget()!=Eye.Get()) ||
            Floor.Num()!=Shape.Patches.Num() || !Bed.Complete()) return false;
        // Slate can paint the viewport twice for an in-game screenshot.
        // Only one simulation advance belongs to a game frame.
        if (LastMove==GFrameCounter && !Jump && !Tree && High==Raised) return true;
        LastMove=GFrameCounter;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (!Visitor.Active && FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")) && (++Frames%24==0 || Raised!=High))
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
        if (Visitor.Active && (Jump || Tree || High)) return false;
        if (Jump) SwapSite(Ground,Shape);
        else if (Tree && !SpruceView(Ground,Shape))
        {
            Raised=High;
            View();
            Info=AtFalls ? TEXT("No clear spruce view here") : TEXT("Visit the river first with F or X");
            return true;
        }
        Raised=High;
        // In a deterministic replay Slate supplies wall time even though
        // the game and camera advance with the fixed simulation step.
        const double Dt=FMath::Clamp(FApp::UseFixedTimeStep() ? FApp::GetDeltaTime() : double(Seconds),0.,.10);
        Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Turn.X*Dt*84.+Drag.X*.16);
        Look.Pitch=FMath::Clamp(Look.Pitch+Turn.Y*Dt*64.-Drag.Y*.16,-72.,78.);
        if (Visitor.Active) return OnFoot(Ground,Shape,Travel,Dt,Info);
        bool Blocked=false;
        if (!Travel.IsNearlyZero())
        {
            const auto Step=(Travel.GetSafeNormal()*Dt*3.6).GetRotated(Look.Yaw);
            const int32 Count=FMath::Max(1,FMath::CeilToInt(Step.Size()/.12));
            for (int32 I=0;I<Count;++I)
                if (!Stand(Ground,Shape,FVector2D(Feet)*.01+Step/Count,false)) {Blocked=true;break;}
        }
        View();
        DrawWater(Dt);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Roar.Update(*Player.Get(),*Source.Get(),*Eye.Get(),Foam,Origin(),AtFalls,false,BySpruce,float(Dt));
        if (LipAudit.Tick && AtFalls && !BySpruce && !Raised && Player->PlayerCameraManager)
            LipAudit.Sample(Player->PlayerCameraManager->GetCameraCacheView(),Origin(),Foam,Floor,Scarp.Get());
#endif
        Info=FString::Printf(TEXT("%s   ·   %.0f m elevation   ·   %.0f m walked%s%s"),
            High ? TEXT("Above the valley") : TEXT("Terrain survey"),Feet.Z*.01,Distance,
            Blocked ? TEXT("   ·   Walk limit reached") : TEXT(""),
            HasFalls ? (AtFalls ? TEXT("   ·   F / X   Return to grove") : TEXT("   ·   F / X   Survey falls")) : TEXT(""));
        if (BySpruce)
            Info=FString::Printf(TEXT("Riverbank spruce   ·   %u branches shaped by the opening   ·   T / LB   Back to falls   ·   F / X   Grove"),
                Shape.UpperGrove.Portrait.Arms);
        else if (AtFalls && BankTrees.Spruce.IsValid()) Info+=TEXT("   ·   T / LB   Riverbank spruce");
        return true;
    }
};
}
