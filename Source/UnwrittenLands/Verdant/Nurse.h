#pragma once
#include "ForestPlan.h"
#include "Arbor/Pocket.h"
#include "Biosphere/CanopyLayer.h"
#include "Terra/Woodland.h"

namespace Verdant::Underwood
{
// A wind-bent, two metre cohort around a mature seed tree. These flexible
// shoots never enter the physical stand or seed the next generation.
struct FNursePlan
{
    using FRow=W::GapSaplings::Row;
    static constexpr double Pad=W::GapSaplings::Gap;
    static constexpr int Kinds=4;
    static constexpr int Side=128;
    static constexpr int Limit=6;
    static const Arbor::Compact::Profile& Form(int I)
    {
        return I<2 ? Arbor::Compact::Forms[I] : Arbor::Pocket::Forms[I-2];
    }
    struct Shoot { FRow Row; int Index; int Next; int Group; };
    std::vector<Shoot> Rows;
    int Families=0;
    double Ms=0.;

private:
    std::vector<int> Head;
    static int Bin(double X){return int((X+512.)*.125);}
    bool Room(double X,double Y,double Edge) const
    {
        for (int J=Bin(Y)-1;J<=Bin(Y)+1;++J)
        for (int I=Bin(X)-1;I<=Bin(X)+1;++I)
        for (int K=Head[J*Side+I];K>=0;K=Rows[K].Next)
        {
            const auto& Other=Rows[K].Row;
            if (FMath::Square(X-Other.Plant.X)+FMath::Square(Y-Other.Plant.Y)<=
                FMath::Square(Edge+Other.Crown+Pad)) return false;
        }
        return true;
    }

    static int Species(const Ecoregions::Community& C,const W::Floor& Floor,double Draw)
    {
        // Fir in cold evergreen shade, yellow birch on moist disturbed
        // soil, white pine at light edges, beech under sheltered hardwood.
        const double Fir=(.18+C.Conifer+Floor.Needles)*(.28+Floor.Shade+Coast::Ramp(6.,13.,14.-C.TemperatureC));
        const double Birch=(.13+C.Pioneer+C.Disturbance)*(.25+C.Moisture+Floor.Duff);
        const double Pine=(.14+C.Conifer)*(.14+1.4*Floor.Sun)*(1.16-.71*C.Moisture);
        const double Beech=(.09+C.Hardwood+Floor.Leaves)*(.17+Floor.Shade+C.Shelter)*Coast::Ramp(5.,14.,C.TemperatureC);
        const double Pick=Draw*(Fir+Birch+Pine+Beech);
        return Pick<Fir ? 0 : Pick<Fir+Birch ? 1 : Pick<Fir+Birch+Pine ? 2 : 3;
    }

