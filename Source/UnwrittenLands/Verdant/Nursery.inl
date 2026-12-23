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
    TWeakObjectPtr<UPrimitiveComponent> LanternArt[FPlan::Kinds];
    int Frames=0,GroupIndex=0,Patches=0,Remote=0;
    TMap<FIntPoint,TArray<int32>> TallCells;
    size_t Cursor=0;
    uint64 Signature=14695981039346656037ull;
    double WorkMs=0.,PeakMs=0.;
    bool Published=false,Extend=false,Late=false;
    FStoneGrid Banks;
    size_t Marsh=0;
    int32 Willow=0,Approach[2]={};
    int32 RiverFamilies=0,RiverStems=0,HillFamilies=0,HillStems=0;
    uint64 HillPrefix=14695981039346656037ull;
    uint64 PrefixKey=14695981039346656037ull;
    uint64 BankPoses=14695981039346656037ull;

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    bool GroveStudy=false,AddGroves=false;
    int32 OriginalStems[FPlan::Kinds]={};

    // Acceptance order crosses four independent logical HISM index spaces.
    // Keep just the offer indices until this layer is visible. These are GT
    // reads only. Discard the entire stream if either final receipt is absent.
    TArray<int32> GroveSources;

    template<class State>
    bool ReportGroves(const State& S) const
    {
        static_assert(FPlan::Kinds==4);
        constexpr int32 First[2][4]={{482,1132,778,1275},{111,255,232,298}};
        const int Pass=int(Late);
        const int32 Count=Late ? 896 : 3667;
        const uint64 ExpectedIds=Late ? 0x41ef592e84629f47ull : 0xd350b4ec057a5a73ull;
        if (!Draft || !Published || S.Digest!=0x845b1ddbu || !UseBrushwood ||
            Models.Num()!=FPlan::Kinds || Alternatives.Num()!=FPlan::Kinds ||
            Draft->Rows.size()!=4038 || Draft->OriginalFringe!=1004 || Draft->BankEnd!=1004 ||
            GroveSources.Num()!=Count+(Late ? HillStems : 0)) return false;
        const auto& Offers=Late ? Draft->Fringe : Draft->Rows;
        FString Names[FPlan::Kinds];
        for (int I=0;I<FPlan::Kinds;++I)
        {
            const auto* B=Meshes[I].Get();
            const auto& Path=Alternatives[I].IsNull() ? Models[I] : Alternatives[I];
            if (Alternatives[I].IsNull()!=(I==0 || I==2) ||
                !B || !B->IsRegistered() || !B->IsVisible() || !B->GetStaticMesh() ||
                !B->GetComponentTransform().Equals(S.Origin,.001) ||
                B->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
                B->GetInstanceCount()!=Sprouts[I].Num() ||
                B->GetInstanceCount()<First[Pass][I] ||
                (Late && OriginalStems[I]!=First[Pass][I]) ||
                B->GetStaticMesh()->GetPathName()!=Path.ToString()) return false;
            Names[I]=B->GetStaticMesh()->GetName();
        }

        int32 Seen[FPlan::Kinds]={};
        int32 Previous=-1;
        uint64 Fold=14695981039346656037ull;
        for (int32 N=0;N<GroveSources.Num();++N)
        {
            const int32 Source=GroveSources[N];
            if (Source<=Previous || size_t(Source)>=Offers.size()) return false;
            Previous=Source;
            const auto& Shoot=Offers[Source];
            const auto& P=Shoot.Row.Plant;
            const int I=Shoot.Index;
            if (I<0 || I>=FPlan::Kinds || !P.Id || !Shoot.Row.Parent ||
                P.Form!=FPlan::Form(I).Code || Shoot.Group<0) return false;
            const int32 J=Seen[I]++;
            const bool Extra=Late && size_t(Source)>=Draft->BankEnd;
            if (Extra!=(N>=Count) || Extra!=(J>=First[Pass][I]) || J>=Sprouts[I].Num()) return false;
            const auto* B=Meshes[I].Get();
            FTransform Pose;
            const FTransform Target(FRotator(0.,P.Yaw,0.),FVector(P.X,P.Y,P.Z)*100.,FVector(P.Scale));
            if (!B || !B->GetInstanceTransform(J,Pose,false) || !Pose.IsValid() ||
                !Target.Equals(Sprouts[I][J],.000001) || !Pose.Equals(Target,.01) ||
                !Pose.GetScale3D().Equals(Target.GetScale3D(),.00001) ||
                !Pose.GetRotation().Equals(Target.GetRotation(),.00001)) return false;
            Fold=(Fold^P.Id)*1099511628211ull;
            Fold=(Fold^P.Form)*1099511628211ull;
            if (N+1==Count && Fold!=ExpectedIds) return false;
            const auto M=Pose.GetLocation()*.01;
            UE_LOG(LogTemp,Display,TEXT("GROVE_POSE layer=%d id=%llu parent=%llu code=%u group=%d ordinal=%d source=%d family=%d extra=%d xyz=%.12f,%.12f,%.12f scale=%.12f yaw=%.12f mesh=%s"),
                Pass,uint64(P.Id),uint64(Shoot.Row.Parent),unsigned(P.Form),I,J,Source,Shoot.Group,
                int(Extra),M.X,M.Y,M.Z,Pose.GetScale3D().Z,Pose.Rotator().Yaw,*Names[I]);
        }
        for (int I=0;I<FPlan::Kinds;++I)
            if (Seen[I]!=Sprouts[I].Num()) return false;
        if (Fold!=Signature) return false;
        UE_LOG(LogTemp,Display,TEXT("GROVE_SET layer=%d count=%d original=%d ids=%016llx all=%016llx"),
            Pass,GroveSources.Num(),Count,ExpectedIds,Fold);
        return true;
    }

    // Verify the actual HISM order and transforms after registration. Compare
    // existing roots separately, since appending to each species moves indices
    // in the combined list. Never credit an unpublished or lost sapling.
    template<class State>
    bool ReadGroves(const State& S) const
    {
        uint64 Preserved=14695981039346656037ull;
        int32 Old=0,Added=0;
        for (int I=0;I<FPlan::Kinds;++I)
        {
            const auto* B=Meshes[I].Get();
            if (!B || !B->IsRegistered() || !B->IsVisible() || !B->GetStaticMesh() ||
                !B->GetComponentTransform().Equals(S.Origin,.001) ||
                B->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
                B->GetInstanceCount()!=Sprouts[I].Num() || OriginalStems[I]<=0 ||
                B->GetInstanceCount()<OriginalStems[I]) return false;
            const auto* Model=B->GetStaticMesh().Get();
            const double Top=.01*(Model->GetBoundingBox().Max.Z-Model->GetPositiveBoundsExtension().Z);
            if (!(Top>0. && Top<2.25)) return false;
            const auto& Form=FPlan::Form(I);
            for (int32 J=0;J<B->GetInstanceCount();++J)
            {
                FTransform Pose;
                if (!B->GetInstanceTransform(J,Pose,false) || !Pose.IsValid() ||
                    !Pose.Equals(Sprouts[I][J],.01)) return false;
                const auto P=Pose.GetLocation()*.01;
                const double K=Pose.GetScale3D().Z;
                if (J<OriginalStems[I])
                {
                    ++Old;
                    Preserved=(Preserved^uint64(Form.Code))*1099511628211ull;
                    for (double Value:{P.X,P.Y,P.Z,Pose.Rotator().Yaw,K})
                        Preserved=(Preserved^uint64(FMath::RoundToInt64(Value*100000.)))*1099511628211ull;
                }
                else
                {
                    ++Added;
                    UE_LOG(LogTemp,Display,TEXT("GROVE_ROOT form=%u ordinal=%d xyz=%.5f,%.5f,%.5f top=%.5f radius=%.5f"),
                        Form.Code,J,P.X,P.Y,P.Z,K*Top,K*Form.RadiusM);
                }
            }
        }
        if (Old!=896 || Added!=HillStems || HillPrefix!=0x41ef592e84629f47ull ||
            Draft->OriginalFringe!=1004 || Draft->BankEnd!=Draft->OriginalFringe ||
            (!AddGroves && (Added || Draft->SlopeDraws))) return false;
        UE_LOG(LogTemp,Display,TEXT("GROVE_STAND active=%d prefix=%016llx poses=%016llx original=%d draws=%d offers=%d families=%d stems=%d"),
            int(AddGroves),HillPrefix,Preserved,Old,Draft->SlopeDraws,
            int(Draft->Fringe.size()-Draft->BankEnd),HillFamilies,HillStems);
        return true;
    }
