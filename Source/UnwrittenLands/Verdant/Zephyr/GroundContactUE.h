#pragma once
#include "GroundContact.h"
#include "GroundTwigGeometry.h"
#include "GroundContactWitness.h"
#include "../../WildwoodStudio/StudioVegetationMotionLaw.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
namespace Verdant::Zephyr
{
// A transient movable mesh borrows the exact artwork and material from one
// nonblocking floor instance. The source is hidden until the motion settles.
struct FGroundContact
{
    struct Entry
    {
        TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Group;
        TWeakObjectPtr<UStaticMeshComponent> Proxy;
        int32 Index=INDEX_NONE;
        FTransform Start,End;
        GroundContact::Motion Motion;
        double Age{};
        TWeakObjectPtr<UProceduralMeshComponent> Left,Right;
        bool Broken() const {return Left.IsValid() && Right.IsValid();}
        bool Rooted{},Petal{},Dense{};
        FVector Heel=FVector::ZeroVector,LeanAxis=FVector::RightVector;
        double PeakHeelError{},PeakBend{},ReverseBend{};
        WildwoodStudio::VegetationMotion::Contact RootImpulse{};
        WildwoodStudio::VegetationMotion::V2 RootWorldM{};
    };
    TArray<Entry> Active,Resting;
    static constexpr int MaxResting=4;
    unsigned Serial{};
    bool Audit{},Studio{},RootRecoveryStudy{};
    // Optional private Hanami consumer of the same sole/pool. No second tick.
    using PetalGroup=UHierarchicalInstancedStaticMeshComponent;
    TFunction<bool(PetalGroup*,int32)> PetalCanMove;
    TFunction<void(PetalGroup*,int32)> PetalSettled;
    TFunction<void(PetalGroup*,int32)> DenseSettled;
    using PetalSeatQuery=TFunction<bool(PetalGroup*,int32,const FVector&,FTransform&)>;

