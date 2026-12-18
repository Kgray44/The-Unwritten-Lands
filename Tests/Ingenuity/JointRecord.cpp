#include "../../Source/UnwrittenLands/Engineering/JointRecord.h"
#include <cstdio>
#include <cstdlib>

using namespace Ingenuity;

namespace
{
constexpr JointKey Key{{0x12345678,2,3,4},{5,6,7,8},{9,10,11,12},{13,14,15,16},
                       0x87654321u,0xabcd1234u,17,0x11223344u};

void Require(bool Ok,int Line)
{
    if (!Ok)
    {
        std::fprintf(stderr,"Joint record check failed at line %d\n",Line);
        std::exit(1);
    }
}
#define CHECK(Expression) Require((Expression),__LINE__)

void Seal(JointPayload& Bytes)
{
    JointDetail::Put(Bytes,220,JointDetail::Checksum(std::span(Bytes).first(220)));
}
}

int main()
{
    constexpr Identity Other{21,22,23,24};
    constexpr std::array<std::uint8_t,9> Vector{'1','2','3','4','5','6','7','8','9'};
    CHECK(JointDetail::Checksum(Vector)==0xcbf43926u);
    Machine Control;
    for (int I=0;I<4;++I) CHECK(Control.Command(Action::Snap));
    for (int I=0;I<4;++I) CHECK(Control.Command(Action::Open));
    for (int I=0;I<90;++I) CHECK(Control.Advance(Machine::Step));
    CHECK(Control.Advance(.5*Machine::Step) && Control.Debt>0. &&
          Control.Height>0. && Control.Height<Control.Top && Control.Speed>0.);
    JointPayload Bytes,Again;
    CHECK(EncodeJoint(Key,Control,Bytes));
    CHECK(Bytes.size()==224 && Bytes[4]==0x78 && Bytes[7]==0x12 && Bytes[20]==5 &&
          Bytes[36]==9 && Bytes[52]==13 && Bytes[68]==0x21 && Bytes[72]==0x34 &&
          Bytes[76]==17 && Bytes[80]==0x44 && Bytes[84]=='I');
    JointKey Read;
    Machine Resumed;
    CHECK(DecodeJoint(Bytes,Key.World,Key.Digest,Read,Resumed));
    CHECK(Read==Key && !Resumed.Meter.Water.Valid && Resumed.Debt==Control.Debt &&
          EncodeJoint(Read,Resumed,Again) && Again==Bytes);
    CHECK(Control.Advance(.5*Control.Step) && Resumed.Advance(.5*Resumed.Step));
    CHECK(Control.Command(Action::Close) && Resumed.Command(Action::Close));
    for (int I=0;I<60;++I) CHECK(Control.Advance(Control.Step) && Resumed.Advance(Resumed.Step));
    JointPayload Expected;
    CHECK(EncodeJoint(Key,Control,Expected) && EncodeJoint(Read,Resumed,Again) &&
          Expected==Again && Again!=Bytes);

    // Every rejection must preserve both output objects, including live meters.
    JointKey Guard=Key;
    Guard.Device=Other;
    const JointKey Prior=Guard;
    const double Flow=Resumed.Meter.Water.FlowM3s;
    auto Reject=[&](std::span<const std::uint8_t> Bad,Identity World=Key.World,
                    std::uint32_t Digest=Key.Digest)
    {
        CHECK(!DecodeJoint(Bad,World,Digest,Guard,Resumed));
        CHECK(Guard==Prior && Resumed.Meter.Water.Valid && Resumed.Meter.Water.FlowM3s==Flow);
        CHECK(EncodeJoint(Key,Resumed,Again) && Again==Expected);
    };
    Reject(Bytes,Other);
    Reject(Bytes,Key.World,Key.Digest^1u);
    Reject({});
    Reject(std::span(Bytes).first(223));
    std::array<std::uint8_t,225> Long{};
    std::copy(Bytes.begin(),Bytes.end(),Long.begin());
    Reject(Long);
    for (std::size_t Bit=0;Bit<Bytes.size()*8;++Bit)
    {
        auto Bad=Bytes;
        Bad[Bit/8]^=static_cast<std::uint8_t>(1u<<(Bit%8));
        Reject(Bad);
    }
    for (int At : {0,1,2,3})
    {
        auto Bad=Bytes;
        Bad[At]=255;
        Seal(Bad);
        Reject(Bad);
    }
    // Recompute the outer CRC to exercise every identity collision.
    for (int I=0;I<4;++I) for (int J=-1;J<I;++J)
    {
        JointKey Invalid=Key;
        Identity* Ids[]={&Invalid.World,&Invalid.Device,&Invalid.Left,&Invalid.Right};
        *Ids[I]=J<0 ? Identity{} : *Ids[J];
        CHECK(!EncodeJoint(Invalid,Control,Again) && Again==Expected);
        auto Bad=Bytes;
        for (int W=0;W<4;++W) JointDetail::Put(Bad,4+16*I+4*W,(*Ids[I])[W]);
        Seal(Bad);
        Reject(Bad,Invalid.World);
    }
    for (auto Authored : {0u,0x80000000u,0xffffffffu})
    {
        auto Invalid=Key;
        Invalid.Authored=Authored;
        CHECK(!EncodeJoint(Invalid,Control,Again) && Again==Expected);
        auto Bad=Bytes;
        JointDetail::Put(Bad,76,Authored);
        Seal(Bad);
        Reject(Bad);
    }

    Payload Inner;
    auto Splice=[&]()
    {
        auto Bad=Bytes;
        std::copy(Inner.begin(),Inner.end(),Bad.begin()+84);
        Seal(Bad);
        Reject(Bad);
    };
    CHECK(Encode(Control,Other,Key.Device,Inner));
    Splice();
    CHECK(Encode(Control,Key.World,Other,Inner));
    Splice();
    CHECK(Encode(Control,Key.World,Key.Device,Inner));
    Inner[39]=5;
    Splice(); // invalid inner checksum
    RecordDetail::Put(Inner,RecordDetail::ChecksumAt,RecordDetail::Checksum(Inner));
    Splice(); // two correct checksums, impossible gate
    Machine Invalid=Control;
    Invalid.Gate=5;
    CHECK(!EncodeJoint(Key,Invalid,Again) && Again==Expected);

    // The wrapper compares the returned ordering with the live bay layout.
    auto Reversed=Key;
    std::swap(Reversed.Left,Reversed.Right);
    Reversed.Digest=Reversed.Recipe=Reversed.BayHash=0;
    CHECK(Control.Command(Action::Brake));
    for (int I=0;I<4;++I) CHECK(Control.Command(Action::Remove));
    CHECK(EncodeJoint(Reversed,Control,Again) &&
          DecodeJoint(Again,Reversed.World,0,Read,Resumed) && Read==Reversed &&
          Read.Left==Key.Right && Read.Right==Key.Left && Resumed.Parts==0 &&
          Resumed.Height==Control.Height && Resumed.Tanks.UpperM3==Control.Tanks.UpperM3);
    std::puts("PASS 224-byte joint record, 1792 bit flips, identity, integrity, lift continuation and packed stores");
}
