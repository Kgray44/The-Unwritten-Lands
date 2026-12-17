// Specialized only for the regular row-major water grid produced by AIsland.
// Check the whole index stream before any output, including the diagonal.
template<int Width>
bool ShoreRowOrder(const int* indices,int count)
{
    if (!indices || count!=6*(Width-1)*(Width-1)) return false;
    for (int y=0;y<Width-1;++y)
    for (int x=0;x<Width-1;++x,indices+=6)
    {
        const int a=y*Width+x;
        if (indices[0]!=a || indices[1]!=a+Width || indices[2]!=a+1 ||
            indices[3]!=a+1 || indices[4]!=a+Width || indices[5]!=a+Width+1) return false;
    }
    return true;
}

// Requires ShoreRowOrder and Width-1 scratch entries. A horizontal edge
// lives until the next row. Right becomes left, and the diagonal is local.
template<int Width,class DepthAt,class Insert,class Emit>
void ShoreRows(double limit,int* row,DepthAt depth,Insert insert,Emit emit)
{
    auto split=[&](int a,int b) { return ShoreMidpoint<Width>(a,b,limit,depth,insert); };
    for (int y=0;y<Width-1;++y)
    {
        int left=split(y*Width,(y+1)*Width);
        for (int x=0;x<Width-1;++x)
        {
            const int a=y*Width+x, b=a+Width, c=a+1, d=b+1;
            // Keep first-visit order, sorted endpoint arguments and fan winding.
            const int diagonal=split(c,b);
            const int top=y ? row[x] : split(a,c);
            const int v0[]={a,b,c}, m0[]={left,diagonal,top};
            if (!ShoreFan(v0,m0,emit)) emit(a,b,c);
            row[x]=split(b,d);
            left=split(c,d);
            const int v1[]={c,b,d}, m1[]={diagonal,row[x],left};
            if (!ShoreFan(v1,m1,emit)) emit(c,b,d);
        }
    }
}
