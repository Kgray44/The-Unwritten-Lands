// Warm run on the same frozen land, independently resolved owners in
// reverse order. No scanning on Tick or dependence on graphics settings.
void Replay(const Ground& g,const Chart& c,const Grid& base,const Bank::Draft& draft,
            const Forest& forest,const Route& original,const Grid& proposal)
{
    const auto start=Clock::now();
    std::atomic_bool cancel=false;
    Forest other;
    assert(Populate(c,g,base,other,true));
    auto flipped=draft;
    std::reverse(flipped.Tiles.begin(),flipped.Tiles.end());
    assert(Populate(c,g,base,other,true,&flipped));
    assert(other.Signature()==forest.Signature() && other.Stems==forest.Stems);
    const auto id=original.Id;
    Grid result{};
    const auto clear=[&](Point x,Point y){return other.Covered(x,y) && other.Clear(x,y);};
    const auto active=[&](Snapshot k){return k==id;};
    const auto again=Prepare(g,c,base,result,id,cancel,clear,active);
    assert(again.Ready() && again.Feet==original.Feet && result.Base==proposal.Base &&
           again.LengthM==original.LengthM && again.Work.Popped==original.Work.Popped);
    std::printf("replay identical reverse owner order, warm_ms=%.2f\n",Ms(start));
    for(const auto answer:{std::optional<bool>(false),std::optional<bool>()})
    {
        const auto deny=[&](Point,Point){return answer;};
        const auto failed=Prepare(g,c,base,result,id,cancel,deny,active);
        assert(!failed.Ready() && result.Base==proposal.Base);
    }
    int visits=0;
    const auto edit=[&](Point,Point){if(++visits==12) cancel=true;return true;};
    const auto changed=Prepare(g,c,base,result,id,cancel,edit,active);
    assert(!changed.Ready() && changed.Rejected.Why==Problem::Stale && result.Base==proposal.Base);
    const auto t=Clock::now();
    assert(!Prepare(g,c,base,result,id,cancel,clear,active).Ready());
    std::printf("cancel_ms=%.5f prior_grid_unchanged=1\n",Ms(t));
    cancel=false;
    auto stale=id;++stale.Edits;
    assert(!Prepare(g,c,base,result,stale,cancel,clear,active).Ready());
}
