#include "ExplorerWardrobe.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Radiance/Review.h"
#endif
#if UE_BUILD_DEVELOPMENT
#include "ExplorerCapeVelocity.h"
#include "GameFramework/GameModeBase.h"
#endif

#include "ExplorerDrape.h"
#include "Animation/AnimInstance.h"
#include "BoneContainer.h"
#include "../Driftwood/DriftwoodPose.h"
#include "ExplorerTunicPattern.h"
#include "ExplorerLocks.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "RHITypes.h"
#include "ExplorerGear.h"
#include "ExplorerExpression.h"
#include "ExplorerPresence.h"
#include "ExplorerCrouch.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "../Horizon.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "ProfilingDebugging/CsvProfiler.h"

namespace
{
ExplorerDrape::Point DrapePoint(const FVector& V) { return {float(V.X),float(V.Y),float(V.Z)}; }
FVector ClothPoint(ExplorerDrape::Point V) { return FVector(V.x,V.y,V.z); }

void PrepareGarment(UPrimitiveComponent* Piece, USkeletalMeshComponent* Parent, FName Bone=NAME_None)
{
    Piece->SetupAttachment(Parent,Bone);
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->SetGenerateOverlapEvents(false);
    Piece->SetCanEverAffectNavigation(false);
    Piece->SetOwnerNoSee(Parent->bOwnerNoSee);
}

bool FiniteLook(const FExplorerAppearance& Look)
{
    const auto Finite=[](const FLinearColor& Color)
    {
        return FMath::IsFinite(Color.R) && FMath::IsFinite(Color.G) && FMath::IsFinite(Color.B);
    };
    return Finite(Look.SkinTone) && Finite(Look.HairColor) && Finite(Look.IrisColor) &&
        FMath::IsFinite(Look.HairResponse) && FMath::IsFinite(Look.TipLengthCm) &&
        FMath::IsFinite(Look.RainClumping);
}

// Leave the wet specular reflection intact. Sun-facing locks and the
// broad back panel need more diffuse attenuation than the shaded tunic.
constexpr float HairAbsorption=.80f;
constexpr float WoolAbsorption=.82f;

// Wet fibres reflect less diffuse light. Preserve the dry dye in the
// fitting and attenuate only the rendered value, never the last sample.
FLinearColor RainDye(FLinearColor Dye,float Moisture,float Absorption)
{
    const float W=FMath::Clamp(Moisture,0.f,1.f);
    const float Gain=1.f-Absorption*W*(2.f-W);
    return FLinearColor(Dye.R*Gain,Dye.G*Gain,Dye.B*Gain,Dye.A);
}

float SunOnWool(const FIslandSample& Air)
{
    return ExplorerDrape::Sun(Air.Climate.Light,Air.Climate.Elevation,Air.Climate.CloudDensity,Air.Rain);
}
}

// Each lock group follows a different point on the head. Its velocity
// includes head rotation, stride, gravity during a jump and quick turns.
// Exact critically damped response to a held wind target between samples.
struct FExplorerHair
{
    struct FGroup
    {
        ExplorerDynamics::TTurnLag<FVector> Turn;
        FVector PreviousRoot=FVector::ZeroVector;
        FVector Drift=FVector::ZeroVector;
        FVector Rate=FVector::ZeroVector;
        FVector Wind=FVector::ZeroVector;
    };
    FGroup Groups[3];
    using FSolver=ExplorerLocks::Rig;
    TUniquePtr<FSolver> Guides;
    ExplorerLocks::Cadence Cadence;
    int64 Steps=0, Uploads=0;
    float ReturnGrace=.12f;
    struct FField
    {
        FUpdateTextureRegion2D Region{0,0,0,0,FSolver::Width,2*FSolver::Rings};
        FFloat16Color Samples[FSolver::Count];
    };

    static UTexture2D* CreateField()
    {
        // Per-wearer transient data, linear signed displacement in cm.
        // X wraps at the part. Y is clamped to the two sets of row centres.
        uint8 Zero[sizeof(FFloat16Color)*FSolver::Count]={};
        auto* Data=UTexture2D::CreateTransient(FSolver::Width,2*FSolver::Rings,
            PF_FloatRGBA,NAME_None,TConstArrayView64<uint8>(Zero,sizeof(Zero)));
        if (Data)
        {
            Data->SRGB=false;
            Data->NeverStream=true;
            Data->Filter=TF_Bilinear;
            Data->AddressX=TA_Wrap;
            Data->AddressY=TA_Clamp;
            Data->UpdateResource();
        }
        return Data;
    }

    static ExplorerLocks::Vec Point(const FVector& P) { return {P.X,P.Y,P.Z}; }

    void Simulate(const FTransform& Frame,UTexture2D* Field,double Dt,float Wet,
                  const FExplorerAppearance& Look,float Response,float Gravity)
    {
        CSV_SCOPED_TIMING_STAT_GLOBAL(WandererGuides);
        if (!Guides) Guides=MakeUnique<FSolver>();
        FSolver::Inputs Load;
        Load.Head.Origin=Point(Frame.GetLocation());
        Load.Head.Front=Point(Frame.GetRotation().GetAxisX());
        Load.Head.Right=Point(Frame.GetRotation().GetAxisY());
        Load.Head.Up=Point(Frame.GetRotation().GetAxisZ());
        for (int I=0; I<3; ++I) Load.Wind[I]=Point(Groups[I].Wind);
        Load.Moisture=Wet;
        Load.Clump=Look.RainClumping;
        Load.Response=Look.HairResponse;
        Load.Bounce=Response;
        Load.Gravity=Gravity;
        const bool bAdvanced=Guides->Advance(Load,Dt,bReset);
        CSV_CUSTOM_STAT_GLOBAL(WandererAdvances,int32(bAdvanced),ECsvCustomStatOp::Accumulate);
        if (bAdvanced) ++Steps;
        if (!Field) return;
        // Retain the old three readouts as samples of the actual simulated
        // outer layer. They are no longer the drives for the visible hair.
        constexpr int Sectors[3]={12,18,6};
        for (int I=0;I<3;++I)
        {
            const auto V=Guides->Nodes[FSolver::Layer+5*FSolver::Width+Sectors[I]].Shift;
            Groups[I].Drift=Frame.TransformVectorNoScale(FVector(V.X,V.Y,V.Z)).GetClampedToMaxSize(2.5);
        }
        // The render thread owns a frozen copy until upload completion.
        // Do not capture the actor, material, component or mutable solver.
        auto Upload=MakeShared<FField,ESPMode::ThreadSafe>();
        for (int I=0; I<FSolver::Count; ++I)
        {
            const auto V=Guides->SurfacePoint(I);
            Upload->Samples[I]=FFloat16Color(FLinearColor(float(V.X),float(V.Y),float(V.Z),1.f));
        }
        ++Uploads;
        Field->UpdateTextureRegions(0,1,&Upload->Region,FSolver::Width*sizeof(FFloat16Color),
            sizeof(FFloat16Color),reinterpret_cast<uint8*>(Upload->Samples),
            [Upload](uint8*,const FUpdateTextureRegion2D*) { (void)Upload; });
    }

    FQuat PreviousFacing=FQuat::Identity;
    bool bReset=true;

    void Update(const UStaticMeshComponent& Head, UMaterialInstanceDynamic& Mat, double Dt,
                float Saturation, const FExplorerAppearance& Look, float Response, float Gravity, UTexture2D* Field, FVector& Out)
    {
        CSV_SCOPED_TIMING_STAT_GLOBAL(WandererHair);
        if (Dt<=0.) return;
        static const FName Params[]={ TEXT("HairDrift"), TEXT("TempleL"), TEXT("TempleR") };
        static const FVector Anchors[]={ {-8.,0.,6.}, {3.,-8.,9.}, {3.,8.,9.} };
        const FTransform Frame=Head.GetComponentTransform();
        const bool Reorient=(Response>0.f || Gravity>0.f) && ExplorerDynamics::HeadCut(Frame.GetRotation() | PreviousFacing);
        PreviousFacing=Frame.GetRotation();
        const FVector Up=Frame.GetRotation().GetAxisZ();
        const FVector Transverse=Up*Up.Z-FVector::UpVector;
        const FVector Front=Head.GetForwardVector();
        Mat.SetVectorParameterValue(TEXT("Facing"),FLinearColor(Front.X,Front.Y,Front.Z));
        if (Field)
        {
            Simulate(Frame,Field,Dt,Saturation,Look,Response,Gravity);
            for (int I=0;I<3;++I)
            {
                const FVector D=Groups[I].Drift;
                Mat.SetVectorParameterValue(Params[I],FLinearColor(D.X,D.Y,D.Z));
            }
            Out=Groups[0].Drift;
            bReset=false;
            return;
        }
        for (int i=0;i<3;++i)
        {
            auto& Lock=Groups[i];
            const FVector Offset=Frame.TransformVector(Anchors[i]);
            const FVector Root=Frame.GetTranslation()+Offset;
            const FVector Travel=Root-Lock.PreviousRoot;
            Lock.PreviousRoot=Root;
            const bool Restart=bReset || Reorient || Dt>.11 || Travel.SizeSquared()>10000.;
            // Use the local arc alone. A fast correction of the replicated
            // pose should never fling a lock through the observer's view.
            if (Response>0.f)
            {
                const FVector Kick=Lock.Turn.Impulse(Offset,Dt,Response,
                    Saturation,Look.RainClumping,Restart);
                Lock.Rate+=Kick.GetClampedToMaxSize(60.);
            }
            else Lock.Turn.Samples=0;
            if (Restart)
                Lock.Rate=Lock.Drift=FVector::ZeroVector;
            else
            {
                const FVector Air=Lock.Wind-(Travel*(.01/Dt)).GetClampedToMaxSize(15.);
                const ExplorerDynamics::FHairSpring Spring(i,Saturation,Look.HairResponse);
                FVector Goal=Air*Spring.Catch;
                if (Gravity>0.f)
                {
                    const double Free=ExplorerDynamics::FHairSpring::FreeLengthCm(i,Gravity,
                        Saturation,Look.RainClumping);
                    Goal+=(Transverse*Free).GetClampedToMaxSize(1.6);
                }
                Goal=Goal.GetClampedToMaxSize(Spring.Reach);
                Spring.Advance(Lock.Drift,Lock.Rate,Goal,Dt);
                Lock.Drift=Lock.Drift.GetClampedToMaxSize(2.5);
            }
            const FVector D=Lock.Drift;
            Mat.SetVectorParameterValue(Params[i],FLinearColor(D.X,D.Y,D.Z));
        }
        Out=Groups[0].Drift;
        bReset=false;
    }
};

FVector UExplorerWardrobe::GetHairGuideOffset(int32 Index) const
{
    if (!Hair || !Hair->Guides || Index<0 || Index>=ExplorerLocks::Rig::Count)
        return FVector::ZeroVector;
    const auto P=Hair->Guides->SurfacePoint(Index);
    return FVector(P.X,P.Y,P.Z);
}

int64 UExplorerWardrobe::GetHairStepCount() const
{
    return Hair ? Hair->Steps : 0;
}

int64 UExplorerWardrobe::GetHairUploadCount() const
{
    return Hair ? Hair->Uploads : 0;
}

