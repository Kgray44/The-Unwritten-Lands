#pragma once
#include "CablePath.h"

// Rest geometry for the existing 12-link strand. Centimetres throughout.
// A contact only supplies a floor height and normal. It grants no mounting
// rights, adds no pins and never exempts a link from the final sweeps.
namespace Ingenuity::Forge::Cable::GroundLay
{
using Pt=Flex::Point;
using Samples=std::array<Pt,Path::Links+1>;
enum class Pay { Natural, Tighten, Severed };

struct Contour
{
    static constexpr int N=Path::Links;
    static_assert(N==12);
    Samples Base{},Slope{};
    std::array<double,N+1> Turn{},Bow{};

    // A pin is a through point. Ease into the bisector of the two legs
    // over several links. Project each offset into the local support plane.
    bool Set(const Path& L,int I,bool Released)
    {
        const auto A=L.Pins[I].At,B=L.Pins[I+1].At;
        const Pt Along{B.X-A.X,B.Y-A.Y,0.};
        const double Width=Along.Size();
        if (!(Width>.001 && Width<=Roll::MaxSpanCm)) return false;
        const auto Axis=Along*(1./Width);
        const Pt Side{-Axis.Y,Axis.X,0.};
        // With a short leg and a long one, using Width/N on both
        // independently leaves a sharp kink. Spend matching horizontal
        // steps at the corner, then spread the rest over the interior.
        const double Minimum=1.5*L.RadiusCm();
        auto Angle=[&](int J,double& Inset)
        {
            if (Released || J<0 || J>=L.Count || !L.Plain(J) || !L.Plain(J+1)) return 0.;
            auto D=L.Pins[J+1].At-L.Pins[J].At;
            D.Z=0.;
            const double Other=D.Size();
            if (Other<.001) return 0.;
            const double Half=D.Dot(Side)/std::max(.08*Other,Other+D.Dot(Axis));
            if (std::abs(Half)<1.e-6) return 0.;
            const double Step=std::min(Width/N,std::max(Minimum,std::min({Width,Other,180.})/N));
            Inset=Width/N-Step;
            return std::clamp(Half,-1.3,1.3)*Step;
        };
        double NearInset=0.,FarInset=0.;
        const double Start=Angle(I-1,NearInset),End=-Angle(I+1,FarInset);
        constexpr double Ease[N+1]{0.,1.,1.47,1.54,1.31,.91,.5,.20,.04};
        const double StockBow=std::min(Width*.028,7.)/(1.+.45*L.RadiusCm());
        const double Sign=Start+End<0. ? -1. : 1.;
        Base[0]=A; Base[N]=B;
        for (int J=1;J<N;++J)
        {
            const double T=double(J)/N;
            Base[J]=A+(B-A)*(T+(FarInset*Ease[N-J]-NearInset*Ease[J])/Width);
            Slope[J]=Side;
            // Low lead memory, with no change to either selected end.
            const double Arch=16.*T*T*(1.-T)*(1.-T);
            const bool AtTurn=(J==1 && Start!=0.) || (J==N-1 && End!=0.);
            Turn[J]=Start*Ease[J]+End*Ease[N-J]+(AtTurn ? 0. : Sign*StockBow*Arch);
            Bow[J]=Sign*Arch;
        }
        return true;
    }
    double Trace(double Scale,double Extra,Samples& X) const
    {
        X[0]=Base[0]; X[N]=Base[N];
        double Arc=0.;
        for (int J=1;J<=N;++J)
        {
            if (J<N) X[J]=Base[J]+Slope[J]*(Turn[J]*Scale+Bow[J]*Extra);
            Arc+=(X[J]-X[J-1]).Size();
        }
        return Arc;
    }
    // Length solve on the measured tangent planes. No scene queries in
    // the bisection. Pull tight only as far as the actual support allows.
    double Shape(double Want,Pay Mode,Samples& X) const
    {
        const double Natural=Trace(1.,0.,X);
        if (Mode==Pay::Natural) return Natural;
        const bool More=Want>Natural;
        if (!More)
        {
            const double Floor=Trace(0.,0.,X);
            if (Want<=Floor) return Floor;
        }
        double Lo=0.,Hi=More ? Want : 1.;
        for (int K=0;K<40;++K)
        {
            const double T=.5*(Lo+Hi);
            const double Arc=More ? Trace(1.,T,X) : Trace(T,0.,X);
            if (Arc<Want) Lo=T;
            else Hi=T;
        }
        return More ? Trace(1.,Lo,X) : Trace(Lo,0.,X);
    }
};

// Read(point, centre height, normal) must return the nearest eligible
// owned floor. For an obstacle only a matching walkable ground face can
// contribute a crown. A wall, tree, stand or hidden ledge still blocks.
template<class Sample,class Sweep>
bool Fit(Path& L,int I,Pay Mode,Sample&& Read,Sweep&& Clear)
{
    if (I<0 || I>=L.Count || L.Count>Path::Max) return false;
    if (!L.Plain(I) || !L.Plain(I+1)) return !L.Beds[I];
    const double Want=L.LengthCm[I],R=L.RadiusCm();
    if (!(R>0. && Want>2.*R && Want<=Roll::MaxSpanCm)) return false;
    Contour C;
    if (!C.Set(L,I,Mode==Pay::Severed)) return false;
    constexpr int N=Path::Links;
    Samples X{};
    C.Shape(Want,Mode,X);
    // Refit once for a change of supporting triangle, then allow one
    // last correction for a ridge between samples. Never stretch a cut.
    for (int Pass=0;Pass<3;++Pass)
    {
        for (int J=1;J<N;++J)
        {
            double Z=0.;
            Pt Normal{};
            if (!Read(X[J],Z,Normal) || !Flex::ContactDetail::FiniteCm(Z) ||
                !Flex::ContactDetail::FiniteCm(Normal) || Normal.Z<.70711 ||
                std::abs(Normal.Dot(Normal)-1.)>1.e-5) return false;
            auto& S=C.Slope[J];
            S.Z=-(S.X*Normal.X+S.Y*Normal.Y)/Normal.Z;
            auto& V=C.Base[J];
            V.Z=Z-S.Z*((X[J].X-V.X)*S.X+(X[J].Y-V.Y)*S.Y);
        }
        const auto Old=X;
        double Used=C.Shape(Want,Mode,X);
        bool Raised=false;
        std::array<double,N+1> Lift{};
        for (int J=1;J<=N;++J)
        {
            double U=.5;
            if (Clear(X[J-1],X[J],U)) continue;
            if (!(U>=0. && U<=1.)) return false;
            // A sphere first touches the approach to a convex ridge.
            // Include the interior and far side instead of repeatedly
            // correcting at the entry time alone. Still sweep afterwards.
            double Delta=0.;
            for (double T:{U,.25,.5,.75})
            {
                const auto Centre=X[J-1]+(X[J]-X[J-1])*T;
                Pt Face{};
                double Z=0.;
                if (!Read(Centre,Z,Face) || !Flex::ContactDetail::FiniteCm(Z) ||
                    !Flex::ContactDetail::FiniteCm(Face) || !(Face.Z>=.70711)) return false;
                const double Weight=J==1 ? T : J==N ? 1.-T : 1.;
                if (Weight>.001) Delta=std::max(Delta,(Z-Centre.Z+.06)/Weight);
            }
            if (Delta<=0. || Delta>4.+.35*(X[J]-X[J-1]).Size()) return false;
            if (J>1) Lift[J-1]=std::max(Lift[J-1],Delta);
            if (J<N) Lift[J]=std::max(Lift[J],Delta);
            Raised=true;
        }
        if (Raised)
        {
            for (int J=1;J<N;++J) C.Base[J].Z+=Lift[J];
            Used=C.Shape(Want,Mode,X);
        }
        bool Shift=false;
        for (int J=1;J<N;++J)
            Shift|=std::abs(Old[J].X-X[J].X)+std::abs(Old[J].Y-X[J].Y)>.15;
        if (Shift) continue;
        if (Raised)
        {
            double U=.5;
            bool Ok=true;
            for (int J=1;J<=N && Ok;++J) Ok=Clear(X[J-1],X[J],U);
            if (!Ok) continue;
        }
        const double Chord=(X[N]-X[0]).Size();
        if (!(Used>=Chord-1.e-7 && Used<=Roll::MaxSpanCm) ||
            (Mode==Pay::Severed && std::abs(Used-Want)>1.e-6)) return false;
        if (Mode!=Pay::Severed)
            L.LengthCm[I]=std::max(Chord,std::abs(Used-Want)<1.e-7 ? Want : Used);
        L.Beds[I]=std::make_shared<const Path::Bed>(Path::Bed{X,Mode!=Pay::Natural});
        return true;
    }
    return false;
}
// Only the latest free leg can ease into a new turn. Never borrow from
// earlier placements or overwrite an adjusted span to make a turn fit.
template<class Owner>
bool Append(Path& L,int I,double Balance,bool Resting,const Owner& Host)
{
    if (I<0 || I>=Path::Max || I+1!=L.Count || L.TotalCm()>Balance) return false;
    const double Chord=L.LengthCm[I];
    if (I && Resting && L.Plain(I+1) && L.Beds[I-1] && !L.Beds[I-1]->Adjusted)
    {
        const auto Original=L.Beds[I-1];
        const double Paid=L.LengthCm[I-1];
        if (Host.BedSpan(L,I-1,Pay::Natural) && L.TotalCm()<=Balance &&
            Host.BedSpan(L,I,Pay::Natural) && L.TotalCm()<=Balance) return true;
        L.Beds[I-1]=Original;
        L.LengthCm[I-1]=Paid;
        L.Beds[I].reset();
        L.LengthCm[I]=Chord;
    }
    if (Host.BedSpan(L,I,Pay::Natural) && L.TotalCm()<=Balance) return true;
    // Near an obstacle or the end of a roll try a tighter fit, still
    // paying for every rise in the ground.
    L.LengthCm[I]=Chord;
    L.Beds[I].reset();
    return Host.BedSpan(L,I,Pay::Tighten) && L.TotalCm()<=Balance;
}

template<class Owner>
bool Adjust(Path& L,int I,double Before,bool Holding,const Owner& Host)
{
    if (I<0 || I>=L.Count || L.Count>Path::Max) return false;
    const double Wanted=L.LengthCm[I];
    if (!Host.BedSpan(L,I,Pay::Tighten)) return false;
    if (!Holding) return I+1<L.Count && Host.BedSpan(L,I+1,Pay::Tighten);
    return Wanted>Before ? L.LengthCm[I]>Before+1.e-6 : L.LengthCm[I]<Before-1.e-6;
}
}
