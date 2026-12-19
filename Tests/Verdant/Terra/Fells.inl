#include "Verdant/Terra/Fells.h"
namespace C=V::Fells;
// At fixed screen X, each terrain edge crossing gives one point on
// the vertical section through the camera. Depth is reciprocal-linear
// in projected space. A nearer crest only hides another wall when
// the section falls away and crosses the same screen row again.
struct Crossing {double Row,Depth;};
struct Lip {double Row,Depth;int Run;};
static std::array<double,1280> Skyline(const V::World& w,const Eye& e)
{
    const double pitch=e.Pitch*std::numbers::pi/180.;
    const double c=std::cos(pitch),s=std::sin(pitch);
    std::vector<std::vector<Crossing>> profile(1280);
    struct Screen {double Column,Row,Inverse;};
    const auto project=[&](int k){
        const double x=V::X(k)-e.X,z=w.HeightCm(k)*.01-e.Z;
        const double d=x*c+z*s;
        return Screen{640.+640.*(V::Y(k)-e.Y)/d,360.-640.*(z*c-x*s)/d,1./d};
    };
    for (int j=0;j<256;++j)
    for (int i=0;i<256;++i)
    {
        const int k=V::Index(i,j);
        if (V::X(k)<=e.X+1.) continue;
        for (auto [a,b]:{std::pair{k,k+1},std::pair{k,k+257},std::pair{k+1,k+257}})
        {
            auto l=project(a),r=project(b);
            if (l.Column>r.Column) std::swap(l,r);
            const int start=std::max(648,int(std::ceil(l.Column-.5)));
            for (int x=start;x<=1201 && x+.5<r.Column;++x)
            {
                const double t=(x+.5-l.Column)/(r.Column-l.Column);
                profile[x].push_back({Coast::Mix(l.Row,r.Row,t),1./Coast::Mix(l.Inverse,r.Inverse,t)});
            }
        }
    }
    std::array<double,1280> rows;
    rows.fill(720.);
    std::vector<Lip> prior,now;
    int widest=0,low=0,columns=0,events=0,end=0;
    double bottom=0.,range=0.;
    for (int x=648;x<=1201;++x)
    {
        auto& line=profile[x];
        std::sort(line.begin(),line.end(),[](auto a,auto b){return a.Depth<b.Depth;});
        now.clear();
        for (size_t i=0;i<line.size();++i)
        {
            const auto& p=line[i];
            if (p.Row>=rows[x]) continue;
            rows[x]=p.Row;
            if (x<680 || !i || p.Row<0. || p.Row>460. || i+1==line.size() ||
                line[i+1].Row<=p.Row) continue;
            size_t j=i+2;
            while (j<line.size() && line[j].Row>=p.Row) ++j;
            if (j==line.size()) continue;
            const auto& a=line[j-1];
            const auto& b=line[j];
            const double t=(p.Row-a.Row)/(b.Row-a.Row);
            const double far=1./Coast::Mix(1./a.Depth,1./b.Depth,t);
            if (far-p.Depth<=.5) continue;
            int run=1;
            for (const auto& q:prior)
                if (std::abs(q.Row-p.Row)<=4. && std::abs(q.Depth-p.Depth)<=2.) run=std::max(run,1+q.Run);
            now.push_back({p.Row,p.Depth,run});
            ++events;
            low+=p.Row>=240.;
            if (run>widest) {widest=run;end=x;bottom=p.Row;range=p.Depth;}
        }
        columns+=!now.empty();
        prior.swap(now);
    }
    if (w.Producer==C::Producer) assert(!low && widest<200 && columns>0);
    if (w.Producer==V::Cuesta::Producer) assert(low>500 && widest>200);
    std::printf("occlusion %08x cols=%d events=%d low=%d longest=%d ends=(%d,%.1f) distance=%.1f\n",
        w.Digest,columns,events,low,widest,end,bottom,range);
    return rows;
}
static void Sky(const V::World& w,const Eye& e)
{
    const auto v=Skyline(w,e);
    double dev=0.,turn=0.,drop=0.,climb=0.;
    int n=0;
    for (int i=680;i<=1050;++i)
    {
        if (v[i]<0.) continue;
        ++n;
        dev+=std::abs(v[i]-.5*(v[i-32]+v[i+32]));
        turn+=std::abs(v[i-1]+v[i+1]-2.*v[i]);
        drop=std::max(drop,v[i]-v[i-32]);
        climb+=std::max(0.,v[i]-v[i-1]);
    }
    assert(n==371);
    if (w.Producer==V::Fells::Producer) assert(dev/n>8. && drop>20. && climb>45.);
    std::printf("sky %08x n=%d dev64=%.2f turn=%.3f drop=%.1f reverse=%.1f rows",w.Digest,n,dev/n,turn/n,drop,climb);
    for (int x=660;x<1120;x+=24) std::printf(" %.0f",v[x]);
    std::puts("");
}

