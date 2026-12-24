#pragma once
#include <algorithm>
#include <cmath>

namespace Compass::Folio
{
enum class ReadingFace { Utility, Book, Script };
inline double SafeTextScale(double requested)
{
    return std::isfinite(requested)?std::clamp(requested,1.,1.6):1.;
}
inline int ScaledPoints(int base,double requested)
{
    return int(std::lround(double(std::clamp(base,9,72))*SafeTextScale(requested)));
}
inline ReadingFace ReadingRole(int base,bool editorial)
{
    return editorial&&base>=13?ReadingFace::Book:ReadingFace::Utility;
}
inline ReadingFace AdmittedFace(ReadingFace requested,bool highContrast,bool bookAvailable,bool scriptAvailable)
{
    if(highContrast)return ReadingFace::Utility;
    if(requested==ReadingFace::Book&&!bookAvailable)return ReadingFace::Utility;
    if(requested==ReadingFace::Script&&!scriptAvailable)return ReadingFace::Utility;
    return requested;
}
// Same total reserved horizontal span as the old single separator. Binding
// art takes a little of the existing padding, never changes column allocation.
struct LeafGutter { double Art=1.,EachSide=0.;double Width()const{return Art+2.*EachSide;} };
inline LeafGutter BindingGutter(double originalPadding)
{
    const double pad=std::isfinite(originalPadding)?std::max(0.,originalPadding):0.;
    const double art=std::min(5.,1.+2.*pad);
    return {art,std::max(0.,pad-(art-1.)*.5)};
}
}
