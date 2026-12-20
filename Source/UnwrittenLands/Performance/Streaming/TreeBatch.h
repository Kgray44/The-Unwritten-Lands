#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <type_traits>
#include <bit>

// A55 Canopy101, A56 Bankwood and optional paper birch (302).
// A page is one immutable 64 m tile or
// one cell of it under one O02 ticket. Each batch has one draw binding.
// No generation, view selection, ownership changes or component operations.
namespace Unwritten::Streaming::TreeBatch
{
using U64=std::uint64_t;
inline constexpr unsigned MaxStems=400;
inline constexpr unsigned VertexCap[4]={24000,8000,3200,900};
inline constexpr unsigned IndexCap[4]={72000,24000,9600,2700};
inline constexpr U64 MiB=1024ull*1024;

struct FStem
{
    U64 Id{},Key{};
    double X{},Y{}; // full-precision signed island metres, not quantized plan traits
    unsigned Lod{};
    unsigned Binding{}; // 0 spruce, 1 maple, 2 paper birch with explicit layout opt-in.
};

// Pilot ceilings for incremental payload, NOT hardware measurements. Reduce
// to remaining global headroom after all old, pending and retiring pages.
struct FLimits
{
    unsigned MaxVertices=65536, MaxIndices=196608;
    unsigned MaxBatches=32, MaxViewBatches=64;
    U64 MaxCpuBytes=128*MiB, MaxGpuBytes=16*MiB;
    U64 MaxCopyBytes=12*MiB, MaxUploadBytes=4*MiB; // one submission
};

// Verify the strides at the native consumer. Charge actual slack, component,
// proxy, RT acceleration structure and other non-array costs via Extra*.
// One bounded serial generator and one conversion scratch per page. Include
// retained capacities in scratch limits even when the next tier is smaller.
struct FLayout
{
    unsigned ProcVertexBytes=152, DynamicVertexBytes=88, PackedVertexBytes=40;
    unsigned SourceVertexBytes=60, PlanBytes=48, Views=1;
    U64 ExtraCpuBytes{},ExtraGpuBytes{};
    unsigned ScratchVertices=24000, ScratchIndices=72000;
    // Only a certified 302-capable roster may enable the third material.
    // Same TreeModel mesh layout and caps. The caller prices the full record.
    bool AllowBirch{};
};

struct FBatch
{
    unsigned First{},Count{};
    int CellX{},CellY{};
    unsigned Vertices{},Indices{};
    U64 CopyBytes{},UploadBytes{};
    unsigned Filled{},ActualVertices{},ActualIndices{};
    unsigned Binding{}; // immutable after Build, rechecked at receipt
};

struct FCost
{
    U64 CpuBytes{},ResidentCpuBytes{},GpuBytes{},UploadBytes{},ViewBatches{};
    U64 CopyBytes{},ScratchBytes{},Vertices{},Indices{};
    U64 ActualVertices{},ActualIndices{},ActualUploadBytes{};
};

enum class EFailure { None, Input, Duplicate, Layout, Section, Draws, Cpu, Gpu, Identity, Geometry, Sequence };

class FPage
{
    struct FEntry
    {
        U64 Id,Key;
        int CellX,CellY;
        unsigned Lod,Binding;
    };
    std::array<FEntry,MaxStems> Entries{};
    unsigned Count{},Accepted{},PackedStride{},SourceStride{},ScratchV{},ScratchI{};
    bool Started{},Admitted{};

    bool Reject(EFailure Reason)
    {
        if (Failure==EFailure::None) Failure=Reason;
        return false;
    }

