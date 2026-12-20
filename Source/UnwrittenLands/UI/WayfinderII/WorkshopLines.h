#pragma once

#if __has_include("../../Engineering/Spatial.h")
#include "../../Engineering/Spatial.h"
#else
#include "Spatial.h"
#endif

namespace WayfinderII::Jig
{
using namespace Ingenuity::Forge;
namespace Model=Ingenuity::Forge::Spatial;
enum class Trace { Axis,Socket,Blocked,Connected,Near,Limited,Pitch,Profile,Belt,Chain,Lead };

// A visible neighbour mark is not a visible stock outline. Require a
// projected piece of the profile itself above the placement legend.
inline bool BodyVisible(Trace Style,double X,double Y,double U,double V,double Width,double Bottom)
{
    return Style==Trace::Profile && X>=0 && X<Width && U>=0 && U<Width &&
        Y>=0 && Y<Bottom && V>=0 && V<Bottom && (X-U)*(X-U)+(Y-V)*(Y-V)>=1.;
}

// Live pull comes from the running network, never the preview force rating.
inline std::optional<double> Pull(const Model::Snapshot& S,Model::Id Rim)
{
    if (S.Read.Status==Model::Result::Available && Rim)
        for (int I=0;I<S.Installed.Routes;++I)
        {
            const auto& Path=S.Installed.Paths[I];
            for (int J=0;J<Path.Count;++J)
                if (Path.Wheel[J]==Rim) return S.TractionN[I];
        }
    return {};
}

// Project only the host-supplied local geometry. A stamp change discards
// the preview, including a replacement station with identical parts.
template<class Clear>
bool StockVisible(const Model::Snapshot& S,const Model::Proposal& Trial,Clear CanSee)
{
    if (!Trial.Ghost) return false;
    const auto& P=*Trial.Ghost;
    if (CanSee(P.Pos)) return true;
    // A keyed bore is deliberately occupied. Only use a rim witness for
    // an actual shaft joint in this proposal, never a free or unrelated part.
    if (P.PlateDevice()) return false;
    for (int I=0;I<Trial.Neighbours.Count;++I)
    {
        const auto& Contact=Trial.Neighbours.Items[I];
        const int J=S.Installed.Index(Contact.Other);
        if (J<0 || !Contact.Fit.Connected() ||
            (P.Type==Kind::Shaft)==(S.Installed.Parts[J].Type==Kind::Shaft)) continue;
        for (int N=0;N<8;++N)
        {
            const double A=N*Tau/8.;
            const auto Offset=P.Side()*std::cos(A)+P.Up()*std::sin(A);
            if (CanSee(P.Pos+Offset*(.94*P.Outside()))) return true;
        }
        break;
    }
    return false;
}

template<class Paint>
void Outline(const Part& PartShown,const Model::Ports& Ports,Paint Line)
{
    const auto& P=PartShown;
    auto Circle=[&](Vec Centre,double Radius,Trace Style,int Steps=32){
        Vec From=Centre+P.Side()*Radius;
        for (int I=1;I<=Steps;++I)
        {
            const double A=I*Tau/Steps;
            const auto To=Centre+(P.Side()*std::cos(A)+P.Up()*std::sin(A))*Radius;
            Line(From,To,Style);
            From=To;
        }
    };
    // The shaft's 3 cm radius gives subpixel chords with 32 segments
    // at the normal bench distance. Draw the real caps and sides instead.
    if (P.Type==Kind::Shaft)
    {
        const auto Half=P.Axis()*(.5*P.Length);
        Circle(P.Pos-Half,P.Outside(),Trace::Profile,12);
        Circle(P.Pos+Half,P.Outside(),Trace::Profile,12);
        for (auto Edge:{P.Side(),P.Up()})
            for (double Sign:{-1.,1.})
            {
                const auto Rim=P.Pos+Edge*(Sign*P.Outside());
                Line(Rim-Half,Rim+Half,Trace::Profile);
            }
    }
    else Circle(P.Pos,P.Outside(),Trace::Profile);
    // A circular limit alone conceals the selected tooth phase. Trace
    // individual radial tips and a longer reference at the first tooth.
    if (P.Type==Kind::Gear || P.Type==Kind::Sprocket)
    {
        const int N=P.Teeth.Count;
        if (N>=20 && N<=48) for (int I=0;I<N;++I)
        {
            const double A=P.Spin+Tau*I/N;
            const Vec Radial=P.Side()*std::cos(A)+P.Up()*std::sin(A);
            Line(P.Pos+Radial*(I ? P.Radius : P.Radius*.65),P.Pos+Radial*P.Outside(),
                I ? Trace::Profile : Trace::Pitch);
        }
    }
    const auto Span=P.Axis()*(P.Length*.5+4.);
    Line(P.Pos-Span,P.Pos+Span,Trace::Axis);
    for (int I=0;I<Ports.Count;++I)
    {
        const auto& Q=Ports.Items[I];
        if (Q.Type==Model::PortKind::Post)
        {
            Circle(Q.CentreCm,2.5,Q.Accessible ? Trace::Socket : Trace::Blocked);
            if (!Q.Accessible)
                Line(Q.CentreCm-P.Up()*3.,Q.CentreCm+P.Up()*3.,Trace::Blocked);
        }
        else Circle(Q.CentreCm,Q.RadiusCm,Q.Type==Model::PortKind::Bore ||
            Q.Type==Model::PortKind::Axle ? Trace::Socket : Trace::Pitch);
    }
}

template<class Paint>
bool Preview(const Model::Snapshot& S,const Model::Stamp& Seen,const Model::Proposal& P,Paint Line)
{
    if (S.Read.Status!=Model::Result::Available || S.Write.Status!=Model::Result::Available ||
        S.Seen!=Seen || (P.Key.Sequence && P.Key.Seen!=Seen)) return false;
    if (P.Ghost)
    {
        Outline(*P.Ghost,P.Sockets,Line);
        for (int I=0;I<P.Neighbours.Count;++I)
        {
            const auto& Contact=P.Neighbours.Items[I];
            const int Slot=S.Installed.Index(Contact.Other);
            if (Slot<0) continue;
            auto From=P.Ghost->Pos;
            auto To=S.Installed.Parts[Slot].Pos;
            const auto Style=Contact.Fit.Status==State::Good ? Trace::Connected :
                Contact.Fit.Status==State::Limited ? Trace::Limited :
                Contact.Fit.Status==State::Near ? Trace::Near : Trace::Blocked;
            if (Style==Trace::Connected) Line(From,To,Style);
            else
            {
                const auto Step=(To-From)*(1./9.);
                for (int J=0;J<9;J+=2) Line(From+Step*J,From+Step*(J+1),Style);
            }
            for (auto End:{From,To})
            {
                const auto X=P.Ghost->Side()*3.,Y=P.Ghost->Up()*3.;
                if (Style==Trace::Blocked)
                {
                    Line(End-X-Y,End+X+Y,Style);
                    Line(End-X+Y,End+X-Y,Style);
                }
                else
                {
                    Line(End-X,End+Y,Style);
                    Line(End+Y,End+X,Style);
                    if (Contact.Fit.Connected())
                    {
                        Line(End+X,End-Y,Style);
                        Line(End-Y,End-X,Style);
                    }
                }
            }
        }
    }
    if (P.Lead) for (int I=1;I<P.Lead->Tip;++I)
        Line(P.Lead->Path[I],P.Lead->Path[I+1],Trace::Lead);
    if (P.Path && P.Path->Valid)
    {
        const auto& Track=*P.Path;
        auto At=[&](int I){
            auto Q=Track.At(Track.Length*I/128.);
            return Vec{P.PlaneXcm,Q.Y,Q.Z};
        };
        auto Start=At(0);
        for (int I=1;I<=128;++I)
        {
            const auto Next=At(I);
            Line(Start,Next,!Track.Engaged ? Trace::Limited : Track.Links ? Trace::Chain : Trace::Belt);
            Start=Next;
        }
    }
    return true;
}
}
