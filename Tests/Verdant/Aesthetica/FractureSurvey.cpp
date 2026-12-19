// Build against Core 91db2937. Reconstruct the original uncarved 4 m lattice,
// the Island vertex colour test and smooth normals. Stdout is binary.
#include <Verdant/Terra/Valley.h>
#include <cmath>
#include <cstdio>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

int main()
{
#ifdef _WIN32
    if (_setmode(_fileno(stdout),_O_BINARY)==-1) return 2;
#endif
    using namespace Terra::Valley;
    const Coast::Field f{1166,512.,84.};
    const auto w=GenerateCove(f);
    if (!w.Valid() || w.Digest!=0x13780f7cu || w.Producer!=0x54530103u) return 1;
    const auto h=[&](int k){return .01*w.HeightCm(k);};
    for (int k=0;k<Count;++k)
    {
        const double x=X(k),y=Y(k),z=h(k);
        double delta=0.;
        if (x>=64 && x<=184 && y>=4 && y<=36)
        {
            const double dx=(h(k+1)-h(k-1))*.125,dy=(h(k+Width)-h(k-Width))*.125;
            const double nz=1./std::sqrt(1.+dx*dx+dy*dy);
            const double moisture=f.Noise(x,y,52.,12)*.5+.5;
            const double exposed=std::max(Coast::Ramp(.06,.23,1.-nz),Coast::LandformAt(f,x,y,z).Rock);
            const auto channel=[&](double shore,double dry,double wet,double rock)
            {
                double grass=dry+(wet-dry)*moisture;
                double ground=shore+(grass-shore)*Coast::Ramp(1.,4.,z);
                return std::round((ground+(rock-ground)*exposed)*255.)/255.;
            };
            delta=channel(.29,.185,.106,.115)-channel(.165,.066,.038,.100);
        }
        const auto& n=w.Nodes[k];
        double row[]={z,n.ChannelM,delta,n.Hardness,n.TalusM,n.SedimentM};
        if (std::fwrite(row,sizeof(row),1,stdout)!=1) return 3;
    }
    return std::fflush(stdout)!=0;
}
