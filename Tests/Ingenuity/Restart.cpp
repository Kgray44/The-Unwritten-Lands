// Run as two separate processes with the same private directory.
// No access to Unreal profiles, Waymarks or Homestead data.
#include "../../Source/UnwrittenLands/Engineering/Record.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string_view>

using namespace Ingenuity;

namespace
{
constexpr Identity World{1,2,3,4}, Device{5,6,7,8};

bool Advance(Machine& M,int Steps)
{
    for (int N=0;N<Steps;++N)
        if (!M.Advance(M.Step) || !M.Valid()) return false;
    return true;
}

bool Start(Machine& M)
{
    for (int N=0;N<4;++N) if (!M.Command(Action::Snap)) return false;
    for (int N=0;N<4;++N) if (!M.Command(Action::Open)) return false;
    // Lift, charge, begin a cut, then stop halfway between two fixed steps.
    if (!Advance(M,120) || !M.Command(Action::Select) || !Advance(M,360)) return false;
    for (int N=0;N<4;++N) if (!M.Command(Action::Close)) return false;
    for (int N=0;N<3;++N) if (!M.Command(Action::Select)) return false;
    return Advance(M,43) && M.Advance(.5*M.Step) && M.Debt>0. &&
        M.Height>0. && M.Cell.StoredJ>0. && M.Mode==Saw && M.Tool.WorkJ()>0.;
}

bool Finish(Machine& M,Payload& Result)
{
    const double Cut=M.Tool.WorkJ();
    if (!M.Advance(.5*M.Step) || M.Tool.WorkJ()<=Cut || !Advance(M,60)) return false;
    if (!M.Command(Action::Brake)) return false;
    for (int I=0;I<4;++I) if (!M.Command(Action::Remove)) return false;
    if (!M.Advance(600.) || M.Parts!=0 || !M.Quiet()) return false;
    for (int I=0;I<4;++I) if (!M.Command(Action::Snap)) return false;
    for (int I=0;I<3;++I) if (!M.Command(Action::Select)) return false;
    const double Upper=M.Tanks.UpperM3;
    return Advance(M,60) && M.Tanks.UpperM3>Upper && Encode(M,World,Device,Result);
}
}

int main(int Count,char** Args)
{
    if (Count!=3)
    {
        std::fputs("Usage: Restart write|read private-test-directory\n",stderr);
        return 2;
    }
    const std::filesystem::path Folder(Args[2]);
    const auto Path=Folder/"device.bin";
    const std::string_view Phase(Args[1]);
    Payload Bytes;
    if (Phase=="write")
    {
        Machine A;
        if (!Start(A) || !Encode(A,World,Device,Bytes) ||
            !std::filesystem::create_directory(Folder)) return 1;
        std::ofstream File(Path,std::ios::binary);
        File.write(reinterpret_cast<const char*>(Bytes.data()),Bytes.size());
        File.close();
        if (!File) return 1;
        std::printf("Checkpoint %zu bytes, %.6f J stored, %.6f J cut\n",Bytes.size(),A.Cell.StoredJ,A.Tool.WorkJ());
        return 0;
    }
    if (Phase!="read") return 2;
    std::ifstream File(Path,std::ios::binary);
    if (!File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()) ||
        File.peek()!=std::char_traits<char>::eof() || File.bad()) return 1;
    Machine Loaded,Control;
    Payload Continued,Unbroken;
    if (Decode(Bytes,Device,World,Loaded) || !Decode(Bytes,World,Device,Loaded) ||
        !Finish(Loaded,Continued) || !Start(Control) || !Finish(Control,Unbroken) ||
        Continued!=Unbroken) return 1;
    std::printf("PASS resumed and uninterrupted match, high %.6f L, lift %.6f m, "
                "stored %.6f J, cut %.6f J, residual %.4g J\n",
                1000.*Loaded.Tanks.UpperM3,Loaded.Height,Loaded.Cell.StoredJ,
                Loaded.Tool.WorkJ(),Loaded.ResidualJ());
}
