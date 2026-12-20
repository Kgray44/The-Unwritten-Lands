#pragma once
#include "Hydrostatics.h"

// Local optical detail. SI in the island's world axes. Surface samples
// belong to Confluence, not to the history of a ripple. The history only
// retains its horizontal footprint, strength and age.
namespace Driftwood::Wake
{
constexpr int Rings=8, Nodes=14, Sectors=20, Lanes=5;
constexpr int Strips=Rings*2+6, Rows=Sectors+1;
constexpr int Vertices=Strips*Rows*Lanes;
constexpr double Interval=1./15.;
struct WaterlinePoint
{
    V flow{},drift{};
    double level=0.,depth=0.;
    bool wet=false;
    V gradient{};
};
inline double fade(double x) { return Stroke::ease(x); }
struct Surface
{
    // A wet centre column keeps the off-bank blade visible when the
    // opposite bank is dry. Never interpolate through a dry neighbour.
    static constexpr int StationsX=4,StationsY=3;
    static_assert(StationsX*StationsY==12);
    static constexpr double Aft=-4.05,Step=2.11,Half=1.40;
    double span[2]={Half,Half};
    WaterlinePoint cells[StationsX][StationsY]{};
    V origin{},forward{},right{};
    V site(int i,int j) const
    {
        return origin+forward*(Aft+i*Step)+right*(j==1 ? 0.:(j==2 ? span[1]:-span[0]));
    }
    WaterlinePoint at(V point,bool motion=true) const
    {
        const V offset=point-origin;
        const double row=(offset.dot(forward)-Aft)/Step;
        const double y=offset.dot(right);
        const double side=1.+y/span[y>0. ? 1:0];
        if (!(row>=0. && row<=StationsX-1 && side>=0. && side<=StationsY-1)) return {};
        const int i=std::min(StationsX-2,int(row)),l=std::min(StationsY-2,int(side));
        WaterlinePoint q;
        double correction=0.;
        for (int k=0;k<2;++k) for (int j=0;j<2;++j)
        {
            const double w=(k ? row-i:1.-row+i)*(j ? side-l:1.-side+l);
            const auto& p=cells[i+k][l+j];
            if (w==0.) continue;
            if (!p.wet) return {};
            q.level+=w*p.level;
            // Half a tangent-plane correction is exact for quadratics.
            // Use only horizontal slope and limit it in shoaling water.
            correction+=.5*w*p.gradient.dot(point-site(i+k,l+j));
            q.depth+=w*p.depth;
            if (motion)
            {
                q.drift=q.drift+p.drift*w;
                q.flow=q.flow+p.flow*w;
            }
        }
        correction=std::clamp(correction,-.025,.025);
        q.level+=correction;
        q.depth+=correction;
        q.wet=q.depth>.015;
        return q;
    }
};
struct Ring
{
    V centre{},ahead{};
    double strength=0.,age=0.;
    int handed=1;
};
struct Trace
{
    V point{},out{};
    double strength=0.,age=0.;
};
// Signed height at the last supported blade tip. The blade extends
// 20 cm below the prop origin in Cedar.cpp. Do not carry observations
// across a dry bank, a change of rider or the airborne part of a swap.
struct Tip
{
    V point{};
    double depth=0.;
    bool seen=false,under=false;
};
struct Blade
{
    Tip observed{};
    V contact{};
    bool immersed=false;
    double speed=0.;
};
struct Footprint
{
    Ring rings[Rings]{};
    Trace arms[2][Nodes]{},swirls[2][Nodes]{};
    Blade blade[2]{};
    int head=0,entries=0,exits=0,sheds=0;
    double clock=0.,nextShed=0.,step=0.;
    V last{};
    bool started=false;
    // On a shallow bank tighten that side of the next sheet around the
    // blade. Reopen slowly to avoid popping at a receding wave. Every
    // cell must still acquire a current reading before any use.
    double reach[2]={Surface::Half,Surface::Half};
    void place(Surface& sheet) const
    {
        for (int s=0;s<2;++s) sheet.span[s]=reach[s];
    }
    void fit(const Surface& sheet)
    {
        for (int s=0;s<2;++s)
        {
            double depth=1.;
            for (int j=1;j<Surface::StationsX;++j)
            {
                const auto& p=sheet.cells[j][s*2];
                depth=std::min(depth,p.wet ? p.depth:0.);
            }
            if (depth<.095) reach[s]=std::max(.82,reach[s]-(depth>0. ? .10:.24));
            if (depth>.16) reach[s]=std::min(Surface::Half,reach[s]+.032);
        }
    }
    void seed(V p,V forward,int hand,double energy)
    {
        rings[head]={p,forward,std::clamp(energy,.28,1.),0.,hand};
        head=(head+1)%Rings;
    }
    void travel(const Surface& sheet,double now)
    {
        const V distance=sheet.origin-last;
        const double dt=now-clock;
        if (!started || dt<=0. || dt>.35 || distance.length()>3.)
        {
            *this={};
            started=true;
            last=sheet.origin;
            clock=now;
            fit(sheet);
            return;
        }
        clock=now;
        last=sheet.origin;
        step=dt;
        fit(sheet);
        // Small vortices stay behind the moving blade and spread outward.
        // Shift every tick, including dry recovery, so strokes never join.
        for (auto& trail:swirls)
        {
            for (int i=Nodes-1;i>0;--i)
            {
                auto& n=trail[i];
                n=trail[i-1];
                if (!n.strength) continue;
                const auto q=sheet.at(n.point);
                n.point=n.point+(q.drift+n.out*(.16+.07*std::sin(12.*n.age)))*dt;
                n.age+=dt;
                if (n.age>.72 || !q.wet) n.strength=0.;
            }
            trail[0]={};
        }
        for (auto& r:rings) if (r.strength>0.)
        {
            const auto q=sheet.at(r.centre);
            r.centre=r.centre+q.drift*dt;
            r.age+=dt;
            if (!q.wet || r.age>=1.48) r.strength=0.;
        }
        for (auto& arm:arms) for (auto& n:arm) if (n.strength>0.)
        {
            const auto q=sheet.at(n.point);
            n.point=n.point+(q.drift+n.out*(.28+.12*n.strength))*dt;
            n.age+=dt;
            if (!q.wet || n.age>=2.55) n.strength=0.;
        }
        if (now<nextShed) return;
        nextShed=now+.16;
        const auto mid=sheet.at(sheet.origin);
        // A travelling V follows the passage through transported water.
        // Orbital particle motion can wash the gunwale or push a blade
        // without alternating a moored boat's wake between bow and stern.
        const V relative=distance*(1./dt)-mid.drift;
        const double along=relative.dot(sheet.forward),across=relative.dot(sheet.right);
        const double speed=std::hypot(along,across);
        const double power=mid.wet && std::isfinite(speed) ? fade((speed-.085)/.65):0.;
        // Rotate the existing two shedding points around a hull-shaped
        // ellipse. In scaled coordinates both lie 45 degrees from the
        // downstream support, hence at equal depth behind the centre.
        // Each spreads perpendicular to the *relative* path in metres.
        constexpr double fore=1.47,beam=.275;
        const double support=std::hypot(fore*along,beam*across);
        const double a=power>0. ? fore*along/support:1.;
        const double b=power>0. ? beam*across/support:0.;
        const V transverse=power>0. ? (sheet.right*along-sheet.forward*across)*(1./speed):sheet.right;
        for (int side=0;side<2;++side)
        {
            auto& arm=arms[side];
            for (int j=Nodes-1;j>0;--j) arm[j]=arm[j-1];
            const double sign=side ? 1.:-1.;
            const V out=transverse*sign;
            const V p=sheet.origin-sheet.forward*(fore*(a+sign*b))+sheet.right*(beam*(sign*a-b));
            // Keep the older crest when direction reverses. Leave two
            // transparent rows so each open end collapses independently.
            const int nearIndex=arm[1].strength>0. ? 1:2;
            if (power>0. && arm[nearIndex].strength>0. &&
                ((arm[nearIndex].point-p).length()>1.15 || arm[nearIndex].out.dot(out)<0.))
            {
                const int pad=3-nearIndex;
                for (int j=Nodes-1;j>=3;--j) arm[j]=arm[j-pad];
                arm[1]=arm[2]={};
            }
            arm[0]={p,out,(mid.wet && sheet.at(p).wet) ? power:0.,0.};
            if (arm[0].strength>0.) ++sheds;
        }
    }
    // Project an entry or extraction back to the crossing within the
    // last cosmetic tick. Only transport the new mark for its real age.
    void edge(const Surface& sheet,Tip prior,Tip tip,int hand,double energy)
    {
        V centre=tip.point;
        double age=0.;
        const V back=prior.point-tip.point;
        const double change=tip.depth-prior.depth;
        if (prior.seen && step>0. && step<=.15 && back.dot(back)<.64 && std::abs(change)>1.e-8)
        {
            const double fraction=std::clamp(tip.depth/change,0.,1.);
            const V at=centre+back*fraction;
            const auto water=sheet.at(at);
            if (water.wet)
            {
                const V moved=at+water.drift*(step*fraction);
                if (sheet.at(moved,false).wet)
                {
                    centre=moved;
                    age=step*fraction;
                }
            }
        }
        const int index=head;
        seed(centre,sheet.forward,hand,energy);
        rings[index].age=age;
    }
    // Solve along the inclined blade on the cached water patch. The
    // bracket never extends beyond the sampled tip or the lower shaft.
    static bool cut(const Surface& sheet,V centre,V shaft,double depth,V& point)
    {
        double a=depth<0. ? -.20:0., b=depth<0. ? 0.:.36;
        const auto gap=[&](double s,double& value)
        {
            const V p=centre+shaft*s;
            const auto water=sheet.at(p,false);
            if (!water.wet) return false;
            value=water.level-p.z;
            return true;
        };
        double lo=depth,hi=depth;
        if (depth<0. ? !gap(a,lo):!gap(b,hi)) return false;
        if (lo<0.) return false;
        point=centre+shaft*b;
        if (hi>=0.) return true;
        for (int i=0;i<2;++i)
        {
            const double s=a+(b-a)*lo/(lo-hi);
            double value;
            if (!gap(s,value)) return false;
            point=centre+shaft*s;
            if (std::abs(value)<1.e-6) break;
            if (value>0.) {a=s;lo=value;}
            else {b=s;hi=value;}
        }
        return true;
    }
    void dip(const Surface& sheet,int index,bool present,V centre,V shaft,int hand,double speed,
             bool working=true)
    {
        auto& b=blade[index];
        if (!present || shaft.z<.12) { b={}; return; }
        const V end=centre-shaft*.20;
        const auto sample=sheet.at(end,false);
        const Tip tip{end,sample.level-end.z,sample.wet,sample.wet && sample.level-end.z>=.015*shaft.z};
        const Tip prior=b.observed;
        b.observed=tip;
        // Observe the dry approach even before a fast first catch. A
        // resting blade in a passing wave must not keep shedding rings.
        if (!working && !b.immersed) return;
        const auto q=sheet.at(centre,false);
        if (!q.wet) { b={}; return; }
        const double depth=q.level-centre.z;
        // A submerged centre can still leave a trail when the lower tip
        // is outside the supported strip. Never invent a crossing there.
        const bool wet=tip.seen ? (tip.under || (b.immersed && tip.depth>=.005*shaft.z)):depth>0.;
        if (!wet)
        {
            if (b.immersed && tip.seen && prior.seen)
            {
                edge(sheet,prior,tip,-hand,.51+.22*b.speed);
                ++exits;
            }
            b={};
            b.observed=tip;
            return;
        }
        V contact;
        if (!cut(sheet,centre,shaft,depth,contact)) { b={}; return; }
        if (!b.immersed)
        {
            // A blade already resting in water has no new entry.
            if (tip.seen && prior.seen && !prior.under)
            {
                edge(sheet,prior,tip,hand,.72);
                ++entries;
            }
        }
        else if (step>0.)
        {
            const auto& previous=swirls[index][1];
            V slip=(contact-b.contact)*(1./step)-sheet.at(contact).flow;
            slip.z=0.;
            const double power=fade((slip.length()-.06)/1.25);
            if (!previous.strength || (previous.point-contact).length()<.60)
                swirls[index][0]={contact,sheet.right*hand,power,0.};
        }
        b.immersed=true;
        b.speed=std::max(b.speed,std::abs(speed));
        b.contact=contact;
    }
};
struct Vertex
{
    V point{};
    double alpha=0.,light=0.;
    bool wet=false;
};
template<class Put>
inline void draw(const Surface& sheet,const Footprint& history,Put put)
{
    // Paired dark trough and sky reflection give the wave two readable
    // faces without a white outline. Fade both ends of each strip.
    const auto ridge=[&](int strip,int row,V p,V normal,double width,double power,double foam)
    {
        const auto q=sheet.at(p,false);
        const V delta=p-sheet.origin;
        const double x=delta.dot(sheet.forward),y=delta.dot(sheet.right);
        // Fade out before the sampled patch ends, including the side
        // that shrinks around a shallow bank. No hard cutoff in a turn.
        const double beyond=std::min(x-Surface::Aft,Surface::Aft+3.*Surface::Step-x);
        const double bank=sheet.span[y>0. ? 1:0]-std::abs(y);
        const double edge=fade(std::min(beyond/.26,bank/.17));
        const double strength=q.wet ? power*fade((q.depth-.015)/.095)*edge:0.;
        constexpr double weights[Lanes]={0.,.39,.52,.13,0.};
        constexpr double light[Lanes]={0.,0.,1.,.36,0.};
        // One centre height across the width could bury a lit shoulder
        // below a sloping wave. Interpolate the same twelve cached surface
        // readings locally for each lane. Never reuse a dry lane as a
        // bridge to the next wet one. Collapse toward the last wet point.
        static_assert(Lanes==5);
        const int first=(strip*Rows+row)*Lanes;
        Vertex face[Lanes]{};
        V centre=p;
        centre.z=q.wet ? q.level+.004+.011*strength:sheet.origin.z;
        face[2]={centre,weights[2]*strength,light[2]*foam,q.wet};
        for (int sign:{-1,1})
        {
            V lastWet=centre;
            bool connected=q.wet;
            for (int k=1;k<=2;++k)
            {
                const int lane=2+sign*k;
                if (connected)
                {
                    V v=p+normal*(width*(.5*sign*k));
                    const auto local=sheet.at(v,false);
                    if (local.wet)
                    {
                        const double powerHere=std::min(strength,power*fade((local.depth-.015)/.095)*edge);
                        v.z=local.level+.004+.003*powerHere;
                        face[lane]={v,weights[lane]*powerHere,light[lane]*foam,true};
                        lastWet=v;
                        continue;
                    }
                    connected=false;
                    // An unavailable outer boundary needs a transparent
                    // end at the shoulder, without moving the centre crest.
                    if (k==2) face[2+sign].alpha=0.;
                }
                face[lane]={lastWet,0.,0.,false};
            }
        }
        for (int lane=0;lane<Lanes;++lane) put(first+lane,face[lane]);
    };
    for (int i=0;i<Rings;++i)
    {
        const auto& r=history.rings[i];
        if (!r.strength) continue;
        const V side{-r.ahead.y,r.ahead.x,0.};
        for (int band=0;band<2;++band)
        {
            const double t=r.age-.16*band;
            if (t<0.) continue;
            const double strength=r.strength*(band ? .43:1.)*(1.-fade(t/1.31));
            const double radius=.062+.67*t/(1.+.48*t);
            for (int j=0;j<=Sectors;++j)
            {
                const double a=2.*Pi*j/Sectors;
                // The two trains have different bright faces. Let small
                // facets rotate with the swirl without flickering per tick.
                const double phase=r.handed*t*2.1+1.37*i+2.4*band;
                const double ripple=std::sin(3.*a+phase);
                const double facet=std::sin(5.*a-.63*phase);
                const double shine=fade(.48+.53*ripple+.32*facet);
                const double c=std::cos(a),s=std::sin(a);
                const V n=r.ahead*c+side*s;
                const V p=r.centre+n*(radius*(.88+.047*ripple+.025*facet))
                         +r.ahead*(radius*(.27*c+.067*s*r.handed));
                const double width=(.022+.015*t)*(.62+.63*shine);
                ridge(i*2+band,j,p,n,width,strength*(.05+.95*shine),.98-.38*t);
            }
        }
    }
    for (int side=0;side<2;++side)
    {
        const auto& streak=history.swirls[side];
        for (int i=0;i<Nodes;++i)
        {
            const auto& v=streak[i];
            if (v.strength==0.) continue;
            const double curl=.022*std::sin(21.*v.age)*fade(v.age/.16);
            const double flick=.79+.21*std::sin(34.*v.age+side);
            ridge(2*Rings+4+side,i,v.point+v.out*curl,v.out,.036+.055*v.age,
                v.strength*(1.-fade(v.age/.72))*flick,1.-.55*v.age);
        }
        const auto& arm=history.arms[side];
        for (int i=0;i<Nodes;++i)
        {
            const auto& n=arm[i];
            if (n.strength<=0.) continue;
            const double t=n.age;
            // Pin local texture to the time of shedding rather than the
            // node index, so it travels with the water through a turn.
            const double birth=history.clock-t;
            const double tail=fade((Nodes-1.-i)/2.);
            const double power=n.strength*(1.-fade(t/2.55))*tail;
            for (int band=0;band<2;++band)
            {
                const double eddy=std::sin(5.7*birth+2.7*side+2.3*band+2.8*t);
                const double shine=fade(.53+.44*eddy+.27*std::sin(9.4*birth-1.9*t+band));
                const double rise=fade((t-.12*band)/(.24+.15*band));
                const double spread=.022*eddy+band*(.065+.104*t+.034*shine);
                const V p=n.point+n.out*spread;
                const double width=(.035+.038*t)*(.66+.54*shine);
                const double glancing=(band ? .31:1.)*(.14+.86*shine);
                ridge(2*Rings+side*2+band,i,p,n.out,width,power*rise*glancing,band ? .68:.97);
            }
        }
    }
}
}