void UExplorerWardrobe::SetAppearance(const FExplorerAppearance& NewLook)
{
    if (!FiniteLook(NewLook)) return;
    Appearance=NewLook;
    Appearance.SkinTone=NewLook.SkinTone.GetClamped();
    Appearance.IrisColor=NewLook.IrisColor.GetClamped();
    Appearance.HairColor=NewLook.HairColor.GetClamped();
    Appearance.TipLengthCm=FMath::Clamp(NewLook.TipLengthCm,-1.f,2.f);
    Appearance.RainClumping=FMath::Clamp(NewLook.RainClumping,0.f,1.f);
    Appearance.HairResponse=FMath::Clamp(NewLook.HairResponse,0.f,2.f);
    Appearance.SkinTone.A=Appearance.IrisColor.A=Appearance.HairColor.A=1.f;
    if (!Face) return;
    Face->SetVectorParameterValue(TEXT("SkinTone"),Appearance.SkinTone);
    Face->SetVectorParameterValue(TEXT("IrisColor"),Appearance.IrisColor);
    Face->SetVectorParameterValue(TEXT("HairColor"),RainDye(Appearance.HairColor,HairWetness,HairAbsorption));
    Face->SetScalarParameterValue(TEXT("TipLengthCm"),Appearance.TipLengthCm);
    Face->SetScalarParameterValue(TEXT("RainClumping"),Appearance.RainClumping);
}

// A sparse copy of the local garment's skin influences. No mesh readback,
// leader update or game-world collision query is needed while moving.
struct FExplorerTunicFit
{
    struct FTap { FVector3f Offset; float Weight; int32 Bone; };
    struct FSample { int32 End; bool Upper; };
    TArray<FTap> Taps;
    TArray<FSample> Samples;
    ExplorerDrape::Tunic Surface, Panel;
    TWeakObjectPtr<USkeletalMesh> Fitted;
    int32 Level=INDEX_NONE;
    int32 Retry=0;
    bool bPattern=false;

    bool Bind(USkeletalMeshComponent& Shirt,int32 LODIndex)
    {
        Samples.Reset();
        Taps.Reset();
        Fitted=Shirt.GetSkeletalMeshAsset();
        Level=LODIndex;
        auto* Data=Shirt.GetSkeletalMeshRenderData();
        if (!Data || !Data->LODRenderData.IsValidIndex(Level)) return false;
        const auto& LOD=Data->LODRenderData[Level];
        const auto& Rest=LOD.StaticVertexBuffers.PositionVertexBuffer;
        auto* Skin=Shirt.GetSkinWeightBuffer(Level);
        if (!Skin || !Skin->GetNeedsCPUAccess() || !Rest.GetAllowCPUAccess() || !Rest.GetVertexData() ||
            Rest.GetNumVertices()!=Skin->GetNumVertices()) return false;
        const auto& Bindings=Fitted->GetRefBasesInvMatrix();
        const auto& Leader=Shirt.GetLeaderBoneMap();
        // Keep the crown of each shoulder, neckline, folds, back and
        // flared hem. Skip the trousers, wrists and front of the skirt.
        TSet<FIntVector> Used;
        for (const auto& Section:LOD.RenderSections)
        {
            if (!Section.IsValid()) continue;
            for (int32 j=0;j<Section.GetNumVertices();++j)
            {
                const int32 Index=Section.GetVertexBufferIndex()+j;
                const FVector3f P=Rest.VertexPosition(Index);
                // A wool turnback near the elbow in bind pose rises to
                // shoulder height during gestures and arm drive. Include
                // its full circumference, down to the top of the linen.
                const float Across=FMath::Abs(P.X);
                const bool Upper=P.Z>=130.f || (Across>=20.f && P.Z>=118.f);
                if (P.Z<72.f || Across>39.f || (!Upper && P.Y>2.f)) continue;
                const FIntVector Cell(FMath::RoundToInt(P.X*.6f),FMath::RoundToInt(P.Y*.7f),FMath::RoundToInt(P.Z*.6f));
                bool Duplicate=false;
                Used.Add(Cell,&Duplicate);
                if (Duplicate) continue;
                const int32 First=Taps.Num();
                for (uint32 k=0;k<Skin->GetMaxBoneInfluences();++k)
                {
                    const uint16 W=Skin->GetBoneWeight(Index,k);
                    if (!W) continue;
                    const int32 Slot=Skin->GetBoneIndex(Index,k);
                    if (!Section.BoneMap.IsValidIndex(Slot)) continue;
                    const int32 Bone=Section.BoneMap[Slot];
                    if (!Bindings.IsValidIndex(Bone) || !Leader.IsValidIndex(Bone) || Leader[Bone]==INDEX_NONE) continue;
                    Taps.Add({FVector3f(Bindings[Bone].TransformPosition(P)),float(W)/65535.f,Leader[Bone]});
                }
                if (Taps.Num()>First) Samples.Add({Taps.Num(),Upper});
            }
        }
        return !Samples.IsEmpty();
    }

    const ExplorerDrape::Tunic* Pose(USkeletalMeshComponent& Body,USkeletalMeshComponent* Shirt,const FTransform& Frame,
        const FTransform& FreeFrame,const ExplorerDrape::Frame& Drape)
    {
        CSV_SCOPED_TIMING_STAT_GLOBAL(WandererTunic);
        if (!IsValid(Shirt) || !Shirt->IsVisible() || Shirt->LeaderPoseComponent.Get()!=&Body ||
            !Shirt->GetSkeletalMeshAsset()) return nullptr;
        const auto Name=Shirt->GetSkeletalMeshAsset()->GetFName();
        if (Name!=TEXT("SK_RidgeTunic") && Name!=TEXT("SK_HillTunic")) return nullptr;
        const int32 LOD=Shirt->GetPredictedLODLevel();
        if (LOD<0) return nullptr;
        if (Fitted.Get()!=Shirt->GetSkeletalMeshAsset() || Level!=LOD || (Samples.IsEmpty() && --Retry<=0))
        {
            Retry=90;
            Bind(*Shirt,LOD);
        }
        bPattern=Samples.IsEmpty();
#if WITH_EDITOR
        static const bool bStudy=FParse::Param(FCommandLine::Get(),TEXT("TunicPatternStudy"));
        bPattern|=bStudy;
#endif
        const bool bSplit=Drape.SeamSin!=0.f;
        if (bSplit) Panel.Clear();
        if (bPattern)
        {
            if (bSplit)
            {
                if (!ExplorerTunicPattern::Fit(Panel,Body,FreeFrame)) return nullptr;
                Panel.Finish();
            }
            Surface.Clear();
            if (!ExplorerTunicPattern::Fit(Surface,Body,Frame)) return nullptr;
            Surface.Finish();
            return &Surface;
        }
        const auto& Bones=Body.GetComponentSpaceTransforms();
        const FTransform3f Local(Shirt->GetComponentTransform().GetRelativeTransform(Frame));
        Surface.Clear();
        int32 k=0;
        for (const auto& Sample:Samples)
        {
            FVector3f P=FVector3f::ZeroVector;
            for (;k<Sample.End;++k)
            {
                const auto& Tap=Taps[k];
                if (!Bones.IsValidIndex(Tap.Bone)) return nullptr;
                P+=FVector3f(Bones[Tap.Bone].TransformPosition(FVector(Tap.Offset)))*Tap.Weight;
            }
            P=Local.TransformPosition(P);
            Surface.Include(P.X,P.Y,P.Z,Sample.Upper);
            if (bSplit)
            {
                // Reuse the skinning result. Only the shoulder fitting
                // needs the fan of support planes around the collar.
                const auto Q=Drape.FromShoulders({P.X,P.Y,P.Z});
                Panel.Include(Q.x,Q.y,Q.z,false);
            }
        }
        if (bSplit) Panel.Finish();
        Surface.Finish();
        return &Surface;
    }
};

struct FExplorerMantle
{
    using Fabric=ExplorerDrape::Cloth;
    Fabric Sheet;
#if UE_BUILD_DEVELOPMENT
    FExplorerCapeVelocity Velocity;
#endif
    Fabric::Grid RenderFrom{};
    bool bCanBlend=false;
    ExplorerDrape::Frame Input;
    ExplorerDrape::Frame::Arms LastArms{};
    TArray<FVector> P, Normals, Yoke, YokeArea;
    struct FCap
    {
        int32 Index;
        double Height, AreaX, AreaY;
    };
    TArray<FCap> Caps;
    int32 SheetIndices=0;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Tint;
    TArray<float> DryShade;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Faces;
    FVector LastAnchor=FVector::ZeroVector, Wind=FVector::ZeroVector, Current=FVector::ZeroVector;
    double FloorZ=-1.e6, SeaZ=-1.e6, PendingTurn=0, Remainder=0;
    bool bReset=true;
    bool bFitPack=false;
    FVector PriorCenter=FVector::ZeroVector;
    double PriorYaw=0;

    void Quad(int32 A, int32 B, int32 C, int32 D)
    {
        Faces.Append({A,C,B,B,C,D});
    }

    // Gathered capelet over the standing collar. The pleated back sits over
    // the pinned seam. A circular cast brooch closes the two fronts.
    void Collar()
    {
        constexpr int Segments=64, Rings=14;
        for (int j=0;j<=Rings;++j)
        for (int i=0;i<=Segments;++i)
        {
            const double u=double(i)/Segments, v=double(j)/Rings;
            const double a=2.*UE_PI*u;
            const double x=FMath::Cos(a), y=FMath::Sin(a);
            const double crease=FMath::Sin(8*a+2*v)+.31*FMath::Cos(17*a-v);
            const double roll=.67*FMath::Sin(5*UE_PI*v+.51*crease);
            const double r=crease*v+roll;
            // Round the mantle over each sleeve cap before the edge drops.
            const double cover=v+y*y*(FMath::Sin(UE_PI*.5*v)-v);
            // Open the front beneath the jaw. Keep the nape over the pinned
            // seam, round the sleeve caps and gather the two folds at the pin.
            const double throat=FMath::Max(x,0.);
            const double opening=1.89*throat*throat*(1.-v)*(1.-v);
            const double fall=y*y*(.76+1.65*v);
            const double rise=3.2-1.35*x+2.52*y*y*FMath::Sin(UE_PI*v)-opening-fall;
            const double gather=throat*throat*FMath::Sin(UE_PI*v)*FMath::Cos(16.*a+1.35*v);
            const int k=P.Add(FVector(1.3+x*(9.3+cover*(7.2-1.6*x+4.*y*y)+r+.46*gather),
                y*(9.5+cover*19.3+r),rise-v*(10.4+4*x*x+.6*x)+r*.71+.32*gather));
            UV.Emplace(u,.845+.155*v);
            Tint.Emplace(0.f,float(.61+.1*roll+.075*crease+.052*gather),0.f,1.f);
            if (i && j) Quad(k-Segments-2,k-1,k-Segments-1,k);
        }
        // Turn the wool inward around the neckline. The cloth can pivot
        // over the shoulders without exposing the open edge of the tunic.
        for (int j=0;j<=5;++j)
        for (int i=0;i<=Segments;++i)
        {
            const double u=double(i)/Segments, a=2.*UE_PI*u, v=j/5.;
            const FVector Outer=P[Fabric::N+i];
            const FVector Inner(1.7+4.55*FMath::Cos(a),4.45*FMath::Sin(a),
                                Outer.Z-2.3+1.3*FMath::Max(FMath::Cos(a),0.));
            FVector Rim=FMath::Lerp(Outer,Inner,v);
            // A raised turned edge overlaps the flax lining when the
            // animated tunic collar tips forward beneath the throat.
            const double Front=FMath::Max(0.,FMath::Cos(a));
            Rim.Z+=FMath::Sin(UE_PI*v)*(1.46+.13*FMath::Cos(9.*a)+.48*Front);
            const int k=P.Add(Rim);
            UV.Emplace(u,.845-.045*v);
            Tint.Emplace(0.f,float(.68-.47*v),0.f,1.f);
            if (i && j) Quad(k-Segments-2,k-Segments-1,k-1,k);
        }
        constexpr int Lathe=36;
        for (int j=0;j<=8;++j)
        for (int i=0;i<=Lathe;++i)
        {
            const double a=2*UE_PI*i/Lathe;
            const double radius=.04+j*.35;
            const double bead=.18*FMath::Cos(a*12.);
            const double bulge=1.3-.095*j+(j==6 ? .37+bead : 0);
            const double h=radius*FMath::Sin(a);
            const int k=P.Add(FVector(16.38+bulge-.46*h,radius*FMath::Cos(a),-9.5+h));
            UV.Emplace(double(i)/Lathe,double(j)/8);
            Tint.Emplace(0.f,j==5 || j==7 ? .35f : .91f,1.f,1.f);
            if (i && j) Quad(k-Lathe-2,k-1,k-Lathe-1,k);
        }
    }

