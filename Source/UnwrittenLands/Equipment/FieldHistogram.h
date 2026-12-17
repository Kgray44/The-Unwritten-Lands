#pragma once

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
}
