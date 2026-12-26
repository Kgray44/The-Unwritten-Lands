#pragma once
// Rosewater is a separately authored seeded catchment. All lengths are metres.
// Geometric stages and head are design inputs, NOT a solved discharge/current.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <array>
#include <limits>
namespace WildwoodStudio::Rosewater
{
struct Point{double X=0.,Y=0.,Z=0.;};
enum class WetKind:unsigned char {Dry,Lake,Inlet,Cascade,Outlet,Sea};
struct Layout
{
    std::uint64_t Seed=0;double E=0.,Sea=0.,Stage=0.,Relief=0.,LakeX=0.,RX=0.,RY=0.,IX=0.,IY=0.,IRX=0.,IRY=0.;unsigned Quarter=0;
    Point Approach{},Grove{},Bank{},Meadow{},Ridge{},IslandCrown{},IslandLanding{},LakeCenter{},InletHead{},FallsTop{},FallsFoot{},OutletSill{};
    bool Valid=false,WideMeadow=false; // alternate physical landform, default unchanged
    // Cardinal rotation preserves exact square terrain boundary and grid.
    Point World(double X,double Y,double Z=0.)const
    {switch(Quarter){case 1:return {-Y,X,Z};case 2:return {-X,-Y,Z};case 3:return {Y,-X,Z};default:return {X,Y,Z};}}
    Point Local(double X,double Y)const
    {switch(Quarter){case 1:return {Y,-X,0.};case 2:return {-X,-Y,0.};case 3:return {-Y,X,0.};default:return {X,Y,0.};}}
};
inline std::uint64_t Mix(std::uint64_t X){X^=X>>30;X*=UINT64_C(0xbf58476d1ce4e5b9);X^=X>>27;X*=UINT64_C(0x94d049bb133111eb);return X^(X>>31);}
inline double Unit(std::uint64_t X){return double(Mix(X)>>11)/9007199254740992.;}
inline double Clamp(double X){return std::clamp(X,0.,1.);}
inline double Smooth(double A,double B,double X){const double T=Clamp((X-A)/(B-A));return T*T*(3.-2.*T);}
inline double MixValue(double A,double B,double T){return A+(B-A)*T;}
inline double Noise(std::uint64_t Seed,double X,double Y,double Scale,std::uint64_t Salt)
{
    X/=Scale;Y/=Scale;const auto I=std::int64_t(std::floor(X)),J=std::int64_t(std::floor(Y));
    const auto H=[&](std::int64_t A,std::int64_t B){return Unit(Seed^Mix(std::uint64_t(A)+Salt)^Mix(std::uint64_t(B)+Salt*3));};
    const double U=Smooth(0.,1.,X-double(I)),V=Smooth(0.,1.,Y-double(J));
    return 2.*MixValue(MixValue(H(I,J),H(I+1,J),U),MixValue(H(I,J+1),H(I+1,J+1),U),V)-1.;
}
inline double CenterX(const Layout& L,double Y)
{
    // Valley thalweg, bends join the lake along its central open water,
    // keeping the side island independent of the actual drainage corridor.
    const double Bend=L.LakeX+L.E*(.026*std::sin(Y/L.E*8.2+Unit(L.Seed^73)*2.)+.012*Noise(L.Seed,0.,Y,L.E*.42,701))*Smooth(.13*L.E,.45*L.E,std::abs(Y));
    // A real narrow bedrock chute remains straight across its steep reach.
    // Anchor to the four-metre coarse source lattice only there, smoothly
    // raccording the wider upstream/downstream channel.
    const double Chute=4.*std::round((L.LakeX+.025*L.E*std::sin(3.4+Unit(L.Seed^73)*2.))/4.);
    const double Weight=Smooth(.34*L.E,.38*L.E,Y)*(1.-Smooth(.45*L.E,.49*L.E,Y));
    return MixValue(Bend,Chute,Weight);
}
inline double InletStage(const Layout& L,double Y)
{
    // Connected true stage geometry; 10m steep supported chute within
    // a narrow transition, not a vertical broad sheet spanning the basin.
    return L.Stage+1.4*Smooth(.25*L.E,.36*L.E,Y)+10.*Smooth(.40*L.E,.43*L.E,Y)+2.*Smooth(.44*L.E,.77*L.E,Y);
}
inline double OutletStage(const Layout& L,double Y)
{return L.Stage-(L.Stage-L.Sea)*Smooth(.24*L.E,.96*L.E,-Y);}
inline double LakeRadius(const Layout& L,double X,double Y)
{
    const double u=(X-L.LakeX)/L.RX,v=Y/L.RY;
    // Bounded actual shoreline warping, absent at the central bathymetry.
    const double r=std::hypot(u,v);
    return std::max(0.,r+.035*Noise(L.Seed,X,Y,18.,711)*Smooth(.48,.9,r));
}
inline double IslandRadius(const Layout& L,double X,double Y)
{
    const double r=std::hypot((X-L.IX)/L.IRX,(Y-L.IY)/L.IRY);
    return std::max(0.,r+.045*Noise(L.Seed,X,Y,9.,713)*Smooth(.48,.9,r));
}
inline double ChannelHalfWidth(const Layout& L,double Y)
{return Y>0.?2.8-1.0*Smooth(.37*L.E,.40*L.E,Y)* (1.-Smooth(.43*L.E,.47*L.E,Y)):2.8;}
inline double ChannelDepth(const Layout& L,double Y)
{return Y>0.?1.05-.38*Smooth(.37*L.E,.40*L.E,Y)*(1.-Smooth(.43*L.E,.47*L.E,Y)):.50+.45*Smooth(.28*L.E,.40*L.E,-Y);}
inline Layout MakeLayout(std::uint64_t Seed,double HalfExtent,double Sea,double Relief,bool WideMeadow=false)
{
    Layout L;L.Seed=Seed;L.E=HalfExtent;L.Sea=Sea;L.Relief=Relief;L.WideMeadow=WideMeadow;
    if(!std::isfinite(HalfExtent+Sea+Relief)||HalfExtent<192.||HalfExtent>512.||Relief<20.||Relief>180.)return L;
    L.Quarter=unsigned(Mix(Seed^0x721a82ull)&3ull);L.Stage=Sea+22.+5.*Unit(Seed^41);
    L.LakeX=HalfExtent*(.04*(2.*Unit(Seed^43)-1.));
    L.RX=HalfExtent*(.30+.025*Unit(Seed^47));L.RY=HalfExtent*(.225+.015*Unit(Seed^53));
    L.IX=L.LakeX+L.RX*(.35+.055*Unit(Seed^59));L.IY=L.RY*(.12+.15*Unit(Seed^61));
    L.IRX=HalfExtent*(.047+.008*Unit(Seed^67));L.IRY=HalfExtent*(.040+.006*Unit(Seed^71));
    const double x=L.LakeX-L.RX,y=-.10*L.RY;
    L.Approach=L.World(x-25.,y,L.Stage+2.8);L.Grove=L.World(x-12.,y,L.Stage+1.8);L.Bank=L.World(x-3.5,y,L.Stage+.55);
    L.Meadow=L.World(L.LakeX+L.RX+L.E*.075,-L.RY*.45,L.Stage+8.);L.Ridge=L.World(L.LakeX+L.RX+L.E*.24,-L.RY*.30,L.Stage+27.);
    if(WideMeadow){
        // A physically wider gently graded east bench, not a terrain decal.
        // The old shoreline bench and all water landmarks remain authoritative.
        L.Meadow=L.World(L.LakeX+L.RX*1.80,-L.RY*.05,L.Stage+9.);
        L.Ridge=L.World(L.LakeX+L.RX+L.E*.24,L.RY*.95+L.E*.20,L.Stage+27.);
    }
    L.LakeCenter=L.World(L.LakeX,0.,L.Stage);L.IslandCrown=L.World(L.IX,L.IY,L.Stage+3.1);L.IslandLanding=L.World(L.IX-L.IRX*.82,L.IY,L.Stage+.45);
    L.InletHead=L.World(CenterX(L,.745*L.E),.745*L.E,InletStage(L,.745*L.E));
    L.FallsTop=L.World(CenterX(L,.43*L.E),.43*L.E,InletStage(L,.43*L.E));L.FallsFoot=L.World(CenterX(L,.40*L.E),.40*L.E,InletStage(L,.40*L.E));
    L.OutletSill=L.World(CenterX(L,-.25*L.E),-.25*L.E,OutletStage(L,-.25*L.E));L.Valid=true;return L;
}
// Candidate broad meadow shape in local catchment coordinates. Every
// support weight is C1 continuous and vanishes outside a wholly dry
// shoulder, upstream of the existing coastal falloff and away from
// lake support, the island, inlet/outlet channels and actual shores.
// A broad radial shoulder follows the actual inland catchment, not a
// Cartesian platform across a cliff. Its geological transition is wider than
// the grass habitat; the latter is never used to weaken physical seat tests.
inline double WideMeadowTerrainWeight(const Layout& L,double X,double Y){
    if(!L.Valid||!L.WideMeadow)return 0.;
    const double R=LakeRadius(L,X,Y);
    const double Inland=Smooth(1.22,1.52,R)*(1.-Smooth(2.22,2.69,R));
    const double East=Smooth(.13,.31,(X-L.LakeX)/L.E);
    const double Along=1.-Smooth(.30,.50,std::abs(Y+.05*L.RY)/L.E);
    const double Coast=1.-Smooth(.68,.79,std::max(std::abs(X),std::abs(Y))/L.E);
    const double Channel=Smooth(ChannelHalfWidth(L,Y)+10.,ChannelHalfWidth(L,Y)+18.,std::abs(X-CenterX(L,Y)));
    return Inland*East*Along*Coast*Channel;
}
inline double WideMeadowWeight(const Layout& L,double X,double Y){
    if(!L.Valid||!L.WideMeadow)return 0.;
    const double R=LakeRadius(L,X,Y);
    // Deliberate open shoulder interior, before the coastal and radial
    // escarpment transitions. Real grade/water/clearance still qualify it.
    return Smooth(1.52,1.64,R)*(1.-Smooth(2.05,2.18,R))*
        Smooth(.20,.32,(X-L.LakeX)/L.E)*(1.-Smooth(.23,.34,std::abs(Y+.05*L.RY)/L.E))*
        (1.-Smooth(.60,.66,std::max(std::abs(X),std::abs(Y))/L.E));
}
inline double WideMeadowGradeHeight(const Layout& L,double X,double Y){
    const double ShoulderR=1.80,ShoreM=std::min(L.RX,L.RY);
    const double Height=L.Stage+.13*(ShoulderR-1.)*ShoreM+std::min(44.,L.Relief*.52)*Smooth(1.10,2.55,ShoulderR);
    // Positive radial grade naturally returns runoff toward the lake. Mild
    // long-wavelength relief remains, but the source r-bend follows the
    // landform rather than the arbitrary cardinal plane used previously.
    return Height+.13*ShoreM*(LakeRadius(L,X,Y)-ShoulderR)+.25*Noise(L.Seed,X,Y,48.,0x7721ull);
}
inline double BoundedMeadowDelta(double Delta){
    const double A=std::abs(Delta);
    // Exact authored shoulder for ordinary deltas, C1 saturation only near
    // the large-deformation guard. Do not leave a residual cliff everywhere.
    return A<=12.?Delta:std::copysign(12.+4.*std::tanh((A-12.)/4.),Delta);
}
struct Geometry
{
    bool Valid=false,ChannelSupport=false,LakeSupport=false;
    double Terrain=0.,WaterStage=0.,MeshStage=0.,StageDX=0.,StageDY=0.,ChannelDistance=0.,ChannelWidth=0.,WaterDistance=0.;
    WetKind Kind=WetKind::Dry;
};
inline Geometry Evaluate(const Layout& L,double WX,double WY,double MicroRelief=.42)
{
    Geometry Q;if(!L.Valid||!std::isfinite(WX+WY+MicroRelief)||std::abs(WX)>L.E||std::abs(WY)>L.E)return Q;Q.Valid=true;
    const auto P=L.Local(WX,WY);const double X=P.X,Y=P.Y,r=LakeRadius(L,X,Y),ir=IslandRadius(L,X,Y);
    const double shoreM=std::max(1.,std::min(L.RX,L.RY));
    // Physical depression slopes from the shared level; true island relief is
    // unioned into this exact terrain, not a mesh above a flat water impostor.
    const double basin=L.Stage-(7.8+2.*Unit(L.Seed^79))*(1.-r*r);
    const double hill=L.Stage+.13*(r-1.)*shoreM+std::min(44.,L.Relief*.52)*Smooth(1.10,2.55,r)+4.*Noise(L.Seed,X,Y,48.,721)*Smooth(1.08,1.50,r);
    double H=r<=1.?basin:hill;
    const double island=L.Stage+3.2*(1.-std::sqrt(.04+.96*ir*ir))/(1.-.2);
    if(r<=1.20)H=std::max(H,island);
    // Broad natural western terrace preserves a real reversible approach.
    const double BenchX=L.LakeX-L.RX-13.,BenchY=-.10*L.RY;
    const double BenchR=std::hypot((X-BenchX)/22.,(Y-BenchY)/17.);
    const double BenchHeight=L.Stage+.62+.105*std::max(0.,L.LakeX-L.RX-X);
    if(r>1.)H=MixValue(H,BenchHeight,1.-Smooth(.62,1.,BenchR));
    const auto M=L.WideMeadow?Point{L.LakeX+L.RX+L.E*.075,-L.RY*.45,0.}:L.Local(L.Meadow.X,L.Meadow.Y);
    const double MeadowR=std::hypot((X-M.X)/25.,(Y-M.Y)/32.);
    if(r>1.06)H=MixValue(H,L.Stage+8.+.04*(X-M.X),1.-Smooth(.52,1.,MeadowR));
    if(L.WideMeadow){
        // A C1 bounded alteration gives the original hill a broad shoulder,
        // with no large vertical excavation or sharp clipping discontinuity.
        const double Delta=WideMeadowGradeHeight(L,X,Y)-H;
        H+=WideMeadowTerrainWeight(L,X,Y)*BoundedMeadowDelta(Delta);
    }
    // Complete catchment opens to a lower coastal boundary, rather than an
    // infinite disconnected pond. No shoreline inferred from a shader.
    const double Outer=Smooth(.79,1.,std::max(std::abs(X),std::abs(Y))/L.E);
    H=MixValue(H,L.Sea-2.5,Outer);
    const bool Inlet=Y>=.19*L.E&&Y<=.82*L.E,Outlet=Y<=-.19*L.E;
    const double CX=CenterX(L,Y),D=std::abs(X-CX),W=ChannelHalfWidth(L,Y),Depth=ChannelDepth(L,Y);
    const double Stage=Inlet?InletStage(L,Y):OutletStage(L,Y);
    if((Inlet||Outlet)&&D<W+4.5){
        const double T=D/W;
        const double Bed=Stage-Depth+Depth*T*T;
        const double Bank=Stage+.55*std::max(0.,D-W);
        const double BaseProfile=T<=1.?Bed:Bank;
        const double Profile=Inlet?MixValue(BaseProfile,std::max(BaseProfile,Stage+.6),Smooth(.76*L.E,.82*L.E,Y)):BaseProfile;
        const double Blend=1.-Smooth(W+1.2,W+4.5,D);
        const double Carved=MixValue(H,Profile,Blend);
        if(r<=1.&&H<L.Stage)H=std::min(H,Carved);else H=Carved;
        if(D<W+1.2){Q.ChannelSupport=true;Q.ChannelDistance=D;Q.ChannelWidth=W;}
    }
    const double ShoreDistance=std::abs(r-1.)*shoreM,IslandDistance=std::abs(ir-1.)*std::min(L.IRX,L.IRY);
    Q.WaterDistance=std::min(ShoreDistance,r<1.?IslandDistance:ShoreDistance);
    if(Inlet||Outlet)Q.WaterDistance=std::min(Q.WaterDistance,std::max(0.,D-W));
    Q.WaterDistance=std::min(Q.WaterDistance,std::max(0.,L.E-std::max(std::abs(X),std::abs(Y))-3.));
    // Keep actual microtopography out of hydraulically supporting banks and
    // the island shoreline so terrain and water use precisely one surface.
    // The wider graded grass shoulder retains real low hummock relief,
    // but reduces bedrock-scale roughness only inside its own dry core.
    const double MeadowMicro=L.WideMeadow?1.-.32*WideMeadowWeight(L,X,Y):1.;
    const double Fine=std::clamp(MicroRelief,0.,.65)*Noise(L.Seed,X,Y,4.7,725)*Smooth(1.5,7.,Q.WaterDistance)*MeadowMicro;
    if(H>L.Stage+.06&&Q.WaterDistance>1.5)H+=Fine;
    Q.Terrain=H;Q.WaterStage=L.Sea;Q.MeshStage=L.Sea;
    if(r<1.18){
        Q.LakeSupport=true;
        // Dry support vertices retain the same stage without classifying land
        // as water; exact native triangle clipping handles the shoreline.
        Q.MeshStage=L.Stage;Q.WaterStage=L.Stage;
        if(H<L.Stage){Q.Kind=WetKind::Lake;Q.WaterDistance=0.;}
    }
    if(Q.ChannelSupport){
        const double CStage=std::max(L.Sea,Stage);
        if(r>1.||CStage>=Q.MeshStage){Q.MeshStage=CStage;Q.WaterStage=CStage;
          const double dy=.02,Grad=((Inlet?InletStage(L,Y+dy):OutletStage(L,Y+dy))-(Inlet?InletStage(L,Y-dy):OutletStage(L,Y-dy)))/(2.*dy);
          const auto G=L.World(0.,Grad);Q.StageDX=G.X;Q.StageDY=G.Y;
          if(H<CStage){Q.Kind=Inlet?(Y>=.40*L.E&&Y<=.43*L.E?WetKind::Cascade:WetKind::Inlet):WetKind::Outlet;Q.WaterDistance=0.;}}
    }
    if(Q.Kind==WetKind::Dry&&H<L.Sea){Q.Kind=WetKind::Sea;Q.WaterDistance=0.;}
    return Q;
}
// Candidate route only. The caller supplies its actual terrain/collision mesh
// query; do not treat landmark coordinates themselves as successful travel.
struct WalkCandidate{Point Approach{},Grove{},Bank{},WetReach{},Meadow{};bool Found=false,MeadowFound=false;};
template<class Sample> WalkCandidate FindWalk(const Layout& L,const Sample& Read)
{
    WalkCandidate W;if(!L.Valid)return W;
    const auto Dry=[](const auto& Q){return Q.Valid&&!Q.Wet&&!Q.Channel&&!Q.Pond&&Q.WaterDepthM<=.001&&Q.Slope<=.30&&Q.NormalZ>=.94;};
    const auto Line=[&](Point A,Point B){const double D=std::hypot(A.X-B.X,A.Y-B.Y);if(D<2.||D>26.)return false;const int Steps=int(std::ceil(D/.5));for(int i=0;i<=Steps;++i){const double t=double(i)/double(Steps);if(!Dry(Read(MixValue(A.X,B.X,t),MixValue(A.Y,B.Y,t))))return false;}return true;};
    for(int Offset:{0,-2,2,-4,4,-6,6}){
      const auto A=L.Local(L.Approach.X,L.Approach.Y),G=L.Local(L.Grove.X,L.Grove.Y),B=L.Local(L.Bank.X,L.Bank.Y);
      Point a=L.World(A.X,A.Y+Offset),g=L.World(G.X,G.Y+Offset),b=L.World(B.X,B.Y+Offset);
      const auto qa=Read(a.X,a.Y),qg=Read(g.X,g.Y),qb=Read(b.X,b.Y);
      if(!Dry(qa)||!Dry(qg)||!Dry(qb)||!Line(a,g)||!Line(g,b))continue;
      Point Wet{};bool Found=false;for(double d:{2.,4.,6.,8.,10.}){auto w=L.World(B.X+d,B.Y+Offset);const auto q=Read(w.X,w.Y);
        if(q.Valid&&q.Wet&&q.Pond&&q.WaterDepthM>.08){w.Z=q.WaterSurfaceM;Wet=w;Found=true;break;}}
      if(!Found)continue;a.Z=qa.HeightM;g.Z=qg.HeightM;b.Z=qb.HeightM;W={a,g,b,Wet,{},true,false};break;
    }
    const auto M=Read(L.Meadow.X,L.Meadow.Y);if(Dry(M)&&M.HeightM>L.Stage+2.){W.Meadow=L.Meadow;W.Meadow.Z=M.HeightM;W.MeadowFound=true;}
    return W;
}
}
