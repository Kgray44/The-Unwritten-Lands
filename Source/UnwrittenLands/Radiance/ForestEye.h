#pragma once

#include <cmath>

// Per-camera daylight response. The scene sample is in linear light. Neither
// the tone curve nor the native eye multiplier is an input to this control.
namespace Radiance::ForestEye
{
struct FInput
{
    float Cover=0, Ahead=0, Light=0, Sunward=0, Day=0, Rain=0, Elevation=0;
    float Ground=0, Centre=0, Dark=0, Open=0, Lit=0;
    bool Current=false;
    float High=0;
};

inline float Ramp(float A,float B,float X)
{
    if (X<=A) return 0;
    if (X>=B) return 1;
    const float T=(X-A)/(B-A);
    return T*T*(3.f-2.f*T);
}
inline void Follow(float& X,float End,float Seconds,float Dt)
{
    X+=(End-X)*(-std::expm1(-Dt/Seconds));
    if (std::abs(End-X)<.00001f) X=End;
}

struct FResponse
{
    float Base=0,Deep=0,Confidence=0,BaseTarget=0,DeepTarget=0;
    float Enclosure=0,Daylight=0,Darkness=0,ExtendedRange=0;
    float Total() const { return Base+Deep; }

    void Tick(const FInput& I,float Dt)
    {
        if (!(I.Day>0.f && I.Light>0.f && std::isfinite(I.Light) && Dt>=0.f))
        {
            *this={};
            return;
        }
        Dt=Dt>.2f ? .2f : Dt;
        const float Weather=I.Day*(1.f-.55f*I.Rain);
        Enclosure=Ramp(.5f,.98f,I.Cover)*(.65f+.35f*Ramp(.2f,.93f,I.Ahead));
        // With no remaining histogram weight UE reports the native exposure
        // floor as if it were the measured scene. Only extend the *meter*
        // after independent, current dark samples contradict this reading.
        // Retain the wider bins while that scene lasts. Closing them simply
        // because the meter recovered would repeatedly empty the histogram.
        const float Floor=I.Current && I.High>0.f ?
            Ramp(.87f,.97f,I.Cover)*Ramp(.90f,.95f,I.Dark)*
            (1.f-Ramp(.00009f,.00014f,I.High))*(1.f-Ramp(.0005f,.002f,I.Open))*
            (1.f-Ramp(.0001f,.001f,I.Lit))*(1.f-Ramp(0.f,.10f,I.Sunward))*
            Ramp(.8f,1.f,I.Day) : 0.f;
        const float Need=Ramp(.004f,.006f,I.Light);
        ExtendedRange=Floor*std::fmax(Need,Ramp(.10f,.45f,ExtendedRange));
        const float MeterLight=I.Light+(std::fmin(I.Light,I.High)-I.Light)*ExtendedRange;
        Darkness=1.f-Ramp(.00224f,.00290f,MeterLight);
        const float Openings=Ramp(.08f,.26f,I.Open);
        const float Central=Ramp(.001f,.007f,I.Centre);
        const float Bright=Ramp(.019f,.115f,I.Lit);
        Daylight=1.f-(1.f-I.Sunward)*(1.f-Openings)*(1.f-Central)*(1.f-Bright);
        const float Safe=I.Current ? 1.f-Daylight : 0.f;
        BaseTarget=3.f*Enclosure*Weather*Darkness*Safe;
        // Instant access to the original on a cut is handled by the camera.
        // Normal walking and ordinary turns use continuous exponential release.
        Follow(Base,BaseTarget,BaseTarget>Base ? 1.75f : .32f-.11f*Daylight,Dt);

        const float Severe=Ramp(.90f,1.f,I.Cover)*Ramp(.7f,.98f,I.Ahead)*
            Ramp(.86f,1.f,Weather)*Ramp(.18f,.36f,I.Elevation)*Safe*
            (1.f-Ramp(.00206f,.00229f,MeterLight))*
            (1.f-Ramp(.000035f,.00016f,I.Ground))*
            (1.f-Ramp(.00006f,.00036f,I.Centre))*
            Ramp(.65f,.90f,I.Dark)*(1.f-Ramp(.026f,.095f,I.Open))*
            (1.f-Ramp(.004f,.035f,I.Lit));
        Follow(Confidence,Severe,Severe>Confidence ? 1.2f : .25f,Dt);
        DeepTarget=Ramp(2.92f,2.997f,Base)*Ramp(2.70f,2.97f,BaseTarget)*
            Ramp(.42f,.94f,Confidence)*Ramp(.12f,.62f,Severe);
        Follow(Deep,DeepTarget,DeepTarget>Deep ? 3.f : .24f,Dt);
        if (BaseTarget==0.f && Base<.001f) Base=0;
        if (DeepTarget==0.f && Deep<.001f) Deep=0;
    }
};
}
