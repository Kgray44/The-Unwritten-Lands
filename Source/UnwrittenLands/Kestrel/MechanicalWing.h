#pragma once
#include "Aero.h"
#include <vector>
#include <limits>
namespace Kestrel::Mechanical {
// Presentation only, in centimetres. Real flight area, force and authorization
// remain in Kestrel's existing authoritative rig/movement model.
enum class Surface : std::uint8_t { Canvas, CanvasDark, Edge, Timber, Iron, Brass, Leather, Cord, Count };
constexpr std::size_t Sections=static_cast<std::size_t>(Surface::Count);
struct Vertex { Vec P,N; double U=0,V=0; Vec Tangent{}; };
struct Mesh { std::vector<Vertex> Vertices; std::vector<std::uint32_t> Indices; };
using MeshSet=std::array<Mesh,Sections>;
struct Bone { Vec A,B; };
struct VisualLoad { double PressurePa=0,LoadFactor=0,Gust=0,Seconds=0,FlapRadians=0,BankInput=0; };
struct WingPose {
    bool Valid=false; double Openness=0, Span=0, RootChord=0, Lift=0,Tension=0,Flutter=0,Seconds=0,FlapRadians=0;
    std::array<std::array<Vec,4>,2> Leading{},Trailing{};
    std::array<std::array<Bone,3>,2> Spars{};
};
inline Vec Unit(Vec V){const double L=V.Length();return L>1.e-8?V*(1./L):Vec{0,0,1};}
inline Vec Mix(Vec A,Vec B,double T){return A+(B-A)*T;}
inline WingPose Pose(const Rig& R,double Open,VisualLoad Load={}){
    if(!ValidRig(R)||!std::isfinite(Open)||Open<0||Open>1||!std::isfinite(Load.PressurePa)||Load.PressurePa<0||
        !std::isfinite(Load.LoadFactor)||Load.LoadFactor<0||!std::isfinite(Load.Gust)||Load.Gust<0||!std::isfinite(Load.Seconds)||Load.Seconds<0||!std::isfinite(Load.FlapRadians)||std::abs(Load.FlapRadians)>Pi/3||!std::isfinite(Load.BankInput)||std::abs(Load.BankInput)>1)return {};
    WingPose P;P.Valid=true;P.Openness=Smooth01(Open);P.Span=R.SpanM*100.;
    const double H=P.Span*.5,Root=std::min(16.,H*.08),SpanStep=(H-Root)/3.,L=SpanStep/std::sqrt(1.-.11*.11);
    // Piecewise linear taper. Exactly the rig's planform at full deployment.
    constexpr std::array<double,4> Taper{1.,.94,.72,.38};
    const double Weighted=Root+SpanStep*((Taper[0]+Taper[1]+Taper[1]+Taper[2]+Taper[2]+Taper[3])*.5);
    P.RootChord=R.AreaM2*10000./(2.*Weighted);P.Lift=95.*P.Openness;
    P.Tension=std::clamp(Load.PressurePa/420.+Load.LoadFactor*.12,0.,1.);
    P.Flutter=P.Openness*(.11+.89*(1.-P.Tension))*std::clamp(Load.Gust*.8+Load.PressurePa/800.,0.,1.);
    P.Seconds=std::remainder(Load.Seconds,10000.);P.FlapRadians=Load.FlapRadians*P.Openness;
    for(std::size_t S=0;S<2;++S){
        const double Side=S?1.:-1.;P.Leading[S][0]={0,Side*Root,0};
        for(std::size_t I=0;I<3;++I){
            // Accordion bearings rotate about the chord axis. Each segment keeps
            // its length; adjacent segments stack in opposite directions, then
            // align as the hinge pins close against their deployment stops.
            const double Sign=(I==1?1.:-1.);
            const double Local=Smooth01(std::clamp((Open-.13*I)/(1.-.13*I),0.,1.));
            const double Bend=Load.LoadFactor*.024+Load.Gust*.012;
            const double Flex=P.Openness*P.Openness*std::clamp(Bend*(1.+Side*Load.BankInput*.18),0.,.12)*(I+1)/3.;
            const double Tremor=P.Flutter*.022*std::sin(P.Seconds*7.2+I*1.3+S*.7);
            const double Angle=Sign*(1.-Local)*1.53+(Flex+Tremor)*Local;
            const double Sweep=-.11*P.Openness;
            const double Along=std::sqrt(1.-Sweep*Sweep)*L;
            const Vec End=P.Leading[S][I]+Vec{Sweep*L,Side*Along*std::cos(Angle),Along*std::sin(Angle)};
            P.Spars[S][I]={P.Leading[S][I],End};P.Leading[S][I+1]=End;
        }
        for(std::size_t I=0;I<4;++I){
            // A short chord-axis pivot gathers the cloth while folded. The visible
            // hinged rib rotates down and aft; the cloth unfurls, not a scaled wing.
            const double Chord=P.RootChord*Taper[I];
            const double RibPhase=Smooth01(std::clamp((Open-.15*std::min(I,std::size_t(2)))/(1.-.15*std::min(I,std::size_t(2))),0.,1.));
            const double RibAngle=.09+RibPhase*(Pi*.5-.09);
            P.Trailing[S][I]=P.Leading[S][I]+Vec{-Chord*std::sin(RibAngle),0,Chord*std::cos(RibAngle)*.35*(I%2?1.:-1.)};
        }
    }
    return P;
}
inline void Triangle(Mesh& M,Vec A,Vec B,Vec C,bool Reverse=false){
    if(Reverse)std::swap(B,C);const Vec N=Unit((B-A).Cross(C-A));
    const auto O=static_cast<std::uint32_t>(M.Vertices.size());
    M.Vertices.push_back({A,N,0,0});M.Vertices.push_back({B,N,1,0});M.Vertices.push_back({C,N,0,1});
    M.Indices.insert(M.Indices.end(),{O,O+1,O+2});
}
inline void Quad(Mesh& M,Vec A,Vec B,Vec C,Vec D,bool Both=false){
    Triangle(M,A,B,C);Triangle(M,A,C,D);if(Both){Triangle(M,A,B,C,true);Triangle(M,A,C,D,true);}
}
inline void Tube(Mesh& M,Vec A,Vec B,double Radius,int Sides=8){
    const Vec Axis=Unit(B-A);const Vec Ref=std::abs(Axis.z)>.9?Vec{0,1,0}:Vec{0,0,1};
    const Vec U=Unit(Axis.Cross(Ref)),V=Unit(Axis.Cross(U));
    for(int I=0;I<Sides;++I){const double T=2.*Pi*I/Sides,Q=2.*Pi*(I+1)/Sides;
        const Vec N=U*std::cos(T)+V*std::sin(T),N2=U*std::cos(Q)+V*std::sin(Q);
        const Vec X=A+N*Radius,Y=A+N2*Radius,Z=B+N2*Radius,W=B+N*Radius;
        const auto O=static_cast<std::uint32_t>(M.Vertices.size());
        M.Vertices.insert(M.Vertices.end(),{{X,N,0,0},{Y,N2,1,0},{Z,N2,1,1},{W,N,0,1}});
        M.Indices.insert(M.Indices.end(),{O,O+1,O+2,O,O+2,O+3});Triangle(M,A,Y,X);Triangle(M,B,W,Z);
    }
}
inline void Box(Mesh& M,Vec Center,Vec Half){
    std::array<Vec,8> V{};for(unsigned I=0;I<8;++I)V[I]=Center+Vec{(I&1)?Half.x:-Half.x,(I&2)?Half.y:-Half.y,(I&4)?Half.z:-Half.z};
    for(auto F:std::array<std::array<int,4>,6>{{{{0,4,6,2}},{{1,3,7,5}},{{0,1,5,4}},{{2,6,7,3}},{{0,2,3,1}},{{4,5,7,6}}}})Quad(M,V[F[0]],V[F[1]],V[F[2]],V[F[3]]);
}
inline Mesh& At(MeshSet& M,Surface S){return M[static_cast<std::size_t>(S)];}
constexpr double FlapHinge=.70;
inline Vec RawSkin(const WingPose& P,std::size_t S,std::size_t I,double T,double Chord){
    const auto L=Mix(P.Leading[S][I],P.Leading[S][I+1],T),R=Mix(P.Trailing[S][I],P.Trailing[S][I+1],T);
    // Tension increases under aerodynamic pressure. Camber tightens, while
    // a small traveling ripple is pinned to the frame and the seam edges.
    const double Span=double(I)+T;
    const double Camber=std::sin(Pi*Chord)*P.RootChord*(.065-.034*P.Tension)*P.Openness;
    const double Ripple=P.Flutter*P.RootChord*.026*std::sin(P.Seconds*9.-Span*2.8+S*.8)*std::sin(Pi*T)*std::sin(Pi*Chord);
    return Mix(L,R,Chord)+Vec{0,0,Camber+Ripple};
}
inline Vec Skin(const WingPose& P,std::size_t S,std::size_t I,double T,double Chord){
    const auto Base=RawSkin(P,S,I,T,Chord);
    if(Chord<=FlapHinge)return Base;
    const auto Hinge=RawSkin(P,S,I,T,FlapHinge);
    const auto D=Base-Hinge;
    const double C=std::cos(P.FlapRadians),Q=std::sin(P.FlapRadians);
    // Downward positive flap angle, rigid forward skin unchanged. The aft
    // cloth and ribs rotate about the fixed spanwise hinge, not the spine.
    return Hinge+Vec{D.x*C-D.z*Q,D.y,D.x*Q+D.z*C};
}
inline Vec RearAnchor(const WingPose& P){return (Skin(P,0,0,0,1)+Skin(P,1,0,0,1))*.5;}
inline Vec SpineHinge(const WingPose& P){return (RawSkin(P,0,0,0,FlapHinge)+RawSkin(P,1,0,0,FlapHinge))*.5;}
inline Vertex CanvasVertex(const WingPose& P,std::size_t S,std::size_t I,double T,double C)
{
    constexpr double E=.001;const auto SpanDirection=Skin(P,S,I,std::min(1.,T+E),C)-Skin(P,S,I,std::max(0.,T-E),C);
    const auto ChordDirection=Skin(P,S,I,T,std::min(1.,C+E))-Skin(P,S,I,T,std::max(0.,C-E));
    constexpr std::array<double,4> Taper{1.,.94,.72,.38};const double Root=std::min(16.,P.Span*.5*.08);
    const double U=(S?1.:-1.)*(Root+(P.Span*.5-Root)*(double(I)+T)/3.)/100.;
    const double Chord=P.RootChord*(Taper[I]+(Taper[I+1]-Taper[I])*T);
    // UVs are attached to the rest cloth coordinates, not the animated world
    // position: weaving grain follows the fabric as every hinge opens.
    return {Skin(P,S,I,T,C),Unit(SpanDirection.Cross(ChordDirection)),U,C*Chord/100.,Unit(SpanDirection)*(S?1.:-1.)};
}
inline void CanvasCell(Mesh& M,const WingPose& P,std::size_t S,std::size_t I,double T,double T2,double C,double C2){
    const std::array<Vertex,4> V{CanvasVertex(P,S,I,T,C),CanvasVertex(P,S,I,T2,C),CanvasVertex(P,S,I,T2,C2),CanvasVertex(P,S,I,T,C2)};
    const auto Add=[&](int A,int B,int D,bool Back){const auto Base=static_cast<std::uint32_t>(M.Vertices.size());if(Back)std::swap(B,D);for(int J:{A,B,D}){auto W=V[J];if(Back)W.N=W.N*(-1.);M.Vertices.push_back(W);}M.Indices.insert(M.Indices.end(),{Base,Base+1,Base+2});};
    Add(0,1,2,false);Add(0,2,3,false);Add(0,1,2,true);Add(0,2,3,true);
}
inline MeshSet Wing(const WingPose& P){
    MeshSet M{};if(!P.Valid)return M;
    auto& Wood=At(M,Surface::Timber);auto& Iron=At(M,Surface::Iron);auto& Brass=At(M,Surface::Brass);auto& Cord=At(M,Surface::Cord);auto& Edge=At(M,Surface::Edge);
    // Centre keel, cloth bridge, central collar and visible hinge pins.
    Tube(Iron,P.Leading[0][0],P.Leading[1][0],3.1,12);
    // Both sail panels and the centre keel use the identical articulated rear
    // anchor. The rear crossbar physically carries both inner sail corners.
    const Vec Rear=RearAnchor(P),Hinge=SpineHinge(P);
    // The main keel stays rigid; the aft extension articulates about an actual
    // hinge. Rear left/right cloth corners attach to the moving crossbar.
    Tube(Wood,{8,0,0},Hinge,2.7,10);
    Tube(Wood,Hinge,Rear,1.8,10);
    Tube(Iron,Skin(P,0,0,0,FlapHinge),Skin(P,1,0,0,FlapHinge),2.1,10);
    Tube(Brass,Hinge+Vec{0,-5,0},Hinge+Vec{0,5,0},3.1,12);
    Tube(Iron,Skin(P,0,0,0,1),Skin(P,1,0,0,1),1.8,10);
    Box(Brass,Rear,{3.2,3.2,3.2});
    Box(Brass,{0,0,0},{9,9,4});
    // The centre bridge follows the same camber as both inner fabric edges;
    // a flat bridge would leave a visible slit where the curved sail meets it.
    for(int J=0;J<8;++J){const double C=J/8.,D=(J+1)/8.;
        Quad(At(M,Surface::Canvas),Skin(P,0,0,0,C),Skin(P,1,0,0,C),Skin(P,1,0,0,D),Skin(P,0,0,0,D),true);
    }
    for(std::size_t S=0;S<2;++S){
        for(std::size_t I=0;I<3;++I){
            const auto A=P.Leading[S][I],B=P.Leading[S][I+1];
            const auto D=Unit(B-A);const double R=std::array<double,3>{2.5,1.9,1.35}[I];
            Tube(Wood,A,B,R,10);Tube(Iron,A,A+D*8.,R+1.,10);Tube(Iron,B-D*8.,B,R+.7,10);
            // External pin, collar, pin cap and paired brass links at each hinge.
            Tube(Brass,A+Vec{-7,0,0},A+Vec{7,0,0},R+1.6,12);
            Tube(Iron,A+Vec{-9,0,0},A+Vec{-6,0,0},R+2.1,12);
            Tube(Iron,A+Vec{6,0,0},A+Vec{9,0,0},R+2.1,12);
            // Tapered cloth with visible panel seams, camber ribs and edge piping.
            for(int J=0;J<3;++J){
                double T=J/3.,T2=(J+1)/3.;
                for(int K=0;K<8;++K){const double C=K/8.,C2=(K+1)/8.;
                    auto& Cloth=At(M,(K==7||(I==2&&J==2))?Surface::CanvasDark:Surface::Canvas);
                    CanvasCell(Cloth,P,S,I,T,T2,C,C2);
                }
                const auto L=Skin(P,S,I,T,0),T1=Skin(P,S,I,T,1);
                for(int K=0;K<4;++K)Tube(I==0&&J==0?Iron:Wood,Skin(P,S,I,T,K/4.),Skin(P,S,I,T,(K+1)/4.),.60,6);
                Tube(Cord,Skin(P,S,I,T,1),Skin(P,S,I,T2,1),.48,6);
                Tube(Edge,L,Skin(P,S,I,T2,0),.7,8);Tube(Edge,T1,Skin(P,S,I,T2,1),.7,8);
                if(J==0)Tube(Edge,Skin(P,S,I,T,0),Skin(P,S,I,T,1),.9,6);
            }
            Tube(Iron,Skin(P,S,I,0,FlapHinge),Skin(P,S,I,1,FlapHinge),.85,8);
            Tube(Brass,Skin(P,S,I,0,FlapHinge),Mix(Skin(P,S,I,0,FlapHinge),Skin(P,S,I,1,FlapHinge),.07),1.6,8);
            Tube(Cord,A+Vec{0,0,-5},Skin(P,S,I,1,1)+Vec{0,0,-5},.35,6);
            Tube(Cord,B+Vec{0,0,-5},Skin(P,S,I,0,1)+Vec{0,0,-5},.35,6);
        }
        Tube(Edge,P.Leading[S][3],Skin(P,S,2,1,FlapHinge),.8,8);Tube(Edge,Skin(P,S,2,1,FlapHinge),Skin(P,S,2,1,1),.8,8);
        Tube(Brass,P.Leading[S][3]+Vec{-4,0,0},P.Leading[S][3]+Vec{4,0,0},1.9,10);
    }
    return M;
}
// Three real folding load stays: left, right and aft centre. An equal-length
// three-link Z mechanism has two hinge knees. The middle link stays parallel
// to the line between the physical pivots, while the outer links articulate
// through a continuous solution. Link lengths are derived once from the
// rig's geometric reach envelope, never from the current deployment.
struct LoadStay{Vec Base,Knee1,Knee2,Tip;double LinkLength=0.;};
inline Vec SupportCollar(const WingPose& P){return {-20,0,60+P.Lift};}
inline LoadStay FoldStay(Vec Base,Vec Tip,double L,Vec Bias){
    const Vec Delta=Tip-Base,Axis=Unit(Delta);const double D=Delta.Length();
    const double Along=(D-L)*.5;
    const Vec Normal=Unit(Bias-Axis*Bias.Dot(Axis));
    const double Height=std::sqrt(std::max(0.,L*L-Along*Along));
    const Vec K1=Base+Axis*Along+Normal*Height;
    return {Base,K1,K1+Axis*L,Tip,L};
}
inline std::array<LoadStay,3> Supports(const WingPose& P){
    std::array<LoadStay,3> S{};
    const double Root=std::min(16.,P.Span*.5*.08),Segment=(P.Span*.5-Root)/3./std::sqrt(1.-.11*.11),Reach=.52*Segment;
    // Conservative maximum over the spar's sweep and bounded load flex.
    const double OuterLength=(std::hypot(std::hypot(12.+.11*Reach,std::abs(Root-15.)+Reach),std::max(17.+Reach,112.+.18*Reach))+5.)/3.;
    for(std::size_t I=0;I<2;++I){
        const double Side=I?1.:-1.;
        S[I]=FoldStay({-32,Side*15,43},SupportCollar(P)+Skin(P,I,0,.52,0.),OuterLength,{-1,Side*.18,-.12});
    }
    const double Aft=P.RootChord*FlapHinge;
    const double RearLength=(std::hypot(std::max(12.,std::abs(12.-Aft)),std::max(145.+.065*P.RootChord,std::abs(50.-.35*Aft)))+5.)/3.;
    S[2]=FoldStay({-32,0,10},SupportCollar(P)+SpineHinge(P),RearLength,{-1,0,-.18});
    return S;
}
struct HarnessBody{
    std::array<std::array<Vec,8>,2> Shoulder{},ShoulderOut{};
    std::array<std::array<Vec,9>,2> Leg{},LegOut{};
    HarnessBody(){for(std::size_t I=0;I<2;++I){const double S=I?1.:-1.;
        // Side return paths follow the worn body rather than drawing a straight
        // segment through ribs or pelvis on the way back to the board.
        Shoulder[I]={{{-28,S*16,43},{-15,S*20,51},{1,S*22,53},{18,S*20,36},{20,S*19,10},{9,S*25,-2},{-13,S*24,-10},{-28,S*17,-16}}};
        ShoulderOut[I]={{{-1,0,0},{-.5,0,1},{0,0,1},{1,0,.25},{1,.25*S,0},{.2,S,0},{-.3,S,0},{-1,0,0}}};
        Leg[I]={{{-28,S*15,-17},{-23,S*16,-29},{-14,S*16,-42},{-2,S*16,-49},{13,S*16,-43},{20,S*16,-23},{7,S*24,-14},{-13,S*23,-15},{-28,S*17,-16}}};
        LegOut[I]={{{-1,0,0},{-1,0,-.2},{-.5,0,-1},{0,0,-1},{.7,0,-1},{1,0,0},{.4,S,0},{-.4,S,0},{-1,0,0}}};
    }}
};
struct RibbonSample{Vec Center,Side,Normal;};
// Cubic curve with bounded corner rounding and a transported surface frame.
// Width lies against the fitted body, not along a fixed global Y direction.
template<std::size_t N>inline auto RibbonSamples(const std::array<Vec,N>& Path,const std::array<Vec,N>& Out){
    constexpr std::size_t Sub=4,Count=(N-1)*Sub+1;
    std::array<RibbonSample,Count> R{};
    std::array<Vec,Count> Centers{},Guides{};
    for(std::size_t I=0;I<Count;++I){
        const std::size_t J=std::min(I/Sub,N-2);const double T=double(I-J*Sub)/Sub;
        const Vec A=Path[J],B=Path[J+1],Prev=Path[J?J-1:0],Next=Path[std::min(J+2,N-1)];
        const Vec H1=(B-Prev)*.5,H2=(Next-A)*.5;
        const double T2=T*T,T3=T2*T;
        const Vec Curve=A*(2*T3-3*T2+1)+H1*(T3-2*T2+T)+B*(-2*T3+3*T2)+H2*(T3-T2);
        const Vec Linear=Mix(A,B,T),Offset=Curve-Linear;
        Centers[I]=Linear+Offset*std::min(1.,2.5/std::max(1.e-8,Offset.Length()));
        Guides[I]=Unit(Mix(Out[J],Out[J+1],T));
    }
    for(std::size_t I=0;I<Count;++I){
        const Vec Tangent=Unit(Centers[std::min(I+1,Count-1)]-Centers[I?I-1:0]);
        Vec Side=Tangent.Cross(Guides[I]);
        if(Side.Length()<1.e-5)Side=I?R[I-1].Side-Tangent*R[I-1].Side.Dot(Tangent):Tangent.Cross(std::abs(Tangent.z)<.9?Vec{0,0,1}:Vec{0,1,0});
        if(Side.Length()<1.e-5)Side=Tangent.Cross(std::abs(Tangent.z)<.9?Vec{0,0,1}:Vec{0,1,0});
        Side=Unit(Side);if(I&&Side.Dot(R[I-1].Side)<0)Side=Side*(-1.);
        R[I]={Centers[I],Side,Unit(Side.Cross(Tangent))};
    }
    return R;
}
template<std::size_t N>inline void Webbing(Mesh& M,const std::array<Vec,N>& Path,const std::array<Vec,N>& Out,double Width){
    const auto Samples=RibbonSamples(Path,Out);
    const auto Corners=[&](const RibbonSample& S){const Vec W=S.Side*(Width*.5),H=S.Normal*.16;
        return std::array<Vec,4>{S.Center-W+H,S.Center+W+H,S.Center+W-H,S.Center-W-H};};
    for(std::size_t I=0;I+1<Samples.size();++I){
        const auto A=Corners(Samples[I]),B=Corners(Samples[I+1]);
        for(std::size_t J=0;J<4;++J)Quad(M,A[J],B[J],B[(J+1)%4],A[(J+1)%4],true);
    }
}
inline MeshSet Harness(const WingPose& P,const HarnessBody& Fit={}){
    MeshSet M{};if(!P.Valid)return M;
    auto& Leather=At(M,Surface::Leather);auto& Wood=At(M,Surface::Timber);auto& Iron=At(M,Surface::Iron);auto& Brass=At(M,Surface::Brass);
    // A slim segmented wooden backboard and webbing, never a rigid chest cage.
    for(double Y:{-12.,0.,12.})Box(Wood,{-29,Y,12},{3.,5.8,34.});
    Box(Wood,{-33,0,38},{2.5,19,4});Box(Wood,{-33,0,-15},{2.5,19,4});
    for(std::size_t I=0;I<2;++I){
        Webbing(Leather,Fit.Shoulder[I],Fit.ShoulderOut[I],5.4);Webbing(Leather,Fit.Leg[I],Fit.LegOut[I],4.8);
        Box(Brass,Fit.Shoulder[I][4],{1.3,3.4,2.6});Box(Brass,Fit.Leg[I][5],{1.3,3.,2.1});
    }
    for(const auto& S:Supports(P)){
        // Fixed wooden links with actual brass/iron pivot hardware. No nested
        // piston geometry; each hinge is the endpoint of both adjacent links.
        Tube(Wood,S.Base,S.Knee1,2.7,10);
        Tube(Iron,S.Knee1,S.Knee2,2.05,10);
        Tube(Wood,S.Knee2,S.Tip,2.5,10);
        const Vec Pin=Unit((S.Knee1-S.Base).Cross(S.Knee2-S.Knee1));
        Tube(Iron,S.Base-Pin*4.,S.Base+Pin*4.,3.2,12);
        Tube(Brass,S.Knee1-Pin*4.,S.Knee1+Pin*4.,3.8,12);
        Tube(Brass,S.Knee2-Pin*4.,S.Knee2+Pin*4.,3.8,12);
        Tube(Iron,S.Tip-Pin*3.2,S.Tip+Pin*3.2,2.9,12);
        for(const Vec K:{S.Knee1,S.Knee2}){
            Tube(Iron,K-Pin*4.7,K-Pin*3.6,2.0,10);
            Tube(Iron,K+Pin*3.6,K+Pin*4.7,2.0,10);
        }
    }
    // Wing's nose collar is a joint on the wing, not a fourth backpack stay.
    Box(Brass,SupportCollar(P),{5,7,3.4});
    return M;
}
}
