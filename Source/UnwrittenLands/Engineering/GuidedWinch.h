#pragma once
#include "Forge.h"

namespace Ingenuity::Forge
{
// A guided, single-fall attachment on the existing motor train. One
// 4 mm line, 8 cm usable face, single layer and two dead turns. Gear
// ratios include direction. Axles and the fitted drum already supply J.
struct GuidedWinch
{
    static constexpr double Gravity=9.80665,BrakeNm=10.,RatingN=120.;
    int Drum=-1,Load=-1,Limit=-1,Bed=-1;
    double Kg=0.,PitchM=0.,PerRad=0.,Efficiency=1.,MaxM=0.,RollerM=0.;
    const char* Note="Fit a drum and a guided load";
    bool Coupled() const {return PerRad!=0.;}
    double Weight() const {return Kg*Gravity;}
    double Inertia() const {return Kg*PerRad*PerRad;}
    double Reflected(bool Up) const {return Weight()*PerRad*(Up ? 1./Efficiency : Efficiency);}
    bool Touches(double Height,bool WasPressed) const
    {
        return Limit>=0 && Height>=RollerM-(WasPressed ? .006 : 0.);
    }

    bool OnBed(double Height,bool WasPressed) const
    {
        return Bed>=0 && MaxM>0. && Height<=(WasPressed ? .006 : 0.);
    }
    static void AtRest(Layout& L)
    {
        const Part* Shoe=nullptr;
        const Part* Spool=nullptr;
        for (int I=0;I<L.Count;++I)
        {
            const auto& P=L.Parts[I];
            if (P.Type==Kind::Drum) Spool=&P;
            if (P.Type==Kind::Load) Shoe=&P;
        }
        for (int I=0;I<L.Count;++I)
        {
            auto& P=L.Parts[I];
            P.Pressed=P.BedRoller() && Shoe && Spool && RopeSeat(*Spool,*Shoe) && BedSeat(*Shoe,P);
        }
    }

