#include "ValeContacts.h"
#include <fstream>
#include <iomanip>

static constexpr Roots::Tip PairTips[]={
#include "LowbushTips.inl"
};
static constexpr Roots::Tip Upper[]={
#include "LowbushMat.inl"
};

// At least one actual cushion vertex should clear the floor even on
// worn poses. This is terrain contact, not a camera visibility claim.
static void Surface(const InitialFloor& s,const auto& mats)
{
    std::array<unsigned,4> hidden{};
    double worst=1.;
    for (const auto& p:mats)
    {
        const auto up=p.Up;
        const auto across=(up^p.Bearing).GetSafeNormal();
        const auto forward=across^up;
        const FVector base(p.X,p.Y,p.Z);
        std::array<double,4> high{-1.,-1.,-1.,-1.};
        for (const auto& v:Upper)
        {
            const FVector q=base+forward*(.01*v.X*p.Size)+across*(.01*v.Y*p.Size)+up*(.01*v.Z*p.Tall);
            high[v.Tier]=std::max(high[v.Tier],q.Z-s.Ground(q.X,q.Y));
        }
        for (int tier=0;tier<4;++tier)
        {
            hidden[tier]+=high[tier]<=0.;
            worst=std::min(worst,high[tier]);
        }
    }
    assert(worst>0.);
    std::printf("wholly buried cushions=%u/%u/%u/%u minimum protrusion=%.5fcm\n",
                hidden[0],hidden[1],hidden[2],hidden[3],worst*100.);
}

static void CheckMoss(const InitialFloor& s)
{
    const auto mat=[](unsigned code){
        assert(code==unsigned(Mosaic::Herb::Moss));
        return std::pair{1u,0};
    };
    Roots::CheckRoots(s,PairTips,s.Moss,1,mat);
    Surface(s,s.Moss);
    auto worn=s.Moss;
    int changed=0;
    for (auto& p:worn)
    {
        assert(.22*p.Size<=.44 && s.Clear(p.X,p.Y,.44,false));
        assert(p.Up.Z>0. && std::hypot(p.Up.X,p.Up.Y)<=.61*p.Up.Z+1.e-10);
        const double d=std::hypot(std::max({0.,-p.X,p.X-65.}),p.Y);
        if (d<1.06)
        {
            const double t=std::clamp((d-.24)/.82,0.,1.);
            p.Tall*=.28+.72*t*t*(3.-2.*t);
            ++changed;
        }
    }
    std::printf("worn=%d\n",changed);
    if (s.Land.Source->Producer==V::Drumlins::Producer) assert(changed==2);
    if (changed)
    {
        Roots::CheckRoots(s,PairTips,worn,1,mat,true);
        Surface(s,worn);
    }
}

static void Check(const W::World& w)
{
    InitialFloor s(w,true);
    for (const auto& p:s.Bilberry)
    {
        assert(.30*p.Size<=.44 && s.Clear(p.X,p.Y,.44,false));
        assert(p.Up.Z>0. && std::hypot(p.Up.X,p.Up.Y)<=.61*p.Up.Z+1.e-10);
    }
    CheckMoss(s);
    Roots::CheckRoots(s,PairTips,s.Bilberry,1,[](unsigned code){
        assert(code==unsigned(Mosaic::Herb::Bilberry));
        return std::pair{0u,1};
    });
    std::printf("early=%zu late=%zu\n",s.EarlyBilberry,s.Bilberry.size()-s.EarlyBilberry);
    if (w.Producer!=V::Drumlins::Producer)
    {
        assert(w.Digest==0x996ef6ce && s.Bilberry.size()==1528 && s.EarlyBilberry==48 && s.Moss.size()==474);
        return;
    }
    assert(s.Bilberry.size()==1887 && s.EarlyBilberry==120 && s.Moss.size()==453);
    std::ofstream moss("Moss.csv");
    moss<<std::setprecision(17)<<"X,Y,Z,Size,Tall,Nx,Ny,Nz,Hx,Hy\n";
    for (const auto& p:s.Moss)
        moss<<p.X<<','<<p.Y<<','<<p.Z<<','<<p.Size<<','<<p.Tall<<','
            <<p.Up.X<<','<<p.Up.Y<<','<<p.Up.Z<<','<<p.Bearing.X<<','<<p.Bearing.Y<<'\n';
    moss.close();
    assert(moss);
    int atTarget=0;
    for (const auto& p:s.Roots117) if (std::hypot(p.X+268.,p.Y+180.)<1.4)
    {
        ++atTarget;
        assert(p.I==-38 && p.J==-26 && p.K==5 && p.Kind==Mosaic::Herb::Bilberry);
    }
    assert(atTarget==1);

    std::ofstream csv("Grove.csv");
    csv<<std::setprecision(17)<<"X,Y,Z,Size,Tall,Nx,Ny,Nz,Hx,Hy\n";
    double nearest=10000.;
    for (const auto& p:s.Bilberry)
    {
        csv<<p.X<<','<<p.Y<<','<<p.Z<<','<<p.Size<<','<<p.Tall<<','
           <<p.Up.X<<','<<p.Up.Y<<','<<p.Up.Z<<','<<p.Bearing.X<<','<<p.Bearing.Y<<'\n';
        const double d=std::hypot(p.X+268.,p.Y+180.);
        nearest=std::min(nearest,d);
        if (d<2.) std::printf("bilberry %.5f %.5f %.4f %.4f %.4f\n",p.X,p.Y,p.Z,p.Size,p.Tall);
    }
    for (const auto& p:s.Roots117) if (std::hypot(p.X+268.,p.Y+180.)<1.4)
        std::printf("root key %d,%d,%d %.5f %.5f kind=%d bilberry=%d\n",
                    p.I,p.J,p.K,p.X,p.Y,int(p.Kind),int(p.Kind==Mosaic::Herb::Bilberry));
    csv.close();
    assert(csv);
    std::printf("bilberry count=%zu nearest=%.4f\n",s.Bilberry.size(),nearest);
}

int main()
{
    Check(V::Drumlins::Generate({204,512.,84.}));
#if __has_include("Verdant/Terra/Corries.h")
    Check(V::Corries::Generate({232,512.,84.}));
#endif
}
