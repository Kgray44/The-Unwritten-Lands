#pragma once
#include "../../Verdant/Biosphere/ForestSurface.h"
#include "../../Verdant/CanopyWind.h"
#include "../../Verdant/Arbor/SpurGrove.h"
#include "CoreGlobals.h"
#include "../../Verdant/Terra/ProvinceLanding.h"
#include "../../Landscape/MixedFrame.h"
#include "../../Landscape/SpruceSections.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "../../Horizon.h"
#include "Materials/Material.h"
#include <atomic>
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace WayfinderII::SurveyHost
{
namespace Stand=Verdant::Biosphere::ForestTiles;
namespace Models=Stand::MixedModels;
namespace Frame=Living::MixedFrame;
namespace Wood=Living::SpruceFrame;

namespace Forest=Stand::SurveyGrove;
namespace Art=Verdant::Arbor::SpurGrove;

struct FSurveyGrove
{
    struct FTree
    {
        Verdant::Wildwood::Stem Stem;
        uint64 Model;
        FVector Centre;
        unsigned Level,Binding,Vertices,Triangles;
        double Maturity,CrownM;
    };
    struct FBlock
    {
        FProcMeshSection Section;
        unsigned Binding;
        int X,Y;
    };
    TUniquePtr<Forest::Window> Owners;
    TArray<FTree> Trees;
    TArray<FBlock> Parts;
    uint32 Vertices=0;
    uint32 Count[3]{};
    uint64 Fingerprint=14695981039346656037ull;
    // Four complete competing tiles around the nearest corner. No camera
    // dependence, skipped grants or partially mounted sections.
    bool Prepare(const Verdant::Province::Chart& Layout,const Terra::Province::Ground& Ground,
                 const std::atomic_bool& Cancelled,uint64 Ticket,uint32 Recipe,
                 const std::optional<Terra::Province::Landing::Approach>& Falls,bool Upper=false)
    {
        // Both forests see the same start clearing and the same bank walk
        // before competition. The chart's physical start never moves.
        const auto Focus=Upper ? Verdant::Province::Point{Falls->Look.X,Falls->Look.Y} : Layout.Start;
        if (Upper && (std::abs(Focus.X)>864. || std::abs(Focus.Y)>864. ||
            std::max(std::abs(Focus.X-Layout.Start.X),std::abs(Focus.Y-Layout.Start.Y))<256.)) return true;
        const uint64 Prior=Falls ? 0x535652590200ull+2*Falls->Reach+(Falls->Hand>0) : 0x434c45415201ull;
        const Forest::Gate Gate{Layout,Ground,Recipe,Ticket,Prior,
            [&]{return !Cancelled.load() && !IsEngineExitRequested();},
            [&](const Stand::Ticket&,const Stand::Query& Q)->std::optional<bool>{
                if (!Falls) return true;
                const auto& S=*Falls;
                const auto& R=Q.Candidate;
                const double X=R.Tree.X-S.Entry.X,Y=R.Tree.Y-S.Entry.Y;
                const double U=S.Look.X-S.Entry.X,V=S.Look.Y-S.Entry.Y;
                const double T=std::clamp((X*U+Y*V)/(U*U+V*V),0.,1.);
                return std::hypot(X-U*T,Y-V*T)>R.HoldM()+1.;
            }};
        Owners=MakeUnique<Forest::Window>();
        if (!Owners->PrepareAt(Gate,Focus)) return false;
        const auto* Proof=Owners->Read(Gate);
        if (!Proof) return false;
        const auto Key=Proof->Key;
        Fingerprint=Proof->Signature;
        const auto Surface=Gate.Source();
        const auto Selection=Art::Bind(*Owners,Gate,Art::Art::Full);
        if (!Selection) return false;
        Wood::M::Mesh Mesh;
        for (unsigned Tile=0;Tile<Forest::Tiles;++Tile)
        {
            const auto* Roster=Owners->Tile(Gate,Tile);
            if (!Roster) return false;
            const auto Batch=Roster->Read();
            const int X=Batch.X,Y=Batch.Y;
            int32 Slots[3]={INDEX_NONE,INDEX_NONE,INDEX_NONE};
            for (unsigned I=0;I<Batch.Rows.size();++I)
            {
                const auto& R=Batch.Rows[I];
                const auto& T=R.Tree;
                const auto B=Batch.Binding(I);
                const auto Serial=Models::Serial(Batch.Models[I]);
                if (!B || *B>=3 || !R.Solid || !Surface.Current(Key)) return false;
                const auto Shape=Frame::Species(T.Form,*B);
                const double Range=std::hypot(T.X-Focus.X,T.Y-Focus.Y);
                const unsigned Lod=Range<18. ? 1u : Range<43. ? 2u : 3u;
                const auto Emitted=Art::Emit(*Owners,Gate,*Selection,*Roster,I,Lod,Mesh);
                if (!Shape || !Emitted || unsigned(Emitted->Material)!=*B) return false;
                const Wood::Basis Basis(R,Serial,X*4,Y*4);
                const uint32 N=uint32(Mesh.Vertices.size()),M=uint32(Mesh.Indices.size());
                if (Vertices+N>640000u || Trees.Num()>=768)
                {
                    UE_LOG(LogTemp,Warning,TEXT("PROVINCE_BUDGET vertices=%u stems=%d"),Vertices+N,Trees.Num()+1);
                    return false;
                }
                int32& Slot=Slots[*B];
                if (Slot==INDEX_NONE || Parts[Slot].Section.ProcVertexBuffer.Num()+int32(N)>65536)
                {
                    Slot=Parts.AddDefaulted();
                    Parts[Slot].X=X;
                    Parts[Slot].Y=Y;
                    Parts[Slot].Binding=*B;
                }
                auto& Section=Parts[Slot].Section;
                auto& V=Section.ProcVertexBuffer;
                auto& F=Section.ProcIndexBuffer;
                if (V.Max()<V.Num()+int32(N)) V.Reserve(FMath::Max(V.Num()+int32(N),2*V.Num()));
                if (F.Max()<F.Num()+int32(M)) F.Reserve(FMath::Max(F.Num()+int32(M),2*F.Num()));
                if (!Wood::Append(Section,Basis,Mesh,{Shape->CrownM,Shape->DepthM,Shape->HeightM})) return false;
                const auto Body=Wood::Axis(Basis.Point(4.,-2.,199.))+FVector(6400.*X,6400.*Y,0.);
                Trees.Add(FTree{T,Serial,Body,Lod,*B,N,M/3,R.Growth.Maturity,R.CrownM});
                ++Count[*B];
                Vertices+=N;
            }
        }
        for (auto& Part:Parts)
        {
            Part.Section.SectionLocalBox=Part.Section.SectionLocalBox.ExpandBy(FVector(53.,53.,9.));
            Part.Section.bEnableCollision=false;
        }
        for (int I=0;I<3;++I) if (Count[I]!=Proof->Bindings[I]) return false;
        return Surface.Current(Key) && Understory(Ground,Focus,Cancelled);
    }

    TArray<FTransform> Field;
    bool Understory(const Terra::Province::Ground& Ground,Verdant::Province::Point Focus,
                    const std::atomic_bool& Cancelled)
    {
        // The meadow follows the *accepted* canopy. Fit the root plane
        // against every intersected metre triangle including the diagonal.
        const Coast::Field Noise{Ground.Seed(),1024.,1.};
        for (int J=-40;J<40;++J)
        {
            if (Cancelled.load()) return false;
            for (int I=-40;I<40;++I)
            {
                const int U=FMath::FloorToInt(Focus.X)+I,V=FMath::FloorToInt(Focus.Y)+J;
                const auto Roll=[&](int Salt){return Coast::Unit(Noise.Seed,U,V,11600+Salt);};
                const double X=U+.06+.88*Roll(0),Y=V+.06+.88*Roll(1);
                const auto S=Ground.Sample(X,Y);
                if (!S || S->Grade>.53 || S->BankM<2.6 || S->CoastM<2.6 || S->ElevationM<.5) continue;
                double Shade=0.;
                bool Base=false;
                for (const auto& Tree:Trees)
                {
                    const double DX=X-Tree.Stem.X,DY=Y-Tree.Stem.Y;
                    const double D2=DX*DX+DY*DY;
                    if (D2<1.44) {Base=true;break;}
                    Shade=FMath::Max(Shade,1.-D2/(Tree.CrownM*Tree.CrownM));
                }
                if (Base) continue;
                const double Green=FMath::Clamp(.22+.53*S->Soil+.42*S->Moisture-.36*S->Bedrock-.46*Shade+
                    .43*Noise.Noise(X,Y,5.,11608),0.,.93);
                if (Roll(2)>=Green) continue;
                const double Scale=.41+.25*Roll(3);
                const double Height=.51+.32*Green+.18*Roll(4);
                const auto Face=Ground.Face(X,Y);
                if (!Face) return false;
                const auto Diff=[&](int A,int B,double Z){return Z-Face->Height(A,B);};
                double Sink=0.,Rise=0.;
                if (!Terra::Contacts::UnitDisc(1024,X,Y,.88*Scale,[&](int A,int B,int D,const Terra::Contacts::Clip& Clip){
                    const auto P=Ground.Face(A+.25*D,B+.25*D);
                    if (!P) return false;
                    const auto Gap=Clip.Range(Diff(A,B,P->A),Diff(A+D,B,P->B),Diff(A,B+D,P->C));
                    Sink=FMath::Max(Sink,-Gap.Lo);
                    Rise=FMath::Max(Rise,Gap.Hi);
                    return true;
                })) return false;
                if (Sink+Rise>.065) continue;
                const FVector Up=FVector((Face->A-Face->B)*Face->Step,(Face->A-Face->C)*Face->Step,1.).GetSafeNormal();
                const FQuat Spin=FQuat(Up,Roll(5)*6.283185307179586)*FQuat::FindBetweenNormals(FVector::UpVector,Up);
                Field.Emplace(Spin,FVector(X*100.,Y*100.,(Face->Height(X,Y)-Sink)*100.-.35)+Up*(6.*Height),
                    FVector(Scale,Scale,Height));
            }
        }
        return !Cancelled.load();
    }

    bool Install(AActor& Host,AIsland& Island,FVector Origin) const
    {
        if (!IsInGameThread() || !IsValid(&Island)) return false;
        if (!Owners) return true;
        UMaterialInstanceDynamic* Wind[3]{};
        static const TCHAR* Names[]={TEXT("M_ProvinceSpruce"),TEXT("M_ProvinceMaple"),TEXT("M_ProvinceBirch")};
        const double Time=Host.GetWorld()->GetTimeSeconds();
        const auto Flow=Island.WindAt(Time);
        const auto Gust=Flow*Verdant::Wildwood::CrownGain(Flow.Size(),Island.CrownFlex);
        for (int32 I=0;I<3;++I)
        {
            if (!Count[I]) continue;
            const auto Path=FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),Names[I],Names[I]);
            auto* Master=LoadObject<UMaterial>(nullptr,*Path);
            if (!Master || Master->GetPathName()!=Path) return false;
            auto* MID=UMaterialInstanceDynamic::Create(Master,&Host);
            if (!MID) return false;
            MID->SetVectorParameterValue(TEXT("Wind"),FLinearColor(Gust.X,Gust.Y,1.f,1.f));
            MID->SetScalarParameterValue(TEXT("Wetness"),Island.GroundWetness(Time));
            Wind[I]=MID;
        }
        for (const auto& Part:Parts)
        {
            auto* Plant=NewObject<UProceduralMeshComponent>(&Host,NAME_None,RF_Transient);
            Plant->SetAbsolute(true,true,true);
            Plant->SetWorldLocation(Origin+FVector(6400.*Part.X,6400.*Part.Y,0.));
            Plant->SetCanEverAffectNavigation(false);
            Plant->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Plant->SetGenerateOverlapEvents(false);
            Plant->SetMaterial(0,Wind[Part.Binding]);
            Plant->SetProcMeshSection(0,Part.Section);
            Plant->RegisterComponent();
            if (!Plant->IsRegistered() || Plant->GetMaterial(0)!=Wind[Part.Binding] ||
                !Plant->GetProcMeshSection(0) || Plant->GetProcMeshSection(0)->ProcVertexBuffer.Num()!=
                Part.Section.ProcVertexBuffer.Num()) return false;
        }
        for (const auto& T:Trees)
        {
            auto* Body=NewObject<UCapsuleComponent>(&Host,NAME_None,RF_Transient);
            Body->SetAbsolute(true,true,true);
            Body->SetWorldLocation(Origin+T.Centre);
            Body->SetCanEverAffectNavigation(false);
            Body->SetGenerateOverlapEvents(false);
            Body->InitCapsuleSize(float(16.*T.Stem.Scale),float(233.5*T.Stem.Scale));
            Body->SetCollisionObjectType(ECC_WorldStatic);
            Body->SetCollisionResponseToAllChannels(ECR_Ignore);
            Body->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
            Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Body->RegisterComponent();
            if (!Body->IsRegistered() || !Body->IsPhysicsStateCreated() ||
                !Body->GetComponentLocation().Equals(Origin+T.Centre,.001)) return false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")))
            {
                const FVector At=Origin+T.Centre;
                FHitResult Hit;
                if (!Host.GetWorld()->LineTraceSingleByChannel(Hit,At+FVector(35.,0.,0.),At,ECC_Pawn) ||
                    Hit.GetComponent()!=Body || FMath::Abs((Hit.ImpactPoint-At).Size()-16.*T.Stem.Scale)>.1)
                {
                    UE_LOG(LogTemp,Warning,TEXT("PROVINCE_TRUNK refused id=%llu"),T.Stem.Id);
                    return false;
                }
                UE_LOG(LogTemp,Display,TEXT("PROVINCE_TREE id=%llu model=%016llx form=%u age=%.4f x=%.4f y=%.4f z=%.4f lod=%u v=%u tris=%u"),
                    T.Stem.Id,T.Model,T.Stem.Form,T.Maturity,T.Stem.X,T.Stem.Y,T.Stem.Z,T.Level,T.Vertices,T.Triangles);
            }
#endif
        }
        if (!Field.IsEmpty() && Island.Grass && Island.GrassOverride &&
            Island.Grass->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/SM_Marram.SM_Marram") &&
            Island.GrassOverride->GetFName()==TEXT("M_StoneGrass"))
        {
            auto* Grass=NewObject<UInstancedStaticMeshComponent>(&Host,NAME_None,RF_Transient);
            Grass->SetAbsolute(true,true,true);
            Grass->SetWorldLocation(Origin);
            Grass->SetCanEverAffectNavigation(false);
            Grass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Grass->SetGenerateOverlapEvents(false);
            Grass->SetStaticMesh(Island.Grass.Get());
            auto* Material=UMaterialInstanceDynamic::Create(Island.GrassOverride.Get(),Grass);
            if (!Material) return false;
            Material->SetVectorParameterValue(TEXT("WindVelocity"),FLinearColor(Flow.X,Flow.Y,0.f));
            Grass->SetMaterial(0,Material);
            Grass->SetCullDistances(4200,6200);
            Grass->AddInstances(Field,false,false,false);
            Grass->RegisterComponent();
            if (!Grass->IsRegistered() || Grass->GetInstanceCount()!=Field.Num()) return false;
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_FIELD patches=%d"),Field.Num());
        }
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_GROVE spruce=%u maple=%u birch=%u recipe=6901 sections=%d vertices=%u stamp=%016llx"),
            Count[0],Count[1],Count[2],Parts.Num(),Vertices,Fingerprint);
        return true;
    }
};
}
