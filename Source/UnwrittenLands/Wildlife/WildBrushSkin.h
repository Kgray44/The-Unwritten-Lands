#pragma once

// Private Development Editor. Called only from the optional coat check
// after Resources has established the single readable LOD0 section.
namespace Wilds::BrushWalk
{
static bool SkinAssignments(const USkeletalMesh& Model,uint64 Generation)
{
    const auto& Lod=Model.GetResourceForRendering()->LODRenderData[0];
    const auto& Map=Lod.RenderSections[0].BoneMap;
    const auto& Positions=Lod.StaticVertexBuffers.PositionVertexBuffer;
    const auto* Weights=Lod.GetSkinWeightVertexBuffer();
    const auto* Data=Weights->GetDataVertexBuffer();
    const auto* Lookup=Weights->GetLookupVertexBuffer();
    const uint32 Num=Lod.GetNumVertices();
    if (Weights->GetVariableBonesPerVertex() &&
        (!Lookup || !Lookup->GetLookupData() || Lookup->GetNumVertices()!=Num)) return false;
    // Source skin order, independent of native skeleton layout and local
    // section indices. Extra import parents may never acquire a vertex.
    static const FName Names[]={
        TEXT("root"),TEXT("pelvis"),TEXT("tail"),TEXT("spine"),TEXT("chest"),
        TEXT("neck"),TEXT("head"),TEXT("nose"),TEXT("jaw"),TEXT("ear_left"),
        TEXT("base_front_left"),TEXT("bend_front_left"),TEXT("heel_front_left"),TEXT("front_left"),
        TEXT("base_rear_left"),TEXT("bend_rear_left"),TEXT("heel_rear_left"),TEXT("rear_left"),
        TEXT("ear_right"),TEXT("base_front_right"),TEXT("bend_front_right"),
        TEXT("heel_front_right"),TEXT("front_right"),TEXT("base_rear_right"),
        TEXT("bend_rear_right"),TEXT("heel_rear_right"),TEXT("rear_right")};
    const auto& Ref=Model.GetRefSkeleton();
    TArray<int32,TInlineAllocator<32>> Slots;
    Slots.Init(INDEX_NONE,Ref.GetNum());
    for (int32 I=0;I<int32(UE_ARRAY_COUNT(Names));++I)
    {
        const int32 J=Ref.FindBoneIndex(Names[I]);
        if (!Slots.IsValidIndex(J) || Slots[J]!=INDEX_NONE) return false;
        Slots[J]=I;
    }

    struct FAssignment { uint64 Packed; int32 Weight; };
    TArray<FAssignment> Rows;
    Rows.Reserve(int32(Num));
    const bool Wide=Weights->Use16BitBoneWeight();
    int32 Worst=0;
    for (uint32 I=0;I<Num;++I)
    {
        uint32 Offset=0,Count=0;
        Weights->GetVertexInfluenceOffsetCount(I,Offset,Count);
        if (!Count || Count>Weights->GetMaxBoneInfluences() || Count>12 ||
            uint64(Offset)+uint64(Count)*Data->GetBoneIndexAndWeightByteSize()>Data->GetVertexDataSize())
            return false;
        int32 First=31,Second=31,Q=0,Sum=0;
        for (uint32 J=0;J<Count;++J)
        {
            const int32 Raw=Data->GetBoneWeight(Offset,Count,J);
            if (!Raw) continue;
            const uint32 Section=Data->GetBoneIndex(Offset,Count,J);
            if (Section>=uint32(Map.Num()) || !Slots.IsValidIndex(Map[Section])) return false;
            const int32 Bone=Slots[Map[Section]];
            if (Bone==INDEX_NONE || Bone==First || Second!=31 || (!Wide && Raw%257)) return false;
            Sum+=Raw;
            if (Bone<First)
            {
                Second=First;
                First=Bone;
                Q=Raw;
            }
            else Second=Bone;
        }
        if (Sum!=65535) return false;
        // All 5 source blends are exact hundredths before float packing.
        // Preserve their identities within one 8-bit or two 16-bit steps.
        const int32 Hundred=(100*Q+32767)/65535;
        const int32 Error=FMath::Abs(100*Q-65535*Hundred);
        if (Error>(Wide ? 200 : 25700) || !Hundred || ((Second==31)!=(Hundred==100))) return false;
        Worst=FMath::Max(Worst,Error);
        const auto V=Positions.VertexPosition(I);
        const auto Cell=[](double X,double Origin) -> uint64
        {
            return uint64(4096+FMath::FloorToInt((X-Origin)*100.));
        };
        // Same proved position grid as Coat. One cell per source vertex.
        const uint64 Site=(Cell(V.X,.007962)<<26)|(Cell(V.Y,.005854)<<13)|Cell(V.Z,.009917);
        const uint64 Packed=(Site<<17)|(uint64(First)<<12)|(uint64(Second)<<7)|uint64(Hundred);
        Rows.Add(FAssignment{Packed,Q});
    }
    Rows.Sort([](const FAssignment& A,const FAssignment& B){return A.Packed<B.Packed;});
    uint64 Stamp=14695981039346656037ull;
    int32 Unique=0,Blended=0;
    for (int32 I=0;I<Rows.Num();++I)
    {
        if (I && (Rows[I].Packed>>17)==(Rows[I-1].Packed>>17))
        {
            if (Rows[I].Packed!=Rows[I-1].Packed || Rows[I].Weight!=Rows[I-1].Weight) return false;
            continue;
        }
        ++Unique;
        Blended+=int32(Rows[I].Weight!=65535);
        Stamp=(Stamp^Rows[I].Packed)*1099511628211ull;
    }
    UE_LOG(LogTemp,Display,TEXT("WILDS_SKIN generation=%llu vertices=%u unique=%d blended=%d bits=%d error=%d stamp=%llu"),
        Generation,Num,Unique,Blended,Wide?16:8,Worst,Stamp);
    return Unique==1660 && Blended==160 && Stamp==538759992426102593ull;
}
}