    // Sweep the moving shoe through the entire track, including the
    // guide's rope exit. The rear spindle and the outlet itself are
    // intentional contacts. Check jacket segments, not just their posts.
    bool Clear(const Layout& L) const
    {
        const auto& S=L.Parts[Load];
        const auto& D=L.Parts[Drum];
        const double Lug=Bed>=0 ? 1.5 : 0.;
        const double Bottom=S.Pos.Z-8.,Top=S.Pos.Z+MaxM*100.+8.;
        auto Box=[&](Vec A,Vec B,double Pad)
        {
            const Vec V=B-A;
            double Lo=0.,Hi=1.;
            return WireDetail::Clip(A.X-S.Pos.X,V.X,5.+Pad,Lo,Hi) &&
                WireDetail::Clip(A.Y-S.Pos.Y-Lug,V.Y,8.+Lug+Pad,Lo,Hi) &&
                WireDetail::Clip(A.Z-.5*(Top+Bottom),V.Z,.5*(Top-Bottom)+Pad,Lo,Hi);
        };
        for (int I=0;I<L.Count;++I)
        {
            if (I==Load || I==Drum || I==Limit || I==Bed) continue;
            const auto& P=L.Parts[I];
            const double Half=.5*P.Length;
            const auto V=P.Axis()*Half;
            if (P.Axis().X>.999999)
            {
                if (std::abs(P.Pos.X-S.Pos.X)>Half+5.) continue;
                if (std::abs(P.Pos.Y-S.Pos.Y-Lug)<=8.+Lug+P.Outside() &&
                    P.Pos.Z+P.Outside()>=Bottom && P.Pos.Z-P.Outside()<=Top) return false;
            }
            else if (Box(P.Pos-V,P.Pos+V,P.Outside())) return false;
        }
        for (int I=0;I<L.Wires;++I)
        {
            WireDetail::Lead Wire;
            const auto& W=L.Cables[I];
            const int A=L.Index(W.A),B=L.Index(W.B);
            if (A<0 || B<0 || !Wire.Set(L.Parts[A],L.Parts[B],W)) return false;
            for (int J=0;J<=Wire.Tip;++J)
            {
                if (Box(Wire.Path[J],Wire.Path[J+1],Wire.JacketCm)) return false;
                double Lo=0.,Hi=1.;
                const Vec A0=Wire.Path[J]-S.Pos,V=Wire.Path[J+1]-Wire.Path[J];
                const double Half=.5*(D.Pos.Z-S.Pos.Z);
                if (WireDetail::Clip(A0.X,V.X,1.2+Wire.JacketCm,Lo,Hi) &&
                    WireDetail::Clip(A0.Y,V.Y,1.2+Wire.JacketCm,Lo,Hi) &&
                    WireDetail::Clip(A0.Z-Half,V.Z,Half,Lo,Hi)) return false;
            }
        }
        // Conservatively reserve the face for the guide. The starter's
        // existing pulley drive is behind it on a separate plane.
        for (int I=0;I<L.Routes;++I)
        {
            const auto& P=L.Paths[I];
            const int Rim=L.Index(P.Wheel[0]);
            if (Rim<0 || std::abs(L.Parts[Rim].Pos.X-S.Pos.X)<10.) return false;
        }
        return true;
    }
    static bool FitsTravel(const Layout& L)
    {
        GuidedWinch H;
        for (int I=0;I<L.Count;++I)
        {
            const auto K=L.Parts[I].Type;
            if (K==Kind::Drum) H.Drum=I;
            if (K==Kind::Load) H.Load=I;
            if (K==Kind::Limit) (L.Parts[I].BedRoller() ? H.Bed : H.Limit)=I;
        }
        if (H.Load<0 || H.Drum<0) return true;
        const auto& D=L.Parts[H.Drum];
        const auto& S=L.Parts[H.Load];
        if (!RopeSeat(D,S)) return true;
        H.MaxM=.01*(D.Pos.Z-S.Pos.Z-D.Radius-12.);
        if (H.Bed>=0 && !BedSeat(S,L.Parts[H.Bed])) H.Bed=-1;
        return H.Clear(L);
    }
    template<class Network>
    bool Build(const Layout& L,const Network& T)
    {
        for (int I=0;I<L.Count;++I)
        {
            const auto K=L.Parts[I].Type;
            if (K<Kind::Drum) continue;
            int& Slot=K==Kind::Drum ? Drum : K==Kind::Load ? Load : L.Parts[I].BedRoller() ? Bed : Limit;
            if (Slot>=0 || !L.Parts[I].Fits()) {Note="Check hoist components";return false;}
            Slot=I;
        }
        if (Drum<0 || Load<0) return true;
        const auto& D=L.Parts[Drum];
        const auto& S=L.Parts[Load];
        if (!RopeSeat(D,S)) {Note="Align the load under either drum tangent";return true;}
        Kg=S.PayloadKg;
        PitchM=.01*D.BarrelCm;
        MaxM=std::min(18.*Tau*PitchM,.01*(D.Pos.Z-S.Pos.Z-D.Radius-12.));
        if (Limit>=0 && LimitSeat(S,L.Parts[Limit]))
        {
            RollerM=.01*(L.Parts[Limit].Pos.Z-S.Pos.Z-12.);
            if (RollerM>MaxM) Limit=-1;
        }
        else Limit=-1;
        if (Bed>=0 && !BedSeat(S,L.Parts[Bed])) Bed=-1;
        if (!Clear(L)) {Note="Clear the lifting path";return false;}
        if (T.Mount[Drum]<0 || !T.Supported[T.Mount[Drum]] || !T.Output[Drum] || T.Ratios[Drum]==0.)
        {
            Note="Connect the drum to a supported motor shaft";
            return T.Ratios[Drum]==0.;
        }
        Efficiency=T.Efficiency[Drum]*.96;
        if (!(Weight()<=RatingN && Weight()*PitchM<=BrakeNm && Efficiency>0. && Efficiency<=1.))
        {Note="Exceeds rope or holding brake";return false;}
        PerRad=T.Ratios[Drum]*std::copysign(PitchM,S.Pos.Y-D.Pos.Y);
        Note="Ready to lift";
        return true;
    }
};
}
