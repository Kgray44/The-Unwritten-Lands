#include "StudioBermudaTrialNative.h"
#include "StudioBermudaAlphaEdge.h"
#include "BermudaTrialSources.h"
#include "BermudaMicroPatchSources.h"
#include "BermudaOrganicBeds.h"
#include "BermudaPlanFingerprint.h"
#include "BermudaFeatheredSources.h"
#include "OpenBladeGapSources.h"
#include "BermudaMediumSwardSources.h"
#include "StudioRoute.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "StaticMeshResources.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Components/StaticMeshComponent.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif

namespace WildwoodStudio
{
namespace {
using namespace Ecology::BermudaSeat;
constexpr TCHAR MeshPath[]=TEXT("/Game/Foundry/StudioMeadowPrototype/BermudaPatch/SM_BermudaPatchRootUV_CPU.SM_BermudaPatchRootUV_CPU");
constexpr TCHAR MaterialPath[]=TEXT("/Game/Foundry/StudioMeadowPrototype/grass_bermuda_01/Materials/M_grass_bermuda_01_RootWind.M_grass_bermuda_01_RootWind");
constexpr const TCHAR* ExactFiles[]={
 TEXT("Content/Foundry/StudioMeadowPrototype/BermudaPatch/SM_BermudaPatchRootUV_CPU.uasset"),
 TEXT("Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Materials/M_grass_bermuda_01_RootWind.uasset"),
 TEXT("Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/T_ARM.uasset"),
 TEXT("Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/T_Alpha.uasset"),
 TEXT("Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/T_Diffuse.uasset"),
 TEXT("Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/T_NormalDX.uasset"),
 TEXT("Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset")};
bool Match(const FString& Path,const TCHAR* Expected)
{
    TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
    uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
}
bool Scope(AActor& Owner,FString& Dir)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();
    if(!Owner.HasAuthority()||!Visiting(Owner.GetWorld())||LocalPreviewRequested()||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("WildwoodStudioCoverage"))||
       !FParse::Param(Args,TEXT("StudioCC0Production"))||!FParse::Param(Args,TEXT("StudioSeatWitness"))||!FParse::Param(Args,TEXT("WildwoodStudioGroundTrial"))||!FParse::Param(Args,TEXT("StudioReferenceVolume"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||
       !FParse::Param(Args,TEXT("WaymarkTest"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    if(!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Bermuda-")))return false;
    for(const TCHAR* Flag:{TEXT("WildwoodStudioReview"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioGroundArtTrial"),TEXT("StudioCanopyGroundResponse"),TEXT("StudioGrassSwardPilot"),TEXT("StudioGrassSwardLush"),TEXT("StudioFernNaturalScale"),TEXT("StudioMossColonies"),TEXT("StudioSlopePockets"),TEXT("StudioSlopeShelves"),TEXT("StudioLitterDrifts"),TEXT("StudioCC0AssetsReview"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioMaterialMatched"),TEXT("StudioTemporal1600"),TEXT("StudioRockShelfReliefTrial"),TEXT("StudioShrub03OpticalWitness"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioFernTransmissionTrial"),TEXT("StudioFernTransmissionMotion"),TEXT("StudioControlledGustFront"),TEXT("StudioControlledGustStrong"),TEXT("StudioWaveActionPreview"),TEXT("StudioWaveActionLinearSeed"),TEXT("StudioControlledGustDetail"),TEXT("StudioGustSurfaceBuffer"),TEXT("StudioFernMotionBuffer"),TEXT("StudioGroundAccentMacro"),TEXT("StudioGroundAccentMotion"),TEXT("StudioWaterWeatherWitness"),TEXT("StudioWaterGustSeries"),TEXT("StudioGustStreamlineWitness"),TEXT("StudioTileableRockTrial"),TEXT("StudioTileableRockWitness"),TEXT("StudioShelfTileableRockPair"),TEXT("StudioSteepSlopeMaterial"),TEXT("StudioSteepSlopeMaterialV2"),TEXT("StudioSteepSlopeMaterialV3"),TEXT("WildwoodStudioWaterOpticsTrial"),TEXT("WildwoodStudioWaterOpticsV2Trial"),TEXT("WildwoodStudioWaterOpticsV3Trial"),TEXT("WildwoodStudioWaterLocalAirTrial"),TEXT("WildwoodStudioWaterLocalAirSpectrumTrial"),TEXT("WildwoodStudioWaterPixelFootprintTrial"),TEXT("StudioReferenceKey"),TEXT("StudioReferenceGrade"),TEXT("StudioWoodOcclusionTrial"),TEXT("StudioTransportSequence")})if(FParse::Param(Args,Flag))return false;
    FString DiagnosticBuffer;if(FParse::Value(Args,TEXT("StudioGustSurfaceBuffer="),DiagnosticBuffer)||FParse::Value(Args,TEXT("StudioFernMotionBuffer="),DiagnosticBuffer))return false;
    if(FParse::Param(Args,TEXT("StudioShrubMotionBuffer"))||FParse::Value(Args,TEXT("StudioShrubMotionBuffer="),DiagnosticBuffer)||FParse::Param(Args,TEXT("StudioShrubStemBearing"))||FParse::Value(Args,TEXT("StudioShrubStemBearing="),DiagnosticBuffer))return false;
    return true;
#else
    (void)Owner;(void)Dir;return false;
#endif
}
bool ReadRootBuffer(UStaticMesh& Art,const RootSet& Source)
{
    const auto* Render=Art.GetRenderData();if(!Render||Render->LODResources.Num()<1)return false;
    const auto& L=Render->LODResources[0];const auto& UV=L.VertexBuffers.StaticMeshVertexBuffer;const auto& Position=L.VertexBuffers.PositionVertexBuffer;
    // Refuse discarded CPU buffers or half precision; do not substitute source model UVs.
    if(uint32(L.GetNumTriangles())!=ExactTriangles||UV.GetNumTexCoords()<3||!UV.GetUseFullPrecisionUVs()||!UV.GetAllowCPUAccess()||!Position.GetAllowCPUAccess()||!UV.GetTexCoordData()||!Position.GetVertexData()||UV.GetNumVertices()!=Position.GetNumVertices())return false;
    TBitArray<> Seen(false,int32(ExactRoots)),Bottom(false,int32(ExactRoots));
    unsigned Corners=0;double MaxRootError=0.,MaxBottomError=0.;
    for(uint32 I=0;I<UV.GetNumVertices();++I){const auto R=UV.GetVertexUV(I,1),H=UV.GetVertexUV(I,2);const auto V=Position.VertexPosition(I);
        if(!FMath::IsFinite(H.X)||!FMath::IsFinite(H.Y)||H.X<0.f||H.X>.153f||H.Y<0.f||H.Y>=1.f)return false;
        const int32 Id=FMath::FloorToInt(H.Y*ExactRoots);if(Id<0||Id>=int32(ExactRoots)||FMath::Abs(double(H.Y)-(Id+.5)/ExactRoots)>2.e-7)return false;
        const auto& Root=Source.Roots[Id];const double Err=FMath::Max(FMath::Abs(double(R.X)-Root.X),FMath::Abs(double(R.Y)-Root.Y));
        if(!FMath::IsFinite(Err)||Err>2.e-7||FMath::Abs(double(V.Z)*.01-double(H.X))>2.e-7)return false;
        Seen[Id]=true;MaxRootError=FMath::Max(MaxRootError,Err);++Corners;
        if(H.X==0.f){const double D=FMath::Max(FMath::Abs(double(V.X)*.01-Root.BottomX),FMath::Abs(double(V.Y)*.01-Root.BottomY));if(!FMath::IsFinite(D)||D>2.e-7)return false;Bottom[Id]=true;MaxBottomError=FMath::Max(MaxBottomError,D);}
    }
    for(int32 I=0;I<int32(ExactRoots);++I)if(!Seen[I]||!Bottom[I])return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_RENDER_UV triangles=%u vertices=%u roots=%u bottoms=%u uv_error_m=%.9f bottom_error_m=%.9f actual_cpu_render_buffer=1 optical_motion=0"),ExactTriangles,Corners,ExactRoots,ExactRoots,MaxRootError,MaxBottomError);
    return true;
}
template<unsigned Denominator=ExactRoots>
bool ReadNativeAlternativeBuffer(UStaticMesh& Art,const Ecology::BermudaMicroPatch::SourcePart& Part,uint32& Vertices,double& MaxUV,double& MaxBottom,double HeightLimit=.153f)
{
      const auto* Render=Art.GetRenderData();if(!Render||Render->LODResources.Num()!=1)return false;
      const auto& L=Render->LODResources[0];const auto& UV=L.VertexBuffers.StaticMeshVertexBuffer;const auto& Positions=L.VertexBuffers.PositionVertexBuffer;
      if(uint32(L.GetNumTriangles())!=Part.Triangles||!L.IndexBuffer.GetAllowCPUAccess()||UV.GetNumTexCoords()<3||!UV.GetUseFullPrecisionUVs()||!UV.GetAllowCPUAccess()||!Positions.GetAllowCPUAccess()||!UV.GetTexCoordData()||!Positions.GetVertexData()||UV.GetNumVertices()!=Positions.GetNumVertices())return false;
      std::array<const Ecology::BermudaMicroPatch::Root*,Denominator> RootById{};TBitArray<> Seen(false,int32(Denominator)),Bottom(false,int32(Denominator)),CornerSeen(false,int32(Denominator));
      for(const auto& Root:Part.Roots){if(Root.OriginalOrdinal>=Denominator||RootById[Root.OriginalOrdinal])return false;RootById[Root.OriginalOrdinal]=&Root;}
      TArray<int32> Ordinals;Ordinals.SetNumUninitialized(int32(UV.GetNumVertices()));
      MaxUV=0.;MaxBottom=0.;
      for(uint32 I=0;I<UV.GetNumVertices();++I){
        const auto R=UV.GetVertexUV(I,1),H=UV.GetVertexUV(I,2);const auto P=Positions.VertexPosition(I);
        if(!FMath::IsFinite(H.X)||!FMath::IsFinite(H.Y)||H.X<0.f||H.X>HeightLimit||H.Y<0.f||H.Y>=1.f)return false;
        const int32 Ord=FMath::FloorToInt(H.Y*Denominator);if(Ord<0||Ord>=int32(Denominator)||!RootById[Ord]||FMath::Abs(double(H.Y)-(Ord+.5)/Denominator)>2.e-7)return false;
        const auto& Root=RootById[Ord]->Local;const double E=FMath::Max(FMath::Abs(double(R.X)-Root.X),FMath::Abs(double(R.Y)-Root.Y));
        if(!FMath::IsFinite(E)||E>2.e-7||FMath::Abs(double(P.Z)*.01-double(H.X))>2.e-7||std::hypot(double(P.X)*.01,double(P.Y)*.01)>Part.StaticRadiusM+2.e-7)return false;
        Ordinals[I]=Ord;Seen[Ord]=true;MaxUV=FMath::Max(MaxUV,E);
        if(H.X==0.f){const double B=FMath::Max(FMath::Abs(double(P.X)*.01-Root.BottomX),FMath::Abs(double(P.Y)*.01-Root.BottomY));if(!FMath::IsFinite(B)||B>2.e-7)return false;Bottom[Ord]=true;MaxBottom=FMath::Max(MaxBottom,B);}
      }
      const auto Indices=L.IndexBuffer.GetArrayView();if(Indices.Num()!=int32(3*Part.Triangles))return false;
      for(int32 I=0;I<Indices.Num();I+=3){const uint32 A=Indices[I],B=Indices[I+1],C=Indices[I+2];if(A>=uint32(Ordinals.Num())||B>=uint32(Ordinals.Num())||C>=uint32(Ordinals.Num())||Ordinals[A]!=Ordinals[B]||Ordinals[A]!=Ordinals[C])return false;CornerSeen[Ordinals[A]]=true;}
      for(int32 I=0;I<int32(Denominator);++I)if(Seen[I]!=(RootById[I]!=nullptr)||Bottom[I]!=Seen[I]||CornerSeen[I]!=Seen[I])return false;
      Vertices=UV.GetNumVertices();return true;
}
// Root index uses actual native tangent-projected horizontal locations. A
// genuine rigid source can still fail 8mm on slopes; do not relax that gate.
// This adapter never reimports or author-writes source assets. It consumes the
// exact approved loaded CPU native mesh and fails closed on lost attributes.
namespace Conforming=Ecology::BermudaConformingSward;
bool DecodeConformingSource(UStaticMesh& Art,const Ecology::BermudaMicroPatch::SourcePart& Part,Conforming::Source& Out)
{
    const auto* Render=Art.GetRenderData();if(!Render||Render->LODResources.Num()!=1)return false;
    const auto& L=Render->LODResources[0];const auto& UV=L.VertexBuffers.StaticMeshVertexBuffer;
    const auto& Pos=L.VertexBuffers.PositionVertexBuffer;const auto& Col=L.VertexBuffers.ColorVertexBuffer;
    if(UV.GetNumTexCoords()!=3||!UV.GetAllowCPUAccess()||!UV.GetUseFullPrecisionUVs()||!Pos.GetAllowCPUAccess()||UV.GetNumVertices()!=Pos.GetNumVertices()||(Col.GetNumVertices()!=0&&(Col.GetNumVertices()!=Pos.GetNumVertices()||!Col.GetVertexData())))return false;
    std::vector<Conforming::Vertex> V;V.reserve(Pos.GetNumVertices());
    for(uint32 I=0;I<Pos.GetNumVertices();++I){const auto P=Pos.VertexPosition(I);const auto N=UV.VertexTangentZ(I),T=UV.VertexTangentX(I);const auto A=UV.GetVertexUV(I,0),B=UV.GetVertexUV(I,1),C=UV.GetVertexUV(I,2);const FColor Color=Col.GetNumVertices()?Col.VertexColor(I):FColor::White;
      Conforming::Vertex X;X.Position={P.X*.01,P.Y*.01,P.Z*.01};X.Normal={N.X,N.Y,N.Z};X.Tangent={T.X,T.Y,T.Z};X.Handedness=N.W>=0.f?1.:-1.;X.Tex={A.X,A.Y};X.RootUV={B.X,B.Y};X.HeightOrdinal={C.X,C.Y};X.Color={Color.R,Color.G,Color.B,Color.A};V.push_back(X);}
    const auto IX=L.IndexBuffer.GetArrayView();std::vector<unsigned> Indices;Indices.reserve(IX.Num());for(int32 I=0;I<IX.Num();++I)Indices.push_back(IX[I]);
    return Conforming::Decode(Part,V,Indices,Out);
}
bool BuildConformingDescription(const Conforming::Mesh& Data,FMeshDescription& MD)
{
    if(Data.Roots.empty()||Data.Vertices.empty()||Data.Indices.empty()||Data.Indices.size()%3)return false;
    FStaticMeshAttributes Attr(MD);Attr.Register();auto Positions=Attr.GetVertexPositions();auto Normals=Attr.GetVertexInstanceNormals();auto Tangents=Attr.GetVertexInstanceTangents();auto Signs=Attr.GetVertexInstanceBinormalSigns();auto Colors=Attr.GetVertexInstanceColors();auto UVs=Attr.GetVertexInstanceUVs();
    // UE5.9 StaticMeshVertexBuffer::Init(TArray<FStaticMeshBuildVertex>,NumTexCoords)
    // actually takes MakeConstMeshBuildVertexView, which always exposes all
    // MAX_STATIC_TEXCOORDS (8). Initialize that exact native ABI, including
    // explicit zero padding on UV3..7; source UV0..2 remain unchanged.
    UVs.SetNumChannels(MAX_STATIC_TEXCOORDS);
    const FPolygonGroupID Group=MD.CreatePolygonGroup();Attr.GetPolygonGroupMaterialSlotNames()[Group]=FName(TEXT("ConformingRootWind"));
    TArray<FVertexInstanceID> Instance;Instance.Reserve(int32(Data.Vertices.size()));
    for(const auto& P:Data.Vertices){const FVertexID V=MD.CreateVertex();const FVertexInstanceID I=MD.CreateVertexInstance(V);Positions[V]=FVector3f(float(P.Position.X*100.),float(P.Position.Y*100.),float(P.Position.Z*100.));
      Normals[I]=FVector3f(float(P.Normal.X),float(P.Normal.Y),float(P.Normal.Z));Tangents[I]=FVector3f(float(P.Tangent.X),float(P.Tangent.Y),float(P.Tangent.Z));Signs[I]=float(P.Handedness);
      const FLinearColor C=FLinearColor::FromSRGBColor(FColor(P.Color[0],P.Color[1],P.Color[2],P.Color[3]));Colors[I]=FVector4f(C.R,C.G,C.B,C.A);
      UVs.Set(I,0,FVector2f(float(P.Tex.U),float(P.Tex.V)));UVs.Set(I,1,FVector2f(float(P.RootUV.U),float(P.RootUV.V)));UVs.Set(I,2,FVector2f(float(P.HeightOrdinal.U),float(P.HeightOrdinal.V)));for(int32 Channel=3;Channel<MAX_STATIC_TEXCOORDS;++Channel)UVs.Set(I,Channel,FVector2f::ZeroVector);Instance.Add(I);}
    for(std::size_t I=0;I<Data.Indices.size();I+=3){const auto A=Data.Indices[I],B=Data.Indices[I+1],C=Data.Indices[I+2];if(A>=Data.Vertices.size()||B>=Data.Vertices.size()||C>=Data.Vertices.size())return false;
      FVertexInstanceID Tri[]={Instance[int32(A)],Instance[int32(B)],Instance[int32(C)]};MD.CreateTriangle(Group,MakeArrayView(Tri));}
    return MD.Triangles().Num()==int32(Data.Indices.size()/3);
}
// Fast-build UE5.9 iterates contiguous created vertex-instance IDs. Validate
// actual native registered CPU render bytes including original corners and UV.
bool ReadConformingBuffer(UStaticMesh& Art,const Conforming::Mesh& Data,uint64 Id,double& PosError,double& UVError,double& BasisError)
{
    const auto* Render=Art.GetRenderData();if(!Render||Render->LODResources.Num()!=1){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=buffer_lods actual=%d expected=1"),Id,Render?Render->LODResources.Num():0);return false;}const auto& L=Render->LODResources[0];
    const auto& UV=L.VertexBuffers.StaticMeshVertexBuffer;const auto& Pos=L.VertexBuffers.PositionVertexBuffer;const auto& Col=L.VertexBuffers.ColorVertexBuffer;
    const bool CPUArt=Art.bAllowCPUAccess,CPUPos=Pos.GetAllowCPUAccess(),CPUUV=UV.GetAllowCPUAccess(),CPUIX=L.IndexBuffer.GetAllowCPUAccess(),FullUV=UV.GetUseFullPrecisionUVs(),HighBasis=UV.GetUseHighPrecisionTangentBasis();
    const bool ColorData=Col.GetNumVertices()==0||(Col.GetNumVertices()==Pos.GetNumVertices()&&Col.GetVertexData()!=nullptr);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_BUFFER_LAYOUT id=%016llx cpu_art=%d cpu_pos=%d cpu_uv=%d cpu_index=%d full_uv=%d high_basis=%d native_uv_channels=%u expected_uv_channels=%u uv_vertices=%u pos_vertices=%u color_vertices=%u color_data=%d expected_vertices=%u triangles=%u expected_triangles=%u sections=%d"),Id,int32(CPUArt),int32(CPUPos),int32(CPUUV),int32(CPUIX),int32(FullUV),int32(HighBasis),UV.GetNumTexCoords(),unsigned(MAX_STATIC_TEXCOORDS),UV.GetNumVertices(),Pos.GetNumVertices(),Col.GetNumVertices(),int32(ColorData),unsigned(Data.Vertices.size()),unsigned(L.GetNumTriangles()),unsigned(Data.Indices.size()/3),L.Sections.Num());
    if(!CPUArt||!CPUPos||!CPUUV||!CPUIX||!FullUV||!HighBasis||UV.GetNumTexCoords()!=unsigned(MAX_STATIC_TEXCOORDS)||UV.GetNumVertices()!=Data.Vertices.size()||Pos.GetNumVertices()!=Data.Vertices.size()||!ColorData||L.GetNumTriangles()!=Data.Indices.size()/3||L.Sections.Num()!=1){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=buffer_layout"),Id);return false;}
    const auto IX=L.IndexBuffer.GetArrayView();if(IX.Num()!=int32(Data.Indices.size())){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=index_count actual=%d expected=%u"),Id,IX.Num(),unsigned(Data.Indices.size()));return false;}
    for(int32 I=0;I<IX.Num();++I)if(IX[I]!=Data.Indices[std::size_t(I)]){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=index_order index=%d actual=%u expected=%u"),Id,I,IX[I],Data.Indices[std::size_t(I)]);return false;}
    PosError=UVError=BasisError=0.;
    for(uint32 I=0;I<Pos.GetNumVertices();++I){const auto& V=Data.Vertices[I];const auto P=Pos.VertexPosition(I);const auto N=UV.VertexTangentZ(I),T=UV.VertexTangentX(I);const FColor Color=Col.GetNumVertices()?Col.VertexColor(I):FColor::White;
      const FColor ExpectedColor(V.Color[0],V.Color[1],V.Color[2],V.Color[3]);if(Color!=ExpectedColor||(N.W>=0.f?1.:-1.)!=V.Handedness){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=color_or_sign vertex=%u actual_rgba=%u,%u,%u,%u expected_rgba=%u,%u,%u,%u actual_sign=%.6f expected_sign=%.6f"),Id,I,unsigned(Color.R),unsigned(Color.G),unsigned(Color.B),unsigned(Color.A),unsigned(ExpectedColor.R),unsigned(ExpectedColor.G),unsigned(ExpectedColor.B),unsigned(ExpectedColor.A),double(N.W),V.Handedness);return false;}
      PosError=FMath::Max(PosError,FVector::Dist(FVector(P),FVector(V.Position.X*100.,V.Position.Y*100.,V.Position.Z*100.)));
      BasisError=FMath::Max(BasisError,FMath::Max(FVector::Dist(FVector(N.X,N.Y,N.Z),FVector(V.Normal.X,V.Normal.Y,V.Normal.Z)),FVector::Dist(FVector(T.X,T.Y,T.Z),FVector(V.Tangent.X,V.Tangent.Y,V.Tangent.Z))));
      const Conforming::UV Expected[]={V.Tex,V.RootUV,V.HeightOrdinal};for(uint32 C=0;C<3;++C){const auto U=UV.GetVertexUV(I,C);const auto Q=Expected[C];UVError=FMath::Max(UVError,FMath::Max(FMath::Abs(double(U.X)-Q.U),FMath::Abs(double(U.Y)-Q.V)));}
      for(uint32 C=3;C<unsigned(MAX_STATIC_TEXCOORDS);++C){const auto Extra=UV.GetVertexUV(I,C);if(Extra.X!=0.f||Extra.Y!=0.f){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=uv_padding vertex=%u channel=%u actual=%.9f,%.9f"),Id,I,C,double(Extra.X),double(Extra.Y));return false;}}
      const auto H=UV.GetVertexUV(I,2);if(FMath::Abs(double(H.Y)-V.HeightOrdinal.V)>2.e-7||FMath::Abs(double(H.X)-V.HeightOrdinal.U)>2.e-7||(V.HeightOrdinal.U==0.&&H.X!=0.f)){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=root_uv vertex=%u actual=%.9f,%.9f expected=%.9f,%.9f"),Id,I,double(H.X),double(H.Y),V.HeightOrdinal.U,V.HeightOrdinal.V);return false;}
    }
    const bool Exact=PosError<=.002&&UVError<=2.e-6&&BasisError<=.004;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_BUFFER_ATTRIBUTES id=%016llx source_uv_channels=3 native_uv_channels=%u padding_zero=1 exact_indices=1 exact_colors_sign=1 exact_root_uv=1 pos_error_cm=%.9f uv_error=%.9f basis_error=%.9f pass=%d"),Id,UV.GetNumTexCoords(),PosError,UVError,BasisError,int32(Exact));
    if(!Exact)UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=attribute_tolerance"),Id);
    return Exact;
}
bool MediumProjectedRoots(const Ecology::BermudaMicroPatch::SourcePart& Part,const FTransform& Transform,Ecology::BermudaOrganicBeds::RootIndex* Across=nullptr)
{
    Ecology::BermudaOrganicBeds::RootIndex Local;auto& Index=Across?*Across:Local;
    for(const auto& R:Part.Roots){const auto A=Transform.TransformPosition(FVector(R.Local.X*100.,R.Local.Y*100.,0.)),B=Transform.TransformPosition(FVector(R.Local.BottomX*100.,R.Local.BottomY*100.,0.));const std::vector<Ecology::BermudaOrganicBeds::Point> Points={{A.X*.01,A.Y*.01},{B.X*.01,B.Y*.01}};
      if(!Index.Clears(Points))return false;Index.Add(Points);}
    return true;
}
TOptional<FIntPoint> TileOf(double X,double Y)
{
    // Same physical Studio extent as the actual adaptive terrain owner. Check
    // finite domain BEFORE selecting the explicit 32-bit floor overload.
    constexpr double HalfExtentM=256.;
    constexpr int32 Bound=int32(HalfExtentM/ForestArt::TileM);
    static_assert(Bound==16);
    if(!FMath::IsFinite(X)||!FMath::IsFinite(Y)||FMath::Abs(X)>=HalfExtentM||FMath::Abs(Y)>=HalfExtentM)return {};
    const int32 TX=FMath::FloorToInt32(X/ForestArt::TileM),TY=FMath::FloorToInt32(Y/ForestArt::TileM);
    if(TX< -Bound||TX>=Bound||TY< -Bound||TY>=Bound)return {};
    return FIntPoint(TX,TY);
}
FTransform Pose(const Seat& S)
{
    const FVector N(S.NX,S.NY,S.NZ),Direction(FMath::Cos(S.Yaw),FMath::Sin(S.Yaw),0.);
    // Same projected tangent axis as the portable all-root terrain fit.
    const FVector U=(Direction-N*FVector::DotProduct(Direction,N)).GetSafeNormal();
    return FTransform(FRotationMatrix::MakeFromXZ(U,N).ToQuat(),FVector(S.X*100.,S.Y*100.,S.Z*100.),FVector::OneVector);
}
}
bool ReadStudioBermudaOptical(AActor& Owner,uint64 Id,FStudioBermudaOpticalWitness& Out)
{
    Out={};if(!Id||!Owner.GetWorld()||!Owner.HasAuthority()||!FParse::Param(FCommandLine::Get(),TEXT("StudioBermudaOpticalWitness")))return false;
    TInlineComponentArray<UInstancedStaticMeshComponent*> Batches(&Owner);
    UInstancedStaticMeshComponent* Selected=nullptr;int32 Instance=INDEX_NONE;
    for(auto* Batch:Batches){if(!IsValid(Batch)||!Batch->IsRegistered()||!Batch->ComponentHasTag(TEXT("StudioBermudaVisualTrial")))continue;
      for(int32 I=0;I<Batch->GetInstanceCount();++I)if(Batch->ComponentHasTag(FName(*FString::Printf(TEXT("StudioBermudaId_%d_%016llx"),I,Id)))){if(Selected)return false;Selected=Batch;Instance=I;}}
    const TCHAR* ExpectedAlphaMaterial=BermudaAlphaEdge::Material(BermudaAlphaEdge::Selection());if(!ExpectedAlphaMaterial)return false;
    if(!Selected||Selected->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Selected->CanEverAffectNavigation()||!Selected->GetStaticMesh()||Selected->GetStaticMesh()->GetPathName()!=MeshPath||!Selected->GetMaterial(0)||Selected->GetMaterial(0)->GetPathName()!=ExpectedAlphaMaterial||!Selected->GetInstanceTransform(Instance,Out.Pose,true))return false;
    const auto* Data=Selected->GetStaticMesh()->GetRenderData();if(!Data||Data->LODResources.Num()<1)return false;
    const auto& L=Data->LODResources[0];const auto& UV=L.VertexBuffers.StaticMeshVertexBuffer;const auto& Position=L.VertexBuffers.PositionVertexBuffer;
    if(!UV.GetAllowCPUAccess()||!Position.GetAllowCPUAccess()||!UV.GetTexCoordData()||!Position.GetVertexData()||UV.GetNumTexCoords()<3||!UV.GetUseFullPrecisionUVs())return false;
    Out.Id=Id;Out.Bounds=Selected->GetStaticMesh()->GetBoundingBox().TransformBy(Out.Pose);Out.Blades.SetNum(ExactRoots);
    TArray<double> Tallest;Tallest.Init(-1.,ExactRoots);TBitArray<> Roots(false,int32(ExactRoots));
    for(uint32 I=0;I<UV.GetNumVertices();++I){const auto H=UV.GetVertexUV(I,2);if(!FMath::IsFinite(H.X)||!FMath::IsFinite(H.Y)||H.X<0.f||H.Y<0.f||H.Y>=1.f)return false;
      const int32 Ord=FMath::FloorToInt(H.Y*ExactRoots);if(Ord<0||Ord>=int32(ExactRoots))return false;
      auto& Blade=Out.Blades[Ord];Blade.Ordinal=Ord;const FVector World=Out.Pose.TransformPosition(FVector(Position.VertexPosition(I)));
      if(H.X==0.f){if(Roots[Ord]&&FVector::Dist(Blade.Root,World)>.001)return false;Blade.Root=World;Roots[Ord]=true;}
      if(H.X>Tallest[Ord]){Tallest[Ord]=H.X;Blade.Tip=World;}
    }
    for(int32 I=0;I<int32(ExactRoots);++I)if(!Roots[I]||Tallest[I]<=0.||Out.Blades[I].Ordinal!=I)return false;
    return Out.Bounds.IsValid!=0;
}
bool ReadStudioOpenBladeOptical(AActor& Owner,uint64 Id,FStudioBermudaOpticalWitness& Out)
{
    namespace G=Ecology::OpenBladeGap;Out={};if(!Id||!Owner.GetWorld()||!Owner.HasAuthority()||!FParse::Param(FCommandLine::Get(),TEXT("StudioOpenBladeGap")))return false;
    const auto Data=OpenBladeGapApproved::Data();if(!G::Valid(Data))return false;
    TInlineComponentArray<UInstancedStaticMeshComponent*> Batches(&Owner);UInstancedStaticMeshComponent* Selected=nullptr;int32 Instance=INDEX_NONE;unsigned Variant=G::Parts;
    for(auto* Batch:Batches){if(!IsValid(Batch)||!Batch->IsRegistered()||!Batch->ComponentHasTag(TEXT("StudioOpenBladeGapVisualTrial")))continue;
      for(int32 I=0;I<Batch->GetInstanceCount();++I)if(Batch->ComponentHasTag(FName(*FString::Printf(TEXT("StudioOpenBladeId_%d_%016llx"),I,Id)))){
        if(Selected)return false;Selected=Batch;Instance=I;for(unsigned V=0;V<G::Parts;++V)if(Batch->ComponentHasTag(FName(*FString::Printf(TEXT("StudioOpenBladeVariant_%u"),V)))){if(Variant!=G::Parts)return false;Variant=V;}}}
    if(!Selected||Variant>=G::Parts||Selected->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Selected->CanEverAffectNavigation()||!Selected->GetStaticMesh()||Selected->GetStaticMesh()->bAllowCPUAccess||
       !Selected->GetMaterial(0)||Selected->GetMaterial(0)->GetPathName()!=TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingGrass.MI_LivingGrass")||
       !Selected->GetInstanceTransform(Instance,Out.Pose,true))return false;
    const FVector Heel=OpenBladeGapApproved::HeelCm(Variant);const auto& CPD=Selected->GetCustomPrimitiveData().Data;
    if(CPD.Num()<24||CPD[20]!=float(Heel.Z)||CPD[21]!=float(OpenBladeGapApproved::HeightCm(Variant))||CPD[22]!=float(Heel.X)||CPD[23]!=float(Heel.Y))return false;
    Out.Id=Id;Out.Bounds=Selected->GetStaticMesh()->GetBoundingBox().TransformBy(Out.Pose);
    for(unsigned I=0;I<Data.Mesh[Variant].Roots.size();++I){const auto& P=Data.Mesh[Variant].Roots[I].Bottom;const FVector Native=Heel+FVector(P.X*100.,P.Y*100.,P.Z*100.),Tip=OpenBladeGapApproved::TipCm(Variant,I);
      if(Tip.Z<=Native.Z||!FMath::IsFinite(Tip.X+Tip.Y+Tip.Z))return false;Out.Blades.Add(FStudioBermudaBladeWitness{int32(I),Out.Pose.TransformPosition(Native),Out.Pose.TransformPosition(Tip)});}
    return Out.Bounds.IsValid!=0&&Out.Blades.Num()==int32(Data.Mesh[Variant].Roots.size());
}
bool FStudioBermudaTrial::Begin(AActor& Owner,bool NativeCC0)
{
    const TCHAR* TrialArgs=FCommandLine::Get();const auto AlphaArm=BermudaAlphaEdge::Selection(TrialArgs);
    if(AlphaArm!=BermudaAlphaEdge::Arm::Ordinary&&!FParse::Param(TrialArgs,TEXT("StudioBermudaNearTrial")))return false;
    if(AlphaArm==BermudaAlphaEdge::Arm::Ordinary&&!BermudaAlphaEdge::Scoped(AlphaArm,TrialArgs,FString()))return false;
    MeasuredPacking=FParse::Param(TrialArgs,TEXT("StudioBermudaMeasuredPacking"));
    MicroPacking=FParse::Param(TrialArgs,TEXT("StudioBermudaMicroPacking"));
    OrganicBeds=FParse::Param(TrialArgs,TEXT("StudioBermudaOrganicBeds"));if(OrganicBeds&&!MicroPacking)return false;
    FeatheredBeds=FParse::Param(TrialArgs,TEXT("StudioBermudaFeatheredBeds"));if(FeatheredBeds&&!OrganicBeds)return false;
    ConformingSward=FParse::Param(TrialArgs,TEXT("StudioBermudaConformingSward"));
    const bool RigidMedium=FParse::Param(TrialArgs,TEXT("StudioBermudaMediumSward"));if(ConformingSward&&RigidMedium)return false;
    MediumSward=RigidMedium||ConformingSward;
    if(MediumSward&&(MeasuredPacking||MicroPacking||OrganicBeds||FeatheredBeds||AlphaArm!=BermudaAlphaEdge::Arm::Ordinary||
       !FParse::Param(TrialArgs,TEXT("StudioBermudaNearTrial"))||!FParse::Param(TrialArgs,TEXT("StudioCanopyTransect"))||FParse::Param(TrialArgs,TEXT("StudioBermudaOpticalWitness"))||
       FParse::Param(TrialArgs,TEXT("StudioOpenBladeGap"))||FParse::Param(TrialArgs,TEXT("StudioDuffBedsMaterial"))||FParse::Param(TrialArgs,TEXT("StudioDuffBedsGeometry"))||FParse::Param(TrialArgs,TEXT("StudioDuffFootWitness"))||FParse::Param(TrialArgs,TEXT("StudioPhotographicReliefTrial"))||FParse::Param(TrialArgs,TEXT("StudioPhotographicReliefWitness"))))return false;
    OpenBlades=FParse::Param(TrialArgs,TEXT("StudioOpenBladeGap"));if(OpenBlades&&(!FeatheredBeds||AlphaArm!=BermudaAlphaEdge::Arm::Ordinary||FParse::Param(TrialArgs,TEXT("StudioDuffBedsMaterial"))||FParse::Param(TrialArgs,TEXT("StudioDuffBedsGeometry"))))return false;
    VendorGrass=FParse::Param(TrialArgs,TEXT("StudioVendorGrassTrial"));
    VendorGrassDense=FParse::Param(TrialArgs,TEXT("StudioVendorGrassDenseTrial"));if(VendorGrassDense&&!VendorGrass)return false;
    VendorGrassMeadow=FParse::Param(TrialArgs,TEXT("StudioVendorGrassMeadowTrial"));if(VendorGrassMeadow&&!VendorGrassDense)return false;
    VendorGrassConforming=FParse::Param(TrialArgs,TEXT("StudioVendorGrassConformingTrial"));if(VendorGrassConforming&&!VendorGrassMeadow)return false;
    if(FParse::Param(TrialArgs,TEXT("StudioClovirenBladeOpticalWitness"))&&!VendorGrassConforming)return false;
    if(VendorGrass){FString VendorDir;
      if(MeasuredPacking||MicroPacking||OrganicBeds||FeatheredBeds||MediumSward||OpenBlades||AlphaArm!=BermudaAlphaEdge::Arm::Ordinary||
         !FParse::Param(TrialArgs,TEXT("StudioBermudaNearTrial"))||!FParse::Param(TrialArgs,TEXT("StudioCanopyTransect"))||FParse::Param(TrialArgs,TEXT("StudioBermudaOpticalWitness"))||
         FParse::Param(TrialArgs,TEXT("StudioDuffBedsMaterial"))||FParse::Param(TrialArgs,TEXT("StudioDuffBedsGeometry"))||FParse::Param(TrialArgs,TEXT("StudioPhotographicReliefTrial"))||FParse::Param(TrialArgs,TEXT("StudioPhotographicReliefWitness"))||FParse::Param(TrialArgs,TEXT("StudioDuffHabitatOpticsWitness"))||FParse::Param(TrialArgs,TEXT("StudioWaveActionPreview"))||FParse::Param(TrialArgs,TEXT("StudioPveGapSurvey"))||FParse::Param(TrialArgs,TEXT("StudioHanamiSourceStudy"))||
         !NativeCC0||!Scope(Owner,VendorDir)||!VendorGrassTrial.Begin(Owner,VendorDir,VendorGrassDense,VendorGrassMeadow,VendorGrassConforming))return false;
      Active=true;UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_GRASS_BEGIN private_trial=1 same_actual_world=1 source_scale=1 optical_motion=0"));return true;}
    if(!FParse::Param(TrialArgs,TEXT("StudioBermudaNearTrial")))return !MeasuredPacking&&!MicroPacking;
    if(MicroPacking&&(MeasuredPacking||!FParse::Param(TrialArgs,TEXT("StudioCanopyTransect"))||FParse::Param(TrialArgs,TEXT("StudioBermudaOpticalWitness"))))return false;
    if(MeasuredPacking&&(!FParse::Param(TrialArgs,TEXT("StudioCanopyTransect"))||FParse::Param(TrialArgs,TEXT("StudioBermudaOpticalWitness"))))return false;
    FString Dir;RootData=BermudaTrialApproved::Roots();
    if(!NativeCC0||!Scope(Owner,Dir)||!Valid(RootData)||BermudaTrialApproved::SealCount!=UE_ARRAY_COUNT(ExactFiles)||FCString::Strlen(BermudaTrialApproved::ReceiptSHA256)!=64||
       !Match(Dir/TEXT("StudioBermudaTrialReceipt.json"),BermudaTrialApproved::ReceiptSHA1))return false;
    if(!BermudaAlphaEdge::Scoped(AlphaArm,TrialArgs,FPaths::GetCleanFilename(Dir)))return false;
    if(AlphaArm!=BermudaAlphaEdge::Arm::Ordinary)
        for(const auto& Seal:BermudaAlphaEdge::Seals)if(!Match(FPaths::ProjectDir()/Seal.File,Seal.SHA1))return false;
    TSet<FString> Seen;
    for(unsigned I=0;I<BermudaTrialApproved::SealCount;++I){const auto& Seal=BermudaTrialApproved::Seals[I];if(!Seal.File)return false;const FString File=Seal.File;
      bool Allowed=false;for(const TCHAR* Exact:ExactFiles)if(File==Exact)Allowed=true;
      if(!Allowed||Seen.Contains(File)||!Match(FPaths::ProjectDir()/File,Seal.SHA1))return false;Seen.Add(File);}
    auto* Art=LoadObject<UStaticMesh>(nullptr,MeshPath);const TCHAR* AlphaMaterial=BermudaAlphaEdge::Material(AlphaArm);auto* Mat=LoadObject<UMaterialInterface>(nullptr,AlphaMaterial);
#if WITH_EDITOR
    if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Pending={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
#endif
    if(!Art||Art->GetPathName()!=MeshPath||Art->IsCompiling()||!Art->bAllowCPUAccess||!Art->HasValidRenderData(true)||uint32(Art->GetNumTriangles(0))!=ExactTriangles||Art->GetStaticMaterials().Num()!=1||!Art->GetMaterial(0)||Art->GetMaterial(0)->GetPathName()!=MaterialPath||
       !Mat||Mat->GetPathName()!=AlphaMaterial||Mat->GetBlendMode()!=BLEND_Masked||!Mat->IsTwoSided()||!Mat->GetShadingModels().HasShadingModel(MSM_TwoSidedFoliage)||!FMath::IsNearlyEqual(Mat->GetOpacityMaskClipValue(),.333f,.00001f)||!ReadRootBuffer(*Art,RootData))return false;
    if(AlphaArm!=BermudaAlphaEdge::Arm::Ordinary)
        UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_ALPHA_EDGE_BIND arm=%s material=%s diffuse=%s geometry_original=1 root_uv=1,2 original_mask=1 native_render_qualified=0"),BermudaAlphaEdge::Name(AlphaArm),AlphaMaterial,BermudaAlphaEdge::Diffuse(AlphaArm));
    Mesh.Reset(Art);Material.Reset(Mat);
    if(MicroPacking&&!BeginMicro(Owner,Dir)){Mesh.Reset();Material.Reset();return false;}
    if(OpenBlades&&!BeginOpenBlades(Dir)){End(Owner);return false;}
    if(MediumSward&&!BeginMedium(Dir)){End(Owner);return false;}
    Active=true;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_BEGIN trial=1 mesh=%s material=%s receipt=%s roots=%u tile_cap=%u near_cap=%u source_triangles_cap=%u far_replacement=0 gameplay_authority=0 optical_motion=0"),MeshPath,AlphaMaterial,BermudaTrialApproved::ReceiptSHA256,ExactRoots,TileCap,NearCap,NearCap*ExactTriangles);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_PACKING measured_variants=%d original_heel_clearance_m=.025 root_radius_m=.004 root_residual_m=.008 far_replacement=0 gameplay_authority=0"),int32(MeasuredPacking));
    return true;
}
void FStudioBermudaTrial::Remember(FIntPoint Key,bool Canopy,const ForestArt::TilePlan& Plan)
{
    if(!Active||Failed)return;
    auto& Canonical=Canopy?CanopyCanonical:NearCanonical;
    if(MediumSward&&Canonical.Contains(Key))for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){const auto K=Key+FIntPoint(X,Y);MediumCandidates.Remove(K);MediumSeats.Remove(K);MediumTried.Remove(K);if(ConformingSward)ConformingInvalid.Add(K);}
    if(VendorGrass&&Canonical.Contains(Key))for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X)VendorInvalid.Add(Key+FIntPoint(X,Y));
    Canonical.Add(Key,Plan.Items);
}
void FStudioBermudaTrial::Retire(AActor& Owner,FIntPoint Key)
{
    if(auto* R=Resident.Find(Key)){if(auto* C=R->Component.Get()){C->ClearInstances();C->UnregisterComponent();Owner.RemoveInstanceComponent(C);C->DestroyComponent();}
      UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_RETIRE tile=%d,%d count=%d"),Key.X,Key.Y,R->Ids.Num());Resident.Remove(Key);}
}
void FStudioBermudaTrial::Forget(AActor& Owner,FIntPoint Key,bool Canopy)
{
    if(!Active)return;(Canopy?CanopyCanonical:NearCanonical).Remove(Key);
    for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){const FIntPoint A=Key+FIntPoint(X,Y);Planned.Remove(A);Retire(Owner,A);MicroPlanned.Remove(A);RetireMicro(Owner,A);OpenPlanned.Remove(A);RetireOpenBlades(Owner,A);LastMixedRootFingerprint=0;
      MediumCandidates.Remove(A);MediumSeats.Remove(A);MediumTried.Remove(A);if(VendorGrass){VendorGrassTrial.Retire(Owner,A);VendorInvalid.Remove(A);}
      if(ConformingSward){TArray<uint64> Lost;for(const auto& Pair:ConformingResident)if(Pair.Value.Tile==A)Lost.Add(Pair.Key);for(uint64 Id:Lost)RetireConforming(Owner,Id);ConformingInvalid.Remove(A);}
      if(MediumSward){TArray<uint64> Lost;for(const auto& Pair:MediumResident){const auto& P=Pair.Value.Seat.Pose;const auto T=TileOf(P.X,P.Y);if(T.IsSet()&&T.GetValue()==A)Lost.Add(Pair.Key);}for(uint64 Id:Lost)RetireMedium(Owner,Id);}}
}
void FStudioBermudaTrial::Fail(AActor& Owner,const TCHAR* Why)
{
    UE_LOG(LogTemp,Error,TEXT("STUDIO_BERMUDA_FAILED %s"),Why);Failed=true;End(Owner);
}
void FStudioBermudaTrial::End(AActor& Owner)
{
    VendorGrassTrial.End(Owner);VendorGrass=false;VendorGrassDense=false;VendorGrassMeadow=false;VendorGrassConforming=false;VendorInvalid.Reset();
    TArray<FIntPoint> Keys;Resident.GetKeys(Keys);for(const auto Key:Keys)Retire(Owner,Key);
    TArray<FIntPoint> MicroKeys;MicroResident.GetKeys(MicroKeys);for(const auto Key:MicroKeys)RetireMicro(Owner,Key);
    TArray<FIntPoint> OpenKeys;OpenResident.GetKeys(OpenKeys);for(const auto Key:OpenKeys)RetireOpenBlades(Owner,Key);
    TArray<uint64> MediumKeys;MediumResident.GetKeys(MediumKeys);for(uint64 Id:MediumKeys)RetireMedium(Owner,Id);
    TArray<uint64> ConformingKeys;ConformingResident.GetKeys(ConformingKeys);for(uint64 Id:ConformingKeys)RetireConforming(Owner,Id);
    ConformingInvalid.Reset();ConformingSource={};ConformingSward=false;ConformingIndexDirty=false;
    MediumCandidates.Reset();MediumSeats.Reset();MediumTried.Reset();for(auto& Art:MediumMeshes)Art.Reset();MediumMaterial.Reset();MediumData={};MediumSward=false;MediumRootIndexDirty=false;
    OpenPlanned.Reset();for(auto& Art:OpenMeshes)Art.Reset();OpenMaterial.Reset();OpenData={};OpenBlades=false;LastMixedRootFingerprint=0;
    MicroPlanned.Reset();for(auto& Part:MicroMeshes)Part.Reset();MicroData={};FeatheredData={};MicroPacking=false;OrganicBeds=false;FeatheredBeds=false;
    Planned.Reset();NearCanonical.Reset();CanopyCanonical.Reset();Material.Reset();Mesh.Reset();Active=false;MeasuredPacking=false;
}
bool FStudioBermudaTrial::Register(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const std::vector<FSeats>& Desired)
{
    if(Desired.empty()||Desired.size()>TileCap||!Mesh.Get()||!Material.Get())return false;
    TArray<uint64> Ids;for(const auto& P:Desired)Ids.Add(P.Id);
    if(const auto* Prior=Resident.Find(Key);Prior&&Prior->Ids==Ids&&Prior->Component.IsValid())return true;
    Retire(Owner,Key);
    auto* Batch=NewObject<UInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    if(!Batch)return false;
    Batch->SetupAttachment(&Surface);Owner.AddInstanceComponent(Batch);Batch->ComponentTags.Add(TEXT("StudioBermudaVisualTrial"));
    Batch->SetStaticMesh(Mesh.Get());Batch->SetMaterial(0,Material.Get());Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCollisionResponseToAllChannels(ECR_Ignore);
    Batch->SetCanEverAffectNavigation(false);Batch->SetGenerateOverlapEvents(false);Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(true);
    Batch->SetMobility(EComponentMobility::Movable);Batch->SetCullDistances(0,0);
    FResident& Entry=Resident.Add(Key);Entry.Component=Batch;Entry.Ids=Ids;
    for(int32 I=0;I<Ids.Num();++I)Batch->ComponentTags.Add(FName(*FString::Printf(TEXT("StudioBermudaId_%d_%016llx"),I,Ids[I])));
    TArray<FTransform> Transforms;for(const auto& S:Desired)Transforms.Add(Pose(S));
    Batch->AddInstances(Transforms,false,false,false);Batch->RegisterComponent();
    if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=Transforms.Num()||Batch->GetStaticMesh()!=Mesh.Get()||Batch->GetMaterial(0)!=Material.Get()||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Batch->CanEverAffectNavigation()||Batch->GetGenerateOverlapEvents()||Batch->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Ignore||Batch->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Ignore)return false;
    const auto Frame=Surface.GetComponentTransform();
    for(int32 I=0;I<Transforms.Num();++I){FTransform Readback;if(!Batch->GetInstanceTransform(I,Readback,false)||!Readback.Equals(Transforms[I],.001))return false;
      const auto& S=Desired[std::size_t(I)];
      // Witness one actual terrain collision ray at each accepted patch's extreme actual root. All 1524 nominal+bottom terrain queries already passed the exact adaptive mesh.
      const auto& Root=RootData.Roots[unsigned(S.Id%ExactRoots)];const FVector Bottom=Frame.TransformPosition(Readback.TransformPosition(FVector(Root.BottomX*100.,Root.BottomY*100.,0.)));
      FHitResult Hit;if(!Surface.LineTraceComponent(Hit,Bottom+FVector(0,0,20.),Bottom-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)||FVector::Dist(Hit.ImpactPoint,Bottom)>1.6)return false;
      TArray<FOverlapResult> Hits;Owner.GetWorld()->OverlapMultiByChannel(Hits,Bottom+FVector(0,0,4.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(8.f));
      for(const auto& O:Hits)if(O.GetComponent()==Batch)return false;
      UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_INSTANCE tile=%d,%d id=%016llx x_m=%.6f y_m=%.6f z_m=%.6f yaw=%.8f fit_max_m=%.6f root_samples=%u collision_ray_cm=%.6f query_hit=0 scale=1 visual_only=1"),Key.X,Key.Y,static_cast<uint64>(S.Id),S.X,S.Y,S.Z,S.Yaw,S.MaxResidualM,2*ExactRoots,FVector::Dist(Hit.ImpactPoint,Bottom));
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_TILE tile=%d,%d actual=%d source_triangles=%d no_collision=1 nav=0 overlap=0 pawn_query=0 mesh=%s material=%s"),Key.X,Key.Y,Transforms.Num(),Transforms.Num()*int32(ExactTriangles),MeshPath,*Batch->GetMaterial(0)->GetPathName());
    return true;
}
void FStudioBermudaTrial::Advance(AActor& Owner,UPrimitiveComponent& Surface,const FVector2D& WalkerM,const FVector2D& SpawnM,double SpawnYaw,double Now,uint64 Seed,
    const ForestArt::CrownMetrics& Metrics,const TFunction<ForestArt::Site(double,double)>& Sample,const FVector2D& WindOwner)
{
    using namespace ForestArt;
    if(!Active||Failed)return;
    if(VendorGrass&&!VendorGrassTrial.AdvanceWind(WindOwner)){Fail(Owner,TEXT("vendor actual Living Air binding failed"));return;}
    if(Now<NextUpdate)return;NextUpdate=Now+.25;
    if(!Surface.IsRegistered()||Surface.GetOwner()!=&Owner||!Owner.GetWorld()){Fail(Owner,TEXT("actual terrain owner unavailable"));return;}
    const auto FocusTile=TileOf(WalkerM.X,WalkerM.Y);
    if(!FocusTile.IsSet()){Fail(Owner,TEXT("walker outside finite Studio terrain tile domain"));return;}
    const FIntPoint Focus=FocusTile.GetValue();
    if(VendorGrass){VendorGrassTrial.Cull(Owner,Focus);for(const auto Key:VendorInvalid)VendorGrassTrial.Retire(Owner,Key);VendorInvalid.Reset();}
    if(ConformingSward&&!CullConforming(Owner,WalkerM,Focus)){Fail(Owner,TEXT("conforming resident authority failed"));return;}
    // Only plan one newly needed tile per slice. Immutable canonical owner snapshots
    // for all nine neighboring tiles must already be genuinely registered.
    TArray<FIntPoint> Work;for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X)Work.Add(Focus+FIntPoint(X,Y));
    Work.Sort([&](const FIntPoint& A,const FIntPoint& B){const double DA=FVector2D::DistSquared(FVector2D((A.X+.5)*TileM,(A.Y+.5)*TileM),WalkerM),DB=FVector2D::DistSquared(FVector2D((B.X+.5)*TileM,(B.Y+.5)*TileM),WalkerM);return DA==DB?(A.X==B.X?A.Y<B.Y:A.X<B.X):DA<DB;});
    const auto MediumNeeds=[&](FIntPoint Key){
      const auto* List=MediumCandidates.Find(Key);if(!List)return true;
      const auto* Tried=MediumTried.Find(Key);double Limit=NearM;
      if(ConformingSward&&ConformingResident.Num()>=int32(Conforming::NearUnits))return false;
      if(MediumResident.Num()>=int32(Ecology::BermudaMediumSwardPilot::NearUnits)){Limit=0.;for(const auto& Pair:MediumResident){const auto& P=Pair.Value.Seat.Pose;Limit=FMath::Max(Limit,std::hypot(P.X-WalkerM.X,P.Y-WalkerM.Y));}Limit=FMath::Min(Limit,NearM);}
      return std::any_of(List->begin(),List->end(),[&](const auto& C){return (!Tried||!Tried->Contains(C.Id))&&std::hypot(C.X-WalkerM.X,C.Y-WalkerM.Y)<=Limit;});};
    unsigned MediumDiscoveries=0;
    for(const auto Key:Work){if(VendorGrass?!VendorGrassTrial.Needs(Key,WalkerM):(MediumSward?!MediumNeeds(Key):(MicroPacking?MicroPlanned.Contains(Key):Planned.Contains(Key))))continue;
      std::vector<Placement> Plants,Crowns,Midstory,GrassParents;bool Complete=true;
      for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX){const FIntPoint K=Key+FIntPoint(DX,DY);const auto* NearItems=NearCanonical.Find(K);const auto* CanopyItems=CanopyCanonical.Find(K);
        if(!NearItems||!CanopyItems){Complete=false;continue;}
        for(const auto& P:*NearItems){Plants.push_back(P);if(P.Kind==Role::Grass&&P.Group==Assembly::GroundMass)GrassParents.push_back(P);}
        for(const auto& P:*CanopyItems){Plants.push_back(P);if(Mature(P.Kind))Crowns.push_back(P);else if(P.Group==Assembly::Midstory)Midstory.push_back(P);}
      }
      if(!Complete)continue;
      const auto Light=[&](double X,double Y,const Site& H){return GroundLightAt(X,Y,H,Metrics,Crowns,Midstory);};
      const auto Patch=[&](double X,double Y){const double WX=2.*(Region(X,Y,13.,Seed,0xcad821ull)-.5),WY=2.*(Region(X,Y,13.,Seed,0xcad822ull)-.5);return .76*Region(X+WX,Y+WY,6.,Seed,0xcad823ull)+.24*Region(X,Y,2.4,Seed,0xcad824ull);};
      const FVector2D Forward(FMath::Cos(FMath::DegreesToRadians(SpawnYaw)),FMath::Sin(FMath::DegreesToRadians(SpawnYaw)));
      const auto Lane=[&](double X,double Y,double R){const FVector2D Delta=FVector2D(X,Y)-SpawnM;if(Delta.SizeSquared()<=FMath::Square(2.+R))return false;const double Along=FVector2D::DotProduct(Delta,Forward),Across=FMath::Abs(Forward.X*Delta.Y-Forward.Y*Delta.X);return !(Along>-R&&Along<12.+R&&Across<.8+R);};
      unsigned LaneRejected=0,ParentRejected=0,PhysicalRejected=0,OtherPlantRejected=0,GrassHeelRejected=0,InterleaveCandidates=0;
      std::vector<const Placement*> GrassHeels,VendorLivingHeels;
      // First rejecting role/variant per candidate distinguishes existing grass
      // from actual fern/shrub/wood etc. Touch counters are not candidate totals.
      struct FBlockStats{unsigned Physical=0,Other=0,Heel=0,EligibleTouch=0,ExtendedTouch=0,LegacyExtendedBlock=0;};
      std::array<std::array<FBlockStats,18>,unsigned(Role::Count)+1> Blocks{};
      const auto Stat=[&](const Placement& P)->FBlockStats&{return Blocks[std::min(unsigned(P.Kind),unsigned(Role::Count))][std::min(P.Variant,17u)];};
      double MaxMicroRadius=0.;if(OrganicBeds)for(unsigned V=0;V<VariantCount();++V)MaxMicroRadius=FMath::Max(MaxMicroRadius,ActivePart(V).ClearanceRadiusM);
      if(MediumSward)for(const auto& P:MediumData.Part)MaxMicroRadius=FMath::Max(MaxMicroRadius,P.ClearanceRadiusM);
      if(ConformingSward)MaxMicroRadius=Conforming::MeasuredMaxBladeRadiusM;
      if(VendorGrass)MaxMicroRadius=VendorGrassDense?.60:.40;
      const Ecology::BermudaOrganicBeds::CanonicalClearanceIndex CanonicalIndex(Plants,Metrics,MaxMicroRadius,OrganicBeds||MediumSward||VendorGrass,VendorGrassDense?.60:.40);
      const auto ClearPatch=[&](double X,double Y,double R){GrassHeels.clear();VendorLivingHeels.clear();if(!Lane(X,Y,R)){++LaneRejected;return false;}bool NearbyGrass=false;for(const auto& P:GrassParents)if(std::hypot(X-P.X,Y-P.Y)<1.45){NearbyGrass=true;break;}if(!NearbyGrass){
          const auto SiteAt=Sample(X,Y);const double L=Light(X,Y,SiteAt);
          // Open land is not dependent on a previous sparse authored grass
          // parent. Closed understory still honors the existing parent gate.
          if(!(VendorGrassMeadow&&Ecology::AuthoredGrassFamily::MeadowParentIndependent(SiteAt,L))&&(!VendorGrassDense||!SiteAt.Valid||SiteAt.Exposure<.40||L<.64)){++ParentRejected;return false;}}
        for(const std::size_t PlantIndex:CanonicalIndex.Query(X,Y,R)){const auto& P=Plants[PlantIndex];const double D=std::hypot(X-P.X,Y-P.Y);if(Mature(P.Kind)||Young(P.Kind)){if(D<R+P.HeelRadiusM+.15){++PhysicalRejected;++Stat(P).Physical;return false;}continue;}
          double Foot=P.HeelRadiusM;
          if(const auto* Art=Metrics.Scan(P.Kind,P.Variant))Foot=FMath::Max(Foot,.5*std::hypot(Art->WidthM,Art->DepthM)*P.Scale);
          Foot=FMath::Max(Foot,std::hypot(P.HalfLengthM,P.HalfWidthM));
          if(D>=R+Foot+.025)continue;
          if(VendorGrassDense&&(VendorGrassMeadow?Ecology::AuthoredGrassFamily::MeadowRootInterleave(P.Kind,P.Interaction):Ecology::AuthoredGrassFamily::DenseRootInterleave(P.Kind,P.Interaction))){
            VendorLivingHeels.push_back(&P);++Stat(P).EligibleTouch;continue;}
          const bool Extended=InterleaveGrass(P,Metrics,true)&&!InterleaveGrass(P,Metrics);
          if(Extended)++Stat(P).ExtendedTouch;
          if(InterleaveGrass(P,Metrics,MeasuredPacking||VendorGrass)){++Stat(P).EligibleTouch;GrassHeels.push_back(&P);continue;}
          if((MicroPacking||MediumSward)&&InterleaveGrass(P,Metrics,true)){++Stat(P).EligibleTouch;GrassHeels.push_back(&P);continue;}
          if(P.Interaction==Contact::Obstacle||P.Interaction==Contact::Trunk){++PhysicalRejected;++Stat(P).Physical;}else{++OtherPlantRejected;++Stat(P).Other;if(Extended)++Stat(P).LegacyExtendedBlock;}return false;
        }if(!GrassHeels.empty())++InterleaveCandidates;return true;};
      // All physical obstacles and every non-grass plant retain original full
      // disk exclusion. Only real small rooted grass blades may interleave;
      // every actual nominal and bottom root still clears all existing heels.
      const auto ClearRoot=[&](double X,double Y,double R){if(!Lane(X,Y,R)){++LaneRejected;return false;}for(const auto* P:GrassHeels)if(!ClearsGrassHeel(X,Y,R,*P)){++GrassHeelRejected;++Stat(*P).Heel;return false;}
        for(const auto* P:VendorLivingHeels)if(!Ecology::AuthoredGrassFamily::DenseHeelClear(X,Y,R,*P)){++GrassHeelRejected;++Stat(*P).Heel;return false;}
        return true;};
      const double Begin=FPlatformTime::Seconds();
      if(VendorGrass){if(!VendorGrassTrial.AdvanceTile(Owner,Surface,Key,WalkerM,Seed,Sample,Light,Patch,ClearPatch,ClearRoot)){Fail(Owner,TEXT("vendor true root or actual registered geometry failure"));return;}
        if(VendorGrassDense)UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_GRASS_DENSE_CLEARANCE tile=%d,%d lane=%u parent=%u physical=%u other=%u heel=%u original_trunks_rocks_paths=1 per_root_living_heel=1"),Key.X,Key.Y,LaneRejected,ParentRejected,PhysicalRejected,OtherPlantRejected,GrassHeelRejected);
        if(VendorGrassMeadow)for(unsigned R=0;R<Blocks.size();++R)for(unsigned V=0;V<Blocks[R].size();++V){const auto& S=Blocks[R][V];if(S.Physical||S.Other||S.Heel||S.EligibleTouch)UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_MEADOW_BLOCK tile=%d,%d role=%u variant=%u physical=%u other=%u heel=%u touch=%u"),Key.X,Key.Y,R,V,S.Physical,S.Other,S.Heel,S.EligibleTouch);}
        return;}
      if(ConformingSward){
        namespace G=Ecology::BermudaMediumSwardPilot;namespace O=Ecology::BermudaOrganicBeds;
        if(ConformingResident.Num()>=int32(Conforming::NearUnits))break;
        if(!MediumCandidates.Contains(Key)){if(MediumDiscoveries>=G::MaxDiscoveryTilesPerRefresh)continue;++MediumDiscoveries;
          std::vector<G::Candidate> Candidates;const double MinX=Key.X*TileM,MinY=Key.Y*TileM,MaxX=MinX+TileM,MaxY=MinY+TileM;
          // A coherent existing habitat proposes potential centres. No rigid
          // patch clearance or rim seating. Per-blade real owner checks below.
          for(int J=int(std::ceil(MinY/G::SpacingM));J*G::SpacingM<MaxY;++J)for(int I=int(std::ceil(MinX/G::SpacingM));I*G::SpacingM<MaxX;++I){
            const uint64 K=Mix(Seed^Mix(uint64(uint32(I)))^(Mix(uint64(uint32(J)))<<32)^0x71349edb764fc3a1ull);const auto V=unsigned(K%G::Parts);
            const double X=I*G::SpacingM+G::JitterM*(2.*Unit(K^1ull)-1.),Y=J*G::SpacingM+G::JitterM*(2.*Unit(K^2ull)-1.),Radius=MediumData.Part[V].ClearanceRadiusM;
            if(X-Radius<MinX||X+Radius>=MaxX||Y-Radius<MinY||Y+Radius>=MaxY)continue;
            const auto H=Sample(X,Y);const double W=Ecology::BermudaSeat::Habitat(H,Light(X,Y,H),Patch(X,Y));if(W<=0.||Unit(K^3ull)>W)continue;
            if(!Lane(X,Y,.004))continue;bool Parent=false;for(const auto& Grass:GrassParents)if(std::hypot(X-Grass.X,Y-Grass.Y)<1.45){Parent=true;break;}if(!Parent)continue;
            Candidates.push_back({K?K:1ull,V,X,Y,2.*Pi*Unit(K^4ull),W});}
          UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_DISCOVER tile=%d,%d centers=%u canonical_neighbors=9 plan_ms=%.3f no_owner_mutation=1"),Key.X,Key.Y,unsigned(Candidates.size()),1000.*(FPlatformTime::Seconds()-Begin));MediumCandidates.Add(Key,MoveTemp(Candidates));}
        const auto* List=MediumCandidates.Find(Key);auto& Tried=MediumTried.FindOrAdd(Key);const G::Candidate* Pick=nullptr;double Best=NearM;
        if(List)for(const auto& C:*List){if(Tried.Contains(C.Id)||ConformingResident.Contains(C.Id))continue;const double D=std::hypot(C.X-WalkerM.X,C.Y-WalkerM.Y);if(D<=NearM&&(!Pick||D<Best||(D==Best&&C.Id<Pick->Id))){Pick=&C;Best=D;}}
        if(!Pick)continue;Tried.Add(Pick->Id);
        O::RootIndex Across;unsigned UsedRoots=0,UsedTriangles=0;for(const auto& Pair:ConformingResident){UsedRoots+=unsigned(Pair.Value.Roots.size());UsedTriangles+=Pair.Value.Triangles;for(const auto& Root:Pair.Value.Roots){const std::vector<O::Point> Points{{Root.NominalX,Root.NominalY},{Root.BottomX,Root.BottomY}};if(!Across.Clears(Points)){Fail(Owner,TEXT("conforming actual cross-resident roots changed"));return;}Across.Add(Points);}}
        if(UsedRoots>Conforming::NearRoots||UsedTriangles>Conforming::NearTriangles){Fail(Owner,TEXT("conforming actual budget exceeded"));return;}
        const auto FitStart=FPlatformTime::Seconds();auto Candidate=Conforming::Build(ConformingSource[Pick->Variant],Pick->X,Pick->Y,Pick->Yaw,{Key.X*TileM,Key.Y*TileM,0.},Conforming::NearRoots-UsedRoots,Conforming::NearTriangles-UsedTriangles,Sample,Light,Patch,ClearPatch,ClearRoot,Across);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_PLAN tile=%d,%d id=%016llx variant=%u source_roots=%u accepted=%u triangles=%u habitat_rejected=%u clearance_rejected=%u nominal_residual_rejected=%u spacing_rejected=%u budget_rejected=%u plan_ms=%.3f native_scale=1"),Key.X,Key.Y,static_cast<uint64>(Pick->Id),Pick->Variant,unsigned(ConformingSource[Pick->Variant].Blades.size()),unsigned(Candidate.Roots.size()),unsigned(Candidate.Indices.size()/3),Candidate.HabitatRejected,Candidate.ClearanceRejected,Candidate.ResidualRejected,Candidate.SpacingRejected,Candidate.BudgetRejected,1000.*(FPlatformTime::Seconds()-FitStart));
        if(!Candidate.Roots.empty()&&!RegisterConforming(Owner,Surface,Key,Pick->Id,FVector2D(Pick->X,Pick->Y),Candidate)){Fail(Owner,TEXT("conforming registered buffer or true contact failed"));return;}
        break; // at most one complete blade set and one native transient mesh per .25s
      }
      if(MediumSward){
        namespace G=Ecology::BermudaMediumSwardPilot;namespace M=Ecology::BermudaMicroPatch;
        if(!MediumCandidates.Contains(Key)){if(MediumDiscoveries>=G::MaxDiscoveryTilesPerRefresh)continue;++MediumDiscoveries;G::DiscoveryObservation Discovered;auto Candidates=G::Discover(Key.X,Key.Y,Seed,MediumData,true,Sample,Light,Patch,ClearPatch,&Discovered);
          UE_LOG(LogTemp,Display,TEXT("STUDIO_MEDIUM_SWARD_DISCOVER tile=%d,%d candidates=%u canonical_neighbors=9 plan_ms=%.3f no_owner_mutation=1 centers=%u habitat_rejected=%u clearance_rejected=%u rim_rejected=%u"),Key.X,Key.Y,unsigned(Candidates.size()),1000.*(FPlatformTime::Seconds()-Begin),Discovered.Centers,Discovered.HabitatRejected,Discovered.ClearanceRejected,Discovered.RimRejected);MediumCandidates.Add(Key,MoveTemp(Candidates));}
        const auto* List=MediumCandidates.Find(Key);auto& Tried=MediumTried.FindOrAdd(Key);const G::Candidate* Pick=nullptr;double Best=NearM;
        if(List)for(const auto& C:*List){if(Tried.Contains(C.Id))continue;const double D=std::hypot(C.X-WalkerM.X,C.Y-WalkerM.Y);if(D<=NearM&&(!Pick||D<Best||(D==Best&&C.Id<Pick->Id))){Pick=&C;Best=D;}}
        if(Pick){Tried.Add(Pick->Id);const double FitStart=FPlatformTime::Seconds();const auto& Part=MediumData.Part[Pick->Variant];M::Seat Seat;
          const auto AlreadyVerified=[](const M::SourcePart&){return true;}; // source Valid + actual native CPU buffer at BeginMedium
          M::FitObservation Observed;const auto Fit=M::FitAtChecked(Part,Pick->Id,Pick->X,Pick->Y,Pick->Yaw,Pick->Weight,Sample,Light,Patch,ClearPatch,ClearRoot,Seat,AlreadyVerified,&Observed);
          bool Projection=false;
          if(Fit==M::Disposition::Accepted){Projection=MediumProjectedRoots(Part,Pose(Seat.Pose));if(Projection)MediumSeats.FindOrAdd(Key).push_back(Seat);}
          UE_LOG(LogTemp,Display,TEXT("STUDIO_MEDIUM_SWARD_FIT tile=%d,%d id=%016llx variant=%u habitat_rejected=%d fit_rejected=%d clearance_rejected=%d projected_spacing_rejected=%d accepted=%d actual_root_samples=%u fit_ms=%.3f native_scale=1 attempted_root_samples=%u attempted_rim_samples=%u fit_stage=%u residual_low_m=%.9f residual_high_m=%.9f"),Key.X,Key.Y,static_cast<uint64>(Pick->Id),Pick->Variant,int32(Fit==M::Disposition::Habitat),int32(Fit==M::Disposition::Fit),int32(Fit==M::Disposition::Clearance),int32(Fit==M::Disposition::Accepted&&!Projection),int32(Projection),Projection?2*Seat.Roots:0,1000.*(FPlatformTime::Seconds()-FitStart),Observed.RootSamples,Observed.RimSamples,unsigned(Observed.Stage),Observed.LowM,Observed.HighM);
          break; // one complete new physical fit at most per .25s owner refresh
        }
        // Empty/temporarily distant new tiles must not consume the only real fit
        // slot while a known nearer tile could be attempted this refresh.
        continue;
      }
      if(MicroPacking){
        Ecology::BermudaMicroPatch::Plan MicroPlan;
        if(FeatheredBeds){
          auto Bed=Ecology::BermudaFeatheredBeds::Build(Key.X,Key.Y,Seed,FeatheredData,true,Sample,Light,Patch,ClearPatch,ClearRoot);
          UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_FEATHERED_PLAN tile=%d,%d hard_habitat=%u coherent_field=%u same_species_root_rejected=%u fringe=%u medium=%u dense=%u native_scale=1 minimum_root_separation_m=.008"),Key.X,Key.Y,Bed.HardHabitatRejected,Bed.BedFieldRejected,Bed.SameSpeciesRootRejected,Bed.AdmittedByClass[0],Bed.AdmittedByClass[1],Bed.AdmittedByClass[2]);
          MicroPlan=MoveTemp(Bed.Placement);
          for(unsigned K=0;K<=unsigned(Role::Count);++K)for(unsigned V=0;V<18u;++V){const auto& B=Blocks[K][V];if(B.Physical||B.Other||B.Heel||B.EligibleTouch||B.ExtendedTouch)
            UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_FEATHERED_BLOCK_ROLE tile=%d,%d role=%u variant=%u physical=%u other=%u heel=%u eligible_touch=%u extended_touch=%u no_owner_mutation=1"),Key.X,Key.Y,K,V,B.Physical,B.Other,B.Heel,B.EligibleTouch,B.ExtendedTouch);}
        }else if(OrganicBeds){
          auto Bed=Ecology::BermudaOrganicBeds::Build(Key.X,Key.Y,Seed,MicroData,true,Sample,Light,Patch,ClearPatch,ClearRoot);
          UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_ORGANIC_PLAN tile=%d,%d hard_habitat=%u coherent_field=%u same_species_root_rejected=%u native_scale=1 minimum_root_separation_m=.008 source_masked_fraction=.402997"),Key.X,Key.Y,Bed.HardHabitatRejected,Bed.BedFieldRejected,Bed.SameSpeciesRootRejected);
          MicroPlan=MoveTemp(Bed.Placement);
          for(unsigned K=0;K<=unsigned(Role::Count);++K)for(unsigned V=0;V<18u;++V){const auto& B=Blocks[K][V];if(B.Physical||B.Other||B.Heel||B.EligibleTouch||B.ExtendedTouch)
            UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_ORGANIC_BLOCK_ROLE tile=%d,%d role=%u variant=%u physical=%u other=%u heel=%u eligible_touch=%u extended_touch=%u no_owner_mutation=1"),Key.X,Key.Y,K,V,B.Physical,B.Other,B.Heel,B.EligibleTouch,B.ExtendedTouch);}
        }else MicroPlan=Ecology::BermudaMicroPatch::Build(Key.X,Key.Y,Seed,MicroData,true,Sample,Light,Patch,ClearPatch,ClearRoot);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_MICRO_PLAN tile=%d,%d considered=%u habitat_rejected=%u fit_rejected=%u clearance_rejected=%u budget_rejected=%u units=%u roots=%u triangles=%u canonical_neighbors=9 plan_ms=%.3f"),Key.X,Key.Y,MicroPlan.Considered,MicroPlan.HabitatRejected,MicroPlan.FitRejected,MicroPlan.ClearanceRejected,MicroPlan.BudgetRejected,MicroPlan.Submitted.Units,MicroPlan.Submitted.Roots,MicroPlan.Submitted.Triangles,1000.*(FPlatformTime::Seconds()-Begin));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_MICRO_CLEARANCE tile=%d,%d lane=%u missing_grass_parent=%u physical=%u other_plant=%u grass_heel=%u interleave_candidates=%u no_owner_mutation=1"),Key.X,Key.Y,LaneRejected,ParentRejected,PhysicalRejected,OtherPlantRejected,GrassHeelRejected,InterleaveCandidates);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_PLAN_FINGERPRINT tile=%d,%d units=%u fingerprint=%016llx exact_pose_orientation_roots=1 before_residency=1"),Key.X,Key.Y,unsigned(MicroPlan.Seats.size()),static_cast<uint64>(Ecology::BermudaPlanFingerprint::Seats(MicroPlan.Seats)));
        if(OpenBlades){
          const double StartOpen=FPlatformTime::Seconds();
          auto G=Ecology::OpenBladeGap::Build(Key.X,Key.Y,Seed,OpenData,FeatheredData,MicroPlan.Seats,true,Sample,Light,Patch,ClearPatch,ClearRoot);
          UE_LOG(LogTemp,Display,TEXT("STUDIO_OPEN_BLADE_PLAN tile=%d,%d considered=%u habitat=%u gap=%u fit=%u clearance=%u root=%u budget=%u units=%u roots=%u triangles=%u plan_ms=%.3f native_scale=1 canonical_unchanged=1"),Key.X,Key.Y,G.Considered,G.HabitatRejected,G.GapRejected,G.FitRejected,G.ClearanceRejected,G.RootRejected,G.BudgetRejected,G.Submitted.Units,G.Submitted.Roots,G.Submitted.Triangles,1000.*(FPlatformTime::Seconds()-StartOpen));
          OpenPlanned.Add(Key,MoveTemp(G));
        }
        MicroPlanned.Add(Key,MoveTemp(MicroPlan));break;
      }
      auto NewPlan=Build(Key.X,Key.Y,Seed,RootData,true,Sample,Light,Patch,ClearPatch,ClearRoot);
      UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_PLAN tile=%d,%d considered=%u habitat_rejected=%u fit_rejected=%u clearance_rejected=%u budget_rejected=%u seats=%d canonical_neighbors=9 root_source=762 native_bottoms=762 plan_ms=%.3f"),Key.X,Key.Y,NewPlan.Considered,NewPlan.HabitatRejected,NewPlan.FitRejected,NewPlan.ClearanceRejected,NewPlan.BudgetRejected,int32(NewPlan.Seats.size()),1000.*(FPlatformTime::Seconds()-Begin));
      UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_CLEARANCE tile=%d,%d lane=%u missing_grass_parent=%u physical=%u other_plant=%u grass_heel=%u interleave_candidates=%u no_owner_mutation=1"),Key.X,Key.Y,LaneRejected,ParentRejected,PhysicalRejected,OtherPlantRejected,GrassHeelRejected,InterleaveCandidates);
      for(unsigned K=0;K<=unsigned(Role::Count);++K)for(unsigned V=0;V<18u;++V){const auto& B=Blocks[K][V];if(B.Physical||B.Other||B.Heel||B.EligibleTouch||B.ExtendedTouch||B.LegacyExtendedBlock)
        UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_BLOCK_ROLE tile=%d,%d measured_variants=%d role=%u variant=%u physical=%u other=%u heel=%u eligible_touch=%u extended_touch=%u legacy_extended_block=%u touch_is_candidate_total=0 no_owner_mutation=1"),Key.X,Key.Y,int32(MeasuredPacking),K,V,B.Physical,B.Other,B.Heel,B.EligibleTouch,B.ExtendedTouch,B.LegacyExtendedBlock);}
      for(const auto& PlannedSeat:NewPlan.Seats)
      {
          UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_PLANNED_SEAT tile=%d,%d id=%016llx x_m=%.6f y_m=%.6f walker_x_m=%.6f walker_y_m=%.6f range_m=%.6f eligible_now=%d registration=0"),Key.X,Key.Y,static_cast<uint64>(PlannedSeat.Id),PlannedSeat.X,PlannedSeat.Y,WalkerM.X,WalkerM.Y,std::hypot(PlannedSeat.X-WalkerM.X,PlannedSeat.Y-WalkerM.Y),int32(std::hypot(PlannedSeat.X-WalkerM.X,PlannedSeat.Y-WalkerM.Y)<=NearM));
      }
      Planned.Add(Key,MoveTemp(NewPlan));break;
    }
    if(VendorGrass)return;
    if(ConformingSward){unsigned Roots=0,Triangles=0;for(const auto& Pair:ConformingResident){Roots+=unsigned(Pair.Value.Roots.size());Triangles+=Pair.Value.Triangles;}
      if(Roots>Conforming::NearRoots||Triangles>Conforming::NearTriangles||ConformingResident.Num()>int32(Conforming::NearUnits)){Fail(Owner,TEXT("conforming committed source budget failed"));return;}
      if(ConformingIndexDirty){const double StartIndex=FPlatformTime::Seconds();Ecology::BermudaOrganicBeds::RootIndex ActualIndex;
        for(const auto& Pair:ConformingResident)for(const auto& R:Pair.Value.Roots){const std::vector<Ecology::BermudaOrganicBeds::Point> Points{{R.NominalX,R.NominalY},{R.BottomX,R.BottomY}};if(!ActualIndex.Clears(Points)){Fail(Owner,TEXT("conforming committed cross-resident root spacing failed"));return;}ActualIndex.Add(Points);}
        ConformingIndexDirty=false;UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_ROOT_INDEX instances=%d actual_nominal_bottom_points=%u root_separation_m=.008 registered_render_buffer=1 check_ms=%.3f"),ConformingResident.Num(),2*Roots,1000.*(FPlatformTime::Seconds()-StartIndex));}
      UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_RESIDENCY units=%d roots=%u triangles=%u no_owner_mutation=1 optical_motion=0"),ConformingResident.Num(),Roots,Triangles);return;}
    if(MediumSward){if(!AdvanceMedium(Owner,Surface,Focus,WalkerM))Fail(Owner,TEXT("medium native registration/root/near budget failure"));return;}
    if(MicroPacking){AdvanceMicro(Owner,Surface,Focus,WalkerM);return;}
    std::vector<Seat> Candidates;for(const auto& Pair:Planned){const auto D=Pair.Key-Focus;if(FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<=1)Candidates.insert(Candidates.end(),Pair.Value.Seats.begin(),Pair.Value.Seats.end());}
    std::vector<uint64> Previous;for(const auto& Pair:Resident)for(uint64 Id:Pair.Value.Ids)Previous.push_back(Id);
    const auto Chosen=Near(Candidates,WalkerM.X,WalkerM.Y,Previous);TMap<FIntPoint,std::vector<Seat>> Desired;
    for(const auto& P:Chosen){const auto Key=TileOf(P.X,P.Y);if(!Key.IsSet()){Fail(Owner,TEXT("candidate outside finite Studio terrain tile domain"));return;}Desired.FindOrAdd(Key.GetValue()).push_back(P);}
    for(auto& Pair:Desired)std::sort(Pair.Value.begin(),Pair.Value.end(),[](const Seat& A,const Seat& B){return A.Id<B.Id;});
    TArray<FIntPoint> Old;Resident.GetKeys(Old);for(const auto K:Old)if(!Desired.Contains(K))Retire(Owner,K);
    // Retire changed batches before new draws: global cap never temporarily exceeded.
    for(const auto& Pair:Desired)if(const auto* R=Resident.Find(Pair.Key)){TArray<uint64> Ids;for(const auto& P:Pair.Value)Ids.Add(P.Id);if(R->Ids!=Ids)Retire(Owner,Pair.Key);}
    for(const auto& Pair:Desired)if(!Register(Owner,Surface,Pair.Key,Pair.Value)){Fail(Owner,TEXT("actual near component or terrain/query readback failed"));return;}
    unsigned Total=0;for(const auto& Pair:Resident)Total+=unsigned(Pair.Value.Ids.Num());if(Total>NearCap){Fail(Owner,TEXT("near global budget exceeded"));return;}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_RESIDENCY actual=%u near_cap=%u source_triangles=%u tiles=%d far_replacement=0 optical_cover=0"),Total,NearCap,Total*ExactTriangles,Resident.Num());
}
bool FStudioBermudaTrial::BeginMicro(AActor&,const FString& Dir)
{
    namespace Micro=Ecology::BermudaMicroPatch;
    if(!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Bermuda-Micro-"))||
       BermudaMicroApproved::SealCount!=Micro::Parts||FCString::Strlen(BermudaMicroApproved::ReceiptSHA256)!=64||
       !Match(Dir/TEXT("StudioBermudaMicroPatchRuntimeAdmission.json"),BermudaMicroApproved::ReceiptSHA1))return false;
    if(OrganicBeds&&!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Bermuda-Micro-Organic-")))return false;
    MicroData=BermudaMicroApproved::Source();if(!Micro::Valid(MicroData))return false;
    for(unsigned V=0;V<Micro::Parts;++V){
      const FString Name=FString::Printf(TEXT("SM_BermudaMicroRootUV_CPU_%02u"),V);
      const FString File=TEXT("Content/Foundry/StudioMeadowPrototype/BermudaPatch/Micro/")+Name+TEXT(".uasset");
      const FString Path=TEXT("/Game/Foundry/StudioMeadowPrototype/BermudaPatch/Micro/")+Name+TEXT(".")+Name;
      const auto& Seal=BermudaMicroApproved::Seals[V];if(!Seal.File||File!=Seal.File||!Match(FPaths::ProjectDir()/File,Seal.SHA1))return false;
      auto* Art=LoadObject<UStaticMesh>(nullptr,*Path);
#if WITH_EDITOR
      if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Pending={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
#endif
      if(!Art||Art->GetPathName()!=Path||Art->IsCompiling()||!Art->bAllowCPUAccess||!Art->HasValidRenderData(true)||Art->GetStaticMaterials().Num()!=1||Art->GetMaterial(0)!=Material.Get())return false;
      const auto& Part=MicroData.Part[V];uint32 Vertices=0;double MaxUV=0.,MaxBottom=0.;
      if(!ReadNativeAlternativeBuffer(*Art,Part,Vertices,MaxUV,MaxBottom))return false;
      MicroMeshes[V].Reset(Art);
      UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_MICRO_BUFFER variant=%u triangles=%u vertices=%u roots=%u bottoms=%u original_ordinal_denominator=762 corner_owner=1 uv_error_m=%.9f bottom_error_m=%.9f actual_cpu_render_buffer=1 optical_motion=0"),V,Part.Triangles,Vertices,unsigned(Part.Roots.size()),unsigned(Part.Roots.size()),MaxUV,MaxBottom);
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_MICRO_BEGIN source=%s tile_units=%u near_units=%u tile_roots=%u near_roots=%u tile_triangles=%u near_triangles=%u scale=1 measured_heel=1 no_owner_mutation=1"),BermudaMicroApproved::ReceiptSHA256,Micro::TileUnits,Micro::NearUnits,Micro::TileRoots,Micro::NearRoots,Micro::TileTriangles,Micro::NearTriangles);
    if(FeatheredBeds)return BeginFeathered(Dir);
    if(OrganicBeds)UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_ORGANIC_BEGIN native_scale=1 same_species_root_spacing=.008 canonical_clearance_unchanged=1 optical_cover=0"));
    return true;
}
bool FStudioBermudaTrial::BeginFeathered(const FString& Dir)
{
    namespace F=Ecology::BermudaFeatheredBeds;namespace M=Ecology::BermudaMicroPatch;
    if(!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Bermuda-Micro-Organic-Feathered-"))||
       BermudaFeatheredApproved::SealCount!=F::Parts||FCString::Strlen(BermudaFeatheredApproved::ReceiptSHA256)!=64||
       !Match(Dir/TEXT("StudioBermudaFeatheredRuntimeAdmission.json"),BermudaFeatheredApproved::ReceiptSHA1))return false;
    FeatheredData=BermudaFeatheredApproved::Source();if(!F::Valid(FeatheredData))return false;
    for(unsigned V=0;V<F::Parts;++V){
      const FString Name=FString::Printf(TEXT("SM_BermudaFeatheredRootUV_CPU_%02u"),V);
      const FString File=TEXT("Content/Foundry/StudioMeadowPrototype/BermudaPatch/Feathered/")+Name+TEXT(".uasset");
      const FString Path=TEXT("/Game/Foundry/StudioMeadowPrototype/BermudaPatch/Feathered/")+Name+TEXT(".")+Name;
      const auto& Seal=BermudaFeatheredApproved::Seals[V];if(!Seal.File||File!=Seal.File||!Match(FPaths::ProjectDir()/File,Seal.SHA1))return false;
      auto* Art=LoadObject<UStaticMesh>(nullptr,*Path);
#if WITH_EDITOR
      if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Pending={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
#endif
      if(!Art||Art->GetPathName()!=Path||Art->IsCompiling()||!Art->bAllowCPUAccess||!Art->HasValidRenderData(true)||Art->GetStaticMaterials().Num()!=1||Art->GetMaterial(0)!=Material.Get())return false;
      const auto& Part=FeatheredData.Mesh[V];uint32 Vertices=0;double MaxUV=0.,MaxBottom=0.;
      if(!ReadNativeAlternativeBuffer(*Art,Part,Vertices,MaxUV,MaxBottom))return false;
      MicroMeshes[V].Reset(Art);
      UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_FEATHERED_BUFFER variant=%u triangles=%u vertices=%u roots=%u bottoms=%u original_ordinal_denominator=762 corner_owner=1 uv_error_m=%.9f bottom_error_m=%.9f actual_cpu_render_buffer=1 optical_motion=0"),V,Part.Triangles,Vertices,unsigned(Part.Roots.size()),unsigned(Part.Roots.size()),MaxUV,MaxBottom);
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_FEATHERED_BEGIN source=%s alternatives=12 original_micro_proved=4 tile_units=%u near_units=%u tile_roots=%u near_roots=%u tile_triangles=%u near_triangles=%u scale=1 measured_heel=1 no_owner_mutation=1 optical_cover=0"),BermudaFeatheredApproved::ReceiptSHA256,M::TileUnits,M::NearUnits,M::TileRoots,M::NearRoots,M::TileTriangles,M::NearTriangles);
    return true;
}
void FStudioBermudaTrial::RetireMicro(AActor& Owner,FIntPoint Key)
{
    if(auto* Entry=MicroResident.Find(Key)){
      for(unsigned V=0;V<VariantCount();++V){auto& Part=Entry->Parts[V];if(auto* C=Part.Component.Get()){C->ClearInstances();C->UnregisterComponent();Owner.RemoveInstanceComponent(C);C->DestroyComponent();}
        if(Part.Ids.Num())UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_MICRO_RETIRE tile=%d,%d variant=%u units=%d"),Key.X,Key.Y,V,Part.Ids.Num());}
      MicroResident.Remove(Key);
    }
}
bool FStudioBermudaTrial::RegisterMicro(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const std::vector<Ecology::BermudaMicroPatch::Seat>& Desired)
{
    namespace Micro=Ecology::BermudaMicroPatch;
    if(Desired.empty())return false;
    std::array<TArray<uint64>,Ecology::BermudaFeatheredBeds::Parts> Ids;Micro::Budget Used{};
    for(const auto& S:Desired){if(S.Variant>=VariantCount()||!Micro::Admit(Used,S,{Micro::TileUnits,Micro::TileTriangles,Micro::TileRoots}))return false;Ids[S.Variant].Add(S.Pose.Id);}
    if(const auto* Prior=MicroResident.Find(Key)){bool Same=true;for(unsigned V=0;V<VariantCount();++V)if(Prior->Parts[V].Ids!=Ids[V]||(Ids[V].Num()&&!Prior->Parts[V].Component.IsValid()))Same=false;if(Same)return true;}
    RetireMicro(Owner,Key);auto& Entry=MicroResident.Add(Key);
    Ecology::BermudaOrganicBeds::RootIndex ActualRoots;unsigned ActualRootPoints=0,ActualInstances=0;
    for(unsigned V=0;V<VariantCount();++V){if(!Ids[V].Num())continue;
      auto* Art=MicroMeshes[V].Get();if(!Art||!Material.Get())return false;
      auto* Batch=NewObject<UInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Batch)return false;
      Batch->SetupAttachment(&Surface);Owner.AddInstanceComponent(Batch);Batch->ComponentTags.Add(TEXT("StudioBermudaMicroVisualTrial"));
      auto& ResidentPart=Entry.Parts[V];ResidentPart.Component=Batch;ResidentPart.Ids=Ids[V];
      Batch->SetStaticMesh(Art);Batch->SetMaterial(0,Material.Get());Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCollisionResponseToAllChannels(ECR_Ignore);
      Batch->SetCanEverAffectNavigation(false);Batch->SetGenerateOverlapEvents(false);Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(true);Batch->SetMobility(EComponentMobility::Movable);Batch->SetCullDistances(0,0);
      TArray<FTransform> Transforms;std::vector<const Micro::Seat*> Rows;
      for(const auto& S:Desired)if(S.Variant==V){Rows.push_back(&S);Transforms.Add(Pose(S.Pose));}
      Batch->AddInstances(Transforms,false,false,false);Batch->RegisterComponent();
      if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=Transforms.Num()||Batch->GetStaticMesh()!=Art||Batch->GetMaterial(0)!=Material.Get()||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Batch->CanEverAffectNavigation()||Batch->GetGenerateOverlapEvents()||Batch->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Ignore||Batch->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Ignore)return false;
      const auto Frame=Surface.GetComponentTransform();const auto& Roots=ActivePart(V).Roots;
      for(int32 I=0;I<Transforms.Num();++I){FTransform Readback;if(!Batch->GetInstanceTransform(I,Readback,false)||!Readback.Equals(Transforms[I],.001))return false;
        const auto& S=*Rows[std::size_t(I)];double MaxCollision=0.;unsigned Rays=0;
        if(FeatheredBeds){
          std::vector<Ecology::BermudaOrganicBeds::Point> Points;Points.reserve(2*Roots.size());
          for(const auto& R:Roots){const auto A=Readback.TransformPosition(FVector(R.Local.X*100.,R.Local.Y*100.,0.)),B=Readback.TransformPosition(FVector(R.Local.BottomX*100.,R.Local.BottomY*100.,0.));Points.push_back({A.X*.01,A.Y*.01});Points.push_back({B.X*.01,B.Y*.01});}
          if(!ActualRoots.Clears(Points))return false;ActualRoots.Add(Points);ActualRootPoints+=unsigned(Points.size());++ActualInstances;
        }
        for(const auto& R:Roots){const FVector BottomPoint=Frame.TransformPosition(Readback.TransformPosition(FVector(R.Local.BottomX*100.,R.Local.BottomY*100.,0.)));
          FHitResult Hit;if(!Surface.LineTraceComponent(Hit,BottomPoint+FVector(0,0,20.),BottomPoint-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)||FVector::Dist(Hit.ImpactPoint,BottomPoint)>1.6)return false;
          MaxCollision=FMath::Max(MaxCollision,FVector::Dist(Hit.ImpactPoint,BottomPoint));++Rays;}
        const auto& Root=Roots[unsigned(S.Pose.Id%Roots.size())];const FVector QueryPoint=Frame.TransformPosition(Readback.TransformPosition(FVector(Root.Local.BottomX*100.,Root.Local.BottomY*100.,0.)));
        TArray<FOverlapResult> Hits;Owner.GetWorld()->OverlapMultiByChannel(Hits,QueryPoint+FVector(0,0,4.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(8.f));for(const auto& O:Hits)if(O.GetComponent()==Batch)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_MICRO_INSTANCE tile=%d,%d variant=%u id=%016llx x_m=%.6f y_m=%.6f z_m=%.6f yaw=%.8f fit_max_m=%.6f root_samples=%u actual_bottom_rays=%u max_collision_ray_cm=%.6f query_hit=0 scale=1 visual_only=1"),Key.X,Key.Y,V,static_cast<uint64>(S.Pose.Id),S.Pose.X,S.Pose.Y,S.Pose.Z,S.Pose.Yaw,S.Pose.MaxResidualM,2*S.Roots,Rays,MaxCollision);
      }
      UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_MICRO_TILE tile=%d,%d variant=%u units=%d roots=%u triangles=%u no_collision=1 nav=0 overlap=0 pawn_query=0"),Key.X,Key.Y,V,Transforms.Num(),unsigned(Transforms.Num())*unsigned(Roots.size()),unsigned(Transforms.Num())*ActivePart(V).Triangles);
    }
    if(FeatheredBeds){
      if(ActualInstances!=Used.Units||ActualRootPoints!=2*Used.Roots)return false;
      UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_FEATHERED_ROOT_INDEX tile=%d,%d units=%u actual_transformed_nominal_bottom_points=%u root_separation_m=.008 actual_instance_transform=1"),Key.X,Key.Y,ActualInstances,ActualRootPoints);
    }
    return true;
}
void FStudioBermudaTrial::AdvanceMicro(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Focus,const FVector2D& WalkerM)
{
    namespace Micro=Ecology::BermudaMicroPatch;
    std::vector<Micro::Seat> Candidates;for(const auto& Pair:MicroPlanned){const auto D=Pair.Key-Focus;if(FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<=1)Candidates.insert(Candidates.end(),Pair.Value.Seats.begin(),Pair.Value.Seats.end());}
    std::vector<uint64> Previous;for(const auto& Pair:MicroResident)for(const auto& Part:Pair.Value.Parts)for(uint64 Id:Part.Ids)Previous.push_back(Id);
    Micro::Budget Used{};const auto Chosen=Micro::Near(Candidates,WalkerM.X,WalkerM.Y,Previous,Used);
    TMap<FIntPoint,std::vector<Micro::Seat>> Desired;
    for(const auto& S:Chosen){const auto Key=TileOf(S.Pose.X,S.Pose.Y);if(!Key.IsSet()){Fail(Owner,TEXT("micro candidate outside finite domain"));return;}Desired.FindOrAdd(Key.GetValue()).push_back(S);}
    for(auto& Pair:Desired)std::sort(Pair.Value.begin(),Pair.Value.end(),[](const auto& A,const auto& B){return A.Pose.Id<B.Pose.Id;});
    TArray<FIntPoint> Old;MicroResident.GetKeys(Old);for(const auto K:Old){const auto* Want=Desired.Find(K);const auto* Prior=MicroResident.Find(K);bool Same=Want&&Prior;
      if(Same){std::array<TArray<uint64>,Ecology::BermudaFeatheredBeds::Parts> Ids;for(const auto& S:*Want)Ids[S.Variant].Add(S.Pose.Id);for(unsigned V=0;V<VariantCount();++V)if(Prior->Parts[V].Ids!=Ids[V])Same=false;}if(!Same)RetireMicro(Owner,K);}
    for(const auto& Pair:Desired)if(!RegisterMicro(Owner,Surface,Pair.Key,Pair.Value)){Fail(Owner,TEXT("micro actual registration, root collision or query failed"));return;}
    Micro::Budget Actual{};for(const auto& Pair:MicroResident)for(unsigned V=0;V<VariantCount();++V){const auto& P=Pair.Value.Parts[V];if(P.Ids.Num()&&(!P.Component.IsValid()||!P.Component->IsRegistered()||P.Component->GetInstanceCount()!=P.Ids.Num())){Fail(Owner,TEXT("micro actual residency component mismatch"));return;}
      Actual.Units+=unsigned(P.Ids.Num());Actual.Roots+=unsigned(P.Ids.Num())*unsigned(ActivePart(V).Roots.size());Actual.Triangles+=unsigned(P.Ids.Num())*ActivePart(V).Triangles;}
    if(Actual.Units!=Used.Units||Actual.Roots!=Used.Roots||Actual.Triangles!=Used.Triangles||Actual.Units>Micro::NearUnits||Actual.Roots>Micro::NearRoots||Actual.Triangles>Micro::NearTriangles){Fail(Owner,TEXT("micro actual near budget mismatch"));return;}
    if(FeatheredBeds)UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_FEATHERED_RESIDENCY units=%u roots=%u triangles=%u tiles=%d canonical_unchanged=1 optical_cover=0"),Actual.Units,Actual.Roots,Actual.Triangles,MicroResident.Num());
    std::vector<std::uint64_t> ActualIds;for(const auto& Pair:MicroResident)for(const auto& Part:Pair.Value.Parts)for(uint64 Id:Part.Ids)ActualIds.push_back(Id);
    std::vector<std::uint64_t> SelectedIds;for(const auto& Seat:Chosen)SelectedIds.push_back(Seat.Pose.Id);
    const uint64 ActualFingerprint=Ecology::BermudaPlanFingerprint::Ids(ActualIds),DesiredFingerprint=Ecology::BermudaPlanFingerprint::Ids(SelectedIds);
    std::sort(ActualIds.begin(),ActualIds.end());std::sort(SelectedIds.begin(),SelectedIds.end());
    if(ActualIds!=SelectedIds||ActualFingerprint!=DesiredFingerprint){Fail(Owner,TEXT("micro actual residency identity mismatch"));return;}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_RESIDENT_FINGERPRINT walker_xy=%.9f,%.9f focus=%d,%d previous=%u previous_fingerprint=%016llx chosen=%u chosen_pose_fingerprint=%016llx actual_fingerprint=%016llx candidate_fingerprint=%016llx enter_m=10 exit_m=12 actual_registered=1"),WalkerM.X,WalkerM.Y,Focus.X,Focus.Y,unsigned(Previous.size()),static_cast<uint64>(Ecology::BermudaPlanFingerprint::Ids(Previous)),unsigned(Chosen.size()),static_cast<uint64>(Ecology::BermudaPlanFingerprint::Seats(Chosen)),ActualFingerprint,static_cast<uint64>(Ecology::BermudaPlanFingerprint::Seats(Candidates)));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_BERMUDA_MICRO_RESIDENCY units=%u roots=%u triangles=%u tiles=%d no_owner_mutation=1 optical_cover=0"),Actual.Units,Actual.Roots,Actual.Triangles,MicroResident.Num());
    if(OpenBlades&&!AdvanceOpenBlades(Owner,Surface,Focus,WalkerM,ActualFingerprint)){Fail(Owner,TEXT("actual open blade gap registration or combined root index failed"));return;}
}

bool FStudioBermudaTrial::BeginOpenBlades(const FString& Dir)
{
    namespace G=Ecology::OpenBladeGap;
    if(!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Bermuda-Micro-Organic-Feathered-OpenBlade-"))||
       OpenBladeGapApproved::SealCount!=11||FCString::Strlen(OpenBladeGapApproved::ReceiptSHA256)!=64||
       !Match(Dir/TEXT("StudioOpenBladeGapRuntimeAdmission.json"),OpenBladeGapApproved::ReceiptSHA1))return false;
    OpenData=OpenBladeGapApproved::Data();if(!G::Valid(OpenData))return false;
    TSet<FString> Exact;for(const auto& S:OpenBladeGapApproved::Seals){
      if(!S.File||!S.SHA1||Exact.Contains(S.File)||!Match(FPaths::ProjectDir()/S.File,S.SHA1))return false;Exact.Add(S.File);}
    constexpr TCHAR Prefix[]=TEXT("Content/Foundry/Scans/Grass/grass_medium_01_2k/");
    constexpr TCHAR LivingPrefix[]=TEXT("Content/Foundry/RuntimeFoliage/LivingGround/");
    for(const TCHAR* Rel:{TEXT("Materials/grass_medium_01.uasset"),TEXT("Textures/grass_medium_01_diff-grass_medium_01_alpha.uasset"),TEXT("Textures/grass_medium_01_nor_gl.uasset"),TEXT("Textures/grass_medium_01_rough.uasset")})
        if(!Exact.Contains(FString(Prefix)+Rel))return false;
    for(const TCHAR* Rel:{TEXT("M_LivingGrass.uasset"),TEXT("MI_LivingGrass_Parent0.uasset"),TEXT("MI_LivingGrass.uasset"),TEXT("MPC_LivingGroundWind.uasset")})
        if(!Exact.Contains(FString(LivingPrefix)+Rel))return false;
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingGrass.MI_LivingGrass"));
    if(!Mat||Mat->GetBlendMode()!=BLEND_Opaque||!Mat->IsTwoSided()||!Mat->GetShadingModels().HasShadingModel(MSM_TwoSidedFoliage))return false;
    for(unsigned V=0;V<G::Parts;++V){const FString Name=FString::Printf(TEXT("grass_medium_01_tiny_%c_LOD0"),TCHAR('a'+V));
      const FString File=FString(Prefix)+TEXT("StaticMeshes/")+Name+TEXT(".uasset"),Path=TEXT("/Game/Foundry/Scans/Grass/grass_medium_01_2k/StaticMeshes/")+Name+TEXT(".")+Name;
      if(!Exact.Contains(File))return false;auto* Art=LoadObject<UStaticMesh>(nullptr,*Path);
#if WITH_EDITOR
      if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Pending={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
#endif
      if(!Art||Art->GetPathName()!=Path||Art->IsCompiling()||Art->bAllowCPUAccess||!Art->HasValidRenderData(true)||unsigned(Art->GetNumTriangles(0))!=OpenData.Mesh[V].Triangles||
         Art->GetStaticMaterials().Num()!=1||!Art->GetMaterial(0)||Art->GetMaterial(0)->GetPathName()!=TEXT("/Game/Foundry/Scans/Grass/grass_medium_01_2k/Materials/grass_medium_01.grass_medium_01"))return false;
      const FBox Bounds=Art->GetBoundingBox();const FVector Heel(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z);
      if(!Bounds.IsValid||FVector::Dist(Heel,OpenBladeGapApproved::HeelCm(V))>.002||FMath::Abs(Bounds.GetSize().Z-OpenBladeGapApproved::HeightCm(V))>.002)return false;
      OpenMeshes[V].Reset(Art);
      UE_LOG(LogTemp,Display,TEXT("STUDIO_OPEN_BLADE_SOURCE variant=%u native_variant=%u triangles=%u roots=%u heel_cm=%.8f,%.8f,%.8f height_cm=%.8f actual_cpu_access=0 prior_fresh_geometry=1 native_scale=1"),V,OpenData.Mesh[V].NativeVariant,OpenData.Mesh[V].Triangles,unsigned(OpenData.Mesh[V].Roots.size()),Heel.X,Heel.Y,Heel.Z,Bounds.GetSize().Z);
    }
    OpenMaterial.Reset(Mat);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_OPEN_BLADE_BEGIN source=%s alternatives=3 tile_units=%u near_units=%u tile_roots=%u near_roots=%u tile_triangles=%u near_triangles=%u no_owner_mutation=1 optical_motion=0"),OpenBladeGapApproved::ReceiptSHA256,G::TileCap.Units,G::NearCap.Units,G::TileCap.Roots,G::NearCap.Roots,G::TileCap.Triangles,G::NearCap.Triangles);
    return true;
}
void FStudioBermudaTrial::RetireOpenBlades(AActor& Owner,FIntPoint Key)
{
    if(auto* Entry=OpenResident.Find(Key)){
      for(unsigned V=0;V<Ecology::OpenBladeGap::Parts;++V){auto& Part=Entry->Parts[V];if(auto* C=Part.Component.Get()){C->ClearInstances();C->UnregisterComponent();Owner.RemoveInstanceComponent(C);C->DestroyComponent();}
        if(Part.Ids.Num())UE_LOG(LogTemp,Display,TEXT("STUDIO_OPEN_BLADE_RETIRE tile=%d,%d variant=%u units=%d"),Key.X,Key.Y,V,Part.Ids.Num());}
      OpenResident.Remove(Key);LastMixedRootFingerprint=0;
    }
}
bool FStudioBermudaTrial::RegisterOpenBlades(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const std::vector<Ecology::OpenBladeGap::Unit>& Desired)
{
    namespace G=Ecology::OpenBladeGap;namespace M=Ecology::BermudaMicroPatch;
    if(Desired.empty())return false;std::array<TArray<uint64>,G::Parts> Ids;M::Budget Used{};
    for(const auto& S:Desired){if(S.Variant>=G::Parts||!G::Admit(Used,S,G::TileCap))return false;Ids[S.Variant].Add(S.Pose.Id);}
    if(const auto* Prior=OpenResident.Find(Key)){bool Same=true;for(unsigned V=0;V<G::Parts;++V)if(Prior->Parts[V].Ids!=Ids[V]||(Ids[V].Num()&&!Prior->Parts[V].Component.IsValid()))Same=false;if(Same)return true;}
    RetireOpenBlades(Owner,Key);auto& Entry=OpenResident.Add(Key);
    for(unsigned V=0;V<G::Parts;++V){if(!Ids[V].Num())continue;auto* Art=OpenMeshes[V].Get();if(!Art||!OpenMaterial.Get())return false;
      auto* Batch=NewObject<UInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Batch)return false;
      Batch->SetupAttachment(&Surface);Owner.AddInstanceComponent(Batch);Batch->ComponentTags.Add(TEXT("StudioOpenBladeGapVisualTrial"));auto& Part=Entry.Parts[V];Part.Component=Batch;Part.Ids=Ids[V];
      Batch->SetStaticMesh(Art);Batch->SetMaterial(0,OpenMaterial.Get());Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCollisionResponseToAllChannels(ECR_Ignore);Batch->SetCanEverAffectNavigation(false);Batch->SetGenerateOverlapEvents(false);Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(true);Batch->SetMobility(EComponentMobility::Movable);Batch->SetCullDistances(0,0);Batch->SetBoundsScale(1.55f);
      const FVector Heel=OpenBladeGapApproved::HeelCm(V);const double Height=OpenBladeGapApproved::HeightCm(V);
      Batch->SetCustomPrimitiveDataFloat(20,float(Heel.Z));Batch->SetCustomPrimitiveDataFloat(21,float(Height));Batch->SetCustomPrimitiveDataFloat(22,float(Heel.X));Batch->SetCustomPrimitiveDataFloat(23,float(Heel.Y));
      TArray<FTransform> Transforms;std::vector<const G::Unit*> Rows;
      for(const auto& S:Desired)if(S.Variant==V){auto T=Pose(S.Pose);T.AddToTranslation(-T.TransformVector(Heel));Transforms.Add(T);Rows.push_back(&S);}
      Batch->ComponentTags.Add(FName(*FString::Printf(TEXT("StudioOpenBladeVariant_%u"),V)));
      for(int32 I=0;I<Part.Ids.Num();++I)Batch->ComponentTags.Add(FName(*FString::Printf(TEXT("StudioOpenBladeId_%d_%016llx"),I,Part.Ids[I])));
      Batch->AddInstances(Transforms,false,false,false);Batch->RegisterComponent();
      const auto& CPD=Batch->GetCustomPrimitiveData().Data;const float Wanted[]={float(Heel.Z),float(Height),float(Heel.X),float(Heel.Y)};
      if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=Transforms.Num()||Batch->GetStaticMesh()!=Art||Batch->GetMaterial(0)!=OpenMaterial.Get()||
         Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Batch->CanEverAffectNavigation()||Batch->GetGenerateOverlapEvents()||Batch->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Ignore||Batch->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Ignore||CPD.Num()<24)return false;
      for(int32 K=0;K<4;++K)if(CPD[20+K]!=Wanted[K])return false;
      const auto Frame=Surface.GetComponentTransform();
      for(int32 I=0;I<Transforms.Num();++I){FTransform Readback;if(!Batch->GetInstanceTransform(I,Readback,false)||!Readback.Equals(Transforms[I],.001)||!Readback.GetScale3D().Equals(FVector::OneVector,.00001))return false;
        const auto& S=*Rows[std::size_t(I)];double MaxRay=0.;unsigned Rays=0;
        for(const auto& Root:OpenData.Mesh[V].Roots){const auto& P=Root.Bottom;
          const FVector Point=Frame.TransformPosition(Readback.TransformPosition(Heel+FVector(P.X*100.,P.Y*100.,P.Z*100.)));
          FHitResult Hit;if(!Surface.LineTraceComponent(Hit,Point+FVector(0.,0.,20.),Point-FVector(0.,0.,20.),FCollisionQueryParams::DefaultQueryParam)||FVector::Dist(Hit.ImpactPoint,Point)>.81)return false;
          MaxRay=FMath::Max(MaxRay,FVector::Dist(Hit.ImpactPoint,Point));++Rays;
          TArray<FOverlapResult> Hits;Owner.GetWorld()->OverlapMultiByChannel(Hits,Point+FVector(0.,0.,4.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(8.f));for(const auto& H:Hits)if(H.GetComponent()==Batch)return false;
        }
        const FVector ActualTranslation=Readback.GetTranslation();const FQuat ActualRotation=Readback.GetRotation();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_OPEN_BLADE_TRANSFORM id=%016llx translation_cm=%.9f,%.9f,%.9f rotation=%.9f,%.9f,%.9f,%.9f actual_registered=1 baked_heel_compensated=1"),static_cast<uint64>(S.Pose.Id),ActualTranslation.X,ActualTranslation.Y,ActualTranslation.Z,ActualRotation.X,ActualRotation.Y,ActualRotation.Z,ActualRotation.W);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_OPEN_BLADE_INSTANCE tile=%d,%d variant=%u id=%016llx x_m=%.8f y_m=%.8f z_m=%.8f yaw=%.8f roots=%u triangles=%u actual_bottom_rays=%u max_collision_ray_cm=%.6f actual_pose=1 actual_cpd=1 source_root_metadata=1 cpu_buffer_readback=0 query_hit=0 scale=1"),Key.X,Key.Y,V,static_cast<uint64>(S.Pose.Id),S.Pose.X,S.Pose.Y,S.Pose.Z,S.Pose.Yaw,S.Roots,S.Triangles,Rays,MaxRay);
      }
      UE_LOG(LogTemp,Display,TEXT("STUDIO_OPEN_BLADE_TILE tile=%d,%d variant=%u units=%d roots=%u triangles=%u no_collision=1 nav=0 overlap=0"),Key.X,Key.Y,V,Transforms.Num(),unsigned(Transforms.Num())*unsigned(OpenData.Mesh[V].Roots.size()),unsigned(Transforms.Num())*OpenData.Mesh[V].Triangles);
    }
    LastMixedRootFingerprint=0;return true;
}
bool FStudioBermudaTrial::AdvanceOpenBlades(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Focus,const FVector2D& WalkerM,uint64 MicroFingerprint)
{
    namespace G=Ecology::OpenBladeGap;namespace M=Ecology::BermudaMicroPatch;namespace O=Ecology::BermudaOrganicBeds;
    std::vector<G::Unit> Candidates;for(const auto& Pair:OpenPlanned){const auto D=Pair.Key-Focus;if(FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<=1)Candidates.insert(Candidates.end(),Pair.Value.Seats.begin(),Pair.Value.Seats.end());}
    std::vector<uint64> Previous;for(const auto& Pair:OpenResident)for(const auto& Part:Pair.Value.Parts)for(uint64 Id:Part.Ids)Previous.push_back(Id);
    M::Budget Used{};const auto Chosen=G::Near(Candidates,WalkerM.X,WalkerM.Y,Previous,Used);TMap<FIntPoint,std::vector<G::Unit>> Desired;
    for(const auto& S:Chosen){const auto Key=TileOf(S.Pose.X,S.Pose.Y);if(!Key.IsSet())return false;Desired.FindOrAdd(Key.GetValue()).push_back(S);}
    for(auto& Pair:Desired)std::sort(Pair.Value.begin(),Pair.Value.end(),[](const auto& A,const auto& B){return A.Pose.Id<B.Pose.Id;});
    TArray<FIntPoint> Old;OpenResident.GetKeys(Old);for(const auto Key:Old)if(!Desired.Contains(Key))RetireOpenBlades(Owner,Key);
    for(const auto& Pair:Desired)if(!RegisterOpenBlades(Owner,Surface,Pair.Key,Pair.Value))return false;
    M::Budget Actual{};std::vector<std::uint64_t> ActualIds,ChosenIds;for(const auto& S:Chosen)ChosenIds.push_back(S.Pose.Id);
    for(const auto& Pair:OpenResident)for(unsigned V=0;V<G::Parts;++V){const auto& Part=Pair.Value.Parts[V];if(Part.Ids.Num()&&(!Part.Component.IsValid()||!Part.Component->IsRegistered()||Part.Component->GetInstanceCount()!=Part.Ids.Num()))return false;
      Actual.Units+=unsigned(Part.Ids.Num());Actual.Roots+=unsigned(Part.Ids.Num())*unsigned(OpenData.Mesh[V].Roots.size());Actual.Triangles+=unsigned(Part.Ids.Num())*OpenData.Mesh[V].Triangles;
      for(uint64 Id:Part.Ids)ActualIds.push_back(Id);}
    std::sort(ActualIds.begin(),ActualIds.end());std::sort(ChosenIds.begin(),ChosenIds.end());
    if(ActualIds!=ChosenIds||Actual.Units!=Used.Units||Actual.Roots!=Used.Roots||Actual.Triangles!=Used.Triangles||Actual.Units>G::NearCap.Units||Actual.Roots>G::NearCap.Roots||Actual.Triangles>G::NearCap.Triangles)return false;
    const uint64 Fingerprint=ForestArt::Mix(MicroFingerprint^Ecology::BermudaPlanFingerprint::Ids(ActualIds));
    if(Fingerprint!=LastMixedRootFingerprint){
      O::RootIndex Index;unsigned FeatherPoints=0,GapPoints=0;
      for(const auto& Pair:MicroResident)for(unsigned V=0;V<VariantCount();++V){const auto& Part=Pair.Value.Parts[V];auto* Batch=Part.Component.Get();if(!Part.Ids.Num())continue;if(!Batch)return false;
        for(int32 I=0;I<Part.Ids.Num();++I){FTransform T;if(!Batch->GetInstanceTransform(I,T,false))return false;
          std::vector<O::Point> Points;for(const auto& R:ActivePart(V).Roots){const auto& A=R.Local;const FVector N=T.TransformPosition(FVector(A.X*100.,A.Y*100.,0.)),B=T.TransformPosition(FVector(A.BottomX*100.,A.BottomY*100.,0.));Points.push_back({N.X*.01,N.Y*.01});Points.push_back({B.X*.01,B.Y*.01});}
          Index.Add(Points);FeatherPoints+=unsigned(Points.size());}}
      for(const auto& Pair:OpenResident)for(unsigned V=0;V<G::Parts;++V){const auto& Part=Pair.Value.Parts[V];auto* Batch=Part.Component.Get();if(!Part.Ids.Num())continue;if(!Batch)return false;const FVector Heel=OpenBladeGapApproved::HeelCm(V);
        for(int32 I=0;I<Part.Ids.Num();++I){FTransform T;if(!Batch->GetInstanceTransform(I,T,false))return false;
          std::vector<O::Point> Points;for(const auto& R:OpenData.Mesh[V].Roots)for(const auto& P:{R.Nominal,R.Bottom}){const FVector N=T.TransformPosition(Heel+FVector(P.X*100.,P.Y*100.,P.Z*100.));Points.push_back({N.X*.01,N.Y*.01});}
          if(!Index.Clears(Points))return false;Index.Add(Points);GapPoints+=unsigned(Points.size());}}
      if(GapPoints!=2*Actual.Roots)return false;LastMixedRootFingerprint=Fingerprint;
      UE_LOG(LogTemp,Display,TEXT("STUDIO_OPEN_BLADE_MIXED_ROOT_INDEX feathered_points=%u open_points=%u actual_instance_transforms=1 metadata_from_fresh_source=1 root_separation_m=.008 across_resident_tiles=1"),FeatherPoints,GapPoints);
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_OPEN_BLADE_RESIDENCY units=%u roots=%u triangles=%u tiles=%d no_owner_mutation=1 optical_cover=0"),Actual.Units,Actual.Roots,Actual.Triangles,OpenResident.Num());
    return true;
}
bool FStudioBermudaTrial::BeginMedium(const FString& Dir)
{
    namespace G=Ecology::BermudaMediumSwardPilot;
    const TCHAR* Prefix=ConformingSward?TEXT("WayfinderTest-Studio-Coverage-Bermuda-ConformingSward-"):TEXT("WayfinderTest-Studio-Coverage-Bermuda-MediumSward-");
    constexpr TCHAR MediumPath[]=TEXT("/Game/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/M_BermudaMediumSwardRootWind.M_BermudaMediumSwardRootWind");
    if(!FPaths::GetCleanFilename(Dir).StartsWith(Prefix)||BermudaMediumSwardApproved::SealCount!=10||FCString::Strlen(BermudaMediumSwardApproved::ReceiptSHA256)!=64||
       !Match(Dir/TEXT("StudioBermudaMediumSwardRuntimeAdmission.json"),BermudaMediumSwardApproved::ReceiptSHA1))return false;
    TSet<FString> Allowed;for(const auto* P:ExactFiles)Allowed.Add(P);
    for(const auto* P:{TEXT("Content/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/M_BermudaMediumSwardRootWind.uasset"),TEXT("Content/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/SM_BermudaMediumSwardRootUV_CPU_00.uasset"),TEXT("Content/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/SM_BermudaMediumSwardRootUV_CPU_01.uasset")})Allowed.Add(P);
    TSet<FString> Seen;for(const auto& Seal:BermudaMediumSwardApproved::Seals){if(!Seal.File)return false;const FString File=Seal.File;if(!Allowed.Contains(File)||Seen.Contains(File)||!Match(FPaths::ProjectDir()/File,Seal.SHA1))return false;Seen.Add(File);}
    if(Seen.Num()!=Allowed.Num())return false;
    MediumData=BermudaMediumSwardApproved::Source();if(!G::Valid(MediumData))return false;
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,MediumPath);if(!Mat||Mat->GetPathName()!=MediumPath||Mat->GetBlendMode()!=BLEND_Masked||!Mat->IsTwoSided()||!Mat->GetShadingModels().HasShadingModel(MSM_TwoSidedFoliage)||!FMath::IsNearlyEqual(Mat->GetOpacityMaskClipValue(),.333f,.00001f))return false;
    MediumMaterial.Reset(Mat);
    for(unsigned V=0;V<G::Parts;++V){
      const FString Name=FString::Printf(TEXT("SM_BermudaMediumSwardRootUV_CPU_%02u"),V),Path=TEXT("/Game/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/")+Name+TEXT(".")+Name;
      auto* Art=LoadObject<UStaticMesh>(nullptr,*Path);
#if WITH_EDITOR
      if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Pending={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
#endif
      if(!Art||Art->GetPathName()!=Path||Art->IsCompiling()||!Art->bAllowCPUAccess||!Art->HasValidRenderData(true)||Art->GetStaticMaterials().Num()!=1||Art->GetMaterial(0)!=Mat)return false;
      const auto& Part=MediumData.Part[V];uint32 Vertices=0;double MaxUV=0.,MaxBottom=0.;
      if(!ReadNativeAlternativeBuffer<G::RootDenominator>(*Art,Part,Vertices,MaxUV,MaxBottom,.097751)||!MediumProjectedRoots(Part,FTransform::Identity))return false;
      MediumMeshes[V].Reset(Art);
      if(ConformingSward){if(!DecodeConformingSource(*Art,Part,ConformingSource[V]))return false;UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_SOURCE variant=%u roots=%u triangles=%u vertices=%u exact_corner_owner=1 source_uv0=1 source_uv1_uv2=1 source_basis_color=1"),V,unsigned(ConformingSource[V].Blades.size()),ConformingSource[V].Triangles,unsigned(ConformingSource[V].Vertices.size()));}
      UE_LOG(LogTemp,Display,TEXT("STUDIO_MEDIUM_SWARD_BUFFER variant=%u triangles=%u vertices=%u roots=%u bottoms=%u original_ordinal_denominator=4096 corner_owner=1 uv_error_m=%.9f bottom_error_m=%.9f actual_cpu_render_buffer=1 source_root_separation_m=.008 optical_motion=0"),V,Part.Triangles,Vertices,unsigned(Part.Roots.size()),unsigned(Part.Roots.size()),MaxUV,MaxBottom);
    }
    if(ConformingSward){UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_BEGIN source=%s alternatives=2 near_units=4 near_roots=16384 near_triangles=120000 max_new_fit_per_refresh=1 max_new_draw_per_refresh=1 native_scale=1 original_canonical=1 no_far_replacement=1 optical_motion=0"),BermudaMediumSwardApproved::ReceiptSHA256);return true;}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_MEDIUM_SWARD_BEGIN source=%s alternatives=2 near_units=%u near_roots=%u near_triangles=%u max_new_fit_per_refresh=1 max_new_draw_per_refresh=1 native_scale=1 original_canonical=1 no_far_replacement=1 optical_cover=0"),BermudaMediumSwardApproved::ReceiptSHA256,G::NearUnits,G::NearRoots,G::NearTriangles);
    return true;
}
void FStudioBermudaTrial::RetireConforming(AActor& Owner,uint64 Id)
{
    if(auto* Entry=ConformingResident.Find(Id)){bool Removed=false;if(auto* C=Entry->Component.Get()){const bool Was=C->IsRegistered();C->UnregisterComponent();Removed=Was&&!C->IsRegistered();Owner.RemoveInstanceComponent(C);C->DestroyComponent();}
      if(auto* Tried=MediumTried.Find(Entry->Tile))Tried->Remove(Id);UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_RETIRE id=%016llx roots=%u triangles=%u actual=%d"),Id,unsigned(Entry->Roots.size()),Entry->Triangles,int32(Removed));ConformingResident.Remove(Id);ConformingIndexDirty=true;}
}
bool FStudioBermudaTrial::CullConforming(AActor& Owner,const FVector2D& WalkerM,FIntPoint Focus)
{
    TArray<uint64> Lost;for(const auto& Pair:ConformingResident){const auto& E=Pair.Value;const auto D=E.Tile-Focus;
      if(ConformingInvalid.Contains(E.Tile)||FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))>1||FVector2D::Distance(E.Center,WalkerM)>ExitM)Lost.Add(Pair.Key);
      else if(!E.Component.IsValid()||!E.Component->IsRegistered()||E.Component->GetStaticMesh()!=E.Art.Get()||E.Component->GetMaterial(0)!=MediumMaterial.Get()||!E.Component->GetComponentTransform().Equals(E.Pose,.001))return false;}
    for(uint64 Id:Lost)RetireConforming(Owner,Id);ConformingInvalid.Reset();return true;
}
bool FStudioBermudaTrial::RegisterConforming(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,uint64 Id,const FVector2D& Center,const ConformingMesh& MeshData)
{
    const auto StageFailure=[&](const TCHAR* Stage){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=%s"),Id,Stage);return false;};
    if(!Id||ConformingResident.Contains(Id)||!MediumMaterial.Get()||MeshData.Roots.empty()||MeshData.Indices.empty()||MeshData.Indices.size()%3||ConformingResident.Num()>=int32(Conforming::NearUnits))return StageFailure(TEXT("input_budget"));
    const auto Frame=Surface.GetComponentTransform();if(!Frame.GetScale3D().Equals(FVector::OneVector,.00001)||!Frame.GetRotation().Equals(FQuat::Identity,.00001))return StageFailure(TEXT("surface_frame"));
    const double Start=FPlatformTime::Seconds();FMeshDescription Desc;if(!BuildConformingDescription(MeshData,Desc))return StageFailure(TEXT("mesh_description"));
    auto* Art=NewObject<UStaticMesh>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Art)return StageFailure(TEXT("transient_mesh"));
    TStrongObjectPtr<UStaticMesh> Keep(Art);Art->bAllowCPUAccess=true;Art->GetStaticMaterials().Add(FStaticMaterial(MediumMaterial.Get(),FName(TEXT("ConformingRootWind"))));
    // Pure transient render geometry. No asset/package writes and no collision
    // creation. Full UV precision is required by the actual rootwind shader.
    UStaticMesh::FBuildMeshDescriptionsParams Params;Params.bFastBuild=true;Params.bCommitMeshDescription=false;Params.bMarkPackageDirty=false;Params.bAllowCpuAccess=true;Params.bBuildSimpleCollision=false;
    UStaticMesh::FBuildMeshDescriptionsLODParams LOD;LOD.bUseFullPrecisionUVs=true;LOD.bUseHighPrecisionTangentBasis=true;Params.PerLODOverrides.Add(LOD);
    // Actual source shader clamps bendAngle<=.58 and height<=.097751m:
    // horizontal displacement <5.36cm, vertical contraction <1.6cm.
    Art->SetPositiveBoundsExtension(FVector(6.,6.,2.));Art->SetNegativeBoundsExtension(FVector(6.,6.,2.));
    TArray<const FMeshDescription*> Descs{&Desc};if(!Art->BuildFromMeshDescriptions(Descs,Params)||Art->IsCompiling()||!Art->HasValidRenderData(true))return StageFailure(TEXT("fast_mesh_build"));
    auto* Batch=NewObject<UStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Batch)return StageFailure(TEXT("component_create"));
    auto& Entry=ConformingResident.Add(Id);Entry.Art.Reset(Art);Entry.Component=Batch;Entry.Tile=Key;Entry.Center=Center;Entry.Roots=MeshData.Roots;Entry.Triangles=unsigned(MeshData.Indices.size()/3);
    Batch->SetupAttachment(&Surface);Owner.AddInstanceComponent(Batch);Batch->SetMobility(EComponentMobility::Movable);Batch->SetRelativeLocation(FVector(Key.X*ForestArt::TileM*100.,Key.Y*ForestArt::TileM*100.,0.));
    Batch->ComponentTags.Add(TEXT("StudioConformingSwardVisualTrial"));Batch->ComponentTags.Add(FName(*FString::Printf(TEXT("StudioConformingSwardId_%016llx"),Id)));
    Batch->SetStaticMesh(Art);Batch->SetMaterial(0,MediumMaterial.Get());Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCollisionResponseToAllChannels(ECR_Ignore);Batch->SetCanEverAffectNavigation(false);Batch->SetGenerateOverlapEvents(false);Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(true);Batch->RegisterComponent();
    const auto Actual=Batch->GetComponentTransform();const FVector Origin=Frame.TransformPosition(FVector(Key.X*ForestArt::TileM*100.,Key.Y*ForestArt::TileM*100.,0.));double PosError=0.,UVError=0.,BasisError=0.;
    const bool Registered=Batch->IsRegistered(),MeshExact=Batch->GetStaticMesh()==Art,MaterialExact=Batch->GetMaterial(0)==MediumMaterial.Get(),ScaleExact=Actual.GetScale3D().Equals(FVector::OneVector,.00001),RotationExact=Actual.GetRotation().Equals(FQuat::Identity,.00001),OriginExact=Actual.GetTranslation().Equals(Origin,.001);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_COMPONENT id=%016llx registered=%d exact_mesh=%d exact_material=%d collision=%d nav=%d overlap=%d pawn_response=%d visibility_response=%d scale_unit=%d rotation_identity=%d origin_exact=%d origin_error_cm=%.9f"),Id,int32(Registered),int32(MeshExact),int32(MaterialExact),int32(Batch->GetCollisionEnabled()),int32(Batch->CanEverAffectNavigation()),int32(Batch->GetGenerateOverlapEvents()),int32(Batch->GetCollisionResponseToChannel(ECC_Pawn)),int32(Batch->GetCollisionResponseToChannel(ECC_Visibility)),int32(ScaleExact),int32(RotationExact),int32(OriginExact),FVector::Dist(Actual.GetTranslation(),Origin));
    if(!Registered||!MeshExact||!MaterialExact||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Batch->CanEverAffectNavigation()||Batch->GetGenerateOverlapEvents()||Batch->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Ignore||Batch->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Ignore||!ScaleExact||!RotationExact||!OriginExact)return StageFailure(TEXT("component_authority"));
    if(!ReadConformingBuffer(*Art,MeshData,Id,PosError,UVError,BasisError))return false;
    Entry.Pose=Actual;
    unsigned RootRays=0;double BottomError=0.,NominalError=0.;Ecology::BermudaOrganicBeds::RootIndex RootProof;
    for(const auto& Root:Entry.Roots){const std::vector<Ecology::BermudaOrganicBeds::Point> Points{{Root.NominalX,Root.NominalY},{Root.BottomX,Root.BottomY}};if(!RootProof.Clears(Points)){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=root_spacing ordinal=%u"),Id,Root.Ordinal);return false;}RootProof.Add(Points);
      const FVector LocalBottom((Root.BottomX-Key.X*ForestArt::TileM)*100.,(Root.BottomY-Key.Y*ForestArt::TileM)*100.,Root.BottomZ*100.);
      const FVector LocalNominal((Root.NominalX-Key.X*ForestArt::TileM)*100.,(Root.NominalY-Key.Y*ForestArt::TileM)*100.,Root.BottomZ*100.);
      for(int32 N=0;N<2;++N){const FVector World=Actual.TransformPosition(N?LocalNominal:LocalBottom);FHitResult Hit;
        if(!Surface.LineTraceComponent(Hit,World+FVector(0,0,20.),World-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=terrain_ray_miss ordinal=%u nominal=%d world_cm=%.6f,%.6f,%.6f"),Id,Root.Ordinal,N,World.X,World.Y,World.Z);return false;}
        const double Error=FVector::Dist(Hit.ImpactPoint,World);if(Error>1.6){UE_LOG(LogTemp,Error,TEXT("STUDIO_CONFORMING_SWARD_FAILURE id=%016llx stage=terrain_ray_residual ordinal=%u nominal=%d error_cm=%.9f world_cm=%.6f,%.6f,%.6f impact_cm=%.6f,%.6f,%.6f"),Id,Root.Ordinal,N,Error,World.X,World.Y,World.Z,Hit.ImpactPoint.X,Hit.ImpactPoint.Y,Hit.ImpactPoint.Z);return false;}if(N)NominalError=FMath::Max(NominalError,Error);else BottomError=FMath::Max(BottomError,Error);++RootRays;}
      UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_ROOT id=%016llx ordinal=%u nominal_m=%.9f,%.9f bottom_m=%.9f,%.9f,%.9f nominal_residual_m=%.9f actual_mesh_buffer=1 actual_rays=2"),Id,Root.Ordinal,Root.NominalX,Root.NominalY,Root.BottomX,Root.BottomY,Root.BottomZ,Root.NominalResidualM);}
    const auto& Witness=Entry.Roots[Id%Entry.Roots.size()];const FVector Query=Frame.TransformPosition(FVector(Witness.BottomX*100.,Witness.BottomY*100.,Witness.BottomZ*100.));TArray<FOverlapResult> Hits;Owner.GetWorld()->OverlapMultiByChannel(Hits,Query+FVector(0,0,4.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(8.f));for(const auto& Hit:Hits)if(Hit.GetComponent()==Batch)return StageFailure(TEXT("unexpected_pawn_overlap"));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_CONFORMING_SWARD_INSTANCE id=%016llx tile=%d,%d center_m=%.9f,%.9f roots=%u triangles=%u vertices=%u actual_nominal_bottom_rays=%u bottom_error_cm=%.9f nominal_error_cm=%.9f pos_error_cm=%.9f uv_error=%.9f basis_error=%.9f full_precision_uv=1 high_precision_basis=1 actual_registered=1 exact_material=1 query_hit=0 collision=0 nav=0 overlap=0 native_scale=1 registration_ms=%.3f"),Id,Key.X,Key.Y,Center.X,Center.Y,unsigned(Entry.Roots.size()),Entry.Triangles,unsigned(MeshData.Vertices.size()),RootRays,BottomError,NominalError,PosError,UVError,BasisError,1000.*(FPlatformTime::Seconds()-Start));
    ConformingIndexDirty=true;return RootRays==2*Entry.Roots.size();
}
void FStudioBermudaTrial::RetireMedium(AActor& Owner,uint64 Id)
{
    if(auto* R=MediumResident.Find(Id)){bool Removed=false;if(auto* C=R->Component.Get()){const bool Registered=C->IsRegistered();C->ClearInstances();C->UnregisterComponent();Removed=Registered&&!C->IsRegistered()&&C->GetInstanceCount()==0;Owner.RemoveInstanceComponent(C);C->DestroyComponent();}
      UE_LOG(LogTemp,Display,TEXT("STUDIO_MEDIUM_SWARD_RETIRE id=%016llx variant=%u actual=%d"),Id,R->Seat.Variant,int32(Removed));MediumResident.Remove(Id);MediumRootIndexDirty=true;}
}
bool FStudioBermudaTrial::RegisterMedium(AActor& Owner,UPrimitiveComponent& Surface,const Ecology::BermudaMicroPatch::Seat& S)
{
    namespace G=Ecology::BermudaMediumSwardPilot;
    const auto Key=TileOf(S.Pose.X,S.Pose.Y);if(!Key.IsSet()||S.Variant>=G::Parts||MediumResident.Contains(S.Pose.Id)||!MediumMaterial.Get()||S.Pose.MaxResidualM>Ecology::BermudaSeat::RootResidualM)return false;
    auto* Art=MediumMeshes[S.Variant].Get();if(!Art)return false;const auto& Part=MediumData.Part[S.Variant];if(S.Roots!=Part.Roots.size()||S.Triangles!=Part.Triangles)return false;
    const double Start=FPlatformTime::Seconds();auto* Batch=NewObject<UInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Batch)return false;
    Batch->SetupAttachment(&Surface);Owner.AddInstanceComponent(Batch);auto& Entry=MediumResident.Add(S.Pose.Id);Entry.Component=Batch;Entry.Seat=S;
    Batch->ComponentTags.Add(TEXT("StudioMediumSwardVisualTrial"));Batch->ComponentTags.Add(FName(*FString::Printf(TEXT("StudioMediumSwardId_%016llx"),S.Pose.Id)));
    Batch->SetStaticMesh(Art);Batch->SetMaterial(0,MediumMaterial.Get());Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCollisionResponseToAllChannels(ECR_Ignore);Batch->SetCanEverAffectNavigation(false);Batch->SetGenerateOverlapEvents(false);Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(true);Batch->SetMobility(EComponentMobility::Movable);Batch->SetCullDistances(0,0);
    const FTransform Desired=Pose(S.Pose);TArray<FTransform> Transforms;Transforms.Add(Desired);Batch->AddInstances(Transforms,false,false,false);Batch->RegisterComponent();FTransform Actual;
    if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=1||Batch->GetStaticMesh()!=Art||Batch->GetMaterial(0)!=MediumMaterial.Get()||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Batch->CanEverAffectNavigation()||Batch->GetGenerateOverlapEvents()||Batch->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Ignore||Batch->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Ignore||!Batch->GetInstanceTransform(0,Actual,false)||!Actual.Equals(Desired,.001)||!Actual.GetScale3D().Equals(FVector::OneVector,.00001)||!MediumProjectedRoots(Part,Actual))return false;
    const auto Frame=Surface.GetComponentTransform();if(!Frame.GetScale3D().Equals(FVector::OneVector,.00001))return false;unsigned Rays=0;double MaxRay=0.;
    for(const auto& Root:Part.Roots){const auto& P=Root.Local;for(const FVector& Q:{FVector(P.X*100.,P.Y*100.,0.),FVector(P.BottomX*100.,P.BottomY*100.,0.)}){
        const FVector Point=Frame.TransformPosition(Actual.TransformPosition(Q));FHitResult Hit;
        if(!Surface.LineTraceComponent(Hit,Point+FVector(0,0,20.),Point-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)||FVector::Dist(Hit.ImpactPoint,Point)>1.6)return false;
        MaxRay=FMath::Max(MaxRay,FVector::Dist(Hit.ImpactPoint,Point));++Rays;}}
    const auto& Root=Part.Roots[unsigned(S.Pose.Id%Part.Roots.size())].Local;const FVector QueryPoint=Frame.TransformPosition(Actual.TransformPosition(FVector(Root.BottomX*100.,Root.BottomY*100.,0.)));TArray<FOverlapResult> Hits;Owner.GetWorld()->OverlapMultiByChannel(Hits,QueryPoint+FVector(0,0,4.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(8.f));for(const auto& H:Hits)if(H.GetComponent()==Batch)return false;
    const FVector Translation=Actual.GetTranslation();const FQuat Rotation=Actual.GetRotation();
    UE_LOG(LogTemp,Display,TEXT("STUDIO_MEDIUM_SWARD_TRANSFORM id=%016llx translation_cm=%.9f,%.9f,%.9f rotation=%.9f,%.9f,%.9f,%.9f actual_registered=1 scale=1"),S.Pose.Id,Translation.X,Translation.Y,Translation.Z,Rotation.X,Rotation.Y,Rotation.Z,Rotation.W);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_MEDIUM_SWARD_INSTANCE tile=%d,%d id=%016llx variant=%u x_m=%.8f y_m=%.8f z_m=%.8f yaw=%.8f fit_max_m=%.8f roots=%u triangles=%u actual_nominal_bottom_rays=%u max_collision_ray_cm=%.6f query_hit=0 collision=0 nav=0 overlap=0 scale=1 exact_material=1 registration_ms=%.3f"),Key.GetValue().X,Key.GetValue().Y,S.Pose.Id,S.Variant,S.Pose.X,S.Pose.Y,S.Pose.Z,S.Pose.Yaw,S.Pose.MaxResidualM,S.Roots,S.Triangles,Rays,MaxRay,1000.*(FPlatformTime::Seconds()-Start));
    MediumRootIndexDirty=true;return Rays==2*S.Roots;
}
bool FStudioBermudaTrial::AdvanceMedium(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Focus,const FVector2D& WalkerM)
{
    namespace G=Ecology::BermudaMediumSwardPilot;namespace M=Ecology::BermudaMicroPatch;
    std::vector<M::Seat> Order,Chosen;for(const auto& Pair:MediumSeats){const auto D=Pair.Key-Focus;if(FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))>1)continue;
      for(const auto& S:Pair.Value){const bool Was=MediumResident.Contains(S.Pose.Id);if(std::hypot(S.Pose.X-WalkerM.X,S.Pose.Y-WalkerM.Y)<=(Was?ExitM:NearM))Order.push_back(S);}}
    std::sort(Order.begin(),Order.end(),[&](const auto& A,const auto& B){const double DA=std::hypot(A.Pose.X-WalkerM.X,A.Pose.Y-WalkerM.Y),DB=std::hypot(B.Pose.X-WalkerM.X,B.Pose.Y-WalkerM.Y);return DA==DB?A.Pose.Id<B.Pose.Id:DA<DB;});
    M::Budget Wanted{};for(const auto& S:Order){if(std::any_of(Chosen.begin(),Chosen.end(),[&](const auto& P){return std::hypot(P.Pose.X-S.Pose.X,P.Pose.Y-S.Pose.Y)<P.RadiusM+S.RadiusM;}))continue;if(M::Admit(Wanted,S,{G::NearUnits,G::NearTriangles,G::NearRoots}))Chosen.push_back(S);}
    TSet<uint64> Desired;for(const auto& S:Chosen)Desired.Add(S.Pose.Id);TArray<uint64> Old;MediumResident.GetKeys(Old);for(uint64 Id:Old){const auto* R=MediumResident.Find(Id);const auto Target=std::find_if(Chosen.begin(),Chosen.end(),[&](const auto& S){return S.Pose.Id==Id;});if(!R||Target==Chosen.end()||R->Seat.Variant!=Target->Variant||!Pose(R->Seat.Pose).Equals(Pose(Target->Pose),.001))RetireMedium(Owner,Id);}
    unsigned Newly=0;for(const auto& S:Chosen)if(!MediumResident.Contains(S.Pose.Id)){if(!RegisterMedium(Owner,Surface,S))return false;++Newly;break;}
    M::Budget Actual{};for(const auto& Pair:MediumResident){const auto& S=Pair.Value.Seat;auto* Batch=Pair.Value.Component.Get();if(!Desired.Contains(Pair.Key)||!Batch||!Batch->IsRegistered()||Batch->GetInstanceCount()!=1||S.Pose.Id!=Pair.Key||!M::Admit(Actual,S,{G::NearUnits,G::NearTriangles,G::NearRoots}))return false;}
    if(Actual.Units>Wanted.Units||Actual.Roots>Wanted.Roots||Actual.Triangles>Wanted.Triangles)return false;
    if(MediumRootIndexDirty){const double Start=FPlatformTime::Seconds();Ecology::BermudaOrganicBeds::RootIndex Index;unsigned Count=0;
      for(const auto& Pair:MediumResident){const auto& S=Pair.Value.Seat;auto* Batch=Pair.Value.Component.Get();FTransform T;if(!Batch||!Batch->GetInstanceTransform(0,T,false)||!MediumProjectedRoots(MediumData.Part[S.Variant],T,&Index))return false;Count+=2*S.Roots;}
      if(Count!=2*Actual.Roots)return false;MediumRootIndexDirty=false;UE_LOG(LogTemp,Display,TEXT("STUDIO_MEDIUM_SWARD_ROOT_INDEX actual_instances=%u actual_nominal_bottom_points=%u root_separation_m=.008 across_resident_cells=1 actual_instance_transform=1 check_ms=%.3f"),Actual.Units,Count,1000.*(FPlatformTime::Seconds()-Start));}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_MEDIUM_SWARD_RESIDENCY units=%u roots=%u triangles=%u desired=%u pending=%u new_draws=%u no_owner_mutation=1 optical_cover=0"),Actual.Units,Actual.Roots,Actual.Triangles,Wanted.Units,Wanted.Units-Actual.Units,Newly);
    return true;
}

}
