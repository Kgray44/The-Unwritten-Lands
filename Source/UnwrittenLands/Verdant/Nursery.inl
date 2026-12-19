// Optional four-form understory, published after the existing saplings.
// Older cohorts have unconditional priority, including invisible holds.
struct FNursery
{
    using FPlan=FNursePlan;
    TFuture<TSharedPtr<FPlan>> Task;
    TSharedPtr<FPlan> Draft;
    TArray<FSoftObjectPath> Models,Alternatives;
    bool UseBrushwood=false;
    TArray<FTransform> Sprouts[FPlan::Kinds];
    TWeakObjectPtr<Batch> Meshes[FPlan::Kinds];
    int Frames=0,GroupIndex=0,Patches=0,Remote=0;
    TMap<FIntPoint,TArray<int32>> TallCells;
    size_t Cursor=0;
    uint64 Signature=14695981039346656037ull;
    double WorkMs=0.,PeakMs=0.;
    bool Published=false;

    void Request(TArray<FSoftObjectPath>& Assets)
    {
        for (int I=0;I<FPlan::Kinds;++I)
        {
            const FString Leaf=FString(I<2 ? TEXT("SM_Compact_") : TEXT("SM_Pocket_"))+
                UTF8_TO_TCHAR(FPlan::Form(I).Name);
            const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Arbor/")+Leaf;
            if (!FPackageName::DoesPackageExist(Package)) {Models.Reset();return;}
            Models.Emplace(Package+TEXT(".")+Leaf);
        }
        Assets.Append(Models);
        Alternatives.SetNum(FPlan::Kinds);
        for (int I=0;I<FPlan::Kinds;++I)
        {
            if (!Wildwood::BroadleafShoot(FPlan::Form(I).Code)) continue;
            const auto* Option=Arbor::Brushwood::Find(FPlan::Form(I).Code);
            if (!Option) {Alternatives.Reset();return;}
            const FString Leaf=FString(TEXT("SM_Brushwood_"))+UTF8_TO_TCHAR(Option->Name);
            const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Arbor/")+Leaf;
            if (!FPackageName::DoesPackageExist(Package)) {Alternatives.Reset();return;}
            Alternatives[I]=FSoftObjectPath(Package+TEXT(".")+Leaf);
        }
        for (const auto& Path:Alternatives)
            if (!Path.IsNull()) Assets.Add(Path);
    }

    void Retire()
    {
        if (!Published)
            for (auto& Ref:Meshes)
                if (auto* B=Ref.Get()) B->DestroyComponent();
    }

