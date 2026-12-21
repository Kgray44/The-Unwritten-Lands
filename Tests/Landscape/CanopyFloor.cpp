#include "Landscape/CanopyFloor.h"
#include <limits>

namespace CF=Living::CanopyFloor;
namespace FR=Living::FloorRelief;

int main()
{
    CF::LC::Stand Stand{};
    Stand.Mature=.9; Stand.Density=.86; Stand.Soil=.73;
    CF::LC::W::Floor Mat{};
    // Secondary and tertiary samples from A station 3. Synthetic stand.
    Mat.Needles=164./255.; Mat.Leaves=19./255.; Mat.Moss=56./255.;
    Mat.Shade=.79; Mat.Regrowth=.03;
    const CF::Bias Prior{.52,.51,.27};
    const auto Dark=CF::Study::Compose(Stand,Mat,Prior);
    if (!(Dark.Fronds<Prior.Fronds && Dark.Short>Prior.Short && Dark.Bank==Prior.Bank)) return 1;
    auto NoNeedles=Mat;
    NoNeedles.Needles=0.;
    const auto Bare=CF::Study::Compose(Stand,NoNeedles,Prior);
    if (!(Bare.Fronds>Dark.Fronds && Bare.Short<Dark.Short)) return 2;
    const auto Original=[&](CF::Bias B){return B.Fronds==Prior.Fronds &&
        B.Short==Prior.Short && B.Bank==Prior.Bank;};
    auto Mature=Stand;
    Mature.Evergreen=.9;
    Mature.Understory=.7;
    auto Bed=Mat;
    Bed.Regrowth=1.;
    if (CF::Study::Compose(Mature,Bed,Prior).Short<Prior.Short) return 10;
    Bed.Shade=.1;
    if (CF::Study::Compose(Mature,Bed,Prior).Short>=Prior.Short) return 11;
    Stand.Opening=.6;
    if (!Original(CF::Study::Compose(Stand,Mat,Prior))) return 3;
    Stand.Opening=0.; Stand.Dated=true;
    if (!Original(CF::Study::Compose(Stand,Mat,Prior))) return 4;
    Stand.Dated=false;
    auto Bad=Mat;
    Bad.Moss=std::numeric_limits<double>::quiet_NaN();
    if (!Original(CF::Study::Compose(Stand,Bad,Prior))) return 5;
    Stand.Understory=.86; Stand.Young=.82; Stand.Mature=.12;
    Mat.Shade=.39; Mat.Moss=.82; Mat.Regrowth=.81;
    const auto Green=CF::Study::Compose(Stand,Mat,Prior);
    if (!(Green.Fronds>Prior.Fronds && Green.Short<Prior.Short && Green.Bank==Prior.Bank)) return 6;
    const auto Empty=CF::Study::Compose(Stand,Mat,{});
    if (Empty.Fronds || Empty.Short || Empty.Bank) return 7;
    unsigned Denied=0;
    const double H=FR::Height(Dark,511,1.,1.,.65,[&](double){++Denied;return false;});
    if (H!=1. || Denied!=1) return 8;
    for (unsigned Code=501;Code<=518;++Code)
        for (const auto& Bias:{Dark,Green})
            for (unsigned I=0;I<=100;++I)
            {
                const double Scale=.60+.80*I/100.;
                const double Tall=Scale*(.84+.35*I/100.);
                const double Result=FR::Height(Bias,Code,Scale,Tall,.49,[](double){return true;});
                if (!(Result>=.84*Scale && Result<=1.19*Scale) ||
                    (!FR::Eligible(Code) && Result!=Tall)) return 9;
            }
    return 0;
}
