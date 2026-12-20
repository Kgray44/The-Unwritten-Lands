#pragma once
#include "SurveyForest.h"
#include "../../Verdant/Aesthetica/FallFacet.h"
#include "../../Verdant/Terra/ProvinceTalus.h"
#include "../../Verdant/Terra/ProvinceGrassRows.h"

namespace WayfinderII::SurveyHost
{
namespace Crag=Terra::Province::Crag;
struct FCragLayer
{
    FProcMeshSection Section;
    TArray<Crag::Block> Blocks;
    bool Talus=false,Bedding=false;
    int Left=0,Right=0,Pieces=0;
    double Peak=0.;
    uint64 Signature=14695981039346656037ull;

    template<class Keep>
    bool Prepare(const Terra::Province::Ground& Ground,const Terra::Province::Survey::Grid& Grid,
        const FSurveyGrove& Grove,const FSurveyGrove& Bank,bool UseTalus,bool UseBedding,const Keep& Current)
    {
        if (!Grid.Fall || FParse::Param(FCommandLine::Get(),TEXT("NoProvinceCrags"))) return true;
        Talus=UseTalus;
        Bedding=UseBedding && Talus;
        const auto& Site=*Grid.Fall;
        const auto Channel=Ground.Course(Site.Reach);
        const auto& Lip=Channel[Site.Drop.Upper];
        const Crag::Stratum Bed{Lip.X,Lip.Y,Lip.StageM,Lip.StageM-Channel[Site.Drop.Lower].StageM};
        Crag::GrassRows Grass(Grove.Field.Num()+Bank.Field.Num());
        for (const auto* Area:{&Grove,&Bank})
        {
            if (!Current()) return false;
            for (const auto& F:Area->Field)
            {
                const auto P=F.TransformPosition(FVector(0.,0.,-6.))*.01;
                if (!Grass.Add(P.X,P.Y,.88*F.GetScale3D().X+.02)) return false;
            }
        }
        Grass.Seal();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("ProvinceRockAudit"));
        int32 Queries=0;
        bool Matched=true;
#endif
        const auto Clear=[&](const Crag::Block& Block){
            for (const auto* Area:{&Grove,&Bank})
            {
                for (const auto& T:Area->Trees)
                    if (Crag::Touches(Block,T.Stem.X,T.Stem.Y,T.CrownM+.06)) return false;
                if (Area->Lower)
                    for (const auto& R:Area->Lower->Read())
                        if (Crag::Touches(Block,R.Pose.Pivot.X,R.Pose.Pivot.Y,R.RadiusM+.06)) return false;
                for (unsigned J=0;J<Area->Portrait.Count;++J)
                {
                    const auto& Frame=Area->Portrait.Views[J];
                    if (Crag::Touches(Block,Frame.X,Frame.Y,.85)) return false;
                }
            }
            const bool Free=Grass.Clear(Block);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Audit)
            {
                ++Queries;
                bool All=true;
                for (const auto* Area:{&Grove,&Bank})
                    for (const auto& F:Area->Field)
                    {
                        const auto P=F.TransformPosition(FVector(0.,0.,-6.))*.01;
                        if (Crag::Touches(Block,P.X,P.Y,.88*F.GetScale3D().X+.02)) All=false;
                    }
                if (Free!=All) Matched=false;
            }
#endif
            return Free;
        };
        const auto Position=[](Crag::Point P){return FVector(P.X,P.Y,P.Z)*100.;};
        Section.bEnableCollision=true;
        auto& V=Section.ProcVertexBuffer;
        auto& I=Section.ProcIndexBuffer;
        bool Good=true;
        int32 AlignedLeft=0,AlignedRight=0;
        const auto Add=[&](const Crag::Block& Block,bool Loose=false){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (!Loose && FParse::Param(FCommandLine::Get(),TEXT("ProvinceRockAudit")))
                UE_LOG(LogTemp,Display,TEXT("RIB %u %u %d %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g"),
                    unsigned(Ground.Seed()),Block.Key,Block.Side,Block.Centre.X,Block.Centre.Y,Block.Centre.Z,
                    Block.AxisX,Block.AxisY,Block.HalfLength,Block.HalfWidth,Block.Height);
#endif
            Blocks.Add(Block);
            if (Loose) ++Pieces;
            else if (Block.Side>0) ++Left;
            else ++Right;
            Peak=FMath::Max(Peak,Block.Height);
            const auto Face=[&](Crag::Point A,Crag::Point B,Crag::Point C,double Tone){
                const FVector X=Position(A),Y=Position(B),Z=Position(C);
                const auto Normal=FVector::CrossProduct(Y-X,Z-X).GetSafeNormal();
                const auto Binding=Verdant::Aesthetica::FallFacet::Bind(Normal.X,Normal.Y,Normal.Z,
                    .01*FMath::Min3(X.Z,Y.Z,Z.Z));
                const auto Axis=Binding ? FVector(Binding->Tx,Binding->Ty,Binding->Tz) : (Y-X).GetSafeNormal();
                if (!Axis.IsNormalized() || !Normal.IsNormalized()) {Good=false;return;}
                const float Light=float(Tone);
                const FColor Grey=FLinearColor(.13f*Light,.115f*Light,.102f*Light,0.f).ToFColor(false);
                // The outward geometric cross is CCW. UE fronts use the
                // opposite winding. Keep each plane's exact hard normal.
                for (const auto P:{X,Z,Y})
                {
                    FProcMeshVertex Vertex;
                    Vertex.Position=P;
                    for (const double Coord:{P.X,P.Y,P.Z})
                        Signature=(Signature^uint64(FMath::RoundToInt64(Coord*10.)))*1099511628211ull;
                    Vertex.Normal=Normal;
                    Vertex.Tangent=FProcMeshTangent(Axis,Binding && Binding->FlipY);
                    Vertex.Color=Grey;
                    Vertex.UV0=FVector2D(P.X,P.Z)*.005;
                    Vertex.UV1=FVector2D(0.,Binding ? Binding->BankY : 0.);
                    Section.SectionLocalBox+=P;
                    I.Add(V.Add(Vertex));
                }
            };
            if (Loose) Crag::Shard(Block,Face);
            else if (Crag::Fracture(Block,Face,Talus,Bedding ? &Bed : nullptr))
            {
                if (Block.Side>0) ++AlignedLeft;
                else ++AlignedRight;
            }
        };
        if (!Crag::Build(Ground,Grid,Current,Clear,Add) || !Good) return false;
        const int Parents=Blocks.Num();
        if (Talus)
        {
            Blocks.Reserve(4*Parents);
            for (int K=0;K<Parents;++K)
            {
                if (!Current()) return false;
                const auto Parent=Blocks[K];
                Crag::Fragments(Ground,Grid,Parent,[&](const Crag::Block& B){
                    const double R=Crag::Radius(B);
                    for (const auto& Other:Blocks)
                        if (Crag::Touches(Other,B.Centre.X,B.Centre.Y,R+.02)) return false;
                    return Clear(B);
                },[&](const Crag::Block& B){Add(B,true);});
            }
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Audit)
        {
            if (Bedding)
                UE_LOG(LogTemp,Display,TEXT("PROVINCE_BED_LAYER seed=%u left=%d right=%d stamp=%016llx"),
                    unsigned(Ground.Seed()),AlignedLeft,AlignedRight,Signature);
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_ROCK_GRASS seed=%u roots=%d queries=%d matched=%d"),
                unsigned(Ground.Seed()),Grove.Field.Num()+Bank.Field.Num(),Queries,int(Matched));
            if (!Matched) return false;
        }