    void Finish(Entry& E,bool Settle)
    {
        if (auto* G=E.Group.Get()){
            const auto& Expected=Settle?E.End:E.Start;
            const bool Updated=G->UpdateInstanceTransform(E.Index,Expected,true,true,true);
            if(E.Petal&&Settle&&Updated&&PetalSettled){
                FTransform Actual;if(G->GetInstanceTransform(E.Index,Actual,true)&&Actual.Equals(Expected,.02))PetalSettled(G,E.Index);
            }
            if(E.Dense&&Settle&&Updated&&DenseSettled){FTransform Actual;if(G->GetInstanceTransform(E.Index,Actual,true)&&Actual.Equals(Expected,.02))DenseSettled(G,E.Index);}
            if(Studio&&Audit){
                FTransform Actual;const bool Read=Updated&&G->GetInstanceTransform(E.Index,Actual,true)&&Actual.Equals(Expected,.02);
                UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_RESTORE index=%d settled=%d actual=%d rooted=%d"),E.Index,int32(Settle),int32(Read),int32(E.Rooted));
            }
        }
        if (auto* P=E.Proxy.Get()) P->DestroyComponent();
        if (auto* P=E.Left.Get()) P->DestroyComponent();
        if (auto* P=E.Right.Get()) P->DestroyComponent();
    }
    void Release()
    {
        for (auto& E:Active) Finish(E,false);
        for (auto& E:Resting) Finish(E,true);
        Resting.Reset();
        Active.Reset();
    }
    // Streaming owner retires these exact groups after canceling live
    // proxies; do not retain a weak source while its instance IDs disappear.
    void ReleaseGroups(const TArray<UHierarchicalInstancedStaticMeshComponent*>& Groups)
    {
        for(int I=Active.Num()-1;I>=0;--I)if(Groups.Contains(Active[I].Group.Get())){Finish(Active[I],false);Active.RemoveAtSwap(I);}
        for(int I=Resting.Num()-1;I>=0;--I)if(Groups.Contains(Resting[I].Group.Get())){Finish(Resting[I],false);Resting.RemoveAtSwap(I);}
    }
    template<size_t N,size_t M>
    static UProceduralMeshComponent* Piece(AIsland& Island,UMaterialInterface* Mat,
        const TwigGeometry::Vertex (&Data)[N],const int (&Faces)[M],const FTransform& Pose)
    {
        auto* P=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
        if (!P) return nullptr;
        TArray<FVector> V,Normals; TArray<FVector2D> UV;
        TArray<FColor> Colors; TArray<int32> Triangles;
        V.Reserve(N); Normals.Reserve(N); UV.Reserve(N); Colors.Reserve(N);
        for (const auto& D:Data)
        {
            V.Emplace(D.X,D.Y,D.Z); Normals.Emplace(D.NX,D.NY,D.NZ);
            UV.Emplace(D.U,D.V); Colors.Add(FLinearColor(D.R,D.G,D.B,D.A).ToFColor(false));
        }
        for (int I:Faces) Triangles.Add(I);
        P->SetMobility(EComponentMobility::Movable);
        P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        P->SetCanEverAffectNavigation(false);
        P->SetCastShadow(false);
        P->SetMaterial(0,Mat);
        P->CreateMeshSection(0,V,Triangles,Normals,UV,Colors,{},false);
        P->SetWorldTransform(Pose);
        P->RegisterComponent();
        return P;
    }
    static bool Split(AIsland& Island,Entry& E,unsigned Code,const FVector& Point)
    {
        // Never fracture a substitute scan or an edited mesh. The source
        // triangle count and dimensions gate the exact stock author's geometry.
        const auto* Group=E.Group.Get();
        auto* Mesh=Group ? Group->GetStaticMesh().Get() : nullptr;
        if (!Mesh || !Group->GetMaterial(0) || (Code!=407 && Code!=408)) return false;
        const bool Small=Code==407;
        const TCHAR* Path=Small ? TEXT("/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_ForkedTwig.SM_Litter_ForkedTwig") :
            TEXT("/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_StormStick.SM_Litter_StormStick");
        if (Mesh->GetPathName()!=Path || Mesh->GetNumLODs()<1 || unsigned(Mesh->GetNumTriangles(0))!=
            (Small ? TwigGeometry::ForkedTwigSourceTriangles : TwigGeometry::StormStickSourceTriangles)) return false;
        const auto* Extent=Small ? TwigGeometry::ForkedTwigExtent : TwigGeometry::StormStickExtent;
        if (!Mesh->GetBoundingBox().GetSize().Equals(FVector(Extent[0],Extent[1],Extent[2]),.6)) return false;
        const FVector Sole=E.Start.InverseTransformPosition(Point);
        if (FMath::Abs(Sole.X+(Small ? 8.305:12.265))>15. || FMath::Abs(Sole.Y)>11.) return false;
        auto* Mat=Group->GetMaterial(0);
        if (Small)
        {
            E.Left=Piece(Island,Mat,TwigGeometry::ForkedTwigLeft,TwigGeometry::ForkedTwigLeftIndices,E.Start);
            E.Right=Piece(Island,Mat,TwigGeometry::ForkedTwigRight,TwigGeometry::ForkedTwigRightIndices,E.Start);
        }
        else
        {
            E.Left=Piece(Island,Mat,TwigGeometry::StormStickLeft,TwigGeometry::StormStickLeftIndices,E.Start);
            E.Right=Piece(Island,Mat,TwigGeometry::StormStickRight,TwigGeometry::StormStickRightIndices,E.Start);
        }
        if (E.Broken()) return true;
        if (auto* P=E.Left.Get()) P->DestroyComponent();
        if (auto* P=E.Right.Get()) P->DestroyComponent();
        E.Left.Reset(); E.Right.Reset();
        return false;
    }
    void Tick(double Dt,const FVector& Eye)
    {
        for (int I=Resting.Num()-1;I>=0;--I)
            if (!Resting[I].Broken() || !Resting[I].Group.IsValid() ||
                FVector::DistSquared(Resting[I].End.GetLocation(),Eye)>800.*800.)
            {
                Finish(Resting[I],true); Resting.RemoveAtSwap(I);
            }
        for (int I=Active.Num()-1;I>=0;--I)
        {
            auto& E=Active[I];
            auto* P=E.Proxy.Get();
            if ((!P && !E.Broken()) || !E.Group.IsValid() || Dt>.25)
            {
                Finish(E,false); Active.RemoveAtSwap(I); continue;
            }
            E.Age+=Dt;
            const double T=FMath::Min(1.,E.Age/E.Motion.Duration);
            auto Position=FMath::Lerp(E.Start.GetLocation(),E.End.GetLocation(),GroundContact::Ease(T));
            Position.Z+=E.Motion.Height*GroundContact::Arc(T);
            const auto Q=FQuat::Slerp(E.Start.GetRotation(),E.End.GetRotation(),GroundContact::Ease(T))*
                FQuat(FVector::RightVector,.7*GroundContact::Arc(T)*E.Motion.Turn);
            if (E.Rooted)
            {
                const double Angle=E.Motion.Turn*(E.RootImpulse.Id?WildwoodStudio::VegetationMotion::RootRecoveryVisual(E.RootImpulse,E.RootWorldM,E.Age):GroundContact::Bend(T));
                const auto Bend=FQuat(E.LeanAxis,Angle)*E.Start.GetRotation();
                FTransform Flex(Bend,E.Start.GetLocation(),E.Start.GetScale3D());
                Flex.AddToTranslation(E.Start.TransformPosition(E.Heel)-Flex.TransformPosition(E.Heel));
                P->SetWorldTransform(Flex);
                E.PeakHeelError=FMath::Max(E.PeakHeelError,FVector::Dist(P->GetComponentTransform().TransformPosition(E.Heel),E.Start.TransformPosition(E.Heel)));
                E.PeakBend=FMath::Max(E.PeakBend,Angle); E.ReverseBend=FMath::Min(E.ReverseBend,Angle);
                if(E.RootImpulse.Id&&Audit&&T>=1.)UE_LOG(LogTemp,Display,TEXT("STUDIO_ROOT_DAMPED_RECOVERY index=%d actual_heel_error_cm=%.8f positive_rad=%.6f reverse_rad=%.6f end_rad=%.6f actual_proxy=1 optical_pending=1"),E.Index,E.PeakHeelError,E.PeakBend,E.ReverseBend,Angle);
                if (Audit && T>=1.) UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_ROOT_RECOVER index=%d heel_error_cm=%.8f peak_bend_rad=%.6f end_bend_rad=%.6f"),E.Index,E.PeakHeelError,E.PeakBend,Angle);
            }
            else if (E.Broken())
            {
                // Short opposite kicks open the real cut. Both halves move
                // within the one source entry, settle without collision.
                const double Spread=GroundContact::Ease(T);
                const FVector Axis=Q.GetAxisX();
                const double Gap=2.2*Spread;
                E.Left->SetWorldLocationAndRotation(Position-Axis*Gap,
                    FQuat(FVector::UpVector,-.10*Spread)*Q);
                E.Right->SetWorldLocationAndRotation(Position+Axis*Gap,
                    FQuat(FVector::UpVector,.14*Spread)*Q);
            }
            else P->SetWorldLocationAndRotation(Position,Q);
            if (T>=1.)
            {
                if(Studio&&Audit){
                    const double DeltaActual=E.Broken()?FVector::Dist(E.Left->GetComponentLocation(),E.Right->GetComponentLocation()):FVector::Dist(P->GetComponentLocation(),E.Start.GetLocation());
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_SETTLE index=%d rooted=%d broken=%d actual_delta_or_gap_cm=%.6f"),E.Index,int32(E.Rooted),int32(E.Broken()),DeltaActual);
                }
                if (Audit) UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_SETTLE index=%d displacement=%.3f broken=%d active=%d resting=%d"),E.Index,FVector::Dist(E.Start.GetLocation(),E.End.GetLocation()),int(E.Broken()),Active.Num(),Resting.Num());
                if (E.Broken() && Resting.Num()<MaxResting) Resting.Add(MoveTemp(E));
                else Finish(E,true);
                Active.RemoveAtSwap(I);
            }
        }
    }
    unsigned Plant(AIsland& Island,const FVector& Point,const FVector& Heading,double Speed,double Landing,
                    double Wet,double Rain,double Depth,double Time,
                    const TArray<UHierarchicalInstancedStaticMeshComponent*>* CandidateGroups=nullptr,bool StudioAudit=false,double LooseDamp=-1.,const PetalSeatQuery* PetalSeat=nullptr,const PetalSeatQuery* DenseSeat=nullptr)
    {
        if (Active.Num()>=GroundContact::MaxMoving || Depth>0. || (Speed<65. && Landing<140.) || Island.GetNetMode()!=NM_Standalone) {
            if(RootRecoveryStudy&&StudioAudit)UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_CONTACT_OPPORTUNITY blocked=1 active=%d speed=%.3f landing=%.3f depth=%.6f"),Active.Num(),Speed,Landing,Depth);
            return 0;
        }
        Studio=CandidateGroups!=nullptr;Audit=StudioAudit||Witness::Enabled(Island.GetWorld());
        TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Groups;
        if(CandidateGroups)Groups.Append(*CandidateGroups);else Island.GetComponents(Groups);
        struct Choice {UHierarchicalInstancedStaticMeshComponent* G; int32 Index; unsigned Code; FTransform Pose; double D2; bool Rooted,Petal,Dense; FVector Heel;};
        TArray<Choice,TInlineAllocator<2>> Best;
        // Census only: never promote a distant/nonphysical target or change
        // the existing nearest-two policy to force a role into the witness.
        unsigned Eligible[4]={},Admitted[4]={},WetPetalGroups=0;
        const auto Classify=[](bool Rooted,bool Petal,unsigned Code){return Rooted?0u:Petal?1u:(Code==407||Code==408)?2u:3u;};
        for (auto* G:Groups)
        {
            if (!G || !G->IsRegistered() || !G->IsVisible() || G->bHiddenInGame || !G->GetStaticMesh() || G->IsQueryCollisionEnabled() || G->IsAsyncBuilding()) continue;
            const bool Rooted=G->ComponentHasTag(TEXT("GroundContactRooted"));
            const bool Petal=G->ComponentHasTag(TEXT("GroundContactPetal"));
            const bool Dense=G->ComponentHasTag(TEXT("GroundContactDenseLitter"));
            if(Dense&&(!Studio||Rooted||Petal||!DenseSeat||!DenseSettled))continue;
            if(Petal&&(!Studio||Rooted||!PetalSeat||!PetalCanMove||!PetalSettled))continue;
            if(Petal&&GroundContact::PetalPlan(Speed,Landing,LooseDamp>=0.?LooseDamp:Wet,Rain,Depth,.5).Duration<=0.){if(RootRecoveryStudy)++WetPetalGroups;continue;}
            if (!Rooted&&!Petal&&!G->ComponentHasTag(TEXT("GroundContactLitter"))) continue;
            unsigned Code=Rooted ? 503u : 0u;
            for (const FName Tag:G->ComponentTags)
            {
                const FString Name=Tag.ToString();
                if (Name.StartsWith(TEXT("GroundContactCode"))) Code=FCString::Atoi(*Name.RightChop(17));
            }
            if (!Rooted&&!Petal&&(Code<401||Code>410))continue;
            const FBox Box=G->GetStaticMesh()->GetBoundingBox();
            if (!Box.IsValid) continue;
            const FVector Heel=(Rooted||Petal)?FVector(0.,0.,Box.Min.Z):FVector::ZeroVector;
            const FVector ContactHeel=Rooted?FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z):Heel;
            const auto Indices=G->GetInstancesOverlappingSphere(Point,Rooted?75.:(Petal?20.:27.),true);
            for (const int32 Index:Indices)
            {
                if (Active.ContainsByPredicate([&](const Entry& E){return E.Group.Get()==G && E.Index==Index;}) ||
                    Resting.ContainsByPredicate([&](const Entry& E){return E.Group.Get()==G && E.Index==Index;})) continue;
                if(Petal&&!PetalCanMove(G,Index))continue;
                FTransform T;
                if (!G->GetInstanceTransform(Index,T,true) || T.GetScale3D().IsNearlyZero()) continue;
                const FVector D=T.TransformPosition(ContactHeel)-Point;
                const double Radius=Rooted?53.:(Petal?20.:27.);
                if (FMath::Abs(D.Z)>(Rooted ? 22.:13.) || D.SizeSquared2D()>Radius*Radius) continue;
                if(RootRecoveryStudy)++Eligible[Classify(Rooted,Petal,Code)];
                const double D2=D.SizeSquared()+(Rooted ? 64.:0.);
                if (Best.Num()<GroundContact::MaxPerPlant) Best.Add({G,Index,Code,T,D2,Rooted,Petal,Dense,ContactHeel});
                else if (D2>Best.Last().D2) continue;
                else Best.Last()={G,Index,Code,T,D2,Rooted,Petal,Dense,ContactHeel};
                Best.Sort([](const Choice& A,const Choice& B){return A.D2<B.D2;});
            }
        }
        unsigned Snaps=0;
        for (const auto& C:Best)
        {
            if (Active.Num()>=GroundContact::MaxMoving) break;
            const unsigned Key=Coast::Scramble(Island.Digest^unsigned(C.Index)^C.Code^(++Serial*0x91e10da5u));
            // Optional separate exposed litter dampness; legacy callers and
            // rooted plant bending retain exactly their existing wet input.
            const double EffectiveWet=!C.Rooted&&LooseDamp>=0.?LooseDamp:Wet;
            const auto Motion=C.Rooted ? GroundContact::RootedPlan(Speed,Landing,Wet,Rain,Depth) :
                (C.Petal?GroundContact::PetalPlan(Speed,Landing,EffectiveWet,Rain,Depth,double(Key>>8)/16777216.):
                GroundContact::Plan(C.Code,Speed,Landing,EffectiveWet,Rain,Depth,double(Key>>8)/16777216.));
            if (!(Motion.Duration>0.)) continue;
            auto Direction=(C.Pose.TransformPosition(C.Heel)-Point).GetSafeNormal2D()+Heading*.55;
            if (Direction.IsNearlyZero()) Direction=FVector::ForwardVector;
            FTransform End=C.Pose;
            if(C.Petal)
            {
                const FVector Target=C.Pose.TransformPosition(C.Heel)+Direction.GetSafeNormal2D()*Motion.Distance;
                End.SetRotation(FQuat(FVector::UpVector,Motion.Turn)*End.GetRotation());
                if(!PetalSeat||!(*PetalSeat)(C.G,C.Index,Target,End))continue;
            }
            else if(C.Dense)
            {
                const FVector Target=C.Pose.GetLocation()+Direction.GetSafeNormal2D()*Motion.Distance;
                End.SetRotation(FQuat(FVector::UpVector,Motion.Turn)*End.GetRotation());
                if(!DenseSeat||!(*DenseSeat)(C.G,C.Index,Target,End))continue;
            }
            else if (!C.Rooted)
            {
            const FVector Target=C.Pose.GetLocation()+Direction.GetSafeNormal2D()*Motion.Distance;
            double Floor=0.; FVector Normal; FCoastalWater Water{};
            if (!Island.SampleGround(Target,Floor,Time,&Water,nullptr,&Normal)) continue;
            double OldFloor=0.;
            if (!Island.SampleGround(C.Pose.GetLocation(),OldFloor,Time,nullptr,nullptr,nullptr)) continue;
            const FVector LocalTarget=Island.GetActorTransform().InverseTransformPosition(Target);
            const double WorldFloor=Island.GetActorTransform().TransformPosition(FVector(LocalTarget.X,LocalTarget.Y,Floor)).Z;
            if (Water.Valid && Water.SurfaceZ>WorldFloor) continue;
            if (FMath::Abs(Floor-OldFloor)>8. || Normal.Z<.65) continue;
            End.SetLocation(FVector(Target.X,Target.Y,C.Pose.GetLocation().Z+Floor-OldFloor));
            End.SetRotation(FQuat(Normal,Motion.Turn)*C.Pose.GetRotation());
            }
            Entry Move;
            Move.Group=C.G; Move.Index=C.Index; Move.Start=C.Pose; Move.End=End; Move.Motion=Motion;
            Move.Rooted=C.Rooted;Move.Petal=C.Petal;Move.Dense=C.Dense;Move.Heel=C.Heel;
            if(RootRecoveryStudy&&Studio&&C.Rooted){
                const FVector Unit=Direction.GetSafeNormal2D(),Root=C.Pose.TransformPosition(C.Heel);
                Move.RootImpulse={{Point.X*.01,Point.Y*.01},{Unit.X,Unit.Y},Time,.53,1.,uint64(Serial)};
                Move.RootWorldM={Root.X*.01,Root.Y*.01};
                Move.Motion.Duration=WildwoodStudio::VegetationMotion::RootRecoveryDurationS;
            }
            Move.LeanAxis=FVector::CrossProduct(FVector::UpVector,Direction.GetSafeNormal2D()).GetSafeNormal();
            int InFlight=0;
            for (const auto& E:Active) InFlight+=int(E.Broken());
            const bool Broken=Motion.Brittle && Resting.Num()+InFlight<MaxResting && Split(Island,Move,C.Code,Point);
            auto* Proxy=Broken ? nullptr : NewObject<UStaticMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
            if (!Broken && !Proxy) continue;
            Move.Proxy=Proxy;
            if (Proxy)
            {
            Proxy->SetMobility(EComponentMobility::Movable);
            Proxy->SetStaticMesh(C.G->GetStaticMesh());
            for (int M=0;M<C.G->GetNumMaterials();++M) Proxy->SetMaterial(M,C.G->GetMaterial(M));
            Proxy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if(C.Petal||C.Dense)Proxy->SetGenerateOverlapEvents(false);
            Proxy->SetCanEverAffectNavigation(false);
            Proxy->SetCastShadow(C.G->CastShadow);
            Proxy->SetEvaluateWorldPositionOffset(C.Rooted);
            // Transfer the exact living material root/height inputs before
            // registration. Otherwise the temporary contact proxy loses its
            // shader animation while touched and snaps back on restoration.
            if(C.Rooted){
                const auto& Data=C.G->GetCustomPrimitiveData().Data;
                if(Data.IsValidIndex(23)&&Data[21]>1.f){
                    for(int32 Slot=20;Slot<=23;++Slot)Proxy->SetCustomPrimitiveDataFloat(Slot,Data[Slot]);
                    Proxy->SetWorldPositionOffsetDisableDistance(0);
                    const auto& Copied=Proxy->GetCustomPrimitiveData().Data;
                    if(!Copied.IsValidIndex(23)||Copied[20]!=Data[20]||Copied[21]!=Data[21]||Copied[22]!=Data[22]||Copied[23]!=Data[23]){Finish(Move,false);continue;}
                    if(Audit)UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_ROOT_WIND index=%d root_inputs_preserved=1"),C.Index);
                }
            }
            Proxy->SetWorldTransform(C.Pose);
            Proxy->RegisterComponent();
            if((C.Petal||C.Dense)&&(!Proxy->IsRegistered()||Proxy->IsQueryCollisionEnabled()||Proxy->GetGenerateOverlapEvents()||Proxy->CanEverAffectNavigation())){Finish(Move,false);continue;}
            }
            FTransform Hidden=C.Pose; Hidden.SetScale3D(FVector::ZeroVector);
            if (!C.G->UpdateInstanceTransform(C.Index,Hidden,true,true,true)) {Finish(Move,false); continue;}
            Active.Add(MoveTemp(Move));
            if(RootRecoveryStudy)++Admitted[Classify(C.Rooted,C.Petal,C.Code)];
            Snaps+=unsigned(Broken);
            if(C.Dense)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DENSE_LITTER_SOLE group_id=%u index=%d code=%u native_support=1 shared_contact_pool=1 optical_motion=0"),C.G->GetUniqueID(),C.Index,C.Code);
            if(C.Petal)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_SOLE_ADMITTED group_id=%u index=%d distance_cm=%.6f lift_cm=%.6f wet=%.6f rain=%.6f native_support=1 shared_contact_pool=1 optical_motion=0"),C.G->GetUniqueID(),C.Index,Motion.Distance,Motion.Height,EffectiveWet,Rain);
            if(Audit&&C.Rooted&&Proxy&&Proxy->IsRegistered()&&FParse::Param(FCommandLine::Get(),TEXT("StudioGroundAccentPositions"))&&
               C.G->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/Foundry/StudioGroundArtCC0/")))
            {
                const auto& From=C.G->GetCustomPrimitiveData().Data;const auto& To=Proxy->GetCustomPrimitiveData().Data;
                const bool Inputs=From.IsValidIndex(23)&&To.IsValidIndex(23)&&From[20]==To[20]&&From[21]==To[21]&&From[22]==To[22]&&From[23]==To[23];
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_ACCENT_CONTACT group_id=%u index=%d source=%s sole_cm=%.4f,%.4f,%.4f rooted=1 proxy=1 root_inputs=%d optical_motion=0"),
                    C.G->GetUniqueID(),C.Index,*C.G->GetStaticMesh()->GetPathName(),Point.X,Point.Y,Point.Z,int32(Inputs));
            }
            if (Audit) UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_MOVE index=%d code=%u mesh=%s speed=%.3f landing=%.3f wet=%.3f rain=%.3f distance=%.3f lift=%.3f broken=%d pieces=%d active=%d resting=%d rooted=%d"),C.Index,C.Code,*C.G->GetStaticMesh()->GetPathName(),Speed,Landing,EffectiveWet,Rain,Motion.Distance,Motion.Height,int(Broken),Broken?2:1,Active.Num(),Resting.Num(),int(C.Rooted));
        }
        if(RootRecoveryStudy&&StudioAudit)UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_CONTACT_OPPORTUNITY blocked=0 rooted=%u petal=%u twig=%u other=%u admitted_rooted=%u admitted_petal=%u admitted_twig=%u admitted_other=%u wet_or_load_petal_groups=%u active=%d existing_pool=1 nearest_two=1 visual_pending=1"),Eligible[0],Eligible[1],Eligible[2],Eligible[3],Admitted[0],Admitted[1],Admitted[2],Admitted[3],WetPetalGroups,Active.Num());
        return Snaps;
    }
};
}