    void Make(float Length, float Width, float Wet)
    {
        Sheet.Fit(Length,Width,Wet);
        for (int j=0;j<Fabric::H;++j)
        for (int i=0;i<Fabric::W;++i)
        {
            const int k=P.Add(ClothPoint(Sheet.Position[i+j*Fabric::W]));
            UV.Emplace(double(i)/(Fabric::W-1),double(j)/(Fabric::H-1));
            const float shade=.81f+.125f*FMath::Cos((2.f*i/(Fabric::W-1)-1)*14.f+.7f*j/(Fabric::H-1));
            Tint.Emplace(Wet,shade,0.f,1.f);
            if (i && j) Quad(k-Fabric::W-1,k-Fabric::W,k-1,k);
        }
        SheetIndices=Faces.Num();
        Collar();
        DryShade.Reserve(Tint.Num());
        for (const auto& Colour:Tint) DryShade.Add(Colour.G);
        Yoke.Append(P.GetData()+Fabric::N,P.Num()-Fabric::N);
        Normals.SetNumZeroed(P.Num());
        Tangents.SetNum(P.Num());
        // Collar, lining and clasp never share vertices with the free cloth.
        // Preserve area weighting and transform their summed normals together.
        YokeArea.SetNumZeroed(Yoke.Num());
        Accumulate(YokeArea,SheetIndices,Faces.Num(),Fabric::N);

        // Each triangle's unnormalized cross product is linear in arbitrary
        // vertical offsets. Store the exact unit response at the hem and
        // its one-ring neighbors, including triangles spanning the bend.
        TArray<FVector> UnitArea;
        UnitArea.SetNumZeroed(Yoke.Num());
        for (int i=0;i<Yoke.Num();++i)
            P[Fabric::N+i].Z+=ExplorerDrape::Frame::CapWeight(Yoke[i].X,Yoke[i].Y,Input.RearEase);
        Accumulate(UnitArea,SheetIndices,Faces.Num(),Fabric::N);
        for (int i=0;i<Yoke.Num();++i)
        {
            P[Fabric::N+i]=Yoke[i];
            const FVector D=UnitArea[i]-YokeArea[i];
            const double Weight=ExplorerDrape::Frame::CapWeight(Yoke[i].X,Yoke[i].Y,Input.RearEase);
            if (Weight!=0. || D.X!=0. || D.Y!=0.)
                Caps.Add(FCap{Fabric::N+i,Weight,D.X,D.Y});
        }
        Caps.Shrink();
    }

    void Accumulate(TArray<FVector>& Out, int32 First, int32 End, int32 Offset) const
    {
        for (int32 i=First;i<End;i+=3)
        {
            const int32 a=Faces[i], b=Faces[i+1], c=Faces[i+2];
            const FVector n=(P[c]-P[a])^(P[b]-P[a]);
            Out[a-Offset]+=n;
            Out[b-Offset]+=n;
            Out[c-Offset]+=n;
        }
    }

#if WITH_EDITOR
    // After a reset, check the centre and both free corners on the physics
    // clock. Emit one summary per 0.6 s window, including interrupted ones.
    int32 Sampled=0;
    bool bWatching=false;
    const TCHAR* Cause=TEXT("none");
    ExplorerDrape::Point Peaks{};
    float HighestX=0.f;

    void ReportStart(const USkeletalMeshComponent& Body) const
    {
        UE_LOG(LogTemp,Display,TEXT("EMBODY_REFLOW body=%u game_s=%.3f cause=%s steps=%d high_cm=%.2f,%.2f,%.2f back_cm=%.2f"),
            Body.GetUniqueID(),Body.GetWorld()->GetTimeSeconds(),Cause,Sampled,Peaks.x,Peaks.y,Peaks.z,HighestX);
    }

    void WatchStart(const USkeletalMeshComponent& Body,const TCHAR* Restart)
    {
        if (Restart)
        {
            if (bWatching) ReportStart(Body);
            Cause=Restart;
            Sampled=0;
            bWatching=true;
            Peaks={-1.e6f,-1.e6f,-1.e6f};
            HighestX=0.f;
        }
        if (!bWatching) return;
        const auto* HemRow=&Sheet.Position[Fabric::N-Fabric::W];
        Peaks.x=FMath::Max(Peaks.x,HemRow[0].z);
        Peaks.y=FMath::Max(Peaks.y,HemRow[Fabric::W/2].z);
        Peaks.z=FMath::Max(Peaks.z,HemRow[Fabric::W-1].z);
        HighestX=FMath::Max(HighestX,-HemRow[Fabric::W/2].x);
        if (++Sampled==54)
        {
            ReportStart(Body);
            bWatching=false;
        }
    }

