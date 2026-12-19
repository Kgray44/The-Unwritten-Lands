#include "CrestView.h"
#include <chrono>
#include <cstdio>
#ifdef NDEBUG
#error Crest checks require assertions
#endif

int main()
{
    using namespace Terra::Crest;
    using TerraTest::ViewPoint;
    TerraTest::Survey s(1166);
    // Independent support gradients at two interiors of every 4 m
    // cell. Compare the unweathered rib guides with a uniform dip.
    Supports stock{};
    for (int j=0;j<=Rows;++j)
    for (int i=0;i<=Columns;++i) stock[i+j*(Columns+1)]=s.Ground(X0+i*4,Y0+j*4);
    const auto lines=Trace(stock);
    double traced=0.,uniform=0.,minGrade=90.,maxGrade=0.;
    constexpr double degrees=180./std::numbers::pi;
    for (int y=0;y<Rows;++y)
    for (int x=0;x<Columns;++x)
    for (int q:{1,3})
    {
        const int i=4*x+q,j=4*y+q,k=i+j*Width;
        const double dx=s.Ground(X0+i+.5,Y0+j)-s.Ground(X0+i-.5,Y0+j);
        const double dy=s.Ground(X0+i,Y0+j+.5)-s.Ground(X0+i,Y0+j-.5);
        const double grade=degrees*std::atan(std::hypot(dx,dy));
        minGrade=std::min(minGrade,grade);
        maxGrade=std::max(maxGrade,grade);
        const double across=lines[k+1]-lines[k-1],along=lines[k+Width]-lines[k-Width];
        assert(across>0. && dy<0.);
        const double expected=std::atan(dx/dy);
        traced+=degrees*std::abs(std::atan(-along/across)-expected);
        uniform+=degrees*std::abs(std::atan(-.245)-expected);
    }
    std::printf("grade_deg=%.3f..%.3f mean_error_deg uniform=%.3f traced=%.3f\n",
        minGrade,maxGrade,uniform/(2*Rows*Columns),traced/(2*Rows*Columns));
    assert(traced<uniform*.50);
    TerraTest::Faces sites(s);
    const Masks& masks=sites.Masks;
    assert(sites.Roots==0 && sites.Rocks==9 && sites.Scarps==2);
    int reads=0;
    auto dry=[&](double x,double y,double& z){++reads; z=s.Ground(x,y);return true;};
    auto make=[&](const Masks& m){return Build(s.Field,7,s.Digest,1,true,m,dry);};
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    const auto a=make(masks);
    const double first=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    assert(reads==102 && !a.Faces.empty() && a.Points.size()==W*H);
    auto reverse=masks;
    std::reverse(reverse.Items.begin(),reverse.Items.begin()+reverse.Count);
    std::array<double,50> times;
    for (double& ms:times)
    {
        start=Clock::now();
        const auto b=make(reverse);
        ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        assert(a.Faces==b.Faces);
        for (int i=0;i<W*H;++i)
        {
            const auto& u=a.Points[i];
            const auto& v=b.Points[i];
            assert(u.Z==v.Z && u.Coverage==v.Coverage && u.R==v.R && u.G==v.G && u.B==v.B);
        }
    }
    std::sort(times.begin(),times.end());
    assert(Build(s.Field,7,s.Digest,2,true,masks,dry).Points.empty());
    assert(Build(s.Field,7,s.Digest,1,false,masks,dry).Points.empty());
    assert(Build(s.Field,7,s.Digest+1,1,true,masks,dry).Points.empty());
    assert(Build(s.Field,6,s.Digest,1,true,masks,dry).Points.empty());
    assert(Build({109,512.,84.},7,s.Digest,1,true,masks,dry).Points.empty());
    auto changed=[&](double x,double y,double& z)
    {
        dry(x,y,z);
        if (x==61 && y==-99) z+=.001;
        return true;
    };
    auto wet=[&](double x,double y,double& z){return dry(x,y,z) && (x!=67 || y!=-105);};
    assert(Build(s.Field,7,s.Digest,1,true,masks,changed).Points.empty());
    assert(Build(s.Field,7,s.Digest,1,true,masks,wet).Points.empty());
    auto bad=masks;
    for (int count:{-1,Terra::Outcrop::MaxExclusions+1})
    {
        bad.Count=count;
        bad.Add(60.,-102.,1.);
        assert(!bad.Valid && make(bad).Points.empty());
        bad=masks;
    }
    bad.Items[0].X=NAN;
    assert(make(bad).Points.empty());
    bad=masks;
    bad.Add(NAN,1.,.25); assert(make(bad).Points.empty());
    bad=masks; bad.Add(64.,-99.,0.); assert(make(bad).Points.empty());
    bad=masks; bad.Add(60.,-102.,20.); assert(make(bad).Faces.empty());
    bad=masks; for (int i=0;i<65;++i) bad.Add(57.,-100.,.5);
    assert(make(bad).Points.empty());
    bad=masks; bad.Add(61.06,-102.91,.002);
    assert(make(bad).Faces.size()<a.Faces.size());

    double nearest=1.e6,minBed=1.e6,maxBed=-1.e6,minRiver=1.e6,maxLift=0.,area=0.;
    int feather=0,used=0;
    std::vector<bool> seen(W*H);
    for (int i=0;i<W*H;++i)
    {
        const auto& p=a.Points[i];
        const double z=s.Ground(p.X,p.Y);
        assert(std::abs(p.Z-p.Offset-z)<1.e-10 && p.Offset>=-.032 && p.Offset<=.05);
        assert(p.Coverage>=0.f && p.Coverage<=1.f);
        if (p.Offset<=0.) assert(!p.Coverage);
        if (p.Coverage>0.f && p.Coverage<1.f) ++feather;
        if (i<W || i>=W*(H-1) || i%W==0 || i%W==W-1) assert(p.Offset<0.);
        minBed=std::min(minBed,z);
        maxBed=std::max(maxBed,z);
        minRiver=std::min(minRiver,s.ToCourse(p.X,p.Y));
        maxLift=std::max(maxLift,p.Offset);
    }
    for (size_t i=0;i<a.Faces.size();i+=3)
    {
        const auto& u=a.Points.at(a.Faces[i]);
        const auto& v=a.Points.at(a.Faces[i+1]);
        const auto& w=a.Points.at(a.Faces[i+2]);
        const double signedArea=(v.X-u.X)*(w.Y-u.Y)-(w.X-u.X)*(v.Y-u.Y);
        assert(std::abs(signedArea+Pitch*Pitch)<1.e-12);
        const double z=s.Ground((u.X+v.X+w.X)/3.,(u.Y+v.Y+w.Y)/3.);
        const double lift=(u.Offset+v.Offset+w.Offset)/3.;
        assert(std::abs(z+lift-(u.Z+v.Z+w.Z)/3.)<1.e-10);
        if (lift>0.) area+=.5*Pitch*Pitch;
        for (int j=0;j<3;++j)
        {
            const int index=a.Faces[i+j];
            if (!seen[index]) {seen[index]=true;++used;}
        }
        for (int n=0;n<masks.Count;++n)
        {
            auto d=masks.Items[n];
            bool inside=true;
            for (int j=0;j<3;++j)
            {
                const auto& p=a.Points[a.Faces[i+j]];
                const auto& q=a.Points[a.Faces[i+(j+1)%3]];
                const double x=d.X-p.X,y=d.Y-p.Y,dx=q.X-p.X,dy=q.Y-p.Y;
                inside&=dx*y-dy*x<=0.;
                const double t=std::clamp((dx*x+dy*y)/(dx*dx+dy*dy),0.,1.);
                nearest=std::min(nearest,std::hypot(x-t*dx,y-t*dy)-d.Radius);
            }
            assert(!inside);
        }
    }
    assert(used<W*H && area>90. && feather>500 && minRiver>60. && nearest>0.);
    std::printf("v7 %08x trees=%d rocks=%d scarps=%d staged=%d/%d tris=%zu capacity_B=%zu "
        "area_m2=%.3f bed_m=%.3f..%.3f lift_mm=%.3f gap_m=%.3f course_m=%.3f feather=%d\n",
        s.Digest,sites.Roots,sites.Rocks,sites.Scarps,used,W*H,a.Faces.size()/3,a.Bytes(),
        area,minBed,maxBed,maxLift*1000.,nearest,minRiver,feather);
    std::printf("first_ms=%.4f warm50_p50_p95_p99_max_ms=%.4f/%.4f/%.4f/%.4f\n",
        first,times[24],times[47],times[49],times[49]);

    auto point=[&](double x,double y,double h){return ViewPoint{x,y,s.Ground(x,y)+h};};
    const auto from=point(68.,-102.,1.65),to=point(64.,-103.,1.65),aim=point(60.,-104.,.10);
    double clearance=1.e6,obstacle=1.e6;
    std::printf("V01-ribs projected_area_percent");
    for (int step=-1;step<=96;++step)
    {
        const auto eye=step<0 ? from-(to-from).Unit()*3. : from+(to-from)*(1.-std::abs(48-step)/48.);
        for (int k=0;k<masks.Count;++k)
        {
            const auto& m=masks.Items[k];
            obstacle=std::min(obstacle,std::hypot(eye.X-m.X,eye.Y-m.Y)-m.Radius);
        }
        if (step<0) continue;
        clearance=std::min(clearance,eye.Z-s.Ground(eye.X,eye.Y));
        if (step%8) continue;
        const double percent=Project(s,a,eye,aim);
        assert(percent>25. && percent<65.);
        std::printf(" %.1f",percent);
    }
    assert(clearance>1.6 && obstacle>1.6);
    std::printf("\nPASS V01-ribs camera_ground_m=%.3f horizontal_clearance_m=%.3f\n",clearance,obstacle);
}