    bool Account(const FLimits& Caps,const FLayout& L)
    {
        // All multiplicands except Extra* are bounded before this point.
        Cost.ViewBatches=U64(BatchCount)*L.Views;
        if (BatchCount>Caps.MaxBatches || Cost.ViewBatches>Caps.MaxViewBatches)
            return Reject(EFailure::Draws);
        U64 Dynamic=0;
        for (unsigned I=0; I<BatchCount; ++I)
        {
            FBatch& B=Batches[I];
            const U64 IndexBytes=U64(B.Indices)*4;
            B.CopyBytes=U64(B.Vertices)*L.ProcVertexBytes+IndexBytes;
            B.UploadBytes=U64(B.Vertices)*L.PackedVertexBytes+IndexBytes;
            Dynamic=(std::max)(Dynamic,U64(B.Vertices)*L.DynamicVertexBytes);
            Cost.Vertices+=B.Vertices;
            Cost.Indices+=B.Indices;
            Cost.CopyBytes+=B.CopyBytes;
            Cost.UploadBytes+=B.UploadBytes;
        }
        // SetProcMeshSection retains its own copy. Count both the CPU proxy
        // streams and GPU payload. Keep all staged sections through transfer.
        Cost.ResidentCpuBytes=Cost.CopyBytes+Cost.UploadBytes+U64(Count)*L.PlanBytes;
        Cost.ScratchBytes=U64(ScratchV)*L.SourceVertexBytes+U64(ScratchI)*4+Dynamic;
        Cost.CpuBytes=Cost.ResidentCpuBytes+Cost.CopyBytes+Cost.ScratchBytes+40*1024+Count*40;
        if (Cost.CpuBytes>Caps.MaxCpuBytes || L.ExtraCpuBytes>Caps.MaxCpuBytes-Cost.CpuBytes)
            return Reject(EFailure::Cpu);
        Cost.CpuBytes+=L.ExtraCpuBytes;
        Cost.ResidentCpuBytes+=L.ExtraCpuBytes;
        if (Cost.UploadBytes>Caps.MaxGpuBytes || L.ExtraGpuBytes>Caps.MaxGpuBytes-Cost.UploadBytes)
            return Reject(EFailure::Gpu);
        Cost.GpuBytes=Cost.UploadBytes+L.ExtraGpuBytes;
        return true;
    }

public:
    std::array<unsigned,MaxStems> Order{};
    std::array<FBatch,MaxStems> Batches{};
    unsigned BatchCount{};
    FCost Cost{};
    EFailure Failure=EFailure::None;

    // Single use. Incoming order has no effect on membership or splitting.
    // One valid plan for EVERY eligible signed row is the caller's contract.
    bool Build(int TileX,int TileY,std::span<const FStem> Stems,const FLimits& Caps,const FLayout& L)
    {
        if (Started || Failure!=EFailure::None) return Reject(EFailure::Sequence);
        Started=true;
        if (Stems.empty() || Stems.size()>MaxStems || TileX< -16 || TileX>=16 || TileY< -16 || TileY>=16)
            return Reject(EFailure::Input);
        if (!L.Views || L.ProcVertexBytes<152 || L.DynamicVertexBytes<88 || L.PackedVertexBytes<40 ||
            L.SourceVertexBytes<60 || L.PlanBytes<48 || L.ScratchVertices>1000000 || L.ScratchIndices>3000000)
            return Reject(EFailure::Layout);
        Count=unsigned(Stems.size());
        PackedStride=L.PackedVertexBytes;
        SourceStride=L.SourceVertexBytes;
        ScratchV=L.ScratchVertices;
        ScratchI=L.ScratchIndices;
        for (unsigned I=0; I<Count; ++I)
        {
            const auto& S=Stems[I];
            if (!S.Id || !S.Key || S.Lod>=4 || S.Binding>(L.AllowBirch ? 2u : 1u) ||
                ((std::bit_cast<U64>(S.X)>>52)&2047)==2047 ||
                ((std::bit_cast<U64>(S.Y)>>52)&2047)==2047 || !(S.X>=64*TileX && S.X<64*(TileX+1) &&
                S.Y>=64*TileY && S.Y<64*(TileY+1))) return Reject(EFailure::Input);
            if (VertexCap[S.Lod]>ScratchV || IndexCap[S.Lod]>ScratchI) return Reject(EFailure::Layout);
            Entries[I]={S.Id,S.Key,int(std::floor(S.X/16.)),int(std::floor(S.Y/16.)),S.Lod,S.Binding};
            Order[I]=I;
        }
        const auto Last=Order.begin()+Count;
        std::sort(Order.begin(),Last,[this](unsigned I,unsigned J){return Entries[I].Id<Entries[J].Id;});
        for (unsigned I=1; I<Count; ++I)
            if (Entries[Order[I-1]].Id==Entries[Order[I]].Id) return Reject(EFailure::Duplicate);
        std::sort(Order.begin(),Last,[this](unsigned I,unsigned J){
            const auto& A=Entries[I];
            const auto& B=Entries[J];
            if (A.CellY!=B.CellY) return A.CellY<B.CellY;
            if (A.CellX!=B.CellX) return A.CellX<B.CellX;
            if (A.Binding!=B.Binding) return A.Binding<B.Binding;
            return A.Id<B.Id;
        });
        const auto Fits=[&](unsigned V,unsigned N)
        {
            return V<=Caps.MaxVertices && N<=Caps.MaxIndices &&
                   U64(V)*L.ProcVertexBytes+U64(N)*4<=Caps.MaxCopyBytes &&
                   U64(V)*PackedStride+U64(N)*4<=Caps.MaxUploadBytes;
        };
        for (unsigned I=0; I<Count; ++I)
        {
            const auto& S=Entries[Order[I]];
            const unsigned V=VertexCap[S.Lod], N=IndexCap[S.Lod];
            if (!Fits(V,N)) return Reject(EFailure::Section);
            auto* B=BatchCount ? &Batches[BatchCount-1] : nullptr;
            if (!B || S.CellX!=B->CellX || S.CellY!=B->CellY || S.Binding!=B->Binding ||
                !Fits(B->Vertices+V,B->Indices+N))
            {
                B=&Batches[BatchCount++];
                B->First=I;
                B->CellX=S.CellX;
                B->CellY=S.CellY;
                B->Binding=S.Binding;
            }
            ++B->Count;
            B->Vertices+=V;
            B->Indices+=N;
        }
        Admitted=Account(Caps,L);
        return Admitted;
    }