    void VerifyYoke(double Shear) const
    {
        TArray<FVector> Reference;
        Reference.SetNumZeroed(Yoke.Num());
        Accumulate(Reference,SheetIndices,Faces.Num(),Fabric::N);
        double Peak=0.;
        for (int32 i=0;i<Yoke.Num();++i)
        {
            const auto& n=Normals[Fabric::N+i];
            FVector correct=Reference[i];
            if (!correct.Normalize()) correct=FVector::UpVector;
            Peak=FMath::Max(Peak,(correct-n).Size());
            if (!correct.Equals(n,1.e-9) || (FMath::Abs(n.Z)>.96)!=(FMath::Abs(correct.Z)>.96))
            {
                UE_LOG(LogTemp,Error,TEXT("EMBODY_YOKE FAIL vertex=%d shear=%.6f"),i,Shear);
                return;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("EMBODY_TUNIC samples=%d live=%d lod=%d source=%s"),
            Input.Shirt ? Fit.Surface.Count : 0,int32(Input.Shirt!=nullptr),Fit.Level,
            !Input.Shirt ? TEXT("off") : Fit.bPattern ? TEXT("pattern") : TEXT("mesh"));
        // Only in the diagnostic route. Sample the actual displaced
        // shoulder fabric against the padded upper arm, excluding the
        // lining and fastening. This is a proxy for the skinned tunic.
        double Closest=1.e6;
        int32 Inside=0;
        for (int32 i=0;i<Yoke.Num();++i)
        {
            const auto& V=P[Fabric::N+i];
            const auto Local=Input.ToShoulders(DrapePoint(V));
            if (FMath::Abs(Local.y)<=11.5 || Local.x>=0.) continue;
            const auto& Arm=Input.Sleeves[Local.y>0. ? 2 : 0];
            const FVector Start=ClothPoint(Arm.Start);
            const FVector End=Start+ClothPoint(Arm.Axis);
            const double Gap=FMath::PointDistToSegment(V,Start,End)-Arm.Radius;
            Closest=FMath::Min(Closest,Gap);
            if (Gap<0.) ++Inside;
        }
        UE_LOG(LogTemp,Display,TEXT("EMBODY_YOKE vertices=%d shear=%.6f max=%.4g lift=%.3f caps=%d left=%.3f right=%.3f inside=%d gap=%.3f"),
            Yoke.Num(),Shear,Peak,Input.MantleLift,Caps.Num(),Input.CapLift[0],Input.CapLift[1],Inside,Closest);
    }
#endif

    static FVector ShearNormal(FVector n,double Shear,double BackRise)
    {
        // Inverse transpose for z' = z + lift - BackRise*x + Shear*y.
        // Add the outer cap response separately before normalization.
        n.X+=BackRise*n.Z;
        n.Y-=Shear*n.Z;
        return n;
    }

    float LastTwist=0.f;
    FExplorerTunicFit Fit;
    TArray<float> Ease;
    static constexpr int32 Ring=65, OuterCount=15*Ring, RimCount=6*Ring;

    void SeatYoke(double Seconds,bool Restart)
    {
        const auto* Shirt=Input.Collar;
        // The embroidered capelet sits over the sewn edge. The tunic
        // can drive the lower layer through the braid even when it has
        // cleared both individually. Fit the upper fold after the solve.
        ExplorerDrape::Tunic Seam;
        Seam.Clear();
        for (int32 j=0;j<3*Fabric::W;++j)
        {
            const auto Q=Input.ToShoulders(DrapePoint(P[j]));
            Seam.Include(Q.x,Q.y,Q.z,true);
        }
        Seam.Finish();
        const float Relax=Restart ? 0.f : FMath::Exp(-float(Seconds)*22.f);
        if (Ease.Num()!=Yoke.Num()) Ease.SetNumZeroed(Yoke.Num());
        // The inner rim lifts vertically. Farther out, slide over the
        // shoulder in the direction of the cut. Contact is immediate,
        // release is damped. Reunite the two copies of the neckline.
        for (int32 i=0;i<OuterCount+RimCount;++i)
        {
            FVector& V=P[Fabric::N+i];
            if (i>=OuterCount && i<OuterCount+Ring)
            {
                V=P[Fabric::N+i-OuterCount];
                continue;
            }
            const double t=i>=OuterCount ? 0. : double(i/Ring)/14.;
            // An arm raised in front must lift its own corner of the
            // capelet. A forward ray can slide down the sleeve toward
            // the elbow and trap the braid underneath the next fold.
            const float cap=FMath::SmoothStep(9.f,17.f,float(FMath::Abs(V.Y)));
            const float dx=float(t*V.X*.107)*(1.f-.86f*cap);
            const float allowance=Input.Separation+.65f*cap;
            const float Push=Shirt ? Shirt->Outward(float(V.X),float(V.Y),float(V.Z),dx,1.f,allowance) : 0.f;
            Ease[i]=FMath::Max(Ease[i]*Relax,Push);
            V.X+=Ease[i]*dx;
            V.Z+=Ease[i];
            if (Yoke[i].X<-5. && i<OuterCount)
            {
                // Slide the back lip out and up when the cape catches
                // air. Leave the neck, clasp and sleeve openings alone.
                const float rear=FMath::SmoothStep(5.f,11.f,float(-Yoke[i].X));
                const float cover=Seam.Outward(float(V.X),float(V.Y),float(V.Z),-1.f,.35f,.88f);
                const float move=rear*FMath::SmoothStep(.08f,.45f,float(t))*FMath::Min(cover,8.f);
                V.X-=move;
                V.Z+=.35f*move;
            }
        }
        // The brooch is rigid. Carry the entire casting with the same
        // motion as the central fold underneath it.
        const FVector Delta=P[Fabric::N+9*Ring]-(Yoke[9*Ring]+FVector(0.,0.,Input.Rise(Yoke[9*Ring].X,Yoke[9*Ring].Y)));
        for (int32 i=OuterCount+RimCount;i<Yoke.Num();++i) P[Fabric::N+i]+=Delta;
        // Bring the fitted yoke into the panel basis before computing
        // normals. The embroidered rim and clasp still turn with the arms.
        if (Input.SeamSin!=0.f)
            for (int32 i=Fabric::N;i<P.Num();++i)
                P[i]=ClothPoint(Input.FromShoulders(DrapePoint(P[i])));
        // A local push changes normals beyond the analytic sleeve bend.
        for (int32 i=Fabric::N;i<P.Num();++i) Normals[i]=FVector::ZeroVector;
        Accumulate(Normals,SheetIndices,Faces.Num(),0);
    }

    void Display(UProceduralMeshComponent& Mesh,double Seconds,bool Restart,
                 float TurnLag,ExplorerDrape::Point Drift,float Fraction)
    {
        CSV_SCOPED_TIMING_STAT_GLOBAL(WandererDisplay);
        auto submit=[&](const Fabric::Grid& positions)
        {
            for (int k=0;k<Fabric::N;++k) P[k]=ClothPoint(positions[k]);
        };
        if (Seconds==0. || bCanBlend || FMath::Abs(TurnLag)>.0001f || Drift.Square()>.0001f)
        {
            Fabric::Grid surface;
            Sheet.BetweenSteps(Input,surface,TurnLag,Drift,Fraction,bCanBlend ? &RenderFrom : nullptr);
            submit(surface);
        }
        else submit(Sheet.Position);
#if WITH_EDITOR
        static const bool bRailProbe=FParse::Param(FCommandLine::Get(),TEXT("ExplorerRailProbe"));
        if (bRailProbe && Input.Rail.Active)
        {
            // Read the actual submitted positions, including frames
            // between fixed steps, against the cedar section profile.
            const auto& Rail=Input.Rail;
            double Smallest=1.e6;
            int32 Checked=0,Outside=0;
            for (int k=Fabric::W;k<Fabric::N;++k)
            {
                const auto D=DrapePoint(P[k])-Rail.Origin;
                const double T=FMath::Abs(double(D.Dot(Rail.Ahead)))/234.;
                const double Z=D.Dot(Rail.Up);
                const double EndRise=T*T*T*T;
                if (Z>13.+21.*EndRise) continue;
                const double Keel=2.*T*T+7.5*EndRise+31.*EndRise*EndRise;
                const double Span=42.+21.*EndRise-Keel;
                const double H=T<1. && Span>0. ? FMath::Clamp((Z+31.-Keel)/Span,0.,1.) : 0.;
                const double Limit=(46.45-46.*FMath::Pow(T,2.55))*.98954*FMath::Sqrt(1.-FMath::Pow(1.-H,3.))-3.2;
                const double Gap=Limit-FMath::Abs(double(D.Dot(Rail.Across)));
                Smallest=FMath::Min(Smallest,Gap);
                ++Checked;
                if (Gap<0.) ++Outside;
            }
            UE_LOG(LogTemp,Display,TEXT("EMBODY_RAIL checked=%d outside=%d min_cm=%.3f display_only=%d"),
                Checked,Outside,Smallest,int32(Seconds==0.));
        }
#endif
        for (int k=0;k<Fabric::N;++k)
        {
            Normals[k]=FVector::ZeroVector;
            Tint[k].R=Sheet.Moisture[k];
        }
        Accumulate(Normals,0,SheetIndices,0);
        const double Shear=double(Input.ShoulderTilt)/22.;
        const double BackRise=Input.MantleLift/ExplorerDrape::Frame::FrontPivot;
        for (int k=Fabric::N;k<P.Num();++k)
        {
            P[k]=Yoke[k-Fabric::N];
            P[k].Z+=Input.MantleLift-BackRise*P[k].X+Shear*P[k].Y;
            if (!Input.Shirt && !Input.Aerodynamics) Normals[k]=ShearNormal(YokeArea[k-Fabric::N],Shear,BackRise);
            Tint[k].R=Sheet.Moisture[0];
        }
        if (Input.CapLift[0]>0.f || Input.CapLift[1]>0.f)
        {
            // The cap supports and their adjacent triangles are separated
            // by the collar. A single precomputed derivative serves both.
            for (const auto& Cap:Caps)
            {
                const double Lift=Input.CapLift[P[Cap.Index].Y>0.];
                P[Cap.Index].Z+=Cap.Height*Lift;
                if (Input.Shirt || Input.Aerodynamics) continue;
                Normals[Cap.Index].X+=Cap.AreaX*Lift;
                Normals[Cap.Index].Y+=Cap.AreaY*Lift;
            }
        }
        // Red drives the wool's colour and roughness. Green carries
        // local absorbency. Preserve the metallic brooch and dry folds.
        for (int32 i=0;i<Tint.Num();++i)
        {
            if (Tint[i].B>.5f) continue;
            const float Saturation=Tint[i].R*(2.f-Tint[i].R);
            // Surface fibres darken before the interior is saturated.
            // Keep the saturated limit and the authored metallic finish.
            const float Nap=Saturation*(2.f-Saturation);
            Tint[i].G=DryShade[i]*(1.f-WoolAbsorption*Nap);
        }
        if (Input.Shirt || Input.Aerodynamics) SeatYoke(Seconds,Restart);
        else Ease.Reset();
        for (int i=0;i<P.Num();++i)
        {
            FVector& n=Normals[i];
            if (!n.Normalize()) n=FVector::UpVector;
            const FVector axis=FMath::Abs(n.Z)>.96 ? FVector::ForwardVector : FVector::UpVector;
            Tangents[i]=FProcMeshTangent((n^axis).GetSafeNormal(),false);
        }
#if WITH_EDITOR
        static const bool bCheck=FParse::Param(FCommandLine::Get(),TEXT("CheckExplorerMantle"));
        if (bCheck) VerifyYoke(Shear);
#endif
#if UE_BUILD_DEVELOPMENT
        bool HistoryReset=Restart;
        const bool TrialSent=Velocity.Upload(Mesh,P,HistoryReset,
            [&](const TArray<FVector2D>& XY,const TArray<FVector2D>& Z,bool Create)
            {
                if (Create)
                    Mesh.CreateMeshSection_LinearColor(0,P,Faces,Normals,UV,XY,Z,{},Tint,Tangents,false,false);
                else Mesh.UpdateMeshSection_LinearColor(0,P,Normals,UV,XY,Z,{},Tint,Tangents,false);
            });
        if (!TrialSent)
#endif
        {
            if (!Mesh.GetNumSections())
                Mesh.CreateMeshSection_LinearColor(0,P,Faces,Normals,UV,Tint,Tangents,false,false);
            else Mesh.UpdateMeshSection_LinearColor(0,P,Normals,UV,Tint,Tangents,false);
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        static const bool ObserveHem=FParse::Param(FCommandLine::Get(),TEXT("RadianceReview"));
        if (ObserveHem)
        {
            constexpr int32 Hem=Fabric::N-Fabric::W+Fabric::W/2;
            const int32 Number=int32(Mesh.GetUniqueID())+1;
            Radiance::Track(&Mesh,0,Hem,FName(TEXT("Hem"),Number),HistoryReset);
            Radiance::Track(&Mesh,0,Hem-Fabric::W,FName(TEXT("HemInner"),Number),HistoryReset);
            Radiance::Track(&Mesh,0,Fabric::N-1,FName(TEXT("HemRight"),Number),HistoryReset);
            UE_LOG(LogTemp,Display,TEXT("MOTION_CLOTH f=%llu id=%u reset=%d wx=%.3f wy=%.3f gust=%.3f wet=%.3f pack=%d"),
                GFrameCounter,Mesh.GetUniqueID(),int32(Restart),Wind.X,Wind.Y,double(Input.HemGust),double(Sheet.Moisture[Hem]),int32(bFitPack));
        }
#endif
    }

    int Move(USkeletalMeshComponent& Body, UProceduralMeshComponent& Mesh, USkeletalMeshComponent* Shirt,
        float Delta, bool bVisible, double SeatZ, const FTransform* Chair)
    {
        const FVector Center=Body.GetSocketLocation(TEXT("neck_01"));
        // Keep the validated local platform while the wearer descends.
        // Never write it back into the shared island exposure sample.
        Input.Floor=float(FMath::Min(FMath::Max(FloorZ,SeatZ)-Center.Z,-45.));
        const FVector Axis=Body.GetSocketLocation(TEXT("upperarm_r"))-Body.GetSocketLocation(TEXT("upperarm_l"));
        const double Shoulders=Axis.Rotation().Yaw-90.;
        const FTransform YokeFrame(FRotator(0,Shoulders,0),Center);
        const FVector Run=Body.GetOwner()->GetVelocity();
        const double Blend=Input.Aerodynamics ? FMath::SmoothStep(250.,650.,Run.Size2D()) : 0.;
        // Let steering rotate the contact field. Carry only the residual
        // swing of the shoulder sockets into the sewn edge and capelet.
        double Twist=Blend*FMath::Clamp(
            FMath::FindDeltaAngleDegrees(Body.GetOwner()->GetActorRotation().Yaw,Shoulders),-32.,32.);
        // The free panel follows the boat heading, while the seam still
        // takes the shoulders through each stroke and hand exchange.
        const auto* Paddler=Cast<ACharacter>(Body.GetOwner());
        FDriftwoodPose Boat;
        const bool Aboard=Paddler && Paddler->GetAttachParentActor() &&
            ReadDriftwoodPose(*Paddler,Boat) && Boat.Seat.IsValid() &&
            FMath::IsFinite(Boat.SeatOffsetCm);
        if (Aboard) Twist=FMath::FindDeltaAngleDegrees(Boat.Seat.Rotator().Yaw,Shoulders);
        const double Yaw=Shoulders-Twist;
        const float Radians=float(FMath::DegreesToRadians(Twist));
        Input.SeamCos=std::cos(Radians);
        Input.SeamSin=std::sin(Radians);
        const FTransform Frame(FRotator(0,Yaw,0),Center);
        Input.Rail.Active=false;
        if (Aboard)
        {
            const FQuat Axes=Frame.GetRotation().Inverse()*Boat.Seat.GetRotation();
            Input.Rail.Fit(DrapePoint(Frame.InverseTransformPosition(Boat.Seat.GetLocation())),
                DrapePoint(Axes.GetAxisX()),DrapePoint(Axes.GetAxisY()),DrapePoint(Axes.GetAxisZ()),
                float(Boat.SeatOffsetCm));
        }
        Mesh.SetWorldTransform(Frame);
        Input.Chair=false;
        if (Chair && !Aboard)
        {
            const FVector Front=Chair->GetUnitAxis(EAxis::X);
            const FVector N=Frame.InverseTransformVectorNoScale(Front);
            // HomeAssembly's nearest stile face is at -22 + 7/2 cm.
            if (N.X>.70 && FMath::Abs(N.Z)<.01)
            {
                Input.Chair=true;
                Input.ChairX=float((((Chair->GetLocation()-Center)|Front)-17.25)/N.X);
                Input.ChairSlope=float(-N.Y/N.X);
            }
        }
        const double Turn=FMath::FindDeltaAngleDegrees(PriorYaw,Yaw);
        const FVector Travel=Center-PriorCenter;
        // Even a 180 degree reversal is motion, not a teleport.
        const bool bRestart=bReset || Delta>.25f || Travel.SizeSquared()>100.*100.;
#if WITH_EDITOR
        static const bool bObserve=FParse::Param(FCommandLine::Get(),TEXT("CheckRestingCloak"));
        const TCHAR* Restart=bRestart && bObserve ? (bReset ? TEXT("init") : Delta>.25f ? TEXT("stall") :
            TEXT("warp")) : nullptr;
#endif
        if (bRestart)
        {
            LastAnchor=PriorCenter=Center;
            PriorYaw=Yaw;
            Sheet.Reset();
            Remainder=0;
            bReset=false;
        }
        Remainder+=bRestart ? Fabric::Step : FMath::Clamp(Delta,0.f,10.f*Fabric::Step);
        const int Steps=FMath::Min(10,FMath::FloorToInt(Remainder/Fabric::Step));
        const double Seconds=Steps*Fabric::Step;
        Remainder-=Seconds;
        // Interpolate the attachment to the last completed physics step. Using
        // the full render delta here produces alternating impulses at 60 Hz.
        const double Tail=!bRestart && Delta>0 ? FMath::Clamp(Remainder/Delta,0.,1.) : 0.;
        const FVector End=Center-Travel*Tail;
        // Keep the signed arc through the fixed-step boundary, including a
        // complete reversal split over two renders with no intervening solve.
        const double Pending=Fabric::SplitTurn(PendingTurn,Turn,Tail,Steps>0,bRestart);
        PriorCenter=Center;
        PriorYaw=Yaw;
        Input.Collar=Fit.Pose(Body,Shirt,YokeFrame,Frame,Input);
        Input.Shirt=Input.Collar && Input.SeamSin!=0.f ? &Fit.Panel : Input.Collar;
        auto bone=[&](FName Name){return DrapePoint(Frame.InverseTransformPosition(Body.GetSocketLocation(Name)));};
        if (Steps || bVisible || Input.Shirt || Input.Boots)
        {
            Input.Hips=bone(TEXT("pelvis"));
            Input.Knees[0]=bone(TEXT("calf_l"));
            Input.Knees[1]=bone(TEXT("calf_r"));
            Input.Ankles[0]=bone(TEXT("foot_l"));
            Input.Ankles[1]=bone(TEXT("foot_r"));
            if (Input.Boots)
            {
                Input.FitBoot(0,bone(TEXT("ball_l")));
                Input.FitBoot(1,bone(TEXT("ball_r")));
            }
        }
        Input.ShoulderTilt=float(FMath::Clamp(Axis.Z*.42,-4.,4.));
        const ExplorerDrape::Frame::Arms Arms={
            bone(TEXT("upperarm_l")),bone(TEXT("lowerarm_l")),bone(TEXT("hand_l")),
            bone(TEXT("upperarm_r")),bone(TEXT("lowerarm_r")),bone(TEXT("hand_r"))};
        if (!bVisible || bRestart || bFitPack) bCanBlend=false;
        if (!Steps)
        {
            // Refresh just the contact segments. LastArms and sleeve lift
            // still belong to the last completed solve.
            if (bVisible) Input.FitSleeves(Arms,Arms,1.f);
            // Even between 90 Hz solves the tunic can move in a new pose.
            if (bVisible) Display(Mesh,0.,false,float(FMath::DegreesToRadians(Pending)),
                DrapePoint(Frame.InverseTransformVector(Center-LastAnchor)),float(Remainder/Fabric::Step));
            return 0;
        }
        // Limit drag input only. The frame itself travelled the full distance.
        const auto Shift=DrapePoint(Frame.InverseTransformVector((End-LastAnchor)/double(Steps)));
        const auto Speed=(Shift*(1.f/Fabric::Step)).Limit(1550);
        const auto Excess=Shift-Speed*Fabric::Step;
        Input.YawRate=float(FMath::DegreesToRadians(Pending-PendingTurn)/Seconds);
        // Keep only the last interval, including across zero-step renders.
        // Never interpolate a refit, reset or multi-arc body sweep.
        bCanBlend=bVisible && !bRestart && !bFitPack && FMath::Abs(Input.YawRate*Fabric::Step)<=Fabric::Passage::MaxArc;
        if (bRestart) LastTwist=Radians;
        LastAnchor=End;
        if (bRestart) LastArms=Arms;
        const auto Air=DrapePoint(Frame.InverseTransformVector(Wind));
        const auto Water=DrapePoint(Frame.InverseTransformVector(Current));
        const auto Side=DrapePoint(Frame.InverseTransformVector(FVector(-Run.Y,Run.X,0.)*
            (Blend/FMath::Max(1.,Run.Size2D()))));
        Input.Sea=float(SeaZ-Center.Z);
        for (int i=0;i<Steps;++i)
        {
            // Translation, air and water are world vectors. Express them in
            // the same moving basis as the cloth at this substep. Using the
            // final shoulder angle throughout steers a straight sprint.
            const float Residual=float(FMath::DegreesToRadians(Turn*Tail))+
                (Steps-1-i)*Fabric::Step*Input.YawRate;
            const float C=std::cos(Residual), S=-std::sin(Residual);
            Input.Velocity=Speed.Turn(C,S);
            Input.Wind=Air.Turn(C,S);
            Input.Current=Water.Turn(C,S);
            Input.AcrossRun=Side.Turn(C,S);
            const float Alpha=float(i+1)/float(Steps);
            const float Angle=i+1==Steps ? Radians : FMath::Lerp(LastTwist,Radians,Alpha);
            Input.SeamCos=std::cos(Angle);
            Input.SeamSin=std::sin(Angle);
            Input.FitSleeves(LastArms,Arms,Alpha);
            Input.FollowSleeves(Fabric::Step,bRestart && i==0);
            if (bFitPack)
            {
                if (!bRestart) Sheet.FitPack(Input);
                bFitPack=false;
            }
            Sheet.Advance(Input,bRestart && i==0,Excess.Turn(C,S),
                bCanBlend && i+1==Steps ? &RenderFrom : nullptr);
#if WITH_EDITOR
            if (bObserve) WatchStart(Body,i==0 ? Restart : nullptr);
#endif
        }
        LastArms=Arms;
        LastTwist=Radians;
        if (bVisible) Display(Mesh,Seconds,bRestart,float(FMath::DegreesToRadians(Turn*Tail)),
            DrapePoint(Frame.InverseTransformVector(Center-End)),float(Remainder/Fabric::Step));
        return Steps;
    }
};

UExplorerAttire::UExplorerAttire()
{
    SetIsReplicatedByDefault(true);
}

void UExplorerAttire::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UExplorerAttire,Worn);
    DOREPLIFETIME(UExplorerAttire,Selection);
}

