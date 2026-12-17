#pragma once

#include <algorithm>
#include <array>
#include <cmath>

// Tunic in the yawing shoulder frame, cm. A rear height field stops the
// sheet crossing the shirt, including when a large step would carry a
// particle right through it. At the neck and sleeves the upper outline
// can face up, forwards or back. Keep a fan of support planes there.
namespace ExplorerDrape
{
struct Tunic
{
    static constexpr int Across=37, Rows=37, Directions=13;
    static constexpr float Spacing=2.f, Drop=3.f, Empty=100.f;
    struct Section
    {
        std::array<float,Directions> Extent;
        std::array<float,Rows> Back;
    };
    std::array<Section,Across> Slices;
    int Count=0;
    static constexpr float X[]={-1.f,-.965926f,-.866025f,-.707107f,-.5f,-.258819f,
                                0.f,.258819f,.5f,.707107f,.866025f,.965926f,1.f};

    void Clear()
    {
        Count=0;
        for (auto& S:Slices)
        {
            S.Extent.fill(-Empty);
            S.Back.fill(Empty);
        }
    }

    void Include(float x,float y,float z,bool upper)
    {
        const int i=int(std::floor(y/Spacing+.5f))+Across/2;
        if (i<0 || i>=Across) return;
        ++Count;
        auto& s=Slices[i];
        if (upper && z>-25.f)
        {
            for (int n=0;n<Directions;++n)
                s.Extent[n]=std::max(s.Extent[n],x*X[n]+z*X[12-std::abs(n-6)]);
        }
        const int k=int(std::floor(-z/Drop+.5f))+3;
        if (k>=0 && k<Rows) s.Back[k]=std::min(s.Back[k],x);
    }

    void Finish()
    {
        // Dilate both axes so adjacent samples span the source triangles.
        // Overlapping supports also bound linear interpolation between bins.
        Section prev=Slices[0];
        for (int i=0;i<Across;++i)
        {
            const auto raw=Slices[i];
            const auto& next=Slices[std::min(i+1,Across-1)];
            auto& out=Slices[i];
            for (int n=0;n<Directions;++n)
                out.Extent[n]=std::max(raw.Extent[n],std::max(prev.Extent[n],next.Extent[n]));
            float before=Empty;
            for (int k=0;k<Rows;++k)
            {
                const float hit=std::min(raw.Back[k],std::min(prev.Back[k],next.Back[k]));
                out.Back[k]=std::min(before,hit);
                if (k) out.Back[k-1]=std::min(out.Back[k-1],hit);
                before=hit;
            }
            prev=raw;
        }
    }

    static float Mix(float a,float b,float t) { return a+(b-a)*t; }

    float Behind(float y,float z,float margin) const
    {
        const float u=y/Spacing+Across/2, v=-z/Drop+3.f;
        if (u<0 || u>=Across-1 || v<0 || v>=Rows-1) return Empty;
        const int i=int(u), j=int(v);
        const auto& a=Slices[i].Back;
        const auto& b=Slices[i+1].Back;
        // A hole is not a point in front of the torso. Extend the last
        // valid depth to the cell boundary instead of blending with air.
        auto Depth=[](float l,float r,float t)
        {
            if (l==Empty || r==Empty) return std::min(l,r);
            return Mix(l,r,t);
        };
        return Depth(Depth(a[j],a[j+1],v-j),Depth(b[j],b[j+1],v-j),u-i)-margin;
    }

    // Return distance along a fixed outward ray. The first separating
    // plane suffices. No closest-point side switch on deep penetration.
    float Outward(float x,float y,float z,float dx,float dz,float margin) const
    {
        const float u=y/Spacing+Across/2;
        if (u<0 || u>=Across-1) return 0.f;
        const int i=int(u);
        const auto& a=Slices[i].Extent;
        const auto& b=Slices[i+1].Extent;
        float move=Empty;
        for (int n=0;n<Directions;++n)
        {
            const float nx=X[n], nz=X[12-std::abs(n-6)];
            const float speed=nx*dx+nz*dz;
            if (speed<=.12f) continue;
            const float bound=(a[n]==-Empty || b[n]==-Empty) ? std::max(a[n],b[n]) : Mix(a[n],b[n],u-i);
            const float gap=bound+margin-(x*nx+z*nz);
            if (gap<=0.f) return 0.f;
            move=std::min(move,gap/speed);
        }
        return move==Empty ? 0.f : move;
    }
};
}