#endif
        return Good && Current() && I.Num()==420*Parents+126*Pieces;
    }

    bool Mount(AActor& Host,FVector Origin,UMaterialInterface* Surface,
               TWeakObjectPtr<UProceduralMeshComponent>& InstalledBody) const
    {
        if (!Left && !Right) return true;
        if (!Surface) return false;
        auto* Rock=NewObject<UProceduralMeshComponent>(&Host,NAME_None,RF_Transient);
        Rock->SetAbsolute(true,true,true);
        Rock->SetWorldLocation(Origin);
        Rock->SetCanEverAffectNavigation(false);
        Rock->SetGenerateOverlapEvents(false);
        Rock->SetCollisionObjectType(ECC_WorldStatic);
        Rock->SetCollisionResponseToAllChannels(ECR_Ignore);
        for (auto Channel:{ECC_Pawn,ECC_Camera,ECC_Visibility}) Rock->SetCollisionResponseToChannel(Channel,ECR_Block);
        Rock->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Rock->bUseAsyncCooking=false;
        Rock->bUseComplexAsSimpleCollision=true;
        Rock->SetMaterial(0,Surface);
        Rock->SetProcMeshSection(0,Section);
        Rock->RegisterComponent();
        const auto* Installed=Rock->GetProcMeshSection(0);
        const bool Ready=Rock->IsRegistered() && Rock->IsPhysicsStateCreated() && Rock->GetMaterial(0)==Surface &&
            Rock->GetComponentLocation().Equals(Origin,.001) && Installed && Installed->bEnableCollision &&
            Installed->ProcIndexBuffer==Section.ProcIndexBuffer;
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_CRAG left=%d right=%d faces=%d height=%.3f ready=%d stamp=%016llx"),
            Left,Right,Section.ProcIndexBuffer.Num()/3,Peak,int(Ready),Signature);
        if (Talus) UE_LOG(LogTemp,Display,TEXT("PROVINCE_TALUS pieces=%d faces=%d stamp=%016llx"),
            Pieces,Pieces*42,Signature);
        if (Ready) InstalledBody=Rock;
        return Ready;
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    void Inspect(APlayerController& PC,UProceduralMeshComponent* Rock) const
    {
        int X=0,Y=0;
        PC.GetViewportSize(X,Y);
        if (X<=0 || Y<=0 || !Rock || !Rock->IsRegistered() || !Rock->IsPhysicsStateCreated()) return;
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(PC.GetPawn());
        Params.bReturnFaceIndex=Talus;
        int Rays=0,Hits=0,Upright=0,Debris=0,Unknown=0;
        const int32 Start=140*(Left+Right);
        const auto* Sheet=Rock->GetProcMeshSection(0);
        if (!Sheet) return;
        // Compare the same unshifted triangles to the mounted faces.
        // Only count sightlines where the first collision agrees with
        // the installed render triangle and that triangle changed.
        TBitArray<> Changed;
        TSet<int32> SeenBeds;
        int32 ChangedHits=0;
        if (Bedding)
        {
            if (Sheet->ProcIndexBuffer.Num()<Start*3 || Blocks.Num()<Left+Right) return;
            for (int32 K=0;K<Left+Right;++K)
                Crag::Fracture(Blocks[K],[&](Crag::Point A,Crag::Point B,Crag::Point C,double){
                    bool Moved=false;
                    int32 Offset=Changed.Num()*3;
                    for (const auto P0:{A,C,B})
                    {
                        const auto& At=Sheet->ProcVertexBuffer[Sheet->ProcIndexBuffer[Offset++]].Position;
                        if (At.X!=P0.X*100. || At.Y!=P0.Y*100. || FMath::Abs(At.Z-P0.Z*100.)>52.001)
                            ++Unknown;
                        Moved|=FMath::Abs(At.Z-P0.Z*100.)>.1;
                    }
                    Changed.Add(Moved);
                },true);
            if (Changed.Num()!=Start) return;
        }
        TSet<int32> Visible;
        double Nearest=1.e6;
        for (int I=0;I<57;++I)
        for (int J=0;J<32;++J)
        {
            FVector P,D;
            if (!PC.DeprojectScreenPositionToWorld(float((I+.5)*X/57.),float((J+.5)*Y/32.),P,D)) continue;
            ++Rays;
            FHitResult Hit;
            if (PC.GetWorld()->LineTraceSingleByChannel(Hit,P,P+D*7500.,ECC_Pawn,Params) &&
                Hit.GetComponent()==Rock)
            {
                ++Hits;
                Upright+=int(FMath::Abs(Hit.ImpactNormal.Z)<.34);
                Nearest=FMath::Min(Nearest,double(Hit.Distance));
                if (!Talus) continue;
                // Only name a fragment if the reported collision triangle
                // also contains the contact on the actual render section.
                const int32 Face=Hit.FaceIndex;
                if (Face<0 || Face>=Sheet->ProcIndexBuffer.Num()/3) { ++Unknown; continue; }
                const auto Corner=[&](int32 J){
                    return Sheet->ProcVertexBuffer[Sheet->ProcIndexBuffer[3*Face+J]].Position;
                };
                const FVector At=Rock->GetComponentTransform().InverseTransformPosition(Hit.ImpactPoint);
                const FVector Closest=FMath::ClosestPointOnTriangleToPoint(At,Corner(0),Corner(1),Corner(2));
                if (FVector::DistSquared(At,Closest)>.01) { ++Unknown; continue; }
                if (Face>=Start)
                {
                    ++Debris;
                    Visible.Add((Face-Start)/42);
                }
                else if (Bedding && Changed[Face])
                {
                    ++ChangedHits;
                    SeenBeds.Add(Face/140);
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_CRAG_VIEW rays=%d rock=%d steep=%d near_cm=%.1f"),
            Rays,Hits,Upright,Nearest);
        if (Bedding)
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_BED_VIEW hits=%d blocks=%d stamp=%016llx"),
                ChangedHits,SeenBeds.Num(),Signature);
        if (Talus)
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_TALUS_VIEW hits=%d pieces=%d unknown=%d stamp=%016llx"),
                Debris,Visible.Num(),Unknown,Signature);
    }
#endif
};
}
