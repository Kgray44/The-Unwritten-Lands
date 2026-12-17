// Included by Replay.cpp after the detached reference and page adapters.
struct Contacts
{
    using Depths=std::unordered_map<U64,float>;
    Depths Mouth;
    int Mixed=0,Tidal=0,Wet=0,Dry=0,Crossings=0,Changed=0,Exposed=0;
    std::array<int,2> Displaced{},WetOutlet{},DryOutlet{};
    double Peak=0.;

    template<class Prior,class Now>
    void Bank(int Version,const Prior& A,const Now& B)
    {
        auto Exact=[](double U,double V){return std::bit_cast<U64>(U)==std::bit_cast<U64>(V);};
        assert(Exact(A.Wet,B.Wet) && Exact(A.Depth,B.Depth) && Exact(A.Bed,B.Bed));
        assert(Exact(A.VX,B.VX) && Exact(A.VY,B.VY) && Exact(A.Eddy,B.Eddy));
        assert(Exact(A.Along,B.Along) && Exact(A.Cross,B.Cross));
        if (Exact(A.Gravel,B.Gravel)) return;
        assert(Version==4 && A.Depth<0. && B.Gravel>=A.Gravel && B.Gravel<=1.);
        ++Changed;
        Exposed+=B.Gravel-A.Gravel>.08;
        Peak=std::max(Peak,B.Gravel-A.Gravel);
    }

    // Same units and quantization as BedAt. Synthetic origin, time, rain
    // and wave gain. This tests the creek input to WaterAt, before the
    // overlying ocean and actor transform are applied.
    using Result=std::array<double,9>;
    Result Evaluate(const Coast::RillTriangle& F,const Point& A,const Point& B,const Point& C,
                    double Pitch,double Rain,double Time) const
    {
        const double Height=F.At(A.W-A.X,B.W-B.X,C.W-C.X);
        if (A.X<=0.f && B.X<=0.f && C.X<=0.f) return {Height};
        bool Shifted=false;
        auto Rise=[&](const Point& V,int X,int Y)
        {
            const double R=Rain*3.*std::round(std::clamp(V.X/11.f,0.f,1.f)*255.f)/255.;
            const auto D=Mouth.find(Key(X,Y));
            if (V.W>=69.f || D==Mouth.end()) return R;
            const double Wave=Coast::Runup(X*Pitch*.01,Y*Pitch*.01,Time,D->second,1.);
            const double Shift=100.*Coast::MouthShift(D->second,V.W*.01,R*.01,Wave);
            Shifted|=std::abs(Shift-R)>1.e-7;
            return Shift;
        };
        const double RA=Rise(A,F.X,F.Y),RB=Rise(B,F.X+F.Step,F.Y),RC=Rise(C,F.X,F.Y+F.Step);
        const double Depth=F.At(A.X+RA,B.X+RB,C.X+RC);
        if (Depth<=0.) return {Height,Depth,0.,0.,0.,0.,0.,0.,double(Shifted)};
        const double DX=(B.W+RB-A.W-RA)*F.Step/Pitch,DY=(C.W+RC-A.W-RA)*F.Step/Pitch;
        const double Speed=1.+.2*Rain;
        const double VX=Speed*F.At(A.Y,B.Y,C.Y),VY=Speed*F.At(A.Z,B.Z,C.Z);
        return {Height,Depth,F.At(A.W+RA,B.W+RB,C.W+RC),DX,DY,VX,VY,DX*VX+DY*VY,double(Shifted)};
    }

    void Check(const Grid& G,const Map& Ref,const std::vector<XY>& Keys,double Pitch)
    {
        for (auto [X,Y]:Keys)
        {
            if ((unsigned(X)&7)!=7 && (unsigned(Y)&7)!=7) continue;
            const Point *A=nullptr,*B=nullptr,*C=nullptr,*D=nullptr,*E=nullptr,*H=nullptr;
            // Restrict to complete squares. The separate exhaustive replay
            // covers missing corners and half-squares as well.
            if (!Reference(Ref,{X,Y,1},A,B,C)) continue;
            const Point* Diag=Read(Ref,X+1,Y+1);
            if (!Diag) continue;
            const int Count=(A->X>0.f)+(B->X>0.f)+(C->X>0.f)+(Diag->X>0.f);
            if (Count==0 || Count==4) continue;
            ++Mixed;
            Tidal+=((A->W<69.f && Mouth.contains(Key(X,Y))) ||
                    (B->W<69.f && Mouth.contains(Key(X+1,Y))) ||
                    (C->W<69.f && Mouth.contains(Key(X,Y+1))) ||
                    (Diag->W<69.f && Mouth.contains(Key(X+1,Y+1))));
            for (double Rain:{0.,1.})
            for (double Time:{.25,7.75})
            {
                bool HasDry=false,HasWet=false;
                for (double U:{.125,.5,.875})
                for (double Shift:{-1.e-5,0.,1.e-5})
                {
                    const auto F=Coast::RillFace(X+U,Y+1.-U+Shift);
                    assert(F.Step==(Shift>0.?-1:1));
                    assert(Reference(Ref,{F.X,F.Y,F.Step},A,B,C));
                    assert(G.Face(F.X,F.Y,F.Step,D,E,H));
                    const auto Stock=Evaluate(F,*A,*B,*C,Pitch,Rain,Time);
                    const auto Pages=Evaluate(F,*D,*E,*H,Pitch,Rain,Time);
                    assert(std::memcmp(Stock.data(),Pages.data(),Stock.size()*sizeof(double))==0);
                    for (double V:Pages) assert(std::isfinite(V));
                    if (Pages.back()>0.)
                    {
                        ++Displaced[int(Rain)];
                        ++(Pages[1]>0. ? WetOutlet : DryOutlet)[int(Rain)];
                    }
                    if (Pages[1]>0.) { ++Wet; HasWet=true; }
                    else { ++Dry; HasDry=true; }
                }
                Crossings+=HasDry && HasWet;
            }
        }
        assert(Tidal>0 && Mixed>Tidal && Wet && Dry && Crossings);
        for (int I:{0,1})
        {
            assert(Displaced[I] && WetOutlet[I] && DryOutlet[I]);
            std::printf("rain=%d displaced=%d wet=%d dry=%d\n",I,Displaced[I],WetOutlet[I],DryOutlet[I]);
        }
        std::printf("seams mixed=%d tidal_candidates=%d wet=%d dry=%d split_runs=%d\n",Mixed,Tidal,Wet,Dry,Crossings);
    }
};
