// Standalone only. Late saplings respect all existing plants. An early
// cohort is sealed before regeneration. Neither cohort becomes a parent.
struct FYoungTrial
{
    TArray<FSoftObjectPath> Paths;
    struct FOffers
    {
        TUniquePtr<W::Rights> Rights;
        TUniquePtr<W::CanopyLayer> Layer;
        double Ms=0.;
    };
    TFuture<TSharedPtr<FOffers>> Offers;
    TUniquePtr<W::Rights> Retained;
    TUniquePtr<W::CanopyLayer> Plan;
    TSharedPtr<const W::BeltMix> Stand;
    TArray<FTransform> Poses[3];
    TWeakObjectPtr<Batch> Groups[3];
    TWeakObjectPtr<UPrimitiveComponent> LanternArt[3];
    int Next=0,Ticks=0;
    const bool Layered=Wildwood::LayeredTrees();
    uint64 Ids=14695981039346656037ull;

    bool Reserved=false;
    unsigned Closed=0;
    int Count=0;

    template<class State>
    static W::GapSaplings::Right Check(State& S,const FLayer& Owner,const W::GapSaplings::Row& Row,double Edge)
    {
        auto* A=S.Owner.Get();
        using G=W::GapSaplings;
        const auto& P=Row.Plant;
        for (const auto& V:Owner.Large)
            if (FMath::Square(P.X-V.X)+FMath::Square(P.Y-V.Y)<=FMath::Square(Edge+V.Z)) return G::Right::Closed;
        const double Z=S.Ground(P.X,P.Y);
        if (!FMath::IsFinite(Z)) return G::Right::Unknown;
        if (FMath::Abs(P.Z-Z)>.0001 || Z<=1.20+.52*Edge || S.OnStone(P.X,P.Y,Edge) ||
            S.Floodplain(P.X,P.Y,Z)) return G::Right::Closed;
        const FVector Local=FVector(P.X,P.Y,Z)*100.;
        if (!A->SupportsRootCone(FTransform(Local-FVector(0.,0.,.1)),100.*Edge,1.)) return G::Right::Closed;
        const auto Sample=Confluence::At(*A,S.Origin.TransformPosition(Local));
        if (Sample.World!=S.World) return G::Right::Unknown;
        return Sample.Body==Confluence::EBody::Dry ? G::Right::Open : G::Right::Closed;
    }

    bool Prepare(std::span<const W::GapSaplings::Row> Rows,unsigned Rejected)
    {
        if (Count || Rows.empty()) return false;
        for (const auto& Row:Rows)
        {
            const auto& P=Row.Plant;
            const auto* Form=Arbor::Midstory::Find(P.Form);
            if (!Form) return false;
            const int Index=int(Form-Arbor::Midstory::Forms);
            Poses[Index].Emplace(FRotator(0.,P.Yaw,0.),FVector(P.X,P.Y,P.Z)*100.,FVector(P.Scale));
            Ids=(Ids^P.Id)*1099511628211ull;
            Ids=(Ids^P.Form)*1099511628211ull;
        }
        Count=int(Rows.size());
        Closed=Rejected;
        return true;
    }

    void Show(TArray<TWeakObjectPtr<Batch>>& Visible)
    {
        for (int I=0;I<3;++I)
        {
            auto& Ref=Groups[I];
            Ref->SetVisibility(true);
            if (auto* Art=LanternArt[I].Get()) Art->SetVisibility(true);
            Visible.Add(Ref);
        }
    }

    void Retire()
    {
        for (auto& Ref:Groups)
        {
            if (auto* B=Ref.Get()) B->DestroyComponent();
            Ref.Reset();
        }
        for (auto& Ref:LanternArt)
        { if (auto* B=Ref.Get()) B->DestroyComponent(); Ref.Reset(); }
    }

    void Request(TArray<FSoftObjectPath>& Assets)
    {
        for (const auto& P:Arbor::Midstory::Forms)
        {
            const FString Leaf=FString(Layered ? TEXT("SM_Layered_") : TEXT("SM_Midstory_"))+UTF8_TO_TCHAR(P.Name);
            const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Arbor/")+Leaf;
            if (!FPackageName::DoesPackageExist(Package)) { Paths.Reset(); return; }
            Paths.Emplace(Package+TEXT(".")+Leaf);
        }
        Assets.Append(Paths);
    }

