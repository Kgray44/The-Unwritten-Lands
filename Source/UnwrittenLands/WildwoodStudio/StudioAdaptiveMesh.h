#pragma once
// Exact shared physical mesh for Studio only. One world-space eighth-metre
// lattice; adapt each one-metre cell to 1, .5 or .25m subcells, stitch every
// higher-resolution neighbor edge, and query the very same emitted faces.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <unordered_map>
#include <utility>
#include <vector>

namespace WildwoodStudio {
struct AdaptiveIntent { int Priority=-1,FinePriority=-1; };
struct AdaptivePlan {
    int Width=0;
    std::size_t Budget=0,Triangles=0;
    std::array<std::size_t,3> Levels{};
    std::vector<std::uint8_t> Cell;
    bool Valid() const {return Width>0&&Width<=512&&Cell.size()==std::size_t(Width)*std::size_t(Width)&&Triangles>0&&Triangles<=Budget&&std::all_of(Cell.begin(),Cell.end(),[](std::uint8_t L){return L<=2;});}
};
inline int AdaptiveNeighborQ(const AdaptivePlan& P,int X,int Y,int OwnQ)
{
    if(X<0||Y<0||X>=P.Width||Y>=P.Width)return OwnQ;
    return 1<<P.Cell[std::size_t(Y)*std::size_t(P.Width)+std::size_t(X)];
}
inline std::array<int,4> AdaptiveSegments(const AdaptivePlan& P,int X,int Y,int I,int J,int Q)
{
    // Perimeter order is clockwise: left, top, right, bottom.
    const auto ratio=[&](int NX,int NY){return std::max(1,AdaptiveNeighborQ(P,NX,NY,Q)/Q);};
    return {I==0?ratio(X-1,Y):1,J==Q-1?ratio(X,Y+1):1,I==Q-1?ratio(X+1,Y):1,J==0?ratio(X,Y-1):1};
}
inline std::size_t AdaptiveCost(const AdaptivePlan& P,int X,int Y)
{
    if(X<0||Y<0||X>=P.Width||Y>=P.Width)return 0;
    const int Q=1<<P.Cell[std::size_t(Y)*std::size_t(P.Width)+std::size_t(X)];
    std::size_t N=0;
    for(int J=0;J<Q;++J)for(int I=0;I<Q;++I){
        const auto S=AdaptiveSegments(P,X,Y,I,J,Q);
        const int Sum=S[0]+S[1]+S[2]+S[3];
        N+=std::size_t(Sum==4?2:Sum);
    }
    return N;
}
inline AdaptivePlan MakeAdaptivePlan(int Width,const std::vector<AdaptiveIntent>& Intent,std::size_t Budget)
{
    AdaptivePlan P;
    if(Width<1||Width>512||Intent.size()!=std::size_t(Width)*std::size_t(Width))return P;
    const std::size_t Base=Intent.size()*2;
    if(Budget<Base||Budget>2'300'000)return P;
    P.Width=Width;P.Budget=Budget;P.Triangles=Base;P.Cell.assign(Intent.size(),0);
    std::vector<std::size_t> Order(Intent.size());std::iota(Order.begin(),Order.end(),std::size_t(0));
    const auto Try=[&](std::size_t K,std::uint8_t RequestedLevel,std::size_t Limit){
        const int X=int(K%std::size_t(Width)),Y=int(K/std::size_t(Width));
        const auto Around=[&](){return AdaptiveCost(P,X,Y)+AdaptiveCost(P,X-1,Y)+AdaptiveCost(P,X+1,Y)+AdaptiveCost(P,X,Y-1)+AdaptiveCost(P,X,Y+1);};
        const std::size_t Old=Around();const auto Former=P.Cell[K];P.Cell[K]=RequestedLevel;
        const std::size_t New=Around(),Next=P.Triangles-Old+New;
        if(Next>Limit){P.Cell[K]=Former;return false;}
        P.Triangles=Next;return true;
    };
    std::sort(Order.begin(),Order.end(),[&](std::size_t A,std::size_t B){
        return Intent[A].Priority!=Intent[B].Priority?Intent[A].Priority>Intent[B].Priority:A<B;});
    // Reserve 20% of the extra triangle budget for genuine quarter-metre
    // pockets; return any unused budget to half-metre ground.
    const std::size_t HalfLimit=Budget-(Budget-Base)/5;
    for(auto K:Order)if(Intent[K].Priority>=0)Try(K,1,HalfLimit);
    std::sort(Order.begin(),Order.end(),[&](std::size_t A,std::size_t B){
        return Intent[A].FinePriority!=Intent[B].FinePriority?Intent[A].FinePriority>Intent[B].FinePriority:A<B;});
    for(auto K:Order)if(P.Cell[K]==1&&Intent[K].FinePriority>=0)Try(K,2,Budget);
    std::sort(Order.begin(),Order.end(),[&](std::size_t A,std::size_t B){
        return Intent[A].Priority!=Intent[B].Priority?Intent[A].Priority>Intent[B].Priority:A<B;});
    for(auto K:Order)if(P.Cell[K]==0&&Intent[K].Priority>=0)Try(K,1,Budget);
    std::size_t Actual=0;
    for(int Y=0;Y<Width;++Y)for(int X=0;X<Width;++X){
        ++P.Levels[P.Cell[std::size_t(Y)*std::size_t(Width)+std::size_t(X)]];Actual+=AdaptiveCost(P,X,Y);
    }
    return Actual==P.Triangles&&P.Valid()?P:AdaptivePlan{};
}
struct AdaptiveVertex {
    int X8=0,Y8=0;
    float HeightM=0,WaterM=0,DrainageM=0;
    float NX=0,NY=0,NZ=1;
    float Moisture=0,Canopy=0,Fern=0,Rock=0,Exposure=0;
    bool Channel=false;
};
struct AdaptiveHabitat {float Moisture=0,Canopy=0,Fern=0,Rock=0,Exposure=0;};
struct AdaptiveQuery {
    bool Valid=false,Channel=false,Wet=false;
    double HeightM=0,WaterM=0,DepthM=0,NX=0,NY=0,NZ=1;
    double Moisture=0,Canopy=0,Fern=0,Rock=0,Exposure=0,DrainageM=0;
    std::size_t Face=0;
};
class AdaptiveMesh {
    int Width=0;double Extent=0;bool DryReliefApplied=false,SignedForestReliefApplied=false,ComposedMesoApplied=false;
    std::vector<AdaptiveVertex> V;
    std::vector<std::uint32_t> I;
    std::vector<std::size_t> Start;
    struct Vec {double X=0,Y=0,Z=0;};
public:
    int Cells()const{return Width;}
    double HalfExtent()const{return Extent;}
    double X(const AdaptiveVertex& A)const{return double(A.X8)/8.-Extent;}
    double Y(const AdaptiveVertex& A)const{return double(A.Y8)/8.-Extent;}
    const std::vector<AdaptiveVertex>& Vertices()const{return V;}
    // The generated triangle positions, heights, water, and normals are
    // immutable after Build for standard terrain. A distinct physical revision
    // may apply a one-time explicitly dry relief before material classification.
    // Only interpolated material/habitat fields may
    // be classified against the final mesh's normals.
    template<class Fn> bool ClassifyHabitat(Fn Classify){
        if(V.empty())return false;
        std::vector<AdaptiveHabitat> Fields;Fields.reserve(V.size());
        const auto Valid=[](float X){return std::isfinite(X)&&X>=0.f&&X<=1.f;};
        for(const auto& A:V){
            AdaptiveHabitat H;if(!Classify(A,H)||!Valid(H.Moisture)||!Valid(H.Canopy)||!Valid(H.Fern)||!Valid(H.Rock)||!Valid(H.Exposure))return false;
            Fields.push_back(H);
        }
        for(std::size_t K=0;K<V.size();++K){auto& A=V[K];const auto& H=Fields[K];
            A.Moisture=H.Moisture;A.Canopy=H.Canopy;A.Fern=H.Fern;A.Rock=H.Rock;A.Exposure=H.Exposure;
        }
        return true;
    }
    template<class Fn> bool ApplyDryRockRelief(Fn Relief,bool SignedForest=false,bool ComposedMeso=false)
    {
        if((ComposedMeso?(SignedForest||!DryReliefApplied||!SignedForestReliefApplied||ComposedMesoApplied):(SignedForest?(!DryReliefApplied||SignedForestReliefApplied):DryReliefApplied))||V.empty()||I.empty()||I.size()%3!=0)return false;
        std::vector<unsigned char> Protected(V.size(),0);
        // Protect each vertex in every face that touches unsafe water proximity
        // or coarse drainage. All changed faces have all three vertices dry
        // above the exact existing interpolated stage by a large margin.
        for(std::size_t K=0;K<I.size();K+=3){
            bool Unsafe=false;
            for(unsigned J=0;J<3;++J){const auto& A=V[I[K+J]];
                Unsafe=Unsafe||A.Channel||double(A.HeightM)-A.WaterM<2.5||A.DrainageM<10.f;}
            if(Unsafe)for(unsigned J=0;J<3;++J)Protected[I[K+J]]=1;
        }
        // Prepare all displacement before mutation. Retain every vertex, index
        // and water value exactly. Recompute actual normals from changed faces.
        std::vector<float> Raised(V.size());
        for(std::size_t K=0;K<V.size();++K){
            const double Delta=Protected[K]?0.:Relief(V[K]);
            if(!std::isfinite(Delta)||Delta<(SignedForest?-.24002:0.)||Delta>(ComposedMeso?.04002:SignedForest?.42002:.24))return false;
            Raised[K]=float(double(V[K].HeightM)+Delta);
            if(double(Raised[K])-V[K].HeightM>(ComposedMeso?.04002:SignedForest?.42002:.24001)||(SignedForest&&double(Raised[K])-V[K].HeightM<-.24002))return false;
        }
        for(std::size_t K=0;K<V.size();++K)V[K].HeightM=Raised[K];
        std::vector<Vec> Norm(V.size());
        for(std::size_t K=0;K<I.size();K+=3){
            const auto& A=V[I[K]];const auto& B=V[I[K+1]];const auto& C=V[I[K+2]];
            const Vec U{X(C)-X(A),Y(C)-Y(A),double(C.HeightM)-A.HeightM};
            const Vec W{X(B)-X(A),Y(B)-Y(A),double(B.HeightM)-A.HeightM};
            const Vec N{U.Y*W.Z-U.Z*W.Y,U.Z*W.X-U.X*W.Z,U.X*W.Y-U.Y*W.X};
            if(!(N.Z>0))return false;
            for(unsigned J=0;J<3;++J){auto& Q=Norm[I[K+J]];Q.X+=N.X;Q.Y+=N.Y;Q.Z+=N.Z;}
        }
        for(std::size_t K=0;K<V.size();++K){const auto N=Norm[K];const double L=std::sqrt(N.X*N.X+N.Y*N.Y+N.Z*N.Z);
            if(!(L>0))return false;V[K].NX=float(N.X/L);V[K].NY=float(N.Y/L);V[K].NZ=float(N.Z/L);}
        if(ComposedMeso)ComposedMesoApplied=true;else if(SignedForest)SignedForestReliefApplied=true;else DryReliefApplied=true;return true;
    }
    // Morph only existing dry physical terrain vertices. Every face that
    // touches actual wet clipping support retains all three original heights.
    // Water stage, index topology and wet source vertices cannot change.
    template<class Fn> bool ApplyContinuousDryValley(Fn Height)
    {
        return ApplyContinuousDryValley(Height,[](const AdaptiveVertex&){return 0.;});
    }
    template<class Fn,class DryTerminalFade> bool ApplyContinuousDryValley(Fn Height,DryTerminalFade TerminalFade)
    {
        if(V.empty()||I.empty()||I.size()%3!=0)return false;
        std::vector<unsigned char> Protected(V.size(),0);
        for(std::size_t K=0;K<I.size();K+=3){
            bool Wet=false;for(unsigned J=0;J<3;++J){const auto& A=V[I[K+J]];Wet|=A.Channel||double(A.HeightM)<=double(A.WaterM)+.025;}
            if(Wet)for(unsigned J=0;J<3;++J)Protected[I[K+J]]=1;
        }
        std::vector<float> Heights(V.size());
        for(std::size_t K=0;K<V.size();++K){
            const auto& A=V[K];const double Target=Height(A);
            if(!std::isfinite(Target))return false;
            // Preserve near-shore slope support rather than creating isolated
            // tall spikes immediately adjacent to an unchanged clipped face.
            // A caller may identify an authored terminal dry reach where
            // distance-to-former-channel alone is not a wet protection.
            // The independent immutable clipped-face mask above still wins.
            const double Terminal=TerminalFade(A);
            if(!std::isfinite(Terminal)||Terminal<0.||Terminal>1.)return false;
            const double T=std::max(std::clamp(double(A.DrainageM)/3.,0.,1.),Terminal);
            const double New=double(A.HeightM)+(Target-A.HeightM)*T*T*(3.-2.*T);
            Heights[K]=Protected[K]?A.HeightM:float(std::max(New,double(A.WaterM)+.025));
            if(!Protected[K]&&(std::abs(double(Heights[K])-A.HeightM)>96.||double(Heights[K])<=A.WaterM))return false;
        }
        for(std::size_t K=0;K<V.size();++K)V[K].HeightM=Heights[K];
        std::vector<Vec> Norm(V.size());
        for(std::size_t K=0;K<I.size();K+=3){
            const auto& A=V[I[K]];const auto& B=V[I[K+1]];const auto& C=V[I[K+2]];
            const Vec U{X(C)-X(A),Y(C)-Y(A),double(C.HeightM)-A.HeightM};
            const Vec W{X(B)-X(A),Y(B)-Y(A),double(B.HeightM)-A.HeightM};
            const Vec N{U.Y*W.Z-U.Z*W.Y,U.Z*W.X-U.X*W.Z,U.X*W.Y-U.Y*W.X};
            if(!(N.Z>0))return false;
            for(unsigned J=0;J<3;++J){auto& Q=Norm[I[K+J]];Q.X+=N.X;Q.Y+=N.Y;Q.Z+=N.Z;}
        }
        for(std::size_t K=0;K<V.size();++K){const auto N=Norm[K];const double L=std::sqrt(N.X*N.X+N.Y*N.Y+N.Z*N.Z);
            if(!(L>0))return false;V[K].NX=float(N.X/L);V[K].NY=float(N.Y/L);V[K].NZ=float(N.Z/L);}
        return true;
    }
    const std::vector<std::uint32_t>& Indices()const{return I;}
    const std::vector<std::size_t>& CellFaceOffsets()const{return Start;}
    template<class Fn> bool Build(const AdaptivePlan& Plan,Fn Sample)
    {
        if(!Plan.Valid())return false;
        AdaptiveMesh M;M.Width=Plan.Width;M.Extent=double(M.Width)*.5;
        M.I.reserve(Plan.Triangles*3);M.V.reserve(Plan.Triangles/2+std::size_t(M.Width)*8+1);
        M.Start.reserve(Plan.Cell.size()+1);
        std::unordered_map<std::uint64_t,std::uint32_t> Keys;Keys.reserve(M.V.capacity());
        constexpr auto Bad=std::numeric_limits<std::uint32_t>::max();
        const auto Vertex=[&](int X8,int Y8)->std::uint32_t{
            if(X8<0||Y8<0||X8>M.Width*8||Y8>M.Width*8)return Bad;
            const std::uint64_t Key=(std::uint64_t(std::uint32_t(X8))<<32)|std::uint32_t(Y8);
            if(auto It=Keys.find(Key);It!=Keys.end())return It->second;
            if(M.V.size()>=1'200'000)return Bad;
            AdaptiveVertex A;A.X8=X8;A.Y8=Y8;
            if(!Sample(M.X(A),M.Y(A),A)||A.X8!=X8||A.Y8!=Y8||!std::isfinite(A.HeightM)||!std::isfinite(A.WaterM)||!std::isfinite(A.DrainageM))return Bad;
            const auto K=std::uint32_t(M.V.size());M.V.push_back(A);Keys.emplace(Key,K);return K;
        };
        const auto Face=[&](std::uint32_t A,std::uint32_t B,std::uint32_t C){
            if(A==Bad||B==Bad||C==Bad||A==B||B==C||C==A)return false;
            M.I.insert(M.I.end(),{A,B,C});return true;
        };
        for(int Y=0;Y<M.Width;++Y)for(int X=0;X<M.Width;++X){
            M.Start.push_back(M.I.size());const int Q=1<<Plan.Cell[std::size_t(Y)*std::size_t(M.Width)+std::size_t(X)];
            const int Step=8/Q;
            for(int J=0;J<Q;++J)for(int K=0;K<Q;++K){
                const int X0=X*8+K*Step,Y0=Y*8+J*Step,X1=X0+Step,Y1=Y0+Step;
                const auto S=AdaptiveSegments(Plan,X,Y,K,J,Q);
                if(S[0]+S[1]+S[2]+S[3]==4){
                    const auto A=Vertex(X0,Y0),B=Vertex(X0,Y1),C=Vertex(X1,Y1),D=Vertex(X1,Y0);
                    if(!Face(A,B,C)||!Face(A,C,D))return false;
                }else{
                    // All fine boundary points are real sampled vertices;
                    // no overlapping skirts or coplanar detail overlays.
                    std::array<std::uint32_t,16> Rim{};int N=0;
                    const auto Edge=[&](int AX,int AY,int BX,int BY,int Count){
                        for(int Z=0;Z<Count;++Z){if(N>=int(Rim.size()))return false;
                            Rim[std::size_t(N++)]=Vertex(AX+(BX-AX)*Z/Count,AY+(BY-AY)*Z/Count);}
                        return true;
                    };
                    if(!Edge(X0,Y0,X0,Y1,S[0])||!Edge(X0,Y1,X1,Y1,S[1])||!Edge(X1,Y1,X1,Y0,S[2])||!Edge(X1,Y0,X0,Y0,S[3]))return false;
                    const auto Center=Vertex(X0+Step/2,Y0+Step/2);
                    for(int Z=0;Z<N;++Z)if(!Face(Center,Rim[std::size_t(Z)],Rim[std::size_t((Z+1)%N)]))return false;
                }
            }
        }
        M.Start.push_back(M.I.size());
        if(M.I.size()!=Plan.Triangles*3)return false;
        // Vertex identity map is build-only. Release it before allocating
        // normal accumulation to reduce native peak memory.
        std::unordered_map<std::uint64_t,std::uint32_t>().swap(Keys);
        // Area-weighted normals of the actual mesh, not a different analytic
        // normal field. Collision queries below use the exact individual face.
        std::vector<Vec> Norm(M.V.size());
        for(std::size_t K=0;K<M.I.size();K+=3){
            const auto& A=M.V[M.I[K]];const auto& B=M.V[M.I[K+1]];const auto& C=M.V[M.I[K+2]];
            const Vec U{M.X(C)-M.X(A),M.Y(C)-M.Y(A),double(C.HeightM)-A.HeightM};
            const Vec W{M.X(B)-M.X(A),M.Y(B)-M.Y(A),double(B.HeightM)-A.HeightM};
            const Vec N{U.Y*W.Z-U.Z*W.Y,U.Z*W.X-U.X*W.Z,U.X*W.Y-U.Y*W.X};
            if(!(N.Z>0))return false;
            for(int J=0;J<3;++J){auto& Q=Norm[M.I[K+std::size_t(J)]];Q.X+=N.X;Q.Y+=N.Y;Q.Z+=N.Z;}
        }
        for(std::size_t K=0;K<M.V.size();++K){const auto N=Norm[K];const double L=std::sqrt(N.X*N.X+N.Y*N.Y+N.Z*N.Z);
            if(!(L>0))return false;
            M.V[K].NX=float(N.X/L);M.V[K].NY=float(N.Y/L);M.V[K].NZ=float(N.Z/L);}
        *this=std::move(M);return true;
    }
    // Exact immutable 1m source cell ceiling for conservative visual-particle
    // retirement: every triangle's ground/water vertices, not sampled guesses.
    bool SurfaceCellCeiling(double MX,double MY,double& Out)const{
        if(Width<=0||!std::isfinite(MX)||!std::isfinite(MY)||std::abs(MX)>Extent||std::abs(MY)>Extent)return false;
        const int CX=std::min(Width-1,int(std::floor(MX+Extent))),CY=std::min(Width-1,int(std::floor(MY+Extent)));
        const auto Cell=std::size_t(CY)*std::size_t(Width)+std::size_t(CX);
        if(Cell+1>=Start.size()||Start[Cell]>=Start[Cell+1])return false;
        Out=-1.e30;
        for(std::size_t K=Start[Cell];K<Start[Cell+1];++K){const auto& A=V[I[K]];
            if(!std::isfinite(double(A.HeightM)+A.WaterM))return false;Out=std::max({Out,double(A.HeightM),double(A.WaterM)});}
        return std::isfinite(Out)&&Out> -1.e29;
    }
    AdaptiveQuery Query(double MX,double MY)const{
        AdaptiveQuery Q;
        if(Width<=0||!std::isfinite(MX)||!std::isfinite(MY)||std::abs(MX)>Extent||std::abs(MY)>Extent)return Q;
        const int CX=std::min(Width-1,int(std::floor(MX+Extent))),CY=std::min(Width-1,int(std::floor(MY+Extent)));
        const auto Cell=std::size_t(CY)*std::size_t(Width)+std::size_t(CX);
        if(Cell+1>=Start.size())return Q;
        for(std::size_t K=Start[Cell];K<Start[Cell+1];K+=3){
            const auto& A=V[I[K]];const auto& B=V[I[K+1]];const auto& C=V[I[K+2]];
            const double BX=X(B)-X(A),BY=Y(B)-Y(A),CX2=X(C)-X(A),CY2=Y(C)-Y(A),DX=MX-X(A),DY=MY-Y(A);
            const double Den=BX*CY2-BY*CX2;
            if(Den==0.)continue;
            const double VB=(DX*CY2-DY*CX2)/Den,VC=(BX*DY-BY*DX)/Den,VA=1.-VB-VC;
            if(VA< -1.e-10||VB< -1.e-10||VC< -1.e-10)continue;
            const auto Bary=[&](float AdaptiveVertex::*F){return VA*double(A.*F)+VB*double(B.*F)+VC*double(C.*F);};
            Q.Valid=true;Q.Face=K/3;Q.HeightM=Bary(&AdaptiveVertex::HeightM);Q.WaterM=Bary(&AdaptiveVertex::WaterM);
            Q.DepthM=std::max(0.,Q.WaterM-Q.HeightM);Q.Wet=Q.DepthM>.025;Q.Channel=Q.Wet&&(A.Channel||B.Channel||C.Channel);
            const double HB=double(B.HeightM)-A.HeightM,HC=double(C.HeightM)-A.HeightM;
            const double DXH=(HB*CY2-HC*BY)/Den,DYH=(BX*HC-CX2*HB)/Den,L=std::sqrt(1.+DXH*DXH+DYH*DYH);
            Q.NX=-DXH/L;Q.NY=-DYH/L;Q.NZ=1./L;
            Q.Moisture=Bary(&AdaptiveVertex::Moisture);Q.Canopy=Bary(&AdaptiveVertex::Canopy);Q.Fern=Bary(&AdaptiveVertex::Fern);
            Q.Rock=Bary(&AdaptiveVertex::Rock);Q.Exposure=Bary(&AdaptiveVertex::Exposure);Q.DrainageM=Bary(&AdaptiveVertex::DrainageM);
            return Q;
        }
        return Q;
    }
};
} // namespace WildwoodStudio