    static bool Fits(const W::Rights& Rights,std::span<const W::Belt::Row> Stand,const FRow& Site,int Index)
    {
        const auto& P=Site.Plant;
        const auto& Profile=Form(Index);
        const auto Clear=Rights.ClearLow(P.X,P.Y,Site.Crown+Pad,[&](const W::Stem& Parent)->std::optional<bool>
        {
            const auto It=std::lower_bound(Stand.begin(),Stand.end(),Parent.Id,
                [](const auto& R,uint64 Id){return R.Tree.Id<Id;});
            if (It==Stand.end() || It->Tree.Id!=Parent.Id) return {};
            const auto* Shape=Arbor::CrownBands::Find(Parent.Form,Parent.Id,
                It->Growth.Exposure,It->Growth.Maturity,It->Slope);
            if (!Shape) return false;
            const double Distance=std::hypot(P.X-Parent.X,P.Y-Parent.Y);
            for (const auto& Part:Shape->Bands)
            {
                const double Lo=Parent.Z+Part.LowM*Parent.Scale-.02;
                const double Hi=Parent.Z+Part.HighM*Parent.Scale+.02;
                for (size_t K=0;K<Profile.BandRadiusM.size();++K)
                {
                    if (P.Z+Arbor::Compact::EdgesM[K]*P.Scale>Hi) break;
                    if (P.Z+Arbor::Compact::EdgesM[K+1]*P.Scale<Lo) continue;
                    if (Distance<=Part.RadiusM*Parent.Scale+Profile.BandRadiusM[K]*P.Scale+Pad) return false;
                }
            }
            return true;
        });
        return Clear.value_or(false);
    }

public:
    bool Build(const FForestPlan& Job,const W::Rights& Rights,const W::BeltMix& Mixed)
    {
        const double Start=FPlatformTime::Seconds();
        const auto Stand=Mixed.Rows();
        const auto& Land=Rights.Land;
        if (Stand.size()!=Rights.Trees.Count() || Stand.empty() || !Rights.Current() ||
            !Terra::Woodland::Supported(Land) || !Head.empty()) return false;
        Head.assign(Side*Side,-1);
        Rows.reserve(Stand.size());
        const unsigned Seed=Coast::Scramble(Land.Producer^Land.Digest^0x56b0973du);
        // Climate and the first seed draw are identical in all sectors.
        struct Pocket { size_t Index; double Pulse; Ecoregions::Community Cover; };
        std::vector<Pocket> Pockets;
        Pockets.reserve(Stand.size());
        for (size_t N=0;N<Stand.size();++N)
        {
            if (Job.Cancelled.Load()) return false;
            const auto& Parent=Stand[N].Tree;
            const auto* Adult=W::TreeArt::Find(Parent.Form);
            if (!Adult || Adult->Intent!=W::TreeArt::Collision::ExistingProxy) continue;
            const int U=int(Parent.Id&65535u),V=int((Parent.Id>>16)&65535u);
            const auto Draw=[&](unsigned I){return Coast::Unit(Seed,U,V,33100u+I);};
            const auto C=Ecoregions::Sample(Land,Parent.X,Parent.Y);
            if (!C) continue;
            const double Patch=Land.Field.Noise(Parent.X,Parent.Y,31.,Seed);
            const double Pulse=Coast::Ramp(-.48,.21,Patch+.31*C->Disturbance+.21*C->Shrub);
            if (Draw(0)>=Pulse*W::Unit(.30+.63*C->Density+.32*C->Shrub-.24*C->Exposure)) continue;
            Pockets.push_back({N,Pulse,*C});
        }
        // Keep the first wave ahead of all subsequent sheltered groups.
        for (unsigned Arc=0;Arc<3;++Arc)
        for (const auto& Area:Pockets)
        {
            if (Job.Cancelled.Load()) return false;
            const auto& Parent=Stand[Area.Index].Tree;
            const int U=int(Parent.Id&65535u),V=int((Parent.Id>>16)&65535u);
            const auto Draw=[&](unsigned I){return Coast::Unit(Seed,U,V,33100u+I);};
            const auto* C=&Area.Cover;
            if (Arc && (Area.Pulse<.5 || Draw(5+Arc)>.65+.35*C->Shelter)) continue;
            const double Heading=Draw(1)*6.283185307+Arc*2.39996323;
            const double Radius=2.9+2.6*Draw(2)+Arc*1.2;
            const double X0=Parent.X+Radius*std::cos(Heading),Y0=Parent.Y+Radius*std::sin(Heading);
            const size_t First=Rows.size();
            for (unsigned K=0;K<36 && Rows.size()-First<Limit;++K)
            {
                const unsigned Offset=8*K+8+Arc*320;
                const double A=Heading+2.39996323*K+.48*Draw(Offset);
                const double D=.4+3.9*std::sqrt((K+Draw(Offset+1))/36.);
                const double X=.001*std::round(1000.*(X0+D*std::cos(A)));
                const double Y=.001*std::round(1000.*(Y0+D*std::sin(A)));
                if (std::abs(X)>=477. || std::abs(Y)>=477.) continue;
                const double Size=.001*std::round(900.+160.*(.12*Draw(3+Arc*320)+.88*Draw(Offset+2)));
                const double Crown=.60*Size;
                if (!Room(X,Y,Crown+Pad) || Job.OnStone(X,Y,Crown+Pad)) continue;
                const auto S=Land.At(X,Y);
                if (!S || !W::Usable(*S) || S->ElevationM<3. || S->ElevationM>79. || S->ChannelM<18. ||
                    S->CoastM<8. || S->NormalZ<.887 || S->Soil<.29 || S->Moisture<.15 || S->Moisture>.80 ||
                    S->Exposure>.73 || S->Bedrock>.62 || S->Substrate==Terra::Cover::Scree ||
                    S->Substrate==Terra::Cover::Strand) continue;
                const auto Cover=Rights.Trees.At(Land,X,Y);
                if (!Cover || Cover->Sun<.025 || (Cover->Duff<.10 && Cover->Shade<.08)) continue;
                const int Index=Species(*C,*Cover,.30*Draw(4+Arc*320)+.70*Draw(Offset+3));
                const auto& Art=Form(Index);
                const uint64 Cell=uint64(V-1)*Wildwood::Limit*2+unsigned(U-1);
                const uint64 Id=(Parent.Id&0xffffffff00000000ull)|(0xc3000000ull+(uint64(Arc)<<24))|(Cell<<6)|K;
                const FRow Site{{Id,Art.Code,X,Y,S->ElevationM,Size,Draw(Offset+4)*360.},Parent.Id,Art.RootM*Size,Crown};
                if (!Fits(Rights,Stand,Site,Index)) continue;
                const auto Foot=Terra::Woodland::Footprint(Land,X,Y,Crown);
                if (!Foot || Foot->Grade>Art.MaxGrade || Foot->Grade*Art.RootM>Art.ReliefM ||
                    Foot->Above+.02>Art.BranchM*Size) continue;
                int& BinHead=Head[Bin(Y)*Side+Bin(X)];
                Rows.push_back({Site,Index,BinHead,Families});
                BinHead=int(Rows.size()-1);
            }
            if (Rows.size()==First+1)
            {
                const auto& P=Rows.back().Row.Plant;
                Head[Bin(P.Y)*Side+Bin(P.X)]=Rows.back().Next;
                Rows.pop_back();
            }
            else if (Rows.size()>First) ++Families;
        }
        Ms=1000.*(FPlatformTime::Seconds()-Start);
        return Rights.Current() && !Job.Cancelled.Load();
    }
};
}