    template<class State,class Time>
    Result Advance(State& S,FLayer& Owner,const Time& Left)
    {
        auto& Trial=*Owner.YoungTrial;
        auto* A=S.Owner.Get();
        if (++Frames>300 || !A || A->WorldId!=S.World || A->AuthoredRevision!=1 ||
            A->GetNetMode()!=NM_Standalone || A->Recipe.ForestVersion!=2 ||
            Trial.Stand!=A->MidstoryStand || !Trial.Plan || !Trial.Retained ||
            A->ReadyCanopy()!=Owner.PlannedTrees || A->ReadyValley()!=Owner.PlannedTerrain ||
            !Trial.Retained->Current() || !S.HerbBase.IsValid() || !S.Stems[0].IsValid()) return Result::Failed;
        if (!Draft)
        {
            if (!Task.IsValid()) return Result::Failed;
            if (!Task.IsReady()) return Result::Pending;
            Draft=Task.Get();
            if (!Draft || Draft->Rows.empty()) return Result::Failed;
        }
        const auto Leaders=Trial.Plan->Resolve(Owner.Token);
        if (!Leaders) return Result::Failed;
        const auto Cell=[](const auto& P)
        {
            return FIntPoint(FMath::FloorToInt(P.X*.25),FMath::FloorToInt(P.Y*.25));
        };
        if (TallCells.IsEmpty())
        {
            for (int32 I=0;I<int32(Leaders->size());++I)
            {
                const auto& Tall=(*Leaders)[I];
                if (Tall.Crown+2.*FPlan::Pad+.636>=4.) return Result::Failed;
                TallCells.FindOrAdd(Cell(Tall.Plant)).Add(I);
            }
        }
        while (Cursor<Draft->Rows.size() && Left())
        {
            const int PatchIndex=Draft->Rows[Cursor].Group;
            size_t Accepted[FPlan::Limit];
            int CountHere=0;
            while (Cursor<Draft->Rows.size() && Draft->Rows[Cursor].Group==PatchIndex)
            {
                const size_t Ordinal=Cursor++;
                const auto& Row=Draft->Rows[Ordinal].Row;
                const auto& P=Row.Plant;
                const double Edge=Row.Crown+FPlan::Pad;
                bool NearTree=false;
                const FIntPoint BaseCell=Cell(P);
                for (int Y=-1;Y<=1 && !NearTree;++Y)
                for (int X=-1;X<=1 && !NearTree;++X)
                    if (const auto* Bucket=TallCells.Find(BaseCell+FIntPoint(X,Y)))
                        for (const int32 T:*Bucket)
                        {
                            const auto& Tall=(*Leaders)[T];
                            if (FMath::Square(Tall.Plant.X-P.X)+FMath::Square(Tall.Plant.Y-P.Y)<=
                                FMath::Square(Tall.Crown+FPlan::Pad+Edge)) {NearTree=true;break;}
                        }
                if (NearTree) continue;
                const auto Decision=FYoungTrial::Check(S,Owner,Row,Edge);
                if (Decision==W::GapSaplings::Right::Unknown) return Result::Failed;
                if (Decision==W::GapSaplings::Right::Open)
                {
                    if (CountHere>=FPlan::Limit) return Result::Failed;
                    Accepted[CountHere++]=Ordinal;
                }
            }
            if (CountHere<2) continue;
            ++Patches;
            for (int I=0;I<CountHere;++I)
            {
                const auto& Shoot=Draft->Rows[Accepted[I]];
                const auto& P=Shoot.Row.Plant;
                Sprouts[Shoot.Index].Emplace(FRotator(0.,P.Yaw,0.),FVector(P.X,P.Y,P.Z)*100.,FVector(P.Scale));
                Signature=(Signature^P.Id)*1099511628211ull;
                Signature=(Signature^P.Form)*1099511628211ull;
                Remote+=P.X*P.X+P.Y*P.Y>10000.;
            }
        }
        if (Cursor<Draft->Rows.size() || !Left()) return Result::Pending;
        if (GroupIndex<FPlan::Kinds)
        {
            const int I=GroupIndex++;
            const auto& Art=FPlan::Form(I);
            // Verify the whole optional set before constructing any batch.
            // Keep the original grants, group order, material and instance seeds.
            const auto Valid=[&](const FSoftObjectPath& Path,const auto& Spec)->UStaticMesh*
            {
                auto* Model=Cast<UStaticMesh>(Path.ResolveObject());
                if (!Model || Model->IsCompiling() || !Model->HasValidRenderData(true) ||
                    Model->GetPathName()!=Path.ToString() || Model->GetNumLODs()!=4 ||
                    Model->GetStaticMaterials().Num()!=1 || Model->GetMaterial(0)!=S.HerbBase.Get()) return nullptr;
                for (int L=0;L<4;++L)
                    if (Model->GetNumSections(L)!=1 || Model->GetNumTriangles(L)!=int(Spec.Triangles[L])) return nullptr;
                return Model;
            };
            if (I==0 && Alternatives.Num()==FPlan::Kinds && Wildwood::BroadleafShoot(314))
            {
                UseBrushwood=true;
                for (int J=0;J<FPlan::Kinds;++J)
                {
                    if (Alternatives[J].IsNull()) continue;
                    const auto* Option=Arbor::Brushwood::Find(FPlan::Form(J).Code);
                    if (!Option || !Valid(Alternatives[J],*Option)) {UseBrushwood=false;break;}
                }
            }
            auto* Mesh=Valid(Models[I],Art);
            if (Sprouts[I].IsEmpty() || !Mesh) return Result::Failed;
            if (UseBrushwood && !Alternatives[I].IsNull())
            {
                Mesh=Valid(Alternatives[I],*Arbor::Brushwood::Find(Art.Code));
                if (!Mesh) return Result::Failed;
            }
            auto* B=NewObject<Batch>(A,NAME_None,RF_Transient|RF_DuplicateTransient);
            Meshes[I]=B;
            B->SetupAttachment(A->GetRootComponent());
            B->SetVisibility(false);
            B->SetStaticMesh(Mesh);
            B->SetMaterial(0,S.Stems[0].Get());
            B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            B->SetGenerateOverlapEvents(false);
            B->SetCanEverAffectNavigation(false);
            B->SetCastShadow(true);
            B->SetEvaluateWorldPositionOffset(true);
            B->SetCullDistances(3600,5200);
            B->InstancingRandomSeed=int32(Coast::Scramble(S.Digest^Art.Code)&0x7ffffffeu)+1;
            S.Brush.Shape(*B);
            B->AddInstances(Sprouts[I],false,false,false);
            B->RegisterComponent();
            return B->IsRegistered() ? Result::Pending : Result::Failed;
        }
        for (int I=0;I<FPlan::Kinds;++I)
        {
            const auto* B=Meshes[I].Get();
            if (!B || !B->IsRegistered() || B->GetInstanceCount()!=Sprouts[I].Num()) return Result::Failed;
            if (B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() || B->IsPSOPrecaching()) return Result::Pending;
        }
        for (auto& Ref:Meshes)
        {
            Ref->SetVisibility(true);
            S.YoungBatches.Add(Ref);
        }
        Published=true;
        int Replaced=0;
        if (UseBrushwood)
            for (int I=0;I<FPlan::Kinds;++I)
                if (!Alternatives[I].IsNull() && FSoftObjectPath(Meshes[I]->GetStaticMesh().Get())==Alternatives[I]) ++Replaced;
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_BRUSHWOOD active=%d groups=%d"),int(UseBrushwood),Replaced);
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_NURSERY patches=%d fir=%d birch=%d pine=%d beech=%d remote=%d ids=%016llx candidates=%d worker_ms=%.3f"),
            Patches,Sprouts[0].Num(),Sprouts[1].Num(),Sprouts[2].Num(),Sprouts[3].Num(),Remote,Signature,
            int(Draft->Rows.size()),Draft->Ms);
        return Result::Done;
    }
};
FNursery Nursery;
bool LeadersShown=false;
