#include "CrestView.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/NorthFace.h"
#include <chrono>
#include <cstdio>
#ifdef NDEBUG
#error North checks require assertions
#endif

int main()
{
    using namespace Terra::North;
    using TerraTest::ViewPoint;
    using Disk=Terra::Outcrop::Disk;
    TerraTest::Survey survey(1166);
    const auto& f=survey.Field;
    int trees=0;
    auto sites=TerraTest::ShelfSites(survey,[](double x,double y,double r)
    {
        return x>=-3.-r && x<=31.+r && y>=129.-r && y<=167.+r;
    },trees);
    Masks masks;
    std::vector<Disk> obstacles;
    auto include=[&](const Disk& p)
    {
        const int before=masks.Count();
        masks.Add(p.X,p.Y,p.Radius);
        if (masks.Count()!=before) obstacles.push_back(p);
    };
    for (const auto& p:sites) include(p);
    const int plants=masks.Count();
    // FacesOfRock uses half the pitch of the 72-cell half island.
    for (int j=36;j<=46;++j)
    for (int i=-1;i<=8;++i)
    {
        const double x=(i+Coast::Unit(f.Seed,i,j,985))*(512./144.);
        const double y=(j+Coast::Unit(f.Seed,i,j,986))*(512./144.);
        const auto b=Mosaic::Bedding(f,i,j,x,y,[&](double u,double v){return survey.Ground(u,v);});
        if (!b.Width) continue;
        const double reach=std::hypot(1.61*b.Width,.96*b.Height)+.17;
        bool occupied=false;
        for (int k=0;k<int(sites.size());++k)
        {
            const auto& p=sites[k];
            if (std::hypot(x-p.X,y-p.Y)<reach+(k<trees?.25:p.Radius-.20)) occupied=true;
        }
        assert(survey.ToCourse(x,y)>120.);
        if (!occupied) include({x,y,reach});
    }
    assert(plants==0 && masks.Count()==5);
    int reads=0;
    auto dry=[&](double x,double y,double& z){++reads; z=survey.Ground(x,y); return true;};
    Support ground;
    auto build=[&](const Masks& disks){return Build(f,7,survey.Digest,1,true,disks,dry,ground);};
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    auto a=build(masks);
    const double first=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    std::printf("reads=%d roots_rocks=%d scarps=%d faces=%zu\n",reads,plants,masks.Count()-plants,a.Faces.size()/3);
    assert(reads==62 && masks.Valid() && !a.Faces.empty() && a.Points.size()==W*H);
    Masks reverse;
    for (auto it=obstacles.rbegin();it!=obstacles.rend();++it) reverse.Add(it->X,it->Y,it->Radius);
    std::array<double,30> times;
    for (auto& ms:times)
    {
        start=Clock::now();
        const auto b=build(reverse);
        ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        assert(b.Faces==a.Faces);
        for (int i=0;i<W*H;++i)
        {
            const auto& p=a.Points[i];
            const auto& q=b.Points[i];
            assert(p.Z==q.Z && p.Coverage==q.Coverage && p.R==q.R && p.G==q.G && p.B==q.B);
        }
    }
    std::sort(times.begin(),times.end());
    auto bad=masks;
    bad.Add(NAN,147.,1.);
    assert(build(bad).Points.empty());
    bad=masks;
    for (int i=0;i<65;++i) bad.Add(14.,147.,.25);
    assert(build(bad).Points.empty());
    bad=masks;
    bad.Add(14.,148.,18.);
    assert(build(bad).Faces.empty());
    // Put a small obstruction between grid nodes on an exposed face.
    // Even a corner of any retained triangle must clear its whole disk.
    const auto live=std::find_if(a.Points.begin(),a.Points.end(),[](const auto& p){return p.Coverage==1.f;});
    assert(live!=a.Points.end());
    const double x0=live->X+.5*Pitch,y0=live->Y-.5*Pitch;
    bad=masks;
    bad.Add(x0,y0,.02);
    const auto cut=build(bad);
    assert(!cut.Faces.empty() && cut.Faces.size()<a.Faces.size());
    for (int index:cut.Faces)
    {
        const auto& p=cut.Points[index];
        assert(std::hypot(p.X-x0,p.Y-y0)>.02);
    }
    Support dummy;
    assert(Build(f,7,survey.Digest,2,true,masks,dry,dummy).Points.empty());
    assert(Build(f,7,survey.Digest,1,false,masks,dry,dummy).Points.empty());
    assert(Build(f,7,1,1,true,masks,dry,dummy).Points.empty());
    auto wet=[&](double x,double y,double& z){return dry(x,y,z) && !(x==13 && y==145);};
    auto moved=[&](double x,double y,double& z){dry(x,y,z);if (x==16 && y==148) z+=.001;return true;};
    assert(Build(f,7,survey.Digest,1,true,masks,wet,dummy).Points.empty());
    assert(Build(f,7,survey.Digest,1,true,masks,moved,dummy).Points.empty());

    double gap=1.e6,peak=0.,maxN=0.,maxGB=0.,course=1.e6,area=0.,minRatio=1.e6,maxRatio=0.;
    int contacts=0,edge=0,full=0,used=0;
    std::array<bool,W*H> seen{};
    for (size_t k=0;k<a.Faces.size();k+=3)
    {
        ViewPoint pos[3];
        bool buried=false;
        double lift=0.;
        for (int n=0;n<3;++n)
        {
            const int index=a.Faces[k+n];
            const auto& p=a.Points.at(index);
            pos[n]={p.X,p.Y,p.Z};
            const auto frame=ground.At(p.X,p.Y);
            assert(p.Z>7.);
            assert(std::abs(p.Z-p.Offset-survey.Ground(p.X,p.Y))<1.e-10);
            lift+=p.Offset/3.;
            buried|=p.Offset<=0.;
            maxN=std::max(maxN,frame.Normal.Z);
            maxGB=std::max(maxGB,frame.GB);
            peak=std::max(peak,p.Offset);
            if (seen[index]) continue;
            seen[index]=true;
            ++used;
            const auto alpha=std::round(255.*p.Coverage);
            edge+=alpha>0. && alpha<255.;
            full+=alpha==255.;
            course=std::min(course,survey.ToCourse(p.X,p.Y));
        }
        if (buried)
        {
            ++contacts;
            for (int n=0;n<3;++n) assert(a.Points[a.Faces[k+n]].Coverage==0.f);
        }
        const auto p=(pos[0]+pos[1]+pos[2])*(1./3.);
        assert(std::abs(p.Z-lift-survey.Ground(p.X,p.Y))<1.e-10);
        const auto u=pos[1]-pos[0],v=pos[2]-pos[0],normal=v.Cross(u);
        assert(std::abs(normal.Z-Pitch*Pitch)<1.e-10);
        area+=lift>0.?.5*normal.Z:0.;
        const ViewPoint strike{.33916,-.93425,-.11024},rise{.60339,.12613,.78741};
        const double ratio=normal.Unit().Dot(strike.Cross(rise));
        minRatio=std::min(minRatio,ratio); maxRatio=std::max(maxRatio,ratio);
        for (const auto& d:obstacles)
        {
            bool inside=true;
            for (int n=0;n<3;++n)
            {
                const auto e=pos[(n+1)%3]-pos[n];
                const double x=d.X-pos[n].X,y=d.Y-pos[n].Y;
                inside&=e.X*y-e.Y*x<=0.;
                const auto t=std::clamp((e.X*x+e.Y*y)/(e.X*e.X+e.Y*e.Y),0.,1.);
                gap=std::min(gap,std::hypot(x-e.X*t,y-e.Y*t)-d.Radius);
            }
            assert(!inside);
        }
    }
    std::printf("staged=%d/%d edge=%d full=%d contacts=%d gap=%.3f peak_mm=%.3f course=%.3f area=%.3f "
        "Nz=%.6f GB=%.6f chart=%.4f..%.4f\n",used,W*H,edge,full,contacts,gap,1000.*peak,course,area,
        maxN,maxGB,minRatio,maxRatio);
    std::printf("capacity_B=%zu first_ms=%.4f warm30_ms_p50_p95_worst=%.4f/%.4f/%.4f\n",
        a.Bytes(),first,times[14],times[28],times[29]);
    assert(contacts && edge && full && gap>0. && peak<.030 && course>150. && area>0.);
    assert(maxN<=.80 && maxGB<=.026 && minRatio>.80);
    std::printf("V01 projected_area_percent");
    const auto from=ViewPoint{11.,152.,survey.Ground(11.,152.)+1.72};
    const auto to=ViewPoint{11.,149.,survey.Ground(11.,149.)+1.72};
    const auto aim=ViewPoint{25.,0.,survey.Ground(25.,0.)+15.};
    assert(std::abs(from.Z-74.510)<.0001 && std::abs(to.Z-72.785)<.0001);
    for (int i=0;i<=96;i+=8)
    {
        const auto eye=from+(to-from)*(1.-std::abs(48-i)/48.);
        const auto value=Project(survey,a,eye,aim);
        assert(value>2. && value<10.);
        std::printf(" %.2f",value);
    }
    std::puts("\nPASS 107 north substrate and contacts");
}
