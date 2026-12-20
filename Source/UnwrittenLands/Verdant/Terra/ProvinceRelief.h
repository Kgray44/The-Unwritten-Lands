#pragma once
#include "ProvinceStreams.h"
#include "ProvinceStoss.h"

namespace Terra::Province::Detail
{
struct Relief
{
    const Chart& Map;
    const Network& Water;
    Coast::Field F;
    double Landing=0.;
    unsigned Glacial=0;

    // Independent transects on the same folded beds. Broad rock units
    // retreat along persistent joints. Smaller steps break up the riser.
    // The ramped toe leaves a soil-bearing tread between exposed faces.
    double Mass(double x,double y,double hard,double fold,double joint,double grit) const
    {
        using Coast::Ramp;
        const double a=F.Noise(x,y,167.,2832),b=F.Noise(x,y,52.,2833);
        const auto outlet=Map.Main.back();
        const double alongRiver=(x*outlet.X+y*outlet.Y)/995.;
        const double transverse=(y*outlet.X-x*outlet.Y)/995.;
        const double divide=Ramp(80.,565.,std::abs(transverse));
        const double plain=42.-.032*alongRiver+20.*divide+11.*a+5.3*b+5.9*fold+
            2.1*F.Noise(x,y,29.,2834);
        double z=plain;
        for (const auto& p:Map.Peaks)
        {
            const double u=x-p.Centre.X,v=y-p.Centre.Y;
            if (std::max(std::abs(u),std::abs(v))>1.65*p.RadiusM) continue;
            const double side=.81*u-.586*v,along=.586*u+.81*v;
            const double r=std::sqrt(.77*along*along+1.23*side*side);
            const double edge=Ramp(.30*p.PlateauM,p.PlateauM+20.,r);
            const double flank=r+edge*(24.*fold+11.*b+5.*joint);
            const double low=Ramp(p.PlateauM,p.RadiusM+34.,flank);
            const double high=p.HeightM-.018*r+2.9*b+1.7*fold;
            const double glen=1.-Ramp(.08,.48,std::abs(a+.48*fold+.0018*side));
            const double hollow=glen*Ramp(.08,.38,low)*(1.-Ramp(.53,.96,low));
            const double hanging=Coast::Mix(high,plain,low)-11.*hollow;
            z=std::max(z,hanging);
        }
        const double upland=Ramp(45.,103.,z);
        const double section=z-.118*y+.09*x+3.8*fold+.75*b;
        const double spacing=9.4+2.6*hard;
        const double phase=section/spacing;
        const double t=phase-std::floor(phase);
        const double jointCut=1.-Ramp(.018,.26,std::abs(joint));
        // Rising saw with a rounded, steep return. Avoid a discontinuity
        // at the integral course, including along tile diagonals.
        const double retreat=spacing*(t-Ramp(.61,.99,t));
        const double cliff=Ramp(.13,.72,hard)*Ramp(24.,62.,z)*(1.-Ramp(134.,162.,z));
        const double scour=1.-Ramp(.012,.25,std::abs(b+.45*joint));
        const double tors=cliff*(.22+.57*upland)*(retreat+2.05*jointCut+.65*joint+.78*grit);
        return z-tors-(.65+1.45*upland)*scour+.12*grit+.39*joint;
    }

    // A cut bank at the outside of each bend, a broader depositional
    // toe on the inside. Values on the centreline remain downstream
    // graded even through the tidal flare. No independent surface water.
    static double Section(const Projection& a,double native,double roll,double flake,double grit)
    {
        using Coast::Ramp;
        const double bank=a.Bank();
        const double outer=std::clamp(-a.Bend+.52*roll,-1.,1.);
        const double tilt=outer*std::clamp(a.Side/a.Radius,-1.,1.);
        if (bank<0.)
        {
            const double p=a.Distance/a.Radius;
            return a.Stage-a.Depth*(1.-p*p)*(1.+.22*tilt+.045*grit*p);
        }
        const double apron=5.2-2.7*tilt+1.2*roll;
        const double bankTop=(.86+.32*tilt+.14*flake)*Ramp(-.2,apron,bank);
        const double approach=bank*(.123+.053*tilt+.025*roll);
        const double oldBed=Ramp(2.,16.,bank)*(.70*flake+.61*roll+.16*grit);
        const double floor=a.Stage+std::max(.045*bank,approach+bankTop+oldBed);
        const double blend=Ramp(7.+2.*roll,78.-12.*tilt+5.*flake,bank);
        const double z=Coast::Mix(floor,native,blend);
        return std::max(z,a.Stage+.045*std::min(16.,bank)*(1.-blend));
    }
    // The falling thread scours back under the upper lip. The banks
    // carry the same step onto a staggered rock shoulder and feather
    // into the uncut wall. Otherwise a stage jump produces an 80 m
    // ruler-straight scarp across both valley sides.
    double RockStep(const Projection& a,double z,double x,double y,double flake,double roll) const
    {
        using Coast::Ramp;
        const auto& f=Water.Drops[a.Reach];
        const auto& line=Water.Line[a.Reach];
        const auto& p=line[f.Upper];
        const double run=line[f.Lower].AlongM-p.AlongM;
        const double d=a.Along-p.AlongM;
        const double bank=a.Bank();
        if (d< -32. || d>36. || bank>94.) return z;
        const double t=std::clamp(d/run,0.,1.);
        if (bank<=0.)
        {
            const double bite=4.*t*(1.-t)*Ramp(0.,1.65,-bank);
            return z-.17*f.LiftM*bite;
        }
        const double joint=F.Noise(x+.32*y-.17*p.StageM,.32*y,8.,2846);
        const double edge=Ramp(.03,3.,bank);
        const double wing=edge*(2.3+2.1*joint+1.4*roll+.95*flake);
        const double fan=Ramp(4.,43.,bank);
        const double spread=fan*std::min(26.,.60*bank);
        const double next=Ramp(wing-spread,wing+run+spread,d);
        const double fade=1.-Ramp(29.,86.,bank);
        const double shifted=z+fade*f.LiftM*(t-next);
        // Keep this graded dry approach above the higher pool and taper
        // the lower shoulder. The wet cross-section retains its own bed.
        return std::max(shifted,a.Stage+std::min(.035*bank,.44)*fade);
    }