    // Batches may finish in any order on the serial worker. A rejected
    // echo poisons the whole candidate, never the previously active page.
    bool Accept(unsigned Batch,unsigned Ordinal,U64 Id,U64 Key,unsigned Lod,U64 Vertices,U64 Indices,
                unsigned Binding=0)
    {
        if (!Admitted || Failure!=EFailure::None || Batch>=BatchCount) return Reject(EFailure::Sequence);
        auto& B=Batches[Batch];
        if (Ordinal>=B.Count || Ordinal!=B.Filled) return Reject(EFailure::Sequence);
        const auto& E=Entries[Order[B.First+Ordinal]];
        if (Id!=E.Id || Key!=E.Key || Lod!=E.Lod || Binding!=E.Binding || B.Binding!=Binding)
            return Reject(EFailure::Identity);
        if (Vertices<3 || Indices<3 || Indices%3 || Vertices>VertexCap[Lod] || Indices>IndexCap[Lod])
            return Reject(EFailure::Geometry);
        B.ActualVertices+=unsigned(Vertices);
        B.ActualIndices+=unsigned(Indices);
        ++B.Filled;
        ++Accepted;
        Cost.ActualVertices+=Vertices;
        Cost.ActualIndices+=Indices;
        Cost.ActualUploadBytes+=Vertices*PackedStride+Indices*4;
        return true;
    }

    // Use on the detached worker before appending an unvalidated Arbor mesh.
    // If the native converter already validates indices, use Accept after
    // the checked append instead, checking capacities there as well.
    template<class Mesh>
    bool AcceptMesh(unsigned Batch,unsigned Ordinal,const Mesh& M,unsigned Binding=0)
    {
        if (M.Vertices.capacity()>ScratchV || M.Indices.capacity()>ScratchI ||
            sizeof(typename std::remove_cvref_t<decltype(M.Vertices)>::value_type)>SourceStride ||
            sizeof(typename std::remove_cvref_t<decltype(M.Indices)>::value_type)!=4)
            return Reject(EFailure::Geometry);
        if (!Accept(Batch,Ordinal,M.Id,M.Key,M.Lod,M.Vertices.size(),M.Indices.size(),Binding)) return false;
        for (auto Index:M.Indices)
            if (Index>=M.Vertices.size()) return Reject(EFailure::Geometry);
        return true;
    }

    // Geometry accounting only. Caller still verifies full ticket, successful
    // conversion, material, motion bounds, registration, PSO and render fence.
    bool Ready() const { return Admitted && Failure==EFailure::None && Accepted==Count; }
};
static_assert(sizeof(FPage)<=40*1024 && sizeof(FStem)<=40);
}
