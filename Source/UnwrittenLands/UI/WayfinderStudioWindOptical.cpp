#include "WayfinderHUD.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WayfinderMenu.h"
#include "../WildwoodStudio/StudioRoute.h"
#include "../WildwoodStudio/StudioCaptureReadiness.h"
#include "../Verdant/LanternPalette.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Animation/TransformProviderData.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/StaticMesh.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
constexpr int32 FrameCount=4;
const TArray<FString>& WindRoster(FString& Name)
{
    static const FString Requested=[](){FString V;FParse::Value(FCommandLine::Get(),TEXT("StudioWindRoster="),V);return V.IsEmpty()?FString(TEXT("reference")):V;}();
    static const TArray<FString> Reference={TEXT("Tree_Norway_Spruce_01_A"),TEXT("Tree_European_Aspen_01_B"),TEXT("Tree_European_Aspen_01_D")};
    static const TArray<FString> Aspen={TEXT("Tree_European_Aspen_01_A"),TEXT("Tree_European_Aspen_01_B"),TEXT("Tree_European_Aspen_01_C"),TEXT("Tree_European_Aspen_01_D")};
    static const TArray<FString> Spruce={TEXT("Tree_Norway_Spruce_01_A"),TEXT("Tree_Norway_Spruce_01_B"),TEXT("Tree_Norway_Spruce_01_C"),TEXT("Tree_Norway_Spruce_01_D")};
    static const TArray<FString> Invalid;
    Name=Requested;
    if(Name==TEXT("reference"))return Reference;
    if(Name==TEXT("aspen_all"))return Aspen;
    if(Name==TEXT("spruce_all"))return Spruce;
    return Invalid;
}
const TCHAR* Phases[]={TEXT("Calm"),TEXT("Gust"),TEXT("Recovery")};
struct FWindSpecimen
{
    TWeakObjectPtr<UInstancedSkinnedMeshComponent> Group;
    int32 Index=INDEX_NONE;
    FTransform Pose;FBox Bounds{ForceInit};
    FVector Root=FVector::ZeroVector,Eye=FVector::ZeroVector,Seat=FVector::ZeroVector;
    FRotator Aim=FRotator::ZeroRotator;
    FString Asset;int32 Blocked=7;FIntPoint OwnedTile=FIntPoint(0,0);bool FarLayer=false;
    double Rank=1.e30;
};
struct FVisualBox{const UPrimitiveComponent* Group;int32 Index;FBox Bounds;};
bool Live(const UPrimitiveComponent* C)
{return IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->ComponentHasTag(TEXT("WildwoodStudioArt"));}
bool SourcePose(const FWindSpecimen& S,FTransform& P)
{
    const auto* C=S.Group.Get();const auto* Mesh=C?C->GetSkinnedAsset():nullptr;const auto* Provider=C?C->GetTransformProvider():nullptr;
    return Live(C)&&Mesh&&Mesh->GetPathName()==S.Asset&&Provider&&Provider->IsGpuOnly()&&
        Provider->GetClass()->GetPathName()==TEXT("/Script/DynamicWind.DynamicWindData")&&
        S.Index>=0&&S.Index<C->GetInstanceCount()&&C->GetInstanceTransform(C->GetInstanceId(S.Index),P,true)&&P.Equals(S.Pose,.005);
}
FVector2D LocalM(const AIsland& Site,const FVector& World)
{const auto V=Site.GetActorTransform().InverseTransformPosition(World);return FVector2D(V.X*.01,V.Y*.01);}
int32 BlockedRays(AIsland& Site,ACharacter& Walker,const FWindSpecimen& S,const FVector& Eye,const FRotator& Aim,const TArray<FVisualBox>& Boxes)
{
    const FVector Axis=S.Pose.TransformVector(FVector(0,0,S.Bounds.GetSize().Z));
    const double Width=FMath::Max(S.Bounds.GetSize().X,S.Bounds.GetSize().Y)*S.Pose.GetScale3D().GetMax();
    const FVector Side=FRotationMatrix(Aim).GetUnitAxis(EAxis::Y)*Width*.28;
    int32 Blocked=0;const FVector Points[]={S.Root+Axis*.06,S.Root+Axis*.27,S.Root+Axis*.51,S.Root+Axis*.72-Side,S.Root+Axis*.72+Side,S.Root+Axis*.86-Side*.6,S.Root+Axis*.86+Side*.6};
    for(const FVector& Point:Points){
        bool Hit=false;FBox Segment(ForceInit);Segment+=Eye;Segment+=Point;
        for(const auto& B:Boxes){if(B.Group==S.Group.Get()&&B.Index==S.Index)continue;
                    if(B.Bounds.IsValid&&Segment.Intersect(B.Bounds)&&FMath::LineBoxIntersection(B.Bounds,Eye,Point,Point-Eye)){Hit=true;break;}}
        FCollisionQueryParams Q(SCENE_QUERY_STAT(StudioWindSight),true);Q.AddIgnoredActor(&Walker);FHitResult Physical;
        if(!Hit&&Site.GetWorld()->LineTraceSingleByChannel(Physical,Eye,Point,ECC_Visibility,Q)&&FVector::Dist(Physical.ImpactPoint,Point)>35.)Hit=true;
        Blocked+=Hit?1:0;
    }
    return Blocked;
}
bool Pick(AIsland& Site,ACharacter& Walker,const FString& SourceName,FWindSpecimen& Out)
{
    TArray<FWindSpecimen> Candidates;TArray<FVisualBox> Boxes;
    const FVector At=Walker.GetActorLocation();
    const auto AddBox=[&](const UPrimitiveComponent* C,int32 I,const FBox& Local,const FTransform& Pose){
        if(!Local.IsValid||!Pose.IsValid()||FVector::DistSquared2D(Pose.GetLocation(),At)>FMath::Square(16000.))return;
        Boxes.Add({C,I,Local.TransformBy(Pose)});
    };
    TInlineComponentArray<UInstancedSkinnedMeshComponent*> Trees(&Site);
    for(auto* Group:Trees){
        if(!Live(Group)||!Group->GetSkinnedAsset())continue;
        const auto* Mesh=Group->GetSkinnedAsset();const auto Bounds=Mesh->GetBounds().GetBox();
        for(int32 I=0;I<Group->GetInstanceCount();++I){
            FTransform Pose;if(!Group->GetInstanceTransform(Group->GetInstanceId(I),Pose,true))continue;AddBox(Group,I,Bounds,Pose);
            if(Mesh->GetName()!=SourceName||!Bounds.IsValid)continue;
            FWindSpecimen S;S.Group=Group;S.Index=I;S.Pose=Pose;S.Bounds=Bounds;S.Asset=Mesh->GetPathName();
            if(!Site.StudioNativeArtLayer(Group,S.OwnedTile,S.FarLayer))continue;
            S.Root=Pose.TransformPosition(FVector(0,0,Bounds.Min.Z));S.Rank=FVector::DistSquared2D(S.Root,At);
            if(S.Rank>FMath::Square(6500.)||FMath::Max(FMath::Abs(LocalM(Site,S.Root).X),FMath::Abs(LocalM(Site,S.Root).Y))<58.)continue;
            double Floor;FTransform Confirm;if(!SourcePose(S,Confirm)||!Site.FloorAt(S.Root,Floor)||FMath::Abs(Floor-S.Root.Z)>40.)continue;
            Candidates.Add(MoveTemp(S));
        }
    }
    TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Plants(&Site);
    for(auto* Group:Plants){if(!Live(Group)||!Group->GetStaticMesh())continue;const auto Bounds=Group->GetStaticMesh()->GetBoundingBox();
        for(int32 I=0;I<Group->GetInstanceCount();++I){FTransform P;if(Group->GetInstanceTransform(I,P,true))AddBox(Group,I,Bounds,P);}}
    Candidates.Sort([](const FWindSpecimen& A,const FWindSpecimen& B){return A.Rank<B.Rank;});
    const FVector Cross=FVector(-2,6,0).GetSafeNormal();
    for(int32 I=0;I<FMath::Min(24,Candidates.Num());++I){auto S=Candidates[I];
        const FVector Axis=S.Pose.TransformVector(FVector(0,0,S.Bounds.GetSize().Z));const double Height=Axis.Size();
        const double Width=FMath::Max(S.Bounds.GetSize().X,S.Bounds.GetSize().Y)*S.Pose.GetScale3D().GetMax();
        if(Height<100.||Width<30.)continue;
        for(const FVector& Direction:{Cross,-Cross,FVector(1,0,0),FVector(-1,0,0),FVector(0,1,0),FVector(0,-1,0)}){
            const FVector Eye=S.Root+Direction*FMath::Max(1.05*Height,.9*Width)+Axis*.47;
            double Ground;if(!Site.FloorAt(Eye,Ground)||Eye.Z<Ground+60.)continue;
            const FRotator Aim=(S.Root+Axis*.49-Eye).Rotation();
            const int32 Blocked=BlockedRays(Site,Walker,S,Eye,Aim,Boxes);
            if(Blocked>Out.Blocked||(Blocked==Out.Blocked&&S.Rank>=Out.Rank))continue;
            S.Eye=Eye;S.Aim=Aim;S.Blocked=Blocked;S.Seat=At;Out=S;
        }
        if(Out.Blocked==0)break;
    }
    return Out.Group.IsValid();
}
int32 Recheck(AIsland& Site,ACharacter& Walker,const FWindSpecimen& S)
{
    TArray<FVisualBox> Boxes;
    const auto Add=[&](const UPrimitiveComponent* C,int32 I,const FBox& Bounds,const FTransform& P){
        if(Bounds.IsValid&&P.IsValid()&&FVector::DistSquared2D(P.GetLocation(),Walker.GetActorLocation())<=FMath::Square(16000.))Boxes.Add({C,I,Bounds.TransformBy(P)});};
    TInlineComponentArray<UInstancedSkinnedMeshComponent*> Trees(&Site);
    for(auto* C:Trees)if(Live(C)&&C->GetSkinnedAsset())for(int32 I=0;I<C->GetInstanceCount();++I){FTransform P;if(C->GetInstanceTransform(C->GetInstanceId(I),P,true))Add(C,I,C->GetSkinnedAsset()->GetBounds().GetBox(),P);}
    TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Plants(&Site);
    for(auto* C:Plants)if(Live(C)&&C->GetStaticMesh())for(int32 I=0;I<C->GetInstanceCount();++I){FTransform P;if(C->GetInstanceTransform(I,P,true))Add(C,I,C->GetStaticMesh()->GetBoundingBox(),P);}
    return BlockedRays(Site,Walker,S,S.Eye,S.Aim,Boxes);
}
bool Rebind(AIsland& Site,FWindSpecimen& S)
{
    TInlineComponentArray<UInstancedSkinnedMeshComponent*> Trees(&Site);int32 Count=0;FWindSpecimen Found=S;
    for(auto* Group:Trees){if(!Live(Group)||!Group->GetSkinnedAsset()||Group->GetSkinnedAsset()->GetPathName()!=S.Asset)continue;
        for(int32 I=0;I<Group->GetInstanceCount();++I){FTransform P;if(!Group->GetInstanceTransform(Group->GetInstanceId(I),P,true)||!P.Equals(S.Pose,.005))continue;
            FIntPoint ActualTile;bool ActualFar=false;if(!Site.StudioNativeArtLayer(Group,ActualTile,ActualFar)||ActualTile!=S.OwnedTile||ActualFar!=S.FarLayer)continue;
            Found.Group=Group;Found.Index=I;++Count;}}
    FTransform P;if(Count!=1||!SourcePose(Found,P))return false;S=Found;return true;
}
}