// Independently project the full gradient into the six incident sectors.
// Check right-angle faces and the 45-degree sectors at their other corners.
static double Descent(const V::World& w,int k)
{
    double steepest=0.;
    constexpr int row=V::Width;
    constexpr int ring[]={1,row,row-1,-1,-row,1-row,1};
    for (int i=0;i<6;++i)
    {
        const int a=k+ring[i],b=k+ring[i+1];
        const double ax=V::X(a)-V::X(k),ay=V::Y(a)-V::Y(k),az=.01*(w.HeightCm(k)-w.HeightCm(a));
        const double bx=V::X(b)-V::X(k),by=V::Y(b)-V::Y(k),bz=.01*(w.HeightCm(k)-w.HeightCm(b));
        const double det=ax*by-bx*ay;
        assert(det>0.);
        const double gx=(az*by-bz*ay)/det,gy=(bz*ax-az*bx)/det;
        steepest=std::max(steepest,az/std::hypot(ax,ay));
        if (ax*gy>=ay*gx && gx*by>=gy*bx) steepest=std::max(steepest,std::hypot(gx,gy));
    }
    return steepest;
}

struct Look {double X,Y,Z;};
static Look DivideRay(int px,int py)
{
    constexpr double rad=std::numbers::pi/180.;
    const double pitch=-33.967*rad,yaw=141.512*rad;
    const Look forward{std::cos(pitch)*std::cos(yaw),std::cos(pitch)*std::sin(yaw),std::sin(pitch)};
    const double a=std::hypot(forward.X,forward.Y),b=std::hypot(a,forward.Z);
    const double scale=std::tan(41.5*std::numbers::pi/180.)/640.;
    const double right=scale*(px-639.5),up=scale*(359.5-py);
    const double along=(a-up*forward.Z)/b;
    return {(along*forward.X-right*forward.Y)/a,(along*forward.Y+right*forward.X)/a,(forward.Z+up*a)/b};
}

static Look First(const V::World& w,int px,int py)
{
    const auto d=DivideRay(px,py);
    // Exact piecewise linear clearance along the ray between each
    // consecutive X, Y or X+Y lattice crossing.
    double t=0.,h=118.-w.At(164.,-97.)->ElevationM;
    for(int step=0;step<512;++step)
    {
        const auto edge=[&](double base,double v){
            if (std::abs(v)<1.e-12) return 1.e12;
            const double q=(base+v*(t+1.e-7))*.25;
            return (4.*(v<0.?std::ceil(q)-1.:std::floor(q)+1.)-base)/v;
        };
        const double end=std::min({edge(164.,d.X),edge(-97.,d.Y),edge(67.,d.X+d.Y)});
        const auto s=w.At(164.+end*d.X,-97.+end*d.Y);
        if (!s) return {};
        assert(end>t);
        const double after=118.+end*d.Z-s->ElevationM;
        if (after<=0.)
        {
            t+=(end-t)*h/(h-after);
            const Look p{164.+d.X*t,-97.+d.Y*t,118.+d.Z*t};
            const auto site=w.At(p.X,p.Y);
            assert(site && std::abs(p.Z-site->ElevationM)<1.e-6);
            return p;
        }
        h=after;t=end;
    }
    return {};
}


