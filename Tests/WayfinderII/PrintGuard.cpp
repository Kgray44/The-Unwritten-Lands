#include "PrintGuard.h"
#include <array>
#include <cassert>
#include <fstream>
#include <future>
#include <string>

int main(int argc,char** argv)
{
    using namespace WayfinderII;
    assert(argc==2);
    std::ifstream Original(argv[1],std::ios::binary | std::ios::ate);
    const auto Length=static_cast<std::int64_t>(Original.tellg());
    std::array<std::uint8_t,45> Header{};
    Original.seekg(0);
    Original.read(reinterpret_cast<char*>(Header.data()),Header.size());
    assert(Original && Length>=45);
    const auto Valid=PrintSize::Inspect(Header.data(),Length);
    assert(Valid.X==1280 && Valid.Y==720);
    assert(!PrintSize::Inspect(nullptr,Length).X);
    for (int Count=0;Count<45;++Count) assert(!PrintSize::Inspect(Header.data(),Count).X);
    assert(!PrintSize::Inspect(Header.data(),PrintSize::MaxBytes+1).X);
    for (int I=0;I<29;++I)
    {
        auto Changed=Header;
        Changed[I]=255;
        if (I<16 || I>=24 || (I>=16 && I<19) || (I>=20 && I<23))
            assert(!PrintSize::Inspect(Changed.data(),Length).X);
    }
    auto Large=Header;
    Large[18]=32;
    Large[19]=0;
    Large[22]=5;
    Large[23]=0;
    assert(!PrintSize::Inspect(Large.data(),Length).X);
    Large[18]=16;
    Large[22]=9;
    assert(PrintSize::Inspect(Large.data(),Length).X==4096);
    Large[23]=1;
    assert(!PrintSize::Inspect(Large.data(),Length).X);
    using Scope=PrintOrigin<int,int,int,std::string>;
    const Scope Captured{4,12,87,"Player0","Screenshots"};
    for (int Case=0;Case<6;++Case)
    {
        Scope Current=Captured;
        std::promise<void> Started,Finish;
        auto Release=Finish.get_future();
        auto Worker=std::async(std::launch::async,[&,CapturedScope=Captured]{
            Started.set_value();
            Release.wait();
            return CapturedScope;
        });
        Started.get_future().wait();
        switch (Case)
        {
        case 1: ++Current.Player; break;
        case 2: ++Current.Level; break;
        case 3: ++Current.Island; break;
        case 4: Current.Profile="Player1"; break;
        case 5: Current.Collection="Other"; break;
        }
        Finish.set_value();
        assert(Worker.get().Matches(Current)==(Case==0));
    }
}
