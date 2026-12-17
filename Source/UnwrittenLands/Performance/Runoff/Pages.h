#pragma once

#include <bit>
#include <cstdint>

namespace Unwritten::Runoff
{
// Allocations are supplied by the caller's container type (TArray in UE).
// The directory covers only the rectangle spanned by refined patches.
// A zero entry means no page. Each populated page owns 64 independent
// presence bits, including dry nodes and nodes shared across patch edges.
template<class Value, template<class> class Array>
class TPages
{
    struct Block
    {
        std::uint64_t Present=0;
        std::int32_t OriginX=0, OriginY=0;
        Value Data[64];
        const Value* Read(unsigned Slot) const
        {
            return (Present & (std::uint64_t{1}<<Slot)) ? &Data[Slot] : nullptr;
        }
    };
    using Token=std::uint16_t;
    Array<Token> Directory;
    Array<Block> Pages;
    int Left=0, Bottom=0, Width=0, Height=0, Count=0;

    static constexpr int Align(int I) { return ((I+4096)/8)*8-4096; }
    static constexpr unsigned Slot(unsigned X,unsigned Y) { return (X&7u)+8u*(Y&7u); }

    unsigned Address(int X,int Y) const
    {
        // Subtract modulo 2^32 so even an extreme off-grid key is a miss.
        const unsigned U=unsigned(X)-unsigned(Left), V=unsigned(Y)-unsigned(Bottom);
        if (U>=unsigned(Width) || V>=unsigned(Height)) return 0;
        return Directory[int((V>>3)*(unsigned(Width)>>3)+(U>>3))];
    }
public:
    int Num() const { return Count; }
    int PageCount() const { return Pages.Num(); }
    int Entries() const { return Directory.Num(); }
    static constexpr int PageBytes() { return sizeof(Block); }
    std::uint64_t PayloadBytes() const
    {
        return Directory.Num()*sizeof(Token)+Pages.Num()*sizeof(Block);
    }
    std::uint64_t AllocatedBytes() const
    {
        return Directory.GetAllocatedSize()+Pages.GetAllocatedSize();
    }
    void Clear()
    {
        Pages.Empty();
        Directory.Empty();
        Left=Bottom=Width=Height=Count=0;
    }

    // Visit emits the same 257-wide keys used by the completed FBedLayout.
    // Decide before any value is inserted. No growth or rehash while live.
    template<class Visit>
    bool Prepare(int D,int Nodes,const Visit& Keys)
    {
        Clear();
        if (D<8 || D>32 || Nodes<1 || Nodes>1048576) return false;
        int X0=128,Y0=128,X1=-128,Y1=-128;
        bool Valid=true;
        Keys([&](int K)
        {
            if (K<0 || K>=257*257) { Valid=false; return; }
            const int X=K%257-128,Y=K/257-128;
            if (X<=-128 || Y<=-128 || X>=127 || Y>=127) { Valid=false; return; }
            if (X<X0) X0=X;
            if (Y<Y0) Y0=Y;
            if (X>X1) X1=X;
            if (Y>Y1) Y1=Y;
        });
        if (!Valid || X0>X1) return false;
        Left=Align(X0*D);
        Bottom=Align(Y0*D);
        Width=Align((X1+1)*D)+8-Left;
        Height=Align((Y1+1)*D)+8-Bottom;
        const int Size=(Width/8)*(Height/8);
        const std::uint64_t Limit=std::uint64_t(Nodes)*24; // key + four floats
        if (Size*sizeof(Token)+std::uint64_t(Nodes)*sizeof(Value)>Limit)
        {
            Clear();
            return false;
        }
        Directory.Init(Token{0},Size);
        int Used=0;
        Keys([&](int K)
        {
            if (!Valid || K<0 || K>=257*257) { Valid=false; return; }
            const int X=K%257-128,Y=K/257-128;
            if (X<X0 || X>X1 || Y<Y0 || Y>Y1) { Valid=false; return; }
            const int I=X*D-Left,J=Y*D-Bottom;
            for (int B=J/8;B<=(J+D)/8;++B)
            for (int A=I/8;A<=(I+D)/8;++A)
            {
                auto& ID=Directory[B*(Width/8)+A];
                if (ID) continue;
                if (++Used>65535 || Used*sizeof(Block)+Size*sizeof(Token)>Limit)
                {
                    Valid=false;
                    return;
                }
                ID=Token(Used);
            }
        });
        if (!Valid || Used*64<Nodes) { Clear(); return false; }
        Pages.SetNum(Used);
        if (AllocatedBytes()>Limit) { Clear(); return false; }
        for (int K=0;K<Size;++K)
        {
            if (!Directory[K]) continue;
            auto& Page=Pages[int(Directory[K])-1];
            Page.OriginX=Left+8*(K%(Width/8));
            Page.OriginY=Bottom+8*(K/(Width/8));
        }
        return true;
    }

    bool Store(int X,int Y,const Value& V)
    {
        const unsigned ID=Address(X,Y);
        if (!ID) return false;
        auto& Page=Pages[int(ID)-1];
        const unsigned I=Slot(unsigned(X),unsigned(Y));
        const auto Bit=std::uint64_t{1}<<I;
        Count+=!(Page.Present&Bit);
        Page.Data[I]=V;
        Page.Present|=Bit;
        return true;
    }

    const Value* Find(int X,int Y) const
    {
        const unsigned ID=Address(X,Y);
        return ID ? Pages[int(ID)-1].Read(Slot(unsigned(X),unsigned(Y))) : nullptr;
    }

    // RillFace selects three corners, even on an exact diagonal or corner.
    // Two adjacent patches can supply a triangle outside either patch.
    bool Face(int X,int Y,int Step,const Value*& A,const Value*& B,const Value*& C) const
    {
        if (Step!=1 && Step!=-1) return false;
        const unsigned ID=Address(X,Y);
        if (!ID) return false;
        const Block& Page=Pages[int(ID)-1];
        const int I=int(Slot(unsigned(X),unsigned(Y)));
        const Value* First=Page.Read(unsigned(I));
        if (!First) return false;
        const int Edge=Step==1 ? 7 : 0;
        const Value* Second=(I%8==Edge) ? Find(X+Step,Y) : Page.Read(unsigned(I+Step));
        const Value* Third=(I/8==Edge) ? Find(X,Y+Step) : Page.Read(unsigned(I+Step*8));
        if (!Second || !Third) return false;
        A=First; B=Second; C=Third;
        return true;
    }

    template<class Emit>
    void ForEach(const Emit& Output) const
    {
        for (const auto& Page:Pages)
        {
            for (auto Bits=Page.Present;Bits;Bits&=Bits-1)
            {
                const int I=std::countr_zero(Bits);
                Output(Page.OriginX+I%8,Page.OriginY+I/8,Page.Data[I]);
            }
        }
    }
};
}