// Two orthogonal 24 m chords on the same dry slope. Count actual
// depth and normal changes separately from the fixed-XY relief.
static double Span(const V::World& w,double x,double y)
{
    const auto z=[&](double u,double v){return w.At(x+u,y+v)->ElevationM;};
    const double mid=z(0.,0.);
    return std::hypot(mid-.5*(z(12.,0.)+z(-12.,0.)),mid-.5*(z(0.,12.)+z(0.,-12.)));
}
static void Divide(const V::World& a,const V::World& b,const V::World& c)
{
    int n=0,deep=0,normal=0,cut=0,up=0;
    double before=0.,stock=0.,after=0.,avg=0.;
    for (int y=80;y<560;y+=5)
    for (int x=80;x<520;x+=5)
    {
        const auto p=First(b,x,y);
        if (p.Z<=15. || std::max(std::abs(p.X),std::abs(p.Y))>480.) continue;
        const auto v=b.At(p.X,p.Y);
        if (v->ChannelM<42. || v->CoastM<32.) continue;
        const auto q=First(c,x,y);
        if (q.Z<=0.) continue;
        const auto g=c.At(q.X,q.Y);
        ++n;
        const double delta=c.At(p.X,p.Y)->ElevationM-p.Z;
        up+=delta>2.;cut+=delta< -2.;
        avg+=std::abs(delta);
        deep+=std::hypot(p.X-q.X,p.Y-q.Y,p.Z-q.Z)>2.;
        normal+=v->NormalX*g->NormalX+v->NormalY*g->NormalY+v->NormalZ*g->NormalZ<std::cos(std::numbers::pi/9.);
        before+=Span(a,p.X,p.Y);stock+=Span(b,p.X,p.Y);after+=Span(c,p.X,p.Y);
    }
    assert(n>7500 && up>n/5 && cut>n/4 && deep>n/2 && normal>n/2);
    assert(after>stock*1.20 && after>before*1.20);
    std::printf("Divide dry=%d up=%d cut=%d mean=%.3f deep=%d normal20=%d 24m=%.3f/%.3f/%.3f\n",
        n,up,cut,avg/n,deep,normal,before/n,stock/n,after/n);
}

static void Controls(const V::World& base,const V::World& old,const V::World& fresh)
{
    V::Fells::RF::Land land(V::Count);
    V::Fells::RF::Reserve(base,land);
    int over[3]{},n[4]{},missing=0,diff=0,bad=0;
    double spans[4][3]{},grade=0.;
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=base.Nodes[k];
        const auto& b=fresh.Nodes[k];
        if (land[k].Locked && a.Cm!=b.Cm) ++diff;
        if (land[k].Basin && a!=b) ++bad;
        if (b.Cm<=0) continue;
        const int x=V::X(k),y=V::Y(k);
        const double slope=Descent(fresh,k);
        grade=std::max(grade,slope);
        if (!slope) ++missing;
        const bool far=std::hypot(x,y)>160. && a.Cm>=1500 && a.Bedrock>.5 && !land[k].Locked && land[k].Grade>=.4;
        const int region=int(x<0)+2*int(y<0);
        if (far) ++n[region];
        int j=0;
        for (const auto* w:{&base,&old,&fresh})
        {
            over[j]+=w->Nodes[k].TalusM>0.f && Descent(*w,k)>.620001;
            if (far) spans[region][j]+=Span(*w,x,y);
            ++j;
        }
    }
    std::printf("all land grade=%.3f trapped=%d reserve=%d basin=%d over=%d/%d/%d\n",grade,missing,diff,bad,over[0],over[1],over[2]);
    assert(!diff && !bad && !missing && over[2]<=over[1]);
    for (int k=0;k<4;++k) assert(n[k]>800 && spans[k][2]>spans[k][1]*1.25 && spans[k][2]>spans[k][0]*1.25);
    for (int k=0;k<4;++k) std::printf("R%d n=%d 24m=%.3f/%.3f/%.3f\n",k,n[k],
        spans[k][0]/n[k],spans[k][1]/n[k],spans[k][2]/n[k]);
}

static void Reject(const V::World& old,const V::World& w,const TerrainCheck::River& fit)
{
    const auto& f=w.Field;
    assert(C::Matches(f,8,w.Producer,w.Digest) && !V::Aretes::Matches(f,8,w.Producer,w.Digest));
    assert(!C::Matches(f,7,w.Producer,w.Digest) && !C::Matches(f,8,w.Producer,old.Digest));
    assert(!C::Matches(f,8,old.Producer,w.Digest) && !C::Generate({232,512.,84.}).Valid());
    assert(!C::Generate({204,512.,83.}).Valid() && !C::Generate({204,511.,84.}).Valid());
    assert(!V::Section(w,{204,old.Digest,old.Producer,8,1,0,4}).Valid());
    auto stale=w;
    const auto admit=[&]{return bool(C::Inspect(f,8,stale,fit.Course,fit.Budget));};
    stale.Producer=old.Producer;
    assert(!admit());
    stale.Producer=w.Producer;
    const int k=V::Index(145,132);
    ++stale.Nodes[k].Cm;
    assert(!admit());
    --stale.Nodes[k].Cm;
    stale.Course.Points[0].Index=V::Count;
    assert(!admit());
    auto flow=fit.Budget;
    flow.Gains[32]*=.5;
    assert(!C::Inspect(f,8,w,fit.Course,flow));
    flow=fit.Budget;
    flow.Supply.pop_back();
    assert(!C::Inspect(f,8,w,fit.Course,flow));
    auto r=fit.Course;
    r.Rocks=r.Rocks.first(1);
    assert(!C::Inspect(f,8,w,r,fit.Budget));
}

