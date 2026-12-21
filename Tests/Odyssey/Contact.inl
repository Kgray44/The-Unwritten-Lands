// Read the same source triangles and winding as SurveyWalk. The fixture
// is a static dry upper on non-channel terrain only. It does not register
// UE collision, model the airborne sheet, or grant movement rights.
struct StaticBed
{
    const Ground& Landform;
    const Grid& Mask;
    Land::Upper::Key Live;
    mutable int Reads=0;
    bool Current(Land::Upper::Key k) const{return k==Live;}
    std::optional<Land::Passage::Registered> Read(Land::Upper::Key k,Land::Passage::Address a) const
    {
        const int d=a.Primitive%2,x=a.U*64+a.Primitive/2%64+d,y=a.V*64+a.Primitive/128+d;
        const int step=d?-1:1;
        if(!Current(k) || Mask.Offset(x,y,step)<0) return {};
        const auto h=[&](int i,int j){
            const auto f=Landform.Face(i,j);
            assert(f);return float(100.*f->Height(i,j));};
        ++Reads;
        return Land::Passage::Registered{k,a,{h(x,y),h(x,y+step),h(x+step,y)}};
    }
    std::optional<Land::Upper::Envelope> Bound(Land::Upper::Key k,Land::Triangle t) const
    {
        const auto pad=Landform.Footprint(t.X+.5*t.Step,t.Y+.5*t.Step,.708);
        if(!pad || pad->MinBankM<=0. || pad->MinCoastM<=0.) return {};
        return Land::Upper::Envelope{k,t,{0.,0.,0.}};
    }
};

void ContactTest(const Ground& g,const Chart& c,const Grid& grid,const Forest& forest,const Route& r)
{
    const Land::Upper::Key live{c.Signature(),g.Digest(),51,52};
    StaticBed bed{g,grid,live};
    const auto current=[&](auto id,auto k){return id==r.Id && k==live;};
    const auto clear=[&](auto k,Point a,Point b){return k==live && forest.Clear(a,b);};
    Admission state{r.Id,live,true,true,true,true,false};
    assert(!Offer(c,g,r,state,bed,clear,current));
    state.OccupancyComplete=true; // test the binding separately
    const auto spawn=Offer(c,g,r,state,bed,clear,current);
    assert(spawn && spawn->Feet==c.Start);
    state.Fresh=false;
    assert(!Offer(c,g,r,state,bed,clear,current));
    state.Fresh=true; ++state.Draft.Edits;
    assert(!Offer(c,g,r,state,bed,clear,current));
    assert(!AtListener(r.Id,state.Draft,true,true,true,50.,40.).Draw);
    assert(!AtListener(r.Id,r.Id,false,true,true,50.,40.).Listen);
    assert(!AtListener(r.Id,r.Id,true,true,false,10.,10.).Listen);
    assert(AtListener(r.Id,r.Id,true,true,true,120.,91.).Listen);
    assert(!AtListener(r.Id,r.Id,true,true,true,120.,95.).Listen);
    const auto read=[&](auto k,auto a){return bed.Read(k,a);};
    const auto bound=[&](auto k,auto t){return bed.Bound(k,t);};
    state.Draft=r.Id;
    state.OccupancyComplete=false;
    assert(!Verify(g,r,0,state,read,bound,clear,current));
    state.OccupancyComplete=true;
    ++state.Live.Terrain;
    assert(!Verify(g,r,0,state,read,bound,clear,current));
    assert(!Offer(c,g,r,state,bed,clear,current));
    state.Live=live;
    ++state.Draft.Occupancy;
    assert(!Verify(g,r,0,state,read,bound,clear,current));
    assert(!Offer(c,g,r,state,bed,clear,current));
    state.Draft=r.Id;
    const auto oneWay=[&](auto,Point p,Point q){
        return Path::Range(r.Feet[0],p)<Path::Range(r.Feet[0],q);};
    assert(!Verify(g,r,0,state,read,bound,oneWay,current));
    assert(!Verify(g,r,0,state,read,bound,clear,[](auto,auto){return false;}));
    assert(!Verify(g,r,0,state,read,[](auto,auto){return std::optional<Land::Upper::Envelope>{};},clear,current));
    int i=0;
    for(;i+1<int(r.Feet.size());++i)
        if(!Verify(g,r,i,state,read,bound,clear,current)) break;
    if(c.Seed==204) assert(i+1==int(r.Feet.size()));
    std::printf("dry_static_both=%d/%zu reads=%d first_stop_or_end=%.2f,%.2f\n",i,r.Feet.size()-1,bed.Reads,r.Feet[i].X,r.Feet[i].Y);
}
