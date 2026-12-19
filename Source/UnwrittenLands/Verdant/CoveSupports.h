#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Biosphere/CoveSurveyUE.h"
#include "Biosphere/WestStand.h"
#include "Misc/Crc.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace Verdant
{
// Freeze the stand and sample the existing post-carve floor while the pilot
// still owns its ticket. This is only the stand side of the detail survey.
// It grants neither external occupancy coverage nor a change to the floor.
struct FCoveSupports
{
    using FArea=Terra::Valley::Cove::BoundarySurvey;
    using FSupportKey=Biosphere::Regional::SurveyKey;
    Biosphere::Regional::CoveCapture Capture;
    std::unique_ptr<const Biosphere::Regional::CoveSurvey> Mask;
    TWeakObjectPtr<UGenesisTerrain> Surface;
    FString Geometry;
    FSupportKey Bound{};
    TArray<Terra::Valley::Cove::FloorContact> Samples;
    int32 Wet=0,Visits=0;
    double Peak=0.,Total=0.,Delta=0.;

    template<class Scene>
    Biosphere::Regional::SurveyStage Advance(const Scene& S,const Biosphere::Regional::FPilot& Pilot,
        const Biosphere::Regional::PilotBatch& Batch,uint64 Serial,bool Cleared,double Start)
    {
        using namespace Biosphere::Regional;
        using namespace Terra::Valley::Cove;
        const auto* Island=S.Owner.Get();
        auto* Mesh=Island->template FindComponentByClass<UGenesisTerrain>();
        const auto* Section=Mesh ? Mesh->GetProcMeshSection(0) : nullptr;
        const auto* PC=Island->GetWorld()->GetFirstPlayerController();
        const auto* Pawn=PC ? PC->GetCharacter() : nullptr;
        const auto* Move=Pawn ? Pawn->GetCharacterMovement() : nullptr;
        if (!Move || !Section || !Mesh->IsRegistered() || !Section->bEnableCollision ||
            Mesh->GeometryKey.IsEmpty() || !Mesh->GetComponentTransform().Equals(Island->GetActorTransform()) ||
            !Opening110(Batch) || !Cleared || S.ReviewReefs || S.UseWalk || S.UsePlants)
            return SurveyStage::Rejected;

        const double Grade=FMath::Tan(FMath::DegreesToRadians(double(Move->GetWalkableFloorAngle())));
        const uint32 GeometryRevision=FCrc::StrCrc32(*Mesh->GeometryKey);
        const Permit Base{{Trial,Batch.Input.World,1,1,Terra::Valley::DetailRevision,Grade},
            GeometryRevision,Section->ProcVertexBuffer.Num(),Section->ProcIndexBuffer.Num(),false,false};
        // Original art, both rock batches, frozen counts and exclusive pilot
        // are checked by the caller on every visit. Meadow is external.
        const FSupportKey Live{Batch.Input,Base,Serial,Batch.Input.Edits,true,true};
        if (!Live.Valid()) return SurveyStage::Rejected;
        if (!Bound.BuildToken)
        {
            Bound=Live;
            Surface=Mesh;
            Geometry=Mesh->GeometryKey;
            Samples.Reserve(FArea::Samples);
        }
        if (!Bound.Matches(Live) || Surface.Get()!=Mesh || Geometry!=Mesh->GeometryKey)
            return SurveyStage::Rejected;
        const double Begin=FPlatformTime::Seconds();
        ++Visits;
        if (!Mask)
        {
            const auto State=AdvanceCoveSurvey(Capture,Live,Pilot,S,Cleared);
            if (State==SurveyStage::Ready) Mask=Capture.Take(Live);
            if (State!=SurveyStage::Pending && !Mask) return SurveyStage::Rejected;
        }
        else
        {
            if (!Mask->Resolve(Live)) return SurveyStage::Rejected;
            const auto Origin=Island->GetActorTransform();
            for (int k=0;k<96 && Samples.Num()<FArea::Samples;++k)
            {
                if (k%8==0 && FPlatformTime::Seconds()-Start>.00085) break;
                const int X=FArea::Left+Samples.Num()%FArea::Side;
                const int Y=FArea::Bottom+Samples.Num()/FArea::Side;
                const auto P=Origin.TransformPosition(FVector(100.*X,100.*Y,0.));
                const auto Contact=Confluence::AtReach(*Island,P);
                double Floor=0.;
                if (Contact.World!=Island->WorldId || Contact.Body==Confluence::EBody::Outside ||
                    !Island->FloorAt(P,Floor) || !FMath::IsFinite(Floor)) return SurveyStage::Rejected;
                const double Bed=Origin.InverseTransformPosition(FVector(P.X,P.Y,Contact.BedM*100.)).Z;
                if (!FMath::IsFinite(Bed) || FMath::Abs(Bed-Floor)>1.e-6) return SurveyStage::Rejected;
                Delta=FMath::Max(Delta,FMath::Abs(Bed-Floor));
                const bool Dry=Contact.Body==Confluence::EBody::Dry;
                // This particular collar can see moving swash but never the creek.
                // Use the same local inland cutoff as AIsland::SampleGround.
                if (!Dry)
                {
                    if (Contact.Body!=Confluence::EBody::Coast || Floor>=120.)
                        return SurveyStage::Rejected;
                    ++Wet;
                }
                Samples.Add(FloorContact{X,Y,Floor,Dry ? ContactKind::Dry : ContactKind::Wet});
            }
        }
        const double Ms=1000.*(FPlatformTime::Seconds()-Begin);
        Peak=FMath::Max(Peak,Ms);
        Total+=Ms;
        if (Visits>160) return SurveyStage::Rejected;
        return Samples.Num()==FArea::Samples ? SurveyStage::Ready : SurveyStage::Pending;
    }

    void Report() const
    {
        if (!Mask || Samples.Num()!=FArea::Samples) return;
        const auto Boxes=Mask->Resolve(Bound);
        if (!Boxes) return;
        const uint32 Shape=FCrc::MemCrc32(Boxes->data(),int32(Boxes->size_bytes()));
        uint32 FloorHash=0,WaterHash=0;
        for (const auto& P:Samples)
        {
            FloorHash=FCrc::MemCrc32(&P.FloorCm,sizeof(P.FloorCm),FloorHash);
            WaterHash=FCrc::MemCrc32(&P.Kind,sizeof(P.Kind),WaterHash);
            if (P.Kind==Terra::Valley::Cove::ContactKind::Wet)
            {
                UE_LOG(LogTemp,Display,TEXT("COVE_SWASH x=%d y=%d floor_cm=%.17g"),P.X,P.Y,P.FloorCm);
            }
        }
        const auto& N=Mask->Counts();
        UE_LOG(LogTemp,Display,TEXT("COVE_SUPPORTS stand_only=1 read=%d stones=%d trunks=%d retained=%d scarps=%d trees=%d herbs=%d contacts=%d wet=%d max_cm=%.10f grade=%.8f boxes=%d shape=%08x floor=%08x water=%08x visits=%d work_ms=%.4f peak_ms=%.4f"),
            N.Read,N.Rocks,N.Trunks,N.Retained,N.Scarps,N.Trees,N.Herbs,Samples.Num(),Wet,Delta,
            Bound.Permit.Key.WalkGrade,int32(Boxes->size()),Shape,FloorHash,WaterHash,Visits,Total,Peak);
    }
};
}
#endif