bool AWayfinderHUD::StudioWindOpticalStep(float)
{
    // Coverage ticker already admits exact private D: profile and isolated
    // Studio world. No user-facing route or save is affected.
    static WildwoodStudio::FStudioCaptureReadiness CaptureReady;static TWeakObjectPtr<UWorld> RunWorld;static TWeakObjectPtr<ACameraActor> Fixed;
    static TArray<TWeakObjectPtr<AActor>> Hidden;static FWindSpecimen S;
    static FVector2D Prior=FVector2D::ZeroVector;static bool OwnWind=false;
    static int32 Species=0,Visit=0,Step=0,Phase=0,Sequence=0,SearchAttempt=0;
    static double Next=0.,Deadline=0.;static uint64 SettledFrame=0;
    const auto Now=FPlatformTime::Seconds();FString RosterName;const auto& Names=WindRoster(RosterName);
    if(!Session||!Session->IsReady()||!Session->PC.IsValid()){if(Now<ReviewAt+180.)return true;UE_LOG(LogTemp,Error,TEXT("STUDIO_WIND_OPTICAL_FAIL no actual player"));FPlatformMisc::RequestExitWithStatus(false,1);return false;}
    auto* PC=Session->PC.Get();auto* Walker=PC->GetCharacter();auto* Site=Session->Island();
    if(!Walker||!Site||!Site->StudioWorld||!Site->HasAuthority()||!WildwoodStudio::Visiting(GetWorld())||Menu)return false;
    if(!RunWorld.IsValid()){if(Names.IsEmpty()){UE_LOG(LogTemp,Error,TEXT("STUDIO_WIND_OPTICAL_FAIL invalid bounded roster"));FPlatformMisc::RequestExitWithStatus(false,1);return false;}RunWorld=GetWorld();Deadline=Now+180.;UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_ROSTER name=%s count=%d"),*RosterName,Names.Num());}
    if(RunWorld.Get()!=GetWorld())return false;
    const auto Restore=[&](){
        if(OwnWind){Site->ApplyLocalWindEdit([&]{Site->WindVelocity=Prior;});OwnWind=false;}
        if(auto* C=Fixed.Get()){PC->SetViewTarget(Walker);C->Destroy();Fixed.Reset();}
        for(const auto& A:Hidden)if(A.IsValid())PC->HiddenActors.Remove(TObjectPtr<AActor>(A.Get()));Hidden.Reset();
    };
    const auto Fail=[&](const TCHAR* Why){Restore();UE_LOG(LogTemp,Error,TEXT("STUDIO_WIND_OPTICAL_FAIL species=%d visit=%d step=%d reason=%s"),Species,Visit,Step,Why);FPlatformMisc::RequestExitWithStatus(false,1);return false;};
    const auto Wind=[&](const FVector2D& V){if(!OwnWind){Prior=Site->WindVelocity;OwnWind=true;}Site->ApplyLocalWindEdit([&]{Site->WindVelocity=V;});};
    const auto Camera=[&](){
        FActorSpawnParameters Params;Params.ObjectFlags=RF_Transient;auto* C=GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(),S.Eye,S.Aim,Params);
        if(!C||!C->GetCameraComponent())return false;Fixed=C;C->GetCameraComponent()->SetFieldOfView(75.f);
        TArray<AActor*> Own;Walker->GetAttachedActors(Own,true,true);Own.AddUnique(Walker);
        for(auto* A:Own){if(!IsValid(A))continue;const TObjectPtr<AActor> P(A);if(!PC->HiddenActors.Contains(P)){PC->HiddenActors.Add(P);Hidden.Add(A);}}
        PC->SetViewTarget(C);return true;
    };
    if(Now<Next||FScreenshotRequest::IsScreenshotRequested())return true;
    if(Now>Deadline)return Fail(TEXT("bounded source/camera/retirement admission timeout"));
    const auto Move=[&](FVector Pos){Walker->GetCharacterMovement()->StopMovementImmediately();return Walker->TeleportTo(Pos,Walker->GetActorRotation(),false,false);};
    if(Species>=Names.Num()){Restore();UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_OPTICAL_CAPTURE_COMPLETE species=%d visits=2 phases=3 frames_per_phase=4"),Names.Num());FPlatformMisc::RequestExit(false);return false;}
    if(Step==0){
        int32 Near=0,Canopy=0;if(!Walker->GetCharacterMovement()->IsMovingOnGround()||!Site->StudioCoverageResident(LocalM(*Site,Walker->GetActorLocation()),Near,Canopy))return true;
        if(!Pick(*Site,*Walker,Names[Species],S)){
            const FVector2D Stations[]={FVector2D(-170,-170),FVector2D(170,170),FVector2D(-170,170),FVector2D(170,-170),FVector2D(-190,0),FVector2D(190,0)};
            FVector Seat;bool Found=false;
            while(SearchAttempt<int32(UE_ARRAY_COUNT(Stations))&&!Found){const auto Station=Stations[SearchAttempt++];Found=Site->StudioCoverageSeat(Station,Walker,Seat);}
            if(!Found||!Move(Seat))return Fail(TEXT("actual qualified source specimen unavailable"));
            Next=Now+1.;Deadline=Now+180.;return true;
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_SPECIMEN species=%d visit=0 asset=%s root=%.3f,%.3f,%.3f group=%u index=%d blocked=%d checked=7 pose=%s tile=%d,%d canopy=%d"),Species,*S.Asset,S.Root.X,S.Root.Y,S.Root.Z,S.Group->GetUniqueID(),S.Index,S.Blocked,*S.Pose.ToHumanReadableString().Replace(TEXT("\n"),TEXT(" ")),S.OwnedTile.X,S.OwnedTile.Y,int32(S.FarLayer));
        if(!Camera())return Fail(TEXT("native fixed camera failed"));Wind(FVector2D::ZeroVector);Phase=Sequence=0;Step=1;Next=Now+3.;SettledFrame=GFrameCounter+120;Deadline=Now+180.;return true;
    }
    if(Step==1){
        if(GFrameCounter<SettledFrame)return true;
        FTransform Actual;if(!SourcePose(S,Actual))return Fail(TEXT("actual source pose or provider changed"));
        const auto* Cam=PC->PlayerCameraManager.Get();if(!Cam||PC->GetViewTarget()!=Fixed.Get())return Fail(TEXT("native fixed camera missing"));
        const auto Eye=Cam->GetCameraLocation();const auto Aim=Cam->GetCameraRotation();
        const double Drift=FVector::Dist(Eye,S.Eye);const double Angle=FMath::RadiansToDegrees(Aim.Quaternion().AngularDistance(S.Aim.Quaternion()));
        if(Drift>.25||Angle>.05)return Fail(TEXT("fixed camera drift"));
        const double T=GetWorld()->GetTimeSeconds(),Speed=Site->WindAt(T).Size(),Amp=Verdant::Lantern::DynamicWindAmplitude(GetWorld());
        if(!FMath::IsFinite(Amp)||Amp<0.||(Phase==1?(Speed<10.||Amp<=0.):Speed>.02))return true;
        const FVector Axis=S.Pose.TransformVector(FVector(0,0,S.Bounds.GetSize().Z));FVector2D RootP,TopP,L,R;
        if(!PC->ProjectWorldLocationToScreen(S.Root,RootP)||!PC->ProjectWorldLocationToScreen(S.Root+Axis,TopP))return Fail(TEXT("actual native projection unavailable"));
        double MinX=1.e6,MinY=1.e6,MaxX=-1.e6,MaxY=-1.e6;
        for(int32 I=0;I<8;++I){FVector2D P;if(!PC->ProjectWorldLocationToScreen(S.Pose.TransformPosition(FVector(I&1?S.Bounds.Max.X:S.Bounds.Min.X,I&2?S.Bounds.Max.Y:S.Bounds.Min.Y,I&4?S.Bounds.Max.Z:S.Bounds.Min.Z)),P))return Fail(TEXT("native bounds projection unavailable"));MinX=FMath::Min(MinX,P.X);MinY=FMath::Min(MinY,P.Y);MaxX=FMath::Max(MaxX,P.X);MaxY=FMath::Max(MaxY,P.Y);}
        L=FVector2D(MinX,(RootP.Y*.28+TopP.Y*.72));R=FVector2D(MaxX,L.Y);
        int32 W=0,H=0;PC->GetViewportSize(W,H);const bool Full=MinX>=24.&&MinY>=24.&&MaxX<=W-24.&&MaxY<=H-24.;
        const auto* Local=PC->GetLocalPlayer();const auto* VC=Local?Local->ViewportClient.Get():nullptr;
        if(!VC||!VC->EngineShowFlags.DynamicShadows)return Fail(TEXT("normal scene shadow context absent"));
        const FString File=FString::Printf(TEXT("StudioWind_%d_%d_%s_%d.png"),Species,Visit,Phases[Phase],Sequence);
        if(!CaptureReady.Poll(File))return true;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_FRAME species=%d visit=%d phase=%s seq=%d frame=%llu t=%.6f speed=%.6f gust=%.6f amp=%.6f drift=%.6f angle=%.6f root=%.3f,%.3f top=%.3f,%.3f left=%.3f,%.3f right=%.3f,%.3f viewport=%d,%d full=%d normal_shadows=1 file=%s"),Species,Visit,Phases[Phase],Sequence,GFrameCounter,T,Speed,Site->GustAt(S.Root,T),Amp,Drift,Angle,RootP.X,RootP.Y,TopP.X,TopP.Y,L.X,L.Y,R.X,R.Y,W,H,int32(Full),*File);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        if(++Sequence<FrameCount){Next=Now+.5;return true;}Sequence=0;
        if(++Phase<3){Wind(Phase==1?FVector2D(12,4):FVector2D::ZeroVector);Next=Now+3.;SettledFrame=GFrameCounter+120;return true;}
        Step=2;Next=Now+.7;return true;
    }
    if(Step==2){
        Restore();if(Visit==1){++Species;Visit=0;Step=0;SearchAttempt=0;S={};Deadline=Now+180.;Next=Now+.5;return true;}
        const auto R=LocalM(*Site,S.Root);FVector Far;bool Found=false;
        for(double X:{-235.,235.,-210.,210.})for(double Y:{-235.,235.,-210.,210.}){
            if(Found||FMath::Max(FMath::Abs(X-R.X),FMath::Abs(Y-R.Y))<290.)continue;
            if(Site->StudioCoverageSeat(FVector2D(X,Y),Walker,Far))Found=true;}
        if(!Found||!Move(Far))return Fail(TEXT("actual far dry retirement station missing"));
        Step=3;Deadline=Now+180.;Next=Now+.5;return true;
    }
    if(Step==3){
        if(S.Group.IsValid()&&S.Group->IsRegistered())return true;
        const FIntPoint Tile=S.OwnedTile;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_RETIRED species=%d actual_old_unregistered=1 root=%.3f,%.3f,%.3f tile=%d,%d canopy=%d"),Species,S.Root.X,S.Root.Y,S.Root.Z,Tile.X,Tile.Y,int32(S.FarLayer));
        if(!Move(S.Seat))return Fail(TEXT("return to actual source station refused"));Step=4;Deadline=Now+180.;Next=Now+1.;return true;
    }
    if(Step==4){
        int32 Near=0,Canopy=0;if(!Walker->GetCharacterMovement()->IsMovingOnGround()||!Site->StudioCoverageResident(LocalM(*Site,Walker->GetActorLocation()),Near,Canopy))return true;
        if(!Rebind(*Site,S))return Fail(TEXT("exact native source pose unavailable after real retirement"));
        S.Blocked=Recheck(*Site,*Walker,S);Visit=1;UE_LOG(LogTemp,Display,TEXT("STUDIO_WIND_SPECIMEN species=%d visit=1 asset=%s root=%.3f,%.3f,%.3f group=%u index=%d blocked=%d checked=7 matched_previous_pose=1 tile=%d,%d canopy=%d"),Species,*S.Asset,S.Root.X,S.Root.Y,S.Root.Z,S.Group->GetUniqueID(),S.Index,S.Blocked,S.OwnedTile.X,S.OwnedTile.Y,int32(S.FarLayer));
        if(!Camera())return Fail(TEXT("return fixed native camera failed"));Wind(FVector2D::ZeroVector);Phase=Sequence=0;Step=1;Next=Now+3.;SettledFrame=GFrameCounter+120;return true;
    }
    return Fail(TEXT("invalid optical route state"));
}
#elif WITH_EDITOR
bool AWayfinderHUD::StudioWindOpticalStep(float){return false;}
#endif
