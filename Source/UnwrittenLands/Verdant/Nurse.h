#pragma once
#include "ForestPlan.h"
#include "../Landscape/CopseEdge.h"
#include "../Landscape/BankFringe.h"
#include "../Landscape/BankContour.h"
#include "../Landscape/Hillside.h"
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
    std::vector<Shoot> Fringe;
    double FringeMs=0.;
    size_t OriginalFringe=0,BankEnd=0;
    int32 SlopeDraws=0;
    bool GradeArc=false;
    int32 GradeOffers=0;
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
    bool Build(const FForestPlan& Job,const W::Rights& Rights,const W::BeltMix& Mixed,bool Extend=false,
               bool Shoulder=false,bool Banks=false,bool Contour=false,bool Hills=false)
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
        std::vector<Pocket> Margins,Edges,River,Flats;
        Hills=Hills && Extend && Shoulder;
        Banks=Banks && Extend && Shoulder;
        GradeArc=Banks && Contour;
        std::vector<unsigned char> Occupied;
        if (Extend && Shoulder) Occupied.resize(Stand.size());
        if (Extend) Margins.reserve(Stand.size());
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
            if (Extend)
            {
                using E=Ecoregions::Family;
                const double Light=C->Weight(E::Meadow)+C->Weight(E::Clearing);
                const double Rise=CopseEdge::Vigor(Land.Field.Noise(Parent.X,Parent.Y,19.,Seed^0x1ac26493u),
                    C->Shrub,C->Shelter,C->Disturbance,C->Exposure,Light);
                if (Draw(1100)<Rise) Margins.push_back({N,Rise,*C});
                if (Hills && Stand[N].Slope && Hillside::Seed(Land.Field,Land.Digest,U,V,Parent.X,Parent.Y,
                    Stand[N].Growth.Exposure,Stand[N].Growth.Maturity))
                    Flats.push_back({N,Rise,*C});
                if (Banks && C->Weight(E::Riparian)>.025)
                {
                    const double Pulse=BankFringe::Pulse(C->Weight(E::Riparian),C->Weight(E::Meadow),
                        C->Weight(E::Clearing),C->Shrub,C->Shelter,C->Moisture,
                        Land.Field.Noise(Parent.X,Parent.Y,17.,Seed^0x57f178c3u));
                    if (Draw(3400)<Pulse) River.push_back({N,Pulse,*C});
                }
                if (Shoulder)
                {
                    const double Flank=CopseEdge::Shoulder(Parent.X,Parent.Y);
                    if (Flank>0. && Draw(2350)<Flank) Edges.push_back({N,Flank,*C});
                }
            }
            const double Patch=Land.Field.Noise(Parent.X,Parent.Y,31.,Seed);
            const double Pulse=Coast::Ramp(-.48,.21,Patch+.31*C->Disturbance+.21*C->Shrub);
            if (Draw(0)>=Pulse*W::Unit(.30+.63*C->Density+.32*C->Shrub-.24*C->Exposure)) continue;
            Pockets.push_back({N,Pulse,*C});
        }
        // Keep the first wave ahead of all subsequent sheltered groups.
        // A second pass may borrow only the unused low six-bit slots.
        // Keep the entire first prefix in the spatial index, even rejected
        // or unrevealed groups. Preserve its published row range and hashes.
        static_assert(4ull*Wildwood::Limit*Wildwood::Limit<=(1ull<<18));
        const auto Grow=[&](const Pocket& Area,unsigned Arc,bool Late,bool Edge=false,bool Bank=false,bool Hill=false)
        {
            if (Job.Cancelled.Load()) return false;
            const auto& Parent=Stand[Area.Index].Tree;
            const int U=int(Parent.Id&65535u),V=int((Parent.Id>>16)&65535u);
            const auto Draw=[&](unsigned I){return Coast::Unit(Seed,U,V,33100u+I);};
            const auto* C=&Area.Cover;
            if (Late)
            {
                if (!Edge && !Bank && !Hill && Arc && Draw(1100+Arc)>Area.Pulse*(Arc==1 ? .93 : .46)) return true;
            }
            else if (Arc && (Area.Pulse<.5 || Draw(5+Arc)>.65+.35*C->Shelter)) return true;
            const unsigned Salt=Hill ? 4600u : Bank ? 3500u : Edge ? 2400u : Late ? 1200u : 0u;
            const double Heading=Draw(Salt+1)*6.283185307+Arc*2.39996323;
            const double Radius=Late ? 2.65+3.1*Draw(Salt+2)+Arc*.86 : 2.9+2.6*Draw(2)+Arc*1.2;
            const double X0=Parent.X+Radius*std::cos(Heading),Y0=Parent.Y+Radius*std::sin(Heading);
            const size_t First=Rows.size();
            const unsigned Count=Late ? CopseEdge::Trials : CopseEdge::First;
            CopseEdge::Point Anchor{};
            BankFringe::Slope Bench;
            for (unsigned K=0;K<Count && Rows.size()-First<Limit;++K)
            {
                const unsigned Offset=Salt+8*K+8+Arc*320;
                double X,Y;
                if (Edge || Bank || Hill)
                {
                    auto B=CopseEdge::Bend({Parent.X,Parent.Y},Heading,K,Draw(Offset),Draw(Offset+1),
                        Rows.size()==First ? nullptr : &Anchor);
                    if ((Hill || (Bank && GradeArc)) && Rows.size()!=First && Bench.Bias>0.)
                    {
                        const auto Plain=B;
                        B=Bench.Place(Anchor,Plain);
                        if (Bank) GradeOffers+=int(B.X!=Plain.X || B.Y!=Plain.Y);
                    }
                    X=B.X;
                    Y=B.Y;
                    if (Edge && Draw(Offset+5)>=CopseEdge::Shoulder(X,Y)) continue;
                }
                else if (Late)
                {
                    const auto B=CopseEdge::Reach({X0,Y0},Heading,K,Draw(Offset),Draw(Offset+1),
                        Rows.size()==First ? nullptr : &Anchor);
                    X=B.X;
                    Y=B.Y;
                }
                else
                {
                    const double A=Heading+2.39996323*K+.48*Draw(Offset);
                    const double D=.4+3.9*std::sqrt((K+Draw(Offset+1))/36.);
                    X=.001*std::round(1000.*(X0+D*std::cos(A)));
                    Y=.001*std::round(1000.*(Y0+D*std::sin(A)));
                }
                if (std::abs(X)>=477. || std::abs(Y)>=477.) continue;
                const double Size=Edge ? .001*std::round(900.+115.*Draw(Offset+2)) :
                    Late ? .001*std::round(962.+98.*Draw(Offset+2)) :
                    .001*std::round(900.+160.*(.12*Draw(3+Arc*320)+.88*Draw(Offset+2)));
                const double Crown=.60*Size;
                if (!Room(X,Y,Crown+Pad) || Job.OnStone(X,Y,Crown+Pad)) continue;
                const auto S=Land.At(X,Y);
                if (!S || !W::Usable(*S) || S->ElevationM<3. || S->ElevationM>79. ||
                    (Bank ? !BankFringe::Shoulder(S->ChannelM,Crown+Pad,C->Shelter,Draw(Offset+5)) :
                        S->ChannelM<18.) ||
                    S->CoastM<8. || S->NormalZ<.887 || S->Soil<.29 || S->Moisture<.15 || S->Moisture>.80 ||
                    S->Exposure>.73 || S->Bedrock>.62 || S->Substrate==Terra::Cover::Scree ||
                    S->Substrate==Terra::Cover::Strand) continue;
                const auto Cover=Rights.Trees.At(Land,X,Y);
                if (!Cover || Cover->Sun<.025 || (Cover->Duff<.10 && Cover->Shade<.08)) continue;
                if (Bank && (Cover->Shade<.10 || Cover->Duff<.085)) continue;
                const int Index=Species(*C,*Cover,.30*Draw(Salt+4+Arc*320)+.70*Draw(Offset+3));
                const auto& Art=Form(Index);
                const uint64 Cell=uint64(V-1)*Wildwood::Limit*2+unsigned(U-1);
                const uint64 Id=(Parent.Id&0xffffffff00000000ull)|(0xc3000000ull+(uint64(Arc)<<24))|(Cell<<6)|
                    (Late ? CopseEdge::First+K : K);
                const FRow Site{{Id,Art.Code,X,Y,S->ElevationM,Size,Draw(Offset+4)*360.},Parent.Id,Art.RootM*Size,Crown};
                if (!Fits(Rights,Stand,Site,Index)) continue;
                const auto Foot=Terra::Woodland::Footprint(Land,X,Y,(Bank || Hill) ? Crown+Pad : Crown);
                if (!Foot || Foot->Grade>Art.MaxGrade || Foot->Grade*Art.RootM>Art.ReliefM ||
                    Foot->Above+.02>Art.BranchM*Size) continue;
                if (Late)
                {
                    using E=Ecoregions::Family;
                    const auto Local=Ecoregions::Sample(Land,X,Y);
                    if (!Local) continue;
                    const double Meadow=Local->Weight(E::Meadow),Clearing=Local->Weight(E::Clearing);
                    const double Alpine=Local->Weight(E::Alpine);
                    if (Hill && !Hillside::Room(Cover->Shade,Cover->Duff,Cover->Regrowth,S->NormalZ,
                        S->ChannelM,S->CoastM,Meadow+Clearing,Alpine,
                        Local->Weight(E::RockyCoast)+Local->Weight(E::Dune),Draw(Offset+5))) continue;
                    if ((Edge || Hill) ? !CopseEdge::Sheltered(Cover->Shade,Cover->Duff,Meadow+Clearing,Alpine) :
                        !CopseEdge::Margin(Meadow,Clearing,Alpine)) continue;
                    if (Rows.size()==First)
                    {
                        Anchor={X,Y};
                        if (Hill || (Bank && GradeArc))
                            Bench=BankFringe::Slope::At(S->NormalX,S->NormalY,S->NormalZ,Cover->Shade);
                    }
                }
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
            else if (Rows.size()>First)
            {
                if (Late && Shoulder) Occupied[Area.Index]|=static_cast<unsigned char>(1u<<Arc);
                ++Families;
            }
            return true;
        };
        for (unsigned Arc=0;Arc<3;++Arc)
        for (const auto& Area:Pockets)
            if (!Grow(Area,Arc,false)) return false;
        const double End=FPlatformTime::Seconds();
        Ms=1000.*(End-Start);
        if (Extend)
        {
            const size_t Prefix=Rows.size();
            const int Original=Families;
            for (unsigned Arc=0;Arc<3;++Arc)
            for (const auto& Area:Margins)
                if (!Grow(Area,Arc,true)) return false;
            // Reuse only entirely empty arc domains after every older
            // reservation. Never revisit even one retained sibling ID.
            for (unsigned Arc=0;Arc<3;++Arc)
            for (const auto& Area:Edges)
                if (!(Occupied[Area.Index]&(1u<<Arc)) && !Grow(Area,Arc,true,true)) return false;
            OriginalFringe=Rows.size()-Prefix;
            for (const auto& Area:River)
            {
                const unsigned Arc=BankFringe::FirstVacancy(Occupied[Area.Index]);
                if (Arc<3 && !Grow(Area,Arc,true,false,true)) return false;
            }
            BankEnd=Rows.size()-Prefix;
            for (const auto& Area:Flats)
            {
                const unsigned Arc=BankFringe::FirstVacancy(Occupied[Area.Index]);
                if (Arc==3) continue;
                ++SlopeDraws;
                if (!Grow(Area,Arc,true,false,false,true)) return false;
            }
            Fringe.assign(Rows.begin()+Prefix,Rows.end());
            while (Rows.size()>Prefix)
            {
                const auto& P=Rows.back().Row.Plant;
                Head[Bin(P.Y)*Side+Bin(P.X)]=Rows.back().Next;
                Rows.pop_back();
            }
            Families=Original;
            FringeMs=1000.*(FPlatformTime::Seconds()-End);
        }
        return Rights.Current() && !Job.Cancelled.Load();
    }
};
}