    template<class State,class Time>
    Result Advance(State& S,FLayer& Owner,const W::Canopy& Trees,const W::World& Terrain,const Time& Left)
    {
        auto* A=S.Owner.Get();
        const auto Ticket=Owner.Token;
        if (++Ticks>384 || Paths.Num()!=3 || !A->MidstoryStand || !A->MidstoryNeedles.IsValid() ||
            A->ReadyCanopy()!=&Trees || A->ReadyValley()!=&Terrain || A->Recipe.ForestVersion!=2 ||
            (Stand && Stand!=A->MidstoryStand)) return Result::Failed;
        if (!Reserved && !Next)
        {
            using G=W::GapSaplings;
            const auto Contact=[&](const G::Row& Row,double Edge){return Check(S,Owner,Row,Edge);};
            if (Offers.IsValid())
            {
                if (Stand!=A->MidstoryStand || Owner.PlannedTrees!=&Trees || Owner.PlannedTerrain!=&Terrain)
                    return Result::Failed;
                if (!Offers.IsReady()) return Result::Pending;
                auto Draft=Offers.Get();
                Offers=TFuture<TSharedPtr<FOffers>>();
                if (Draft)
                {
                    Retained=MoveTemp(Draft->Rights);
                    Plan=MoveTemp(Draft->Layer);
                    if (!Plan->Current(Ticket) || &Retained->Shrubs!=Owner.Thicket.Get() ||
                        &Retained->Young!=Owner.Growth.Get() || &Retained->Beds!=Owner.Drifts.Get() ||
                        &Retained->FloorPlan!=Owner.Colonies.Get()) return Result::Failed;
                    UE_LOG(LogTemp,Display,TEXT("WOODLAND_OFFERS candidates=%d worker_ms=%.3f"),
                        int32(Plan->ContactCount()),Draft->Ms);
                }
            }
            if (!Plan)
            {
                Stand=A->MidstoryStand;
                Retained=MakeUnique<W::Rights>(W::Rights{Trees,Terrain,Ticket,Owner.Work,
                    *Owner.Thicket,*Owner.Growth,*Owner.Drifts,*Owner.Colonies});
                Plan=MakeUnique<W::CanopyLayer>(*Retained);
                if (!Plan->Begin(*Stand,Ticket,true)) return Result::Failed;
            }
            while (!Plan->Ready() && Left())
                if (!Plan->Step(Ticket,Contact,1)) return Result::Failed;
            if (!Plan->Ready() || !Left()) return Result::Pending;
            const auto Rows=Plan->Resolve(Ticket);
            if (!Rows || Rows->empty()) return Result::Failed;
            if (!Prepare(*Rows,Plan->Stats().Closed)) return Result::Failed;
        }
        if (Next<3)
        {
            const int I=Next++;
            const auto& P=Arbor::Midstory::Forms[I];
            auto* Mesh=Cast<UStaticMesh>(Paths[I].ResolveObject());
            if (Poses[I].IsEmpty() || !Mesh || Mesh->IsCompiling() || !Mesh->HasValidRenderData(true) ||
                Mesh->GetNumLODs()!=4 || Mesh->GetStaticMaterials().Num()!=1 || !Mesh->GetMaterial(0) ||
                Mesh->GetMaterial(0)->GetName()!=UTF8_TO_TCHAR(P.Material)) return Result::Failed;
            if (Layered && Arbor::Midstory::Layered[I].Code!=P.Code) return Result::Failed;
            const auto* Counts=Layered ? Arbor::Midstory::Layered[I].Triangles : P.Triangles;
            for (int L=0;L<4;++L)
                if (Mesh->GetNumSections(L)!=1 || Mesh->GetNumTriangles(L)!=int(Counts[L])) return Result::Failed;

            auto* Base=Mesh->GetMaterial(0);
            auto* Mat=UMaterialInstanceDynamic::Create(P.Code==311 ? Base : A->MidstoryNeedles.Get(),A);
            if (!Mat) return Result::Failed;
            if (P.Code!=311) Mat->CopyMaterialUniformParameters(Base);
            Mat->SetScalarParameterValue(TEXT("HeightCm"),float(100.*P.LeaderM));
            Mat->SetScalarParameterValue(TEXT("Compliance"),float(P.Compliance));
            Mat->SetScalarParameterValue(TEXT("Response"),1.f);
            auto* B=NewObject<Batch>(A,NAME_None,RF_Transient|RF_DuplicateTransient);
            Groups[I]=B;
            B->SetupAttachment(A->GetRootComponent());
            B->SetVisibility(false);
            B->SetStaticMesh(Mesh);
            B->SetMaterial(0,Mat);
            B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            B->SetGenerateOverlapEvents(false);
            B->SetCanEverAffectNavigation(false);
            B->SetCastShadow(true);
            B->SetEvaluateWorldPositionOffset(true);
            B->SetCullDistances(6200,8800);
            B->InstancingRandomSeed=int32(Coast::Scramble(S.Field.Seed^P.Code)&0x7ffffffeu)+1;
            B->AddInstances(Poses[I],false,false,false);
            B->RegisterComponent();
            if (!B->IsRegistered()) return Result::Failed;
            if (A->LanternComparison)
            {
                LanternArt[I]=A->LanternYoungBatch(*B,uint64(S.Field.Seed)^P.Code,P.Code<300);
                if (!LanternArt[I].IsValid()) UE_LOG(LogTemp,Warning,TEXT("LANTERN_GAP midstory=%u count=%d"),P.Code,Poses[I].Num());
            }
            A->TrackYoungWind(Mat);
            return Result::Pending;
        }
        for (int I=0;I<3;++I)
        {
            auto* B=Groups[I].Get();
            if (!B || !B->IsRegistered() || B->GetInstanceCount()!=Poses[I].Num()) return Result::Failed;
            if (B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() || B->IsPSOPrecaching()) return Result::Pending;
        }
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_MIDSTORY ready=1 count=%d fir=%d hemlock=%d birch=%d ids=%016llx ticks=%d closed=%u"),
            Count,Poses[0].Num(),Poses[1].Num(),Poses[2].Num(),Ids,Ticks,Closed);
        return Result::Done;
    }
};
TUniquePtr<FYoungTrial> YoungTrial;
