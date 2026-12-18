// Standalone C++20. In pipe mode no paths or world identifiers cross the boundary.
#include "../../../Source/UnwrittenLands/Performance/Perception/ColumnView.h"
#include "../../../Source/UnwrittenLands/Performance/Perception/WindwardIdentity.h"
#include <iostream>
#include <string_view>
#include <cstdlib>
using namespace Unwritten::Perception;
static void Check(bool Value,int Line)
{
    if (!Value) { std::cerr<<"FAIL "<<Line<<'\n'; std::exit(1); }
}
#define EXPECT(x) Check(bool(x),__LINE__)

static std::size_t Witnesses{};
static void CheckMath()
{
    FWindwardIdentity A, B;
    EXPECT(!A.Observe(7,1166,512.,84.,0x84252641u));
    EXPECT(!A.Observe(7,1166,512.,83.,0x84a44bd3u));
    EXPECT(!A.Observe(5,1166,512.,84.,0x84a44bd3u));
    EXPECT(!A.Observe(6,1166,512.,84.,0x84a44bd3u));
    EXPECT(A.Observe(5,1166,512.,84.,0x84252641u) && !A.Current());
    EXPECT(!A.Observe(7,1166,512.,84.,0x84a44bd3u));
    EXPECT(B.Observe(7,1166,512.,84.,0x84a44bd3u) && B.Current());
    EXPECT(!B.Observe(7,1165,512.,84.,0x84a44bd3u));
    EXPECT(!B.Observe(7,1166,511.,84.,0x84a44bd3u));
    EXPECT(FColumnView({}).Potential({0.,0.,0.},1.,1.,0.));
    for (int Tilt=-90;Tilt<=90;Tilt+=5)
    {
        const double Pitch=Tilt*.017453292519943295;
        for (double Pan:{-2.4,0.,1.3})
        {
            const double C=std::cos(Pitch), S=std::sin(Pitch), X=std::cos(Pan), Y=std::sin(Pan);
            const FPoint Eye{53.,-22.,10.}, F{X*C,Y*C,S}, R{-Y,X,0.}, U{-X*S,-Y*S,C};
            FProjection::FMatrix M{};
            M[0]={R.X,U.X,0.,F.X}; M[1]={R.Y,U.Y,0.,F.Y}; M[2]={R.Z,U.Z,0.,F.Z};
            M[3]={-R.Dot(Eye),-U.Dot(Eye),.01,-F.Dot(Eye)};
            for (auto& Row:M) Row[0]=Row[0]*1.8+.13*Row[3];
            const FProjection View=FProjection::From(M);
            EXPECT(View.Valid);
            const FColumnView Lens(View);
            for (int I=-8; I<=8; ++I)
                for (int J=-8; J<=8; ++J)
                    for (double D:{.02,1.,50.,500.})
                    {
                        const double H=(I/8.-.13)*D/1.8, V=J/8.*D;
                        const FPoint P{Eye.X+F.X*D+R.X*H+U.X*V, Eye.Y+F.Y*D+R.Y*H+U.Y*V,
                                       Eye.Z+F.Z*D+R.Z*H+U.Z*V};
                        EXPECT(Lens.Potential(P,0.,0.,0.));
                        EXPECT(Lens.Potential({P.X+6.,P.Y-6.,P.Z-100.},6.,6.,0.));
                        EXPECT(Lens.Potential({P.X+6.,P.Y-6.,P.Z+2.},4.,4.,2.));
                        ++Witnesses;
                    }
            if (Tilt==-90)
            {
                EXPECT(!Lens.Potential({53.,-22.,11.},6.,6.,0.));
                EXPECT(Lens.Potential({53.,-22.,11.},6.,6.,2.));
                EXPECT(!Lens.Potential({153.,-22.,0.},1.,1.,0.));
                EXPECT(Lens.Potential({153.,-22.,0.},1.,1.,-1.));
                EXPECT(Lens.Potential({153.,-22.,0.},1.,1.,std::numeric_limits<double>::infinity()));
            }
        }
    }
}

static void Replay()
{
    unsigned Poses{};
    EXPECT(std::cin>>Poses && Poses==4);
    for (unsigned I=0; I<Poses; ++I)
    {
        FProjection::FMatrix M{};
        for (auto& Row:M)
            for (double& V:Row) EXPECT(std::cin>>V && std::isfinite(V));
        const auto View=FProjection::From(M);
        EXPECT(View.Valid);
        const FColumnView Lens(View);
        int N{};
        EXPECT(std::cin>>N && N>0 && N<=176);
        for (int J=0;J<N;++J)
        {
            int X{},Y{};
            EXPECT(std::cin>>X>>Y && X>=-64 && X<64 && Y>=-64 && Y<64);
            const FPoint P{12.*X+6.,12.*Y+6.,1.05};
            unsigned Flags{};
            for (int K=0;K<3;++K)
                if (Lens.Potential(P,6.,6.,K*2.)) Flags|=1u<<K;
            EXPECT(Flags==0 || Flags==4 || Flags==6 || Flags==7);
            std::cout<<Flags;
        }
        std::cout<<'\n';
    }
    std::cin>>std::ws;
    EXPECT(std::cin.eof());
}

int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--columns") Replay();
    else
    {
        EXPECT(argc==1);
        CheckMath();
        std::cout<<"PASS "<<Witnesses<<" in-view points, "<<sizeof(FColumnView)<<" bytes per prepared view\n";
    }
}
