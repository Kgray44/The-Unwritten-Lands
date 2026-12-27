#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Personal projection only. The journal adapter supplies the active local reader,
// Field Camera verifies the original, and Echoes supplies committed first sightings.
namespace Headway
{
using Word = std::uint32_t;
inline bool Key(std::string_view Value, size_t Width=32)
{
    return Value.size()==Width && Value.find_first_not_of("0123456789abcdef")==Value.npos &&
        Value.find_first_not_of('0')!=Value.npos;
}

struct Scope
{
    std::string Profile, World, Observer;
    Word Generation=0, Authored=0;
    bool Valid() const { return Key(Profile,64) && Key(World) && Key(Observer) && Generation && Authored; }
    bool operator==(const Scope&) const = default;
};

// No local entitlement by default. Never infer access from a host or party role.
struct Reader
{
    Scope Owner;
    bool LocalOwner=false;
    bool Allows(const Scope& Target) const { return LocalOwner && Owner==Target && Target.Valid(); }
};

struct Print
{
    std::string PhotoId, Hash, Leaf;
    bool Valid() const
    {
        if (!Key(PhotoId) || !Key(Hash,64) || Leaf.size()<15 || Leaf.size()>26 ||
            !Leaf.starts_with("ScreenShot") || !Leaf.ends_with(".png")) return false;
        return std::string_view(Leaf).substr(10,Leaf.size()-14).find_first_not_of("0123456789")==Leaf.npos;
    }
    bool operator==(const Print&) const = default;
};

struct VerifiedPrint
{
    Scope Owner;
    Print Original;
};

enum class State : Word { Open, Dismissed, Complete };
struct Page
{
    Print Original;
    std::vector<std::string> Lines; // First block is always the author's question.
    State Status=State::Open;
    std::string Site, Intention, CompareId;
};

// The producer resolves the event by ID against its own committed, observer-visible
// history. UI, overlap, a report and a client-supplied site are never producers.
enum class Source { Unknown, Report, Proximity, ObservedSite };
struct Observation
{
    Word Version=0;
    Source Kind=Source::Unknown;
    std::string World, Observer, Event, Site;
    Word Generation=0, Authored=0;
    std::uint64_t Sequence=0;
    bool Committed=false;
};
struct Seen
{
    std::string Event, Site;
    std::uint64_t Sequence=0;
};

inline bool ValidLine(std::string_view Text)
{
    // One bounded entry per action. Preserve whitespace, UTF-8 and punctuation
    // verbatim. Reject malformed scalars before the native text conversion.
    if (Text.empty() || Text.size()>720 || Text.find_first_not_of(' ')==Text.npos) return false;
    size_t Units=0;
    for (size_t I=0; I<Text.size();)
    {
        const auto First=static_cast<unsigned char>(Text[I++]);
        if (First<32 || First==127 || (First>=128 && (First<194 || First>244))) return false;
        const int Extra=First<128 ? 0 : First<224 ? 1 : First<240 ? 2 : 3;
        Word Scalar=First & (127u>>Extra);
        for (int N=0; N<Extra; ++N)
        {
            if (I==Text.size()) return false;
            const auto Next=static_cast<unsigned char>(Text[I++]);
            if ((Next&192)!=128) return false;
            Scalar=Scalar*64+(Next&63);
        }
        if ((Extra==2 && Scalar<2048) || (Extra==3 && Scalar<65536) ||
            (Scalar>=0xd800 && Scalar<=0xdfff) || Scalar>0x10ffff) return false;
        Units+=Scalar>65535 ? 2 : 1;
    }
    return Units<=180;
}

class Book
{
public:
    static constexpr size_t MaxPages=256, MaxLines=32, MaxSites=512, MaxBytes=512*1024;
    static std::optional<Book> Open(const Reader& Access, std::string_view Bytes);
    std::string Pack() const;
    const Scope& Owner() const { return Identity; }
    Word Revision() const { return Serial; }
    const std::vector<Page>& Pages() const { return Entries; }
    const std::vector<Seen>& Observations() const { return Sites; }
    bool Cues() const { return Gentle; }

    const Page* Find(std::string_view Id) const
    {
        for (const auto& Entry : Entries) if (Entry.Original.PhotoId==Id) return &Entry;
        return nullptr;
    }

    bool Matches(const Reader& Access, std::string_view Id, const VerifiedPrint& Candidate) const
    {
        const auto* Entry=Find(Id);
        return Entry && Access.Allows(Identity) && Candidate.Owner==Identity && Candidate.Original==Entry->Original;
    }

    bool CanOpen(const Reader& Access, const VerifiedPrint& Selected) const
    {
        return Access.Allows(Identity) && Selected.Owner==Identity && Selected.Original.Valid() &&
            (!Find(Selected.Original.PhotoId) || Matches(Access,Selected.Original.PhotoId,Selected));
    }

