// Final display on the completed mixed forest. These flexible stems never
// become parents, collision, habitat anchors or edits to a saved population.
struct FBankTrees
{
    using Tree=W::FreshBank::Willow;
    TArray<FSoftObjectPath> Paths;
    TArray<Tree> Candidates;
    TArray<FTransform> Poses[2];
    TWeakObjectPtr<Batch> Groups[2];
    TWeakObjectPtr<UPrimitiveComponent> LanternArt[2];
    TArray<Wilds::Warren::Mouth> Lanes;
    int32 Station=0,Checked=0,Next=0,Frames=0,Sides[2]={},Vetoes=0;
    uint64 Stamp=14695981039346656037ull;
    double Cost=0.,Peak=0.;

    void Request(TArray<FSoftObjectPath>& Assets)
    {
        for (const auto& P:Arbor::Riparian::Forms)
        {
            const FString Leaf=FString(TEXT("SM_Riparian_"))+UTF8_TO_TCHAR(P.Name);
            const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Arbor/")+Leaf;
            if (!FPackageName::DoesPackageExist(Package))
            {
                UE_LOG(LogTemp,Warning,TEXT("WOODLAND_BANK missing=%s"),*Leaf);
                Paths.Reset();
                return;
            }
            Paths.Emplace(Package+TEXT(".")+Leaf);
        }
        Assets.Append(Paths);
    }

    void Retire()
    {
        for (auto& Ref:Groups)
            if (auto* B=Ref.Get()) B->DestroyComponent();
        for (auto& Ref:LanternArt)
            if (auto* B=Ref.Get()) B->DestroyComponent();
    }

