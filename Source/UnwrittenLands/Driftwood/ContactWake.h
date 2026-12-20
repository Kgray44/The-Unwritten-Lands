#pragma once

#include <algorithm>
#include <cmath>

// Local presentation, SI and shared server seconds. Never a water source.
// Particle velocity sets the live waterline. Only signed transport can
// carry a released pulse or build a travelling wake behind a resting body.
namespace Driftwood::Contact
{
inline double ease(double a,double b,double value)
{
    const double t=std::clamp((value-a)/(b-a),0.,1.);
    return t*t*(3.-2.*t);
}

// Same swept-water onset as Wake::Footprint::travel in the canoe trial.
inline double passage(double signedSpeed)
{
    return ease(.085,.735,std::abs(signedSpeed));
}

template<class Point>
Point carry(Point p,Point drift,double dt)
{
    return p+drift*dt;
}

// The approaching water first wraps a shin and then meets the torso.
// The two legs retain separate positions while the shoulders are dry.
// Suppress surface work once the entire swimmer is below the interface.
inline double torso(double immersion,double shoulderBelow,bool swimming)
{
    if (!std::isfinite(immersion) || !std::isfinite(shoulderBelow)) return 0.;
    return swimming ? ease(-.22,.04,shoulderBelow) : ease(.68,.94,immersion);
}
inline double exposed(double shoulderBelow)
{
    return 1.-ease(.12,.37,shoulderBelow);
}

// Once both feet merge keep the same pin across the handoff. When
// wading out, fall back to whichever foot still reaches the water.
inline int pin(double blend,int previous,double left,double right)
{
    if (blend>.999 && (previous==0 || previous==1)) return previous;
    if (left>.001 && right>.001 && previous==1) return 1;
    return left>.001 || right<=.001 ? 0:1;
}

// Signed metres above the local tangent and normal closing speed in
// m/s. A plant which stays underwater cannot trigger a second entry.
struct Crossing
{
    bool armed=false;
    double pending=0.,start=0.;
    bool dryBank=false;
    void leave(bool measuredDry)
    {
        *this={};
        dryBank=measuredDry;
    }
    // The last sole on dry ground had no water normal. Use the first
    // real wet tangent for both poses. Never manufacture a wet sample.
    void approach(bool continuous,double priorGap)
    {
        if (dryBank && continuous && std::isfinite(priorGap) && priorGap>.018)
            armed=true;
        dryBank=false;
    }
    double update(bool continuous,double gap,double closing)
    {
        if (!continuous || !std::isfinite(gap) || !std::isfinite(closing)) armed=false;
        if (!std::isfinite(gap) || !std::isfinite(closing)) return 0.;
        if (gap>.018) armed=true;
        if (!armed || gap>-.005) return 0.;
        armed=false;
        return continuous && closing>.60 ? std::min(6.,closing):0.;
    }
    // Retain the speed at the actual crossing. The first submerged frame
    // can be too thin to show any spray, particularly on a fast display.
    // Wait only for real penetration, with the bed as the upper bound.
    double sample(double time,bool continuous,double gap,double closing,double depth,double column)
    {
        if (!std::isfinite(time) || !std::isfinite(depth) || !std::isfinite(column) ||
            !std::isfinite(gap) || !std::isfinite(closing) || column<=0.)
        { *this={}; return 0.; }
        const double entry=update(continuous,gap,closing);
        if (!continuous || gap>=0. || closing<0. || time<start || time-start>.060) pending=0.;
        if (entry>0.) { pending=entry; start=time; }
        // The animated sole may settle just above a shallow bed.
        // Let Wash decide if that measured film can support a droplet.
        if (column<=.005) pending=0.;
        if (pending==0. || depth<=.005 || (depth<std::min(.035,column) && closing>.05)) return 0.;
        const double measured=pending;
        pending=0.;
        return measured;
    }
};

struct Impacts
{
    Crossing limb[3]{}; // soles and chest
    double next=-1.;
    bool waiting() const
    {
        return limb[0].pending>0. || limb[1].pending>0. || limb[2].pending>0.;
    }
    // Rank simultaneous strikes by wetted impulse. A fast skim at the
    // bank should not crowd out the opposite leg entering deeper water.
    // The selected speed itself is unchanged. Wash owns emission.
    static double score(double speed,double weight,double column)
    {
        if (!(speed>0. && weight>.03 && column>.005)) return 0.;
        return speed*weight*std::min(1.,column/.035);
    }
    int choose(double time,double left,double right) const
    {
        if (!std::isfinite(time) || time<next || !(std::max(left,right)>0.)) return -1;
        return right>left ? 1:0;
    }
    void record(double time,unsigned emitted)
    {
        // Shallow or pool-limited contacts that allocate no droplets must
        // not suppress the other foot's next landing.
        if (emitted) next=time+.135;
    }
};

// At most one detached streak per walker. Occupies only an unused live
// leg pin. The material already shapes a wake around the active contact.
// Never integrate the wave orbital velocity into the position history.
struct Streak
{
    double x{},y{},u{},v{},slipX{},slipY{},radius{},gain{};
    double age{},life{},checked{};
    bool creek=false;

    bool live() const {return age<life;}
    double separation(double distance,double size) const
    {
        return ease(.65*size,1.6*size,distance);
    }
    double weight() const
    {
        if (!live()) return 0.;
        return gain*ease(.018,.105,age)*(1.-ease(.12,life,age));
    }
    void release(double px,double py,double dx,double dy,double vx,double vy,
                 double width,double wet,double column,bool river)
    {
        const double speed=std::hypot(vx,vy);
        if (live() || !std::isfinite(px) || !std::isfinite(py) ||
            !std::isfinite(speed) || !(std::hypot(dx,dy)<=8.) ||
            !(width>0. && width<=.30 && wet>.05 && wet<=1. && column>.008)) return;
        const double film=ease(.008,.15,column);
        const double energy=passage(speed)*wet*film;
        if (energy<.045) return;
        const double k=std::min(1.,2.4/speed);
        *this={px,py,dx,dy,vx*k,vy*k,width*.56,.26*energy,
               0.,.26+.24*film+.16*ease(.09,.22,width),0.,river};
    }
    template<class Read>
    void advance(double dt,Read read)
    {
        if (!live()) return;
        if (!(dt>0. && dt<.25) || age+dt>=life) { *this={}; return; }
        age+=dt;
        x=carry(x,u,dt);
        y=carry(y,v,dt);
        // A single recheck at up to 12 Hz. Retire instead of crossing
        // dry sand, retaining a lost world, or bridging missing data.
        if (age-checked>=1./12.)
        {
            checked=age;
            double column=0.;
            if (!read(x,y,u,v,column,creek) || !(column>.008) || !(std::hypot(u,v)<=8.))
            { *this={}; return; }
            gain=std::min(gain,.26*ease(.008,.15,column));
        }
    }
};
}
