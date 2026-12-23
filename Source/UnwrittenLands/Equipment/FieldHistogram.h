#pragma once

#include <atomic>
#include <cstdint>

namespace FieldKit
{
// Output-referred Rec.709 luma from the encoded 8-bit photograph.
// Each saturated pixel counts once even if multiple channels reach 255.
struct PrintHistogram
{
    static constexpr int Count=64;
    uint32_t Bins[Count]{};
    uint32_t Pixels=0, Saturated=0, Peak=0;

    bool ReadBGRA(const uint8_t* Data,int64_t Bytes)
    {
        *this={};
        if (!Data || Bytes<=0 || Bytes%4 || Bytes>4ll*9*1024*1024) return false;
        Pixels=uint32_t(Bytes/4);
        for (uint32_t I=0; I<Pixels; ++I, Data+=4)
        {
            const uint32_t Y=(2126u*Data[2]+7152u*Data[1]+722u*Data[0]+5000u)/10000u;
            const auto Height=++Bins[Y/4];
            if (Height>Peak) Peak=Height;
            Saturated+=uint32_t(Data[0]==255 || Data[1]==255 || Data[2]==255);
        }
        return true;
    }
};

// Operate only on an explicitly requested review copy. Map any source
// channel at 255 into its output cell, even if resizing hid that peak.
// Edges are local luma differences at preview resolution, not focus depth.
struct ReviewMarks
{
    uint32_t Edges=0, Highlights=0;
    bool Apply(const uint8_t* Full,int Width,int Height,uint8_t* Small,int W,int H,
               const std::atomic<bool>* Cancel=nullptr,bool ScanHighlights=true)
    {
        *this={};
        if (!Full || !Small || Full==Small || W<=0 || H<=0 || W>640 || H>640 ||
            Width<W || Height<H || Width>8192 || Height>8192 || int64_t(Width)*Height>9*1024*1024) return false;
        // Use the review copy's alpha as scratch. Restore full opacity below.
        auto Luma=[](const uint8_t* P){return (2126*P[2]+7152*P[1]+722*P[0]+5000)/10000;};
        for (int Y=0; Y<H; ++Y)
        {
            if (Cancel && Cancel->load(std::memory_order_relaxed)) return false;
            for (int X=0; X<W; ++X)
            {
                auto* P=Small+4*(Y*W+X);
                P[3]=0;
                if (X>0 && X+1<W && Y>0 && Y+1<H)
                {
                    const int Dx=Luma(P+4)-Luma(P-4);
                    const int Dy=Luma(P+4*W)-Luma(P-4*W);
                    if (Dx*Dx+Dy*Dy>=64*64) P[3]=1;
                }
            }
        }
        // A matching full-resolution histogram can rule out any peaks.
        for (int Y=0; ScanHighlights && Y<Height; ++Y)
        {
            if (Cancel && Cancel->load(std::memory_order_relaxed)) return false;
            auto* Row=Small+4*(Y*H/Height)*W;
            for (int X=0; X<Width; ++X, Full+=4)
                if (Full[0]==255 || Full[1]==255 || Full[2]==255) Row[4*(X*W/Width)+3]=2;
        }
        for (int I=0; I<W*H; ++I)
        {
            auto* P=Small+4*I;
            if (P[3]==2) { ++Highlights; P[0]=55; P[1]=55; P[2]=255; }
            else if (P[3]==1) { ++Edges; P[0]=255; P[1]=240; P[2]=0; }
            P[3]=255;
        }
        return true;
    }
};
}
