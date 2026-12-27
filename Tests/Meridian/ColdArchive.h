#pragma once
// Test-only adapters for FTrail::Open, Append and Code. Win64 v1 primitives,
// ASCII fixture names expanded to UTF-16LE, repeated-byte GUIDs and synthetic
// digest inputs. The independent Python reader checks every emitted byte.
#include "OwnerTypes.h"
#include <bit>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <type_traits>

static_assert(std::endian::native==std::endian::little);
static_assert(sizeof(TCHAR)==2 && sizeof(double)==8 && sizeof(float)==4);
template<class T> using TUniquePtr=std::unique_ptr<T>;
inline FString LexToString(const FBlake3Hash& V){return V.Value;}
inline FString operator/(const FString& A,const FString& B){return A+"/"+B;}

namespace FCrc {
inline uint32 MemCrc32(const uint8* Data,uint32 Size)
{
    uint32 Result=~uint32(0);
    for (uint32 I=0;I<Size;++I)
    {
        Result^=Data[I];
        for (int N=0;N<8;++N) Result=(Result>>1)^((Result&1) ? 0xedb88320u : 0u);
    }
    return ~Result;
}
}

struct FArchive
{
    TArray<uint8> Input;
    TArray<uint8>* Output=nullptr;
    size_t Offset=0;
    bool Error=false;
    FArchive()=default;
    explicit FArchive(const TArray<uint8>& Buffer):Input(Buffer){}
    bool IsError()const{return Error;}
    void SetError(){Error=true;}
    bool IsLoading()const{return !Output;}
    bool AtEnd()const{return Offset==Input.size();}
    int64 TotalSize()const{return int64(Input.size());}
    int64 Tell()const{return int64(Offset);}
    void Seek(size_t N){Offset=N;}
    void Serialize(uint8* P,size_t N)
    {
        if (Error) return;
        if (IsLoading())
        {
            if (Offset>Input.size() || N>Input.size()-Offset) {SetError();return;}
            std::memcpy(P,Input.data()+Offset,N);
        }
        else
        {
            if (Offset>Output->size() || N>1024-Offset) {SetError();return;}
            if (Offset+N>Output->size()) Output->resize(Offset+N);
            std::memcpy(Output->data()+Offset,P,N);
        }
        Offset+=N;
    }
    void Serialize(char* Text,size_t Bytes)
    {
        if (Bytes%2) {SetError();return;}
        for (size_t I=0;I<Bytes/2 && !Error;++I)
        {
            uint16 Unit=uint8(Text[I]);
            *this<<Unit;
            if (Unit>127) {SetError();return;}
            Text[I]=char(Unit);
        }
    }
    template<class T> requires (std::is_arithmetic_v<T> || std::is_enum_v<T>)
    FArchive& operator<<(T& V){Serialize(reinterpret_cast<uint8*>(&V),sizeof V);return *this;}
    FArchive& operator<<(FVector& V){return *this<<V.X<<V.Y<<V.Z;}
    FArchive& operator<<(FVector2D& V){return *this<<V.X<<V.Y;}
    FArchive& Hex(std::string& Digits,size_t N)
    {
        constexpr std::string_view Alphabet="0123456789abcdef";
        if (IsLoading()) Digits.resize(N*2);
        if (Digits.size()!=N*2) {SetError();return *this;}
        for (size_t I=0;I<N*2 && !Error;I+=2)
        {
            uint8 B=0;
            if (!IsLoading())
            {
                auto Hi=Alphabet.find(Digits[I]),Lo=Alphabet.find(Digits[I+1]);
                if (Hi>=16 || Lo>=16) {SetError();break;}
                B=uint8(Hi*16+Lo);
            }
            *this<<B;
            if (IsLoading()) {Digits[I]=Alphabet[B>>4];Digits[I+1]=Alphabet[B&15];}
        }
        return *this;
    }
    FArchive& operator<<(FGuid& V){return Hex(V.Id,16);}
    FArchive& operator<<(FBlake3Hash& V){return Hex(V.Value,32);}
};
using FMemoryReader=FArchive;
struct FMemoryWriter:FArchive {explicit FMemoryWriter(TArray<uint8>& V){Output=&V;}};

namespace FPaths {
inline FString GetPath(const FString& Name){return Name.substr(0,Name.rfind('/'));}
}
struct IFileManager
{
    static IFileManager& Get(){static IFileManager Files;return Files;}
    bool FileExists(const char* Name)const{return std::filesystem::is_regular_file(Name);}
    int64 FileSize(const char* Name)const{return FileExists(Name) ? int64(std::filesystem::file_size(Name)) : -1;}
    bool MakeDirectory(const char* Name,bool)const
    {
        if (std::string_view(Name)!="A/Atlas-v1") return false;
        std::filesystem::create_directories(Name);
        return std::filesystem::is_directory(Name);
    }
    FArchive* CreateFileReader(const char* Name)const
    {
        const auto Size=FileSize(Name);
        if (Size<=0 || Size>8192) return nullptr;
        auto Ar=std::make_unique<FArchive>();
        Ar->Input.resize(size_t(Size));
        if (!std::ifstream(Name,std::ios::binary).read(reinterpret_cast<char*>(Ar->Input.data()),Size)) return nullptr;
        return Ar.release();
    }
};
enum { FILEWRITE_Append,FILEWRITE_NoReplaceExisting };
namespace FFileHelper {
inline bool SaveArrayToFile(const TArray<uint8>& Bytes,const char* Name,IFileManager* Files,int Mode)
{
    if (std::string(Name)!="A/Atlas-v1/"+std::string(64,'3')+".trail" ||
        (Files->FileExists(Name) && Mode==FILEWRITE_NoReplaceExisting) ||
        Files->FileSize(Name)+Bytes.Num()>8192) return false;
    std::ofstream File(Name,std::ios::binary|std::ios::app);
    File.write(reinterpret_cast<const char*>(Bytes.data()),Bytes.Num());
    File.close();
    return File.good();
}
}
