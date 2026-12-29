#pragma once

#include "CedarLines.h"
#include <algorithm>
#include <cmath>

// SI, radians, X bow / Y starboard. Small heel and trim only. The world
// supplies bed, particle velocity, surface and wind. No independent waves.
namespace Driftwood
{
constexpr double Gravity=9.81, Density=1000., Pi=3.141592653589793;
struct V
{
    double x=0,y=0,z=0;
    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator*(double a) const { return {a*x,a*y,a*z}; }
    double dot(V b) const { return x*b.x+y*b.y+z*b.z; }
    double length() const { return std::sqrt(dot(*this)); }
    V yaw(double a) const
    {
        const double c=std::cos(a), s=std::sin(a);
        return {x*c-y*s,x*s+y*c,z};
    }
};
struct Water
{
    bool wet=false;
    double surface=0, bed=0;
    V flow{}, normal{0,0,1}, wind{};
};
struct Hull
{
    double freeHeight=.42;
    double emptyKg=42, crewKg=76;
    int count=0;
    double mass() const { return emptyKg+count*crewKg; }
    double kg() const { return (.2*emptyKg+.56*crewKg*count)/mass(); } // keel to loaded CG
    struct Trim
    {
        double load=-1., depth=0., area=0.;
        double arms[Contacts][Slices]{};
        V column[Contacts]{};
    };
    mutable Trim design{};
    double displaced(double level) const
    {
        double v=0.;
        for (int i=0;i<Contacts;i+=2)
        for (int j=0;j<Slices;++j)
        {
            const auto& l=lines(i,j);
            v+=2.*l.beam*l.rise()*SliceLength*wet(l.fraction(level)).area;
        }
        return v;
    }
    double draft() const
    {
        if (design.load==mass()) return design.depth;
        double a=0.,b=.42;
        for (int k=0;k<40;++k)
        {
            const double d=.5*(a+b);
            if (Density*displaced(d)<mass()) a=d; else b=d;
        }
        design.load=mass();
        design.depth=.5*(a+b);
        design.area=0.;
        for (int i=0;i<Contacts;++i)
        {
            V centre{};
            for (int j=0;j<Slices;++j)
            {
                const auto& l=lines(i,j);
                const double span=l.width(design.depth);
                // Two Gauss points across each waterplane strip preserve
                // its second moment for the small-angle righting couple.
                const double y=(i&1 ? 1.:-1.)*std::max(.04,span/std::sqrt(3.));
                design.arms[i][j]=y;
                design.area+=SliceLength*span;
                centre=centre+V{l.x,y,l.rocker}*(1./Slices);
            }
            design.column[i]=centre;
        }
        return design.depth;
    }
    V inertia() const
    {
        // Shell + seated occupants and added rotational inertia (kg m²).
        const double pair=count==2 ? 2*crewKg*.82*.82 : 0.;
        return {emptyKg*.16+count*crewKg*.14,emptyKg*1.55+pair+count*crewKg*.17,
                emptyKg*1.58+pair+count*crewKg*.10};
    }
    V station(int i) const { draft(); return design.column[i]; }
};
struct State
{
    V keel{}, velocity{};
    double heel=0,trim=0,yaw=0;
    V rates{}; // +heel starboard rises, +trim bow rises, +yaw turns right
    double bottom(V p) const { return keel.z+p.x*trim+p.y*heel; }
    V pointVelocity(V arm) const
    {
        return velocity.yaw(-yaw)+V{-rates.z*arm.y-rates.y*arm.z,
            rates.z*arm.x-rates.x*arm.z,rates.y*arm.x+rates.x*arm.y};
    }
};
struct Stroke
{
    double age=-1, seat=0;
    int side=1, direction=1, previousSide=1;
    bool riding=false;
    double reach=0., lean=0.;
    // Shared by the cedar prop, the planform integral and clearance tests.
    static constexpr double WidthCm[]={4.,7.3,8.,8.,7.8,7.4,6.,3.6,1.55};
    static Primitive immersed(double lo,double hi)
    {
        Primitive result{};
        for (int j=0;j<8;++j)
        {
            const double at=.05*j-.20;
            const double a=std::max(at,lo),b=std::min(at+.05,hi);
            if (b<=a) continue;
            const double rate=.02*(WidthCm[j+1]-WidthCm[j])/.05;
            const double width=.02*WidthCm[j];
            result=result.band(a,b-a,width+rate*(a-at),width+rate*(b-at));
        }
        return result;
    }
    static double risePerMetre(const State& state,V axis)
    {
        return axis.z+state.heel*axis.y+state.trim*axis.x;
    }
    static constexpr double Catch=.23, Pull=.48, Period=.98, Exchange=.60;
    // Tuck the transfer within the tandem spacing. At the centre bench
    // there is extra room to reach over the bow, away from the face.
    double swing() const { return seat==0. ? 1.01:.95; }
    static constexpr double RestHeight=.389, RestSide=.628;
    static double ease(double u)
    {
        u=std::clamp(u,0.,1.);
        return u*u*(3.-2.*u);
    }
    // Lead with the shoulders instead of the grip. Winding the rib cage
    // ahead of the catch keeps the reach from coming entirely from the arm.
    struct Body { double wind,press,follow,open; };
    Body body() const
    {
        if (changing())
        {
            const double t=age/Exchange;
            const double open=ease(t/.32)*(1.-ease((t-.59)/.30));
            return {0.,0.,0.,side*open};
        }
        if (!active()) return {};
        const double t=time();
        const double wind=ease(t/.20)*(1.-ease((t-.21)/.33));
        const double press=ease((t-.08)/.245)*(1.-ease((t-(direction ? .43:.81))/.31));
        const double follow=ease((t-.29)/.32)*(1.-ease((t-.64)/.32));
        return {direction*wind,press,direction*follow,0.};
    }
    // Keep a braking blade planted until 0.89 s. Give the hands a full
    // recovery arc after that hold without lengthening the pressure pulse.
    double duration() const { return direction ? Period:release()+.30; }
    double feather() const
    {
        if (!active() || changing() || !direction) return 0.;
        const double t=(time()-release())/(duration()-release());
        return side*direction*.52*ease(t/.53)*(1.-ease((t-.57)/.43));
    }
    double time() const { return age-(previousSide==side ? 0.:Exchange); }
    bool active() const { return age>=0 && time()<duration(); }
    bool changing() const { return age>=0 && time()<0; }
    double transfer() const
    {
        if (!changing()) return 1.;
        const double t=age/Exchange;
        return t*t*(3.-2.*t);
    }
    int gripSide() const { return transfer()<.5 ? previousSide:side; }
    double handSide() const { return previousSide+(side-previousSide)*transfer(); }
    V hand(bool right) const
    {
        // Slide the original lower hand up the shaft to the T. Only
        // the passing hand releases, moving around it in the bar plane.
        const double a=transfer();
        const int sign=right ? 1:-1;
        const double start=previousSide==sign ? .78:1.20;
        const double finish=side==sign ? .78:1.20;
        const V shaftUp=shaft();
        const V grip=blade()+shaftUp*(start+(finish-start)*a);
        if (!changing() || previousSide==sign) return grip;
        const V across{0.,shaftUp.z,-shaftUp.y};
        return grip+across*(sign*.145*4.*a*(1.-a)/across.length());
    }
    V blade() const
    {
        if (!active()) return {seat+.24,RestSide*side,RestHeight};
        if (changing())
        {
            const double a=transfer()*Pi;
            return {seat+.24+swing()*std::sin(a),RestSide*previousSide*std::cos(a),
                    RestHeight+(.74-RestHeight)*std::sin(a)};
        }
        const double phase=time(),end=release();
        if (phase>=Catch && phase<=end)
        {
            const double t=std::clamp((phase-Catch)/Pull,0.,1.);
            const double arc=std::sin(Pi*t)*std::sin(Pi*t);
            return {seat+.24+direction*.45*(1.-2.*ease(t)),side*(.713+.005*arc),-.055-.012*arc};
        }
        // Let the blade reach out before it dives. On exit, lift and
        // slice it outboard before carrying it forward, edge first.
        const bool enter=phase<Catch;
        const double t=enter ? phase/Catch:(duration()-phase)/(duration()-end);
        const double m=ease(t);
        // Spread the fastest part of the reach either side of the middle.
        // Position and slope at the catch, extraction and rest stay fixed.
        const double u=m+.29*m*(1.-m)*(1.-2.*m),arc=u*(1.-u);
        const double along=u+(enter ? .86:.91)*arc;
        const double down=u-(enter ? .55:.77)*arc;
        return {seat+.24+direction*(enter ? 1.:-1.)*.45*along,
            side*(RestSide+(.713-RestSide)*down+(enter ? .022:.064)*arc),
            RestHeight-(RestHeight+.055)*down};
    }
    V shaft() const
    {
        const V p=blade();
        const double lift=std::clamp((p.z+.055)/(RestHeight+.055),0.,1.);
        const double across=changing() ? std::sin(transfer()*Pi):0.;
        const double drive=1.-lift;
        const double lead=changing() ? (1.10-swing())*across :
            .055*drive+.04*(p.x-seat-.24)-.027*body().follow*ease((time()-Catch-.5*Pull)/(.5*Pull));
        const double x=seat+.27-lead-p.x;
        const double aim=changing() ? -.24-.06*across : .305-.545*lift*(.36+.64*lift);
        const double y=aim*std::clamp(p.y/RestSide,-1.,1.)-p.y;
        return V{x,y,std::sqrt(std::max(0.,1.44-x*x-y*y))}*(1./1.2);
    }
    double speed() const
    {
        const double t=std::clamp((time()-Catch)/Pull,0.,1.);
        return -direction*.9*6.*t*(1.-t)/Pull;
    }
    double release() const { return direction ? Catch+Pull:.89; }
    bool engaged() const { return time()>=Catch && time()<release(); }
    // From the end-of-tick state, place the one Confluence query at the
    // centre of the planted part of this tick. Keep the full force gate
    // in paddle() at each substep, including a cleared or grounded blade.
    bool contact(double dt,Stroke& mid) const
    {
        const double first=std::max(Catch,time()-dt),last=std::min(release(),time());
        if (!(last-first>1.e-10 && dt>0.)) return false;
        mid=*this;
        mid.age=.5*(first+last)+(previousSide==side ? 0.:Exchange);
        return true;
    }
};
struct Rig
{
    bool raised=false;
    double sheet=.55, helm=0.; // signed sail chord, rudder angle
};
struct Readout
{
    V force{},moment{},buoyancyCentre{},reactionNs{},airForce{},weightShift{};
    double volume=0,ground=0,bladeN=0;
    double jetN=0.,jetJ=0.;
    V jetReactionNs{};
    double pressureN[2]{}; // one signed normal force per blade
};
struct Load
{
    const Hull& h;
    const State& s;
    double dt;
    Readout r{};
    void add(V arm,V force)
    {
        r.force=r.force+force;
        r.moment=r.moment+V{arm.y*force.z-arm.z*force.y,
            arm.x*force.z-arm.z*force.x,arm.x*force.y-arm.y*force.x};
    }
    // Bound each pressure impulse by the effective mass at the contact.
    double drag(V arm,V axis,double slip,double k,double share=1.) const
    {
        const V I=h.inertia();
        const double a=arm.y*axis.z-arm.z*axis.y,b=arm.x*axis.z-arm.z*axis.x,
                     c=arm.x*axis.y-arm.y*axis.x;
        return slip*std::min(k*std::abs(slip),share/(dt*(1./h.mass()+a*a/I.x+b*b/I.y+c*c/I.z)));
    }
    void support(int i,const Water& q)
    {
        for (int j=0;j<Slices;++j)
        {
            const auto& line=lines(i,j);
            const V p{line.x,h.design.arms[i][j],0.};
            const double base=s.bottom(p);
            r.ground=std::max(r.ground,q.bed-base-line.rocker);
            if (!q.wet || q.surface<=base+line.rocker) continue;
            const double lo=line.fraction(q.bed-base),hi=line.fraction(q.surface-base);
            if (hi<=lo) continue;
            const auto bottom=wet(lo),top=wet(hi);
            const double area=top.area-bottom.area;
            if (area<1.e-12) continue;
            const double volume=SliceLength*line.beam*line.rise()*area;
            const double z=base+line.z((top.first-bottom.first)/area)-s.keel.z-h.kg();
            const V arm={p.x-z*s.trim,p.y-z*s.heel,z};
            r.buoyancyCentre=r.buoyancyCentre+arm*volume;
            r.volume+=volume;
            const V slip=q.flow.yaw(-s.yaw)-s.pointVelocity(arm);
            const double normalSlip=q.normal.yaw(-s.yaw).dot(slip);
            const double share=volume*Density/h.mass();
            const double damping=1.18*std::sqrt(h.mass()*h.design.area*Density*Gravity);
            const double heave=std::clamp(normalSlip*damping*share,-volume*Density*Gravity,volume*Density*Gravity*2.);
            add(arm,{drag(arm,{1,0,0},slip.x,16.*share,share),
                     drag(arm,{0,1,0},slip.y,384.*share,share),volume*Density*Gravity+heave});
        }
    }
    void weight(const Stroke& row)
    {
        if (!row.riding) return;
        // Same extension, timing and side as the fitted torso. Lever arms
        // represent the fraction of the rider's mass moving over the seat.
        const double weightSide=row.handSide();
        const double left=row.hand(false).x,right=row.hand(true).x;
        const double reach=(left+(right-left)*(.5+.5*weightSide)-row.seat-.24)/.22;
        const auto body=row.body();
        const double fore=.046*row.reach+.020*std::clamp(reach,-1.,1.)+
                          .017*body.wind-.013*body.follow+.008*body.press;
        const double side=.034*row.lean+weightSide*(.009+.025*body.press);
        const V offset{fore,side,0.};
        r.weightShift=r.weightShift+offset*(h.crewKg/h.mass());
        r.moment.x-=h.crewKg*Gravity*offset.y;
        r.moment.y-=h.crewKg*Gravity*offset.x;
    }
    void paddle(int seat,const Stroke& stroke,const Water& q)
    {
        if (!stroke.engaged() || !q.wet) return;
        V p=stroke.blade();
        const double centre=s.bottom(p)+p.z;
        const V shaft=stroke.shaft();
        const double rise=Stroke::risePerMetre(s,shaft);
        if (rise<.1) return;
        const auto face=Stroke::immersed((q.bed-centre)/rise,(q.surface-centre)/rise);
        if (face.area<1.e-8) return;
        const V axis=V{1,0,0}-shaft*shaft.x;
        const V normal=axis*(1./axis.length());
        const V arm=V{p.x,p.y,centre-s.keel.z-h.kg()}+V{shaft.x,shaft.y,rise}*(face.first/face.area);
        const V relative=q.flow.yaw(-s.yaw)-s.pointVelocity(arm)-V{stroke.speed(),0,0};
        const double f=drag(arm,normal,normal.dot(relative),.5*Density*1.15*face.area,.5);
        add(arm,normal*f);
        r.pressureN[seat]=f;
        r.bladeN+=f;
        r.reactionNs=r.reactionNs-normal*(f*dt);
    }
    void sail(const Rig& rig,V wind,V flow)
    {
        if (!rig.raised || !r.volume) return;
        const V centre={1.27-.58*std::cos(rig.sheet),-.58*std::sin(rig.sheet),1.96-h.kg()};
        V air=wind.yaw(-s.yaw)-s.pointVelocity(centre);
        air.z=0.;
        const V normal={-std::sin(rig.sheet),std::cos(rig.sheet),0};
        const double speed=air.length();
        if (speed>.01)
        {
            const double incidence=air.dot(normal)/speed;
            // Thin flat plate. Resolve pressure normal to chord plus profile drag.
            r.airForce=(normal*(1.45*incidence)+air*(.035/speed))*(.5*1.225*1.65*speed*speed);
            add(centre,r.airForce);
        }
        for (int i=0;i<2;++i)
        {
            const V arm={i ? -1.94:.12,0,-.14-h.kg()};
            const V axis=i ? V{std::sin(rig.helm),std::cos(rig.helm),0}:V{0,1,0};
            const V slip=flow.yaw(-s.yaw)-s.pointVelocity(arm);
            const double u=axis.dot(slip);
            const double k=i ? 45.:168.;
            add(arm,axis*drag(arm,axis,u,k*slip.length()/std::max(.001,std::abs(u)),.35));
        }
    }
};
inline bool intake(const Water (&water)[Contacts])
{
    for(const auto& p:water)if(!p.wet||!(p.surface-p.bed>=.55)||!std::isfinite(p.flow.length()))return false;
    return true;
}
inline Readout advance(State& s,const Hull& h,const Water (&water)[Contacts],
                       const Stroke (&strokes)[2],const Water (&blades)[2],Rig rig,double dt,double poweredSeconds=0.)
{
    h.draft();
    Load l{h,s,dt};
    V wind{},flow{};
    for (int i=0;i<Contacts;++i)
    {
        l.support(i,water[i]);
        wind=wind+water[i].wind*(1./Contacts);
        flow=flow+water[i].flow*(1./Contacts);
    }
    for (int i=0;i<2;++i) { l.weight(strokes[i]); l.paddle(i,strokes[i],blades[i]); }
    l.sail(rig,wind,flow);
    auto& r=l.r;
    if (r.volume) r.buoyancyCentre=r.buoyancyCentre*(1./r.volume);
    // Seated bodies keep part of the upper trunk vertical, including
    // an idle passenger with no current stroke or weight request.
    const double response=.090+.12*std::clamp((std::abs(s.heel)-.06)/.18,0.,1.);
    r.moment.x-=h.count*h.crewKg*Gravity*response*s.heel;
    r.force.z-=h.mass()*Gravity;
    const V I=h.inertia();
    s.rates.x+=(r.moment.x/I.x-1.25*s.rates.x)*dt;
    s.rates.y+=(r.moment.y/I.y-1.6*s.rates.y)*dt;
    s.rates.z+=(r.moment.z/I.z-.48*s.rates.z)*dt;
    // Symmetric outlets through the centre of mass. A 4 kg/s stream
    // receives the opposite impulse. At most 10 W of a prepaid 15 W input
    // reaches the water and hull. Include the impulse self-work term.
    if(poweredSeconds>0. && poweredSeconds<=dt && (h.count==1||h.count==2) && r.volume>0. && intake(water))
    {
        const double slip=std::abs((s.velocity-flow).yaw(-s.yaw).x+r.force.x*dt/h.mass());
        const double cost=.5*(.25+poweredSeconds/h.mass());
        const double thrust=20./(slip+std::sqrt(slip*slip+40.*cost));
        r.jetN=thrust*poweredSeconds/dt;
        r.jetReactionNs=V{-thrust*poweredSeconds,0,0}.yaw(s.yaw);
        r.jetJ=poweredSeconds*thrust*(slip+thrust*cost);
        r.force.x+=r.jetN;
    }
    s.velocity=s.velocity+r.force.yaw(s.yaw)*(dt/h.mass());
    s.heel+=dt*s.rates.x;
    s.trim+=dt*s.rates.y;
    s.yaw=std::remainder(s.yaw+dt*s.rates.z,2*Pi);
    s.keel=s.keel+s.velocity*dt;
    for (int i=0;i<Contacts;++i)
    for (int j=0;j<Slices;++j)
    {
        const auto& line=lines(i,j);
        r.ground=std::max(r.ground,water[i].bed-s.bottom({line.x,h.design.arms[i][j],0.})-line.rocker);
    }
    if (r.ground>0.)
    {
        s.keel.z+=r.ground;
        s.velocity.z=std::max(0.,s.velocity.z);
        const double friction=std::exp(-7.*dt);
        s.velocity.x*=friction;
        s.velocity.y*=friction;
        s.rates=s.rates*friction;
    }
    return r;
}
}
