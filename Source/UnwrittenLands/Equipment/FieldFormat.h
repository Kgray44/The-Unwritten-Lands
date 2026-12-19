#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace FieldKit
{
// These values are stored in a local print. Never reorder existing entries.
enum class PrintShape : uint8_t { Full, Landscape, Classic, Square, Wide };
inline PrintShape NextShape(PrintShape Value)
{
    return Value>=PrintShape::Wide ? PrintShape::Full : PrintShape(uint8_t(Value)+1);
}

// Preserve each rendered pixel. On an odd remainder the extra pixel is
// discarded at the right or bottom. Coordinates are half-open like FIntRect.
struct PrintGate
{
    int Left=0,Top=0,Width=0,Height=0;
    bool Valid() const { return Width>0 && Height>0; }
    static PrintGate Fit(PrintShape Shape,int W,int H)
    {
        if (W<=0 || H<=0 || W>8192 || H>8192 || int64_t(W)*H>9*1024*1024) return {};
        int A=1,B=1;
        switch (Shape)
        {
            case PrintShape::Full: return {0,0,W,H};
            case PrintShape::Landscape: A=3; B=2; break;
            case PrintShape::Classic: A=4; B=3; break;
            case PrintShape::Square: break;
            case PrintShape::Wide: A=16; B=9; break;
            default: return {};
        }
        const int Scale=std::min(W/A,H/B);
        if (!Scale) return {};
        return {(W-A*Scale)/2,(H-B*Scale)/2,A*Scale,B*Scale};
    }
    double Horizontal(double Degrees,int SourceWidth) const
    {
        if (!Valid() || SourceWidth<Width || !(Degrees>0. && Degrees<180.)) return 0.;
        if (Width==SourceWidth) return Degrees;
        constexpr double HalfRadians=3.14159265358979323846/360.;
        return std::atan(std::tan(Degrees*HalfRadians)*Width/SourceWidth)/HalfRadians;
    }
    // Subject offsets in this project use image widths for both axes.
    // Account for the half-pixel shift of the cropped centre in review.
    double U(double Offset,int W) const { return (Offset*W+.5*(W-Width)-Left)/Width; }
    double V(double Offset,int W,int H) const { return (Offset*W+.5*(H-Height)-Top)/Width; }
};

// Full-size photographs keep using the existing one-argument request.
// Only advertise other formats on a controller with the region adapter.
template<class Controller,class Rect>
constexpr bool SupportsPrintGate=requires(Controller& PC,Rect Region)
{
    PC.RequestPhotograph(true,Region);
};

template<class Controller,class Rect>
void RequestGate(Controller& PC,const Rect& Region)
{
    if constexpr (SupportsPrintGate<Controller,Rect>) PC.RequestPhotograph(true,Region);
}
}
