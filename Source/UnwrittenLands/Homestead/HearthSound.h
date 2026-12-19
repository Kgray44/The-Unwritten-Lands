#pragma once
#include <algorithm>
#include <cstdint>

// Original mono sound at 24 kHz. Continuous coloured noise under sparse,
// short transients. Each hearth owns its filter history, never the world RNG.
struct FHearthSound
{
    static constexpr int Rate=24000;
    std::uint32_t Noise=1;
    float Low=0.f,Drift=0.f,Air=0.f,Pop=0.f;
    std::int16_t Sample()
    {
        Noise^=Noise<<13;
        Noise^=Noise>>17;
        Noise^=Noise<<5;
        const float X=float(Noise>>8)*(1.f/8388608.f)-1.f;
        Low+=.057f*(X-Low);
        Drift+=.009f*(Low-Drift);
        Air+=.55f*(X-Air);
        if ((Noise&4095u)==11u) Pop=.2f+.7f*float(Noise>>24)/255.f;
        Pop*=.982f;
        const float Output=.78f*(Low-Drift)+(.017f+Pop)*(Air-Low);
        return std::int16_t(26000.f*std::clamp(Output,-1.f,1.f));
    }
};
