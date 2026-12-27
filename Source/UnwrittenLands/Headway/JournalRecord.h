#pragma once

#include "Curiosities.h"

// A single versioned record in Wayfinder's private notes directory. Lengths
// are little endian. No native struct dumps, path strings, thumbnails or RPCs.
namespace Headway
{
namespace Record
{
struct Write
{
    std::string Data;
    void Number(Word Value)
    {
        for (int I=0; I<32; I+=8) Data.push_back(static_cast<char>((Value>>I)&255));
    }
    void Text(std::string_view Value)
    {
        Number(static_cast<Word>(Value.size()));
        Data.append(Value);
    }
};

struct Read
{
    std::string_view Data;
    bool Good=true;
    Word Number()
    {
        if (Data.size()<4) { Good=false; return 0; }
        Word Value=0;
        for (int I=0; I<4; ++I) Value|=Word(static_cast<unsigned char>(Data[I]))<<(8*I);
        Data.remove_prefix(4);
        return Value;
    }
    std::string Text(size_t Limit=720)
    {
        const Word Count=Number();
        if (Count>Limit || Count>Data.size()) { Good=false; return {}; }
        std::string Value(Data.substr(0,Count));
        Data.remove_prefix(Count);
        return Value;
    }
};
}

inline std::string Book::Pack() const
{
    Record::Write Out;
    const bool Extended=std::any_of(Entries.begin(),Entries.end(),[](const Page& Entry){
        return !Entry.Intention.empty() || !Entry.CompareId.empty();
    });
    Out.Text(Extended ? "Headway/2" : "Headway/1");
    Out.Text(Identity.Profile);
    Out.Text(Identity.World);
    Out.Text(Identity.Observer);
    Out.Number(Identity.Generation);
    Out.Number(Identity.Authored);
    Out.Number(Serial);
    Out.Number(Gentle);
    Out.Number(static_cast<Word>(Sites.size()));
    for (const auto& Item : Sites)
    {
        Out.Text(Item.Event);
        Out.Text(Item.Site);
        Out.Number(static_cast<Word>(Item.Sequence));
        Out.Number(static_cast<Word>(Item.Sequence>>32));
    }
    Out.Number(static_cast<Word>(Entries.size()));
    for (const auto& Entry : Entries)
    {
        Out.Text(Entry.Original.PhotoId);
        Out.Text(Entry.Original.Hash);
        Out.Text(Entry.Original.Leaf);
        Out.Number(static_cast<Word>(Entry.Status));
        Out.Text(Entry.Site);
        if (Extended) { Out.Text(Entry.Intention); Out.Text(Entry.CompareId); }
        Out.Number(static_cast<Word>(Entry.Lines.size()));
        for (const auto& Line : Entry.Lines) Out.Text(Line);
    }
    return std::move(Out.Data);
}

inline std::optional<Book> Book::Open(const Reader& Access, std::string_view Bytes)
{
    if (!Access.Allows(Access.Owner) || Bytes.size()>MaxBytes) return {};
    Book Result(Access.Owner);
    if (Bytes.empty()) return Result; // Only the adapter can declare an absent file.
    Record::Read In{Bytes};
    const auto Version=In.Text(16);
    const bool Extended=Version=="Headway/2";
    if ((!Extended && Version!="Headway/1") || In.Text(64)!=Access.Owner.Profile || In.Text(32)!=Access.Owner.World ||
        In.Text(32)!=Access.Owner.Observer || In.Number()!=Access.Owner.Generation ||
        In.Number()!=Access.Owner.Authored) return {};
    Result.Serial=In.Number();
    const Word Cues=In.Number();
    if (!Result.Serial || Cues>1) return {};
    Result.Gentle=Cues!=0;
    const Word Count=In.Number();
    if (Count>MaxSites) return {};
    for (Word I=0; I<Count; ++I)
    {
        Seen Item{In.Text(32),In.Text(32),In.Number()};
        Item.Sequence|=std::uint64_t(In.Number())<<32;
        if (!Result.Remember(Item)) return {};
    }
    const Word Pages=In.Number();
    if (Pages>MaxPages) return {};
    for (Word I=0; I<Pages; ++I)
    {
        Print Image{In.Text(32),In.Text(64),In.Text(26)};
        const auto Status=static_cast<State>(In.Number());
        const auto Site=In.Text(32);
        const auto Intention=Extended ? In.Text() : std::string{};
        const auto Comparison=Extended ? In.Text(32) : std::string{};
        if (!Intention.empty() && !ValidLine(Intention)) return {};
        const Word Lines=In.Number();
        if (!Lines || Lines>MaxLines || Status>State::Complete || (!Site.empty() && !Result.Known(Site)) ||
            !Result.Ask({Result.Identity,Image},In.Text())) return {};
        for (Word J=1; J<Lines; ++J)
            if (!Result.Add(Image.PhotoId,In.Text())) return {};
        Result.Entries.back().Status=Status;
        Result.Entries.back().Site=Site;
        Result.Entries.back().Intention=Intention;
        Result.Entries.back().CompareId=Comparison;
    }
    if (!In.Good || !In.Data.empty()) return {};
    for (const auto& Entry : Result.Entries)
        if (!Entry.CompareId.empty() && (Entry.CompareId==Entry.Original.PhotoId || !Result.Find(Entry.CompareId))) return {};
    return Result;
}
}