#endif

    // Earlier batches have been handed to YoungBatches. Keep their loaded
    // palette, signed draft and leader index. Retire may now destroy only
    // hidden batches from the final pass, including on owner cancellation.
    bool BeginFringe()
    {
        if (!Extend || !Published || Late || !Draft || Draft->Fringe.empty()) return false;
        for (int I=0;I<FPlan::Kinds;++I)
        {
            Meshes[I].Reset();
            LanternArt[I].Reset();
            Sprouts[I].Reset();
        }
        Cursor=0;
        GroupIndex=Frames=Patches=Remote=0;
        WorkMs=PeakMs=0.;
        Signature=14695981039346656037ull;
        Published=false;
        Late=true;
        return true;
    }

    bool Hold(double X,double Y,double R)
    {
        // StoneAt scans two 8 m cells either way. Reject unknown holds and
        // include exact tangencies with one extra millimetre of separation.
        if (!FMath::IsFinite(X) || !FMath::IsFinite(Y) || !(R>0. && R<15.)) return false;
        Banks.FindOrAdd(FIntPoint(FMath::FloorToInt(X/8.),FMath::FloorToInt(Y/8.))).Emplace(X,Y,R+.001);
        return true;
    }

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
        {
            for (auto& Ref:Meshes) if (auto* B=Ref.Get()) B->DestroyComponent();
            for (auto& Ref:LanternArt) if (auto* B=Ref.Get()) B->DestroyComponent();
        }
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    template<class State>
    bool SampleFlanks(const State& S) const
    {
        CopseEdge::Sight View;
        double Floor[18];
        for (int J=0;J<18;++J)
        {
            Floor[J]=S.Ground(4.*J,0.);
            if (!(Floor[J]>-100. && Floor[J]<200.)) return false;
        }
        int Read=0;
        for (int I=0;I<FPlan::Kinds;++I)
        {
            const auto* B=Meshes[I].Get();
            if (!B) continue;
            if (!B->IsRegistered() || !B->IsVisible() || !B->GetStaticMesh() ||
                !B->GetComponentTransform().Equals(S.Origin,.001)) return false;
            const auto* Model=B->GetStaticMesh().Get();
            const double Top=.01*(Model->GetBoundingBox().Max.Z-Model->GetPositiveBoundsExtension().Z);
            if (!(Top>0. && Top<2.25)) return false;
            for (int32 J=0;J<Sprouts[I].Num();++J)
            {
                const auto& Expected=Sprouts[I][J];
                const auto Pivot=Expected.GetLocation();
                if (Pivot.X< -1600. || Pivot.X>8400. || FMath::Abs(Pivot.Y)>1600.) continue;
                FTransform Pose;
                if (!B->GetInstanceTransform(J,Pose,false) || !Pose.IsValid() ||
                    !Pose.Equals(Expected,.01)) return false;
                const auto P=Pose.GetLocation()*.01;
                const double K=Pose.GetScale3D().Z;
                View.Record(P.X,P.Y,P.Z,Top*K,FPlan::Form(I).BranchM*K,Floor);
                ++Read;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_FLANKS eye_cm=158 read=%d out_neg=%05x out_pos=%05x back_neg=%05x back_pos=%05x"),
            Read,View.Negative[0],View.Positive[0],View.Negative[1],View.Positive[1]);
        return true;
    }
#endif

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
        const auto& Rows=Late ? Draft->Fringe : Draft->Rows;
        if (Late)
        {
            const auto* Terrain=Owner.PlannedTerrain;
            const auto* Trees=Owner.PlannedTrees;
            auto* BankIndex=Owner.River.Get();
            const auto& Candidates=Owner.BankTrees.Candidates;
            if (!Terrain || !Trees || !BankIndex || Trial.Reserved || Trial.Retained->Token!=Owner.Token ||
                !BankIndex->Current(*A,*Terrain)) return Result::Failed;
            auto& Plan=BankIndex->Plan;
            const auto Wet=Plan.Count(*Terrain,*Trees,BankIndex->Ticket);
            if (!Wet) return Result::Failed;
            // All reservations, including culled or vetoed rows. No new
            // surface queries or reverse effect on the preceding bank pass.
            while (Marsh<*Wet && Left())
            {
                const auto Entry=Plan.Get(*Terrain,*Trees,BankIndex->Ticket,Marsh++);
                if (!Entry || !Hold(Entry->Plant.X,Entry->Plant.Y,Entry->Plant.RadiusM+.06)) return Result::Failed;
            }
            while (Willow<Candidates.Num() && Left())
            {
                const auto& Q=Candidates[Willow++];
                if (!Hold(Q.Plant.X,Q.Plant.Y,Q.Crown+.075)) return Result::Failed;
            }
            if (Marsh<*Wet || Willow<Candidates.Num() || !Left()) return Result::Pending;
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
        while (Cursor<Rows.size() && Left())
        {
            const int PatchIndex=Rows[Cursor].Group;
            size_t Accepted[FPlan::Limit];
            int CountHere=0;
            while (Cursor<Rows.size() && Rows[Cursor].Group==PatchIndex)
            {
                const size_t Ordinal=Cursor++;
                const auto& Row=Rows[Ordinal].Row;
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
                if (Late)
                {
                    if (StoneAt(Banks,P.X,P.Y,Edge)) continue;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    const auto& Terrain=*Owner.PlannedTerrain;
                    if (Terrain.TrialFloor && !Terrain.TrialFloor->Preserved(P.X,P.Y,Edge)) continue;
#endif
                    if (Owner.BankTrees.Lanes.ContainsByPredicate([&](const auto& M)
                        {return CopseEdge::NearMouth(P.X,P.Y,Edge,M.X,M.Y,M.OutX,M.OutY);})) continue;
                }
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
                const auto& Shoot=Rows[Accepted[I]];
                const auto& P=Shoot.Row.Plant;
                Sprouts[Shoot.Index].Emplace(FRotator(0.,P.Yaw,0.),FVector(P.X,P.Y,P.Z)*100.,FVector(P.Scale));
                Signature=(Signature^P.Id)*1099511628211ull;
                Signature=(Signature^P.Form)*1099511628211ull;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (GroveStudy) GroveSources.Add(int32(Accepted[I]));
#endif
                if (Late && Accepted[I]<Draft->OriginalFringe) PrefixKey=Signature;
                if (Late && Accepted[I]<Draft->BankEnd)
                {
                    HillPrefix=Signature;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (GroveStudy) ++OriginalStems[Shoot.Index];
#endif
                }
                if (Late && Accepted[I]>=Draft->BankEnd)
                {
                    HillFamilies+=I==0;
                    ++HillStems;
                }
                if (Late && Accepted[I]>=Draft->OriginalFringe && Accepted[I]<Draft->BankEnd)
                {
                    RiverFamilies+=I==0;
                    ++RiverStems;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    BankPoses=(BankPoses^P.Id)*1099511628211ull;
                    BankPoses=(BankPoses^P.Form)*1099511628211ull;
                    for (double Coordinate:{P.X,P.Y,P.Z,P.Yaw,P.Scale})
                        BankPoses=(BankPoses^uint64(FMath::RoundToInt64(100000.*Coordinate)))*1099511628211ull;
#endif
                }
                Remote+=P.X*P.X+P.Y*P.Y>10000.;
                if (Late && P.X>=0. && P.X<=68. && FMath::Abs(P.Y)<=16.) ++Approach[P.Y>0.];
            }
        }
        if (Cursor<Rows.size() || !Left()) return Result::Pending;
        if (Late && !Patches) return Result::Failed;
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
            if (!Late && I==0 && Alternatives.Num()==FPlan::Kinds && Wildwood::BroadleafShoot(314))
            {
                UseBrushwood=true;
                for (int J=0;J<FPlan::Kinds;++J)
                {
                    if (Alternatives[J].IsNull()) continue;
                    const auto* Option=Arbor::Brushwood::Find(FPlan::Form(J).Code);
                    if (!Option || !Valid(Alternatives[J],*Option)) {UseBrushwood=false;break;}
                }
            }
            if (Late && Sprouts[I].IsEmpty()) return Result::Pending;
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
            if (A->LanternComparison && B->IsRegistered())
            {
                LanternArt[I]=A->LanternYoungBatch(*B,uint64(S.Digest)^Art.Code,Art.Code<300);
                if (!LanternArt[I].IsValid()) UE_LOG(LogTemp,Warning,TEXT("LANTERN_GAP nursery=%u count=%d"),Art.Code,Sprouts[I].Num());
            }
            return B->IsRegistered() ? Result::Pending : Result::Failed;
        }
        for (int I=0;I<FPlan::Kinds;++I)
        {
            if (Late && Sprouts[I].IsEmpty()) continue;
            const auto* B=Meshes[I].Get();
            if (!B || !B->IsRegistered() || B->GetInstanceCount()!=Sprouts[I].Num()) return Result::Failed;
            if (B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() || B->IsPSOPrecaching()) return Result::Pending;
        }
        if (Late)
        {
            const auto& Lanes=Owner.BankTrees.Lanes;
            auto* Registry=A->GetWorld()->template GetSubsystem<UWildlifeWorld>();
            TArray<Wilds::Warren::Mouth> Current;
            if (!Registry || !Registry->ReadWarrens(*A,Current) || Current.Num()!=Lanes.Num()) return Result::Failed;
            for (int I=0;I<Current.Num();++I)
                if (Current[I].Id!=Lanes[I].Id || Current[I].X!=Lanes[I].X || Current[I].Y!=Lanes[I].Y ||
                    Current[I].OutX!=Lanes[I].OutX || Current[I].OutY!=Lanes[I].OutY) return Result::Failed;
        }
        for (int I=0;I<FPlan::Kinds;++I)
        {
            auto& Ref=Meshes[I];
            if (Late && !Ref.IsValid()) continue;
            Ref->SetVisibility(true);
            if (auto* Art=LanternArt[I].Get()) Art->SetVisibility(true);
            S.YoungBatches.Add(Ref);
        }
        Published=true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (GroveStudy)
        {
            if (!ReportGroves(S))
                UE_LOG(LogTemp,Warning,TEXT("GROVE_INVALID layer=%d"),int(Late));
            GroveSources.Empty();
        }
#endif
        if (Late)
        {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Wildwood::ReviewLayer(TEXT("WoodlandBankFringe")))
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_BANK_FRINGE prefix=%016llx offers=%d families=%d stems=%d"),
                    PrefixKey,int(Draft->BankEnd-Draft->OriginalFringe),RiverFamilies,RiverStems);
            if (GroveStudy && !ReadGroves(S))
                UE_LOG(LogTemp,Warning,TEXT("GROVE_STAND invalid"));
            if (Wildwood::ReviewLayer(TEXT("WoodlandHillside")))
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_HILLSIDE prefix=%016llx groups=%d offers=%d families=%d stems=%d"),
                    HillPrefix,Draft->SlopeDraws,int(Rows.size()-Draft->BankEnd),HillFamilies,HillStems);
            if (Wildwood::ReviewLayer(TEXT("WoodlandBankFringe")))
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_CONTOUR active=%d candidates=%d posed=%016llx"),
                    int(Draft->GradeArc),Draft->GradeOffers,BankPoses);
            if (Wildwood::ReviewLayer(TEXT("WoodlandFlankWitness")) && !SampleFlanks(S))
                UE_LOG(LogTemp,Warning,TEXT("WOODLAND_FLANKS invalid"));
#endif
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_FRINGE patches=%d fir=%d birch=%d pine=%d beech=%d remote=%d negative_y=%d positive_y=%d ids=%016llx candidates=%d worker_ms=%.3f"),
                Patches,Sprouts[0].Num(),Sprouts[1].Num(),Sprouts[2].Num(),Sprouts[3].Num(),Remote,
                Approach[0],Approach[1],Signature,int(Rows.size()),Draft->FringeMs);
            return Result::Done;
        }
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
