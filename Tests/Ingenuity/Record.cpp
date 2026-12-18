#include "../../Source/UnwrittenLands/Engineering/Record.h"
#include <cstdio>
#include <cstdlib>

using namespace Ingenuity;

static void Check(bool Pass, const char* Reason)
{
    if (!Pass)
    {
        std::fprintf(stderr,"FAIL: %s\n",Reason);
        std::exit(1);
    }
}

int main()
{
    constexpr Identity World{0x12345678,2,3,4}, Structure{5,6,7,0xabcdef01};
    Machine M;
    for (int I=0; I<4; ++I)
        Check(M.Command(Action::Snap) && M.Command(Action::Remove) && M.Command(Action::Snap),"assembly");
    Check(M.Command(Action::Shift) && M.Command(Action::WindClutch),"shift and engage");
    for (int I=0; I<4; ++I) Check(M.Command(Action::Open),"open gate");
    for (int Mode=Lift; Mode<=Lamp; ++Mode)
    {
        if (Mode!=Lift) Check(M.Command(Action::Select),"switch service");
        for (int I=0; I<60; ++I) Check(M.Advance(Machine::Step,8.),"advance");
    }
    Check(M.Advance(.4,8.) && M.Debt>Machine::Step && M.Height>0. && M.LightJ>0. &&
          M.Cell.StoredJ>0. && M.WindJ>0. && M.Meter.Water.Valid,"nontrivial state with work pending");
    Payload Bytes, Again;
    Check(Encode(M,World,Structure,Bytes),"encode");
    Check(Bytes.size()==136 && Bytes[6]==0x78 && Bytes[9]==0x12 && Bytes[37]==0xab,"wire order");
    Machine Restored;
    Check(DecodeBytes(Bytes,World,Structure,Restored) && !Restored.Meter.Water.Valid &&
          Encode(Restored,World,Structure,Again) && Bytes==Again,"exact round trip, stale meter cleared");
    for (int I=0; I<600; ++I)
    {
        const double Wind=I<300 ? 5. : 0.;
        Check(M.Advance(Machine::Step,Wind) && Restored.Advance(Machine::Step,Wind),"resume");
    }
    Payload Control;
    Check(Encode(M,World,Structure,Control) && Encode(Restored,World,Structure,Again) &&
          Control==Again && Control!=Bytes,"deterministic continuation");

    Check(!Decode(Bytes,{},Structure,Restored) && !Decode(Bytes,World,{},Restored) &&
          !Decode(Bytes,Structure,World,Restored) &&
          !Decode(Bytes,World,Identity{5,6,7,8},Restored),"identity");
    std::array<std::uint8_t,137> Long{};
    std::copy(Bytes.begin(),Bytes.end(),Long.begin());
    Check(!DecodeBytes(std::span(Bytes).first(135),World,Structure,Restored) &&
          !DecodeBytes(Long,World,Structure,Restored),"short and trailing data");
    for (std::size_t Bit=0; Bit<Bytes.size()*8; ++Bit)
    {
        auto Damaged=Bytes;
        Damaged[Bit/8]^=static_cast<std::uint8_t>(1u<<(Bit%8));
        Check(!Decode(Damaged,World,Structure,Restored),"single bit corruption");
    }
    // Recompute CRC after changing fields to exercise semantic rejection.
    auto Reject=[&](Payload Bad)
    {
        RecordDetail::Put(Bad,RecordDetail::ChecksumAt,RecordDetail::Checksum(Bad));
        Check(!Decode(Bad,World,Structure,Restored),"unsupported or impossible record");
    };
    for (int At : {0,4,5,38,39,40,41,42,43})
    {
        auto Bad=Bytes;
        Bad[At]=255;
        Reject(Bad);
    }
    auto Bad=Bytes;
    RecordDetail::Put(Bad,44,std::bit_cast<std::uint64_t>(.9)); // mass mismatch
    Reject(Bad);
    Bad=Bytes;
    RecordDetail::Put(Bad,60,std::bit_cast<std::uint64_t>(0.)); // missing energy
    Reject(Bad);
    Bad=Bytes;
    RecordDetail::Put(Bad,76,std::bit_cast<std::uint64_t>(std::numeric_limits<double>::quiet_NaN()));
    Reject(Bad);
    Check(Encode(Restored,World,Structure,Again) && Again==Control,"no mutation on decode failure");
    M.Gate=5;
    Check(!Encode(Restored,{},Structure,Again) && !Encode(Restored,World,{},Again) &&
          !Encode(M,World,Structure,Again) && Again==Control,"no mutation on encode failure");
    Machine Isolated;
    Isolated.Debt=.4;
    Check(!Encode(Isolated,World,Structure,Again) && Again==Control,"inert pending work rejected");
    Check(Isolated.Advance(0.) && Isolated.Debt==0. && Isolated.Command(Action::Snap),
          "isolated rest settles a pending interval without locking controls");
    std::puts("PASS 136 bytes, 1088 one-bit corruptions, identity, schema, bounds and exact continuation");
}
