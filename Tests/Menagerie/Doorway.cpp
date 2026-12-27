#include "MillFixture.h"
#include <string_view>
#include <fstream>

using namespace MillFixture;

int main(int Argc,char** Argv)
{
    CHECK_MN(Argc==3);
    const std::string_view Mode=Argv[1];
    Yard Y;
    Record Bytes{};
    if (Mode=="evening")
    {
        Evening(Y);
        CHECK_MN(Encode(Y.Memory,Bytes));
        std::ofstream File(Argv[2],std::ios::binary);
        CHECK_MN(File.write(reinterpret_cast<const char*>(Bytes.data()),Bytes.size()).flush());
    }
    else
    {
        CHECK_MN(Mode=="morning");
        std::ifstream File(Argv[2],std::ios::binary);
        CHECK_MN(File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()) && File.peek()==EOF);
        CHECK_MN(Decode(Bytes,Mill,Y.Memory));
        Morning(Y);
    }
    std::printf("PASS %s steps=%d switches=%d/%d support=%d peak=%d bytes=%zu\n",
                Argv[1],Y.Steps,Y.Changes[0],Y.Changes[1],Y.Calls,Y.Peak,Bytes.size());
}
