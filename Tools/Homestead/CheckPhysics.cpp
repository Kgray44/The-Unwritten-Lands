#include "../../Source/UnwrittenLands/Homestead/HomePhysics.h"
#include "../../Source/UnwrittenLands/Homestead/HearthSound.h"
#include "../../Source/UnwrittenLands/Homestead/HearthShape.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <numbers>

int main()
{
    using namespace HomePhysics;
    assert(AtSeat(66.,-15.,84.,.91) && AtSeat(89.,15.,100.,1.));
    assert(!AtSeat(65.99,0.,92.,1.) && !AtSeat(89.01,0.,92.,1.));
    assert(!AtSeat(76.,15.01,92.,1.) && !AtSeat(76.,0.,92.,.909));
    assert(AtMat(0.,22.,104.) && !AtMat(1.,22.,92.));
    for (double Z : {-168.,352.,std::numeric_limits<double>::quiet_NaN()})
        assert(!AtSeat(76.,0.,Z,1.) && !AtMat(0.,0.,Z));
    std::puts("PASS nearby chair and mat limits, facing, stacked floors and invalid height");
    assert(HandleY(false)==-9. && HandleY(true)==-89.);
    for (bool Open : {false,true})
    {
        const double Offset=std::abs(HandleY(Open));
        assert(Offset+4.<161. && std::abs(Offset-LeafY(Open))+4.<34.);
        assert(Open ? Offset-4.>DoorHalf : Offset+4.<DoorHalf);
    }
    assert(LeafY(true)-34.>DoorHalf && DoorHalf>43. && DoorTop>198.);
    std::puts("PASS pull plates and leaves outside the open passage, inside the closed leaf");
    for (int Sign : {-1,1})
    {
        assert(BaySide(.5,Sign*360.5,-.5)==Sign);
        assert(BaySide(-.5,Sign*359.5,.5)==Sign);
        assert(!BaySide(.501,Sign*360.,0.) && !BaySide(0.,Sign*359.49,0.));
        assert(!BaySide(0.,Sign*360.,.501) && !BaySide(0.,Sign*360.51,0.));
    }
    assert(!BaySide(0.,std::numeric_limits<double>::quiet_NaN(),0.) && !BaySide(0.,0.,0.));
    int GroundTests=0;
    for (bool Tent : {false,true}) for (int Turn=0;Turn<24;++Turn)
    {
        const double Yaw=Turn*std::numbers::pi/12.;
        const double C=std::cos(Yaw),S=std::sin(Yaw);
        const FBox2 Base{415.,-721.,Tent ? 135. : 180.,Tent ? 130. : 180.,C,S};
        const FGroundPad Pad{Base,244.};
        assert(Pad.Covers(Base.X,Base.Y,2.,2.,228.,228.,0.));
        assert(Pad.Covers(Base.X,Base.Y,2.,2.,254.,254.,0.));
        assert(!Pad.Covers(Base.X,Base.Y,2.,2.,227.,227.99,0.));
        assert(!Pad.Covers(Base.X,Base.Y,2.,2.,254.01,255.,0.));
        assert(!Pad.Covers(Base.X,Base.Y,2.,2.,240.,254.,-1.));
        assert(!Pad.Covers(Base.X,Base.Y,-1.,2.,240.,254.,0.));
        assert(!Pad.Covers(Base.X,Base.Y,1.,2.,255.,235.,0.));
        assert(!Pad.Covers(Base.X,Base.Y,2.,2.,240.,std::numeric_limits<double>::infinity(),0.));
        assert(!Pad.Covers(std::numeric_limits<double>::quiet_NaN(),Base.Y,2.,2.,240.,254.,0.));
        for (double Wind : {0.,11.,150.}) for (int I=-24;I<=24;++I) for (int J=-24;J<=24;++J)
        {
            const double X=Base.X+I*15.,Y=Base.Y+J*15.;
            const bool Covered=Pad.Covers(X,Y,7.,12.,201.,256.,Wind);
            // Same contact as the original Meadow predicate. Wind included
            // in the supplied box is equivalent to expanding exactly once.
            assert(Covered==Intersect(Base,{X,Y,7.+Wind,12.+Wind,1.,0.}));
            assert(Covered==Pad.Covers(X,Y,7.+Wind,12.+Wind,201.,256.,0.));
            if (Covered) assert(std::abs(X-Base.X)<=Pad.ReachX()+7.+Wind &&
                                std::abs(Y-Base.Y)<=Pad.ReachY()+12.+Wind);
            ++GroundTests;
        }
    }
    std::printf("PASS %d rotated plant boxes, single wind margin, height gates and dirty bounds\n",GroundTests);
    const FBox2 Rig{0,0,RigHalfX,RigHalfY,1,0};
    assert(RigHalfX-110.5>=10 && RigHalfY-221>=10 && RigHeight>=300);
    assert(Intersect(Rig,{135,0,14,14,1,0}));
    assert(Intersect(Rig,{0,240,14,14,1,0}));
    assert(!Intersect(Rig,{150,0,14,14,1,0}));
    std::puts("PASS two-bay rig margins and side/end keepouts");
    {
        using namespace HearthShape;
        for (unsigned Seed=0;Seed<Stones;++Seed) for (int I=0;I<Stones;++I)
        {
            const auto R=Rock(Seed,I);
            const double Angle=R.Twist*std::numbers::pi/180.;
            const double Depth=.5*std::hypot(R.Depth*std::cos(Angle),R.Width*std::sin(Angle));
            // Bound radial distance for every point of the rotated ellipsoid.
            assert(R.Radius*R.Radius+2.*R.Radius*Depth+R.Width*R.Width*.25<58.*58.);
        }
        assert(Weather(1.,0.,0.,0.).Height<Weather(0.,0.,0.,0.).Height);
        assert(Weather(0.,0.,0.,0.).Lean==0.);
        const auto Max=Weather(0.,1.,100.,1.);
        int Triangles=0;
        for (const auto& F : Tongues)
        {
            std::array<FPoint,Layers*Sides+1> Mesh;
            for (int I=0;I<=Layers*Sides;++I)
            {
                const auto V=Vertex(F,I/Sides,I%Sides);
                const auto Radius=std::hypot(V.X,V.Y);
                assert(BaseZ+V.Z*Max.Height+Radius*Max.Lean<52.);
                assert(BaseZ-Radius*Max.Lean>0. && Radius+V.Z*Max.Height*Max.Lean<58.);
                Mesh[I]=V;
            }
            Faces(0,[&](int A,int B,int C)
            {
                assert(A>=0 && A<=Layers*Sides && B>=0 && B<=Layers*Sides && C>=0 && C<=Layers*Sides);
                auto Minus=[](FPoint U,FPoint V){return FPoint{U.X-V.X,U.Y-V.Y,U.Z-V.Z};};
                const auto U=Minus(Mesh[B],Mesh[A]),V=Minus(Mesh[C],Mesh[A]);
                assert(std::hypot(U.Y*V.Z-U.Z*V.Y,U.Z*V.X-U.X*V.Z,U.X*V.Y-U.Y*V.X)>.01);
                ++Triangles;
            });
        }
        assert(Triangles==392);
        std::printf("PASS hearth bounds in wind and rain, %d nondegenerate faces, 121 stone placements checked\n",Triangles);
    }
    FHearthSound A,B;
    double Sum=0.,Square=0.;
    int Peak=0;
    for (int I=0;I<8*FHearthSound::Rate;++I)
    {
        const int S=A.Sample();
        assert(S==B.Sample());
        Sum+=S;
        Square+=S*S;
        Peak=std::max(Peak,std::abs(S));
    }
    const auto Mean=Sum/(8*FHearthSound::Rate), RMS=std::sqrt(Square/(8*FHearthSound::Rate));
    assert(std::abs(Mean)<60. && RMS>200. && RMS<5000. && Peak<26000);
    std::printf("PASS hearth mono 8s 24 kHz peak %d RMS %.2f DC %.2f\n",Peak,RMS,Mean);
    std::array<FBearing,MaxPieces> Plan;
    Plan[0]={-1,30,30,true};
    Plan[1]={0,25,6,false};
    Plan[2]={1,4,2,false};
    Plan[3]={2,1,0,false};
    assert(HoldsLoad(Plan,4)); // 25 + 4 + 1 carried all the way to ground
    Plan[3].Demand=2;
    assert(!HoldsLoad(Plan,4));
    Plan[1].Grounded=true;
    assert(HoldsLoad(Plan,4));
    Plan[0].Parent=3;
    assert(!HoldsLoad(Plan,4)); // cycle across a bearing surface
    Plan[0].Parent=4;
    assert(!HoldsLoad(Plan,4)); // dangling connection
    Plan[0].Parent=-1;
    assert(!HoldsLoad(Plan,97));
    std::puts("PASS transfer, overload, independent post, cycle, dangling support, capacity");
    // An otherwise legal pickup must not corrupt the next save. A chest on
    // a full span cannot accept even a light item carried in from a footing.
    Plan={};
    Plan[0]={-1,30,240,true};
    Plan[1]={0,25,60,false};
    for (int I=2;I<=4;++I) Plan[I]={1,15,0,false};
    Plan[5]={1,7,0,false};
    Plan[6]={1,5,4,false};
    for (int I=7;I<=9;++I) Plan[I]={1,1,0,false};
    Plan[10]={0,1,0,false};
    assert(HoldsLoad(Plan,11));
    Plan[10].Parent=6;
    assert(!HoldsLoad(Plan,11));
    Plan[10].Parent=0;
    assert(HoldsLoad(Plan,11));
    std::puts("PASS chest transfer at span budget 60, refused 61, original retained");
    for (unsigned Walls=0;Walls<16;++Walls)
        for (unsigned Posts=0;Posts<16;++Posts)
        {
            const bool Opposite=((Walls&1) && (Walls&4)) || ((Walls&2) && (Walls&8));
            assert(RoofBearing(Walls,Posts)==(Opposite || Posts==15));
            for (unsigned Edge=0;Edge<4;++Edge)
                assert(BeamBearing(Posts,Edge)==(((Posts>>Edge)&1) && ((Posts>>((Edge+3)%4))&1)));
        }
    for (int I=0;I<24;++I)
    {
        const double Theta=I*std::numbers::pi/12., C=std::cos(Theta),S=std::sin(Theta);
        const FBox2 Base={0,0,180,180,C,S};
        for (int Sign : {-1,1})
        {
            const double DX=-Sign*360.*S,DY=Sign*360.*C;
            assert(BaySide(DX*C+DY*S,-DX*S+DY*C,0.)==Sign);
            const FBox2 Next={Sign*360*C,Sign*360*S,180,180,C,S};
            const FBox2 Over={Sign*359*C,Sign*359*S,180,180,C,S};
            assert(!Intersect(Base,Next) && Intersect(Base,Over) && Intersect(Over,Base));
        }
        const FBox2 Wall={171*C,171*S,9,161,C,S};
        const FBox2 Return={-171*S,171*C,9,161,-S,C};
        assert(!Intersect(Wall,Return));
        assert(Intersect(Wall,Base));
    }
    std::puts("PASS two-bay discovery from either end, all 24 orientations and half-centimetre limits");
    assert(ValidLength(96,7417) && !ValidLength(97,7494));
    for (int N=1;N<=96;++N)
    {
        assert(ValidLength(N,25+N*77));
        assert(!ValidLength(N,24+N*77) && !ValidLength(N,26+N*77));
    }
    // The central Windward landing falls 5.5 cm/m along local +X.
    // Keep the ground rule fixed and turn the scripted tent across the grade.
    auto Relief=[](double Degrees)
    {
        const double R=Degrees*std::numbers::pi/180.;
        return .055*(270.*std::abs(std::cos(R))+260.*std::abs(std::sin(R)));
    };
    assert(Site(Relief(15.),false,true,false) && !Site(Relief(30.),false,true,false));
    const double Yaw=std::numbers::pi/12.;
    const FBox2 Camp{325,0,135,130,std::cos(Yaw),std::sin(Yaw)};
    assert(!Intersect(Camp,{122,149,58,58,std::cos(Yaw),std::sin(Yaw)}));
    assert(!Intersect(Camp,{137,-170,14,14,std::cos(Yaw*3.),std::sin(Yaw*3.)}));
    std::printf("PASS central plane 15 deg %.2f cm, 30 deg %.2f cm, hearth and lamp clear\n",Relief(15.),Relief(30.));
    assert(Site(60,true,false,false) && !Site(60.1,true,false,false));
    assert(!Site(19.5,false,true,false) && !Site(5.1,false,false,true));
    assert(!Site(std::numeric_limits<double>::quiet_NaN(),true,false,false));
    assert(Pier(15,235,false) && !Pier(14,235,false) && !Pier(15,236,false));
    assert(TrialBayHeight(100.,103.) && !TrialBayHeight(100.,103.01));
    assert(TrialBayHeight(257.,100.) && !TrialBayHeight(257.01,100.));
    for (int Delta=-50;Delta<=1600;++Delta) for (int Depth=0;Depth<=60;++Depth)
    {
        const double Z=500.+Delta/10.;
        if (TrialBayHeight(Z,500.)) assert(Pier(Z-482.,Z-482.+Depth,false));
    }
    std::puts("PASS candidate deck heights against the loaded pier rule for all integral relief levels");
    assert(Pier(90,148,true) && !Pier(89,148,true) && !Pier(90,149,true));
    assert(TentInterior(0,0,188) && !TentInterior(0,130,1));
    // Top sphere centre for a 43 cm radius, 99 cm half-height capsule at +112 cm, including worst 19 cm ground relief.
    const double Head=TentRidge-(112+99-43+19);
    const double Margin=Head/std::sqrt(1.+TentSlope*TentSlope)-43.-2.5;
    assert(Margin>1.);
    // The cloth spans twelve strips along the ridge and eight downslope.
    // Both hems and the pole ends must meet the original collision profile.
    double SagMargin=2.5;
    for (int I=0;I<=12;++I) for (int J=0;J<=8;++J)
    {
        const double X=2.*I/12.-1.,T=J/8.;
        const double Drop=(1.-X*X)*3.5*std::sin(std::numbers::pi*T);
        if (!I || I==12 || !J || J==8) assert(std::abs(Drop)<.001);
        SagMargin=std::min(SagMargin,2.5-Drop/std::sqrt(1.+TentSlope*TentSlope));
    }
    assert(SagMargin>.35);
    std::printf("PASS pitched cloth inside collision plane thickness by %.2f cm or more\n",SagMargin);
    std::printf("PASS bearing masks 256, rotations 24, length boundaries 96, pier/site limits, tent head margin %.2f cm\n",Margin);
}
