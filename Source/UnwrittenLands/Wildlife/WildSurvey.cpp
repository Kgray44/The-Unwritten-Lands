#include "LivingWilds.h"
#include "WildTravel.h"
#include "WildUnderstory.h"
#include "WildRabbit.h"
#include "WildClimb.h"
#include "WildGlade.h"
#include "Engine/StaticMesh.h"
#include "WildCoveUE.h"
#include "../Hydrology/WaterQuery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/World.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../../../Tests/Wildlife/BeaverWater.h"
#endif

void ALivingWilds::Survey(double Now)
{
    using namespace Wilds;
    using Confluence::EBody;
    const double Start=FPlatformTime::Seconds();
    Census={};
    Census.World=Island->WorldId;
    Census.Terrain=Island->Digest;
    Census.Revision=Island->AuthoredRevision;
    Census.Recipe=Island->Recipe.Version;
    SurveyForestVersion=Island->Recipe.ForestVersion;
    const auto& R=Island->Recipe;
    const Coast::Field Field{uint32(R.Seed),R.Radius,R.Relief};
    const FTransform& Map=Island->GetActorTransform();
    const auto Water=[&](const FVector& P){return Confluence::At(*Island,P);};
    const auto Local=[&](const FVector& P){return Map.InverseTransformPosition(P)*.01;};
    const auto Add=[&](Species Type,FVector P,FVector Course,double Cover)
    {
        const FVector M=Local(P);
        auto& S=Census.Sites.AddDefaulted_GetRef();
        S.Kind=uint8(Type);
        S.Key=Site(Field.Seed,R.Version,Type,FMath::RoundToInt(M.X*10.),FMath::RoundToInt(M.Y*10.));
        S.Origin=P;
        S.Forward=Course.GetSafeNormal2D();
        S.Shelter=float(Cover);
    };
    const auto Separated=[&](Species Type,const FVector& P,double Gap)
    {
        for (const auto& S:Census.Sites)
            if (S.Kind==Type && FVector::DistSquared2D(P,S.Origin)<Gap*Gap) return false;
        return true;
    };
    const bool Trial=R.Version==8;
    TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Batches(Island);
    UHierarchicalInstancedStaticMeshComponent *Trees=nullptr,*Stones=nullptr;
    int32 ShingleBatches=0;
    for (auto* B:Batches)
    {
        // Survey the physical stand even if a visual swap retains some
        // decorative instances of the same spruce mesh.
        if (B->GetStaticMesh()==Island->Spruce && B->IsQueryCollisionEnabled()) Trees=B;
        // Creek shingle reuses the outcrop mesh without query collision.
        // Component enumeration can reverse when a waymark rebuilds the island.
        if (B->GetStaticMesh()!=Island->Boulder) continue;
        if (B->IsQueryCollisionEnabled()) Stones=B;
        else ++ShingleBatches;
    }
    // The mixed stand renders separate crowns. Only its retained query
    // carrier has physical trunks, including when hidden from the camera.
    if (Trial && Island->IsWildwood()) Trees=Island->WildwoodCarrier();
    const auto Creek=Island->TraceCreekCourse();
    if (Trial && (Creek.Num()<2 || !Cove::Ready(*Island,Trees,Stones)))
    {
        if (PendingCove!=Census.World)
            UE_LOG(LogTemp,Display,TEXT("WILDS_COVE waiting for fitted stream and supported physical batches creek=%d trees=%d stones=%d"),
                   Creek.Num(),Trees ? Trees->GetInstanceCount() : 0,Stones ? Stones->GetInstanceCount() : 0);
        Census={};
        return;
    }
    const bool Forest=Trial && !FParse::Param(FCommandLine::Get(),TEXT("NoWildsForest"));
    const bool Expand=Forest && (SurveyForestVersion==1 || SurveyForestVersion==2) && Island->IsWildwood() &&
        !FParse::Param(FCommandLine::Get(),TEXT("NoWildsUnderstory"));
    bUnderstory=Expand;
    const auto* Canopy=Expand ? Island->ReadyCanopy() : nullptr;
    const auto* Valley=Expand ? Island->ReadyValley() : nullptr;
    if (Expand && (!Canopy || !Valley))
    {
        Census={};
        return;
    }
    const auto Habitat=[&](const FVector& P) -> TOptional<SiteConditions>
    {
        if (Trial) return Cove::Habitat(*Island,P,Trees);
        const FVector M=Local(P);
        const auto H=Coast::HabitatAt(Field,M.X,M.Y,M.Z,0.);
        const double Woods=H.Woods*FMath::Clamp(Island->TreeCover*1.5,0.,1.);
        const double Grass=H.Cover*Island->GrassCover;
        const double Food=.38+.44*H.Meadow+.18*H.Cover;
        return SiteConditions{Woods,Grass,Food,.16+.84*Woods,0.,0.,0.,0.,
                              1.-Coast::PathCover(M.X,M.Y),false};
    };

    // Find actual coast beyond the gently graded landing, including islands
    // without a stream. Ignore wave crests for habitat, use only the bed.
    for (int Y:{0,-75,80})
    {
        for (int X=12;X<=int(.88*Field.Radius);X+=5)
        {
            FVector P=Map.TransformPosition(FVector(X*100.,Y*100.,0.));
            double Z;
            if (!Island->FloorAt(P,Z) || Z>-500.) continue;
            P.Z=Map.GetLocation().Z+1310.;
            Add(Gull,P,Map.GetUnitAxis(EAxis::Y),0.);
            break;
        }
    }

    const double AfterCoast=FPlatformTime::Seconds();
    // Perch on the top of a real collision boulder on a forest margin.
    // HISM spatial query avoids enumerating all island trees at arrival.
    if (FParse::Param(FCommandLine::Get(),TEXT("WildsAudit")))
        UE_LOG(LogTemp,Display,TEXT("WILDS_PERCH rocks=%d decorativeBatches=%d trunks=%d"),
               Stones ? Stones->GetInstanceCount() : 0,ShingleBatches,Trees ? Trees->GetInstanceCount() : 0);
    const auto Clear=[&](FVector P,FVector End,double Radius)
    {
        return !GetWorld()->SweepTestByObjectType(P,End,FQuat::Identity,
                   FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(float(Radius)));
    };
    if (Trees && Stones)
    {
        const FVector Center=Map.GetLocation()+FVector(0.,0.,900.);
        TArray<int32> Rocks=Stones->GetInstancesOverlappingSphere(Center,10500.f,true);
        TArray<FVector> Candidates;
        for (int32 Index:Rocks)
        {
            FTransform Rock;
            if (Stones->GetInstanceTransform(Index,Rock,true)) Candidates.Add(Rock.GetLocation());
        }
        Candidates.Sort([Center](const FVector& A,const FVector& B)
        {
            const auto DA=FVector::DistSquared2D(A,Center),DB=FVector::DistSquared2D(B,Center);
            return DA!=DB ? DA<DB : A.X!=B.X ? A.X<B.X : A.Y<B.Y;
        });
        int Perches=0,Checked=0;
        for (FVector P:Candidates)
        {
            if (++Checked>96) break;
            if (Local(P).Z<3. || !Separated(Thrush,P,1550.)) continue;
            const auto Near=Trees->GetInstancesOverlappingSphere(P,850.f,true);
            if (Near.IsEmpty()) continue;
            FHitResult Hit;
            const FVector Rise(0.,0.,280.);
            if (!Stones->LineTraceComponent(Hit,P+Rise,P-Rise,FCollisionQueryParams()) ||
                Hit.ImpactNormal.Z<.68) continue;
            P=Hit.ImpactPoint;
            const auto Conditions=Habitat(P);
            if (!Conditions) continue;
            auto C=*Conditions;
            if (!Trial) C.Trees=FMath::Max(C.Trees,FMath::Min(1.,.23*Near.Num()));
            if (Fitness(Thrush,C)<.065) continue;
            FVector D=(Center-P).GetSafeNormal2D();
            if (!Clear(P+FVector(0,0,35),P+360.*D+FVector(0,0,220),14.)) continue;
            Add(Thrush,P,D,C.Shelter);
            auto& Bird=Census.Sites.Last();
            Bird.Landing=P;
            Bird.NextForage=Now+12.+27.*Unit(Bird.Key);
            if (++Perches==7) break;
        }
    }

    const double AfterPerch=FPlatformTime::Seconds();
    // Seeded forage patches. Sample the near landing first, then the wider
    // meadow. No save data, camera, pawn position or grass streaming state.
    int Butterflies=0, Rabbits=0;
    for (int I=0;I<112 && (Butterflies<7 || Rabbits<3);++I)
    {
        const double X=I<24 ? 3.+15.*Coast::Unit(Field.Seed,I,0,641) :
                               -32.+105.*Coast::Unit(Field.Seed,I,0,641);
        const double Y=(I%2==0?1.:-1.)*(I<24 ? 2.+4.*Coast::Unit(Field.Seed,I,0,642) :
                                               3.+54.*Coast::Unit(Field.Seed,I,0,642));
        FVector P=Map.TransformPosition(FVector(X*100.,Y*100.,0.));
        const auto W=Water(P);
        if (W.Body!=EBody::Dry || W.BedM<2.8) continue;
        P.Z=100.*W.BedM;
        const FVector D=Map.TransformVectorNoScale(FVector(.46,Y>0.?1.:-1.,0.)).GetSafeNormal();
        const auto Conditions=Habitat(P);
        if (!Conditions) continue;
        auto C=*Conditions;
        double Grade=C.Slope;
        for (const auto& J:{FVector(100,0,0),FVector(0,100,0),FVector(-100,0,0),FVector(0,-100,0)})
        {
            const auto Edge=Water(P+J);
            Grade=Edge.Body==EBody::Dry ? FMath::Max(Grade,FMath::Abs(Edge.BedM-W.BedM)) : 1.;
        }
        C.Slope=Grade;
        if (Butterflies<7 && Fitness(Copper,C)>.104 && Separated(Copper,P,660.) &&
            Clear(P+FVector(0.,0.,68.),P+FVector(0.,0.,105.),36.))
        {
            Add(Copper,P,D,C.Shelter);
            ++Butterflies;
        }
        if (Rabbits>=3 || Fitness(Rabbit,C)<.071 || !Separated(Rabbit,P,2300.) ||
            !Separated(Copper,P,180.) || P.Equals(Map.GetLocation(),200.)) continue;
        bool Safe=true;
        FVector Prior=P;
        for (int K=0;K<=15;++K)
        {
            FVector Step=P+20.*K*D;
            const auto Soil=Water(Step);
            Step.Z=Soil.BedM*100.;
            if (Soil.Body!=EBody::Dry || FMath::Abs(Step.Z-Prior.Z)>5. ||
                !Clear(Prior+FVector(0,0,19),Step+FVector(0,0,19),14.))
            { Safe=false; break; }
            Prior=Step;
        }
        if (!Safe) continue;
        const auto Cover=Habitat(Prior);
        if (Cover && Cover->Shelter+Cover->Grass>=C.Shelter+C.Grass-.025)
        {
            Add(Rabbit,P,D,C.Shelter);
            ++Rabbits;
        }
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Trial && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("BeaverWater")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WildsAudit")))
        BeaverWater::Inspect(*GetWorld(),Creek,Census.World,Census.Terrain,Water);
#endif
    const double AfterMeadow=FPlatformTime::Seconds();
    // Prefer the deeper slow-water pockets. Validate the swim envelope,
    // including nose and tail, on the existing carved triangles.
    int Shoals=0, Lanterns=0;
    for (int I=1;I<Creek.Num() && (Shoals<7 || Lanterns<6);++I)
    {
        const FVector D=(Creek[I]-Creek[I-1]).GetSafeNormal2D();
        const FVector Right(-D.Y,D.X,0.);
        if (D.IsNearlyZero()) continue;
        const FVector Mid=(Creek[I]+Creek[I-1])*.5;
        if (Lanterns<6 && Separated(Lantern,Mid,1250.))
        {
            for (double Distance:{270.,-270.,390.,-390.})
            {
                FVector P=Mid+Right*Distance;
                const auto Bank=Water(P);
                if (Bank.Body!=EBody::Dry || Bank.BedM<1.9) continue;
                P.Z=Bank.BedM*100.;
                const auto Conditions=Habitat(P);
                if (!Conditions) continue;
                auto C=*Conditions;
                if (!Trial) C.Water=1.;
                if (Fitness(Lantern,C)<.105) continue;
                Add(Lantern,P,D,C.Shelter);
                ++Lanterns;
                break;
            }
        }
        if (Shoals>=7 || !Separated(Trout,Mid,625.)) continue;
        for (double Offset:{0.,-26.,26.,-53.,53.})
        {
            FVector P=Mid+Offset*Right;
            const auto Pool=Water(P);
            if (Pool.Body!=EBody::Channel || !Pool.DepthMeanEstimateMps ||
                Pool.BedM<1.25 || Pool.DepthM<.145) continue;
            SiteConditions C{};
            C.Depth=Pool.DepthM;
            C.Current=Pool.DepthMeanEstimateMps->Size();
            if (Fitness(Trout,C)<.075) continue;
            bool Fits=true;
            double BestDepth=0.,Retreat=0.;
            for (double Along:{-59.,0.,59.})
            for (double Across:{-32.,0.,32.})
            {
                const auto Edge=Water(P+Along*D+Across*Right);
                if (Edge.Body!=EBody::Channel || Edge.DepthM<.115) Fits=false;
                if (Across==0. && Along!=0. && Edge.DepthM>BestDepth)
                {
                    BestDepth=Edge.DepthM;
                    Retreat=Along>0. ? 14. : -14.;
                }
            }
            if (!Fits || (Trial && !Cove::Pool(*Island,P,Creek.Num()))) continue;
            P.Z=Pool.BedM*100.;
            Add(Trout,P,D,0.);
            auto& School=Census.Sites.Last();
            School.Refuge=float(Retreat);
            const auto Deep=[&](int Along,int Across)
            {
                const auto Q=Water(P+double(Along)*D+double(Across)*Right);
                return Q.Body==EBody::Channel && Q.DepthM>=.12;
            };
            School.UpstreamCm=int16(SwimReach(-1,Deep));
            School.DownstreamCm=int16(SwimReach(1,Deep));
            ++Shoals;
            break;
        }
    }
    const double AfterChannel=FPlatformTime::Seconds();
    FCollisionQueryParams Params;
    if (Trees) Params.AddIgnoredComponent(Trees);
    const auto TryClimber=[&](const FTransform& Tree,FVector Aim,const Understory::Choice* Proposal)
    {
        const auto Base=Tree.GetLocation();
        if (!Separated(Squirrel,Base,1450.) || !Separated(Thrush,Base,240.)) return false;
        const auto Soil=Water(Base);
        if (Soil.Body!=EBody::Dry || FMath::Abs(Soil.BedM*100.-Base.Z)>12.) return false;
        const auto Near=Trees->GetInstancesOverlappingSphere(Base,760.f,true);
        if (Near.Num()<2) return false;
        const auto Conditions=Habitat(Base);
        if (!Conditions) return false;
        const auto& C=*Conditions;
        if (Fitness(Squirrel,C)<.09) return false;
        // Clear the lower bole of rocks or built geometry. Exclude the
        // tree component itself and reject a close second stem by base.
        bool Crowded=false,Neighbor=false;
        for (const int32 Index:Near)
        {
            FTransform Other;
            if (!Trees->GetInstanceTransform(Index,Other,true)) continue;
            const auto D=FVector::DistSquared2D(Base,Other.GetLocation());
            if (D>1. && D<150.*150.) {Crowded=true;break;}
            if (D>=150.*150. && D<=760.*760.) Neighbor=true;
        }
        if (!Neighbor || Crowded || GetWorld()->SweepTestByObjectType(
            Tree.TransformPosition(FVector(4.,-2.,66.)),Tree.TransformPosition(FVector(4.,-2.,128.)),
            FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),
            FCollisionShape::MakeSphere(39.f),Params)) return false;
        const auto LocalAim=Tree.InverseTransformVectorNoScale(Aim);
        const double Front=FMath::Atan2(LocalAim.Y,LocalAim.X);
        const FVector M=Local(Base);
        const uint32 Id=Proposal ? Proposal->Key : Site(Field.Seed,R.Version,Squirrel,FMath::RoundToInt(M.X*10.),FMath::RoundToInt(M.Y*10.));
        const auto StartGrip=Understory::FirstGrip(Id,Front,Proposal!=nullptr);
        if (!StartGrip) return false;
        Add(Squirrel,Base,Aim.GetSafeNormal2D(),C.Shelter);
        auto& Animal=Census.Sites.Last();
        Animal.Key=Id;
        auto& Leg=Animal.Climb.AddDefaulted_GetRef();
        Leg.Tree=Tree;
        Leg.bSharedTrunk=Island->IsWildwood();
        Leg.From=FVector2D(StartGrip->Angle,StartGrip->Height);
        Leg.To=Leg.From;
        Leg.Start=Now;
        Animal.NextForage=Now+1.4+4.5*Unit(Animal.Key);
        return true;
    };
    int Climbers=0,Probes=0;
    if (Forest && Trees && Island->Spruce && Island->Spruce->GetFName()==TEXT("SM_FirNanite"))
    {
        const FVector Center=Map.GetLocation()+FVector(0.,0.,830.);
        TArray<FTransform> Stands;
        for (const int32 Index:Trees->GetInstancesOverlappingSphere(Center,8000.f,true))
        {
            FTransform Tree;
            if (!Trees->GetInstanceTransform(Index,Tree,true) || Tree.GetScale3D().GetMin()<.8 ||
                Tree.GetScale3D().GetMax()>1.85) continue;
            Stands.Add(Tree);
        }
        Stands.Sort([Center](const FTransform& A,const FTransform& B)
        {
            const auto LA=A.GetLocation(),LB=B.GetLocation();
            const double DA=FVector::DistSquared2D(LA,Center),DB=FVector::DistSquared2D(LB,Center);
            return DA!=DB ? DA<DB : LA.X!=LB.X ? LA.X<LB.X : LA.Y<LB.Y;
        });
        for (const auto& Tree:Stands)
        {
            if (Probes>=96 || Climbers>=5) break;
            ++Probes;
            if (TryClimber(Tree,Center-Tree.GetLocation(),nullptr)) ++Climbers;
        }
    }
    const double AfterClimb=FPlatformTime::Seconds();
    const auto TryFamily=[&](FVector P,double Direction,double Shelter,const Understory::Choice* Proposal)
    {
        const FVector Course(FMath::Cos(Direction),FMath::Sin(Direction),0.);
        const auto HerdPositions=Herd::AtGlade({P.X*.01,P.Y*.01},Direction);
        FVector Positions[Herd::Size];
        bool Fits=true;
        for (int K=0;K<Herd::Size && Fits;++K)
        {
            const auto At=HerdPositions[K];
            auto& Foot=Positions[K];
            Foot=FVector(100.*At.X,100.*At.Y,P.Z);
            Fits=GladeFit(*GetWorld(),*Island,Foot,Foot,Now,Course);
            if (Fits && Proposal)
            {
                FVector Step=Foot+120.*Course;
                Fits=GladeFit(*GetWorld(),*Island,Foot,Step,Now,Course);
            }
        }
        if (!Fits) return false;
        Add(Deer,P,Course,Shelter);
        auto& Group=Census.Sites.Last();
        if (Proposal) Group.Key=Proposal->Key;
        Group.FeedingCenter=P;
        Group.NextForage=Now+3.+Unit(Group.Key)*3.;
        for (int K=0;K<Herd::Size;++K)
        {
            auto& D=Group.Herd.AddDefaulted_GetRef();
            D.From=Positions[K];
            D.To=D.From;
            D.Yaw=float(Course.Rotation().Yaw);
        }
        return true;
    };
    int Families=0,CheckedPatches=0;
    if (Forest && Trees)
    {
        // Search the forest edge in island space. The first ring is
        // approachable on foot. Never use a camera or a pawn as a seed.
        for (int I=0;I<76 && CheckedPatches<12;++I)
        {
            const auto Clearing=Herd::Glade(Field.Seed,I);
            const double X=Clearing.Location.X,Y=Clearing.Location.Y;
            FVector P=Map.TransformPosition(FVector(X*100.,Y*100.,0.));
            const auto Soil=Water(P);
            if (Soil.Body!=EBody::Dry || Soil.BedM<3.2 ||
                !Separated(Rabbit,P,600.)) continue;
            P.Z=100.*Soil.BedM;
            // Crown bounds can overlap a clearing even when every
            // physical root is far outside the forest edge.
            bool AtEdge=false;
            for (int32 Index:Trees->GetInstancesOverlappingSphere(P,1400.f,true))
            {
                FTransform Tree;
                if (Trees->GetInstanceTransform(Index,Tree,true) &&
                    FVector::DistSquared2D(P,Tree.GetLocation())<=1400.*1400.) {AtEdge=true;break;}
            }
            if (!AtEdge) continue;
            const auto Conditions=Habitat(P);
            if (!Conditions) continue;
            const auto& C=*Conditions;
            if (Fitness(Deer,C)<.075) continue;
            ++CheckedPatches;
            const double Direction=Clearing.Heading+FMath::DegreesToRadians(Map.Rotator().Yaw);
            if (!TryFamily(P,Direction,C.Shelter,nullptr)) continue;
            ++Families;
            break;
        }
    }
    const double AfterGlade=FPlatformTime::Seconds();
    if (Expand && Trees && Canopy && Valley)
    {
        const auto Accept=[&](const Understory::Range& Range,const Understory::Choice& Choice)
        {
            const auto Type=Range.Kind;
            const auto& Stem=Choice.Tree;
            FVector P=Map.TransformPosition(FVector(Choice.X,Choice.Y,Stem.Z)*100.);
            for (const auto& S:Census.Sites)
                if (S.Key==Choice.Key || !Understory::Spaced(Type,Range.SpacingM,Species(S.Kind),
                    FVector::DistSquared2D(P,S.Origin)*.0001)) return false;

            const double Direction=Choice.Heading+FMath::DegreesToRadians(Map.Rotator().Yaw);
            const FVector Aim(FMath::Cos(Direction),FMath::Sin(Direction),0.);
            if (Type==Squirrel)
            {
                // Resolve the nominated physical root, never a draw index.
                // Parent order includes decorative trees absent from this HISM.
                for (const int32 Index:Trees->GetInstancesOverlappingSphere(P,150.f,true))
                {
                    FTransform Tree;
                    if (Trees->GetInstanceTransform(Index,Tree,true) && Tree.IsValid() &&
                        Tree.GetLocation().Equals(P,1.) &&
                        Tree.GetScale3D().Equals(FVector(Stem.Scale),.001))
                        return TryClimber(Tree,Aim,&Choice);
                }
                return false;
            }
            const auto Soil=Water(P);
            if (Soil.World!=Census.World || Soil.Body!=EBody::Dry || Soil.BedM<3.2) return false;
            P.Z=Soil.BedM*100.;
            const auto C=Habitat(P);
            if (!C || !Understory::Fits(Type,*C)) return false;
            if (Type==Deer) return TryFamily(P,Direction,C->Shelter,&Choice);

            // The same full-width dry corridor as a live escape. Aim into
            // real shade, stopping short of the accepted tree's trunk.
            const FVector Cover=P+Aim*(100.*Understory::RefugeM);
            if (!RefugeFit(*GetWorld(),*Island,P,Cover,Now)) return false;
            Add(Rabbit,P,Aim,C->Shelter);
            auto& Resident=Census.Sites.Last();
            Resident.Key=Choice.Key;
            if (SurveyForestVersion==2)
            {
                // The lane already passed the same full-width contact
                // check as a live hop. Offer its ground lip, never a cut.
                const auto Opening=P+Aim*(100.*Warren::Reach);
                const auto Lip=Water(Opening);
                if (Lip.World==Census.World && Lip.Body==EBody::Dry)
                {
                    const auto Ground=Local(FVector(Opening.X,Opening.Y,100.*Lip.BedM));
                    const auto Outward=Map.InverseTransformVectorNoScale(-Aim).GetSafeNormal2D();
                    Resident.Den.Home=Warren::Offer(SurveyForestVersion,Census.Terrain,Stem.Id,
                        Choice.Key,Ground.X,Ground.Y,Ground.Z,Outward.X,Outward.Y);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("WarrenSigns")))
                        Resident.FeedingSite=Resident.Den.Home.Id;
#endif
                }
            }
            return true;
        };
        const auto Extra=Understory::Visit(SurveyForestVersion,R.Version,*Valley,*Canopy,Accept);
        if (FParse::Param(FCommandLine::Get(),TEXT("WildsAudit")))
        {
            for (const auto& S:Census.Sites)
            {
                const auto& M=S.Den.Home;
                if (M.Id)
                    UE_LOG(LogTemp,Display,TEXT("WILDS_MOUTH id=%llu tree=%llu key=%u lip=%.4f,%.4f,%.4f out=%.6f,%.6f"),
                        uint64(M.Id),uint64(M.TreeId),M.Key,M.X,M.Y,M.Z,M.OutX,M.OutY);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("WILDS_UNDERSTORY digest=%08x parents=%d families=%d/%d/%d refuges=%d/%d/%d climbers=%d/%d/%d probes=%d cost_ms=%.3f"),
            Census.Terrain,int(Canopy->Count()),Extra.Families[0],Extra.Families[1],Extra.Families[2],
            Extra.Refuges[0],Extra.Refuges[1],Extra.Refuges[2],Extra.Climbers[0],Extra.Climbers[1],
            Extra.Climbers[2],Extra.Probes,1000.*(FPlatformTime::Seconds()-AfterGlade));
    }
    if (Trial)
    {
        // Do not publish a mixed snapshot after a world or producer change.
        if (!AdmitsHabitat(*Island) || Island->WorldId!=Census.World ||
            Island->Digest!=Census.Terrain || Island->Recipe.Version!=Census.Recipe ||
            Island->AuthoredRevision!=Census.Revision || Island->Recipe.ForestVersion!=SurveyForestVersion ||
            (Expand && (Canopy!=Island->ReadyCanopy() || Valley!=Island->ReadyValley())))
        {
            Census={};
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("WILDS_FOREST digest=%08x enabled=%d squirrels=%d families=%d probes=%d patches=%d climb_ms=%.3f glade_ms=%.3f"),
               Census.Terrain,int(Forest),Climbers,Families,Probes,CheckedPatches,
               1000.*(AfterClimb-AfterChannel),1000.*(AfterGlade-AfterClimb));
        UE_LOG(LogTemp,Display,TEXT("WILDS_COVE digest=%08x recipe=%d fitted=%d shoals=%d lanterns=%d rabbits=%d copper=%d"),
               Census.Terrain,Census.Recipe,Creek.Num(),Shoals,Lanterns,Rabbits,Butterflies);
    }
    const double End=FPlatformTime::Seconds();
    UE_LOG(LogTemp,Display,TEXT("WILDS_SURVEY groups=%d creek=%d cost_ms=%.3f clock=%.2f coast_ms=%.3f perch_ms=%.3f meadow_ms=%.3f channel_ms=%.3f"),
           Census.Sites.Num(),Creek.Num(),1000.*(End-Start),Now,1000.*(AfterCoast-Start),
           1000.*(AfterPerch-AfterCoast),1000.*(AfterMeadow-AfterPerch),1000.*(AfterChannel-AfterMeadow));
    if (FParse::Param(FCommandLine::Get(),TEXT("WildsAudit")))
        for (const auto& S:Census.Sites)
            UE_LOG(LogTemp,Display,TEXT("WILDS_SITE kind=%d p=%s forward=%s"),
                   int32(S.Kind),*S.Origin.ToString(),*S.Forward.ToString());
}
