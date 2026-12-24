#include "Verdant/Terra/Drumlins.h"
#include <iostream>
#include <iomanip>
#include <string>
// Exact portable baseline matches native signed Wildwood route. Input
// coordinates must be official island-local metres, not arbitrary world
// positions. A later native site probe independently records canopy shade.
int main()
{
    const Coast::Field Field{204,512.,84.};
    const auto World=Terra::Valley::Drumlins::Generate(Field);
    if (!World.Valid() || World.Producer!=0x54530107u || World.Digest!=0x845b1ddbu) return 2;
    std::cout<<"name,x_m,y_m,moisture,exposure,soil,bedrock,slope_rad,channel_m,water_m\n";
    std::cout<<std::fixed<<std::setprecision(6);
    std::string Name; double X=0.,Y=0.;
    while (std::cin>>Name>>X>>Y)
    {
        const auto Habitat=World.At(X,Y);
        if (!Habitat) return 3;
        const auto& S=*Habitat;
        std::cout<<Name<<','<<X<<','<<Y<<','<<S.Moisture<<','<<S.Exposure<<','<<S.Soil<<','<<S.Bedrock<<','<<S.SlopeRad<<','<<S.ChannelM<<','<<S.WaterM<<"\n";
    }
    return std::cin.eof()?0:4;
}
