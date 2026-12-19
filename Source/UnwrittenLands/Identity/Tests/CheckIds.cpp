#if defined(IW_CHECK_IDS)
#include "../FittingIds.h"
#include "../GuestFit.h"
#include <cassert>
#include <cstdio>

// Offline test of the same codec used by the profile, authority and remote clients.
int main()
{
    using namespace Identity;
    V1::FIds First{}, Received{};
    assert(V1::Pack(First)==0x08000000u && V1::Coverage(First)==7);
    assert(!V1::ReadDetail(V1::Unselected,Received));
    Received[TrailPack]=1;
    assert(V1::ReadDetail(0,Received) && !Received[TrailPack]);
    FGuestFit Pending;
    using Stage=FGuestFit::EState;
    constexpr std::uint32_t Wren=0x08000000u, WithPack=Wren|(1u<<20);
    assert(Pending.Observe(0.,false)==Stage::Current);
    Pending.Submit(WithPack,1.);
    assert(Pending.Observe(1.1,true)==Stage::Applying);
    assert(!Pending.Refuse(Wren));
    assert(Pending.Observe(1.4,false)==Stage::Applying);
    assert(Pending.Observe(1.5,true)==Stage::Current);
    assert(!Pending.Refuse(WithPack));
    assert(Pending.Observe(1.6,false)==Stage::SavedOnly);
    assert(Pending.Observe(1.7,true)==Stage::Current);
    Pending.Submit(Wren,2.);
    assert(Pending.Refuse(Wren));
    assert(Pending.Observe(2.1,false)==Stage::SavedOnly);
    Pending.Submit(Wren,3.);
    assert(Pending.Observe(3.5,false)==Stage::Applying);
    assert(Pending.Observe(11.,false)==Stage::Applying);
    assert(Pending.Observe(12.,true)==Stage::Current);
    unsigned Masks=0, Choices=0;
    for (;;)
    {
        const auto Code=V1::Pack(First);
        assert(Code && V1::Unpack(Code,Received));
        for (int I=0; I<Count; ++I) assert(First[I]==Received[I]);
        for (int I=0; I<Count; ++I)
        {
            if (Available[I]>V1::Mask[I]) continue;
            const auto Bad=Code | (std::uint32_t(V1::Mask[I])<<V1::Shift[I]);
            assert(!V1::Unpack(Bad,Received) && V1::Pack(Received)==Code);
        }
        V1::FIds Remote{};
        assert(V1::ReadDetail(V1::Detail(First),Remote));
        for (auto I:{Face,Footwear,Mantle,Hat,Brows,TrailPack}) assert(Remote[I]==First[I]);
        assert(Remote[Cut]==(First[Cut]==3 ? 3 : 0));
        for (auto I:{Skin,Eyes,Hair,Coat}) assert(!Remote[I]);
        if (!First[TrailPack])
        {
            unsigned Old=(1u<<27)|(unsigned(First[Brows])<<16);
            for (int I=Skin; I<=Hat; ++I) Old|=unsigned(First[I])<<(3*I);
            assert(Code==Old);
        }
        const auto Mask=V1::Coverage(First);
        assert(bool(Mask&1)==!First[Coat]);
        assert(bool(Mask&2)==(First[Footwear]!=1));
        assert(bool(Mask&4)==(First[Mantle]!=1));
        Masks|=1u<<Mask;
        ++Choices;
        int I=0;
        for (; I<Count && ++First[I]==Available[I]; ++I) First[I]=0;
        if (I==Count) break;
    }
    assert(Masks==255);
    for (unsigned Version=0; Version<32; ++Version)
        assert(V1::Unpack(Version<<27,Received)==(Version==1));
    for (int I=0; I<Count; ++I)
        for (int Value=Available[I]; Value<256; ++Value)
        {
            V1::FIds Invalid{};
            Invalid[I]=static_cast<std::uint8_t>(Value);
            assert(!V1::Pack(Invalid));
        }
    unsigned Accepted=0;
    for (unsigned Value=0; Value<65536; ++Value)
    {
        if (!V1::ReadDetail(static_cast<std::uint16_t>(Value),Received)) continue;
        assert(V1::Detail(Received)==Value);
        ++Accepted;
    }
    assert(Accepted==2u*Available[Face]*Available[Footwear]*Available[Mantle]*Available[Hat]*Available[Brows]*Available[TrailPack]);
    std::printf("IW01 PASS %u combinations, all layer masks, %u valid detail words of 65536\n",Choices,Accepted);
}
#endif
