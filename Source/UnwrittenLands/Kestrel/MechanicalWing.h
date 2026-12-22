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
struct VisualLoad { double PressurePa=0,LoadFactor=0,Gust=0,Seconds=0,FlapRadians=0; };
struct WingPose {
    bool Valid=false; double Openness=0, Span=0, RootChord=0, Lift=0,Tension=0,Flutter=0,Seconds=0,FlapRadians=0;
    std::array<std::array<Vec,4>,2> Leading{},Trailing{};
    std::array<std::array<Bone,3>,2> Spars{};
};
inline Vec Unit(Vec V){const double L=V.Length();return L>1.e-8?V*(1./L):Vec{0,0,1};}
inline Vec Mix(Vec A,Vec B,double T){return A+(B-A)*T;}
inline WingPose Pose(const Rig& R,double Open,VisualLoad Load={}){
    if(!ValidRig(R)||!std::isfinite(Open)||Open<0||Open>1||!std::isfinite(Load.PressurePa)||Load.PressurePa<0||
        !std::isfinite(Load.LoadFactor)||Load.LoadFactor<0||!std::isfinite(Load.Gust)||Load.Gust<0||!std::isfinite(Load.Seconds)||Load.Seconds<0||!std::isfinite(Load.FlapRadians)||std::abs(Load.FlapRadians)>Pi/3)return {};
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
            const double Flex=P.Openness*P.Openness*std::clamp(Load.LoadFactor*.018+Load.Gust*.009,0.,.085)*(I+1)/3.;
            const double Tremor=P.Flutter*.012*std::sin(P.Seconds*8.+I*1.3+S*.7);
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
    const double Ripple=P.Flutter*P.RootChord*.020*std::sin(P.Seconds*9.-Span*2.8+S*.8)*std::sin(Pi*T)*std::sin(Pi*Chord);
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
inline MeshSet Harness(const WingPose& P){
    MeshSet M{};if(!P.Valid)return M;
    auto& Leather=At(M,Surface::Leather);auto& Wood=At(M,Surface::Timber);auto& Iron=At(M,Surface::Iron);auto& Brass=At(M,Surface::Brass);auto& Cloth=At(M,Surface::CanvasDark);
    // Backpack chassis lies behind the character capsule, shoulder/webbing and
    // belt wrap around body; no collision on presentation-only equipment.
    Box(Leather,{-25,0,18},{6,23,39});Box(Cloth,{-34,0,11},{7,21,28});
    for(double Side:{-1.,1.}){
        Tube(Wood,{-32,Side*19.,-22},{-32,Side*19.,56},2.2,8);
        Tube(Iron,{-34,Side*19.,49},{-25,Side*15.,60},2.3,8);
        Box(Leather,{-6,Side*19.,48},{19,3.1,4.0});Box(Leather,{13,Side*19.,20},{3,3.1,27});
        Box(Leather,{-3,Side*23.,-13},{22,3.1,4});Box(Brass,{16,Side*19.,14},{3.4,5.4,4.8});
        Box(Brass,{-35,Side*19.,25},{3.0,4.8,4.8});
        Tube(Iron,{-26,Side*16.,54},{-20,Side*10.,60+P.Lift},2.4,10);
        Tube(Brass,{-26,Side*16.,54},{-23,Side*13.,57+P.Lift*.46},3.2,12);
    }
    Tube(Iron,{-32,-21,52},{-32,21,52},2.6,10);Tube(Iron,{-32,-21,-18},{-32,21,-18},2.6,10);
    Box(Brass,{-20,0,60+P.Lift},{8,13,5});Box(Leather,{12,0,-13},{4,22,4});Box(Brass,{17,0,-13},{3,6,5});
    return M;
}
}