    double Shore(double z,double coast,double hard,double fold,double joint,double grit) const
    {
        if (coast<0.) return std::max(-38.,coast*(.126+.025*fold));
        const double exposed=Coast::Ramp(.34,.78,hard+.21*fold);
        const double berm=1.-Coast::Ramp(.5,5.7,std::abs(coast-11.-3.*fold));
        const double edge=coast*(.102+.028*joint)+
            exposed*(10.+4.*joint+1.2*grit)*Coast::Ramp(5.,20.+4.*fold,coast)+
            (1.-exposed)*(.72+.29*grit)*berm;
        return Coast::Mix(edge,z,Coast::Ramp(14.,102.,coast));
    }

    double Rock(double x,double y,double coast,double& hard,double& flake,double& grit,double& roll) const
    {
        const double fold=F.Noise(x,y,104.,2830);
        flake=F.Noise(x,y,16.,2831);
        const double q=x+.32*y-.17*(32.+21.*fold);
        const double joint=F.Noise(q+5.*fold,.32*y,11.,2835);
        grit=F.Noise(x+.2*y,y,3.7,2836);
        roll=F.Noise(x,y,37.,2837);
        hard=std::clamp(.5+.37*F.Noise(q,y,78.,2838)+.16*flake+.09*joint,.06,.96);
        return Shore(Mass(x,y,hard,fold,joint,grit),coast,hard,fold,joint,grit);
    }
    double StartLevel() const
    {
        const auto p=Map.Start;
        double a,b,c,d;
        return std::max(8.,Rock(p.X,p.Y,Map.Coast(p.X,p.Y),a,b,c,d));
    }
    bool Sample(int x,int y,Cell& v) const
    {
        using Coast::Ramp;
        const double coast=Map.Coast(x,y);
        if (!(coast>=-2000. && coast<=2000.)) return false;
        v.CoastDm=std::int16_t(std::round(10.*coast));
        if (coast< -64.)
        {
            v.Mm=int(std::round(1000.*std::max(-38.,coast*(.126+.025*F.Noise(x,y,104.,2830)))));
            v.To=Sea;
            return true;
        }
        double hard,flake,grit,roll;
        double z=Rock(x,y,coast,hard,flake,grit,roll);
        v.Hard=Pack(hard);
        const double dx=x-Map.Start.X,dy=y-Map.Start.Y;
        const double distance=std::sqrt(dx*dx+dy*dy);
        if (Glacial) z=Stoss::Apply(Map,Water,x,y,z,coast,distance,hard,flake,grit,roll,Glacial==2);
        if (distance<54.)
        {
            const double grade=Landing-.054*dx+.028*dy+.095*grit+.16*flake;
            z=Coast::Mix(grade,z,Ramp(11.,54.,distance));
        }
        const auto& bin=Water.Bins[Network::Slot(x,y)];
        double wet=0.;
        if (bin.Near<120.)
        {
            const auto reaches=Water.Project(x,y);
            double bed=1.e6;
            for (const auto& a:reaches.Arms)
            {
                if (a.Reach<0 || a.Distance>=96.) continue;
                double candidate=Section(a,z,roll,flake,grit);
                if (Water.FallsRevision && a.Reach<3) candidate=RockStep(a,candidate,x,y,flake,roll);
                // At tributary joins the deeper of the two continuous
                // arms removes the wedge between centres. The far limit
                // converges to untouched country on all sides.
                const double distanceWeight=Ramp(80.,96.,a.Distance);
                const double limit=Coast::Mix(candidate,z,distanceWeight);
                bed=std::min(bed,limit+120.*Ramp(0.,16.,a.Distance-reaches.Nearest().Distance));
                if (a.Bank()<=-.28 && coast>0.) v.To=Channel;
                wet=std::max(wet,1.-Ramp(0.,24.,a.Bank()));
            }
            if (bed<1.e5)
            {
                const double cut=std::min(bed,z);
                z=Coast::Mix(z,Coast::Mix(cut,bed,Ramp(-12.,4.,coast)),Ramp(11.,31.,distance));
            }
        }
        if (coast<=0.) {z=std::min(0.,z);v.To=Sea;}
        v.Mm=int(std::round(1000.*z));
        v.Damp=Pack(wet);
        // Preserve a band of original sloping soil through the arrival,
        // without seeding a drainage outlet or levelling the foothill.
        if (v.To==0 && v.Mm<=0) v.To=Sea;
        return v.Mm>=-60000 && v.Mm<245000;
    }
};
}