void UExplorerAttire::BeginPlay()
{
    Super::BeginPlay();
    Refresh();
    OnRep_Fitting();
}

void UExplorerAttire::Refresh()
{
    if (auto* Wardrobe=GetOwner()->FindComponentByClass<UExplorerWardrobe>())
        Wardrobe->ApplyClothes(Worn);
}

bool UExplorerAttire::CanFit(const APlayerController* Requester) const
{
    const auto* Walker=Cast<ACharacter>(GetOwner());
    return IsValid(Walker) && Walker->HasAuthority() && IsValid(Requester) &&
        Walker->GetController()==Requester && Requester->GetPawn()==Walker;
}

void UExplorerAttire::OnRep_Fitting()
{
    if (auto* Wardrobe=GetOwner()->FindComponentByClass<UExplorerWardrobe>())
        Wardrobe->ApplyFitting(Selection);
}

void UExplorerAttire::PublishFitting()
{
    OnRep_Fitting();
    GetOwner()->ForceNetUpdate();
}

bool UExplorerAttire::ChooseAppearance(APlayerController* Requester, const FExplorerAppearance& Look)
{
    if (!CanFit(Requester) || !FiniteLook(Look)) return false;
    auto Valid=[](const FLinearColor& Color)
    {
        return Color.R>=0 && Color.R<=1 && Color.G>=0 && Color.G<=1 && Color.B>=0 && Color.B<=1;
    };
    if (!Valid(Look.SkinTone) || !Valid(Look.HairColor) || !Valid(Look.IrisColor) ||
        Look.TipLengthCm < -1 || Look.TipLengthCm > 2 || Look.HairResponse < 0 ||
        Look.HairResponse > 2 || Look.RainClumping < 0 || Look.RainClumping > 1) return false;

    FExplorerAppearance Clean=Look;
    Clean.SkinTone.A=Clean.HairColor.A=Clean.IrisColor.A=1.f;
    const auto& Current=Selection.Look;
    if (Selection.bCustom && Current.SkinTone==Clean.SkinTone && Current.HairColor==Clean.HairColor &&
        Current.IrisColor==Clean.IrisColor && Current.TipLengthCm==Clean.TipLengthCm &&
        Current.HairResponse==Clean.HairResponse && Current.RainClumping==Clean.RainClumping) return true;
    Selection.Look=Clean;
    Selection.bCustom=true;
    PublishFitting();
    return true;
}

bool UExplorerAttire::RestoreAppearance(APlayerController* Requester)
{
    if (!CanFit(Requester)) return false;
    if (Selection.bCustom)
    {
        Selection=FExplorerFitting{};
        PublishFitting();
    }
    return true;
}

bool UExplorerAttire::Wear(APlayerController* Requester, bool bTunic, bool bBoots, bool bCloak)
{
    if (!CanFit(Requester)) return false;
    const uint8 Mask=(bTunic ? 1 : 0) | (bBoots ? 2 : 0) | (bCloak ? 4 : 0);
    if (Mask!=Worn)
    {
        Worn=Mask;
        Refresh();
        GetOwner()->ForceNetUpdate();
    }
    return true;
}

UExplorerWardrobe::UExplorerWardrobe()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bAllowTickOnDedicatedServer=false;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

