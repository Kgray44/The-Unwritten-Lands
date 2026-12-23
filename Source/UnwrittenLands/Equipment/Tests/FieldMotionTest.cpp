#if !defined(UE_BUILD_DEVELOPMENT)
// Standalone C++20 check. Supply an unmodified -WildTravel -WildsAudit
// 24 Hz log as argv[1]. No engine or game profile access. Viewpoints
// are analytical. This cannot establish visibility or rendered sharpness.
#include "../FieldMechanism.h"
#include "../FieldSubject.h"
#include <array>
#include <cassert>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <cstdio>

struct Sample { double Time,X,Y,Z; };
using Path=std::vector<Sample>;
struct Errors
{
    std::vector<double> Values;
    unsigned Outside=0;
    void Add(double Mm,double Iris,double Focus,double Target)
    {
        const double Blur=Mm*Mm*std::abs(Target-Focus)/(Iris*Target*(10.*Focus-Mm));
        assert(std::isfinite(Blur));
        Values.push_back(Blur);
        if (Blur>.03) ++Outside;
    }
    double P95()
    {
        std::sort(Values.begin(),Values.end());
        return Values[size_t(std::ceil(double(Values.size())*.95))-1];
    }
};

int main(int argc,char** argv)
{
    assert(argc==2);
    std::ifstream Input(argv[1]);
    assert(Input);
    std::map<unsigned,Path> Fish;
    bool Clean=false,Windward=false;
    for (std::string Line;std::getline(Input,Line);)
    {
        assert(Line.find("Fatal error")==std::string::npos && Line.find("Ensure condition failed")==std::string::npos &&
               Line.find(": Error:")==std::string::npos);
        Windward|=Line.find("GENESIS_ISLAND digest=84a44bd3")!=std::string::npos;
        Clean|=Line.find("Log file closed")!=std::string::npos;
        const auto At=Line.find("WILDS_PATH kind=4 ");
        if (At==std::string::npos) continue;
        Sample P{};
        unsigned Id=0,Valid=0;
        assert(sscanf_s(Line.c_str()+At,"WILDS_PATH kind=4 id=%u time=%lf xyz=%lf,%lf,%lf valid=%u",
            &Id,&P.Time,&P.X,&P.Y,&P.Z,&Valid)==6 && Valid==1);
        auto& Track=Fish[Id];
        assert(Track.empty() || P.Time>Track.back().Time);
        Track.push_back(P);
    }
    assert(Windward && Clean && Fish.size()>=6);
    for (const auto& [Mm,Iris] : std::array<std::pair<double,double>,4>{{{50.,4.},{125.,4.},{200.,4.},{200.,1.8}}})
    {
        Errors Shutter,Follow;
        unsigned Corrections=0,Turns=0;
        for (const auto& Pair:Fish)
        {
            const auto& Track=Pair.second;
            if (Track.size()<10) continue;
            double X=0,Y=0,Z=0;
            for (auto P:Track) { X+=P.X; Y+=P.Y; Z+=P.Z; }
            const double N=double(Track.size());
            for (int I=0; I<8; ++I)
            {
                // Fixed eyes 2 m around the mean track and 1.8 m above.
                // Aim at the last visible position, with no knowledge of
                // the next update. Only the error uses the new position.
                const double Angle=I*.7853981633974483;
                const double A=X/N+200.*std::cos(Angle),B=Y/N+200.*std::sin(Angle),C=Z/N+180.;
                FieldKit::FocusMotion Motion;
                double Next=0.;
                for (size_t J=1;J<Track.size();++J)
                {
                    const auto P=Track[J-1],Q=Track[J];
                    const double Dt=Q.Time-P.Time;
                    if (std::abs(Dt-1./24.)>.00002) { Motion={}; Next=0.; continue; }
                    const double U=P.X-A,V=P.Y-B,W=P.Z-C;
                    const double Depth=std::hypot(U,V,W);
                    const FieldKit::Optics Glass{Mm,Iris,Depth};
                    assert(Glass.Valid());
                    // Hypothetical shutter on each frame. Between scheduled
                    // checks a shutter would refresh the depth, but must not
                    // feed that extra sample into the next comparison.
                    auto Shot=Motion;
                    const double Setting=Shot.Measure(Depth,.265*31.,Glass.FocusRange().NearCm,Dt,J,true);
                    if (P.Time>=Next)
                    {
                        Motion=Shot;
                        Next=P.Time+(Motion.Active ? 0. : .06);
                    }
                    const double Actual=(U*(Q.X-A)+V*(Q.Y-B)+W*(Q.Z-C))/Depth;
                    Shutter.Add(Mm,Iris,Depth,Actual);
                    Follow.Add(Mm,Iris,Setting,Actual);
                    if (Setting!=Depth) ++Corrections;
                    if (std::abs(Setting-Actual)>std::abs(Depth-Actual)+.01) ++Turns;
                }
            }
        }
        assert(Shutter.Values.size()>10000);
        std::cout<<Mm<<" mm f/"<<Iris<<" samples "<<Follow.Values.size()<<" corrected "<<Corrections
                 <<" worse by >0.1mm "<<Turns<<" P95 blur mm "<<Shutter.P95()<<" -> "<<Follow.P95()
                 <<" outside 30um "<<Shutter.Outside<<" -> "<<Follow.Outside<<std::endl;
        assert(Follow.Outside<=Shutter.Outside);
        if (Mm==200.) assert(Shutter.Outside && Follow.Outside*2<Shutter.Outside);
        if (Mm==50.) assert(Corrections==0);
    }
}
#endif