    template<class State,class Time>
    Result Advance(State& S,FLayer& Owner,const Time& Left)
    {
        auto* A=S.Owner.Get();
        auto& Trial=*Owner.YoungTrial;
        auto* BankIndex=Owner.River.Get();
        if (++Frames>384 || !A || !BankIndex || Paths.Num()!=2 || !Owner.Nursery.Published ||
            !Trial.Retained || !Trial.Plan || Trial.Reserved || A->AuthoredRevision!=1 ||
            A->Recipe.ForestVersion!=2 || A->GetNetMode()!=NM_Standalone || A->WorldId!=S.World ||
            A->ReadyCanopy()!=Owner.PlannedTrees || A->ReadyValley()!=Owner.PlannedTerrain ||
            !Owner.PlannedTrees || !Owner.PlannedTerrain || !BankIndex->Current(*A,*Owner.PlannedTerrain) ||
            !Trial.Retained->Current() || Trial.Retained->Token!=Owner.Token) return Result::Failed;
        const auto& Land=*Owner.PlannedTerrain;
        const auto& Trees=*Owner.PlannedTrees;
        auto* Registry=A->GetWorld()->template GetSubsystem<UWildlifeWorld>();
        if (!Registry) return Result::Failed;
        if (Frames==1 && !Registry->ReadWarrens(*A,Lanes)) return Result::Failed;

        while (BankIndex->Masks.Num()<BankIndex->Nodes && Left())
            if (!BankIndex->IndexMore(*A)) return Result::Failed;
        if (!Left() || BankIndex->Masks.Num()!=BankIndex->Nodes) return Result::Pending;
        const auto Read=[&](int I,int J){return BankIndex->Read(*A,I,J);};
        const auto Room=[&](double X,double Y,double R)->std::optional<bool>
        {
            const auto Free=Trial.Retained->Clear(X,Y,R);
            if (!Free || !*Free) return Free;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Land.TrialFloor && !Land.TrialFloor->Preserved(X,Y,R)) return false;
#endif
            const double Z=S.Ground(X,Y);
            if (!FMath::IsFinite(Z)) return {};
            if (S.OnStone(X,Y,R) || S.Floodplain(X,Y,Z)) return false;
            for (const auto& M:Lanes)
            {
                const double U=X-M.X,V=Y-M.Y;
                const double T=FMath::Clamp(U*M.OutX+V*M.OutY,-1.4,1.6);
                if (FMath::Square(U-T*M.OutX)+FMath::Square(V-T*M.OutY)<=FMath::Square(R+.15)) return false;
            }
            for (const auto& P:Owner.Large)
                if (FMath::Square(X-P.X)+FMath::Square(Y-P.Y)<=FMath::Square(R+P.Z)) return false;
            // Include late leaders and the entire reserved nursery draft,
            // including groups rejected by a later physical veto.
            const auto Open=[&](const auto& Row)
            {
                return FMath::Square(X-Row.Plant.X)+FMath::Square(Y-Row.Plant.Y)>
                    FMath::Square(R+Row.Crown+W::GapSaplings::Gap);
            };
            const auto Leaders=Trial.Plan->Resolve(Owner.Token);
            if (!Leaders || !Owner.Nursery.Draft) return {};
            for (const auto& Row:*Leaders) if (!Open(Row)) return false;
            for (const auto& Shoot:Owner.Nursery.Draft->Rows) if (!Open(Shoot.Row)) return false;
            return true;
        };
        // Preserve even currently hidden wetland reservations. The new
        // cohort must yield to them irrespective of reveal order.
        auto& Plan=BankIndex->Plan;
        while (!Plan.Ready() && Left())
            if (!Plan.Step(Land,Trees,BankIndex->Ticket,1,Read,Room)) return Result::Failed;
        if (!Plan.Ready()) return Result::Pending;
        const auto Course=Plan.Transect(Land,Trees,BankIndex->Ticket);
        const auto Wet=Plan.Count(Land,Trees,BankIndex->Ticket);
        if (!Course || !Wet) return Result::Failed;
        const auto Clear=[&](double X,double Y,double R)->std::optional<bool>
        {
            for (size_t K=0;K<*Wet;++K)
            {
                const auto Hold=Plan.Get(Land,Trees,BankIndex->Ticket,K);
                if (!Hold) return {};
                const auto& P=Hold->Plant;
                if (FMath::Square(X-P.X)+FMath::Square(Y-P.Y)<=FMath::Square(R+P.RadiusM+.06)) return false;
            }
            return Room(X,Y,R);
        };
        while (Station<int32(Course->size()) && Left())
        {
            const auto Offer=W::FreshBank::BankThicket(Land,Trees,(*Course)[Station++],Read,Clear);
            if (!Offer) return Result::Failed;
            for (unsigned K=0;K<Offer->Count;++K) Candidates.Add(Offer->Rows[K]);
        }
        if (Station<int32(Course->size())) return Result::Pending;
        while (Checked<Candidates.Num() && Left())
        {
            const auto& Q=Candidates[Checked++];
            if (Candidates.ContainsByPredicate([&](const Tree& B){return W::FreshBank::Yields(Q,B);})) continue;
            const auto& P=Q.Plant;
            const auto* Art=Arbor::Riparian::Find(P.Form);
            if (!Art || !Clear(P.X,P.Y,Q.Crown+.075).value_or(false) ||
                W::FreshBank::BankGrade(Read,P.X,P.Y,P.Scale,*Art)!=Q.Grade) return Result::Failed;
            const FVector Local=FVector(P.X,P.Y,P.Z)*100.;
            const auto Root=Confluence::At(*A,S.Origin.TransformPosition(Local));
            const auto Stream=Confluence::AtReach(*A,S.Origin.TransformPosition(FVector(Q.WaterX,Q.WaterY,P.Z)*100.));
            if (Stream.World!=S.World || Root.World!=S.World) return Result::Failed;
            if (Root.Body!=Confluence::EBody::Dry || Stream.Body!=Confluence::EBody::Channel ||
                !Stream.DischargeM3s.IsSet() || !(Stream.DischargeM3s.GetValue()>0.) ||
                !(FMath::Abs(P.Z-S.Ground(P.X,P.Y))<=.00001)) {++Vetoes;continue;}
            Poses[Art-Arbor::Riparian::Forms].Emplace(FRotator(0.,P.Yaw,0.),Local,FVector(P.Scale));
            ++Sides[(P.Id>>2)&1u];
            Stamp=((Stamp^P.Id)*1099511628211ull^P.Form)*1099511628211ull;
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_BANK_SITE id=%llu form=%u xy=%.3f,%.3f reach_m=%.3f rise_m=%.3f grade=%.3f"),
                uint64(P.Id),P.Form,P.X,P.Y,std::hypot(P.X-Q.WaterX,P.Y-Q.WaterY),P.Z-Q.Level,Q.Grade);
        }
        if (Checked<Candidates.Num() || !Left()) return Result::Pending;
        if (Poses[0].IsEmpty() && Poses[1].IsEmpty()) return Result::Failed;
        if (Next<2)
        {
            const int I=Next++;
            const auto& P=Arbor::Riparian::Forms[I];
            auto* Mesh=Cast<UStaticMesh>(Paths[I].ResolveObject());
            if (!Mesh || Mesh->GetPathName()!=Paths[I].ToString() || Mesh->IsCompiling() ||
                !Mesh->HasValidRenderData(true) || Mesh->GetNumLODs()!=4 || Mesh->GetStaticMaterials().Num()!=1 ||
                !Mesh->GetMaterial(0) || Mesh->GetMaterial(0)->GetName()!=UTF8_TO_TCHAR(P.Material))
                return Result::Failed;
            for (int L=0;L<4;++L)
                if (Mesh->GetNumSections(L)!=1 || Mesh->GetNumTriangles(L)!=int(P.Triangles[L])) return Result::Failed;
            if (Poses[I].IsEmpty()) return Result::Pending;
            auto* Mat=UMaterialInstanceDynamic::Create(Mesh->GetMaterial(0),A);
            if (!Mat) return Result::Failed;
            Mat->SetScalarParameterValue(TEXT("HeightCm"),float(100.*P.LeaderM));
            Mat->SetScalarParameterValue(TEXT("ShaftLockCm"),24.f);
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
            B->SetCullDistances(8200,11800);
            B->InstancingRandomSeed=int32(Coast::Scramble(S.Digest^P.Code)&0x7ffffffeu)+1;
            B->AddInstances(Poses[I],false,false,false);
            B->RegisterComponent();
            if (!B->IsRegistered()) return Result::Failed;
            if (A->LanternComparison)
            {
                LanternArt[I]=A->LanternYoungBatch(*B,uint64(S.Digest)^P.Code,false);
                if (!LanternArt[I].IsValid()) UE_LOG(LogTemp,Warning,TEXT("LANTERN_GAP riparian=%u count=%d"),P.Code,Poses[I].Num());
            }
            A->TrackYoungWind(Mat);
            return Result::Pending;
        }
        for (int I=0;I<2;++I)
        {
            if (Poses[I].IsEmpty()) continue;
            auto* B=Groups[I].Get();
            if (!B || !B->IsRegistered() || B->GetInstanceCount()!=Poses[I].Num()) return Result::Failed;
            if (B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() || B->IsPSOPrecaching()) return Result::Pending;
        }
        TArray<Wilds::Warren::Mouth> Current;
        if (!Registry->ReadWarrens(*A,Current) || Current.Num()!=Lanes.Num()) return Result::Failed;
        for (int I=0;I<Current.Num();++I)
            if (Current[I].Id!=Lanes[I].Id || Current[I].X!=Lanes[I].X || Current[I].Y!=Lanes[I].Y ||
                Current[I].OutX!=Lanes[I].OutX || Current[I].OutY!=Lanes[I].OutY) return Result::Failed;
        for (int I=0;I<2;++I)
            if (auto& Ref=Groups[I]; auto* B=Ref.Get())
            { B->SetVisibility(true); if (auto* Art=LanternArt[I].Get()) Art->SetVisibility(true); LanternArt[I].Reset(); S.YoungBatches.Add(Ref); Ref.Reset(); }
        return Result::Done;
    }
};
FBankTrees BankTrees;