void UExplorerWardrobe::BeginPlay()
{
    Super::BeginPlay();
    auto* Walker=Cast<ACharacter>(GetOwner());
    Body=Walker ? Walker->GetMesh() : nullptr;
    Gear=Walker ? Walker->FindComponentByClass<UExplorerGear>() : nullptr;
    if (!Body.IsValid() || !Gear.IsValid() || !Body->GetSkeletalMeshAsset() || GetNetMode()==NM_DedicatedServer)
    {
        SetComponentTickEnabled(false);
        return;
    }
    // Apply the island complexion before reading a replicated choice.
    // Preserve hand-authored skin and controlled editor comparisons.
    if (bSimulateHairVolume && HasAnyFlags(RF_Transient) && CreationMethod==EComponentCreationMethod::Native &&
        PortraitAsset && PortraitAsset->GetFName()==FName(TEXT("SM_WrenFace")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("Embodiment")) &&
        Appearance.SkinTone==FExplorerAppearance{}.SkinTone)
        Appearance.SkinTone=FLinearColor::FromSRGBColor(FColor(153,111,84));
    AuthoredLook=Appearance;
    AddTickPrerequisiteComponent(Body.Get());
    AddTickPrerequisiteComponent(Gear.Get());
    auto Dress=[&](USkeletalMesh* Asset, UMaterialInterface* Finish) -> USkeletalMeshComponent*
    {
        if (!Asset || Asset->GetSkeleton()!=Body->GetSkeletalMeshAsset()->GetSkeleton()) return nullptr;
        auto* Skin=NewObject<USkeletalMeshComponent>(Walker,NAME_None,RF_Transient);
        Skin->SetSkeletalMeshAsset(Asset);
        PrepareGarment(Skin,Body.Get());
        Skin->SetLeaderPoseComponent(Body.Get());
        Skin->RegisterComponent();
        auto* Fabric=Skin->CreateDynamicMaterialInstance(0,Finish);
        Garments.Add(Fabric);
        if (Asset==TunicAsset && Fabric)
        {
            TunicCloth=Fabric;
            for (FName Dye:{FName(TEXT("Russet")),FName(TEXT("Flax")),FName(TEXT("Breeches")),
                            FName(TEXT("Braid")),FName(TEXT("Thread")),FName(TEXT("Oxhide"))})
            {
                FLinearColor Dry;
                if (Fabric->GetVectorParameterValue(FMaterialParameterInfo(Dye),Dry))
                    DryFabrics.Add(Dye,Dry);
            }
        }
        if (Asset==BootsAsset && Finish) BootLeather=Fabric;
        return Skin;
    };
    Tunic=Dress(TunicAsset,nullptr);
    Boots=Dress(BootsAsset,BootFinish.Get());
    const FName Head(TEXT("head"));
    if (PortraitAsset && Body->GetBoneIndex(Head)!=INDEX_NONE)
    {
        const FTransform Bone(Body->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Head));
        Portrait=NewObject<UStaticMeshComponent>(Walker,NAME_None,RF_Transient);
        Portrait->SetStaticMesh(PortraitAsset);
        PrepareGarment(Portrait,Body.Get(),Head);
        // The near material removes the template head. Keep the fitted
        // head in shadow passes when the walk camera hides it locally.
        Portrait->SetCastHiddenShadow(true);
        const FQuat Bind=Walker->GetBaseRotationOffset()*Bone.GetRotation();
        Portrait->SetRelativeTransform(FTransform(Bind.Inverse()*FRotator(8.,0.,0.).Quaternion(),
                                                 Bind.UnrotateVector(HeadOffset)));
        Portrait->RegisterComponent();
        Face=Portrait->CreateDynamicMaterialInstance(0,PortraitFinish.Get());
        if (Face && bFitHairAtJaw) Face->SetScalarParameterValue(TEXT("JawContact"),1.f);
        Hair=MakeShared<FExplorerHair>();
        if (Face && bSimulateHairVolume)
        {
            HairField=FExplorerHair::CreateField();
            if (HairField)
            {
                Face->SetTextureParameterValue(TEXT("HairFlow"),HairField.Get());
                Face->SetScalarParameterValue(TEXT("UseHairFlow"),1.f);
                if (Face->K2_GetTextureParameterValue(TEXT("HairFlow"))!=HairField.Get() ||
                    Face->K2_GetScalarParameterValue(TEXT("UseHairFlow"))!=1.f)
                {
                    Face->SetScalarParameterValue(TEXT("UseHairFlow"),0.f);
                    HairField=nullptr;
                }
            }
        }
        SetAppearance(Appearance);
    }
    if (bSimulateHairVolume)
    {
        if (HairField)
        {
            UE_LOG(LogTemp,Log,TEXT("EMBODY_HAIR bound mesh=%s finish=%s guides=%d"),
                *GetNameSafe(PortraitAsset.Get()),*GetNameSafe(PortraitFinish.Get()),ExplorerLocks::Rig::Count);
        }
        else
        {
            UE_LOG(LogTemp,Warning,TEXT("EMBODY_HAIR unavailable, using legacy motion"));
        }
    }
    if (Wool && Body->GetBoneIndex(TEXT("neck_01"))!=INDEX_NONE)
    {
        Cloak=NewObject<UProceduralMeshComponent>(Walker,NAME_None,RF_Transient);
        PrepareGarment(Cloak,Body.Get());
#if UE_BUILD_DEVELOPMENT
        // Select before registration and Identity's per-player dye instance.
        // Never change Wool itself: hats and inspection use the original.
        UMaterial* ReviewCape=nullptr;
        if (FExplorerCapeVelocity::Requested() && FExplorerCapeVelocity::Standalone(GetWorld()))
        {
            auto* PC=GetWorld()->GetFirstPlayerController();
            constexpr auto Original=TEXT("/Game/UnwrittenLands/Characters/M_SaltWool.M_SaltWool");
            // GameMode spawns its transient pawn before Possess. Only the
            // initial single-player default avatar qualifies in that gap.
            // Upload still requires the controller's actual possessed pawn.
            const bool Local=IsValid(PC) && PC->IsLocalController();
            const bool Spawning=Local && !PC->GetPawn() && !Walker->GetController() &&
                Walker->HasAuthority() && Walker->HasAnyFlags(RF_Transient) &&
                Walker->GetClass()->GetPathName()==TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C") &&
                GetWorld()->GetAuthGameMode() && GetWorld()->GetAuthGameMode()->GetDefaultPawnClassForController(PC)==Walker->GetClass();
            if (Local && (PC->GetPawn()==Walker || Spawning) &&
                Wool->GetPathName().Equals(Original,ESearchCase::CaseSensitive))
            {
                const TCHAR* Path=FExplorerCapeVelocity::Path;
                auto* Trial=LoadObject<UMaterial>(nullptr,Path,nullptr,LOAD_NoRedirects|LOAD_NoWarn);
                if (IsValid(Trial) && Trial->GetPathName().Equals(Path,ESearchCase::CaseSensitive) &&
                    Trial->MaterialDomain==MD_Surface && Trial->GetBlendMode()==BLEND_Opaque && Trial->IsTwoSided())
                {
#if WITH_EDITOR
                    ReviewCape=Trial;
#else
                    // Keep the original wool if the cooked map is unavailable.
                    uint32 State=0;
                    if (GetWorld()->Scene && Radiance::SurfaceReady(*Trial,*GetWorld()->Scene,State))
                        ReviewCape=Trial;
#endif
                }
            }
            UE_LOG(LogTemp,Display,TEXT("CAPE_VELOCITY admittedAsset=%d spawning=%d local=%d wool=%s"),int32(ReviewCape!=nullptr),int32(Spawning),int32(Local),*Wool->GetPathName());
        }
        Cloak->SetMaterial(0,ReviewCape ? static_cast<UMaterialInterface*>(ReviewCape) : Wool.Get());
#else
        Cloak->SetMaterial(0,Wool);
#endif
        Cloak->SetCullDistance(4900.f);
        Cloak->RegisterComponent();
        Mantle=MakeShared<FExplorerMantle>();
        Mantle->Input.RearEase=FMath::Clamp(RearShoulderEase,0.f,1.f);
        Mantle->Make(FMath::Clamp(DropCm,70.f,135.f),FMath::Clamp(HemWidthCm,52.f,110.f),Gear->FabricWetness);
        Mantle->Input.Catch=FMath::Clamp(WindResponse,0.f,2.f);
        Mantle->Input.Flutter=FMath::Clamp(FlutterResponse,0.f,1.5f);
        RefreshTrailPack();
    }
    const auto* Choice=Walker->FindComponentByClass<UExplorerAttire>();
    ApplyClothes(Choice ? Choice->Worn : 7);
    if (Choice) ApplyFitting(Choice->Fitting());
}

void UExplorerWardrobe::ApplyFitting(const FExplorerFitting& Fitting)
{
    // A replicated component can run before the local portrait is registered.
    // BeginPlay reads the most recent selection after creating its material.
    if (Face) SetAppearance(Fitting.bCustom ? Fitting.Look : AuthoredLook);
}

bool UExplorerWardrobe::ReadFittingPose(const USkeletalMeshComponent& Wearer,FTransform& Shoulder,
                                         ExplorerDrape::Frame& Pose) const
{
    Shoulder=FTransform::Identity;
    Pose=ExplorerDrape::Frame{};
    if (!IsInGameThread() || !IsRegistered() || !Body.IsValid() || Body.Get()!=&Wearer ||
        !Wearer.IsRegistered() || Wearer.GetOwner()!=GetOwner() || Wearer.IsSimulatingPhysics() ||
        Wearer.GetCurrentBoneTransformFrame()!=uint32(GFrameCounter)) return false;
    const auto* Walker=Cast<ACharacter>(GetOwner());
    const auto* Anim=Wearer.GetAnimInstance();
    const auto* Asset=Wearer.GetSkeletalMeshAsset();
    if (!Walker || Walker->GetMesh()!=&Wearer || !Asset || !Anim || Anim->IsRunningParallelEvaluation())
        return false;
    const auto& Required=Anim->GetRequiredBones();
    const auto& Bones=Wearer.GetComponentSpaceTransforms();
    const FTransform& World=Wearer.GetComponentTransform();
    if (!Required.IsValid() || Required.GetAsset()!=Asset || !World.IsValid()) return false;
    static const FName Names[]={TEXT("neck_01"),TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),
                               TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r")};
    ExplorerDrape::Frame::Arms Arms;
    FVector Neck=FVector::ZeroVector;
    for (int32 I=0;I<int32(UE_ARRAY_COUNT(Names));++I)
    {
        const int32 Index=Wearer.GetBoneIndex(Names[I]);
        if (!Bones.IsValidIndex(Index) || Index>=Required.GetBoneSwitchArray().Num() ||
            !Required.Contains(FBoneIndexType(Index)) || !Bones[Index].IsValid()) return false;
        const FVector Joint=World.TransformPosition(Bones[Index].GetLocation());
        if (I==0) Neck=Joint;
        else Arms[I-1]=DrapePoint(Joint-Neck);
    }
    ExplorerDrape::Point Forward;
    if (!ExplorerDrape::FitShoulders(Arms,Pose,Forward)) return false;
    Shoulder=FTransform(ClothPoint(Forward).Rotation(),Neck);
    return true;
}

bool UExplorerWardrobe::HasPackContact() const
{
    return Mantle && Mantle->Input.Pack;
}

void UExplorerWardrobe::RefreshTrailPack()
{
    if (!Mantle) return;
    const bool Mounted=Gear.IsValid() && IsValid(Gear->Pack) && Gear->Pack->IsRegistered();
    if (Mounted==Mantle->Input.Pack) return;
    Mantle->Input.Pack=Mounted;
    // Use the next substep's fitted coat and arms. Removing the
    // pack before that step cancels the pending correction.
    Mantle->bFitPack=Mounted;
#if UE_BUILD_DEVELOPMENT
    Mantle->Velocity.Invalidate();
#endif
}

