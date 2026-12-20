// C++20, assertions on. Optional stdin rows are sampled target cover
// for each voice from the same walk. Reconstruct only filter transitions.
#include "Verdant/CreekTone.h"
#include <cassert>
#include <cstdio>

namespace Tone=Verdant::CreekTone;
struct Loop
{
    bool bEnableLowPassFilter=false,Active=false,Enabled=false;
    float LowPassFilterFrequency=20000.f,Hertz=0.f;
    int Commands=0;

    void SetLowPassFilterEnabled(bool value){assert(Active);Enabled=value;++Commands;}
    void SetLowPassFilterFrequency(float value){assert(Active);Hertz=value;++Commands;}
    void Update(float cover,float dt,bool carry=true)
    {
        Tone::Apply(*this,Active,carry,cover,dt);
        if(!Active)
        {
            Active=true;
            Enabled=bEnableLowPassFilter;
            Hertz=LowPassFilterFrequency;
        }
        assert(Enabled==bEnableLowPassFilter && (!Enabled || Hertz==LowPassFilterFrequency));
        assert(Tone::Cutoff(this)==(Enabled ? Hertz : 0.f));
    }
};

int main()
{
    for(int rate:{5,10,12,15,20})
    {
        Loop voice;
        const float dt=1.f/rate;
        voice.Update(1.f,dt);
        assert(voice.Enabled && voice.Hertz==1800.f && !voice.Commands);
        float prev=voice.Hertz;
        for(int i=0;i<2*rate;++i)
        {
            voice.Update(0.f,dt);
            if(voice.Enabled) assert(voice.Hertz>prev);
            prev=voice.Hertz;
        }
        assert(!voice.Enabled);
        int n=voice.Commands;
        voice.Update(0.f,dt);
        assert(n==voice.Commands);
        voice.Update(.8f,dt);
        assert(voice.Enabled && voice.Hertz>18000.f/8.2f);
        voice.Update(1.f,dt,false);
        assert(!voice.Enabled);
        voice.Active=false;
        voice.Update(.5f,dt);
        assert(voice.Enabled && std::abs(voice.Hertz-18000.f/5.5f)<.1f);
    }
    float run,fast;
    int rows=0,engage=0,release=0;
    Loop voices[2];
    while(std::scanf("%f %f",&run,&fast)==2)
    {
        ++rows;
        for(int i=0;i<4;++i) for(int j=0;j<2;++j)
        {
            auto& voice=voices[j];
            const bool before=voice.Enabled;
            voice.Update(j ? fast : run,1.f/15);
            engage+=!before && voice.Enabled;
            release+=before && !voice.Enabled;
        }
    }
    assert(!rows || (engage && release));
    std::printf("PASS 5 cadences, %d cover pairs, %d filter entries and %d exits\n",rows,engage,release);
}
