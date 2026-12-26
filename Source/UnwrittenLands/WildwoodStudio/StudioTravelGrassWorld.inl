namespace TravelStock=WildwoodStudio::HanamiTravelGrassStock;
namespace TravelArt=WildwoodStudio::ForestArt;
namespace TravelHorizon=WildwoodStudio::HanamiHorizonEcology;
using TravelState=WildwoodStudio::FStudioTravelGrassState;
std::set<uint64> TravelIds(const TravelArt::TilePlan& P){std::set<uint64> Ids;for(const auto& I:P.Items)Ids.insert(I.Id);return Ids;}
bool TravelActualIds(const TravelArt::FNativeTile& P,std::set<uint64>& Ids){
    if(unsigned(P.SeatedItems.Num())!=P.Instances)return false;
    for(const auto& I:P.SeatedItems)if(!I.Id||!I.Component.IsValid()||!I.Component->IsRegistered()||!Ids.insert(I.Id).second)return false;
    return true;
}
TravelState::FJob RankTravelGrass(const FWildwoodStudioRun& Run,FIntPoint Focus,FVector2D Walker){
    TravelState::FJob Result;Result.Focus=Focus;Result.RankOnly=true;
    const int32 Bound=int32(StudioExtent/16.);
    for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){
        const auto P=Focus+FIntPoint(X,Y);if(FMath::Abs(P.X)>=Bound||FMath::Abs(P.Y)>=Bound)continue;
        Result.Ranked.push_back({P.X,P.Y,TravelStock::Role::Broad});
    }
    const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    const std::vector<TravelArt::Placement> Empty;std::vector<TravelHorizon::Chunk> Rows;
    for(int Y=-7;Y<=7;++Y)for(int X=-7;X<=7;++X){
        const auto P=Focus+FIntPoint(X,Y);const TravelStock::Key K{P.X,P.Y,TravelStock::Role::Horizon};
        if(FMath::Abs(P.X)>=Bound||FMath::Abs(P.Y)>=Bound||!TravelStock::Range(K,Walker.X,Walker.Y,false))continue;
        auto Rank=TravelHorizon::Rank(Run.PopulationSeed,P.X,P.Y,Sample,Run.Crowns,Empty,Empty);if(Rank.Score>0.)Rows.push_back(Rank);
    }
    std::sort(Rows.begin(),Rows.end(),[](const auto& L,const auto& R){return L.Score!=R.Score?L.Score>R.Score:L.Id<R.Id;});
    // At most two source candidates per available horizon slot; complete
    // crown/clearance/physical stock rechecked before any actual admission.
    for(std::size_t I=0;I<std::min<std::size_t>(Rows.size(),2*TravelHorizon::MaxChunks);++I)Result.Ranked.push_back({Rows[I].X,Rows[I].Y,TravelStock::Role::Horizon});
    return Result;
}
TravelState::FJob PlanTravelGrass(const FWildwoodStudioRun& Run,FIntPoint Focus,TravelStock::Key Key){
    TravelState::FJob Work;Work.Focus=Focus;auto& Result=Work.Prepared;Result.Row.Tile=Key;
    const auto Sample=[&](double X,double Y){return PopulationSite(Run,X,Y);};
    const auto Clear=[&](const TravelArt::Placement& P){return ClearStudioArt(Run,P);};
    auto Near=MakeStudioArtPlan(Run,FIntPoint(Key.X,Key.Y),false);
    const auto Canopy=MakeStudioArtPlan(Run,FIntPoint(Key.X,Key.Y),true);
    if(Near.Truncated||Canopy.Truncated)return Work;
    // Actual same immutable canopy source, captured only for this supplemental
    // request, not retained for every one of the ordinary 841 canopy tiles.
    auto Metrics=Run.Crowns;Metrics.HanamiBroadField=false;Metrics.HorizonCaptureHalo=true;
    auto Halo=TravelArt::PlanTile(Run.PopulationSeed,Key.X,Key.Y,Sample,Clear,&Metrics,false,true,true,Run.Biome.Active(),false);
    if(Halo.Truncated)return Work;
    const auto& Crowns=Halo.HorizonCrownHalo;const auto& Midstory=Halo.HorizonMidstoryHalo;
    const auto Rank=TravelHorizon::Rank(Run.PopulationSeed,Key.X,Key.Y,Sample,Metrics,Crowns,Midstory);
    auto Supplement=WildwoodStudio::HanamiTravelGrassPlan::Build(Key.Layer,Near,Run.PopulationSeed,Sample,Clear,Run.Crowns,Crowns,Midstory,
        {TravelHorizon::MaxRootsPerChunk,TravelHorizon::MaxRootsPerChunk*TravelHorizon::SourceTriangleCeiling},true,true);
    if(Supplement.Truncated||Supplement.Items.empty())return Work;
    const bool Broad=Key.Layer==TravelStock::Role::Broad;
    Result.CanonicalNearIds=TravelIds(Near);Result.CanonicalOwnerIds=TravelIds(Broad?Near:Canopy);
    if(Result.CanonicalNearIds.size()!=Near.Items.size()||Result.CanonicalOwnerIds.size()!=(Broad?Near.Items.size():Canopy.Items.size()))return Work;
    Result.Row.Stock={Broad?Supplement.HanamiFieldRoots:Supplement.HorizonRoots,Broad?Supplement.HanamiFieldNearTriangles:0u,Broad?Supplement.HanamiFieldTallTriangles:Supplement.HorizonTriangles,Broad?Supplement.HanamiFieldPatches:0u};
    Result.Row.PlanDigest=TravelArt::FTravelGrassNative::Digest(Supplement);
    Result.Row.HabitatScore=Broad?Supplement.HanamiFieldEligibleM2:Rank.Score;
    Result.Row.CompleteCanonical=Result.Row.CompleteCrownHalo=Result.Row.PhysicalSample=Result.Row.SupplementOnly=true;
    Result.Supplement=MoveTemp(Supplement);return Work;
}
bool AdvanceTravelGrass(AIsland& Owner,UPrimitiveComponent& Terrain,FWildwoodStudioRun& Run,FVector2D Walker,FIntPoint Focus,double Now){
    auto& S=Run.TravelGrass;if(!S.Enabled||S.Hold)return false;
    if(S.Pending.IsValid()&&S.Pending.IsReady()){
        auto Result=S.Pending.Consume();
        if(Result.RankOnly){if(Result.Focus==Focus){S.RankedFocus=Focus;S.Ranked=MoveTemp(Result.Ranked);S.NextRank=0;}}
        else if(TravelStock::Range(Result.Prepared.Row.Tile,Walker.X,Walker.Y,false))
            S.Cache.insert_or_assign(Result.Prepared.Row.Tile,MoveTemp(Result.Prepared));
    }
    // Prune only plans outside actual world-fixed range. Resident old rows
    // use hysteresis, and the single lease book handles real retirement.
    for(auto It=S.Cache.begin();It!=S.Cache.end();){
        if(!TravelStock::Range(It->first,Walker.X,Walker.Y,S.Book.Resident().count(It->first)!=0))It=S.Cache.erase(It);else ++It;
    }
    if(!S.Pending.IsValid()){
        const auto* Immutable=&Run;
        if(!S.RankedFocus.IsSet()||S.RankedFocus.GetValue()!=Focus){S.RankedFocus.Reset();S.Pending=Async(EAsyncExecution::ThreadPool,[Immutable,Focus,Walker](){return RankTravelGrass(*Immutable,Focus,Walker);});}
        else while(S.NextRank<S.Ranked.size()){
            const auto Key=S.Ranked[S.NextRank++];if(S.Cache.count(Key))continue;
            S.Pending=Async(EAsyncExecution::ThreadPool,[Immutable,Focus,Key](){return PlanTravelGrass(*Immutable,Focus,Key);});break;
        }
    }
    // Existing physical tile must actually be ready before its supplement
    // participates in the stock lease; never fabricate readiness from a plan.
    const auto BaseFor=[&](const TravelStock::Key& K)->TravelArt::FNativeTile*{
        auto& Map=K.Layer==TravelStock::Role::Broad?Run.NearTiles:Run.CanopyTiles;
        auto* Tile=Map.Find(FIntPoint(K.X,K.Y));return Tile&&Tile->IsValid()?Tile->Get():nullptr;
    };
    std::vector<TravelStock::ReadyPlan> Rows;
    for(auto& Entry:S.Cache){
        auto& P=Entry.second;auto* Base=BaseFor(Entry.first);
        if(!Base||!Base->TravelBaseGeneration||P.Supplement.Items.empty())continue;
        // Source IDs compared to actual owner only on commit, to avoid an
        // O(full native root roster) scan every streaming tick.
        P.Row.CanonicalGeneration=Base->TravelBaseGeneration;Rows.push_back(P.Row);
    }
    const auto Wanted=TravelStock::Select(Rows,Walker.X,Walker.Y,S.Book.Resident());
    if(!Wanted.Valid||Now<S.NextNativeAt)return false;
    const auto Op=S.Book.Next(Wanted);if(Op.Kind==TravelStock::Operation::None)return false;
    S.NextNativeAt=Now+.15;
    auto* Base=BaseFor(Op.Plan.Tile);
    const auto Hold=[&](const TCHAR* Reason){S.Hold=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_TRAVEL_GRASS_HOLD tile=%d,%d reason=%s"),Op.Plan.Tile.X,Op.Plan.Tile.Y,Reason);return true;};
    if(!Base)return Hold(TEXT("actual canonical owner missing"));
    if(Op.Kind==TravelStock::Operation::Retire){
        if(Base->TravelGrassSupplement)Run.GroundLife.ReleaseArt(*Base->TravelGrassSupplement);
        if(!TravelArt::FTravelGrassNative::Retire(Owner,*Base,Op.Plan,true)||(S.SharedReservation&&Op.Plan.Tile.Layer==TravelStock::Role::Broad&&!Run.SharedSward.ReleaseTravel(Op.Plan,true))||!S.Book.CompleteRetirement(Op.Plan,true))return Hold(TEXT("actual retirement"));
        return true;
    }
    const auto& Prepared=S.Cache.at(Op.Plan.Tile);std::set<uint64> ActualOwner;
    if(!TravelActualIds(*Base,ActualOwner)||ActualOwner!=Prepared.CanonicalOwnerIds){
        S.Book.AbandonBuild(Op.Plan,true);return Hold(TEXT("actual canonical source ids differ"));
    }
    bool ActualNearResident=false;std::set<uint64> ActualNear;
    if(const auto* Near=Run.NearTiles.Find(FIntPoint(Op.Plan.Tile.X,Op.Plan.Tile.Y));Near&&Near->IsValid()){
        ActualNearResident=true;if(!TravelActualIds(**Near,ActualNear)||ActualNear!=Prepared.CanonicalNearIds){S.Book.AbandonBuild(Op.Plan,true);return Hold(TEXT("actual current near source ids differ"));}
    }else ActualNear=Prepared.CanonicalNearIds; // exactly same immutable near plan, no actual near instance
    const bool SharedBroad=S.SharedReservation&&Op.Plan.Tile.Layer==TravelStock::Role::Broad;
    if(SharedBroad){const int Reserved=Run.SharedSward.ReserveTravel(Op.Plan,Prepared.Supplement,Run.Crowns);
        if(Reserved!=1){if(!S.Book.AbandonBuild(Op.Plan,true))return Hold(TEXT("shared reservation abandon"));
            if(Reserved<0){UE_LOG(LogTemp,Display,TEXT("STUDIO_TRAVEL_SWARD_RESERVATION reject tile=%d,%d reason=actual_atlas_clearance_or_budget"),Op.Plan.Tile.X,Op.Plan.Tile.Y);auto It=S.Cache.find(Op.Plan.Tile);if(It!=S.Cache.end()){It->second.Supplement.Items.clear();It->second.Row.Stock={};}}
            return false;}
    }
    TSet<uint64> NearIds;for(auto Id:ActualNear)NearIds.Add(Id);FString Error;
    if(!TravelArt::FTravelGrassNative::Commit(Owner,Terrain,Terrain,Run.WindMode,*Base,Op.Plan,Prepared.Supplement,Base->TravelBaseGeneration,Op.Plan.PlanDigest,NearIds,true,Error)){
        const bool Abandoned=S.Book.AbandonBuild(Op.Plan,!Base->TravelGrassSupplement);
        if(SharedBroad&&!Run.SharedSward.AbortTravel(Op.Plan,!Base->TravelGrassSupplement))return Hold(TEXT("shared reservation abort"));
        UE_LOG(LogTemp,Error,TEXT("STUDIO_TRAVEL_GRASS_NATIVE_REJECT tile=%d,%d reason=%s actual_no_component=%d"),Op.Plan.Tile.X,Op.Plan.Tile.Y,*Error,int32(Abandoned));
        // A physically unsupported tile can be rejected, not counted, and
        // the other genuinely valid habitat still tested. Any asset/identity
        // or ownership failure holds the entire fixture.
        if(Abandoned&&(Error.Contains(TEXT("seat"),ESearchCase::IgnoreCase)||Error.Contains(TEXT("terrain support"),ESearchCase::IgnoreCase))){
            auto It=S.Cache.find(Op.Plan.Tile);if(It!=S.Cache.end()){It->second.Supplement.Items.clear();It->second.Row.Stock={};}
            return true;
        }
        return Hold(TEXT("native exact supplement"));
    }
    Base->TravelExpectedNearIds=MoveTemp(NearIds);
    if(SharedBroad&&!Run.SharedSward.CommitTravel(Op.Plan,Prepared.Supplement,true)){
        Run.GroundLife.ReleaseArt(*Base->TravelGrassSupplement);
        const bool Retired=TravelArt::FTravelGrassNative::Retire(Owner,*Base,Op.Plan,true);
        Run.SharedSward.AbortTravel(Op.Plan,Retired);S.Book.AbandonBuild(Op.Plan,Retired);return Hold(TEXT("shared reservation commit"));
    }
    if(!S.Book.CompleteBuild(Op.Plan,Wanted,true)){
        if(Base->TravelGrassSupplement)Run.GroundLife.ReleaseArt(*Base->TravelGrassSupplement);
        const bool Retired=TravelArt::FTravelGrassNative::Retire(Owner,*Base,Op.Plan,true);
        if(SharedBroad&&!Run.SharedSward.ReleaseTravel(Op.Plan,Retired))return Hold(TEXT("shared reservation stale release"));
        S.Book.AbandonBuild(Op.Plan,Retired);return Hold(TEXT("stale native registration"));
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_TRAVEL_GRASS_LEASE tile=%d,%d native_near_present=%d exact_near_source=1 actual_lease=1 optical=0"),Op.Plan.Tile.X,Op.Plan.Tile.Y,int32(ActualNearResident));
    return true;
}
