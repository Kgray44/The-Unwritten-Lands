#include "StudioSharedSwardNative.h"
#include "HanamiTravelSwardReservation.h"
#include "BermudaSharedSeatFollow.h"
#include "StudioSharedSwardSources.h"
#include "BermudaMediumSwardSources.h"
#include "StudioHanamiPreview02Native.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "EngineGlobals.h"
#include "Async/Async.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/SecureHash.h"
#include "StaticMeshResources.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
#include "TextureResource.h"
#include "RHIGPUReadback.h"
#include "RenderingThread.h"
#include "RenderCommandFence.h"
#include "RHICommandList.h"
#include <atomic>
namespace WildwoodStudio {
namespace Follow=Ecology::BermudaSharedSeatFollow;namespace G=Ecology::BermudaSharedSeatAtlas;namespace C=Ecology::BermudaConformingSward;namespace A=ForestArt;
namespace {
constexpr TCHAR MatFile[]=TEXT("Content/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/M_BermudaSharedSeatAtlas.uasset");
constexpr TCHAR MatPath[]=TEXT("/Game/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/M_BermudaSharedSeatAtlas.M_BermudaSharedSeatAtlas");
constexpr TCHAR OriginalMat[]=TEXT("/Game/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/M_BermudaMediumSwardRootWind.M_BermudaMediumSwardRootWind");
bool Match(const FString& Path,const TCHAR* Expected){
    TArray<uint8> B;if(FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(B,*Path))return false;
    return FSHA1::HashBuffer(B.GetData(),B.Num()).ToString().Equals(Expected,ESearchCase::IgnoreCase);
}
bool Decode(UStaticMesh& Mesh,const Ecology::BermudaMicroPatch::SourcePart& Part,C::Source& Out){
    const auto* R=Mesh.GetRenderData();if(!R||R->LODResources.Num()!=1)return false;
    const auto& L=R->LODResources[0];const auto& UV=L.VertexBuffers.StaticMeshVertexBuffer;const auto& Pos=L.VertexBuffers.PositionVertexBuffer;const auto& Col=L.VertexBuffers.ColorVertexBuffer;
    if(UV.GetNumTexCoords()!=3||!UV.GetAllowCPUAccess()||!UV.GetUseFullPrecisionUVs()||!Pos.GetAllowCPUAccess()||UV.GetNumVertices()!=Pos.GetNumVertices()||(Col.GetNumVertices()!=0&&(Col.GetNumVertices()!=Pos.GetNumVertices()||!Col.GetVertexData())))return false;
    std::vector<C::Vertex> V;V.reserve(Pos.GetNumVertices());
    for(uint32 I=0;I<Pos.GetNumVertices();++I){const auto P=Pos.VertexPosition(I);const auto N=UV.VertexTangentZ(I),T=UV.VertexTangentX(I);const auto U0=UV.GetVertexUV(I,0),U1=UV.GetVertexUV(I,1),U2=UV.GetVertexUV(I,2);const FColor Color=Col.GetNumVertices()?Col.VertexColor(I):FColor::White;
        C::Vertex X;X.Position={P.X*.01,P.Y*.01,P.Z*.01};X.Normal={N.X,N.Y,N.Z};X.Tangent={T.X,T.Y,T.Z};X.Handedness=N.W>=0.f?1.:-1.;X.Tex={U0.X,U0.Y};X.RootUV={U1.X,U1.Y};X.HeightOrdinal={U2.X,U2.Y};X.Color={Color.R,Color.G,Color.B,Color.A};V.push_back(X);}
    const auto IX=L.IndexBuffer.GetArrayView();std::vector<unsigned> Indices;Indices.reserve(IX.Num());for(int32 I=0;I<IX.Num();++I)Indices.push_back(IX[I]);
    return C::Decode(Part,V,Indices,Out);
}
// Only POD source, immutable terrain sampler and copied canonical placements.
// No native component, World, render object or HISM can enter this task.
struct FPreparedSwardPlan { G::Cell Seat; bool RootSpacingOK=true; double IndexMs=0.,PlanMs=0.; };
struct FGPUCopy {
    FRHIGPUTextureReadback Copy{TEXT("StudioSharedSwardAtlas")};
    std::vector<G::Pixel> Bytes;
    std::atomic<int> Result{0}; // render thread publishes exact actual staging readback
};
using GPURef=TSharedPtr<FGPUCopy,ESPMode::ThreadSafe>;
struct FOwner04UploadProof {std::atomic<int> Result{0};};
using Owner04UploadRef=TSharedPtr<FOwner04UploadProof,ESPMode::ThreadSafe>;
FTransform Pose(const G::Candidate& P){return FTransform(FRotator(0.,FMath::RadiansToDegrees(P.Yaw),0.),FVector(P.X*100.,P.Y*100.,P.Z*100.),FVector::OneVector);}
double SwardPatch(double PX,double PY,uint64 Seed){
 const double WX=2.*(A::Region(PX,PY,13.,Seed,0xcad821ull)-.5),WY=2.*(A::Region(PX,PY,13.,Seed,0xcad822ull)-.5);
 return .76*A::Region(PX+WX,PY+WY,6.,Seed,0xcad823ull)+.24*A::Region(PX,PY,2.4,Seed,0xcad824ull);
}
bool SwardLane(double PX,double PY,double R,const FVector2D& Spawn,const FVector2D& Forward){
 const FVector2D D=FVector2D(PX,PY)-Spawn;if(D.SizeSquared()<=FMath::Square(2.+R))return false;
 const double Along=FVector2D::DotProduct(D,Forward),Cross=FMath::Abs(Forward.X*D.Y-Forward.Y*D.X);return !(Along>-R&&Along<12.+R&&Cross<.8+R);
}
}
struct FStudioSharedSward::FState {
    TMap<FIntPoint,std::vector<A::Placement>> Near,Trees;
    G::TileTriangleMap BaseTriangles;
    bool TravelCombined=false;
    uint64 TravelRevision=1;
    HanamiTravelSwardReservation::Ledger TravelLedger;
    std::map<G::TileKey,A::TilePlan> TravelRoots;
    unsigned SharedBroadTotal(unsigned Local)const{if(!TravelCombined)return Local;unsigned Total=0;for(const auto& E:BaseTriangles)Total+=E.second;return Total;}
    void AddTravelPlants(const FIntPoint& Key,std::vector<A::Placement>& Plants)const{if(TravelCombined){const auto It=TravelRoots.find({Key.X,Key.Y});if(It!=TravelRoots.end())Plants.insert(Plants.end(),It->second.Items.begin(),It->second.Items.end());}}
    void TravelDiscoveryChanged(FIntPoint Key){for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X)Candidates.Remove(Key+FIntPoint(X,Y));Tried.clear();}
    std::array<TStrongObjectPtr<UStaticMesh>,2> Meshes;
    TStrongObjectPtr<UMaterialInstanceDynamic> MID;
    TStrongObjectPtr<UTexture2D> VisibleTexture,PendingTexture,RetiredTexture;
    FRenderCommandFence RetiredFence,Owner04UploadFence;
    uint64 RetiredFrame=0;
    G::M::Source Data;
    std::array<C::Source,2> Source;
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Groups[2];
    std::array<G::Cell,G::MaxCells> Cells;
    std::set<uint64> Tried;
    TMap<FIntPoint,std::vector<G::Candidate>> Candidates;
    G::Cell Pending;Follow::Victim Victim;bool FollowPlayer=false;
    TFuture<FPreparedSwardPlan> Planned;
    G::Candidate PlanPlace;Follow::Victim PlanVictim;
    FIntPoint PlanFocus=FIntPoint::ZeroValue;G::TileTriangleMap PlanBroad;
    bool PlanInvalid=false;
    void DrainPlan(){if(Planned.IsValid()){Planned.Wait();Planned.Reset();}}
    ~FState(){DrainPlan();}
    void ClearPlan(){Planned.Reset();PlanPlace={};PlanVictim={};PlanBroad.clear();PlanInvalid=false;}
    GPURef Readback;Owner04UploadRef Owner04Upload;bool AttendedOwner04=false;
    unsigned Generation=0,Verified=0,Receipts=0;
    double MaxBottomRayCm=0.,MaxNominalRayCm=0.;
    bool CopyQueued=false,ReadQueued=false,PendingInvalid=false,Failed=false,Dirty=false;
    double NextPlan=0.,NextStatus=0.;bool SawAdvance=false;
    void ResetPending(){Pending={};Victim={};PendingTexture.Reset();Readback.Reset();Owner04Upload.Reset();Verified=0;MaxBottomRayCm=0.;MaxNominalRayCm=0.;CopyQueued=false;ReadQueued=false;PendingInvalid=false;}
    void ClearGroups(AActor& Owner){for(auto& Weak:Groups)if(auto* Group=Weak.Get()){Group->ClearInstances();Group->UnregisterComponent();Owner.RemoveInstanceComponent(Group);Group->DestroyComponent();Weak.Reset();}}
    bool UpdateGroups(AActor& Owner,UPrimitiveComponent& Surface){
        for(unsigned V=0;V<2;++V){
            auto* Group=Groups[V].Get();
            if(!Group){Group=NewObject<UHierarchicalInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Group)return false;
                Group->SetupAttachment(&Surface);Owner.AddInstanceComponent(Group);Group->SetMobility(EComponentMobility::Movable);
                Group->SetStaticMesh(Meshes[V].Get());Group->SetMaterial(0,MID.Get());Group->SetNumCustomDataFloats(2);
                Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);Group->SetCollisionResponseToAllChannels(ECR_Ignore);Group->SetCanEverAffectNavigation(false);Group->SetGenerateOverlapEvents(false);Group->SetEvaluateWorldPositionOffset(true);Group->SetCullDistances(0,0);
                Group->ComponentTags.Add(TEXT("StudioSharedSwardVisualTrial"));Group->RegisterComponent();Groups[V]=Group;}
            // Two groups only. Rebuild transforms (not mesh buffers) on actual
            // residency changes. Native GPU temporal parity needs independent proof.
            Group->ClearInstances();
            for(const auto& Cell:Cells)if(Cell.Valid&&Cell.Place.Variant==V){
                const FTransform Desired=Pose(Cell.Place);const int32 Idx=Group->AddInstance(Desired,false);
                if(Idx<0||!Group->SetCustomDataValue(Idx,0,float(Cell.Row),false)||!Group->SetCustomDataValue(Idx,1,float(Cell.Generation),true))return false;
                FTransform Actual;const auto& CD=Group->PerInstanceSMCustomData;
                if(!Group->GetInstanceTransform(Idx,Actual,false)||!Actual.Equals(Desired,.001)||CD.Num()!=2*Group->GetInstanceCount()||CD[Idx*2]!=float(Cell.Row)||CD[Idx*2+1]!=float(Cell.Generation))return false;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_INSTANCE id=%016llx row=%u generation=%u variant=%u accepted=%u triangles=%u actual_hism=1 scale=1"),Cell.Place.Id,Cell.Row,Cell.Generation,V,unsigned(Cell.Accepted.size()),Cell.SubmittedTriangles);
            }
            if(!Group->IsRegistered()||Group->GetStaticMesh()!=Meshes[V].Get()||Group->GetMaterial(0)!=MID.Get()||Group->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Group->CanEverAffectNavigation()||Group->GetGenerateOverlapEvents())return false;
        }
        unsigned Roots=0,Triangles=0,Units=0;for(const auto& Cell:Cells)if(Cell.Valid){++Units;Roots+=unsigned(Cell.Accepted.size());Triangles+=Cell.SubmittedTriangles;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_RESIDENCY frame=%llu units=%u roots=%u source_triangles=%u actual_groups=2 optical=0"),GFrameCounter,Units,Roots,Triangles);
        Dirty=false;++TravelRevision;return true;
    }
    void Invalidate(FIntPoint Key){
        for(auto& Cell:Cells)if(Cell.Valid&&FMath::Abs(Cell.Place.TileX-Key.X)<=1&&FMath::Abs(Cell.Place.TileY-Key.Y)<=1){Cell={};Dirty=true;if(Planned.IsValid())PlanInvalid=true;}
        if(Planned.IsValid()&&FMath::Abs(PlanPlace.TileX-Key.X)<=1&&FMath::Abs(PlanPlace.TileY-Key.Y)<=1)PlanInvalid=true;
        if(Pending.Valid&&FMath::Abs(Pending.Place.TileX-Key.X)<=1&&FMath::Abs(Pending.Place.TileY-Key.Y)<=1)PendingInvalid=true;
        for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X)Candidates.Remove(Key+FIntPoint(X,Y));
        Tried.clear();
    }
};
FStudioSharedSward::FStudioSharedSward()=default;
FStudioSharedSward::~FStudioSharedSward(){if(State){State->DrainPlan();if(State->CopyQueued)FlushRenderingCommands();}}
bool FStudioSharedSward::Begin(AActor& Owner,bool ActualBroad){
    const bool Owner04=HanamiPreview04Owner();
    if(!Owner04&&!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SharedSward")))return true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const auto Reject=[](const TCHAR* Gate){UE_LOG(LogTemp,Error,TEXT("STUDIO_SHARED_SWARD_ADMISSION reject=%s"),Gate);return false;};
    const bool Authority=Owner.HasAuthority(),Rich=HanamiPreview02RichVisual(),Composite=HanamiPreview02RichMapComposite(),Unattended=FApp::IsUnattended();
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ADMISSION scope authority=%d rich=%d composite=%d broad=%d unattended=%d world=%d"),int32(Authority),int32(Rich),int32(Composite),int32(ActualBroad),int32(Unattended),int32(Owner.GetWorld()!=nullptr));
    if(!Authority||!Rich||!ActualBroad||(!Unattended&&!Owner04)||!Owner.GetWorld())return Reject(TEXT("scope"));
    FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return Reject(TEXT("profile_flag"));
    FPaths::NormalizeDirectoryName(Dir);
    if(!Owner04&&!Composite&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-SharedSward-")))return Reject(TEXT("profile_scope"));
    if(!Match(Dir/TEXT("StudioSharedSwardAdmission.json"),SharedSwardApproved::ReceiptSHA1))return Reject(TEXT("profile_receipt_sha1"));
    if(!Match(FPaths::ProjectDir()/MatFile,SharedSwardApproved::MaterialSHA1))return Reject(TEXT("material_sha1"));
    if(BermudaMediumSwardApproved::SealCount!=10)return Reject(TEXT("medium_seal_count"));
    for(const auto& Seal:BermudaMediumSwardApproved::Seals)if(!Seal.File||!Match(FPaths::ProjectDir()/Seal.File,Seal.SHA1)){
        UE_LOG(LogTemp,Error,TEXT("STUDIO_SHARED_SWARD_ADMISSION original_seal_failed path=%s"),Seal.File?Seal.File:TEXT("null"));
        return Reject(TEXT("original_medium_seal"));}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ADMISSION profile=1 material_sha1=1 original_medium_seals=10"));
    const bool FollowPlayer=Owner04||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SharedSwardFollow"));
    if(FollowPlayer&&!Owner04&&(!Composite||!FPaths::GetCleanFilename(Dir).Contains(TEXT("-SwardFollow-"))))return Reject(TEXT("follow_profile_scope"));
    auto Next=MakeUnique<FState>();Next->FollowPlayer=FollowPlayer;Next->AttendedOwner04=Owner04;Next->TravelCombined=!Owner04&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02TravelSwardReservation"));Next->Data=BermudaMediumSwardApproved::Source();
    if(!G::M::Valid(Next->Data))return Reject(TEXT("private_medium_source_data"));
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,MatPath);if(!Mat)return Reject(TEXT("material_load"));
    const bool NameOK=Mat->GetPathName()==MatPath,MaskOK=Mat->GetBlendMode()==BLEND_Masked,TwoSide=Mat->IsTwoSided(),Foliage=Mat->GetShadingModels().HasShadingModel(MSM_TwoSidedFoliage);
    const float Clip=Mat->GetOpacityMaskClipValue(),WPO=Mat->GetMaxWorldPositionOffsetDisplacement();
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ADMISSION material path=%s masked=%d two_sided=%d foliage=%d clip=%.9f max_wpo_cm=%.9f"),*Mat->GetPathName(),int32(MaskOK),int32(TwoSide),int32(Foliage),double(Clip),double(WPO));
    if(!NameOK||!MaskOK||!TwoSide||!Foliage||!FMath::IsNearlyEqual(Clip,.333f,.00001f)||WPO<41.f)return Reject(TEXT("material_native_properties"));
    Next->MID.Reset(UMaterialInstanceDynamic::Create(Mat,&Owner));if(!Next->MID.Get())return Reject(TEXT("dynamic_material_create"));
    UTexture* Placeholder=nullptr;const bool Found=Next->MID->GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioRootSeatAtlas"))),Placeholder);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ADMISSION atlas_parameter=%d actual_placeholder=%s"),int32(Found),Placeholder?*Placeholder->GetPathName():TEXT("null"));
    if(!Found||!Placeholder)return Reject(TEXT("atlas_parameter"));
    for(unsigned V=0;V<2;++V){
        const FString Name=FString::Printf(TEXT("SM_BermudaMediumSwardRootUV_CPU_%02u"),V),Path=TEXT("/Game/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/")+Name+TEXT(".")+Name;
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);if(!Mesh){UE_LOG(LogTemp,Error,TEXT("STUDIO_SHARED_SWARD_ADMISSION mesh_load variant=%u path=%s"),V,*Path);return Reject(TEXT("source_mesh_load"));}
        // Same exact two approved medium assets and established BeginMedium
        // editor load lifecycle. Await only their genuine async source build;
        // never admit compiling data or substitute any render buffer.
        const bool WasCompiling=Mesh->IsCompiling();
        if(WasCompiling){TStrongObjectPtr<UStaticMesh> Keep(Mesh);TArray<UStaticMesh*> Pending={Mesh};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
        const bool Compiling=Mesh->IsCompiling(),CPU=Mesh->bAllowCPUAccess,Render=Mesh->HasValidRenderData(true);
        const auto* Original=Mesh->GetMaterial(0);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ADMISSION mesh variant=%u path=%s compiling_before=%d compiling_after=%d cpu=%d render=%d slots=%d material=%s"),V,*Mesh->GetPathName(),int32(WasCompiling),int32(Compiling),int32(CPU),int32(Render),Mesh->GetStaticMaterials().Num(),Original?*Original->GetPathName():TEXT("null"));
        if(Mesh->GetPathName()!=Path||Compiling||!CPU||!Render||Mesh->GetStaticMaterials().Num()!=1||!Original||Original->GetPathName()!=OriginalMat)return Reject(TEXT("source_mesh_native_properties"));
        const auto* Native=Mesh->GetRenderData();
        if(!Native||Native->LODResources.Num()!=1)return Reject(TEXT("source_mesh_lod"));
        const auto& LOD=Native->LODResources[0];const auto& UV=LOD.VertexBuffers.StaticMeshVertexBuffer;const auto& Pos=LOD.VertexBuffers.PositionVertexBuffer;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ADMISSION source_buffers variant=%u lods=%d uv_channels=%u uv_cpu=%d full_precision=%d pos_cpu=%d uv_vertices=%u pos_vertices=%u source_triangles=%u"),V,Native->LODResources.Num(),UV.GetNumTexCoords(),int32(UV.GetAllowCPUAccess()),int32(UV.GetUseFullPrecisionUVs()),int32(Pos.GetAllowCPUAccess()),UV.GetNumVertices(),Pos.GetNumVertices(),unsigned(Mesh->GetNumTriangles(0)));
        if(!Decode(*Mesh,Next->Data.Part[V],Next->Source[V]))return Reject(TEXT("source_mesh_decode"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ADMISSION decoded variant=%u actual_roots=%u actual_triangles=%u expected_roots=%u expected_triangles=%u"),V,unsigned(Next->Source[V].Blades.size()),Next->Source[V].Triangles,G::Exact[V].Roots,G::Exact[V].Triangles);
        if(!G::ExactSource(Next->Source[V],V))return Reject(TEXT("source_mesh_exact_ordinal_triangle_owner"));
        Next->Meshes[V].Reset(Mesh);
    }
    State=MoveTemp(Next);UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_BEGIN actual_native_sources=2 exact_ordinals=4096 atlas_rows=24 texture_rgba32f=1 canonical_unchanged=1 optical=0"));return true;
#else
    (void)Owner;(void)ActualBroad;return false;
#endif
}
void FStudioSharedSward::Remember(FIntPoint Key,bool Canopy,const A::TilePlan& Plan){
    if(!State)return;auto& S=*State;auto& Map=Canopy?S.Trees:S.Near;if(Map.Contains(Key))S.Invalidate(Key);
    Map.Add(Key,Plan.Items);if(!Canopy){const G::TileKey K{Key.X,Key.Y};const auto Existing=S.TravelRoots.find(K);
        if(S.TravelCombined&&Plan.HanamiFieldNearTriangles){S.Failed=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_SHARED_SWARD_FAILED combined canonical broad duplicate"));return;}
        S.BaseTriangles[K]=Plan.HanamiFieldNearTriangles+(Existing==S.TravelRoots.end()?0u:Existing->second.HanamiFieldNearTriangles);}
}
void FStudioSharedSward::Forget(AActor& Owner,FIntPoint Key,bool Canopy){
    if(!State)return;auto& S=*State;
    if(!Canopy&&S.TravelCombined&&S.TravelRoots.count({Key.X,Key.Y})){S.Failed=true;S.ClearGroups(Owner);UE_LOG(LogTemp,Error,TEXT("STUDIO_SHARED_SWARD_FAILED unresolved travel retirement before canonical forget"));return;}
    (Canopy?S.Trees:S.Near).Remove(Key);if(!Canopy)S.BaseTriangles.erase({Key.X,Key.Y});S.Invalidate(Key);
    // A retired canonical tile must not leave stale visible roots. Hide all
    // groups immediately; rebuild only remaining verified instances on tick.
    if(S.Dirty)for(auto& Weak:S.Groups)if(auto* Group=Weak.Get())Group->SetVisibility(false);
    (void)Owner;
}
int FStudioSharedSward::ReserveTravel(const HanamiTravelGrassStock::ReadyPlan& Plan,const A::TilePlan& Supplement,const A::CrownMetrics& Metrics){
    if(!State||!State->TravelCombined||State->AttendedOwner04)return -1;auto& S=*State;
    if(S.Failed)return -1;
    if(S.Dirty||S.Pending.Valid||S.Planned.IsValid()||S.RetiredTexture.Get()||S.TravelLedger.Pending().Valid)return 0;
    // Exact actual HISM rows and the actual GPU-verified committed texture; no
    // Owner04 upload-only mode. A never-used empty atlas has no committed rows.
    UTexture* Bound=nullptr;unsigned ActualRows=0;
    for(unsigned V=0;V<2;++V){const auto* Group=S.Groups[V].Get();int32 Index=0;
        for(const auto& Cell:S.Cells)if(Cell.Valid&&Cell.Place.Variant==V){FTransform Actual;
            if(!Group||!Group->IsRegistered()||!Group->IsVisible()||Group->GetStaticMesh()!=S.Meshes[V].Get()||Group->GetMaterial(0)!=S.MID.Get()||
               !Group->GetInstanceTransform(Index,Actual,false)||!Actual.Equals(Pose(Cell.Place),.001)||!Group->PerInstanceSMCustomData.IsValidIndex(2*Index+1)||
               Group->PerInstanceSMCustomData[2*Index]!=float(Cell.Row)||Group->PerInstanceSMCustomData[2*Index+1]!=float(Cell.Generation))return -1;
            ++Index;++ActualRows;}
        if((Group&&Index!=Group->GetInstanceCount())||(!Group&&Index))return -1;
    }
    if(ActualRows&&(!S.Receipts||!S.VisibleTexture.Get()||!S.MID->GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioRootSeatAtlas"))),Bound)||Bound!=S.VisibleTexture.Get()))return -1;
    const HanamiTravelSwardReservation::AtlasReadback Current{S.TravelRevision,true,true,true,true};
    const auto Grant=HanamiTravelSwardReservation::Check(Plan,Supplement,Metrics,Current,S.Cells,S.BaseTriangles);
    if(!Grant.Valid)return -1;
    if(!S.TravelLedger.Reserve(Grant,Current))return -1;
    return 1;
}
bool FStudioSharedSward::CommitTravel(const HanamiTravelGrassStock::ReadyPlan& Plan,const A::TilePlan& Supplement,bool ActualRegistered){
    if(!State||!State->TravelCombined)return false;auto& S=*State;
    const auto Grant=S.TravelLedger.Pending();const G::TileKey Key{Plan.Tile.X,Plan.Tile.Y};const auto It=S.BaseTriangles.find(Key);
    const HanamiTravelSwardReservation::AtlasReadback Current{S.TravelRevision,true,true,!S.Pending.Valid&&!S.Planned.IsValid(),!S.RetiredTexture.Get()&&!S.Dirty};
    if(!HanamiTravelGrassStock::Same(Plan,Grant.Lease)||It==S.BaseTriangles.end()||S.TravelRoots.count(Key)||
       !S.TravelLedger.Commit(Grant,Current,ActualRegistered))return false;
    S.TravelRoots.emplace(Key,Supplement);It->second+=Plan.Stock.NearTriangles;++S.TravelRevision;
    S.TravelDiscoveryChanged(FIntPoint(Key.first,Key.second));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_TRAVEL_SWARD_RESERVATION commit tile=%d,%d roots=%u near_tri=%u revision=%llu actual_hism=1 existing_atlas_retained=1"),Key.first,Key.second,Plan.Stock.Roots,Plan.Stock.NearTriangles,S.TravelRevision);return true;
}
bool FStudioSharedSward::AbortTravel(const HanamiTravelGrassStock::ReadyPlan& Plan,bool ActualNoComponent){
    if(!State||!State->TravelCombined)return false;auto& S=*State;const auto Grant=S.TravelLedger.Pending();
    return HanamiTravelGrassStock::Same(Grant.Lease,Plan)&&S.TravelLedger.Abort(Grant,ActualNoComponent);
}
bool FStudioSharedSward::ReleaseTravel(const HanamiTravelGrassStock::ReadyPlan& Plan,bool ActualUnregistered){
    if(!State||!State->TravelCombined)return false;auto& S=*State;const G::TileKey Key{Plan.Tile.X,Plan.Tile.Y};const auto It=S.BaseTriangles.find(Key);
    if(It==S.BaseTriangles.end()||It->second<Plan.Stock.NearTriangles||!S.TravelRoots.count(Key)||!S.TravelLedger.Release(Plan,ActualUnregistered))return false;
    It->second-=Plan.Stock.NearTriangles;S.TravelRoots.erase(Key);++S.TravelRevision;
    // Removal cannot invalidate remaining rooted atlas cells. Pending work
    // against old clearance/budget is invalidated, never published stale.
    if(S.Planned.IsValid())S.PlanInvalid=true;if(S.Pending.Valid)S.PendingInvalid=true;
    S.TravelDiscoveryChanged(FIntPoint(Key.first,Key.second));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_TRAVEL_SWARD_RESERVATION release tile=%d,%d revision=%llu actual_unregistered=1"),Key.first,Key.second,S.TravelRevision);return true;
}
void FStudioSharedSward::Advance(AActor& Owner,UPrimitiveComponent& Surface,const FVector2D& Walker,const FVector2D& Spawn,double SpawnYaw,double Now,uint64 Seed,
    const A::CrownMetrics& Metrics,const TFunction<A::Site(double,double)>& Sample){
    if(!State)return;auto& S=*State;
    const auto Fail=[&](const TCHAR* Why){UE_LOG(LogTemp,Error,TEXT("STUDIO_SHARED_SWARD_FAILED %s"),Why);S.Failed=true;S.ClearGroups(Owner);};
    if(S.Failed||S.TravelLedger.Pending().Valid)return;
    if(!S.SawAdvance){S.SawAdvance=true;UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ADVANCE first_tick=1 near=%d trees=%d broad_tiles=%u walker_m=%.6f,%.6f"),S.Near.Num(),S.Trees.Num(),unsigned(S.BaseTriangles.size()),Walker.X,Walker.Y);}

    if(!Surface.IsRegistered()||Surface.GetOwner()!=&Owner||!Surface.GetComponentTransform().Equals(Owner.GetActorTransform(),.001)){Fail(TEXT("terrain_owner"));return;}
    for(auto& Cell:S.Cells)if(Cell.Valid&&std::hypot(Cell.Place.X-Walker.X,Cell.Place.Y-Walker.Y)>G::ExitM(Cell.Place.Id)){S.Tried.erase(Cell.Place.Id);Cell={};S.Dirty=true;if(S.Planned.IsValid())S.PlanInvalid=true;}
    if(S.Dirty){if(!S.UpdateGroups(Owner,Surface)){Fail(TEXT("retired_instance_readback"));return;}for(auto& Weak:S.Groups)if(auto* Group=Weak.Get())Group->SetVisibility(true);}
    if(S.RetiredTexture.Get()&&S.RetiredFence.IsFenceComplete()&&GFrameCounter>S.RetiredFrame+2)S.RetiredTexture.Reset();
    if(S.Planned.IsValid()){
        // During the single pure job, game-thread retirement and the frozen
        // candidate halo remain authoritative. A stale result never reaches
        // Pending, a GPU row, or the native HISM. No wait in live ticks.
        const FIntPoint CurrentFocus(int32(std::floor(Walker.X/A::TileM)),int32(std::floor(Walker.Y/A::TileM)));
        G::TileTriangleMap CurrentBroad;
        for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){const auto K=CurrentFocus+FIntPoint(X,Y);const auto I=S.BaseTriangles.find({K.X,K.Y});if(I!=S.BaseTriangles.end())CurrentBroad.insert(*I);}
        if(CurrentFocus!=S.PlanFocus||CurrentBroad!=S.PlanBroad||std::hypot(S.PlanPlace.X-Walker.X,S.PlanPlace.Y-Walker.Y)>G::ExitM(S.PlanPlace.Id))S.PlanInvalid=true;
        if(S.PlanVictim.Id&&!Follow::StillValid(S.PlanVictim,S.Cells,S.PlanPlace,Walker.X,Walker.Y))S.PlanInvalid=true;
        if(!S.Planned.IsReady())return;
        auto Result=S.Planned.Get();if(!Result.RootSpacingOK&&!S.PlanInvalid){Fail(TEXT("resident_root_spacing"));S.ClearPlan();return;}
        if(S.PlanInvalid){S.Tried.erase(S.PlanPlace.Id);UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ASYNC discard frame=%llu id=%016llx stale_snapshot=1"),GFrameCounter,S.PlanPlace.Id);S.ClearPlan();return;}
        S.Pending=MoveTemp(Result.Seat);
        if(S.Pending.Valid&&S.PlanVictim.Id){S.Victim=S.PlanVictim;UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_FOLLOW_STAGE old_id=%016llx old_generation=%u new_id=%016llx new_generation=%u row=%u old_still_visible=1"),S.Victim.Id,S.Victim.Generation,S.Pending.Place.Id,S.Pending.Generation,S.Pending.Row);}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_PLAN id=%016llx variant=%u valid=%d accepted=%u source_triangles=%u rejected_habitat=%u rejected_clearance=%u rejected_residual=%u rejected_spacing=%u plan_ms=%.3f"),S.PlanPlace.Id,S.PlanPlace.Variant,int32(S.Pending.Valid),unsigned(S.Pending.Accepted.size()),S.Source[S.PlanPlace.Variant].Triangles,S.Pending.HabitatRejected,S.Pending.ClearanceRejected,S.Pending.ResidualRejected,S.Pending.SpacingRejected,Result.PlanMs);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ASYNC ready frame=%llu id=%016llx worker_index_ms=%.3f worker_plan_ms=%.3f exact_snapshot=1 live_wait=0"),GFrameCounter,S.PlanPlace.Id,Result.IndexMs,Result.PlanMs);
        S.ClearPlan();return;
    }
    if(S.Pending.Valid){
        if(S.Victim.Id&&!Follow::StillValid(S.Victim,S.Cells,S.Pending.Place,Walker.X,Walker.Y))S.PendingInvalid=true;
        if(std::hypot(S.Pending.Place.X-Walker.X,S.Pending.Place.Y-Walker.Y)>G::ExitM(S.Pending.Place.Id))S.PendingInvalid=true;
        if(!S.PendingInvalid&&S.Verified<S.Pending.Accepted.size()){
            const double Start=FPlatformTime::Seconds();unsigned Rays=0;
            while(S.Verified<S.Pending.Accepted.size()&&Rays<G::RootRayBatch&&FPlatformTime::Seconds()-Start<.001){
                const auto& Root=S.Pending.Accepted[S.Verified];
                for(bool Nominal:{false,true}){const FVector Local((Nominal?Root.NominalX:Root.BottomX)*100.,(Nominal?Root.NominalY:Root.BottomY)*100.,Root.BottomZ*100.);
                    const FVector World=Surface.GetComponentTransform().TransformPosition(Local);FHitResult Hit;
                    if(!Surface.LineTraceComponent(Hit,World+FVector(0,0,20.),World-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)){Fail(TEXT("actual_terrain_root_ray"));return;}
                    const double Error=FVector::Dist(Hit.ImpactPoint,World);if(Error>(Nominal?1.6:.81)){Fail(TEXT("actual_terrain_root_ray_residual"));return;}
                    auto& Maximum=Nominal?S.MaxNominalRayCm:S.MaxBottomRayCm;Maximum=FMath::Max(Maximum,Error);++Rays;}
                ++S.Verified;
            }
            return;
        }
        if(S.PendingInvalid&&!S.CopyQueued){if(S.Victim.Id)S.Tried.erase(S.Pending.Place.Id);S.ResetPending();return;}
        if(!S.CopyQueued){
            if(S.RetiredTexture.Get())return;
            std::vector<G::Pixel> Atlas(G::Width*G::MaxCells);
            for(const auto& Cell:S.Cells)if(Cell.Valid)std::copy(Cell.Texels.begin(),Cell.Texels.end(),Atlas.begin()+Cell.Row*G::Width);
            std::copy(S.Pending.Texels.begin(),S.Pending.Texels.end(),Atlas.begin()+S.Pending.Row*G::Width);
            auto* Tex=UTexture2D::CreateTransient(G::Width,G::MaxCells,PF_A32B32G32R32F,NAME_None,TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Atlas.data()),int64(Atlas.size()*sizeof(G::Pixel))));
            if(!Tex){Fail(TEXT("texture_create"));return;}Tex->SRGB=false;Tex->NeverStream=true;Tex->Filter=TF_Nearest;Tex->AddressX=TA_Clamp;Tex->AddressY=TA_Clamp;Tex->UpdateResource();S.PendingTexture.Reset(Tex);
            if(S.AttendedOwner04)S.Owner04Upload=MakeShared<FOwner04UploadProof,ESPMode::ThreadSafe>();else S.Readback=MakeShared<FGPUCopy,ESPMode::ThreadSafe>();S.CopyQueued=true;return;
        }
        auto* Tex=S.PendingTexture.Get();if(!Tex||!Tex->GetResource()||Tex->HasPendingInitOrStreaming()||Tex->IsDefaultTexture())return;
        const GPURef Read=S.Readback;auto* Resource=Tex->GetResource();
        if(S.AttendedOwner04){
            const auto Upload=S.Owner04Upload;if(!Upload){Fail(TEXT("owner04_upload_lease"));return;}
            if(!S.ReadQueued){
                S.ReadQueued=true;
                ENQUEUE_RENDER_COMMAND(StudioSharedSwardOwner04Upload)([Upload,Resource](FRHICommandListImmediate&){auto* R=Resource->TextureRHI.GetReference();const bool Exact=R&&R->GetFormat()==PF_A32B32G32R32F&&R->GetDesc().Extent==FIntPoint(G::Width,G::MaxCells);Upload->Result.store(Exact?1:-1);});
                S.Owner04UploadFence.BeginFence();return;
            }
            if(!S.Owner04UploadFence.IsFenceComplete())return;
            if(Upload->Result.load()!=1){Fail(TEXT("owner04_upload_resource_identity"));return;}
        }else{
        if(!S.ReadQueued){
            S.ReadQueued=true;
            ENQUEUE_RENDER_COMMAND(StudioSharedSwardCopy)([Read,Resource](FRHICommandListImmediate& RHICmdList){auto* R=Resource->TextureRHI.GetReference();if(!R||R->GetFormat()!=PF_A32B32G32R32F){Read->Result.store(-1);return;}
                RHICmdList.Transition(FRHITransitionInfo(R,ERHIAccess::Unknown,ERHIAccess::CopySrc));
                Read->Copy.EnqueueCopy(RHICmdList,R,FIntVector::ZeroValue,0,FIntVector(G::Width,G::MaxCells,1));
                RHICmdList.Transition(FRHITransitionInfo(R,ERHIAccess::CopySrc,ERHIAccess::SRVMask));Read->Result.store(1);});
            return;
        }
        const int Result=Read->Result.load();
        if(Result<0){Fail(TEXT("gpu_texture_readback"));return;}
        if(Result==1){Read->Result.store(2);ENQUEUE_RENDER_COMMAND(StudioSharedSwardPoll)([Read](FRHICommandListImmediate&){
            if(!Read->Copy.IsReady()){Read->Result.store(1);return;}int32 Pitch=0,Height=0;const auto* Data=static_cast<const G::Pixel*>(Read->Copy.Lock(Pitch,&Height));
            if(!Data||Pitch<int32(G::Width)||Height<int32(G::MaxCells)){if(Data)Read->Copy.Unlock();Read->Result.store(-1);return;}
            Read->Bytes.resize(G::Width*G::MaxCells);for(unsigned Row=0;Row<G::MaxCells;++Row)std::copy_n(Data+Row*Pitch,G::Width,Read->Bytes.begin()+Row*G::Width);Read->Copy.Unlock();Read->Result.store(3);
        });return;}
        if(Result!=3)return;
        }
        if(S.Victim.Id&&!S.PendingInvalid){
            const FIntPoint CurrentFocus(int32(std::floor(Walker.X/A::TileM)),int32(std::floor(Walker.Y/A::TileM)));
            unsigned ActualBroadTriangles=0;G::TileTriangleMap CurrentBroad;
            for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){const auto K=CurrentFocus+FIntPoint(X,Y);const auto I=S.BaseTriangles.find({K.X,K.Y});if(I!=S.BaseTriangles.end()){CurrentBroad.insert(*I);ActualBroadTriangles+=I->second;}}
            if(!Follow::Fits(S.Cells,S.Victim,S.Pending.Place,CurrentBroad,S.SharedBroadTotal(ActualBroadTriangles)))S.PendingInvalid=true;
        }
        if(S.PendingInvalid){if(S.Victim.Id)S.Tried.erase(S.Pending.Place.Id);S.ResetPending();return;}
        if(!S.AttendedOwner04){
        const auto Verify=[&](const G::Cell& Cell){const auto First=Read->Bytes.begin()+Cell.Row*G::Width;return G::VerifyRow(Cell,std::vector<G::Pixel>(First,First+G::Width));};
        if(!Verify(S.Pending)){Fail(TEXT("gpu_pending_row_identical"));return;}
        for(const auto& Cell:S.Cells)if(Cell.Valid&&(!S.Victim.Id||Cell.Row!=S.Victim.Row)&&!Verify(Cell)){Fail(TEXT("gpu_resident_row_identical"));return;}
        // Persist the real GPU-mapped row, not the expected CPU texels. This
        // bounded private evidence can reconstruct the exact accepted source
        // triangles and world-space projected alpha coverage offline.
        if(S.Receipts>=1024){Fail(TEXT("private_gpu_receipt_capacity"));return;}
        const auto& P=S.Pending.Place;
        const FString RowName=FString::Printf(TEXT("SharedSwardGPU_%016llx_%06u.bin"),P.Id,S.Pending.Generation);
        const FString RowFile=FPaths::ProjectSavedDir()/RowName;TArray<uint8> ActualRow;
        const auto* Bytes=reinterpret_cast<const uint8*>(Read->Bytes.data()+S.Pending.Row*G::Width);
        ActualRow.Append(Bytes,int32(G::Width*sizeof(G::Pixel)));
        if(IFileManager::Get().FileExists(*RowFile)||!FFileHelper::SaveArrayToFile(ActualRow,*RowFile)){Fail(TEXT("private_gpu_row_receipt"));return;}
        const FString RowSHA=FSHA1::HashBuffer(ActualRow.GetData(),ActualRow.Num()).ToString().ToLower();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ROW id=%016llx generation=%u variant=%u row=%u x_m=%.12f y_m=%.12f z_m=%.12f yaw=%.12f actual_gpu_sha1=%s file=%s accepted=%u actual_bottom_max_cm=%.9f actual_nominal_max_cm=%.9f"),
            P.Id,S.Pending.Generation,P.Variant,S.Pending.Row,P.X,P.Y,P.Z,P.Yaw,*RowSHA,*RowName,unsigned(S.Pending.Accepted.size()),S.MaxBottomRayCm,S.MaxNominalRayCm);
        ++S.Receipts;
        G::RowLease Lease{S.Pending.Place.Id,S.Pending.Generation,S.Verified,unsigned(S.Pending.Accepted.size()),true,false};
        if(!G::Commit(Lease,S.Pending.Generation,S.Pending.Place.Id)){Fail(TEXT("actual_row_lease"));return;}
        }else{
            G::OwnerUploadLease Lease{S.Pending.Place.Id,S.Pending.Generation,S.Verified,unsigned(S.Pending.Accepted.size()),true,true,false};
            if(!G::CommitOwnerUpload(Lease,S.Pending.Generation,S.Pending.Place.Id)){Fail(TEXT("owner04_actual_root_lease"));return;}
        }
        S.RetiredTexture.Reset(S.VisibleTexture.Get());S.RetiredFrame=GFrameCounter;
        S.VisibleTexture.Reset(Tex);S.MID->SetTextureParameterValue(TEXT("StudioRootSeatAtlas"),Tex);
        UTexture* Actual=nullptr;if(!S.MID->GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioRootSeatAtlas"))),Actual)||Actual!=Tex){Fail(TEXT("texture_parameter_live"));return;}
        const double OldDistance=S.Victim.Id?Follow::Distance(S.Cells[S.Victim.Row].Place,Walker.X,Walker.Y):0.;
        const double NewDistance=Follow::Distance(S.Pending.Place,Walker.X,Walker.Y);
        const auto Replacement=S.Victim;
        S.Cells[S.Pending.Row]=MoveTemp(S.Pending);if(!S.UpdateGroups(Owner,Surface)){Fail(TEXT("registered_hism_readback"));return;}S.RetiredFence.BeginFence();
        if(Replacement.Id){
            S.Tried.erase(Replacement.Id);
            const auto& NewCell=S.Cells[Replacement.Row];
            if(S.AttendedOwner04){UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_OWNER04_FOLLOW_COMMIT old_id=%016llx old_generation=%u new_id=%016llx new_generation=%u row=%u old_distance_m=%.6f new_distance_m=%.6f root_rays=%u render_fence=1 verified_texture_binding=1 old_texture_retained=1 actual_hism=1 gpu_readback=0"),Replacement.Id,Replacement.Generation,NewCell.Place.Id,NewCell.Generation,Replacement.Row,OldDistance,NewDistance,2*S.Verified);}
            else{UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_FOLLOW_COMMIT old_id=%016llx old_generation=%u new_id=%016llx new_generation=%u row=%u old_distance_m=%.6f new_distance_m=%.6f gpu_new_row=1 unaffected_rows_exact=1 old_texture_retained=1 actual_hism=1 fence_queued=1"),Replacement.Id,Replacement.Generation,NewCell.Place.Id,NewCell.Generation,Replacement.Row,OldDistance,NewDistance);}
        }
        if(S.AttendedOwner04){if(HanamiPreview04Smoke())UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_OWNER04_COMMIT actual_root_rays=%u render_resource=1 render_fence=1 verified_texture_binding=1 gpu_readback=0 native_vertex_sample=NOT_RUN"),2*S.Verified);}
        else UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_GPU actual_rgba32f_readback=1 whole_resident_rows=1 actual_root_rays=%u verified_texture_binding=1 native_vertex_sample=NOT_RUN optical=0"),2*S.Verified);
        S.ResetPending();return;
    }
    if(S.RetiredTexture.Get()||Now<S.NextPlan)return;S.NextPlan=Now+.5;
    const FIntPoint Focus(int32(std::floor(Walker.X/A::TileM)),int32(std::floor(Walker.Y/A::TileM)));
    unsigned ActualTriangles=0;G::TileTriangleMap ActualBroad;
    std::set<uint64> ResidentIds;for(const auto& Cell:S.Cells)if(Cell.Valid)ResidentIds.insert(Cell.Place.Id);
    unsigned Free=G::MaxCells;for(unsigned Row=0;Row<G::MaxCells;++Row)if(!S.Cells[Row].Valid){Free=Row;break;}Follow::Victim Victim;
    if(Free==G::MaxCells&&S.FollowPlayer){Victim=Follow::Select(S.Cells,Walker.X,Walker.Y);Free=Victim.Row;}
    if(Free==G::MaxCells||S.Generation>=G::MaxGeneration)return;
    for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){const auto Key=Focus+FIntPoint(X,Y);const auto I=S.BaseTriangles.find({Key.X,Key.Y});if(I!=S.BaseTriangles.end()){ActualBroad.insert(*I);ActualTriangles+=I->second;}}
    ActualTriangles=S.SharedBroadTotal(ActualTriangles);
    G::O::RootIndex Across;
    if(!S.FollowPlayer)for(const auto& Cell:S.Cells)if(Cell.Valid)for(const auto& Root:Cell.Accepted){const std::vector<G::O::Point> Pair{{Root.NominalX,Root.NominalY},{Root.BottomX,Root.BottomY}};if(!Across.Clears(Pair)){Fail(TEXT("resident_root_spacing"));return;}Across.Add(Pair);}
    TArray<FIntPoint> Work;for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X)Work.Add(Focus+FIntPoint(X,Y));
    Work.Sort([&](const FIntPoint& L,const FIntPoint& R){const double DL=FVector2D::DistSquared(Walker,FVector2D((L.X+.5)*A::TileM,(L.Y+.5)*A::TileM)),DR=FVector2D::DistSquared(Walker,FVector2D((R.X+.5)*A::TileM,(R.Y+.5)*A::TileM));return DL!=DR?DL<DR:L.X!=R.X?L.X<R.X:L.Y<R.Y;});
    unsigned NoStock=0,IncompleteHalo=0,ReadyTiles=0,Cached=0,Filtered=0,Far=0,TileBudget=0,GlobalBudget=0;
    G::Candidate NearestEligible;unsigned ReachBins[6]={};double NearestDistance=0.,NearestEntry=0.,MinimumEntryGap=0.;
    const bool ReachWitness=S.AttendedOwner04&&HanamiPreview04Smoke();
    // Independent actual world-space reach readback; no camera, no selection change.
    const auto ObserveReach=[&](const G::Candidate& P){
        if(!ReachWitness||!P.Id||P.Variant>=G::Exact.size())return;
        const double Distance=Follow::Distance(P,Walker.X,Walker.Y),Entry=G::EntryM(P.Id);
        if(!std::isfinite(Distance))return;
        ++ReachBins[Distance<4.?0:Distance<8.?1:Distance<12.?2:Distance<16.?3:Distance<24.?4:5];
        if(!NearestEligible.Id){NearestEligible=P;NearestDistance=Distance;NearestEntry=Entry;MinimumEntryGap=Distance-Entry;return;}
        MinimumEntryGap=std::min(MinimumEntryGap,Distance-Entry);
        if(Distance<NearestDistance||(Distance==NearestDistance&&P.Id<NearestEligible.Id)){NearestEligible=P;NearestDistance=Distance;NearestEntry=Entry;}
    };
    const auto Status=[&](bool Selected){if(Now<S.NextStatus&&!Selected)return;
        if(ReachWitness)UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_OWNER04_REACH walker_m=%.6f,%.6f observed_tiles=%u complete=%d nearest_id=%016llx nearest_m=%.6f,%.6f distance_m=%.6f entry_m=%.6f min_entry_gap_m=%.6f histogram_lt4_lt8_lt12_lt16_lt24_ge24=%u,%u,%u,%u,%u,%u"),Walker.X,Walker.Y,ReadyTiles,int32(!Selected&&ReadyTiles==9),NearestEligible.Id,NearestEligible.X,NearestEligible.Y,NearestDistance,NearestEntry,MinimumEntryGap,ReachBins[0],ReachBins[1],ReachBins[2],ReachBins[3],ReachBins[4],ReachBins[5]);
        S.NextStatus=Now+2.;UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_DISCOVERY_STATUS focus=%d,%d near=%d trees=%d stock=%u broad_triangles=%u residual_triangles=%u no_stock=%u incomplete_halo=%u ready_tiles=%u cached_candidates=%u already_tried_or_resident=%u out_of_range=%u tile_budget=%u global_budget=%u selected=%d"),Focus.X,Focus.Y,S.Near.Num(),S.Trees.Num(),unsigned(ActualBroad.size()),ActualTriangles,G::Residual(ActualTriangles).SourceTriangles,NoStock,IncompleteHalo,ReadyTiles,Cached,Filtered,Far,TileBudget,GlobalBudget,int32(Selected));};
    for(const FIntPoint Key:Work){
        if(!ActualBroad.count({Key.X,Key.Y})){++NoStock;continue;}
        std::vector<A::Placement> Plants,Crowns,Midstory;bool Complete=true;
        for(int DY=-1;DY<=1;++DY)for(int DX=-1;DX<=1;++DX){const FIntPoint K=Key+FIntPoint(DX,DY);const auto* N=S.Near.Find(K);const auto* T=S.Trees.Find(K);if(!N||!T){Complete=false;continue;}
            Plants.insert(Plants.end(),N->begin(),N->end());S.AddTravelPlants(K,Plants);for(const auto& P:*T){Plants.push_back(P);if(A::Mature(P.Kind))Crowns.push_back(P);else if(P.Group==A::Assembly::Midstory)Midstory.push_back(P);}}
        if(!Complete){++IncompleteHalo;continue;}++ReadyTiles;
        const auto Light=[&](double PX,double PY,const A::Site& Site){return A::GroundLightAt(PX,PY,Site,Metrics,Crowns,Midstory);};
        const auto Patch=[&](double PX,double PY){return SwardPatch(PX,PY,Seed);};
        const FVector2D Forward(FMath::Cos(FMath::DegreesToRadians(SpawnYaw)),FMath::Sin(FMath::DegreesToRadians(SpawnYaw)));
        const auto Lane=[&](double PX,double PY,double R){return SwardLane(PX,PY,R,Spawn,Forward);};
        G::Clearance Clear(Plants,Metrics);
        const auto BladeClear=[&](double PX,double PY,double R){return Lane(PX,PY,R)&&Clear.Blade(PX,PY,R);};
        const auto RootClear=[&](double PX,double PY,double R){return Lane(PX,PY,R)&&Clear.Root(PX,PY,R);};
        if(!S.Candidates.Contains(Key)){G::DiscoverStats D;auto Discover=G::Discover(Key.X,Key.Y,Seed,S.Data,Sample,Light,Patch,BladeClear,&D);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_DISCOVER tile=%d,%d considered=%u map_inactive=%u grass_absent=%u light_rejected=%u physical_rejected=%u clearance_rejected=%u nonfinite=%u accepted=%u source_invalid=%d"),Key.X,Key.Y,D.Considered,D.MapInactive,D.GrassAbsent,D.LightRejected,D.PhysicalRejected,D.ClearanceRejected,D.Nonfinite,D.Accepted,int32(D.SourceInvalid));S.Candidates.Add(Key,MoveTemp(Discover));}
        auto Rows=*S.Candidates.Find(Key);Cached+=unsigned(Rows.size());const auto Before=Rows.size();Rows.erase(std::remove_if(Rows.begin(),Rows.end(),[&](const auto& P){return S.Tried.count(P.Id)||ResidentIds.count(P.Id)||(Victim.Id&&!Follow::Improves(S.Cells[Victim.Row].Place,P,Walker.X,Walker.Y));}),Rows.end());Filtered+=unsigned(Before-Rows.size());if(ReachWitness)for(const auto& Candidate:Rows)ObserveReach(Candidate);
        const auto Limit0=G::Residual(ActualTriangles);auto Limit=Limit0;G::Budget Used;
        auto TileUsed=ActualBroad;for(const auto& Cell:S.Cells)if(Cell.Valid&&(!Victim.Id||Cell.Row!=Victim.Row)){if(!G::Spend(Used,Limit0,Cell.Place.Variant)){Fail(TEXT("aggregate_budget"));return;}TileUsed[{Cell.Place.TileX,Cell.Place.TileY}]+=Cell.SubmittedTriangles;}
        Limit.Cells-=Used.Cells;Limit.SourceTriangles-=Used.SourceTriangles;Limit.SourceRoots-=Used.SourceRoots;
        G::SelectStats D;const auto Selected=G::Select(MoveTemp(Rows),{},Walker.X,Walker.Y,Limit,TileUsed,&D);Far+=D.InvalidOrFar;TileBudget+=D.TileBudget;GlobalBudget+=D.GlobalBudget;if(Selected.empty())continue;Status(true);
        const auto& P=Selected.front();S.Tried.insert(P.Id);
        if(S.FollowPlayer){
            const double SnapshotStart=FPlatformTime::Seconds();
            // Stable order identical to the synchronous root index loop.
            std::vector<C::RootSeat> ResidentRoots;
            for(const auto& Cell:S.Cells)if(Cell.Valid)ResidentRoots.insert(ResidentRoots.end(),Cell.Accepted.begin(),Cell.Accepted.end());
            S.PlanPlace=P;S.PlanVictim=Victim;S.PlanFocus=Focus;S.PlanBroad=ActualBroad;S.PlanInvalid=false;
            const auto* Source=&S.Source[P.Variant];const unsigned PlanGeneration=++S.Generation;
            // Source is immutable after Begin. DrainPlan precedes destruction;
            // caller's sampler captures the frozen Run by value (not its stack).
            S.Planned=Async(EAsyncExecution::ThreadPool,[Source,P,Free,PlanGeneration,Seed,Spawn,SpawnYaw,Metrics,Sample,Plants=MoveTemp(Plants),Crowns=MoveTemp(Crowns),Midstory=MoveTemp(Midstory),ResidentRoots=MoveTemp(ResidentRoots)](){
                FPreparedSwardPlan Result;const double IndexStart=FPlatformTime::Seconds();G::O::RootIndex Roots;
                for(const auto& Root:ResidentRoots){const std::vector<G::O::Point> Pair{{Root.NominalX,Root.NominalY},{Root.BottomX,Root.BottomY}};if(!Roots.Clears(Pair)){Result.RootSpacingOK=false;return Result;}Roots.Add(Pair);}
                const auto JobLight=[&](double PX,double PY,const A::Site& Site){return A::GroundLightAt(PX,PY,Site,Metrics,Crowns,Midstory);};
                const auto JobPatch=[&](double PX,double PY){return SwardPatch(PX,PY,Seed);};
                const FVector2D JobForward(FMath::Cos(FMath::DegreesToRadians(SpawnYaw)),FMath::Sin(FMath::DegreesToRadians(SpawnYaw)));
                const auto JobLane=[&](double PX,double PY,double R){return SwardLane(PX,PY,R,Spawn,JobForward);};
                G::Clearance JobClear(Plants,Metrics);
                const auto JobBladeClear=[&](double PX,double PY,double R){return JobLane(PX,PY,R)&&JobClear.Blade(PX,PY,R);};
                const auto JobRootClear=[&](double PX,double PY,double R){return JobLane(PX,PY,R)&&JobClear.Root(PX,PY,R);};
                const double PlanStart=FPlatformTime::Seconds();Result.IndexMs=1000.*(PlanStart-IndexStart);
                Result.Seat=G::Build(*Source,P,Free,PlanGeneration,true,Sample,JobLight,JobPatch,JobBladeClear,JobRootClear,Roots);
                Result.PlanMs=1000.*(FPlatformTime::Seconds()-PlanStart);return Result;
            });
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_ASYNC issue frame=%llu id=%016llx generation=%u snapshot_ms=%.3f max_jobs=1 native_rays_unchanged=1"),GFrameCounter,P.Id,PlanGeneration,1000.*(FPlatformTime::Seconds()-SnapshotStart));
            return;
        }
        const double Start=FPlatformTime::Seconds();S.Pending=G::Build(S.Source[P.Variant],P,Free,++S.Generation,true,Sample,Light,Patch,BladeClear,RootClear,Across);
        if(S.Pending.Valid&&Victim.Id){S.Victim=Victim;UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_FOLLOW_STAGE old_id=%016llx old_generation=%u new_id=%016llx new_generation=%u row=%u old_still_visible=1"),Victim.Id,Victim.Generation,P.Id,S.Generation,Free);}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_PLAN id=%016llx variant=%u valid=%d accepted=%u source_triangles=%u rejected_habitat=%u rejected_clearance=%u rejected_residual=%u rejected_spacing=%u plan_ms=%.3f"),P.Id,P.Variant,int32(S.Pending.Valid),unsigned(S.Pending.Accepted.size()),S.Source[P.Variant].Triangles,S.Pending.HabitatRejected,S.Pending.ClearanceRejected,S.Pending.ResidualRejected,S.Pending.SpacingRejected,1000.*(FPlatformTime::Seconds()-Start));
        return;
    }
    Status(false);
}
bool FStudioSharedSward::Witness(UWorld* World,const FVector2D& WindOwner,const FVector2D& LocalM,int32 Station,bool Field)const{
    if(!State)return true;const auto& S=*State;if(S.AttendedOwner04||S.Failed||S.Dirty)return false;
    auto* WindCollection=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));
    auto* WindLive=World&&WindCollection?World->GetParameterCollectionInstance(WindCollection):nullptr;FLinearColor ActualWind;
    if(!WindLive||!WindLive->GetVectorParameterValue(FName(TEXT("WindVelocity")),ActualWind)||FVector2D::Distance(WindOwner,FVector2D(ActualWind.R,ActualWind.G))>.03)return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_WIND field=%d station=%d frame=%llu owner_mps=%.9f,%.9f actual_mpc_mps=%.9f,%.9f actual_live_owner=1 optical=0"),int32(Field),Station,GFrameCounter,WindOwner.X,WindOwner.Y,double(ActualWind.R),double(ActualWind.G));

    unsigned Units=0,Roots=0,Triangles=0,NearUnits=0,NearRoots=0;
    for(unsigned V=0;V<2;++V){
        const auto* Group=S.Groups[V].Get();int32 Index=0;
        for(const auto& Cell:S.Cells)if(Cell.Valid&&Cell.Place.Variant==V){
            if(!Group||!Group->IsRegistered()||!Group->IsVisible()||Group->GetMaterial(0)!=S.MID.Get()||Group->GetStaticMesh()!=S.Meshes[V].Get())return false;
            FTransform Actual;const auto& CD=Group->PerInstanceSMCustomData;
            if(!Group->GetInstanceTransform(Index,Actual,false)||!Actual.Equals(Pose(Cell.Place),.001)||!CD.IsValidIndex(2*Index+1)||CD[2*Index]!=float(Cell.Row)||CD[2*Index+1]!=float(Cell.Generation))return false;
            ++Index;++Units;Roots+=unsigned(Cell.Accepted.size());Triangles+=Cell.SubmittedTriangles;
            const double D=std::hypot(Cell.Place.X-LocalM.X,Cell.Place.Y-LocalM.Y);if(D<6.){++NearUnits;NearRoots+=unsigned(Cell.Accepted.size());}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_STATION_CELL field=%d station=%d frame=%llu id=%016llx generation=%u row=%u variant=%u distance_m=%.9f actual_pose=1 actual_custom_data=1"),int32(Field),Station,GFrameCounter,Cell.Place.Id,Cell.Generation,Cell.Row,V,D);
        }
        if((Group&&Index!=Group->GetInstanceCount())||(!Group&&Index))return false;
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHARED_SWARD_STATION field=%d station=%d frame=%llu x_m=%.9f y_m=%.9f actual_units=%u actual_roots=%u source_triangles=%u near_units_6m=%u near_roots_6m=%u staged=%d optical=0"),int32(Field),Station,GFrameCounter,LocalM.X,LocalM.Y,Units,Roots,Triangles,NearUnits,NearRoots,int32(S.Pending.Valid));
    return true;
}
bool FStudioSharedSward::StripWitness(const AActor& Owner,UPrimitiveComponent& Surface,const HanamiMeadowStripDiagnostic::Strip& Strip,
    const FVector2D& StationM,int32 Station,const FVector2D& Spawn,double SpawnYaw,uint64 Seed,
    const A::CrownMetrics& Metrics,const TFunction<A::Site(double,double)>& Sample,
    std::vector<HanamiMeadowStripDiagnostic::RootRecord> Roots,bool OrdinaryComplete)const{
    namespace D=HanamiMeadowStripDiagnostic;namespace B=HanamiBroadField;namespace E=HanamiMeadowEcotone;
    if(!State||State->AttendedOwner04||State->Failed||State->Dirty||!State->FollowPlayer||!Strip.Valid||Station<0||Station>=5||!Surface.IsRegistered()||Surface.GetOwner()!=&Owner)return false;
    const auto& S=*State;const FVector2D Forward(FMath::Cos(FMath::DegreesToRadians(SpawnYaw)),FMath::Sin(FMath::DegreesToRadians(SpawnYaw)));
    // 64 fixed, half-square-metre grid points, grouped by actual signed tile;
    // reuse the very same committed plan halo and root/clearance functions.
    struct FSample{unsigned Bin,Sub;D::Point P;};TMap<FIntPoint,TArray<FSample>> Tiles;
    for(unsigned I=0;I<D::Bins;++I)for(unsigned J=0;J<D::SamplesPerBin;++J){const auto P=D::Sample(Strip,I,J);Tiles.FindOrAdd(FIntPoint(int32(std::floor(P.X/A::TileM)),int32(std::floor(P.Y/A::TileM)))).Add(FSample{I,J,P});}
    if(Tiles.Num()>6)return false;
    std::array<unsigned,D::Bins> Known{},AtlasOpportunity{},BroadOpportunity{},Wet{},Shade{},PhysicalReject{},ClearanceReject{};
    unsigned Rays=0,Unknown=0;
    for(const auto& Pair:Tiles){
        const FIntPoint Key=Pair.Key;std::vector<A::Placement> Plants,Crowns,Midstory;
        bool Complete=true;
        for(int DY=-1;DY<=1;++DY)for(int DX=-1;DX<=1;++DX){
            const FIntPoint K=Key+FIntPoint(DX,DY);const auto* N=S.Near.Find(K);const auto* T=S.Trees.Find(K);
            if(!N||!T){Complete=false;continue;}
            Plants.insert(Plants.end(),N->begin(),N->end());
            for(const auto& P:*T){Plants.push_back(P);if(A::Mature(P.Kind))Crowns.push_back(P);else if(P.Group==A::Assembly::Midstory)Midstory.push_back(P);}
        }
        G::Clearance Clear(Plants,Metrics);const auto* CenterPlan=S.Near.Find(Key);
        for(const auto& V:Pair.Value){
            const double X=V.P.X,Y=V.P.Y;const auto H=Sample(X,Y);double Contact=-1.;FVector GroundWorld=FVector::ZeroVector;
            if(H.Valid&&std::isfinite(H.HeightM)){
                const FVector Floor=Owner.GetActorTransform().TransformPosition(FVector(X*100.,Y*100.,H.HeightM*100.));FHitResult Hit;
                if(Surface.LineTraceComponent(Hit,Floor+FVector(0,0,200.),Floor-FVector(0,0,200.),FCollisionQueryParams::DefaultQueryParam)&&Hit.GetComponent()==&Surface){Contact=FVector::Dist(Floor,Hit.ImpactPoint);GroundWorld=Hit.ImpactPoint;++Rays;}
            }
            const bool KnownPoint=Complete&&CenterPlan&&H.Valid&&Contact>=0.&&Contact<=1.5;
            if(!KnownPoint){++Unknown;UE_LOG(LogTemp,Display,TEXT("STUDIO_MEADOW_STRIP_SAMPLE station=%d bin=%u sample=%u x_m=%.9f y_m=%.9f known=0 halo=%d valid=%d contact_cm=%.9f"),Station,V.Bin,V.Sub,X,Y,int32(Complete),int32(H.Valid),Contact);continue;}
            ++Known[V.Bin];
            const double Light=A::GroundLightAt(X,Y,H,Metrics,Crowns,Midstory),Patch=SwardPatch(X,Y,Seed);
            const bool Dry=!H.Wet&&!H.Channel&&H.WaterDepthM<=.001,AtlasHabitat=G::Habitat(H,Light,Patch);
            const bool CenterClear=SwardLane(X,Y,.004,Spawn,Forward)&&Clear.Blade(X,Y,.004),HeelClear=Clear.Root(X,Y,.004);
            const bool Atlas=AtlasHabitat&&CenterClear;
            bool Parent=false;
            for(const auto& P:*CenterPlan)if(P.Kind==A::Role::Grass&&P.Group==A::Assembly::GroundMass&&P.GroundCanopyLight>=.60&&std::hypot(P.X-X,P.Y-Y)<E::ParentReachM){Parent=true;break;}
            const double BroadScore=E::OpenOpportunity(H,Light,A::Region(X,Y,7.,Seed,0xbfa001ull));
            const bool Broad=Metrics.HanamiBroadField&&Metrics.HanamiMeadowEcotone&&Metrics.HanamiMeadowIrregular&&Metrics.HanamiMeadowV9&&Metrics.CC0Production&&B::PilotTile(Key.X,Key.Y,Metrics.HanamiBroadFieldX,Metrics.HanamiBroadFieldY)&&Parent&&A::Safe(H,.40,1.4)&&BroadScore>=E::OpenMinimumOpportunity;
            AtlasOpportunity[V.Bin]+=Atlas;BroadOpportunity[V.Bin]+=Broad;Wet[V.Bin]+=!Dry;Shade[V.Bin]+=Dry&&Light<G::MinLight;
            PhysicalReject[V.Bin]+=Dry&&Light>=G::MinLight&&!AtlasHabitat;ClearanceReject[V.Bin]+=AtlasHabitat&&!CenterClear;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_MEADOW_STRIP_SAMPLE station=%d bin=%u sample=%u x_m=%.9f y_m=%.9f known=1 halo=1 valid=1 contact_cm=%.9f height_m=%.9f ground_world_cm=%.9f,%.9f,%.9f wet=%d channel=%d depth_m=%.9f slope=%.9f rock=%.9f moisture=%.9f exposure=%.9f canopy=%.9f crown_light=%.9f patch=%.9f map_active=%d map_grass=%.9f atlas_habitat=%d atlas_center_clear=%d atlas_heel_center_clear=%d atlas_discover_eligible=%d broad_opportunity=%.9f broad_parent=%d broad_center_eligible=%d full_blade_seat=0 optical=0"),
                Station,V.Bin,V.Sub,X,Y,Contact,H.HeightM,GroundWorld.X,GroundWorld.Y,GroundWorld.Z,int32(H.Wet),int32(H.Channel),H.WaterDepthM,H.Slope,H.RockPotential,H.Moisture,H.Exposure,H.CanopyPotential,Light,Patch,int32(H.Biome.Active),H.Biome.Grass,int32(AtlasHabitat),int32(CenterClear),int32(HeelClear),int32(Atlas),BroadScore,int32(Parent),int32(Broad));
        }
    }
    // Native HISM custom data, transforms, exact actual GPU rows and root
    // physical rays were just verified by Witness in this same settled frame.
    // Root positions from the committed accepted row only; never Pending.
    for(const auto& C:S.Cells)if(C.Valid){
        unsigned Count=0;
        for(const auto& R:C.Accepted)if(D::Bin(Strip,{R.BottomX,R.BottomY})>=0){
            Roots.push_back({C.Place.Id,C.Generation,R.Ordinal,std::uint32_t(D::Kind::AtlasBlade),C.Place.Variant,R.BottomX,R.BottomY,R.BottomZ,-1.,-1.});++Count;
        }
        if(Count)UE_LOG(LogTemp,Display,TEXT("STUDIO_MEADOW_STRIP_ATLAS_CELL station=%d id=%016llx generation=%u row=%u variant=%u strip_root_count=%u whole_row_accepted=%u raw_whole_source_alpha_m2=%.9f actual_committed_gpu_row=1 optical=0"),Station,C.Place.Id,C.Generation,C.Row,C.Place.Variant,Count,unsigned(C.Accepted.size()),G::Exact[C.Place.Variant].MaskedTopUnionM2);
    }
    std::sort(Roots.begin(),Roots.end(),[](const D::RootRecord& L,const D::RootRecord& R){return std::tie(L.Role,L.Id,L.Generation,L.Ordinal)<std::tie(R.Role,R.Id,R.Generation,R.Ordinal);});
    std::array<D::BinStock,D::Bins> Stock{};if(!D::Summarize(Strip,Roots,Stock))return false;
    const uint32 Header[3]={0x3153474du,1u,uint32(Roots.size())};TArray<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(Header),int32(sizeof(Header)));
    if(!Roots.empty())Bytes.Append(reinterpret_cast<const uint8*>(Roots.data()),int32(Roots.size()*sizeof(D::RootRecord)));
    const FString Name=FString::Printf(TEXT("StudioMeadowStrip_%02d.bin"),Station),File=FPaths::ProjectSavedDir()/Name;
    if(IFileManager::Get().FileExists(*File)||!FFileHelper::SaveArrayToFile(Bytes,*File))return false;
    TArray<uint8> Readback;if(!FFileHelper::LoadFileToArray(Readback,*File)||Readback!=Bytes)return false;
    const FString SHA=FSHA1::HashBuffer(Readback.GetData(),Readback.Num()).ToString().ToLower();
    const double Area=Strip.LengthM/(double(D::Bins)*double(D::SamplesPerBin));
    for(unsigned I=0;I<D::Bins;++I){
        const auto& R=Stock[I];UE_LOG(LogTemp,Display,TEXT("STUDIO_MEADOW_STRIP_BIN station=%d bin=%u known=%u samples=4 sample_area_m2=%.9f atlas_discover_eligible=%u broad_center_eligible=%u wet=%u shade=%u physical_reject=%u clearance_reject=%u ordinary_or_v9=%u broad=%u habitat_recovery=%u horizon=%u atlas_blades=%u raw_source_projection_known_sum_m2=%.9f raw_projection_unknown=%u native_aabb_envelope_known_sum_m2=%.9f envelope_unknown=%u root_centred_unclipped_sum=1 optical=0"),Station,I,Known[I],Area,AtlasOpportunity[I],BroadOpportunity[I],Wet[I],Shade[I],PhysicalReject[I],ClearanceReject[I],R.Counts[0],R.Counts[1],R.Counts[2],R.Counts[3],R.Counts[4],R.RawProjectionKnownSum,R.RawProjectionUnknown,R.EnvelopeKnownSum,R.EnvelopeUnknown);
    }
    const FTransform OwnerPose=Owner.GetActorTransform();const FVector Origin=OwnerPose.GetLocation(),Scale=OwnerPose.GetScale3D();const FQuat Rotation=OwnerPose.GetRotation();
    UE_LOG(LogTemp,Display,TEXT("STUDIO_MEADOW_STRIP_COMPLETE station=%d frame=%llu station_m=%.9f,%.9f start_m=%.9f,%.9f end_m=%.9f,%.9f length_m=%.9f width_m=1 bins=16 samples=64 ground_rays=%u unknown_samples=%u ordinary_complete=%d records=%u bytes=%d root_file=%s sha1=%s actual_committed=1 fixed_route=1 actor_origin_cm=%.9f,%.9f,%.9f actor_quat=%.12f,%.12f,%.12f,%.12f actor_scale=%.9f,%.9f,%.9f raster_frame_claim=0 optical=0 release=0"),Station,GFrameCounter,StationM.X,StationM.Y,Strip.Start.X,Strip.Start.Y,Strip.End.X,Strip.End.Y,Strip.LengthM,Rays,Unknown,int32(OrdinaryComplete),unsigned(Roots.size()),Readback.Num(),*Name,*SHA,Origin.X,Origin.Y,Origin.Z,Rotation.X,Rotation.Y,Rotation.Z,Rotation.W,Scale.X,Scale.Y,Scale.Z);
    return true;
}
void FStudioSharedSward::End(AActor& Owner){
    if(!State)return;State->DrainPlan();State->ClearGroups(Owner);if(State->CopyQueued||State->RetiredTexture.Get())FlushRenderingCommands();State.Reset();
}
}