void UExplorerWardrobe::ApplyClothes(uint8 Worn)
{
    if (!Gear.IsValid()) return;
    auto Wear=[](UPrimitiveComponent* Part,bool WornHere)
    {
        if (!Part) return;
        Part->SetCastHiddenShadow(WornHere);
        Part->SetVisibility(WornHere);
    };
    Wear(Tunic,(Worn&1)!=0);
    Wear(Boots,(Worn&2)!=0);
    if (Cloak)
    {
#if UE_BUILD_DEVELOPMENT
        if (Mantle && Cloak->IsVisible()!=((Worn&4)!=0)) Mantle->Velocity.Invalidate();
#endif
        Wear(Cloak,(Worn&4)!=0);
        if (Mantle && !(Worn&4)) Mantle->bReset=true;
    }
    Gear->Cover(this);
}

void UExplorerWardrobe::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Gear.IsValid()) Gear->Cover(nullptr);
    if (IsValid(Cloak)) Cloak->DestroyComponent();
    if (IsValid(Portrait)) Portrait->DestroyComponent();
    if (IsValid(Tunic)) Tunic->DestroyComponent();
    if (IsValid(Boots)) Boots->DestroyComponent();
    Hair.Reset();
    HairField=nullptr;
    Mantle.Reset();
    Super::EndPlay(Reason);
}

void UExplorerWardrobe::View(bool bFirst, bool bNear)
{
    auto OwnerHide=[](UPrimitiveComponent* Part,bool bHide)
    {
        if (IsValid(Part) && Part->bOwnerNoSee!=bHide) Part->SetOwnerNoSee(bHide);
    };
    OwnerHide(Portrait,bFirst);
#if UE_BUILD_DEVELOPMENT
    if (Mantle && IsValid(Cloak) && Cloak->bOwnerNoSee!=bFirst) Mantle->Velocity.Invalidate();
#endif
    OwnerHide(Cloak,bFirst);
    OwnerHide(Tunic,bFirst && !bNear);
    OwnerHide(Boots,bFirst && !bNear);
    if (bNearView==bNear) return;
    bNearView=bNear;
    for (auto& Mat : Garments)
        if (Mat) Mat->SetScalarParameterValue(TEXT("NearView"),bNear ? 1.f : 0.f);
}

void UExplorerWardrobe::ResetExposure(float InitialWetness)
{
    HairDrift=FVector::ZeroVector;
    HairWetness=FMath::Clamp(InitialWetness,0.f,1.f);
    if (Hair) *Hair=FExplorerHair{};
    GazeDegrees=FVector2D::ZeroVector;
    IdleSource.Reset();
    SubmittedGaze.Reset();
    GazeElapsed=0.;
    GazeSubmissions=0;
    bGazeDue=false;
    LidTension=GreetingSmile=0.f;
    EyeResponse={};
    PupilRadius=float(EyeResponse.Radius);
    ConvergenceDegrees=0.f;
    LastShadeQuery=-1.;
    bShaded=false;
    if (Mantle)
    {
        Mantle->bReset=true;
        Mantle->Sheet.Moisture.fill(FMath::Clamp(InitialWetness,0.f,1.f));
    }
}

float UExplorerWardrobe::DryingRate(const FIslandSample& Air)
{
    // Core orients the sun along (-Elevation, Yaw). Trace toward it at
    // shoulder height. Only geometry blocking visibility counts as shelter.
    const float Light=SunOnWool(Air);
    if (Light>0 && Body.IsValid() && (LastShadeQuery<0 || Air.ServerSeconds<LastShadeQuery ||
                                      Air.ServerSeconds-LastShadeQuery>=.32))
    {
        CSV_SCOPED_TIMING_STAT_GLOBAL(WandererShade);
        const FVector Here=Body->GetSocketLocation(TEXT("neck_01"));
        const FVector Ray=-FRotator(-Air.Climate.Elevation,Air.Climate.Yaw,0).Vector();
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ExplorerSun),false,GetOwner());
        bShaded=GetWorld()->LineTraceTestByChannel(Here,Here+Ray*12000.,ECC_Visibility,Query);
        LastShadeQuery=Air.ServerSeconds;
    }
    SunExposure=Light*(bShaded ? .16f : 1.f);
    DryRate=ExplorerDrape::Evaporation(SunExposure,float(Air.Wind.Size()));
    return DryRate;
}

// One sample from the same server-clock observation as the underlayers.
// Convey water velocity to the hem only, never to CharacterMovement.
void UExplorerWardrobe::Sample(const AIsland& Coast, const FIslandSample& Air, double Seconds)
{
    CSV_SCOPED_TIMING_STAT_GLOBAL(WandererExposure);
    if (!Body.IsValid() || !Gear.IsValid()) return;
    const FVector Wind(Air.Wind,0.);
    const FVector Here=GetOwner()->GetActorLocation();
    if (Face)
    {
        // The eyes finish a small fraction of a voluntary look. Follow the
        // same cue as the spine, including the delayed companion response.
        FVector2D Aim=FVector2D::ZeroVector;
        double Greeting=0.;
        double FocusCm=0.;
        bool bFreeLook=true;
        bool bIdle=false;
        bool bFollow=false;
        auto* Gestures=GetOwner()->FindComponentByClass<UExplorerExpression>();
        if (Gestures)
        {
            const auto& State=Gestures->Expression;
            const bool bLook=State.Gesture==EExplorerGesture::Look;
            const bool bPortrait=State.Gesture==EExplorerGesture::Portrait;
            bIdle=State.Gesture==EExplorerGesture::Idle && Gestures->IdleAmount>0.f;
            bFollow=bIdle && Gestures->bFollowAttention;
            if (bPortrait || State.Gesture==EExplorerGesture::Greeting ||
                State.Gesture==EExplorerGesture::Wave || State.Gesture==EExplorerGesture::HighFive ||
                State.Gesture==EExplorerGesture::Handshake)
                Greeting=FMath::SmoothStep(0.,.37,Air.ServerSeconds-State.StartSeconds)*
                         FMath::SmoothStep(0.,.55,State.EndSeconds-Air.ServerSeconds);
            const double Cue=State.StartSeconds+
                (bLook && State.Invitation==EExplorerInvitation::SharedView ? .32 : 0.);
            if (bAdaptiveEyes)
            {
                bFreeLook=State.Gesture==EExplorerGesture::Idle || (bPortrait && !State.Partner);
                if (Air.ServerSeconds>=Cue && Air.ServerSeconds<State.EndSeconds && IsValid(State.Partner))
                {
                    if (bLook || bPortrait || State.Gesture==EExplorerGesture::Point)
                        FocusCm=FVector::Dist(Portrait->GetComponentLocation(),State.FocusPoint);
                    else if (State.Gesture==EExplorerGesture::HighFive || State.Gesture==EExplorerGesture::Greeting ||
                             State.Gesture==EExplorerGesture::Handshake)
                        FocusCm=FVector::Dist(Here,State.Partner->GetActorLocation());
                    if (GripGlance>0.f && State.Gesture==EExplorerGesture::Handshake &&
                        State.Invitation==EExplorerInvitation::Handshake && State.Ticket.IsValid())
                    {
                        // The origin is between the fitted iris pivots. The
                        // partner is upright and uses the same body, so use
                        // their replicated root separation at eye height.
                        // Avoid a dependency on a second mesh's tick order.
                        const auto& HeadSpace=Portrait->GetComponentTransform();
                        const FVector Eyes=HeadSpace.TransformPosition(FVector(7.84,0.,4.119));
                        const FVector Down=State.FocusPoint-Eyes;
                        const FVector Across=State.Partner->GetActorLocation()-Here;
                        const auto PartnerAim=HeadSpace.InverseTransformVectorNoScale(Across).Rotation();
                        const auto ContactAim=HeadSpace.InverseTransformVectorNoScale(Down).Rotation();
                        const auto Glance=ExplorerDynamics::FGripGaze::Sample(Air.ServerSeconds-Cue,GripGlance,
                            PartnerAim.Yaw,PartnerAim.Pitch,ContactAim.Yaw,ContactAim.Pitch);
                        Aim=FVector2D(Glance.Yaw,Glance.Pitch);
                        FocusCm=FMath::Lerp(FocusCm,Down.Size(),Glance.NearWeight);
                    }
                }
            }
            if ((bLook || bPortrait || State.Gesture==EExplorerGesture::Point) &&
                Air.ServerSeconds>=Cue && Air.ServerSeconds<State.EndSeconds)
            {
                const double Weight=FMath::SmoothStep(0.,.29,Air.ServerSeconds-Cue)*
                    FMath::SmoothStep(0.,.39,State.EndSeconds-Air.ServerSeconds);
                Aim=FVector2D(State.AimYaw*.10,State.AimPitch*.12)*Weight;
            }
        }
        const APlayerState* Player=CastChecked<ACharacter>(GetOwner())->GetPlayerState();
        const float Phase=Player ? FMath::Fmod(float(Player->GetPlayerId())*3.749f,13.7f) : 0.f;
        // Short off-axis fixations alternate with neutral gaze. Never steer
        // the actor or consume the player's camera input.
        if (!bFollow && bIdle && GetOwner()->GetVelocity().SizeSquared()<4.)
        {
            const double Beat=(Air.ServerSeconds+Phase)/2.53;
            const double Count=FMath::FloorToDouble(Beat);
            const double Fraction=Beat-Count;
            const double Hold=FMath::SmoothStep(.24,.31,Fraction)*FMath::SmoothStep(.54,.69,Fraction);
            Aim=FVector2D(2.45*FMath::Sin(Count*2.13+.4),1.13*FMath::Cos(Count*1.73))*Hold;
        }
        // Air in the face narrows the lids briefly. A soaked head alone
        // does not hold the expression once shelter or clear sky returns.
        const FVector Forward=Portrait->GetForwardVector();
        const double Headwind=FMath::Clamp(-(Wind | Forward)*.075,0.,1.);
        const FVector Sun=-FRotator(-Air.Climate.Elevation,Air.Climate.Yaw,0.).Vector();
        const double Glare=SunExposure*FMath::SmoothStep(.36,.97,Sun | Forward);
        const double Narrow=FMath::Clamp(Air.Rain*(.101+.071*Headwind)+.092*Glare,0.,.19);
        LidTension=float(FMath::Lerp(double(LidTension),Narrow,1.-FMath::Exp(-Seconds/.32)));
        GreetingSmile=float(FMath::Lerp(double(GreetingSmile),Greeting,1.-FMath::Exp(-Seconds/.126)));
        if (bAdaptiveEyes)
        {
            // Only the owner's explicit standalone portrait uses the lens.
            // Shared poses use a replicated target or the accepted partner.
            if (bFreeLook && GetOwner()->GetNetMode()==NM_Standalone)
                if (const auto* Lens=GetOwner()->FindComponentByClass<UExplorerEyesTrial>())
                    FocusCm=Lens->PortraitDistanceCm();
            EyeResponse.Update(SunExposure,Air.Climate.Elevation,FocusCm,Seconds,LightResponse,NearFocus);
            PupilRadius=float(EyeResponse.Radius);
            ConvergenceDegrees=float(FMath::RadiansToDegrees(EyeResponse.Inward));
        }
        Face->SetVectorParameterValue(TEXT("FaceMotion"),FLinearColor(LidTension,GreetingSmile,
            bAdaptiveEyes ? float(EyeResponse.Radius-ExplorerDynamics::FEyeResponse::Rest) : 0.f));
        BlinkPhase=Phase;
        IdleSource=bFollow ? Gestures : nullptr;
        bGazeDue=bFollow;
        if (!bFollow)
        {
            // Gestures use the replicated cue and focus sampled above.
            GazeElapsed=0.;
            GazeDegrees=FMath::Lerp(GazeDegrees,Aim,1.-FMath::Exp(-Seconds/.09));
            SubmitGaze();
        }
        const FVector Head=Portrait->GetComponentLocation();
        const float Dip=Air.Water.Valid ? FMath::Clamp(float(Air.Water.SurfaceZ-Head.Z+5.)*.12f,0.f,1.f) : 0.f;
        HairWetness=float(ExplorerDynamics::Wetness(HairWetness,1.,Seconds,
            .29*Air.Rain+3.3*Dip,1.36*DryRate*(1.-Dip)));
        Face->SetScalarParameterValue(TEXT("HairWetness"),HairWetness);
        Face->SetVectorParameterValue(TEXT("HairColor"),RainDye(Appearance.HairColor,HairWetness,HairAbsorption));
        for (int i=0;i<3;++i)
        {
            // Sample separate points at the nape and temples. A gust
            // enters on one side before it reaches the sheltered locks.
            static const FVector Roots[]={{-8.,0.,5.},{3.,-8.,8.},{3.,8.,8.}};
            const FVector Root=Portrait->GetComponentTransform().TransformPosition(Roots[i]);
            const float Pulse=Coast.GustAt(Root,Air.ServerSeconds,.042f+.059f*i);
            Hair->Groups[i].Wind=Wind*(.46+1.12*Pulse);
        }
    }
    for (auto& Mat : Garments)
    {
        if (!Mat) continue;
        Mat->SetScalarParameterValue(TEXT("FabricWetness"),Gear->FabricWetness);
        Mat->SetScalarParameterValue(TEXT("BootWetness"),Gear->BootWetness);
    }
    if (TunicCloth)
    {
        for (const auto& Dye:DryFabrics)
        {
            const float Absorption=Dye.Key==TEXT("Oxhide") ? .31f : .57f;
            TunicCloth->SetVectorParameterValue(Dye.Key,RainDye(Dye.Value,Gear->FabricWetness,Absorption));
        }
    }
    if (BootLeather)
    {
        BootLeather->SetScalarParameterValue(TEXT("LeftBootWetness"),Gear->LeftBootWetness);
        BootLeather->SetScalarParameterValue(TEXT("RightBootWetness"),Gear->RightBootWetness);
        if (bUseBootWaterline)
            BootLeather->SetVectorParameterValue(TEXT("WaterHeightCm"),FLinearColor(
                float(Gear->BootWaterlineCm.X),float(Gear->BootWaterlineCm.Y),0.f));
    }
    if (!Mantle || !IsValid(Cloak) || !Cloak->IsVisible()) return;
    auto& M=*Mantle;
    const FVector Low=M.bReset ? Here : Cloak->GetComponentTransform().TransformPosition(
        ClothPoint(M.Sheet.Position[M.Sheet.N-M.Sheet.W/2-1]));
    M.Input.Gust=Air.Gust;
    M.Input.HemGust=Coast.GustAt(Low,Air.ServerSeconds,.24f);
    M.Wind=Wind*100.;
    M.FloorZ=Air.FloorZ;
    // The hem may be over the run-up even when the player's feet are dry.
    // Use the same coast, time and validity rules for the displaced hem.
    double Height;
    if (!M.bReset && Coast.FloorAt(Low,Height))
    {
        const FTransform IslandToWorld=Coast.GetActorTransform();
        FVector Local=IslandToWorld.InverseTransformPosition(Low);
        Local.Z=Height;
        M.FloorZ=IslandToWorld.TransformPosition(Local).Z;
    }
    const auto Water=M.bReset ? Air.Water : Coast.WaterAt(Low,Air.ServerSeconds);
    M.Current=Water.ParticleVelocity;
    M.SeaZ=Water.Valid ? Water.SurfaceZ : -1.e6;
    M.Input.Rain=Air.Rain;
    M.Input.Dry=DryRate;
    M.Input.Sea=float(M.SeaZ-Body->GetSocketLocation(TEXT("neck_01")).Z);
    M.Sheet.Expose(M.Input,Seconds);
    ShoulderWetness=M.Sheet.Moisture[M.Sheet.W/2];
    HemWetness=M.Sheet.Moisture[M.Sheet.N-M.Sheet.W/2-1];
}

