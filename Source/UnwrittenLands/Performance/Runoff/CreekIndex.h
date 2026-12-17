#pragma once

#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Performance/Runoff/Pages.h"

namespace Unwritten::Runoff
{
template<class T> using TEngineArray=TArray<T>;

// Development Editor experiment. This private, non-reflected index has
// exactly the lifetime of the corresponding island's generated mesh.
class FCreekIndex
{
    enum class EMode { Off, Stock, Reserve, Verify, Pages };
    EMode Mode=EMode::Off;
    TMap<FIntPoint,FVector4f> Map;
    TPages<FVector4f,TEngineArray> Grid;
    uint64 Before=0;
    bool Active=false;

    bool Original(int X,int Y,int Step,const FVector4f*& A,const FVector4f*& B,const FVector4f*& C) const
    {
        A=Map.Find(FIntPoint(X,Y));
        if (!A) return false;
        B=Map.Find(FIntPoint(X+Step,Y));
        C=Map.Find(FIntPoint(X,Y+Step));
        return B && C;
    }

    static bool Same(const FVector4f* A,const FVector4f* B)
    {
        static_assert(sizeof(FVector4f)==4*sizeof(float));
        return A && B && FMemory::Memcmp(A,B,sizeof(FVector4f))==0;
    }

    void Fallback()
    {
        if (Active && Mode==EMode::Pages)
        {
            Map.Reserve(Grid.Num());
            Grid.ForEach([&](int X,int Y,const FVector4f& P){Map.Add(FIntPoint(X,Y),P);});
        }
        Active=false;
        Grid.Clear();
        UE_LOG(LogTemp,Warning,TEXT("GENESIS_RILL_INDEX FALLBACK"));
        Mode=EMode::Off;
    }

public:
    void Reset()
    {
        Map.Reset();
        Grid.Clear();
        Active=false;
        Mode=EMode::Off;
    }

    void Begin(bool Planned,int D,int Nodes,const TMap<int32,FIntPoint>& Region)
    {
        const TCHAR* Args=FCommandLine::Get();
        if (!FParse::Param(Args,TEXT("unattended")) ||
            !(FParse::Param(Args,TEXT("CreekReview")) || (FParse::Param(Args,TEXT("CompanionTest")) &&
              FParse::Param(Args,TEXT("PairAudit"))))) return;
        const bool Stock=FParse::Param(Args,TEXT("RillIndexStock"));
        const bool Reserve=FParse::Param(Args,TEXT("RillIndexReserve"));
        const bool Verify=FParse::Param(Args,TEXT("RillIndexVerify"));
        const bool Pages=FParse::Param(Args,TEXT("RillIndexPages"));
        if (!Stock && !Reserve && !Verify && !Pages) return;
        if (int(Stock)+int(Reserve)+int(Verify)+int(Pages)!=1 || !Planned || Map.Num() || Active)
        {
            Fallback();
            return;
        }
        Before=Map.GetAllocatedSize();
        Mode=Stock?EMode::Stock:Reserve?EMode::Reserve:Verify?EMode::Verify:EMode::Pages;
        if (Reserve) Map.Reserve(Nodes);
        if (!Verify && !Pages) return;
        Active=Grid.Prepare(D,Nodes,[&](auto Emit){for (const auto& Item:Region) Emit(Item.Key);});
        if (!Active) { Fallback(); return; }
        if (Pages) Map.Empty();
    }

    void Add(const FIntPoint& Key,const FVector4f& P)
    {
        if (Active && !Grid.Store(Key.X,Key.Y,P)) Fallback();
        if (!Active || Mode==EMode::Verify) Map.Add(Key,P);
    }

    bool Face(int X,int Y,int Step,const FVector4f*& A,const FVector4f*& B,const FVector4f*& C) const
    {
        if (!Active) return Original(X,Y,Step,A,B,C);
        if (Mode==EMode::Pages) return Grid.Face(X,Y,Step,A,B,C);
        const FVector4f *U=nullptr,*V=nullptr,*W=nullptr;
        const bool Found=Grid.Face(X,Y,Step,U,V,W);
        const bool Stock=Original(X,Y,Step,A,B,C);
        ensureMsgf(Found==Stock && (!Stock || (Same(A,U) && Same(B,V) && Same(C,W))),
            TEXT("GENESIS_RILL_INDEX QUERY_MISMATCH"));
        return Stock;
    }

    void Complete(int Nodes)
    {
        if (Mode==EMode::Off) return;
        if ((Active && Grid.Num()!=Nodes) || (Mode!=EMode::Pages && Map.Num()!=Nodes))
        {
            Fallback();
            return;
        }
        int Checked=0;
        if (Mode==EMode::Verify)
        {
            // Equal cardinality plus all bitwise-equal occupied keys implies
            // identical key sets. Subsequent face requests also check misses.
            Grid.ForEach([&](int X,int Y,const FVector4f& V)
            {
                Checked+=Same(Map.Find(FIntPoint(X,Y)),&V);
            });
            if (Checked!=Nodes) { Fallback(); return; }
        }
        UE_LOG(LogTemp,Display,TEXT("GENESIS_RILL_INDEX arm=%d nodes=%d before=%llu map=%llu capacity=%d compact=%d pages=%d entries=%d stride=%d payload=%llu allocated=%llu checked=%d"),
            int(Mode),Nodes,Before,static_cast<uint64>(Map.GetAllocatedSize()),Map.Max(),int(UE_USE_COMPACT_SET_AS_DEFAULT),
            Grid.PageCount(),Grid.Entries(),Grid.PageBytes(),Grid.PayloadBytes(),Grid.AllocatedBytes(),Checked);
    }
};
}
