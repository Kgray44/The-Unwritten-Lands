#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace FieldKit
{
// Integrate the final SDR view in linear light. Does not recover highlights
// clipped by the display transform. Callers must hold a stationary optical
// view and invalidate its generation on motion, lens change or interruption.
class TimedExposure
{
    friend struct ExposureTest;
    struct Pixel
    {
        float Sum[3]{};
        uint8_t Previous[3]{};
    };
    static_assert(sizeof(Pixel)==16);

    struct Transfer
    {
        float Linear[256], Boundary[255];
        static constexpr int Cells=4096;
        uint8_t Floor[Cells];
        static float Decode(double V)
        {
            return float(V<=.04045 ? V/12.92 : std::pow((V+.055)/1.055,2.4));
        }
        Transfer()
        {
            for (int I=0; I<256; ++I) Linear[I]=Decode(I/255.);
            for (int I=0; I<255; ++I) Boundary[I]=Decode((I+.5)/255.);
            for (int I=0; I<Cells; ++I)
                Floor[I]=uint8_t(std::upper_bound(Boundary,Boundary+255,float(I)/Cells)-Boundary);
        }
        uint8_t Encode(float V) const
        {
            // A 1/4096 interval is narrower than the closest two sRGB
            // thresholds (1/(255*12.92)). One exact comparison suffices.
            if (V>=1.f) return 255;
            if (!(V>0.f)) return 0;
            const int I=Floor[int(V*Cells)];
            return uint8_t(I+(I<255 && V>=Boundary[I]));
        }
    };
    std::vector<Pixel> Buffer;
    uint64_t Owner=0;
    int Width=0,Height=0,Frames=0;
    double Start=0.,Last=0.,Seconds=0.;
    static constexpr double MaxGap=.20;

    static const Transfer& Curve()
    {
        static const Transfer Value;
        return Value;
    }
public:
    static constexpr int MaxPixels=1920*1080;
    static constexpr int MaxFrames=241;
    enum class Result { Pending, Complete, Rejected };

    bool Open(uint64_t Generation,int X,int Y,double Duration)
    {
        if (Owner || !Generation || X<=0 || Y<=0 || X>4096 || Y>4096 || int64_t(X)*Y>MaxPixels ||
            !std::isfinite(Duration) || Duration<.5 || Duration>10.) return false;
        Buffer.resize(X*Y);
        Owner=Generation;
        Width=X;
        Height=Y;
        Seconds=Duration;
        Frames=0;
        return true;
    }

    void Cancel(uint64_t Generation)
    {
        if (Generation!=Owner) return;
        Owner=0;
        Frames=0;
        std::vector<Pixel>().swap(Buffer);
    }

    bool Active() const { return Owner!=0; }
    int Samples() const { return Frames; }
    int64_t Storage() const { return int64_t(Buffer.capacity())*sizeof(Pixel); }
    bool Ready() const { return Active() && Frames>1 && Last-Start>=Seconds; }

    // Frame time is the world time of the render, never the transfer completion.
    Result Sample(uint64_t Generation,double Time,int X,int Y,const uint8_t* BGRA,int64_t Bytes)
    {
        if (!Owner || Generation!=Owner || Ready()) return Result::Rejected;
        if (!BGRA || !std::isfinite(Time) || X!=Width || Y!=Height || Bytes!=int64_t(X)*Y*4 ||
            Frames>=MaxFrames || (Frames && (Time<=Last || Time-Last>MaxGap+1.e-7)))
        {
            Cancel(Generation);
            return Result::Rejected;
        }
        if (!Frames)
        {
            Start=Time;
            for (auto& P : Buffer)
            {
                for (int C=0; C<3; ++C) P.Previous[C]=BGRA[C];
                BGRA+=4;
            }
        }
        else
        {
            // Integrate the line between adjacent samples, cutting the final
            // interval exactly at the shutter endpoint even for uneven spacing.
            const double Interval=Time-Last;
            const double Span=std::min(Interval,Seconds-(Last-Start));
            const double NewWeight=.5*Span*Span/Interval;
            const float A=float((Span-NewWeight)/Seconds),B=float(NewWeight/Seconds);
            const auto& LUT=Curve();
            for (auto& P : Buffer)
            {
                for (int C=0; C<3; ++C)
                {
                    P.Sum[C]+=A*LUT.Linear[P.Previous[C]]+B*LUT.Linear[BGRA[C]];
                    P.Previous[C]=BGRA[C];
                }
                BGRA+=4;
            }
        }
        Last=Time;
        ++Frames;
        return Ready() ? Result::Complete : Result::Pending;
    }

    bool Finish(uint64_t Generation,uint8_t* Output,int64_t Bytes)
    {
        if (!Ready() || Generation!=Owner || !Output || Bytes!=int64_t(Width)*Height*4) return false;
        const auto& LUT=Curve();
        for (const auto& P : Buffer)
        {
            for (int C=0; C<3; ++C) Output[C]=LUT.Encode(P.Sum[C]);
            Output[3]=255;
            Output+=4;
        }
        Cancel(Generation);
        return true;
    }
};
}
