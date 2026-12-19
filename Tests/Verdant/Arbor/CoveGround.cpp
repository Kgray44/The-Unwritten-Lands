// Read the same fitted ground as Biosphere's western replay. Metres only.
// No placement or instance generation here. PrecisionStand owns the field.
#include "PrecisionStand.h"
#include "Verdant/Terra/BoulderSupport.h"
#include "Verdant/Terra/Valley.h"
#include <iostream>
#include <iomanip>

int main()
{
    namespace Valley=Terra::Valley;
    const auto world=Valley::GenerateCove({1166,512.,84.});
    if (!world.Valid() || world.Digest!=0x13780f7cu || world.Producer!=0x54530103u) return 1;
    const PrecisionStand stand(world,[](const auto& site,const auto& heights) {
        return Valley::BoulderSupported(8,site,heights);
    },true);
    std::cout<<std::setprecision(17);
    double x=0.,y=0.;
    while (std::cin>>x)
    {
        if (!(std::cin>>y) || !(x>=-102. && x<150. && y>=-54. && y<54.)) return 2;
        const double z=stand.Ground(x,y);
        if (!std::isfinite(z)) return 3;
        std::cout<<z<<'\n';
    }
    return std::cin.eof() ? 0 : 4;
}
