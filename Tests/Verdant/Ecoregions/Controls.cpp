#include "SignedForest.h"
#include "Verdant/Ecoregions/Frozen.h"
#include "Verdant/Ecoregions/Presentation.h"
#include "Verdant/Ecoregions/LitterView.h"
#include "Verdant/Aesthetica/LitterField.h"

namespace B=E::Regional;
namespace L=Verdant::Aesthetica::Litter;
struct Runs
{
    unsigned Count=0,LongM=0,RunM=0,Strong=0;
    E::Family Previous=E::Family::Count;
    void Read(const E::Community& C)
    {
        auto I=std::max_element(C.Weights.begin(),C.Weights.end());
        const auto Lead=E::Family(I-C.Weights.begin());
        Strong+=*I>=.65f;
        if (Lead!=Previous)
        {
            if (RunM>=16) LongM+=RunM;
            Previous=Lead;
            ++Count;
            RunM=0;
        }
        else RunM+=4;
    }
    unsigned Sustained() const {return LongM+(RunM>=16 ? RunM : 0);}
};

int main(int argc,char** argv)
{
    EXPECT_V15(argc==2);
    unsigned Vertices=0;
    for (auto Entry:{J::Wildwood,J::Corrie,J::Ridge})
    {
        const auto W=J::ForestFor({Entry.Seed,512.,84.},Entry.Digest);
        const auto T=Parents(W,argv[1]);
        const B::LitterView View{T,E::Defaults};
        const B::LitterView Pattern{T,E::Defaults,true};
        for (auto Area:{R::Survey::Primary,R::Survey::Holdout})
        {
            const auto A=R::Replay(W,T,Area);
            if (Entry.Digest==J::Corrie.Digest && Area==R::Survey::Primary)
            {
                EXPECT_V15(!A);
                continue;
            }
            EXPECT_V15(A && A==R::Select(W,T,Area,[](auto,auto,double){return true;}));
            double Wind=1.,Surf=1.,Fronds=0.,Browse=0.,Evergreen=0.,Release=0.;
            unsigned Changed=0;
            unsigned Shift[7]{};
            Runs Original,Grouped;
            unsigned Index=0;
            for (const auto& Q:A->Path)
            {
                ++Vertices;
                const auto C=E::Sample(W,Q.X,Q.Y);
                const auto G=T.At(W,Q.X,Q.Y);
                const auto H=View.At(W,Q.X,Q.Y);
                const auto Sound=E::Present(W,T,Q.X,Q.Y,{4.,-1.,0.});
                EXPECT_V15(C && G && H && Sound && !Sound->ProjectedCover && Sound->Audio.SurfAt(1.f)==1.f);
                const auto P=B::Pressure(W,Q.X,Q.Y,*W.At(Q.X,Q.Y),*C);
                EXPECT_V15(P && !B::Pressure(W,Q.X,Q.Y,*W.At(Q.X,Q.Y),*E::Sample(W,Q.X,Q.Y,G->Shade)));
                const auto Air=B::Airborne(*C,*G,.02,0.,.2,3.,true,false);
                const auto Rain=B::Airborne(*C,*G,.8,.6,.2,3.,true,false);
                const auto Plants=B::Plants(*C,*G);
                const double Food=B::Browse(*C,*G);
                EXPECT_V15(Air && Rain && Rain->Release==0. && Food>=.8 && Food<=1.2);
                for (double V:{P->Enclosure,P->Open,P->Pioneer,P->Lee,P->Evergreen,P->Mature,P->Fallen,
                    Air->Release,Air->Insects,Air->Shelter,Air->Sun,Air->Moisture,Plants.Fronds,Plants.Short,Plants.Bank})
                    EXPECT_V15(E::Detail::Fraction(V));
                Wind=std::min(Wind,double(Sound->Audio.GroundWind));
                Surf=std::min(Surf,double(Sound->Audio.DistantSurf));
                Fronds=std::max(Fronds,Plants.Fronds);
                Browse+=Food;
                Evergreen+=P->Evergreen;
                Release=std::max(Release,Air->Release);
                Changed+=Channels(*G)!=Channels(*H);
                const auto S=W.At(Q.X,Q.Y);
                const auto N=E::Neighbourhood(W,Q.X,Q.Y,*S);
                const auto New=Pattern.At(W,Q.X,Q.Y);
                const auto Mix=E::Present(W,T,Q.X,Q.Y,{4.,-1.,0.},E::Defaults,{},true);
                EXPECT_V15(N && New && Mix && !Mix->ProjectedCover && Mix->Audio.SurfAt(1.f)==1.f);
                const auto Fresh=B::Pressure(W,Q.X,Q.Y,*S,*N);
                const auto Drift=B::Airborne(*N,*G,.02,0.,.2,3.,true,false);
                EXPECT_V15(Fresh && Drift && Fresh->Lee>=0.);
                Original.Read(*C);
                Grouped.Read(*N);
                double Sum=0.;
                for (unsigned I=0;I<E::FamilyCount;++I)
                {
                    Sum+=N->Weights[I];
                    EXPECT_V15(E::Detail::Fraction(N->Weights[I]) && (C->Weights[I] || !N->Weights[I]));
                }
                EXPECT_V15(std::abs(Sum-1.)<.00001 && N->Disturbance==C->Disturbance);
                for (auto F:{E::Family::RockyCoast,E::Family::Dune,E::Family::Riparian,E::Family::Marsh,E::Family::CoastalWood})
                    EXPECT_V15(N->Weight(F)==C->Weight(F));
                const auto U=B::Plants(*N,*G);
                Shift[0]+=std::abs(P->Evergreen-Fresh->Evergreen)>.01;
                Shift[1]+=std::abs(C->Age-N->Age)>.01;
                Shift[2]+=std::abs(Plants.Fronds-U.Fronds)+std::abs(Plants.Short-U.Short)>.01;
                Shift[3]+=Channels(*G)!=Channels(*New);
                Shift[4]+=std::abs(Drift->Release-Air->Release)+std::abs(Drift->Insects-Air->Insects)>.01;
                Shift[5]+=std::abs(Sound->Audio.GroundWind-Mix->Audio.GroundWind)>.01;
                Shift[6]+=std::abs(Sound->Audio.DistantSurf-Mix->Audio.DistantSurf)>.01;
                if (std::find(A->Stations.begin(),A->Stations.end(),Index)!=A->Stations.end())
                {
                    auto Report=[](auto Data){
                        std::printf(" %u/%u/%u/%u",unsigned(Data[0]),unsigned(Data[1]),unsigned(Data[2]),unsigned(Data[3]));
                    };
                    std::printf("station %u",Index);
                    Report(Channels(*G)); Report(Channels(*H)); Report(Channels(*New));
                    std::puts("");
                }
                ++Index;
            }
            std::printf("area %u vertices %zu changed %u minWind %.3f minSurf %.3f maxFrond %.3f meanBrowse %.3f meanEvergreen %.3f maxRelease %.3f\n",
                unsigned(Area),A->Path.size(),Changed,Wind,Surf,Fronds,Browse/A->Path.size(),Evergreen/A->Path.size(),Release);
            std::printf("runs %u->%u sustained %u->%u strong %u->%u shifts",Original.Count,Grouped.Count,
                Original.Sustained(),Grouped.Sustained(),Original.Strong,Grouped.Strong);
            for (unsigned N:Shift) std::printf(" %u",N);
            std::puts("");
            EXPECT_V15(Changed && Wind<1. && Surf<1. && Fronds>0.);
        }
        L::Grid Control,Trial;
        for (int I=0;I<L::Grid::Size;++I)
        {
            EXPECT_V15(Control.Next(W,T,T.Snapshot())!=L::Grid::Result::Invalid);
            EXPECT_V15(Trial.Next(W,View,T.Snapshot())!=L::Grid::Result::Invalid);
        }
        const auto A=Control.Pixels(W,T,T.Snapshot()),D=Trial.Pixels(W,T,T.Snapshot());
        EXPECT_V15(A.size()==513*513 && A.size()==D.size());
        unsigned Changes[4]{};
        for (unsigned I=0;I<A.size();++I)
        for (int Jj=0;Jj<4;++Jj)
        {
            EXPECT_V15(D[I][Jj]>=A[I][Jj]);
            Changes[Jj]+=D[I][Jj]!=A[I][Jj];
        }
        std::printf("RGBA changed %u %u %u %u\n",Changes[0],Changes[1],Changes[2],Changes[3]);
        EXPECT_V15(Changes[0] && Changes[1] && Changes[2] && !Changes[3]);
    }
    EXPECT_V15(Vertices==517);
    std::puts("PASS");
}
