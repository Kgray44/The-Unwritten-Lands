#pragma once
#ifdef NDEBUG
#error The portable media checks require enabled assertions.
#endif
#include "../../Source/UnwrittenLands/Headway/JournalRecord.h"
#include "../../Source/UnwrittenLands/UI/WayfinderII/PrintGuard.h"
#include <blake3.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace H=Headway;
static std::string Bytes(const std::string& File)
{
    std::ifstream Input(File,std::ios::binary);
    return {std::istreambuf_iterator<char>(Input),{}};
}
static std::string Digest(const std::string& Input)
{
    blake3_hasher State;
    blake3_hasher_init(&State);
    blake3_hasher_update(&State,Input.data(),Input.size());
    std::string Hash(BLAKE3_OUT_LEN,0);
    blake3_hasher_finalize(&State,reinterpret_cast<std::uint8_t*>(Hash.data()),Hash.size());
    return Hash;
}
static std::string Hex(const std::string& Input)
{
    std::string Result;
    const char* Alphabet="0123456789abcdef";
    for (unsigned char Byte : Digest(Input))
    {
        Result+=Alphabet[Byte>>4];
        Result+=Alphabet[Byte&15];
    }
    return Result;
}