// Replay the new mass through the post-melt solve. Compare the final
// claims with the signed pre-slide state and an independent slope test.
static void Replay(const V::World& w,const C::Ledger& mass)
{
    auto before=V::Drumlins::Generate(w.Field);
    C::RF::Land land(V::Count);
    C::Ledger sum;
    const auto start=Clock::now();
    assert(C::Ice::Form(before,land,sum));
    const double form=Elapsed(start);
    const auto slide=Clock::now();
    assert(C::Ice::Spill(before,land,sum));
    const double spill=Elapsed(slide);
    int loose=0,added=0,worse=0;
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=before.Nodes[k];
        const auto& b=w.Nodes[k];
        const auto& s=land[k];
        assert(s.Deposit-s.Removed==b.Cm-a.Cm);
        assert(!s.Locked || a.Cm==b.Cm);
        assert(std::abs(.01*(b.Cm-a.Cm)-(b.SedimentM-a.SedimentM-b.ScourM+a.ScourM))<.00001);
        if (a.Cm<=0) continue;
        assert(s.Next>=0 && w.HeightCm(s.Next)<b.Cm);
        const double prior=Descent(before,k),slope=Descent(w,k);
        loose+=a.TalusM>0.f && prior>.620001;
        worse+=b.TalusM>0.f && slope>std::max(.620001,prior+.000001);
        if (s.Deposit) {++added;assert(slope<=.620001);}
    }
    assert(sum.Melt.CutCm==sum.Melt.FanCm+sum.Melt.ExportCm);
    assert(sum.CutCm==mass.CutCm && sum.ExportCm==mass.ExportCm);
    assert(sum.CutCm==sum.TalusCm+sum.FinesCm+sum.ExportCm);
    std::printf("early_ms=%.3f spill_ms=%.3f over_before=%d added=%d worse=%d melt=%d fan=%d export=%d\n",
        form,spill,loose,added,worse,sum.Melt.CutCm,sum.Melt.FanCm,sum.Melt.ExportCm);
    assert(!worse && added>0);
    const auto reflow=Clock::now();
    assert(C::RF::Rebuild(before,land,sum.ExportCm));
    std::printf("reflow_ms=%.3f scratch=%zu\n",Elapsed(reflow),size_t(before.Cost.ScratchBytes));
    assert(before.Nodes==w.Nodes && before.Digest==w.Digest);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    const auto old=V::Aretes::Generate(f),cut=V::Cuesta::Generate(f);
    assert(old.Digest==0xcdc194a5u && cut.Digest==0x974c7610u);
    C::Ledger mass;
    const auto start=Clock::now();
    const auto w=C::Generate(f,&mass);
    std::printf("Fells %08x ms=%.3f cut=%d talus=%d fines=%d export=%d\n",
        w.Digest,Elapsed(start),mass.CutCm,mass.TalusCm,mass.FinesCm,mass.ExportCm);
    assert(w.Valid() && w.Digest==C::Signature);
    assert(!V::Cuesta::Matches(f,8,w.Producer,w.Digest));
    constexpr Eye eyes[]={{35.7300,.0003,10.2728,.163},{39.4950,.0173,9.6410,-.420},{43.2575,.0190,9.4311,-.083}};
    for (const auto& e:eyes)
    {
        Sky(old,e);Sky(cut,e);Sky(w,e);
        assert(Test(old,e)==0 && Test(cut,e)>200 && Test(w,e)==0);
    }
    Controls(old,cut,w);
    Divide(old,cut,w);
    Replay(w,mass);
    TerrainCheck::River control(old),fit(w);
    const auto proof=C::Inspect(f,8,w,fit.Course,fit.Budget);
    assert(proof && !C::Inspect(f,8,old,fit.Course,fit.Budget));
    Reject(old,w,fit);
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest);
    const auto walk=Approach(w,fit.Course,proof->Route,grid);
    std::printf("arrival %d forward=%.3f turn=%.3f resume=%.3f flux=%.9g\n",
        walk.Starts,walk.Forward,walk.Cross,walk.Resume,proof->MaxFluxErrorM3s);
    assert(walk.Clear() && walk.Starts>=7 && walk.Forward>1.8 && proof->Route.MaxGrade<.22);
    control.Stock(old);
    fit.Stock(w);
    TerrainCheck::CompareCreek(control,fit);
    for (const auto& s:fit.Sites) assert(Seated(w,fit.Course,s)>.015);
    Fields(w);
    Seams(w);
}
