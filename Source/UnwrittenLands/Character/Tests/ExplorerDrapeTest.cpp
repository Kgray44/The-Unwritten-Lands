// Standalone C++17. Compile with EXPLORER_TEST_MAIN. No engine or renderer.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main()
{
    using namespace ExplorerDrape;
    constexpr int Hem=Cloth::N-Cloth::W/2-1;
    Cloth cloth;
    Frame f;
    // The two-argument path keeps the original unculled sleeve loop.
    // Compare all three float representations, including signed zero.
    static_assert(sizeof(Point)==3*sizeof(float));
    int compared=0, skipped=0, contacts=0;
    auto project=[&](Point& p,const Frame& frame,float bound)
    {
        Point reference=p;
        Cloth::Project(reference,frame);
        // Count only definite skips. The body can cull additional points,
        // and the pack can move points forward before the sleeve test.
        if (!frame.Pack && p.z>-87.f && p.x<bound) ++skipped;
        Cloth::Project(p,frame,bound);
        assert(std::memcmp(&p,&reference,sizeof(Point))==0);
        ++compared;
    };
    {
        // Reconstructing the far endpoint from the axis can round below
        // Back. Include both sides of the exact and expanded boundaries.
        Frame edge;
        auto& s=edge.Sleeves[0];
        s.Fit({64,24,-18},{-16.000006f,24,-18},10.f);
        const float bound=edge.SleeveBack();
        const float end=s.Start.x+s.Axis.x-s.Radius;
        assert(bound<end && end<s.Back);
        for (float x : {bound,end,s.Back})
        for (float toward : {-100.f,x,100.f})
        {
            Point p{std::nextafter(x,toward),24,-18};
            project(p,edge,bound);
            assert(p.x<=end);
        }
    }
    auto run=[&](float moisture)
    {
        cloth.Fit(116,86,moisture);
        for(int i=0;i<450;++i) cloth.Advance(f);
        return cloth.Position[Hem];
    };
    {
        int corrected=0;
        float worstReset=0.f, worstFit=0.f, peakStep=0.f, velocityError=0.f;
        for (float wind : {-620.f,0.f,575.f})
        for (float wet : {0.f,.5f,1.f})
        for (float speed : {0.f,430.f,760.f})
        {
            Frame load;
            load.Wind={wind,210.f,0.f};
            load.Velocity.x=speed;
            load.Gust=.64f;
            load.HemGust=.87f;
            cloth.Fit(116,86,wet);
            for (int i=0;i<125;++i) cloth.Advance(load,i==0);
            const auto old=cloth.Position, prev=cloth.Previous;
            const float travel=cloth.TravelPhase,eddy=cloth.EddyPhase;
            cloth.FitPack(load);
            assert(!std::memcmp(&old,&cloth.Position,sizeof(old)));
            load.Pack=true;
            cloth.FitPack(load);
            assert(travel==cloth.TravelPhase && eddy==cloth.EddyPhase);
            for (int k=0;k<Cloth::N;++k)
            {
                const auto p=cloth.Position[k];
                const float shift=(p-old[k]).Square();
                if (shift>0.f) ++corrected;
                if (k<Cloth::W || old[k].z<=load.Hips.z+2.f || std::abs(old[k].y)>=18.f)
                    assert(shift==0.f);
                const auto loss=(p-cloth.Previous[k])-(old[k]-prev[k]);
                velocityError=std::max(velocityError,std::sqrt(loss.Square()));
                assert(loss.Square()<1.e-8f && cloth.Moisture[k]==wet);
            }
            worstReset=std::max(worstReset,std::sqrt((old[Hem]-cloth.Rest[Hem]).Square()));
            worstFit=std::max(worstFit,std::sqrt((old[Hem]-cloth.Position[Hem]).Square()));
            for (int i=0;i<60;++i)
            {
                if (i==30) load.Pack=false;
                const Point prior=cloth.Position[Hem];
                cloth.Advance(load);
                const float step=std::sqrt((prior-cloth.Position[Hem]).Square());
                assert(std::isfinite(step) && step<20.f);
                peakStep=std::max(peakStep,step);
            }
        }
        assert(corrected>0 && worstFit==0.f && worstReset>1.f);
        std::printf("PACK_CHANGE PASS 27 loads corrected=%d max_instant_hem_cm reset=%.3f fit=%.3f max_hem_step_cm=%.3f max_verlet_delta_error_cm=%.8f\n",
            corrected,worstReset,worstFit,peakStep,velocityError);
    }
    // A cold fit over a bent hip can move the points by >15 cm during
    // projection. That displacement must not enter the next velocity.
    {
        for (float hip : {-9.f,0.f})
        for (float wind : {0.f,-420.f,420.f})
        for (float wet : {0.f,1.f})
        {
            Frame pose;
            pose.Hips.x=hip;
            pose.Wind.x=wind;
            pose.Gust=.3f;
            Frame::Arms arms={Point{-2,-18,-6},Point{-9,-26,-36},Point{4,-26,-64},
                              Point{-2,18,-6},Point{19,19,-9},Point{45,19,11}};
            pose.FitSleeves(arms,arms,1.f);
            pose.FollowSleeves(Cloth::Step,true);
            cloth.Fit(116,86,wet);
            cloth.Advance(pose,true);
            for (int i=0;i<Cloth::N;++i)
            {
                assert((cloth.Position[i]-cloth.Previous[i]).Square()==0.f);
                assert(cloth.Moisture[i]==wet);
            }
            for (int step=1;step<55;++step)
            {
                cloth.Advance(pose);
                assert(cloth.Position[Hem].z<-100.f && cloth.Position[Hem].x>-50.f);
            }
            // After fitting, ordinary motion is never cleared.
            assert((cloth.Position[Hem]-cloth.Previous[Hem]).Square()>0.f);
        }
        std::puts("PASS 12 cloak starts with a raised arm");
    }
    // A simultaneous raise used to cancel in the shoulder difference.
    // Check the shared lift, front pivot, tilt and every sewn point.
    {
        Frame raised;
        Frame::Arms arms{};
        arms[0]={0,-18,-6}; arms[3]={0,18,-6};
        arms[1]={4,-40,-33}; arms[4]={4,40,-33};
        auto pose=[&](bool reset)
        {
            raised.FitSleeves(arms,arms,1.f);
            raised.FollowSleeves(Cloth::Step,reset);
        };
        pose(true);
        assert(raised.MantleLift==0);
        arms[1].z=-4;
        pose(false);
        assert(raised.MantleLift==0);
        arms[4].z=-4;
        float prior=0;
        cloth.Fit(116,86,0);
        for (int i=0;i<18;++i)
        {
            pose(false);
            assert(raised.MantleLift>=prior && raised.MantleLift<=2.8f);
            prior=raised.MantleLift;
            raised.ShoulderTilt=(i%2 ? 4.f : -4.f);
            cloth.Advance(raised);
            for (int k=0;k<Cloth::W;++k)
            {
                const auto pin=cloth.Rest[k];
                assert(std::abs(cloth.Position[k].z-pin.z-raised.Rise(pin.x,pin.y))<.00001);
            }
        }
        assert(raised.MantleLift>2.79f && std::abs(raised.Rise(15.,0.))<.00001);
        assert(raised.Rise(-13.,0.)>5. && raised.Rise(10.,0.)<1.);
        for (int i=0;i<=320;++i)
        {
            const double y=.1*i;
            for (double x:{-14.,-8.,-4.,0.,8.})
            {
                assert(Frame::CapWeight(x,y)==Frame::CapWeight(x,-y));
                if (y<=11.5) assert(Frame::CapWeight(x,y)==0.);
                if (i) assert(Frame::CapWeight(x,y)>=Frame::CapWeight(x,y-.1));
            }
        }
        const double sleeve=raised.Rise(0.,29.)+raised.Rise(0.,-29.);
        assert(sleeve*.5-raised.MantleLift>9.1 && sleeve*.5<12.);
        arms[4].z=-33;
        for (int i=0;i<25;++i) pose(false);
        assert(raised.MantleLift<.01f);
        for (int i=0;i<15;++i) pose(false);
        assert(raised.MantleLift==0.f);
        pose(true);
        assert(raised.MantleLift==0);
        std::printf("EXPLORER_MANTLE PASS pinned=%d lift=%.3f cm\n",Cloth::W,prior);
    }
    for (int arm:{0,1})
    {
        Frame wave;
        Frame::Arms rest={Point{0,-18,-6},Point{0,-23,-35},Point{0,-23,-63},
                          Point{0,18,-6},Point{0,23,-35},Point{0,23,-63}};
        auto up=rest;
        up[3*arm+1].z=-8;
        const double side=arm ? 1. : -1.;
        wave.FitSleeves(rest,up,1.f);
        for (int i=0;i<18;++i) wave.FollowSleeves(Cloth::Step,false);
        assert(wave.MantleLift==0 && wave.CapLift[1-arm]==0);
        assert(wave.Rise(0.,29.*side)>9.3 && wave.Rise(0.,-29.*side)==0.);
        assert(wave.Rise(0.,21.*side)>3. && wave.Rise(0.,29.*side)<9.5);
        assert(wave.Rise(15.,0.)==0.);
        // The outer attachment on the raised side must rise in unison
        // with the cap. The opposite side, front pin and neck stay put.
        assert(wave.Rise(-10.,19.*side)>2.7 && wave.Rise(-10.,19.*side)<3.);
        assert(wave.Rise(-10.,25.*side)>7.5);
        assert(wave.Rise(-10.,-19.*side)==0. && wave.Rise(0.,10.*side)==0.);
        cloth.Advance(wave,true);
        for (int k=0;k<Cloth::W;++k)
        {
            const auto pin=cloth.Rest[k];
            assert(std::abs(cloth.Position[k].z-pin.z-wave.Rise(pin.x,pin.y))<.00001);
            if (k)
            {
                const auto oldEdge=pin-cloth.Rest[k-1];
                const auto newEdge=cloth.Position[k]-cloth.Position[k-1];
                assert(newEdge.Square()<1.15f*1.15f*oldEdge.Square());
            }
        }
        wave.FitSleeves(up,rest,1.f);
        wave.FollowSleeves(Cloth::Step,false);
        assert(wave.CapLift[arm]>7.f && wave.CapLift[arm]<8.f);
        for (int i=0;i<48;++i) wave.FollowSleeves(Cloth::Step,false);
        assert(wave.CapLift[arm]==0.f);
        wave.FitSleeves(rest,up,1.f);
        wave.FollowSleeves(Cloth::Step,true);
        assert(wave.CapLift[arm]==9.4f);
        wave.FitSleeves(up,rest,1.f);
        wave.FollowSleeves(Cloth::Step,true);
        assert(wave.CapLift[arm]==0.f);
    }
    std::puts("PASS mirrored waves, quiet collar, release and re-fit");
    // The fitted back can redistribute lift without pulling on the
    // brooch, changing the front or separating the 21 sewn points.
    for (double fit : {0.,.35,1.})
    {
        Frame cut;
        cut.RearEase=float(fit);
        for (double x : {-14.,-8.,-4.,-1.,0.,8.})
        {
            double last=0.;
            for (int i=0;i<=320;++i)
            {
                const double y=.1*i;
                const double old=Frame::CapWeight(x,y);
                const double next=Frame::CapWeight(x,y,fit);
                assert(next>=last && next<=1. && next>=old);
                assert(next==Frame::CapWeight(x,-y,fit));
                if (x>=0. || y<=11.5 || !fit) assert(next==old);
                last=next;
            }
        }
        float worst=1.f;
        for (int side : {-1,1})
        for (float roll : {-4.f,0.f,4.f})
        for (bool both : {false,true})
        {
            const int which=side>0;
            cut.CapLift[which]=9.4f;
            const double lift=cut.Rise(-10.,side*19.);
            assert(lift>2.7 && lift<4.2 && cut.Rise(-10.,-side*19.)==0.);
            if (fit==1.) assert(lift>4.1);
            if (fit==0.) assert(lift<3.);
            cut.ShoulderTilt=roll;
            if (both)
            {
                cut.CapLift[0]=cut.CapLift[1]=9.15f;
                cut.MantleLift=2.8f;
            }
            cloth.Advance(cut,true);
            for (int i=0;i<Cloth::W;++i)
            {
                const auto pin=cloth.Rest[i];
                const double z=pin.z+cut.Rise(pin.x,pin.y);
                assert(std::abs(cloth.Position[i].z-z)<.00001);
                if (i)
                {
                    const float after=(cloth.Position[i]-cloth.Position[i-1]).Square();
                    const float before=(pin-cloth.Rest[i-1]).Square();
                    worst=std::max(worst,std::sqrt(after/before));
                    assert(after<1.15f*1.15f*before);
                }
            }
            cut.ShoulderTilt=cut.MantleLift=cut.CapLift[0]=cut.CapLift[1]=0.f;
            assert(cut.Rise(-10.,side*19.)==0.);
        }
        std::printf("PASS rear ease=%.2f max seam length ratio %.5f\n",fit,worst);
    }
    std::puts("PASS rear sleeve rise, quiet front and mirrored pins");
    // Sweep both elbows through the back of the garment. A projected
    // point must stay behind each rounded segment, including its end caps.
    Frame motion;
    Frame::Arms held{}, pulled{};
    pulled[1]={-32,-24,-24};
    pulled[4]={16,24,-32};
    for (int steps=1;steps<=10;++steps)
    for (int i=1;i<=steps;++i)
    {
        const float t=float(i)/float(steps);
        motion.FitSleeves(held,pulled,t);
        for (int arm=0;arm<2;++arm)
        {
            const auto& top=motion.Sleeves[arm*2];
            const auto& fore=motion.Sleeves[arm*2+1];
            assert((top.Start+top.Axis-fore.Start).Square()<1.e-8f);
            assert((fore.Start-pulled[3*arm+1]*t).Square()<1.e-8f);
        }
    }
    Frame swing;
    for (int side : {-1,1})
    {
        for (int i=0;i<=60;++i)
        {
            const float u=float(i)/60.f;
            const float sy=float(side);
            const Point shoulder={-3,17*sy,-6}, elbow={-32.f+42*u,24*sy,-25.f-9*u};
            const Point wrist={elbow.x+28.f*u,25*sy,elbow.z-22.f};
            swing.Sleeves[0].Fit(shoulder,elbow,10.f);
            swing.Sleeves[1].Fit(elbow,wrist,8.5f);
            for (int j=0;j<=20;++j)
            for (const auto& sleeve : swing.Sleeves)
            {
                if (!sleeve.Radius) continue;
                const Point center=sleeve.Start+sleeve.Axis*(float(j)/20.f);
                for (float s : {-.95f,-.65f,0.f,.65f,.95f})
                {
                    Point p{0, center.y+s*sleeve.Radius,center.z};
                    project(p,swing,swing.SleeveBack());
                    ++contacts;
                    assert(p.x<=center.x-sleeve.Radius*std::sqrt(1.f-s*s)+.001f);
                }
            }
            Point free{0,-sy*25,-35};
            Point reference=free;
            Cloth::Project(reference,Frame{});
            project(free,swing,swing.SleeveBack());
            assert(std::abs(free.x-reference.x)<.001f);
        }
    }
    assert(contacts==25620);
    std::puts("PASS 25620 sleeve contacts and 122 opposite-side checks");
    const Point still=run(0);
    // A trailing wind must not drive the centred cloth through the tunic.
    for (int z=0;z<=26;++z)
    {
        Point p{15,0,f.Hips.z-z};
        Cloth::Project(p,f);
        assert(p.x<=f.Hips.x-25.f);
    }
    f.Wind={-940,420,0};
    f.Gust=f.HemGust=.55f;
    const Point dry=run(0);
    const Point soaked=run(1);
    std::printf("Hem calm %.2f wind %.2f wet %.2f crosswind %.2f vs %.2f\n",
        still.x,dry.x,soaked.x,dry.y,soaked.y);
    std::fflush(stdout);
    assert(dry.x+10<still.x && dry.x<soaked.x && dry.y>soaked.y && soaked.z<dry.z);
    f={};
    run(0);
    f.Sea=-89;
    cloth.Expose(f,2.);
    assert(cloth.Moisture[Hem]>.98f && cloth.Moisture[0]==0);
    f.Sea=-300;
    f.Rain=1;
    cloth.Expose(f,30.);
    assert(cloth.Moisture[0]>.88f);
    f.Rain=0;
    const float night=Evaporation(Sun(0,-8,.01f,0),5);
    const float noon=Evaporation(Sun(8,32,.01f,0),5);
    const float partial=Evaporation(Sun(8,32,.2f,0),5);
    assert(noon>partial && partial>night && night>Evaporation(0,1));
    f.Dry=noon;
    cloth.Expose(f,60.);
    assert(cloth.Moisture[Hem]<.06f);
    const auto prepared=cloth;
    const Frame dryWeather=f;
    for (bool moveShoulders : {false,true})
    {
        cloth=prepared;
        f=dryWeather;
        std::puts(moveShoulders ? "Moving shoulders" : "Neutral shoulders");
        float peak=0;
        for(int i=0;i<1800;++i)
        {
            f.Wind={i%300<150 ? -2300.f : 2300.f,910.f,0};
            f.Gust=1;
            f.Velocity={i%180<90 ? 760.f : -760.f,0,i%80<40 ? -550.f : 550.f};
            f.YawRate=i%240<120 ? 11.f : -11.f;
            f.Floor=-115;
            f.Sea=i%120<60 ? -80.f : -300.f;
            f.Pack=i>900;
            f.Ankles[0].x=std::sin(i*.14f)*46;
            const float raise=moveShoulders ? 10.5f*(1.f+std::sin(i*.065f)) : 0.f;
            f.ShoulderTilt=moveShoulders ? 4.f*std::sin(i*.11f) : 0.f;
            for (int side=0;side<2;++side)
            {
                const float sign=side ? 1.f : -1.f;
                const Point elbow={-5+sign*24.f*std::sin(i*.14f),24*sign,-31.f+raise};
                f.Sleeves[2*side].Fit({-2,17*sign,-6},elbow,10.f);
                f.Sleeves[2*side+1].Fit(elbow,elbow+Point{21,sign,-15},8.5f);
            }
            f.FollowSleeves(Cloth::Step,i==0);
            assert(f.MantleLift>=0.f && f.MantleLift<=2.8f);
            if (i%9==0) cloth.Expose(f,.1);
            // Reproject the last simulated sheet against each new arm pose
            // before this step resolves it. Includes turns, jumps and pack.
            const float bound=f.SleeveBack();
            for (int k=Cloth::W;k<Cloth::N;++k)
            {
                Point p=cloth.Position[k];
                project(p,f,bound);
            }
            cloth.Advance(f);
            for(int k=Cloth::W;k<Cloth::N;++k)
            {
                const Point p=cloth.Position[k];
                assert(std::isfinite(p.Square()) && p.z>=-113.01 && p.x<=.01);
                assert(p.z<cloth.Position[k%Cloth::W].z);
                for (int side : {0,2})
                    assert((p-f.Sleeves[side+1].Start).Square()>=99.99f);
                if (k==Hem) assert(p.z < -33.f);
                peak=std::max(peak,p.Square());
            }
        }
        std::printf("Peak distance %.2f cm\n",std::sqrt(peak));
        std::fflush(stdout);
        assert(peak<170*170);
        f={};
        for(int i=0;i<540;++i) cloth.Advance(f);
        const Point settled=cloth.Position[Hem]-still;
        std::printf("Settlement difference x %.2f y %.2f z %.2f\n",settled.x,settled.y,settled.z);
        std::fflush(stdout);
        assert(settled.Square()<4.f);
        cloth.Reset();
        assert(cloth.Position[Hem].x==cloth.Rest[Hem].x);
    }
    assert(skipped>1000);
    std::printf("PASS %d bitwise-identical projections, %d definite sleeve loop skips\n",compared,skipped);
    std::puts("PASS");
}
#endif
