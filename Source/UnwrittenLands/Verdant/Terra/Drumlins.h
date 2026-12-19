#pragma once
#include "Uplands.h"

namespace Terra::Valley::Drumlins
{
// Glacial hills trailing away from a broken horseshoe of higher ground.
// Coordinates are island metres. Distances and masks are recomputed before
// transport so both runoff and local habitat follow the resulting relief.
inline constexpr Coast::U32 Producer=0x54530107u;
struct Layout
{
    double Sound,Strike,Flare,Head,Grade,Shift;
};
inline Layout Describe(unsigned seed)
{
    const auto draw=[&](int k){return Coast::Unit(seed,0,0,17100+k);};
    return {117.+24.*draw(0),.19+.25*draw(1),126.+39.*draw(2),
            193.+64.*draw(3),.081+.017*draw(4),21.*draw(5)-10.5};
}
inline void Shape(Erosion::Cell& c,const Layout& p,const Coast::Field& f,int x,int y)
{
    using Coast::Ramp;
    using Coast::Mix;
    using Coast::LandformV3::SmoothMin;
    // Break up both banks in the horizontal plane before computing height.
    const double u=x+47.*f.Noise(x,y,149.,17110)+8.*f.Noise(x,y,41.,17111);
    const double v=y+42.*f.Noise(x,y,132.,17112)+7.*f.Noise(x,y,53.,17113);
    const double a=f.Noise(u,v,133.,17114),b=f.Noise(u,v,54.,17115);
    const double chip=f.Noise(x,y,21.,17116)+.32*f.Noise(x,y,9.,17117);
    const double radius=std::hypot((u+49.)*.98,v*1.07);
    // The spring reaches a shallow inlet. There is no cross-island cut
    // upstream of the headwaters. Widen the bend beyond the active channel.
    const double axis=-48.+9.*std::sin((x+80.)*.026)+p.Shift*Ramp(-80.,p.Sound,x);
    const double d=std::abs(y-axis);
    const double wide=Ramp(8.,70.,std::hypot(d,std::max(0.,-80.-x)));
    const double gap=std::abs(y-axis+wide*(.49*(v-y)+13.*b));
    const double back=Ramp(-260.,-130.,x);
    const double arm=Ramp(4.,p.Flare,gap)*Mix(133.+57.*a,172.+47.*b,Ramp(-45.,45.,y-axis));
    const double notch=Ramp(115.,310.,v)*(1.-Ramp(6.,99.,std::abs(u-.43*v+85.)));
    const double narrows=Ramp(164.,348.,-u)*(1.-Ramp(9.,73.,std::abs(v+.27*u+120.)));
    const double rim=401.-radius+23.*b+7.*chip-132.*notch-121.*narrows;
    const double inlet=p.Sound-x+arm+Ramp(3.,33.,d)*(29.*a+19.*b+6.*chip);
    const double coast=SmoothMin(SmoothMin(rim,inlet,39.),457.-std::hypot(x,y)+5.*chip,46.);
    // Oblique joints break long beaches independently of the Cartesian
    // noise lattice. Avoid disturbing the inlet where the creek meets tide.
    const double beachRun=.83*x+.557*y,beachCross=.83*y-.557*x;
    const double cut=8.*f.Noise(beachRun+7.*chip,beachCross,35.,17126)
        +3.5*f.Noise(beachRun,beachCross,14.,17127);
    const double sea=coast+cut*wide*(1.-Ramp(8.,53.,std::abs(coast)));
    // Long asymmetric glacial hills separated by broader swales. Round
    // each exposed ridge in section before transport rather than clipping it.
    const double col=f.Noise(u-.26*v,v+.36*u,178.,17121);
    const double shoulder=1.-Ramp(4.,195.,std::abs(radius-p.Head-68.*a+51.*col));
    const double fold=f.Noise(u+p.Strike*v,v,102.,17118);
    const double crest=1.12-std::hypot(.22,fold);
    const double chute=f.Noise(u-.33*v,v*.71,76.,17122);
    const double glen=Ramp(.11,.64,1.-std::hypot(.10,1.34*chute))*
        Ramp(-.16,.61,f.Noise(u,v,132.,17123));
    const double divide=f.Relief*(.24+.28*shoulder+.42*crest*crest+.24*a+.079*b+.19*col)
        *(1.-.35*glen);
    const double across=y-p.Strike*x+24.*a+10.*b;
    const double along=x+p.Strike*y;
    const double wave=f.Noise(along*.39,across,31.,17119);
    const double drum=Ramp(-.56,.78,wave)*(.65+.35*Ramp(-.7,.45,b));
    const double foothills=Ramp(9.,222.+23.*b+24.*a,sea);
    const double strand=sea*(.131+.057*a+.036*b);
    const double shelf=strand/std::hypot(1.,strand/15.);
    const double relief=(9.5*drum+2.8*b+1.95*chip)*Ramp(0.,51.,sea);
    const double hill=shelf+foothills*divide+relief;
    const double folds=Ramp(8.,52.,d)*(10.*b+13.*a);
    // Upstream the trough gives way to a bowl, merging into the divide.
    // Cap influence both along and across the watershed, in metres.
    const double distance=std::hypot(gap,1.16*std::max(0.,-80.-x));
    const double flank=Ramp(7.,159.+20.*b+33.*a,distance+folds);
    const double valley=p.Grade*(p.Sound-x)+.149*(std::hypot(distance,2.8)-2.8);
    const double bars=Ramp(6.,40.,distance)*(3.6*drum+1.54*b+.57*chip);
    const double low=Mix(hill,Mix(valley+bars,hill,flank),back);
    // An abandoned side channel curves downhill to the inlet. Its outlet
    // stays open through the moraine instead of ending in a closed bowl.
    const double bend=Ramp(48.,p.Sound+24.,x);
    const double toe=axis*bend+8.*a*Ramp(7.,40.,std::abs(y));
    const double run=std::hypot(y-toe,.65*std::max(0.,-double(x)));
    const double fan=(1.-Ramp(6.,48.+12.*b,run))*Ramp(4.,19.,d)*(1.-Ramp(p.Sound-15.,p.Sound+42.,x));
    const double bench=(p.Sound-x)*p.Grade+.037*(y-toe)+.84*f.Noise(x,y,38.,17120)*
        (1.-bend)+.088*(std::hypot(run,5.)-5.);
    const double edge=Ramp(0.,38.,sea)*Ramp(7.,44.,distance);
    // Keep the valley floor above the curved foreshore at the mouth.
    const double bar=Mix(low,-SmoothMin(-low,-.38*shelf,2.),Ramp(8.,34.,d)*Ramp(51.,123.,x));
    const double z=Mix(bar,bench,fan);
    const double shore=Mix(Mix(strand,p.Grade*sea,1.-wide),z,Ramp(0.,28.+15.*b,sea));
    c.Base={shore,true,true,std::max(0.,sea),d,{}};
    c.Shape=Region(f,x,y,c.Base);
    c.Pass=(1.-fan)*edge;
    c.Z=Mix(std::max(-24.,shore+.34*c.Pass*c.Shape.OffsetM),-24.,
            Ramp(6.,103.,-sea));
}
inline World Generate(const Coast::Field& field)
{
    if (field.Radius!=Half || field.Relief!=84.) return {};
    const auto layout=Describe(field.Seed);
    Erosion::Grid grid(Count);
    for (int k=0;k<Count;++k) Shape(grid[k],layout,field,X(k),Y(k));
    // Round narrow divides before the drainage solve. Each transfer is
    // balanced between neighbours and stays out of the spring and strand.
    std::vector<double> delta(Count);
    for (int step=0;step<4;++step)
    {
        std::fill(delta.begin(),delta.end(),0.);
        for (int j=1;j<Width-1;++j)
        for (int i=1;i<Width-1;++i)
        {
            const int k=Index(i,j);
            for (int offset:{1,Width,Width+1,Width-1})
            {
                const auto& a=grid[k];
                const auto& b=grid[k+offset];
                const double move=(a.Z-b.Z)*(offset==1 || offset==Width ? .139 : .061)*
                    std::min(a.Pass,b.Pass);
                delta[k]-=move;
                delta[k+offset]+=move;
            }
        }
        for (int k=0;k<Count;++k) grid[k].Z+=delta[k];
    }
    // Small outcrops survive on hard beds. Keep these off the channel,
    // wave line and low fan. The final erosion and drainage still see them.
    for (int k=0;k<Count;++k)
    {
        auto& c=grid[k];
        const double x=X(k),y=Y(k);
        const double grit=field.Noise(x,y,17.,17124)+.47*field.Noise(x,y,8.,17125);
        c.Z+=c.Pass*(.47+1.16*c.Shape.Hardness)*grit;
    }
    // Release the temporary slope field before allocating the drainage graph.
    std::vector<double>().swap(delta);
    return Uplands::DrainBasin(field,Producer,grid);
}
}
