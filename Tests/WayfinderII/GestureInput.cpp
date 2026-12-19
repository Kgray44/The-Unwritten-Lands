#include "GestureInput.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <windows.h>

int wmain(int argc,wchar_t** argv)
{
    using namespace WayfinderII;
    namespace fs=std::filesystem;
    using Mode=EGestureInput;
    assert(argc==2);
    const fs::path Root(argv[1]);
    assert(fs::is_empty(Root));
    const auto A=Root/L"Player0",B=Root/L"Player1";
    fs::create_directory(A);
    fs::create_directory(B);
    const auto First=A/L"GestureInput.txt",Second=B/L"GestureInput.txt";
    const auto Temp=A/L"test.part";
    auto Read=[&]{return ReadGestureInput(First.c_str());};
    auto Apply=[&](Mode Before,bool Press){return SaveGestureInput(First.c_str(),Temp.c_str(),Before,Press);};
    assert(Read()==Mode::Missing && !fs::exists(First));
    assert(Apply(Mode::Missing,true) && Read()==Mode::Press);
    assert(ReadGestureInput(Second.c_str())==Mode::Missing && !fs::exists(Temp));
    assert(!Apply(Mode::Missing,false) && Read()==Mode::Press);
    std::ofstream(Temp)<<"occupied";
    assert(!Apply(Mode::Press,false) && Read()==Mode::Press && fs::file_size(Temp)==8);
    fs::remove(Temp);
    // A sharing violation on the final rename cannot remove the working file.
    auto Reader=CreateFileW(First.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    assert(Reader!=INVALID_HANDLE_VALUE && !Apply(Mode::Press,false));
    CloseHandle(Reader);
    assert(Read()==Mode::Press && !fs::exists(Temp));
    assert(Apply(Mode::Press,false) && Read()==Mode::Hold);
    auto Locked=CreateFileW(First.c_str(),GENERIC_READ,0,nullptr,OPEN_EXISTING,0,nullptr);
    assert(Locked!=INVALID_HANDLE_VALUE && Read()==Mode::Protected && !Apply(Mode::Hold,true));
    CloseHandle(Locked);
    assert(Read()==Mode::Hold);
    assert(SaveGestureInput(Second.c_str(),(B/L"test.part").c_str(),Mode::Missing,true));
    assert(Read()==Mode::Hold && ReadGestureInput(Second.c_str())==Mode::Press);
    for (auto Value : {"","press","Press ","Hold!","Press2","Unknown entry","Pad"})
    {
        std::ofstream(First,std::ios::binary)<<Value;
        assert(Read()==Mode::Protected && !Apply(Mode::Protected,true) && !Apply(Mode::Hold,true));
        std::string Original;
        std::getline(std::ifstream(First,std::ios::binary),Original);
        assert(Original==Value && !fs::exists(Temp));
    }
}