    // A display ordinal is not an address. Filter first, then paginate so
    // excluding the active page cannot leave an empty last sheet.
    std::vector<size_t> Index(std::string_view Exclude={}) const
    {
        std::vector<size_t> Result;
        Result.reserve(Entries.size());
        for (size_t I=Entries.size(); I>0; --I)
            if (Entries[I-1].Original.PhotoId!=Exclude) Result.push_back(I-1);
        return Result;
    }

    bool CanResumeDraft(const Book& Updated,const Print& Selected,bool Planning) const
    {
        const auto* Old=Find(Selected.PhotoId);
        const auto* Now=Updated.Find(Selected.PhotoId);
        if (Identity!=Updated.Identity || Updated.Serial<Serial || !Selected.Valid()) return false;
        if (!Old || !Now) return !Old && !Now && !Planning;
        return Old->Original==Selected && Now->Original==Selected && Now->Status==State::Open &&
            (!Planning || Old->Intention==Now->Intention);
    }

    bool Ask(const VerifiedPrint& Selected, const std::string& Text)
    {
        if (Selected.Owner!=Identity || !Selected.Original.Valid() || Find(Selected.Original.PhotoId) ||
            !ValidLine(Text) || Entries.size()>=MaxPages) return false;
        Entries.push_back({Selected.Original,{Text},State::Open,{},{},{}});
        return true;
    }

    bool Add(std::string_view Id, const std::string& Text)
    {
        auto* Entry=Edit(Id);
        if (!Entry || Entry->Status!=State::Open || !ValidLine(Text) || Entry->Lines.size()>=MaxLines) return false;
        Entry->Lines.push_back(Text);
        return true;
    }

    bool Set(std::string_view Id, State Value)
    {
        auto* Entry=Edit(Id);
        if (!Entry || Value>State::Complete || Value==Entry->Status) return false;
        Entry->Status=Value;
        return true;
    }

    bool Plan(std::string_view Id,const std::string& Line)
    {
        auto* Entry=Edit(Id);
        if (!Entry || Entry->Status!=State::Open || (!Line.empty() && !ValidLine(Line))) return false;
        Entry->Intention=Line;
        return true;
    }

    // Only one hop. Never inherit the other page's words, observation or status.
    bool Pair(std::string_view Id,const std::string& Other)
    {
        auto* Entry=Edit(Id);
        if (!Entry || Id==Other || (!Other.empty() && !Find(Other))) return false;
        Entry->CompareId=Other;
        return true;
    }

    bool SetCues(bool Enabled)
    {
        if (Enabled==Gentle) return false;
        Gentle=Enabled;
        return true;
    }

    template<class Lookup>
    bool Observe(const std::string& EventId, Lookup&& Echoes)
    {
        if (!Key(EventId) || Sites.size()>=MaxSites) return false;
        const std::optional<Observation> Fact=Echoes(EventId,Identity);
        if (!Fact || !Fact->Committed || Fact->Version!=1 || Fact->Kind!=Source::ObservedSite ||
            Fact->Event!=EventId || Fact->Observer!=Identity.Observer || Fact->World!=Identity.World ||
            Fact->Generation!=Identity.Generation || Fact->Authored!=Identity.Authored) return false;
        return Remember({EventId,Fact->Site,Fact->Sequence});
    }

    // Only deliberate selection connects evidence to an idea. Neither changes
    // the wording, marks a task done, schedules a reminder or publishes a pin.
    bool Relate(std::string_view Id, const std::string& Site)
    {
        auto* Entry=Edit(Id);
        if (!Entry || Entry->Status!=State::Open || Entry->Site==Site || (!Site.empty() && !Known(Site))) return false;
        Entry->Site=Site;
        return true;
    }

    // An adapter compares the persisted revision under its own writer guard
    // and atomically publishes. Refusal leaves both book and draft untouched.
    template<class Change, class Publish>
    bool Commit(const Reader& Access, Word Expected, Change&& Mutate, Publish&& Save)
    {
        if (!Access.Allows(Identity) || Expected!=Serial || Serial==UINT32_MAX) return false;
        Book Next=*this;
        if (!Mutate(Next) || Next.Identity!=Identity || Next.Serial!=Serial) return false;
        ++Next.Serial;
        const auto Bytes=Next.Pack();
        if (Bytes.size()>MaxBytes || !Save(Serial,Bytes)) return false;
        *this=std::move(Next);
        return true;
    }

private:
    explicit Book(Scope In) : Identity(std::move(In)) {}
    Scope Identity;
    Word Serial=0;
    bool Gentle=true;
    std::vector<Page> Entries;
    std::vector<Seen> Sites;
    Page* Edit(std::string_view Id)
    {
        for (auto& Entry : Entries) if (Entry.Original.PhotoId==Id) return &Entry;
        return nullptr;
    }
    bool Known(std::string_view Site) const
    {
        for (const auto& Item : Sites) if (Item.Site==Site) return true;
        return false;
    }
    bool Remember(const Seen& Item)
    {
        if (!Key(Item.Event) || !Key(Item.Site) || !Item.Sequence) return false;
        for (const auto& Old : Sites)
            if (Old.Event==Item.Event || Old.Site==Item.Site) return false;
        Sites.push_back(Item);
        return true;
    }
};
}
