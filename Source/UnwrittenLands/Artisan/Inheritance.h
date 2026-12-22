#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <limits>
namespace Artisan
{
struct HarpString{std::uint64_t Id=0;double LengthM=0,TensionN=0,LinearKgM=0,DiameterM=0,DampingPerSecond=0;};
inline double Fundamental(const HarpString& S)
{
    const auto In=[](double x,double lo,double hi){return std::isfinite(x)&&x>=lo&&x<=hi;};
    if(!S.Id||!In(S.LengthM,.1,4)||!In(S.TensionN,1,1000)||!In(S.LinearKgM,.0001,.1)||
       !In(S.DiameterM,.0002,.02)||!In(S.DampingPerSecond,.05,20))return 0;
    return std::sqrt(S.TensionN/S.LinearKgM)/(2*S.LengthM);
}
struct HarpAir{double CrosswindMs=0,AlongWindMs=0,Exposure=0;};
struct HarpState{
    bool Valid=false;
    std::array<double,8> Amplitude{},FrequencyHz{};
    // Dimensionless squared envelope, not mechanical or acoustic joules.
    double Energy()const {double E=0;for(auto A:Amplitude)E+=A*A;return E;}
};
inline HarpState AdvanceHarp(const HarpString& S,const HarpState& Before,HarpAir A,double Dt)
{
    const auto F=Fundamental(S);
    if(!F||!std::isfinite(A.CrosswindMs)||std::abs(A.CrosswindMs)>50||!std::isfinite(A.AlongWindMs)||
       std::abs(A.AlongWindMs)>50||!std::isfinite(A.Exposure)||A.Exposure<0||A.Exposure>1||
       !std::isfinite(Dt)||Dt<=0||Dt>.25)return {};
    HarpState R;R.Valid=true;
    const auto Wind=std::abs(A.CrosswindMs)*A.Exposure;
    // Authored broad excitation around illustrative shedding frequency;
    // tuning is independent of wind. Bounded audio envelope, not CFD.
    const auto Aeolian=.2*Wind/S.DiameterM;
    const auto Drive=std::clamp(Wind/12.,0.,1.);
    for(std::size_t I=0;I<R.Amplitude.size();++I){
        const auto N=double(I+1);R.FrequencyHz[I]=F*N;
        const auto Prior=Before.Amplitude[I];
        if(!std::isfinite(Prior)||Prior<0||Prior>1)return {};
        const auto Relative=(Aeolian-R.FrequencyHz[I])/std::max(30.,R.FrequencyHz[I]);
        const auto Target=Drive*std::exp(-Relative*Relative*.8)/std::sqrt(N);
        const auto Blend=1-std::exp(-S.DampingPerSecond*Dt*std::sqrt(N));
        R.Amplitude[I]=std::clamp(Prior+(Target-Prior)*Blend,0.,1.);
    }
    return R;
}
// A deliberately small public projection. Private notes, location, media,
// world and inventory grants are not representable in the returned type.
struct MakerPattern
{
    std::uint64_t Id=0,Revision=0,Author=0;
    std::int32_t LengthMm=0,RadiusMm=0,ToleranceMm=0;
    std::uint64_t PrivateNote=0,PrivateLocation=0,PrivateMedia=0;
};
struct SharedPattern
{
    bool Valid=false;
    std::uint64_t Id=0,Revision=0,Author=0;
    std::int32_t LengthMm=0,RadiusMm=0,ToleranceMm=0;
};
inline SharedPattern SharePattern(const MakerPattern& P,bool Consent)
{
    if(!Consent||!P.Id||!P.Revision||P.LengthMm<=0||P.LengthMm>20000||P.RadiusMm<=0||
       P.RadiusMm>1000||P.ToleranceMm<0||P.ToleranceMm>P.RadiusMm)return {};
    return {true,P.Id,P.Revision,P.Author,P.LengthMm,P.RadiusMm,P.ToleranceMm};
}
enum class HistoryEvent : std::uint8_t {Made,Installed,Repaired,Reused,Retired,Consumed};
struct HistoryOrder
{
    std::uint64_t World=0,Item=0,Sequence=0;HistoryEvent Event=HistoryEvent::Made;std::uint64_t Parent=0;
    bool operator==(const HistoryOrder&)const=default;
};
struct History
{
    std::uint64_t World=0,Id=0,LastSequence=0,Collapsed=0;
    bool Protected=false;
    std::array<HistoryOrder,16> Entries{};
    std::size_t Count=0;
};
struct HistoryProposal{bool Valid=false,Replay=false;History State{};};
inline HistoryProposal Remember(const History& H,const HistoryOrder& R,bool Authorized)
{
    if(!Authorized||!H.World||!H.Id||H.Count>H.Entries.size()||R.World!=H.World||R.Item!=H.Id||
       !R.Sequence||R.Parent==H.Id||static_cast<unsigned>(R.Event)>static_cast<unsigned>(HistoryEvent::Consumed)||
       (H.Protected&&R.Event==HistoryEvent::Consumed))return {};
    std::uint64_t Last=0;
    for(std::size_t I=0;I<H.Count;++I){
        const auto& V=H.Entries[I];
        if(V.World!=H.World||V.Item!=H.Id||!V.Sequence||V.Sequence<=Last||V.Parent==H.Id||
           static_cast<unsigned>(V.Event)>static_cast<unsigned>(HistoryEvent::Consumed)||
           (V.Event==HistoryEvent::Consumed&&I+1<H.Count))return {};
        Last=V.Sequence;
    }
    if(H.LastSequence!=Last)return {};
    if(R.Sequence==Last&&H.Count&&R==H.Entries[H.Count-1])return {true,true,H};
    if(R.Sequence<=Last||(H.Count&&H.Entries[H.Count-1].Event==HistoryEvent::Consumed))return {};
    auto N=H;
    if(N.Count==N.Entries.size()){
        if(N.Protected||N.Collapsed==std::numeric_limits<std::uint64_t>::max())return {};
        // Preserve the first origin record, collapse the oldest non-origin
        // milestone count. Individual pinned memories are Core-owned.
        for(std::size_t I=1;I+1<N.Count;++I)N.Entries[I]=N.Entries[I+1];
        --N.Count;++N.Collapsed;
    }
    N.Entries[N.Count++]=R;N.LastSequence=R.Sequence;
    return {true,false,N};
}
}
