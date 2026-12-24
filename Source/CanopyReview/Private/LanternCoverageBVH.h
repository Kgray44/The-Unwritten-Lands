#pragma once

// Pure bounded read-only CPU ray witness. No geometry generation or rendering
// substitution. Rays preserve their original parameter t under affine inverse
// transforms; do not normalize the local ray direction.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>
#include <utility>

namespace LanternRayWitness
{
struct Vec
{
    double X[3]{};
    double operator[](int32_t I) const{return X[I];}
    double& operator[](int32_t I){return X[I];}
};
inline Vec Sub(Vec A,Vec B){return {{A[0]-B[0],A[1]-B[1],A[2]-B[2]}};}
inline Vec Cross(Vec A,Vec B){return {{A[1]*B[2]-A[2]*B[1],A[2]*B[0]-A[0]*B[2],A[0]*B[1]-A[1]*B[0]}};}
inline double Dot(Vec A,Vec B){return A[0]*B[0]+A[1]*B[1]+A[2]*B[2];}
inline bool Finite(Vec A){return std::isfinite(A[0])&&std::isfinite(A[1])&&std::isfinite(A[2]);}
struct Box
{
    Vec Min{{1e300,1e300,1e300}},Max{{-1e300,-1e300,-1e300}};
    void Add(Vec P){for(int32_t I=0;I<3;++I){Min[I]=std::min(Min[I],P[I]);Max[I]=std::max(Max[I],P[I]);}}
    void Add(Box B){Add(B.Min);Add(B.Max);}
    bool Valid() const{return Finite(Min)&&Finite(Max)&&Min[0]<=Max[0]&&Min[1]<=Max[1]&&Min[2]<=Max[2];}
    bool Hit(Vec O,Vec D,double TMax) const
    {
        double Lo=0,Hi=TMax;
        for(int32_t I=0;I<3;++I)
        {
            if(std::abs(D[I])<1e-14){if(O[I]<Min[I]||O[I]>Max[I])return false;continue;}
            double A=(Min[I]-O[I])/D[I],B=(Max[I]-O[I])/D[I];
            if(A>B)std::swap(A,B);
            Lo=std::max(Lo,A);Hi=std::min(Hi,B);if(Lo>Hi)return false;
        }
        return true;
    }
};
struct Triangle
{
    Vec A,B,C;
    uint32_t Role=0;
    Box Bounds()const{Box R;R.Add(A);R.Add(B);R.Add(C);return R;}
    double Center(int32_t I) const{return (A[I]+B[I]+C[I])/3.;}
    bool Hit(Vec O,Vec D,double MaxT,double& T)const
    {
        const Vec E=Sub(B,A),F=Sub(C,A),P=Cross(D,F);
        const double Det=Dot(E,P);
        if(std::abs(Det)<1e-14)return false;
        const double Inv=1./Det;
        const Vec S=Sub(O,A);
        const double U=Dot(S,P)*Inv;if(U<-1e-9||U>1.+1e-9)return false;
        const Vec Q=Cross(S,E);
        const double V=Dot(D,Q)*Inv;if(V<-1e-9||U+V>1.+1e-9)return false;
        T=Dot(F,Q)*Inv;return std::isfinite(T)&&T>=0&&T<=MaxT;
    }
};
struct Span
{
    double Near=1e300,Far=-1e300;
    bool Hit()const{return Near<=Far;}
    void Add(double T){Near=std::min(Near,T);Far=std::max(Far,T);}
    void Merge(const Span& Other){if(Other.Hit()){Add(Other.Near);Add(Other.Far);}}
};
using Spans=std::array<Span,3>;
struct Node
{
    Box Bounds;
    uint32_t Begin=0,End=0,Left=0,Right=0;
    bool Leaf() const{return Left==0&&Right==0;}
};
class Tree
{
    std::vector<Triangle> Tris;
    std::vector<Node> Nodes;
    uint32_t BuildNode(uint32_t Begin,uint32_t End)
    {
        const uint32_t Id=uint32_t(Nodes.size());Nodes.emplace_back();
        Box Bounds,Centers;
        for(uint32_t I=Begin;I<End;++I)
        {
            const Triangle& T=Tris[I];Bounds.Add(T.Bounds());Centers.Add(Vec{{T.Center(0),T.Center(1),T.Center(2)}});
        }
        Nodes[Id]={Bounds,Begin,End,0,0};
        if(End-Begin<=8)return Id;
        int32_t Axis=0;
        for(int32_t I=1;I<3;++I)if(Centers.Max[I]-Centers.Min[I]>Centers.Max[Axis]-Centers.Min[Axis])Axis=I;
        const uint32_t Mid=Begin+(End-Begin)/2;
        std::nth_element(Tris.begin()+Begin,Tris.begin()+Mid,Tris.begin()+End,
            [Axis](const Triangle& A,const Triangle& B){return A.Center(Axis)<B.Center(Axis);});
        const uint32_t Left=BuildNode(Begin,Mid),Right=BuildNode(Mid,End);
        Nodes[Id].Left=Left;Nodes[Id].Right=Right;return Id;
    }
public:
    bool Build(std::vector<Triangle>&& Input)
    {
        if(Input.empty()||Input.size()>2'000'000)return false;
        for(const auto& T:Input)if(!Finite(T.A)||!Finite(T.B)||!Finite(T.C)||T.Role>=3)return false;
        Tris=std::move(Input);Nodes.clear();Nodes.reserve(Tris.size()/3+1);BuildNode(0,uint32_t(Tris.size()));return true;
    }
    const Box& Bounds()const{return Nodes.front().Bounds;}
    uint32_t Count()const{return uint32_t(Tris.size());}
    bool Trace(Vec O,Vec D,double TMax,Spans& Hit) const
    {
        if(Nodes.empty()||!Finite(O)||!Finite(D)||!std::isfinite(TMax)||TMax<=0)return false;
        uint32_t Stack[64],Count=0;Stack[Count++]=0;
        while(Count)
        {
            const Node& N=Nodes[Stack[--Count]];
            if(!N.Bounds.Hit(O,D,TMax))continue;
            if(N.Leaf())
            {
                for(uint32_t I=N.Begin;I<N.End;++I){double T;if(Tris[I].Hit(O,D,TMax,T))Hit[Tris[I].Role].Add(T);}
            }
            else
            {
                if(Count+2>64)return false;
                Stack[Count++]=N.Left;Stack[Count++]=N.Right;
            }
        }
        return true;
    }
};
}
