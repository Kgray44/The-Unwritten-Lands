// Offline input to FaciesScale.py. Compile against the exact Core or Terra
// include root. Stream uncarved 4 m vertices, never game assets or placement.
#include <Verdant/Terra/Uplands.h>
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/Watershed.h"
#include <charconv>
#include <cstdio>
#include <string_view>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

int main(int argc,char** argv)
{
    if (argc!=4) return 4;
    const std::string_view mode=argv[1];
    if (mode!="Cove" && mode!="Uplands") return 4;
    const auto number=[](std::string_view text,Coast::U32& value,int radix)
    {
        const auto end=text.data()+text.size();
        const auto parsed=std::from_chars(text.data(),end,value,radix);
        return parsed.ec==std::errc{} && parsed.ptr==end;
    };
    Coast::U32 seed=0,digest=0;
    if (!number(argv[2],seed,10) || !number(argv[3],digest,16)) return 4;
#ifdef _WIN32
    if (_setmode(_fileno(stdout),_O_BINARY)==-1) return 2;
#endif
    using namespace Terra::Valley;
    const Coast::Field field{seed,512.,84.};
    const bool upland=mode=="Uplands";
    const auto world=upland ? Uplands::Generate(field) : GenerateCove(field);
    if (!world.Valid() || world.Digest!=digest ||
        world.Producer!=(upland ? 0x54530104u : 0x54530103u)) return 1;
    for (int k=0;k<Count;++k)
    {
        const double x=X(k),y=Y(k),z=.01*world.HeightCm(k);
        const auto site=world.MaterialAt(x,y);
        if (!site) return 1;
        const auto s=Verdant::Aesthetica::Watershed(*site);
        // Island.cpp packed ground red and G-B for the dry floor only.
        // No carved channels or sand are evaluated by this study.
        double red=0.,delta=0.;
        if (z>0. && std::abs(x)<Half && std::abs(y)<Half)
        {
            const double dx=.00125*(world.HeightCm(k+1)-world.HeightCm(k-1));
            const double dy=.00125*(world.HeightCm(k+Width)-world.HeightCm(k-Width));
            const double nz=1./std::sqrt(1.+dx*dx+dy*dy);
            const double wet=field.Noise(x,y,52.,12)*.5+.5;
            const double rock=std::max(Coast::Ramp(.06,.23,1.-nz),Coast::LandformAt(field,x,y,z).Rock);
            const auto channel=[&](double beach,double dry,double damp,double stone)
            {
                const double turf=dry+(damp-dry)*wet;
                const double ground=beach+(turf-beach)*Coast::Ramp(1.,4.,z);
                return std::round(255.*(ground+(stone-ground)*rock))/255.;
            };
            red=channel(.39,.22,.044,.13);
            delta=channel(.29,.185,.106,.115)-channel(.165,.066,.038,.100);
        }
        const float row[]={static_cast<float>(z),world.Nodes[k].ChannelM,
                           s.Hardness,s.Bedrock,s.Moisture,s.Deposit,
                           static_cast<float>(red),static_cast<float>(delta)};
        if (std::fwrite(row,sizeof(row),1,stdout)!=1) return 3;
    }
    return std::fflush(stdout)!=0;
}
