#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace Verdant::Aesthetica::Contact
{
// Appearance only. Original Wildwood coarse triangle plane, never a floor
// provider. Do not admit other producers or a patch on a different lattice.
constexpr int Width=257;
using Pixel=std::array<std::uint8_t,4>;
static_assert(sizeof(Pixel)==4);
inline double Rise(double A,double B,double Value)
{
    const double T=std::clamp((Value-A)/(B-A),0.,1.);
    return T*T*(3.-2.*T);
}

// The creek replaces original triangles with fitted patches and seam fans.
// Admit a node only when all six incident faces survived with the original
// points, diagonal, winding, centimetres and no water or gravel channel.
// A missing triangle therefore gets zero at all three of its corners,
// even though the shader interpolates the alpha between adjacent cells.
class Grid
{
    static constexpr int Count=Width*Width;
    std::vector<Pixel> Data;
    std::vector<std::uint8_t> Faces;
    int Node=0,Index=0,Mask=0,Valid=0;
    int Vertices=0,Indices=0;
    std::uint32_t Digest=0,Producer=0;
    bool Failed=false;

public:
    enum class Result { More, Complete, Invalid };
    bool Begin(int PointCount,int IndexCount)
    {
        if (Vertices || PointCount<Count || IndexCount<256*256*6 || IndexCount%3) return false;
        Vertices=PointCount;
        Indices=IndexCount;
        Data.reserve(Count);
        Faces.reserve(Count);
        return true;
    }

    // Reborrow the same immutable section on each game-thread slice.
    // At most 2048 vertices, 4096 triangles or 8192 validity masks per call.
    template<class World,class Points,class Triangles>
    Result Next(const World& W,const Points& PointsCm,const Triangles& Tri,int PointCount,int IndexCount)
    {
        const auto Reject=[&](){ Failed=true; return Result::Invalid; };
        if (Failed || !Vertices || Vertices!=PointCount || Indices!=IndexCount ||
            !W.Valid() || W.Nodes.size()!=Count || W.Field.Radius!=512. || W.Field.Relief!=84. ||
            (Node && (Digest!=W.Digest || Producer!=W.Producer))) return Reject();
        Digest=W.Digest;
        Producer=W.Producer;
        if (Node<Count)
        {
            const int End=std::min(Count,Node+2048);
            for (;Node<End;++Node)
            {
                const auto& N=W.Nodes[Node];
                if (N.Cm< -32768 || N.Cm>32767 || !(N.Moisture>=0. && N.Moisture<=1.) ||
                    !(N.ChannelM>=0. && std::isfinite(N.ChannelM))) return Reject();
                const int X=Node%Width,Y=Node/Width;
                const auto& P=PointsCm[Node];
                const bool Original=P.Position.X==(X-128)*400. && P.Position.Y==(Y-128)*400. &&
                    P.Position.Z==N.Cm && P.UV1.X==0. && P.UV1.Y==0.;
                Faces.push_back(Original ? 0 : 128);
                const double Border=std::min({X,Y,256-X,256-Y});
                const double Dry=Rise(33.,43.,N.ChannelM)*Rise(280.,490.,N.Cm)*Rise(8.,12.,Border);
                const unsigned Value=unsigned(N.Cm+32768);
                Data.push_back({std::uint8_t(Value&255u),std::uint8_t(Value>>8u),
                                std::uint8_t(N.Moisture*255.+.5),std::uint8_t(Dry*255.+.5)});
            }
            return Result::More;
        }
        if (Index<Indices)
        {
            const int End=Index+std::min(Indices-Index,3*4096);
            for (;Index<End;Index+=3)
            {
                const unsigned A=Tri[Index],B=Tri[Index+1],C=Tri[Index+2];
                if (std::max({A,B,C})>=unsigned(Vertices)) return Reject();
                if (std::max({A,B,C})>=Count || ((Faces[A]|Faces[B]|Faces[C])&128)) continue;
                if (A%Width<256 && B==A+Width && C==A+1)
                {
                    Faces[A]|=1; Faces[B]|=2; Faces[C]|=4;
                }
                else if (A%Width>0 && B==A+Width-1 && C==A+Width)
                {
                    Faces[A]|=8; Faces[B]|=16; Faces[C]|=32;
                }
            }
            return Result::More;
        }
        const int End=std::min(Count,Mask+8192);
        for (;Mask<End;++Mask)
        {
            if (Faces[Mask]!=63) Data[Mask][3]=0;
            if (Data[Mask][3]) ++Valid;
        }
        if (Mask<Count) return Result::More;
        return Valid ? Result::Complete : Reject();
    }

    const std::vector<Pixel>& Pixels() const
    {
        static const std::vector<Pixel> Empty;
        return !Failed && Valid && Mask==Count ? Data : Empty;
    }
};
}
