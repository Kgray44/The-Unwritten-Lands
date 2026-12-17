#include "../Source/UnwrittenLands/CoastDischarge.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Coast;

// Hold channel shape and signed discharge fixed. Measure the fitted profile
// rather than the speed driver, which the section fit can scale away.
struct Profile
{
    double Peak=0., Margin=0., CoreFlux=0.;
    int HalfSpeedLanes=0;
};

static Profile Fitted(const Field& field,double grade)
{
    constexpr double target=.65, half=1.5;
    constexpr int lanes=Discharge::Strips;
    Discharge::Section section;
    double velocity[lanes];
    for (int i=0;i<lanes;++i)
    {
        const double eta=(i+.5)*2./lanes-1.;
        const double depth=.38*(1.-eta*eta);
        const auto flow=ChannelFlow(field,3.,half*eta,half,depth,grade,0.,0.);
        section.Add(depth*2.*half/lanes,flow.Forward,flow.Left);
        velocity[i]=flow.Forward;
    }
    const double gain=section.Fit(target);
    assert(section.Count==lanes && std::abs(section.Flow(gain)-target)<1.e-8);
    assert(section.Peak*gain<Discharge::Cap);
    Profile p;
    p.Peak=velocity[lanes/2]*gain;
    p.Margin=velocity[lanes-4]*gain;
    for (int i=0;i<lanes;++i)
    {
        if (velocity[i]*gain>=.5*p.Peak) ++p.HalfSpeedLanes;
        if (i>=lanes/3 && i<2*lanes/3) p.CoreFlux+=section.Lanes[i].Flux*gain;
    }
    std::printf("grade %.3f fitted %.4f m3/s peak %.3f margin %.3f half-speed lanes %d core %.4f m3/s\n",
                grade,section.Flow(gain),p.Peak,p.Margin,p.HalfSpeedLanes,p.CoreFlux);
    return p;
}

int main()
{
    const Field field{1166,512.,50.};
    const Field other{109,512.,50.};
    const auto quiet=Fitted(field,.025),run=Fitted(field,.12),steep=Fitted(field,.28);
    assert(quiet.Peak<run.Peak && run.Peak<steep.Peak && steep.Peak>1.2*quiet.Peak);
    assert(quiet.Margin>run.Margin && run.Margin>steep.Margin && steep.Margin<.65*quiet.Margin);
    assert(quiet.HalfSpeedLanes>run.HalfSpeedLanes && run.HalfSpeedLanes>steep.HalfSpeedLanes);
    assert(quiet.CoreFlux<run.CoreFlux && run.CoreFlux<steep.CoreFlux);
    auto still=[](Current v){ assert(v.Forward==0. && v.Left==0. && v.Turbulence==0.); };
    const double nan=std::numeric_limits<double>::quiet_NaN();
    still(ChannelFlow(field,0.,0.,0.,.3,.05,0.,0.));
    still(ChannelFlow(field,0.,0.,2.,.3,-.05,0.,0.));
    still(ChannelFlow(field,nan,0.,2.,.3,.05,0.,0.));
    still(ChannelFlow(field,0.,0.,2.,.3,.05,nan,0.));
    still(ChannelFlow(field,0.,0.,2.,0.,.05,.3,.4));
    still(ChannelFlow(field,0.,-2.,2.,.2,.05,-.3,.4));
    auto straight=[&](double y,double d,double grade){
        return ChannelFlow(field,3.,y,2.,d,grade,0.,0.);
    };
    const auto jet=straight(0.,.3,.04);
    assert(jet.Left==0. && jet.Forward>straight(1.,.3,.04).Forward);
    assert(jet.Forward>straight(0.,.12,.04).Forward);
    assert(jet.Forward<straight(0.,.3,.08).Forward);

    // Look for the four limbs of a cell and check both signs of bend.
    auto bend=[&](double s,double y){return ChannelFlow(field,s,y,2.,.27,.025,.07,0.);};
    int reverse=0, widening=0, changed=0;
    double fastest=0., lowest=0., centre=0.;
    for (int i=-300;i<3000;++i)
    {
        const double s=i*.025;
        const auto v=bend(s,1.64);
        const auto mirrored=ChannelFlow(field,s,-1.64,2.,.27,.025,-.07,0.);
        assert(v.Forward==mirrored.Forward && v.Left==-mirrored.Left);
        assert(v.Turbulence==mirrored.Turbulence);
        assert(bend(s,-1.64).Forward>0. && bend(s,0.).Forward>0.);
        if (v.Forward<0.) ++reverse;
        if (v.Forward<lowest) { lowest=v.Forward; centre=s; }
        if (ChannelFlow(field,s,1.64,2.,.27,.025,0.,.14).Forward<0.) ++widening;
        assert(ChannelFlow(field,s,1.64,2.,.27,.025,0.,-.14).Forward>0.);
        if (ChannelFlow(other,s,1.64,2.,.27,.025,.07,0.).Forward!=v.Forward) ++changed;
        for (int j=-10;j<=10;++j)
        {
            auto sample=[&]{return ChannelFlow(field,s,j*.19,2.,.45,.47,.17,.3);};
            const auto a=sample(), b=sample();
            assert(a.Forward==b.Forward && a.Left==b.Left && a.Turbulence==b.Turbulence);
            const double speed=std::hypot(a.Forward,a.Left);
            assert(speed<=1.98 && a.Turbulence>=0. && a.Turbulence<=1.);
            fastest=std::max(fastest,speed);
        }
    }
    assert(reverse>50 && reverse<1650 && widening>50 && changed>500);
    assert(lowest<-.25 && bend(centre,1.04).Forward>jet.Forward);
    assert(bend(centre-.65,1.36).Left<-.03 && bend(centre+.65,1.36).Left>.03);
    assert(bend(centre,1.36).Turbulence>bend(centre,0.).Turbulence);
    // Advect a passive particle through both limbs of the recirculation
    // pocket in local station/bank coordinates. Check its first full turn.
    double x=centre, y=1.64, orbit=0.;
    constexpr double dt=.02;
    bool crossed=false;
    for (int i=1;i<=3000;++i)
    {
        const auto a=bend(x,y);
        const auto b=bend(x+.5*dt*a.Forward,y+.5*dt*a.Left);
        const double previous=x;
        x+=dt*b.Forward;
        y+=dt*b.Left;
        assert(y>0. && y<2. && std::abs(x-centre)<3.75);
        if (previous<centre && x>=centre && y<1.4) crossed=true;
        if (crossed && previous>centre && x<=centre)
        {
            assert(std::abs(y-1.64)<.002);
            orbit=i*dt;
            break;
        }
    }
    assert(orbit>0.);
    // At fixed width and depth below the speed cap, the cell redistributes
    // the original flux across the section rather than injecting water.
    double flux=0., reference=0.;
    for (int j=0;j<2048;++j)
    {
        const double lateral=(j+.5)*4./2048.-2.;
        flux+=bend(centre,lateral).Forward;
        reference+=straight(lateral,.27,.025).Forward;
    }
    assert(std::abs(flux/reference-1.)<1.e-7);
    std::printf("backflow %d/3300, widening %d/3300, minimum %.3f m/s, maximum %.3f m/s, orbit %.2f s, flux error %.3g\n",
                reverse,widening,lowest,fastest,orbit,std::abs(flux/reference-1.));
}
