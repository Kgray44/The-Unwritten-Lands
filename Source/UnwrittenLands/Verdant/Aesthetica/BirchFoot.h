#pragma once
#include "Verdant/Arbor/BirchCollar.h"
#include "RootSheet.h"

// Separate fresh 302 trial. Requires the V3 Trio batch and original A63
// payload, immediately after certified emission and before native packing.
// Do not pass a previously coloured mesh or a catalogue or fallen tree.
namespace Verdant::Aesthetica::BirchFoot
{
namespace C=RootCollar;
inline constexpr unsigned Revision=1;

// Preserve Arbor's source modulation, including directional bark variation.
// Move only the bottom of its brown-to-paper transition with actual clearance.
// Fold back to the original gradient before every grip. The root crown and
// the shaft use the same field even where their ribbon lengths disagree.
inline C::RGB Colour(const C::Palette& palette,C::RGB pigment,double nz,double z,
                     double gap,double scale,double east,double north)
{
    const double lift=std::clamp(gap/scale-z,-.16,.16);
    const double change=(C::Ease(.10,1.53,z+lift)-C::Ease(.10,1.53,z))*
        (1.-C::Ease(.19,.55,z))*(.94+.09*nz)*palette.Support;
    constexpr C::RGB difference{.458-.132,.396-.086,.318-.060};
    for (unsigned j=0;j<3;++j)
        pigment[j]=std::clamp(pigment[j]+difference[j]*change,0.,1.);
    return palette.Tone(pigment,gap,east,north);
}

// Owner checks the exact ground, immutable texture binding and uncut pad
// in current(). Reject incomplete input. On any decline discard the private
// section, including all partially tinted scratch, and retain the old front.
template<unsigned BasalRevision=0,class Source,class Batch,class Mesh,class Reader,class Validate>
std::optional<C::Receipt> Paint(const Source& src,const Batch& batch,unsigned index,unsigned level,
    Mesh& mesh,const Reader& read,const Validate& current)
{
    const auto binding=read.Binding;
    if (level>3 || level!=mesh.Lod || !binding.Valid() ||
        !batch.Matches(batch.Key,index,mesh.Id,mesh.Key) || batch.Binding(index)!=2u ||
        !batch.BirchAt(index)) return {};
    const auto& row=batch.Rows[index];
    const auto& t=row.Tree;
    const auto live=[&](){return src.Current(batch.Key)==true && current(batch.Key,binding,row)==true;};
    if (!live() || t.Form!=302 || !row.Solid ||
        !(t.Scale>=.9 && t.Scale<=1.06 && t.Yaw>=0. && t.Yaw<360. &&
          row.Grade>=0. && row.Grade<=.52 && row.RootM==1.15*t.Scale &&
          std::abs(t.X)<=1022.75 && std::abs(t.Y)<=1022.75)) return {};
    C::Receipt result{t.Id,mesh.Key,binding.Generation,level,0,0};
    const auto site=src.Land.Sample(t.X,t.Y);
    if (!site || !(std::abs(site->ElevationM-t.Z)<=.0001 && site->BankM>0. && site->CoastM>0. &&
          site->Soil>=0. && site->Soil<=1. && site->Bedrock>=0. && site->Bedrock<=1. &&
          site->Moisture>=0. && site->Moisture<=1.)) return {};
    if (site->BankM>2.4+row.RootM && site->CoastM>5.+row.RootM && site->ElevationM>2.5)
    {
        const auto field=C::Read(t.X,t.Y,[&](int x,int y){return read(batch.Key,binding.Generation,x,y);});
        if (!field) return {};
        const auto p=C::Prepare(*field,site->Moisture,site->Soil,site->Bedrock);
        if (p.Support>0.)
        {
            static_assert(Arbor::BirchModel::Revision==63 && Arbor::BirchCollar::Revision==6501);
            static_assert(BasalRevision==0 || BasalRevision==6501);
            if constexpr (BasalRevision==6501)
            {
                // A fresh raw A63 only. Do this once, after every soil veto.
                if (!Arbor::BirchCollar::Apply(*batch.BirchAt(index),63u,mesh)) return {};
            }
            // A63: twenty shaft sections, seven five-ring roots through L2.
            // Check exact wrap pairs before changing the shared point.
            constexpr unsigned shaft[]{21,11,8,5},foot[]{9,7,5,0};
            const unsigned width=shaft[level],root=foot[level],start=20*width;
            if (mesh.Vertices.size()<start+35*root) return {};
            const double yaw=t.Yaw*.017453292519943295,c=std::cos(yaw),s=std::sin(yaw);
            C::Faces cache;
            const auto ring=[&](unsigned offset,unsigned count)
            {
                const auto& a=mesh.Vertices[offset];
                auto& b=mesh.Vertices[offset+count-1];
                if (!(a.U==0.f && b.U==1.f && a.V==b.V && a.X==b.X && a.Y==b.Y && a.Z==b.Z &&
                      a.NZ==b.NZ && a.R==b.R && a.G==b.G && a.B==b.B && b.A==0.f)) return false;
                for (unsigned j=0;j+1<count;++j)
                {
                    auto& v=mesh.Vertices[offset+j];
                    const double x=.01*v.X,y=.01*v.Y,z=.01*v.Z;
                    if (!(z>=-.56 && z<.56 && x*x+y*y<=1. && std::abs(v.NZ)<=1. &&
                          v.A==0.f && v.U>=0.f && v.U<1.f &&
                          v.R>=0.f && v.R<=1.f && v.G>=0.f && v.G<=1.f && v.B>=0.f && v.B<=1.f))
                        return false;
                    const double e=x*t.Scale,n=y*t.Scale;
                    const auto h=cache.Floor(src.Land,t.X,t.Y,t.X+c*e-s*n,t.Y+s*e+c*n);
                    if (!h || !(std::abs(*h-t.Z)<=.52*t.Scale+.0001)) return false;
                    // A65 neutralizes root pigment only. Leave physical normals intact.
                    const double tintZ=BasalRevision==6501 && offset>=start ? 0. : double(v.NZ);
                    const auto rgb=Colour(p,{v.R,v.G,v.B},tintZ,z,t.Z+z*t.Scale-*h,t.Scale,e,n);
                    v.R=float(rgb[0]); v.G=float(rgb[1]); v.B=float(rgb[2]);
                }
                b.R=a.R;b.G=a.G;b.B=a.B;
                result.Vertices+=count;
                return true;
            };
            for (unsigned j=0;j<4;++j) if (!ring(j*width,width)) return {};
            if (root) for (unsigned j=0;j<35;++j) if (!ring(start+j*root,root)) return {};
            result.Planes=cache.Count;
        }
    }
    if (!live()) return {};
    return result;
}
}
