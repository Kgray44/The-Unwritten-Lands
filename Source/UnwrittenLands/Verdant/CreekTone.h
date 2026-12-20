#pragma once

#include <algorithm>
#include <cmath>

namespace Verdant::CreekTone
{
// UE 5.9 copies these fields when starting a sound. The filter setters
// only queue commands for existing voices. Keep both paths in step.
template<class Component>
void Apply(Component& loop,bool playing,bool carry,float cover,float dt)
{
    const bool filtered=loop.bEnableLowPassFilter!=0;
    if (!carry) cover=0.f;
    else if (playing && (filtered || cover>0.f))
    {
        // A rapid can jump between rocks. Follow the emitter's .16 s lag.
        const float old=filtered ?
            (18000.f/std::clamp(loop.LowPassFilterFrequency,1800.f,18000.f)-1.f)/9.f : 0.f;
        cover+=(old-cover)*std::exp(-dt/.16f);
    }
    const bool enable=cover>.001f;
    if (enable)
    {
        const float hz=18000.f/(1.f+9.f*cover);
        if (loop.LowPassFilterFrequency!=hz || !filtered)
        {
            loop.LowPassFilterFrequency=hz;
            if (playing) loop.SetLowPassFilterFrequency(hz);
        }
    }
    if (filtered!=enable)
    {
        loop.bEnableLowPassFilter=enable;
        if (playing) loop.SetLowPassFilterEnabled(enable);
    }
}

template<class Component>
float Cutoff(const Component* loop)
{
    return loop && loop->bEnableLowPassFilter ? loop->LowPassFilterFrequency : 0.f;
}
}