void UExplorerWardrobe::SubmitGaze()
{
    const FLinearColor Value(FMath::DegreesToRadians(GazeDegrees.X),FMath::DegreesToRadians(GazeDegrees.Y),
                             BlinkPhase,bAdaptiveEyes ? float(EyeResponse.Inward) : 0.f);
    if (SubmittedGaze.IsSet() && SubmittedGaze.GetValue().Equals(Value,1.e-6f)) return;
    static const FName Gaze(TEXT("Gaze"));
    Face->SetVectorParameterValue(Gaze,Value);
    SubmittedGaze=Value;
    ++GazeSubmissions;
}

void UExplorerWardrobe::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Type,Tick);
    if (!Body.IsValid() || !Gear.IsValid()) return;
    const bool bHidden=Body->bOwnerNoSee;
    View(bHidden,IsValid(Gear->NearBody));
    const bool bLocal=CastChecked<ACharacter>(GetOwner())->IsLocallyControlled();
    if (Hair && Face && IsValid(Portrait))
    {
        const bool bHiddenHere=bLocal && bHidden;
        Hair->ReturnGrace=bHiddenHere && bNearView ? .12f : FMath::Max(0.f,Hair->ReturnGrace-Delta);
        const bool bRecentlySeen=Portrait->WasRecentlyRendered(.6f);
        const bool bReturning=bLocal && HairField && Hair->ReturnGrace>0.f;
        // The evaluated glance can cross the entire iris between two gear
        // samples. Read this frame's pose once, after the body, and keep
        // distant faces on the slower cadence without losing elapsed time.
        if (const auto* Source=IdleSource.Get())
        {
            GazeElapsed=FMath::Min(.25,GazeElapsed+Delta);
            if (bHiddenHere || !Gear->bHasSample || (!bRecentlySeen && !bReturning))
                SubmittedGaze.Reset();
            else if (Source->Expression.Gesture==EExplorerGesture::Idle &&
                     (bGazeDue || !SubmittedGaze.IsSet() || Body->GetPredictedLODLevel()<=1))
            {
                const FVector2D Aim=Source->IdleGaze();
                if (Aim!=GazeDegrees)
                {
                    GazeDegrees=FMath::Lerp(GazeDegrees,Aim,1.-FMath::Exp(-GazeElapsed/.042));
                    if (GazeDegrees.Equals(Aim,.0005)) GazeDegrees=Aim;
                }
                SubmitGaze();
                GazeElapsed=0.;
                bGazeDue=false;
            }
        }
        // NearBody keeps the bones up to date. Keep motion at a lower
        // cadence while hidden and skip all hair texture submissions.
        // On return the local portrait has not yet been drawn, so it
        // cannot rely on WasRecentlyRendered to resume on this frame.
        if (!Gear->bHasSample || (bHiddenHere && (!bNearView || !HairField)) ||
            (!bReturning && !bRecentlySeen))
        {
            Hair->Cadence.Held=0.;
            Hair->bReset=true;
        }
        else if (const double Dt=Hair->Cadence.Consume(Delta,bHiddenHere); Dt>0.)
        {
            if (bHiddenHere)
            {
                CSV_SCOPED_TIMING_STAT_GLOBAL(WandererHiddenHair);
                Hair->Simulate(Portrait->GetComponentTransform(),nullptr,Dt,HairWetness,
                    Appearance,TurnResponse,HairGravity);
                Hair->bReset=false;
            }
            else
                Hair->Update(*Portrait,*Face,Dt,HairWetness,Appearance,TurnResponse,HairGravity,HairField.Get(),HairDrift);
        }
    }
    if (!Mantle || !IsValid(Cloak) || !Cloak->IsVisible()) return;
    auto& M=*Mantle;
    // The collar closes the gap between the head and the near tunic.
    // Keep its existing mesh current for the local shadow in first person.
    const bool ShadowHere=bLocal && bHidden && Cloak->CastShadow && Cloak->bCastHiddenShadow;
    if ((bHidden && bLocal && !bNearView && !ShadowHere) ||
        ((!Body->WasRecentlyRendered(.45f) || (Cloak->GetNumSections()>0 && !Cloak->WasRecentlyRendered(1.f))) &&
         !bLocal))
    {
        M.bReset=true;
        return;
    }
    if (!Gear->bHasSample)
    {
        M.Wind=M.Current=FVector::ZeroVector;
        M.FloorZ=M.SeaZ=-1.e6;
    }
    CSV_SCOPED_TIMING_STAT_GLOBAL(WandererCloth);
    M.Input.Separation=FMath::Clamp(TunicSeparationCm,.25f,2.5f);
    M.Input.Boots=IsValid(Boots) && Boots->IsVisible();
    USkeletalMeshComponent* Layer=bTunicContact ? Tunic.Get() : nullptr;
#if WITH_EDITOR
    static const bool bOriginal=FParse::Param(FCommandLine::Get(),TEXT("OriginalCloakStudy"));
    static const bool bNoContact=FParse::Param(FCommandLine::Get(),TEXT("NoTunicContactStudy"));
    static const bool bStiff=FParse::Param(FCommandLine::Get(),TEXT("StiffCloakStudy"));
    if (bOriginal || bNoContact) Layer=nullptr;
    if (bOriginal) M.Input.Boots=false;
    M.Input.Aerodynamics=!(bOriginal || bStiff);
#endif
    double SeatZ=-1.e6;
    FTransform Chair;
    bool Seated=false;
    if (const auto* Expression=GetOwner()->FindComponentByClass<UExplorerExpression>())
        Seated=Expression->SeatedFloor(SeatZ) && Expression->OccupiedChair(Chair);
    // The terrain under a bridge or deck is not the surface carrying
    // the boots. Keep this temporary support local to the cloth solve.
    // Do not carry it into the air, an occupied seat, or a watercraft.
    const auto* Wearer=Cast<ACharacter>(GetOwner());
    if (Wearer && !Wearer->GetAttachParentActor() && SeatZ < -9.e5 && ExplorerCrouch::Amount(Wearer)>.001)
    {
        const auto* Move=Wearer->GetCharacterMovement();
        if (Move && Move->IsMovingOnGround() && Move->CurrentFloor.IsWalkableFloor())
        {
            const auto& Hit=Move->CurrentFloor.HitResult;
            if (Hit.IsValidBlockingHit() && Hit.ImpactNormal.Z>.85 && !Hit.ImpactPoint.ContainsNaN())
                SeatZ=Hit.ImpactPoint.Z;
        }
    }
    ClothSteps+=M.Move(*Body.Get(),*Cloak,Layer,Delta,ShadowHere || !(bLocal && bHidden),SeatZ,Seated ? &Chair : nullptr);
    Hem=ClothPoint(M.Input.ToShoulders(M.Sheet.Position[M.Sheet.N-M.Sheet.W/2-1]));
}
